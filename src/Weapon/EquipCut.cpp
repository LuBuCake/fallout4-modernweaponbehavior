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

#include "EquipCut.h"
#include "Core/EquippedWeapon.h"
#include "Reload/BulletInChamber.h"
#include "Settings/Settings.h"

namespace
{
    using Clock = std::chrono::steady_clock;

    constexpr auto EquipTimeout = std::chrono::seconds(5);

    std::vector<RE::BSFixedString> EnterTags;
    std::vector<RE::BSFixedString> LeaveTags;
    std::vector<RE::BSFixedString> ActionEvents;
    RE::BSFixedString              CutEvent;

    bool              Equipping = false;
    Clock::time_point EquipStart{};

    constexpr std::array ActionButtons{ "PrimaryAttack"sv, "SecondaryAttack"sv, "Melee"sv, "ReadyWeapon"sv };
    constexpr std::string_view ReloadButton = "ReadyWeapon"sv;

    bool Contains(const std::vector<RE::BSFixedString>& List, const RE::BSFixedString& Name)
    {
        return std::ranges::find(List, Name) != List.end();
    }

    void Log(std::string_view Reason, std::string_view Detail)
    {
        if (Settings::VerboseLog())
            REX::INFO("Equip cut: {} ({})", Reason, Detail);
    }

    bool InEquip()
    {
        if (Equipping && Clock::now() - EquipStart > EquipTimeout)
            Equipping = false;

        return Equipping;
    }

    [[nodiscard]] const RE::TESAmmo* AmmoOf(const Core::EquippedWeapon& Weapon)
    {
        if (Weapon.Data && Weapon.Data->ammo)
            return Weapon.Data->ammo;

        if (Weapon.Instance && Weapon.Instance->ammo)
            return Weapon.Instance->ammo;

        return Weapon.Base->weaponData.ammo;
    }

    std::optional<std::string> NoReload(RE::PlayerCharacter* Player, const Core::EquippedWeapon& Weapon)
    {
        if (Weapon.Base->weaponData.type.get() != RE::WEAPON_TYPE::kGun || !Weapon.Instance || !Weapon.Data)
            return "no gun to reload"s;

        const auto Ammo = AmmoOf(Weapon);

        if (!Ammo || Weapon.Instance->ammoCapacity == 0)
            return "no ammo to reload"s;

        std::uint32_t Owned = 0;
        Player->GetItemCount(Owned, const_cast<RE::TESAmmo*>(Ammo), false);

        const std::uint32_t Loaded = Weapon.Data->ammoCount;
        const std::uint32_t Capacity = Weapon.Instance->ammoCapacity;

        if (Loaded < (std::min)(Capacity, Owned))
            return std::nullopt;

        if (Loaded == Capacity && Owned > Loaded && BulletInChamber::Applies(Weapon.Base, Weapon.Instance))
            return std::nullopt;

        return std::format("nothing to reload, {} of {} loaded, {} owned", Loaded, Capacity, Owned);
    }

    std::optional<std::string> Blocked(RE::PlayerCharacter* Player, std::string_view Cause)
    {
        if (Player->Is3rdPersonVisible())
            return "third person"s;

        std::optional<Core::EquippedWeapon> Weapon;

        if (!Core::TryGetEquippedWeapon(Player, Weapon))
            Weapon = Core::GetEquippedWeapon(Player);

        if (!Weapon || !Weapon->Base)
            return "no weapon"s;

        if (Weapon->Base->weaponData.type.get() != RE::WEAPON_TYPE::kGun && Player->weaponState != RE::WEAPON_STATE::kDrawn)
            return "melee before weaponDraw"s;

        if (Cause == ReloadButton)
            return NoReload(Player, *Weapon);

        return std::nullopt;
    }

    bool Cut(std::string_view Cause, const EquipCut::Sender& Send)
    {
        if (!InEquip())
            return false;

        const auto Player = RE::PlayerCharacter::GetSingleton();

        if (!Player)
            return false;

        if (const auto Reason = Blocked(Player, Cause))
        {
            Log("not cut", std::format("{}, {}", Cause, *Reason));
            return false;
        }

        const auto Before = std::to_underlying(Player->weaponState);
        const bool Accepted = Send(CutEvent);

        if (Accepted)
            Equipping = false;

        Log(Accepted ? "cut" : "refused by the graph",
            std::format("{}, weapon state {} -> {}", Cause, Before, std::to_underlying(Player->weaponState)));

        return Accepted;
    }
}

namespace EquipCut
{
    void Initialize()
    {
        EnterTags.clear();
        LeaveTags.clear();
        ActionEvents.clear();

        for (const auto Name : { "BeginWeaponDraw"sv, "playFastEquipSound"sv, "exhale"sv })
            EnterTags.emplace_back(Name);

        for (const auto Name : { "MWB_CombatEnter"sv, "BeginWeaponSheathe"sv, "weaponInstantDown"sv, "weapUnequip"sv })
            LeaveTags.emplace_back(Name);

        for (const auto Name : { "MWB_Inspect"sv, "MWB_AmmoCheck"sv, "MWB_SpecialAttack"sv, "MWB_SwitchWeaponModeStart"sv })
            ActionEvents.emplace_back(Name);

        CutEvent = RE::BSFixedString{ "MWB_EquipCut" };
        Equipping = false;
    }

    void OnAnimationEvent(const RE::BSFixedString& Tag)
    {
        if (Contains(EnterTags, Tag))
        {
            if (!Equipping && Settings::VerboseLog())
                REX::INFO("Equip cut: equip started ({})", Tag.c_str());

            Equipping = true;
            EquipStart = Clock::now();
        }
        else if (Equipping && Contains(LeaveTags, Tag))
        {
            Equipping = false;
        }
    }

    void OnButton(const RE::ButtonEvent& Event)
    {
        if (!Event.QJustPressed() || !InEquip())
            return;

        const auto& UserEvent = Event.QUserEvent();
        const auto  Button = std::ranges::find_if(ActionButtons, [&](std::string_view Name) { return UserEvent == Name; });

        if (Button == ActionButtons.end())
            return;

        const auto Player = RE::PlayerCharacter::GetSingleton();

        Cut(*Button, [Player](const RE::BSFixedString& Name) { return Player && Player->NotifyAnimationGraphImpl(Name); });
    }

    void BeforeAction(const RE::BSFixedString& Event, const Sender& Send)
    {
        if (Contains(ActionEvents, Event))
            Cut(Event.c_str(), Send);
    }
}
