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

#include "InstantHit.h"
#include "ProjectileFlags.h"
#include "ProjectileWeapon.h"
#include "Settings/Settings.h"
#include "VATSPlayback.h"

namespace InstantHit
{
    void Enable(RE::Projectile& Projectile)
    {
        if (Projectile.spell || !Projectile.impacts.empty() || VATSPlayback::Active() ||
            !ProjectileWeapon::Uses(Projectile.weaponSource, WeaponConfig::MatchInstantHit))
        {
            return;
        }

        Projectile.flags |= ProjectileFlags::Hitscan;
        Projectile.flags &= ~ProjectileFlags::Penetrates;
    }

    void OnImpact(RE::Projectile& Projectile)
    {
        if (!ProjectileFlags::Has(Projectile, ProjectileFlags::Hitscan))
            return;

        Projectile.movementDirection.Unitize();

        if (Settings::VerboseLog())
            REX::INFO("Instant hit: the shot landed at {:.0f} units", Projectile.distanceMoved);
    }
}
