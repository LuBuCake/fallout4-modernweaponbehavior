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

#include "Ricochet.h"
#include "Core/CodeScan.h"
#include "Overpenetration.h"
#include "ProjectileFlags.h"
#include "ProjectileWeapon.h"
#include "Settings/Settings.h"
#include "VATSPlayback.h"

namespace
{
    constexpr REL::ID     PlayMuzzleFlashID{ 962811, 2236923 };
    constexpr REL::ID     ShowMuzzleFlashID{ 443664, 2237073 };
    constexpr REL::ID     On3DLoadedID{ 443664, 2237054 };
    constexpr std::size_t ShowMuzzleFlashScanSize = 0xAC;
    constexpr std::size_t On3DLoadedScanSize = 0x5DE;
    constexpr float       DamageMultiplier = 0.5f;
    constexpr float       SurfaceGap = 2.0f;
    constexpr std::array  CollisionRadii{ 2.0f, 5.0f, 10.0f };
    constexpr auto        InstantCast = static_cast<RE::MagicSystem::CastingSource>(4);

    struct Bounce
    {
        RE::NiPoint3                               Origin;
        RE::NiPoint3                               Direction;
        RE::ObjectRefHandle                        Shooter;
        RE::BGSProjectile*                         Base{ nullptr };
        RE::TESObjectWEAP*                         Weapon{ nullptr };
        RE::BSTSmartPointer<RE::TBO_InstanceData>  Instance;
        RE::TESAmmo*                               Ammo{ nullptr };
        std::uint32_t                              EquipIndex{ 0 };
        float                                      Power{ 1.0f };
        float                                      Scale{ 1.0f };
        bool                                       NoDamageOutsideCombat{ false };
        bool                                       InFlight{ false };
    };

    std::array<std::optional<std::uintptr_t>, 2> FlashCalls;

    [[nodiscard]] bool IsRelaunch(const RE::Projectile& Projectile)
    {
        return ProjectileFlags::Has(Projectile, ProjectileFlags::UsesOrigin) && (ProjectileWeapon::Uses(Projectile.weaponSource, WeaponConfig::MatchRicochet) ||
                                                                                   ProjectileWeapon::Uses(Projectile.weaponSource, WeaponConfig::MatchOverpenetration));
    }

    template <std::size_t Site>
    struct PlayMuzzleFlash
    {
        static void Thunk(RE::TESObjectREFR* Shooter, RE::Projectile* Projectile)
        {
            if (!IsRelaunch(*Projectile))
                Original(Shooter, Projectile);
        }

        inline static REL::Relocation<decltype(Thunk)> Original;
    };

    template <std::size_t Site>
    void HookMuzzleFlash()
    {
        if (FlashCalls[Site] && CodeScan::IsDirectCall(*FlashCalls[Site]))
            PlayMuzzleFlash<Site>::Original = REL::GetTrampoline().write_call<CodeScan::CallRel32Size>(*FlashCalls[Site], PlayMuzzleFlash<Site>::Thunk);
    }

    [[nodiscard]] const RE::Projectile::ImpactData* FindSurface(const RE::Projectile& Projectile)
    {
        for (const auto& Impact : Projectile.impacts)
        {
            if (Impact.backface)
                continue;

            const auto Collidee = Impact.collidee.get();

            if (!Collidee || !Collidee->Is(RE::ENUM_FORM_ID::kACHR))
                return &Impact;
        }

        return nullptr;
    }

    struct Reflection
    {
        RE::NiPoint3 Direction;
        RE::NiPoint3 Outward;
    };

    [[nodiscard]] std::optional<Reflection> Reflect(RE::NiPoint3 Direction, RE::NiPoint3 Normal)
    {
        if (Direction.Unitize() <= 0.0f || Normal.Unitize() <= 0.0f)
            return std::nullopt;

        const float Approach = Direction.Dot(Normal);

        return Reflection{ Direction - Normal * (2.0f * Approach), Approach > 0.0f ? Normal * -1.0f : Normal };
    }

    [[nodiscard]] float Clearance(const RE::Projectile& Projectile, const RE::BGSProjectile& Base)
    {
        if (Projectile.IsBeamProjectile())
            return SurfaceGap;

        const float Radius = Base.data.collisionRadius;
        const auto  Shape = std::ranges::find_if(CollisionRadii, [Radius](float ShapeRadius) { return Radius <= ShapeRadius; });

        return SurfaceGap + (Shape != CollisionRadii.end() ? *Shape : Radius);
    }

    void Launch(const Bounce& Bounce)
    {
        const auto Shooter = Bounce.Shooter.get();

        if (!Shooter || !Shooter->GetParentCell())
            return;

        const auto Actor = Shooter->As<RE::Actor>();

        RE::ProjectileLaunchData Data{
            .origin = Bounce.Origin,
            .contactNormal = {},
            .projectileBase = Bounce.Base,
            .shooter = Shooter.get(),
            .shooterCombatController = Actor ? Actor->combatController : nullptr,
            .fromWeapon = { Bounce.Weapon, Bounce.Instance.get() },
            .fromAmmo = Bounce.Ammo,
            .equipIndex = { Bounce.EquipIndex },
            .zAngle = std::atan2(Bounce.Direction.x, Bounce.Direction.y),
            .xAngle = std::asin(std::clamp(-Bounce.Direction.z, -1.0f, 1.0f)),
            .yAngle = 0.0f,
            .homingTarget = nullptr,
            .parentCell = Shooter->GetParentCell(),
            .spell = nullptr,
            .castingSource = InstantCast,
            .poison = nullptr,
            .area = 0,
            .power = DamageMultiplier,
            .scale = Bounce.Scale,
            .coneOfFireRadiusMult = 1.0f,
            .targetLimb = RE::BGSBodyPartDefs::LIMB_ENUM::kNone,
            .alwaysHit = false,
            .noDamageOutsideCombat = Bounce.NoDamageOutsideCombat,
            .autoAim = false,
            .useOrigin = true,
            .deferInitialization = false,
            .tracer = true,
            .forceConeOfFire = false,
            .intentionalMiss = false,
            .allow3D = true,
            .penetrates = false,
            .ignoreNearCollisions = false,
        };

        const auto Projectile = Overpenetration::Launch(Data);

        if (!Projectile)
            return;

        static_cast<RE::Projectile*>(Projectile.get())->power = Bounce.Power * DamageMultiplier;

        if (Settings::VerboseLog())
            REX::INFO("Ricochet: {} bounced", Bounce.InFlight ? "a projectile" : "the shot");
    }
}

namespace Ricochet
{
    void FindCalls()
    {
        FlashCalls[0] = CodeScan::FindDirectCall(ShowMuzzleFlashID.address(), PlayMuzzleFlashID.address(), ShowMuzzleFlashScanSize);

        if (On3DLoadedID.address() != ShowMuzzleFlashID.address())
            FlashCalls[1] = CodeScan::FindDirectCall(On3DLoadedID.address(), PlayMuzzleFlashID.address(), On3DLoadedScanSize);
    }

    void Install()
    {
        if (!FlashCalls[0])
            REX::WARN("Ricochet: no muzzle flash call found, the gun may flash again when a shot bounces");

        HookMuzzleFlash<0>();
        HookMuzzleFlash<1>();
        REX::INFO("Ricochet installed");
    }

    bool OnProcessImpacts(RE::Projectile& Projectile)
    {
        if (Projectile.impacts.empty() || Projectile.explosion || Projectile.spell || ProjectileFlags::Has(Projectile, ProjectileFlags::Bounced | ProjectileFlags::UsesOrigin))
            return false;

        if (!ProjectileWeapon::Uses(Projectile.weaponSource, WeaponConfig::MatchRicochet))
            return false;

        const auto Surface = FindSurface(Projectile);

        if (!Surface || VATSPlayback::Active())
            return false;

        Projectile.flags |= ProjectileFlags::Bounced;

        const bool Hitscan = ProjectileFlags::Has(Projectile, ProjectileFlags::Hitscan);
        const auto Reflected = Reflect(Hitscan ? Projectile.movementDirection : Projectile.velocity, Surface->normal);
        const auto Object = Projectile.GetObjectReference();

        if (!Reflected || !Object || !Object->Is(RE::ENUM_FORM_ID::kPROJ))
            return false;

        const auto Base = static_cast<RE::BGSProjectile*>(Object);

        F4SE::GetTaskInterface()->AddTask([Shot = Bounce{
                                               .Origin = Surface->location + Reflected->Outward * Clearance(Projectile, *Base),
                                               .Direction = Reflected->Direction,
                                               .Shooter = Projectile.shooter,
                                               .Base = Base,
                                               .Weapon = static_cast<RE::TESObjectWEAP*>(Projectile.weaponSource.object),
                                               .Instance = Projectile.weaponSource.instanceData,
                                               .Ammo = Projectile.ammoSource,
                                               .EquipIndex = Projectile.equipIndex.index,
                                               .Power = Projectile.power,
                                               .Scale = Projectile.scale,
                                               .NoDamageOutsideCombat = ProjectileFlags::Has(Projectile, ProjectileFlags::NoDamageOutsideCombat),
                                               .InFlight = !Hitscan,
                                           }] { Launch(Shot); });

        return true;
    }
}
