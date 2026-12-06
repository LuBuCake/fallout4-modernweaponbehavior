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

#include "BoltChargeResync.h"
#include "Core/EquippedWeapon.h"
#include "Core/GunState.h"
#include "Settings/Settings.h"

namespace
{
    using Clock = std::chrono::steady_clock;

    constexpr REL::ID ReloadStateHandlerID{ 256338, 2235361 };
    using ReloadStateHandlerSignature = bool(void*, RE::Actor*, const RE::BSFixedString*);

    constexpr auto AfterSwitch = std::chrono::milliseconds(1000);
    constexpr auto BoltChargeTimeout = std::chrono::seconds(5);

    std::optional<RE::BSFixedString> ReloadStart;
    std::optional<RE::BSFixedString> BoltChargeStart;
    std::optional<RE::BSFixedString> ExitPayload;

    std::mutex        Lock;
    bool              BoltCharging{ false };
    Clock::time_point BoltChargeAt{};
    Clock::time_point SwitchedAt{};
    std::atomic<bool> ThirdPersonSeen{ false };

    constexpr float OwedGiveUp = 5.0f;
    constexpr float ShotStateGoneFor = 0.1f;
    constexpr float AfterPersonSwitch = 0.25f;
    constexpr float AskInterval = 0.1f;

    struct OwedBoltCharge
    {
        bool               Pending{ false };
        bool               ShotInThirdPerson{ false };
        RE::TESObjectWEAP* Weapon{ nullptr };
        float              Age{ 0.0f };
        float              ShotStateGone{ 0.0f };
        float              AskIn{ 0.0f };
    };

    OwedBoltCharge    Owed;
    std::atomic<bool> ShotSeen{ false };
    std::atomic<bool> BoltChargeSeen{ false };
    bool              WasThirdPerson{ false };
    float             PersonFor{ 0.0f };

    [[nodiscard]] bool TagIs(const RE::BSFixedString& Tag, std::string_view Name)
    {
        const std::string_view Text{ Tag.c_str() };

        return Text.size() == Name.size() && _strnicmp(Text.data(), Name.data(), Text.size()) == 0;
    }

    [[nodiscard]] bool BoltAction(const std::optional<Core::EquippedWeapon>& Weapon)
    {
        if (!Weapon || !Weapon->Base || Weapon->Base->weaponData.type.get() != RE::WEAPON_TYPE::kGun)
            return false;

        const auto& Flags = Weapon->Instance ? Weapon->Instance->flags : Weapon->Base->weaponData.flags;

        return Flags.any(RE::WEAPON_FLAGS::kBoltAction);
    }

    [[nodiscard]] bool GunAtRest(RE::PlayerCharacter* Player)
    {
        switch (Core::GetGunState(Player))
        {
            case RE::GUN_STATE::kDrawn:
            case RE::GUN_STATE::kRelaxed:
            case RE::GUN_STATE::kAlert:
            case RE::GUN_STATE::kSighted:
                return true;
            default:
                return false;
        }
    }

    [[nodiscard]] bool ReadyForBoltCharge(RE::PlayerCharacter* Player, bool ThirdPerson)
    {
        static const RE::BSFixedString DrawnStateVariable{ "RifleDrawnCurrentState" };
        constexpr std::int32_t BaseState = 0;
        constexpr std::int32_t SightedState = 1;
        std::int32_t State = -1;

        if (ThirdPerson && Player->GetGraphVariableImplInt(DrawnStateVariable, State))
            return State == BaseState || State == SightedState;

        return GunAtRest(Player);
    }

    void Drop(std::string_view Why)
    {
        if (!Owed.Pending)
            return;

        Owed = {};

        if (Settings::VerboseLog())
            REX::INFO("Bolt charge resync: bolt charge no longer owed ({})", Why);
    }

    void OwedShot(RE::PlayerCharacter* Player, bool ThirdPerson)
    {
        std::optional<Core::EquippedWeapon> Weapon;
        const bool Known = Core::TryGetEquippedWeapon(Player, Weapon);
        const auto Loaded = Known && Weapon && Weapon->Data ? Weapon->Data->ammoCount : 0;

        if (!Known || !BoltAction(Weapon) || Loaded <= 0)
        {
            Drop("shot with no bolt charge to come");
            return;
        }

        Owed = { .Pending = true, .ShotInThirdPerson = ThirdPerson, .Weapon = Weapon->Base };

        if (Settings::VerboseLog())
            REX::INFO("Bolt charge resync: {} person shot with {} loaded, bolt charge owed", ThirdPerson ? "third" : "first", Loaded);
    }

    [[nodiscard]] bool ShotStateLeft(RE::PlayerCharacter* Player, bool ThirdPerson, float Delta)
    {
        if (!ThirdPerson)
            return Owed.ShotInThirdPerson && PersonFor >= AfterPersonSwitch;

        static const RE::BSFixedString FireSingleVariable{ "bMWB_FireSingle" };
        bool InShot = false;

        if (!Player->GetGraphVariableImplBool(FireSingleVariable, InShot) || InShot)
        {
            Owed.ShotStateGone = 0.0f;
            return false;
        }

        Owed.ShotStateGone += Delta;

        return Owed.ShotStateGone >= ShotStateGoneFor;
    }

    void TickOwed(RE::PlayerCharacter* Player, bool ThirdPerson, float Delta)
    {
        if (ThirdPerson != WasThirdPerson)
        {
            WasThirdPerson = ThirdPerson;
            PersonFor = 0.0f;
        }
        else
        {
            PersonFor += Delta;
        }

        if (ShotSeen.exchange(false))
            OwedShot(Player, ThirdPerson);

        if (BoltChargeSeen.exchange(false))
            Drop("bolt charge started");

        if (!Owed.Pending)
            return;

        Owed.Age += Delta;

        if (Owed.Age >= OwedGiveUp)
        {
            Drop("no bolt charge started, given up");
            return;
        }

        const auto Weapon = Core::GetEquippedWeapon(Player);

        if (!Player->GetWeaponMagicDrawn() || !Weapon || Weapon->Base != Owed.Weapon)
        {
            Drop("weapon changed or put away");
            return;
        }

        if (Core::GetGunState(Player) == RE::GUN_STATE::kReloading)
        {
            Drop("reload or bolt charge playing");
            return;
        }

        if (!ShotStateLeft(Player, ThirdPerson, Delta) || Player->meleeAttackState != 0 || !ReadyForBoltCharge(Player, ThirdPerson))
            return;

        Owed.AskIn -= Delta;

        if (Owed.AskIn > 0.0f)
            return;

        Owed.AskIn = AskInterval;

        const bool Accepted = BoltChargeStart && Player->NotifyAnimationGraphImpl(*BoltChargeStart);

        if (Settings::VerboseLog())
            REX::INFO("Bolt charge resync: shot state left before the bolt charge ({} person), boltChargeStart {}", ThirdPerson ? "third" : "first",
                Accepted ? "accepted" : "refused");

        if (Accepted)
            Drop("asked again and taken");
    }
}

namespace BoltChargeResync
{
    void Initialize()
    {
        ReloadStart.emplace("reloadStart");
        BoltChargeStart.emplace("boltChargeStart");
        ExitPayload.emplace("Exit");
    }

    void OnEventSent(const RE::BSFixedString& Event, bool Accepted)
    {
        if (!Accepted || !ReloadStart || (Event != *BoltChargeStart && Event != *ReloadStart))
            return;

        const auto Player = RE::PlayerCharacter::GetSingleton();
        const bool FirstPerson = Player && !Player->Is3rdPersonVisible();

        const std::scoped_lock Guard{ Lock };
        BoltCharging = Event == *BoltChargeStart && FirstPerson;
        BoltChargeAt = Clock::now();
    }

    const RE::BSFixedString* Replace(const RE::BSFixedString& Event)
    {
        if (!ReloadStart || Event != *ReloadStart)
            return nullptr;

        const auto Player = RE::PlayerCharacter::GetSingleton();

        if (!Player || !Player->Is3rdPersonVisible())
            return nullptr;

        {
            const std::scoped_lock Guard{ Lock };

            const auto Now = Clock::now();
            const bool JustSwitched = !ThirdPersonSeen || (SwitchedAt >= BoltChargeAt && Now - SwitchedAt <= AfterSwitch);

            if (!BoltCharging || Now - BoltChargeAt > BoltChargeTimeout || !JustSwitched)
                return nullptr;
        }

        const auto Weapon = Core::GetEquippedWeapon(Player);

        if (!Weapon || !Weapon->Data || Weapon->Data->ammoCount == 0)
            return nullptr;

        if (Settings::VerboseLog())
        {
            REX::INFO("Bolt charge resync: reloadStart after the switch to third person mid bolt charge ({} loaded) -> boltChargeStart",
                Weapon->Data->ammoCount);
        }

        return &*BoltChargeStart;
    }

    void Taken()
    {
        {
            const std::scoped_lock Guard{ Lock };
            BoltCharging = false;
        }

        const auto Player = RE::PlayerCharacter::GetSingleton();

        if (!Player || !ExitPayload)
            return;

        static REL::Relocation<ReloadStateHandlerSignature> Handler{ ReloadStateHandlerID };
        Handler(nullptr, Player, &*ExitPayload);

        if (Settings::VerboseLog())
            REX::INFO("Bolt charge resync: boltChargeStart taken; reload state cleared");
    }

    void OnAnimationEvent(const RE::BSFixedString& Tag)
    {
        if (Tag.empty())
            return;

        if (TagIs(Tag, "weaponFire"sv))
        {
            ShotSeen = true;
            return;
        }

        if (TagIs(Tag, "boltChargeStartSlave"sv) || TagIs(Tag, "MWB_BoltChargeStart"sv) || TagIs(Tag, "reloadStateEnter"sv))
        {
            BoltChargeSeen = true;
            return;
        }

        if (!TagIs(Tag, "reloadEnd"sv))
            return;

        const std::scoped_lock Guard{ Lock };
        BoltCharging = false;
    }

    void Tick(RE::PlayerCharacter* Player, float Delta)
    {
        if (!Player)
            return;

        const bool ThirdPerson = Player->Is3rdPersonVisible();
        TickOwed(Player, ThirdPerson, Delta);

        if (ThirdPerson && !ThirdPersonSeen.exchange(true))
        {
            const std::scoped_lock Guard{ Lock };
            SwitchedAt = Clock::now();
        }
        else if (!ThirdPerson)
        {
            ThirdPersonSeen = false;
        }
    }
}
