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

#include "ViewmodelSituation.h"
#include "Core/GunState.h"
#include "Hooks/ClipGeneratorHook.h"
#include "Sprint/Slide.h"

namespace
{
    constexpr std::uint16_t SprintingBit = 0x100;

    constexpr std::array<std::string_view, 4> InspectClips{ "MWB_WPNInspect"sv, "MWB_WPNInspectEmpty"sv, "MWB_WPNAmmoCheck"sv, "MWB_WPNAmmoCheckEmpty"sv };
}

namespace ViewmodelSituation
{
    Situation Of(RE::PlayerCharacter* Player)
    {
        static const RE::BSFixedString PipboyMenu{ "PipboyMenu" };
        const auto                     UI = RE::UI::GetSingleton();

        if (!Player->GetWeaponMagicDrawn() || (UI && UI->GetMenuOpen(PipboyMenu)))
            return Situation::Hidden;

        const auto State = Core::GetGunState(Player);

        if (State == RE::GUN_STATE::kSighted || State == RE::GUN_STATE::kFireSighted)
            return Situation::Aiming;

        if (Slide::Active() || (static_cast<std::uint16_t>(Player->moveMode) & SprintingBit) != 0)
            return Situation::Sprinting;

        if (State == RE::GUN_STATE::kReloading || State == RE::GUN_STATE::kThrowing || Player->meleeAttackState != 0)
            return Situation::Reloading;

        return Hooks::FindActiveClip(InspectClips) ? Situation::Inspecting : Situation::Free;
    }
}
