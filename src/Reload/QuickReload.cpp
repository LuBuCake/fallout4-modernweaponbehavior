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

#include "QuickReload.h"
#include "Config/WeaponConfig.h"
#include "Core/EquippedWeapon.h"
#include "Settings/Settings.h"

namespace
{
    constexpr float EmptyMagazineTime = 0.8f;

    constexpr std::array ReloadStarts
    {
        "reloadStart"sv,
        "reloadReserveStart"sv,
        "reloadJamStart"sv,
        "InjuredDownReloadStart"sv,
        "InjuredDownReloadReserveStart"sv,
        "MWB_ReloadReserveStart"sv,
    };

    std::array<RE::BSFixedString, ReloadStarts.size()> ReloadStartEvents;
    RE::BSFixedString                                  ReloadSpeedVariable;
    bool                                               Initialized{ false };

    void SetReloadSpeed(RE::PlayerCharacter& Player)
    {
        const auto Weapon = Core::GetEquippedWeapon(&Player);

        if (!Weapon || Weapon->Instance->ammoCapacity == 0 || !WeaponConfig::MatchQuickReload(Weapon->Base, Weapon->Instance))
            return;

        const auto ActorValues = RE::ActorValue::GetSingleton();

        if (!ActorValues || !ActorValues->weapReloadSpeedMult)
            return;

        const std::uint32_t Rounds = Weapon->Data->ammoCount;
        const float         Loaded = std::min(1.0f, static_cast<float>(Rounds) / Weapon->Instance->ammoCapacity);
        const float         Time = std::lerp(EmptyMagazineTime, 1.0f, Loaded);
        const float         Speed = (1.0f + Player.GetActorValue(*ActorValues->weapReloadSpeedMult)) * Weapon->Instance->reloadSpeed;

        Player.SetGraphVariableFloat(ReloadSpeedVariable, Speed / Time);

        if (Settings::VerboseLog())
            REX::INFO("Quick reload: {} of {} rounds, speed {:.3f} instead of {:.3f}", Rounds, Weapon->Instance->ammoCapacity, Speed / Time, Speed);
    }
}

namespace QuickReload
{
    void Initialize()
    {
        std::ranges::transform(ReloadStarts, ReloadStartEvents.begin(), [](std::string_view Name) { return RE::BSFixedString{ Name.data() }; });
        ReloadSpeedVariable = "reloadSpeedMult";
        Initialized = true;
    }

    void OnEventSending(const RE::BSFixedString& Event)
    {
        if (!Initialized || std::ranges::find(ReloadStartEvents, Event) == ReloadStartEvents.end())
            return;

        if (const auto Player = RE::PlayerCharacter::GetSingleton())
            SetReloadSpeed(*Player);
    }
}
