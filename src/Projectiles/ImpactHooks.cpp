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

#include "ImpactHooks.h"
#include "Core/CodeScan.h"
#include "InstantHit.h"
#include "Overpenetration.h"
#include "Ricochet.h"

namespace
{
    constexpr std::size_t   ProcessImpactsIndex = 0xD0;
    constexpr std::size_t   InitializeImplIndex = 0xE2;
    constexpr std::size_t   AddImpactIndex = 0xE4;
    constexpr std::size_t   Handle3DLoadedIndex = 0xE8;
    constexpr std::uint32_t NoImpact = 0xFFFFFFFF;

    struct InitializeArrow
    {
        static void Thunk(RE::Projectile* Projectile)
        {
            Original(Projectile);
            InstantHit::Enable(*Projectile);
        }

        inline static REL::Relocation<decltype(Thunk)> Original;
    };

    struct LoadedArrow
    {
        static void Thunk(RE::Projectile* Projectile)
        {
            Original(Projectile);
            InstantHit::Enable(*Projectile);
        }

        inline static REL::Relocation<decltype(Thunk)> Original;
    };

    template <class ProjectileClass>
    struct AddImpact
    {
        static std::uint32_t Thunk(RE::Projectile* Projectile, const RE::Projectile::ImpactCreation& Impact)
        {
            if (Overpenetration::RefusesImpact(*Projectile, Impact.collidee))
                return NoImpact;

            if constexpr (std::same_as<ProjectileClass, RE::ArrowProjectile>)
            {
                if (Overpenetration::HasLanded(*Projectile))
                    return NoImpact;
            }

            const auto Index = Original(Projectile, Impact);

            if (Index == NoImpact)
                return Index;

            Overpenetration::OnImpact(*Projectile, Impact.collidee);

            if constexpr (std::same_as<ProjectileClass, RE::ArrowProjectile>)
                InstantHit::OnImpact(*Projectile);

            return Index;
        }

        inline static REL::Relocation<decltype(Thunk)> Original;
    };

    template <class ProjectileClass>
    struct ProcessImpacts
    {
        static bool Thunk(RE::Projectile* Projectile)
        {
            const bool Bounced = Ricochet::OnProcessImpacts(*Projectile);

            if constexpr (std::derived_from<ProjectileClass, RE::MissileProjectile>)
            {
                const bool Continued = !Bounced && Overpenetration::OnProcessImpacts(*Projectile);

                if constexpr (std::same_as<ProjectileClass, RE::ArrowProjectile>)
                    Overpenetration::LetStick(*Projectile);

                if (Bounced || (Continued && !std::same_as<ProjectileClass, RE::ArrowProjectile>))
                    static_cast<RE::MissileProjectile*>(Projectile)->impactResult = RE::ImpactResult::kDestroy;
            }

            return Original(Projectile);
        }

        inline static REL::Relocation<decltype(Thunk)> Original;
    };

    template <class ProjectileClass>
    [[nodiscard]] bool VtableMatches(std::string_view ExpectedClassName)
    {
        const auto ClassName = CodeScan::VtableClassName(REL::Relocation<std::uintptr_t>{ ProjectileClass::VTABLE[0] }.address());

        if (ClassName == ExpectedClassName)
            return true;

        REX::ERROR("The vtable of {} points at '{}'. Overpenetration, ricochet and instant hit disabled.", ExpectedClassName, ClassName);

        return false;
    }

    template <class ProjectileClass>
    void Hook()
    {
        REL::Relocation<std::uintptr_t> Vtable{ ProjectileClass::VTABLE[0] };

        AddImpact<ProjectileClass>::Original = Vtable.write_vfunc(AddImpactIndex, AddImpact<ProjectileClass>::Thunk);
        ProcessImpacts<ProjectileClass>::Original = Vtable.write_vfunc(ProcessImpactsIndex, ProcessImpacts<ProjectileClass>::Thunk);

        if constexpr (std::same_as<ProjectileClass, RE::ArrowProjectile>)
        {
            InitializeArrow::Original = Vtable.write_vfunc(InitializeImplIndex, InitializeArrow::Thunk);
            LoadedArrow::Original = Vtable.write_vfunc(Handle3DLoadedIndex, LoadedArrow::Thunk);
        }
    }
}

namespace ImpactHooks
{
    bool Install()
    {
        if (!VtableMatches<RE::BeamProjectile>(".?AVBeamProjectile@@") || !VtableMatches<RE::MissileProjectile>(".?AVMissileProjectile@@") ||
            !VtableMatches<RE::ArrowProjectile>(".?AVArrowProjectile@@"))
        {
            return false;
        }

        Hook<RE::BeamProjectile>();
        Hook<RE::MissileProjectile>();
        Hook<RE::ArrowProjectile>();

        return true;
    }
}
