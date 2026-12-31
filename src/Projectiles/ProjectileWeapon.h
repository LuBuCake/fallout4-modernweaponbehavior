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

#pragma once

#include "Config/WeaponConfig.h"

namespace ProjectileWeapon
{
    using Matcher = bool (*)(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance);

    [[nodiscard]] inline bool Uses(const RE::BGSObjectInstance& Weapon, Matcher Match)
    {
        if (!Weapon.object || !Weapon.object->Is(RE::ENUM_FORM_ID::kWEAP))
            return false;

        return Match(static_cast<RE::TESObjectWEAP*>(Weapon.object), static_cast<const RE::TESObjectWEAP::InstanceData*>(Weapon.instanceData.get()));
    }
}
