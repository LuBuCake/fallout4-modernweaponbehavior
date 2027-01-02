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

#include "WeaponGraphSights.h"
#include "Core/EquippedWeapon.h"
#include "Core/GunState.h"
#include "Hooks/AnimationEventHook.h"
#include "Settings/Settings.h"
#include "WeaponGraphEvent.h"

namespace
{
    using Clock = std::chrono::steady_clock;

    constexpr auto RepeatDelay = std::chrono::milliseconds{ 500 };

    struct SeenWeapon
    {
        RE::BSTSmartPointer<RE::TBO_InstanceData> Instance;
        std::vector<std::uint64_t>                Graphs;
    };

    std::atomic<const void*> PlayerManager{ nullptr };
    std::atomic<bool>        Resend{ false };
    bool                     Sent{ false };
    SeenWeapon               Seen;

    std::optional<Clock::time_point> RepeatAt;

    [[nodiscard]] bool TagIs(const RE::BSFixedString& Tag, std::string_view Name)
    {
        const std::string_view Text{ Tag.c_str() ? Tag.c_str() : "" };

        return Text.size() == Name.size() && _strnicmp(Text.data(), Name.data(), Text.size()) == 0;
    }

    [[nodiscard]] bool IsSightedTag(const RE::BSFixedString& Tag)
    {
        return TagIs(Tag, "sightedStateEnter"sv) || TagIs(Tag, "sightedStateExit"sv);
    }

    [[nodiscard]] bool IsFirstPersonStart(const RE::BSFixedString& Tag)
    {
        return TagIs(Tag, "FirstPersonInitialized"sv) || TagIs(Tag, "PowerFirstPersonInitialized"sv);
    }

    [[nodiscard]] bool InSights(RE::PlayerCharacter* Player)
    {
        const auto State = Core::GetGunState(Player);

        return State == RE::GUN_STATE::kSighted || State == RE::GUN_STATE::kFireSighted;
    }

    [[nodiscard]] bool WeaponChanged(RE::PlayerCharacter* Player)
    {
        std::optional<Core::EquippedWeapon> Weapon;

        if (!Core::TryGetEquippedWeapon(Player, Weapon))
            return false;

        const auto Instance = Weapon ? Weapon->Instance : nullptr;
        auto       Graphs = WeaponGraphEvent::Graphs(Player);

        if (Seen.Instance.get() == Instance && Seen.Graphs == Graphs)
            return false;

        Seen = { .Instance = RE::BSTSmartPointer<RE::TBO_InstanceData>{ Instance }, .Graphs = std::move(Graphs) };

        return true;
    }
}

namespace WeaponGraphSights
{
    bool KeepFromDependents(const void* Manager, const RE::BSAnimationGraphEvent& Event)
    {
        if (!IsSightedTag(Event.tag) || !Manager || Manager != PlayerManager.load())
            return false;

        if (Settings::VerboseLog())
            REX::INFO("Weapon graph sights: {} kept from the weapon's graph", Event.tag.c_str());

        return true;
    }

    void AfterForwarding(const RE::BSAnimationGraphEvent& Event, bool FromPlayer)
    {
        if (FromPlayer && IsFirstPersonStart(Event.tag))
            Resend = true;
    }

    void Tick(RE::PlayerCharacter* Player)
    {
        if (!Player || !Hooks::GraphManagerHookInstalled())
            return;

        RE::BSTSmartPointer<RE::BSAnimationGraphManager> Manager;

        if (!static_cast<RE::IAnimationGraphManagerHolder*>(Player)->GetAnimationGraphManagerImpl(Manager) || !Manager)
        {
            PlayerManager = nullptr;
            return;
        }

        PlayerManager = Manager.get();

        const auto Now = Clock::now();
        const bool Sighted = InSights(Player);
        const bool Changed = WeaponChanged(Player);
        const bool Repeat = RepeatAt && Now >= *RepeatAt;
        const bool Again = Resend.exchange(false) || Changed || Repeat;

        if (Changed)
            RepeatAt = Now + RepeatDelay;
        else if (Repeat)
            RepeatAt.reset();

        if (Changed && Settings::VerboseLog())
            REX::INFO("Weapon graph sights: weapon or graphs changed, gun state {}, {} graph(s), weapon graph {:X}", std::to_underlying(Core::GetGunState(Player)), Seen.Graphs.size(),
                Seen.Graphs.size() > 1 ? Seen.Graphs[1] : 0);

        if (Sighted == Sent && !(Sighted && Again))
            return;

        Sent = Sighted;

        static const RE::BSFixedString EnterEvent{ "sightedStateEnter" };
        static const RE::BSFixedString ExitEvent{ "sightedStateExit" };
        Hooks::ForwardToDependentGraphs(Manager.get(), Sighted ? EnterEvent : ExitEvent);

        if (Settings::VerboseLog())
            REX::INFO("Weapon graph sights: {} sent to the weapon's graph ({} dependent graph manager(s))", Sighted ? "sightedStateEnter" : "sightedStateExit",
                Manager->subManagers.size());
    }

    void Reset()
    {
        PlayerManager = nullptr;
        Resend = false;
        Sent = false;
        Seen = {};
        RepeatAt.reset();
    }
}
