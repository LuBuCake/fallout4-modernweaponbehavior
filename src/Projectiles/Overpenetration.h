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

namespace Overpenetration
{
    void FindCalls();
    void Install();

    [[nodiscard]] RE::NiPointer<RE::TESObjectREFR> Launch(RE::ProjectileLaunchData& Data);

    [[nodiscard]] bool RefusesImpact(RE::Projectile& Projectile, const RE::TESObjectREFR* Collidee);

    void OnImpact(RE::Projectile& Projectile, const RE::TESObjectREFR* Collidee);

    [[nodiscard]] bool HasLanded(const RE::Projectile& Projectile);

    [[nodiscard]] bool OnProcessImpacts(RE::Projectile& Projectile);

    void LetStick(RE::Projectile& Projectile);
}
