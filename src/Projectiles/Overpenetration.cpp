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

#include "Overpenetration.h"
#include "Core/CodeScan.h"
#include "ProjectileFlags.h"
#include "ProjectileWeapon.h"
#include "Settings/Settings.h"
#include "VATSPlayback.h"

namespace
{
    using LaunchSignature = RE::ObjectRefHandle* (*)(RE::ObjectRefHandle*, RE::ProjectileLaunchData&);

    constexpr REL::ID     LaunchID{ 1452334, 2236958 };
    constexpr std::size_t FireScanSize = 0xC00;

    constexpr float       PassGap = 2.0f;
    constexpr float       SpentRange = -1.0f;
    constexpr auto        InstantCast = static_cast<RE::MagicSystem::CastingSource>(4);
    constexpr std::size_t PassesKept = 32;
    constexpr std::size_t MostActors = 3;

    using Passed = std::vector<RE::ObjectRefHandle>;

    struct Pass
    {
        RE::ObjectRefHandle Self;
        RE::ObjectRefHandle Previous;
        Passed              Actors;
    };

    struct Continuation
    {
        RE::NiPoint3                              Origin;
        RE::NiPoint3                              Direction;
        RE::ObjectRefHandle                       Shooter;
        RE::ObjectRefHandle                       Previous;
        RE::BGSProjectile*                        Base{ nullptr };
        RE::TESObjectWEAP*                        Weapon{ nullptr };
        RE::BSTSmartPointer<RE::TBO_InstanceData> Instance;
        RE::TESAmmo*                              Ammo{ nullptr };
        std::uint32_t                             EquipIndex{ 0 };
        float                                     Power{ 1.0f };
        float                                     Scale{ 1.0f };
        bool                                      NoDamageOutsideCombat{ false };
        Passed                                    Actors;
    };

    std::optional<std::uintptr_t>    LaunchCall;
    thread_local bool                Launching = false;
    thread_local const Continuation* LaunchShot = nullptr;
    std::mutex                       PassesLock;
    std::vector<Pass>                Passes;

    [[nodiscard]] bool Contains(const Passed& Actors, const RE::TESObjectREFR* Collidee)
    {
        return std::ranges::any_of(Actors, [Collidee](const RE::ObjectRefHandle& Actor) { return Actor.get().get() == Collidee; });
    }

    void Remember(const RE::ObjectRefHandle& Self, const Continuation& Shot)
    {
        const std::scoped_lock Guard{ PassesLock };

        std::erase_if(Passes, [](const Pass& Entry) { return !Entry.Self.get(); });

        if (Passes.size() >= PassesKept)
            Passes.erase(Passes.begin());

        Passes.push_back({ Self, Shot.Previous, Shot.Actors });
    }

    [[nodiscard]] Passed PassedBy(const RE::Projectile& Projectile)
    {
        const std::scoped_lock Guard{ PassesLock };

        const auto Entry = std::ranges::find_if(Passes, [&Projectile](const Pass& Candidate) { return Candidate.Self.get().get() == &Projectile; });

        return Entry != Passes.end() ? Entry->Actors : Passed{};
    }

    [[nodiscard]] RE::ObjectRefHandle PreviousOf(const RE::Projectile& Projectile)
    {
        if (LaunchShot)
            return LaunchShot->Previous;

        const std::scoped_lock Guard{ PassesLock };

        const auto Entry = std::ranges::find_if(Passes, [&Projectile](const Pass& Candidate) { return Candidate.Self.get().get() == &Projectile; });

        return Entry != Passes.end() ? Entry->Previous : RE::ObjectRefHandle{};
    }

    void RemovePrevious(const RE::Projectile& Projectile)
    {
        if (const auto Previous = PreviousOf(Projectile).get())
            static_cast<RE::Projectile*>(Previous.get())->range = SpentRange;
    }

    [[nodiscard]] const RE::Projectile::ImpactData* FirstImpact(const RE::Projectile& Projectile)
    {
        const auto Impact = std::ranges::find_if(Projectile.impacts, [](const RE::Projectile::ImpactData& Candidate) { return !Candidate.backface; });

        return Impact != Projectile.impacts.end() ? &*Impact : nullptr;
    }

    void Continue(const Continuation& Shot);

    template <class Function>
    RE::ObjectRefHandle* LaunchThrough(const Function& Target, RE::ObjectRefHandle* Handle, RE::ProjectileLaunchData& Data)
    {
        if (Data.penetrates || !ProjectileWeapon::Uses(Data.fromWeapon, WeaponConfig::MatchOverpenetration))
            return Target(Handle, Data);

        Data.penetrates = true;
        Launching = true;

        const auto Result = Target(Handle, Data);

        Launching = false;
        Data.penetrates = false;

        if (const auto Reference = Result->get())
            static_cast<RE::Projectile*>(Reference.get())->flags |= ProjectileFlags::Overpenetrates;

        return Result;
    }

    struct FireLaunch
    {
        static RE::ObjectRefHandle* Thunk(RE::ObjectRefHandle* Handle, RE::ProjectileLaunchData& Data)
        {
            return LaunchThrough(Original, Handle, Data);
        }

        inline static REL::Relocation<decltype(Thunk)> Original;
    };
}

namespace Overpenetration
{
    void FindCalls()
    {
        LaunchCall = CodeScan::FindDirectCall(REL::Relocation<std::uintptr_t>{ RE::ID::TESObjectWEAP::Fire }.address(), LaunchID.address(), FireScanSize);
    }

    void Install()
    {
        if (!LaunchCall || !CodeScan::IsDirectCall(*LaunchCall))
        {
            REX::ERROR("Overpenetration: no projectile launch call in TESObjectWEAP::Fire. Disabled.");
            return;
        }

        FireLaunch::Original = REL::GetTrampoline().write_call<CodeScan::CallRel32Size>(*LaunchCall, FireLaunch::Thunk);
        REX::INFO("Overpenetration installed");
    }

    RE::NiPointer<RE::TESObjectREFR> Launch(RE::ProjectileLaunchData& Data)
    {
        static REL::Relocation<LaunchSignature> GameLaunch{ LaunchID };

        RE::ObjectRefHandle Handle;

        return LaunchThrough(GameLaunch, &Handle, Data)->get();
    }

    bool RefusesImpact(RE::Projectile& Projectile, const RE::TESObjectREFR* Collidee)
    {
        if (Launching)
        {
            Projectile.flags |= ProjectileFlags::Overpenetrates;

            if (LaunchShot && Contains(LaunchShot->Actors, Collidee))
                return true;
        }

        if (!ProjectileFlags::Has(Projectile, ProjectileFlags::Overpenetrates))
            return false;

        if (Collidee && ProjectileFlags::Has(Projectile, ProjectileFlags::UsesOrigin) && Contains(PassedBy(Projectile), Collidee))
            return true;

        return !Projectile.impacts.empty() && !ProjectileFlags::Has(Projectile, ProjectileFlags::Penetrates);
    }

    void OnImpact(RE::Projectile& Projectile, const RE::TESObjectREFR* Collidee)
    {
        if (!ProjectileFlags::Has(Projectile, ProjectileFlags::Overpenetrates))
            return;

        if (ProjectileFlags::Has(Projectile, ProjectileFlags::UsesOrigin))
            RemovePrevious(Projectile);

        if (!Collidee || !Collidee->Is(RE::ENUM_FORM_ID::kACHR))
        {
            Projectile.flags &= ~ProjectileFlags::Penetrates;
            return;
        }

        if (Projectile.impacts.size() > 1 && Settings::VerboseLog())
            REX::INFO("Overpenetration: the shot went through a target");
    }

    bool HasLanded(const RE::Projectile& Projectile)
    {
        return ProjectileFlags::Has(Projectile, ProjectileFlags::Overpenetrates) && !Projectile.impacts.empty();
    }

    void LetStick(RE::Projectile& Projectile)
    {
        if (HasLanded(Projectile))
            Projectile.flags &= ~ProjectileFlags::Penetrates;
    }

    bool OnProcessImpacts(RE::Projectile& Projectile)
    {
        constexpr auto Done = ProjectileFlags::Pierced | ProjectileFlags::Bounced;

        if (Launching)
            Projectile.flags |= ProjectileFlags::Overpenetrates;

        const auto Impact = FirstImpact(Projectile);
        const auto Collidee = Impact ? Impact->collidee.get() : nullptr;

        if (!Collidee || !Collidee->Is(RE::ENUM_FORM_ID::kACHR) || !ProjectileWeapon::Uses(Projectile.weaponSource, WeaponConfig::MatchOverpenetration))
            return false;

        if (Settings::VerboseLog())
            REX::INFO("Overpenetration: a projectile hit an actor (flags {:X}, explosion {}, spell {}, in V.A.T.S. {})", Projectile.flags,
                      Projectile.explosion != nullptr, Projectile.spell != nullptr, VATSPlayback::Active());

        if (!ProjectileFlags::Has(Projectile, ProjectileFlags::Overpenetrates) || ProjectileFlags::Has(Projectile, Done) || Projectile.explosion || Projectile.spell ||
            VATSPlayback::Active())
        {
            return false;
        }

        auto Direction = ProjectileFlags::Has(Projectile, ProjectileFlags::Hitscan) ? Projectile.movementDirection : Projectile.velocity;
        const auto Object = Projectile.GetObjectReference();

        if (Direction.Unitize() <= 0.0f || !Object || !Object->Is(RE::ENUM_FORM_ID::kPROJ))
            return false;

        Projectile.flags |= ProjectileFlags::Pierced;

        auto Actors = ProjectileFlags::Has(Projectile, ProjectileFlags::UsesOrigin) ? PassedBy(Projectile) : Passed{};
        Actors.push_back(Impact->collidee);

        if (Actors.size() >= MostActors)
            return false;

        F4SE::GetTaskInterface()->AddTask([Shot = Continuation{
                                               .Origin = Impact->location + Direction * PassGap,
                                               .Direction = Direction,
                                               .Shooter = Projectile.shooter,
                                               .Previous = Projectile.GetHandle(),
                                               .Base = static_cast<RE::BGSProjectile*>(Object),
                                               .Weapon = static_cast<RE::TESObjectWEAP*>(Projectile.weaponSource.object),
                                               .Instance = Projectile.weaponSource.instanceData,
                                               .Ammo = Projectile.ammoSource,
                                               .EquipIndex = Projectile.equipIndex.index,
                                               .Power = Projectile.power,
                                               .Scale = Projectile.scale,
                                               .NoDamageOutsideCombat = ProjectileFlags::Has(Projectile, ProjectileFlags::NoDamageOutsideCombat),
                                               .Actors = std::move(Actors),
                                           }] { Continue(Shot); });

        return true;
    }
}

namespace
{
    void Continue(const Continuation& Shot)
    {
        const auto Shooter = Shot.Shooter.get();

        if (!Shooter || !Shooter->GetParentCell())
            return;

        const auto Actor = Shooter->As<RE::Actor>();

        RE::ProjectileLaunchData Data{
            .origin = Shot.Origin,
            .contactNormal = {},
            .projectileBase = Shot.Base,
            .shooter = Shooter.get(),
            .shooterCombatController = Actor ? Actor->combatController : nullptr,
            .fromWeapon = { Shot.Weapon, Shot.Instance.get() },
            .fromAmmo = Shot.Ammo,
            .equipIndex = { Shot.EquipIndex },
            .zAngle = std::atan2(Shot.Direction.x, Shot.Direction.y),
            .xAngle = std::asin(std::clamp(-Shot.Direction.z, -1.0f, 1.0f)),
            .yAngle = 0.0f,
            .homingTarget = nullptr,
            .parentCell = Shooter->GetParentCell(),
            .spell = nullptr,
            .castingSource = InstantCast,
            .poison = nullptr,
            .area = 0,
            .power = Shot.Power,
            .scale = Shot.Scale,
            .coneOfFireRadiusMult = 1.0f,
            .targetLimb = RE::BGSBodyPartDefs::LIMB_ENUM::kNone,
            .alwaysHit = false,
            .noDamageOutsideCombat = Shot.NoDamageOutsideCombat,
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

        LaunchShot = &Shot;
        const auto Result = Overpenetration::Launch(Data);
        LaunchShot = nullptr;

        if (!Result)
            return;

        static_cast<RE::Projectile*>(Result.get())->power = Shot.Power;
        Remember(Result->GetHandle(), Shot);

        if (Settings::VerboseLog())
            REX::INFO("Overpenetration: a projectile went through a target");
    }
}
