/*
    This file is part of Modern Weapon Behavior.
    Modern Weapon Behavior is free software: you can redistribute it
    and/or modify it under the terms of the GNU General Public License
    as published by the Free Software Foundation, either version 3 of
    the License, or (at your option) any later version.
    Modern Weapon Behavior is distributed in the hope that it will
    be useful, but WITHOUT ANY WARRANTY; without even the implied
    warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
    See the GNU General Public License for more details.
    You should have received a copy of the GNU General Public License
    along with Modern Weapon Behavior. If not, see <https://www.gnu.org/licenses/>.
*/

#include "WeaponMode.h"
#include "Conditions/Conditions.h"
#include "Config/WeaponConfig.h"
#include "Core/EquippedWeapon.h"
#include "Core/GunState.h"
#include "Fire/ChargeState.h"
#include "Fire/FusionCharge.h"
#include "Papyrus/WeaponModeEvent.h"
#include "PartSwap.h"
#include "Reload/MagazineMemory.h"
#include "Settings/Settings.h"

namespace
{
    std::optional<RE::BSFixedString> StartEvent;
    std::optional<RE::BSFixedString> Annotation;
    std::optional<RE::BSFixedString> DoneEvent;
    std::optional<RE::BSFixedString> ExitEvent;

    std::atomic<bool> Pending{ false };
    std::atomic<bool> Requested{ false };
    std::atomic<bool> RefusedByGraph{ false };

    using Clock = std::chrono::steady_clock;

    constexpr auto LongestShot = std::chrono::milliseconds{ 3000 };
    constexpr auto LongestReload = std::chrono::milliseconds{ 10000 };
    constexpr auto Cooldown = std::chrono::milliseconds{ 1000 };

    constexpr std::int32_t BaseState = 0;
    constexpr std::int32_t GrenadeState = 32;
    constexpr std::int32_t MineState = 38;

    using InstancePointer = RE::BSTSmartPointer<RE::TBO_InstanceData>;

    struct KnownMode
    {
        InstancePointer Instance;
        WeaponConfig::WeaponModeList Modes;
        std::optional<std::size_t> Current;
    };

    struct ModeView
    {
        Core::EquippedWeapon Weapon;
        WeaponConfig::WeaponModeList Modes;
        std::optional<std::size_t> Current;
        bool Animated{ true };
    };

    std::mutex KnownLock;
    KnownMode Known;

    std::atomic<bool> Swapping{ false };
    std::atomic<bool> Leaving{ false };
    Clock::time_point LeavingSince{};
    std::atomic<Clock::time_point> LastSwitch{ Clock::time_point{} };

    [[nodiscard]] std::uint8_t CurrentGraph(RE::PlayerCharacter* Player)
    {
        namespace Graph = WeaponConfig::AnimationGraph;

        const bool Armored = RE::PowerArmor::ActorInPowerArmor(*Player);

        if (Player->Is3rdPersonVisible())
            return Armored ? Graph::PowerArmorThirdPerson : Graph::PlayerThirdPerson;

        return Armored ? Graph::PowerArmorFirstPerson : Graph::PlayerFirstPerson;
    }

    [[nodiscard]] std::optional<std::int32_t> ThirdPersonState(RE::PlayerCharacter* Player)
    {
        static const RE::BSFixedString DrawnStateVariable{ "RifleDrawnCurrentState" };
        std::int32_t State = -1;

        if (!Player->Is3rdPersonVisible() || !Player->GetGraphVariableImplInt(DrawnStateVariable, State))
            return std::nullopt;

        return State;
    }

    [[nodiscard]] std::optional<std::size_t> CurrentMode(RE::PlayerCharacter* Player, const Core::EquippedWeapon& Weapon, const WeaponConfig::WeaponModeList& Modes)
    {
        const std::scoped_lock Lock{ KnownLock };

        if (Known.Instance.get() == Weapon.Instance && Known.Modes == Modes)
            return Known.Current;

        std::optional<std::size_t> Current;

        for (std::size_t i = 0; i < Modes->size(); ++i)
        {
            const auto& Parts = (*Modes)[i].Parts;

            if ((!Current || Parts.size() > (*Modes)[*Current].Parts.size()) && PartSwap::HasAll(Player, Weapon.Base, Parts))
                Current = i;
        }

        Known = { .Instance = InstancePointer{ Weapon.Instance }, .Modes = Modes, .Current = Current };

        return Current;
    }

    [[nodiscard]] std::optional<ModeView> ViewModes(RE::PlayerCharacter* Player, const std::optional<Core::EquippedWeapon>& Weapon)
    {
        if (!Player || !Weapon || !Weapon->Base || !Weapon->Instance)
            return std::nullopt;

        const auto Rule = WeaponConfig::MatchWeaponMode(Weapon->Base, Weapon->Instance);

        if (!Rule || !Rule->Modes)
            return std::nullopt;

        return ModeView{ .Weapon = *Weapon, .Modes = Rule->Modes, .Current = CurrentMode(Player, *Weapon, Rule->Modes), .Animated = (Rule->AnimatedGraphs & CurrentGraph(Player)) != 0 };
    }

    [[nodiscard]] std::optional<ModeView> ViewModes(RE::PlayerCharacter* Player)
    {
        return ViewModes(Player, Core::GetEquippedWeapon(Player));
    }

    [[nodiscard]] std::string NameOf(const ModeView& View, std::optional<std::size_t> Mode)
    {
        return Mode ? (*View.Modes)[*Mode].Name : "none"s;
    }

    [[nodiscard]] std::optional<std::size_t> NextMode(RE::PlayerCharacter* Player, const ModeView& View, bool FromTheFirst)
    {
        const auto Count = View.Modes->size();
        const auto First = FromTheFirst || !View.Current ? 0 : *View.Current + 1;

        for (std::size_t i = 0; i < Count; ++i)
        {
            const auto Index = (First + i) % Count;

            if (Index != View.Current && Conditions::Holds((*View.Modes)[Index].When, *Player, View.Weapon))
                return Index;
        }

        return std::nullopt;
    }

    [[nodiscard]] std::string WhyNoMode(RE::PlayerCharacter* Player, const ModeView& View)
    {
        std::string Text = "no mode is available";

        for (std::size_t i = 0; i < View.Modes->size(); ++i)
        {
            if (i == View.Current)
                continue;

            std::vector<Conditions::Line> Lines;
            Conditions::Explain((*View.Modes)[i].When, *Player, View.Weapon, Lines);

            for (const auto& Line : Lines)
            {
                if (Line.Depth == 0 && Line.Holds == false)
                    Text += std::format("; '{}' needs {}", (*View.Modes)[i].Name, Line.Label);
            }
        }

        return Text;
    }

    [[nodiscard]] std::optional<std::string> BusyForSwap(RE::PlayerCharacter* Player)
    {
        switch (Core::GetGunState(Player))
        {
            case RE::GUN_STATE::kReloading:
                return "reloading"s;
            case RE::GUN_STATE::kThrowing:
                if (const auto State = ThirdPersonState(Player); !State || *State == GrenadeState || *State == MineState)
                    return "throwing"s;

                break;
            case RE::GUN_STATE::kFire:
            case RE::GUN_STATE::kFireSighted:
                return "firing"s;
            default:
                break;
        }

        if (Player->meleeAttackState != 0)
            return "in a melee attack"s;

        if (ChargeState::Charging())
            return "charging a shot"s;

        return std::nullopt;
    }

    struct Refusal
    {
        std::string Reason;
        bool        NoMode{ false };
    };

    [[nodiscard]] std::optional<Refusal> WhyNot(RE::PlayerCharacter* Player, const ModeView& View)
    {
        if (Swapping)
            return Refusal{ "the parts are still being swapped" };

        if (Leaving)
            return Refusal{ "the weapon is leaving the mode" };

        if (!View.Weapon.Item || !View.Weapon.Item->item.instanceData)
            return Refusal{ std::format("the weapon {:08X} has no instance of its own", View.Weapon.Base->GetFormID()) };

        if (auto Busy = BusyForSwap(Player))
            return Refusal{ std::move(*Busy) };

        if (View.Animated && Core::GetGunState(Player) == RE::GUN_STATE::kSighted)
            return Refusal{ "aiming" };

        if (!View.Animated && Clock::now() - LastSwitch.load() < Cooldown)
            return Refusal{ "less than a second since the last switch" };

        if (!NextMode(Player, View, false))
            return Refusal{ WhyNoMode(Player, View), true };

        return std::nullopt;
    }

    [[nodiscard]] bool Refused(RE::PlayerCharacter* Player, const std::optional<ModeView>& View)
    {
        const auto Why = View ? WhyNot(Player, *View) : std::optional{ Refusal{ "no weapon with \"weaponModeSwitch\" in hand" } };

        if (!Why)
            return false;

        REX::INFO("Weapon mode: not switched, {}", Why->Reason);

        if (Why->NoMode)
            WeaponModeEvent::SendUnavailable({ .Weapon = View->Weapon.Base, .Mode = NameOf(*View, View->Current) });

        return true;
    }

    void SwapParts(bool FromTheFirst, bool Forced)
    {
        const auto Player = RE::PlayerCharacter::GetSingleton();
        const auto View = ViewModes(Player);
        const auto Next = View ? NextMode(Player, *View, FromTheFirst) : std::nullopt;
        const auto Busy = Player && !Forced ? BusyForSwap(Player) : std::nullopt;

        if (!Next || Busy)
        {
            REX::INFO("Weapon mode: not switched, {}", Busy ? *Busy : View ? WhyNoMode(Player, *View) : "the weapon changed"s);
            return;
        }

        const auto& Mode = (*View->Modes)[*Next];

        std::vector<RE::BGSMod::Attachment::Mod*> Out;

        for (const auto& Other : *View->Modes)
        {
            for (const auto Part : Other.Parts)
            {
                if (std::ranges::find(Mode.Parts, Part) == Mode.Parts.end() && std::ranges::find(Out, Part) == Out.end())
                    Out.push_back(Part);
            }
        }

        const auto Data = View->Weapon.Data;
        const WeaponModeEvent::Switched Done{ .Weapon = View->Weapon.Base, .From = NameOf(*View, View->Current), .To = Mode.Name,
            .RoundsBefore = Data ? static_cast<std::int32_t>(Data->ammoCount) : 0, .CapacityBefore = View->Weapon.Instance->ammoCapacity };

        if (ChargeState::Charging())
        {
            FusionCharge::Abort(Player);
            ChargeState::Reset();
        }

        if (!PartSwap::Change(Player, Mode.Parts, Out))
            return;

        LastSwitch = Clock::now();
        MagazineMemory::Forget(Done.Weapon);

        REX::INFO("Weapon mode: weapon {:08X}, {} -> {}{}", Done.Weapon->GetFormID(), Done.From, Done.To, FromTheFirst ? " (by \"leaveWhen\")" : "");

        if (Settings::VerboseLog())
            RE::SendHUDMessage::ShowHUDMessage(std::format("MWB: {} -> {}", Done.From, Done.To).c_str(), nullptr, false, false);

        WeaponModeEvent::SendSwitched(Done);
    }

    void QueueSwap(bool FromTheFirst, bool Forced)
    {
        if (Swapping.exchange(true))
            return;

        F4SE::GetTaskInterface()->AddTask([FromTheFirst, Forced]()
        {
            SwapParts(FromTheFirst, Forced);
            Leaving = false;
            Swapping = false;
        });
    }

    [[nodiscard]] bool MustLeave(RE::PlayerCharacter* Player, const ModeView& View)
    {
        if (!View.Current)
            return false;

        const auto& LeaveWhen = (*View.Modes)[*View.Current].LeaveWhen;

        return LeaveWhen && Conditions::Holds(*LeaveWhen, *Player, View.Weapon) && NextMode(Player, View, true);
    }

    void WatchLeave(RE::PlayerCharacter* Player)
    {
        if (Swapping)
            return;

        std::optional<Core::EquippedWeapon> Weapon;

        if (!Core::TryGetEquippedWeapon(Player, Weapon))
            return;

        const auto View = ViewModes(Player, Weapon);

        if (!View || !MustLeave(Player, *View))
        {
            Leaving = false;
            return;
        }

        if (!Leaving.exchange(true))
            LeavingSince = Clock::now();

        const auto Waited = Clock::now() - LeavingSince;
        const bool Reloading = Core::GetGunState(Player) == RE::GUN_STATE::kReloading;
        const bool Forced = Waited >= (Reloading ? LongestReload : LongestShot);

        if (Forced || !BusyForSwap(Player))
            QueueSwap(true, Forced);
    }
}

namespace WeaponMode
{
    void Initialize()
    {
        StartEvent.emplace("MWB_SwitchWeaponModeStart");
        Annotation.emplace("MWB_SwitchWeaponMode");
        DoneEvent.emplace("MWB_SwitchWeaponModeDone");
        ExitEvent.emplace("MWB_SwitchWeaponModeExit");
    }

    std::optional<std::size_t> Current(RE::PlayerCharacter* Player, const Core::EquippedWeapon& Weapon, const WeaponConfig::WeaponModeList& Modes)
    {
        return CurrentMode(Player, Weapon, Modes);
    }

    bool Refuse(const RE::BSFixedString& Event)
    {
        if (!StartEvent)
            return false;

        if ((Leaving || Swapping) && std::string_view{ Event.c_str() }.starts_with("attackStart"sv))
            return true;

        if (Event != *StartEvent)
            return false;

        const auto Player = RE::PlayerCharacter::GetSingleton();
        const auto View = ViewModes(Player);

        if (View && !View->Animated)
        {
            REX::INFO("Weapon mode: {} refused, the weapon has no clip for this camera", Event.c_str());
            return true;
        }

        return Refused(Player, View);
    }

    std::optional<bool> SwitchWithoutAnimation()
    {
        const auto Player = RE::PlayerCharacter::GetSingleton();
        const auto View = ViewModes(Player);

        if (!View || View->Animated)
            return std::nullopt;

        if (Refused(Player, View))
            return false;

        Pending = false;
        Requested = true;

        return true;
    }

    bool SwitchWithoutTheState()
    {
        if (!RefusedByGraph.exchange(false))
            return false;

        const auto Player = RE::PlayerCharacter::GetSingleton();

        if (!Player || ThirdPersonState(Player) != BaseState)
            return false;

        auto View = ViewModes(Player);

        if (View)
            View->Animated = false;

        if (Refused(Player, View))
            return false;

        Requested = true;

        return true;
    }

    void OnEventSent(const RE::BSFixedString& Event, bool Accepted)
    {
        if (!StartEvent || Event != *StartEvent)
            return;

        RefusedByGraph = !Accepted;

        if (Accepted)
            Pending = true;

        if (Settings::VerboseLog())
            REX::INFO("Weapon mode: {} {}", Event.c_str(), Accepted ? "accepted, waiting for the clip" : "refused by the graph");
    }

    void OnAnimationEvent(const RE::BSFixedString& Tag)
    {
        if (!StartEvent)
            return;

        if (Tag == *Annotation || Tag == *DoneEvent)
        {
            if (Pending.exchange(false))
            {
                Requested = true;

                if (Settings::VerboseLog())
                    REX::INFO("Weapon mode: {}, switching", Tag.c_str());
            }
        }
        else if (Tag == *ExitEvent)
        {
            if (Pending.exchange(false))
                REX::INFO("Weapon mode: not switched, the clip was cut short");
        }
    }

    void Tick(RE::PlayerCharacter* Player)
    {
        if (!Player)
            return;

        if (Requested.exchange(false))
            QueueSwap(false, false);
        else
            WatchLeave(Player);
    }

    void Reset()
    {
        Pending = false;
        Requested = false;
        RefusedByGraph = false;
        Leaving = false;
        Swapping = false;

        const std::scoped_lock Lock{ KnownLock };
        Known = {};
    }
}
