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

#include "ReloadBlock.h"
#include "Config/WeaponConfig.h"
#include "Core/EquippedWeapon.h"

namespace ReloadBlock
{
    bool Refuse(const RE::BSFixedString& Event)
    {
        static const std::array<RE::BSFixedString, 2> Reloads{ "reloadStart", "reloadReserveStart" };

        if (std::ranges::find(Reloads, Event) == Reloads.end())
            return false;

        const auto Weapon = Core::GetEquippedWeapon(RE::PlayerCharacter::GetSingleton());

        return Weapon && WeaponConfig::MatchBlockReload(Weapon->Base, Weapon->Instance);
    }
}
