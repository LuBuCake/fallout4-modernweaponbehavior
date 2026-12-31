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

namespace ProjectileFlags
{
    inline constexpr std::uint64_t Hitscan = 1ull << 0;
    inline constexpr std::uint64_t NoDamageOutsideCombat = 1ull << 33;
    inline constexpr std::uint64_t UsesOrigin = 1ull << 29;
    inline constexpr std::uint64_t Penetrates = 1ull << 38;
    inline constexpr std::uint64_t Pierced = 1ull << 61;
    inline constexpr std::uint64_t Bounced = 1ull << 62;
    inline constexpr std::uint64_t Overpenetrates = 1ull << 63;

    [[nodiscard]] inline bool Has(const RE::Projectile& Projectile, std::uint64_t Flag)
    {
        return (Projectile.flags & Flag) != 0;
    }
}
