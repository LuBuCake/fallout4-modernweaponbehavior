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

#include "ViewmodelWalls.h"
#include "Config/WeaponConfig.h"
#include "Core/EquippedWeapon.h"
#include "Settings/Settings.h"
#include "Viewmodel/ViewmodelMotion.h"
#include "Viewmodel/ViewmodelSituation.h"

namespace
{
    using ViewmodelMath::Spring;

    constexpr std::array SolidLayers{ RE::COL_LAYER::kStatic, RE::COL_LAYER::kAnimStatic, RE::COL_LAYER::kTransparent, RE::COL_LAYER::kTrees, RE::COL_LAYER::kProps,
        RE::COL_LAYER::kTerrain, RE::COL_LAYER::kTrap, RE::COL_LAYER::kGround, RE::COL_LAYER::kDebrisLarge, RE::COL_LAYER::kClutterLarge };

    constexpr std::ptrdiff_t PickFilterInfoOffset = 0x0C;
    constexpr std::ptrdiff_t BodyFilterInfoOffset = 0x44;
    constexpr std::uint32_t  LayerBits = 0x7F;

    constexpr std::size_t RayPasses = 8;
    constexpr float       RayStep = 0.5f;
    constexpr float       FarthestCamera = 400.0f;

    constexpr std::array<std::pair<float, float>, 3> RayEnds{ { { 0.0f, 0.0f }, { 8.0f, -8.0f }, { 8.0f, 0.0f } } };

    constexpr float HandReach = 34.0f;
    constexpr float UnknownLength = 25.0f;
    constexpr float LongestLength = 150.0f;
    constexpr float MeasureSeconds = 1.0f;

    constexpr float QuickFrequency = 22.0f;
    constexpr float SmoothFrequency = 6.0f;
    constexpr float Damping = 0.9f;
    constexpr float AmountSeconds = 0.08f;
    constexpr float MaximumDelta = 0.1f;

    Spring Overlap;
    float  Amount{ 0.0f };
    bool   Running{ false };
    bool   WasNear{ false };

    bool                             SeenWeapon{ false };
    RE::TESObjectWEAP*               LastBase{ nullptr };
    RE::TESObjectWEAP::InstanceData* LastInstance{ nullptr };
    std::uint32_t                    LastGeneration{ 0 };
    float                            Length{ UnknownLength };
    float                            SinceMeasure{ 0.0f };

    std::optional<WeaponConfig::WallProximityRule> Rule;

    template <class T>
    [[nodiscard]] T& At(const void* Object, std::ptrdiff_t Offset)
    {
        return *reinterpret_cast<T*>(reinterpret_cast<std::uintptr_t>(Object) + Offset);
    }

    [[nodiscard]] std::optional<float> MeasureLength(const RE::PlayerCharacter* Player, const Core::EquippedWeapon& Weapon)
    {
        static const RE::BSFixedString                WeaponBone{ "Weapon" };
        static const std::array<RE::BSFixedString, 2> MuzzleNodes{ "ProjectileNode", "P-ProjectileNode" };

        const auto Root = Player->firstPerson3D.get();
        const auto Hand = Root ? Root->GetObjectByName(WeaponBone) : nullptr;

        if (!Hand)
            return std::nullopt;

        const RE::NiAVObject* Muzzle = Weapon.Data ? Weapon.Data->fireNode : nullptr;

        for (const auto& Name : MuzzleNodes)
        {
            if (!Muzzle)
                Muzzle = Root->GetObjectByName(Name);
        }

        if (!Muzzle)
            return std::nullopt;

        const auto  Apart = Muzzle->world.translate - Hand->world.translate;
        const float Measured = std::sqrt(Apart.x * Apart.x + Apart.y * Apart.y + Apart.z * Apart.z);

        return Measured < LongestLength ? std::optional{ Measured } : std::nullopt;
    }

    void UpdateWeapon(RE::PlayerCharacter* Player, float Delta)
    {
        std::optional<Core::EquippedWeapon> Weapon;

        if (!Core::TryGetEquippedWeapon(Player, Weapon))
            return;

        const auto Base = Weapon ? Weapon->Base : nullptr;
        const auto Instance = Weapon ? Weapon->Instance : nullptr;
        const bool Changed = !SeenWeapon || Base != LastBase || Instance != LastInstance || LastGeneration != WeaponConfig::Generation();
        SinceMeasure += Delta;

        if (!Changed && SinceMeasure < MeasureSeconds)
            return;

        SinceMeasure = 0.0f;

        if (Changed)
        {
            SeenWeapon = true;
            LastBase = Base;
            LastInstance = Instance;
            LastGeneration = WeaponConfig::Generation();
            Rule = WeaponConfig::MatchWallProximity(Base, Instance);
        }

        const auto  Measured = Weapon ? MeasureLength(Player, *Weapon) : std::nullopt;
        const float Before = Length;
        Length = Rule && Rule->Length ? *Rule->Length : Measured.value_or(UnknownLength);

        if (Settings::VerboseLog() && (Changed || std::abs(Length - Before) > 1.0f))
            REX::INFO("Wall proximity: {:08X} {}", Base ? Base->GetFormID() : 0u,
                !Rule ? "is excluded"s : std::format("is {:.1f} units long ({})", Length, Rule->Length ? "JSON" : Measured ? "measured" : "no muzzle found"));
    }

    [[nodiscard]] bool Solid(const RE::hknpBody* Body)
    {
        const auto Layer = Body ? At<std::uint32_t>(Body, BodyFilterInfoOffset) & LayerBits : 0u;

        return std::ranges::any_of(SolidLayers, [Layer](RE::COL_LAYER Each) { return static_cast<std::uint32_t>(Each) == Layer; });
    }

    [[nodiscard]] float FreeFraction(RE::TESObjectCELL* Cell, const RE::NiPoint3& From, const RE::NiPoint3& To, float RayLength)
    {
        const auto Way = To - From;
        float      Start = 0.0f;

        for (std::size_t Pass = 0; Pass < RayPasses && Start < 1.0f; ++Pass)
        {
            RE::bhkPickData Pick;

            Pick.SetStartEnd(From + Way * Start, To);
            At<std::uint32_t>(std::addressof(Pick), PickFilterInfoOffset) = static_cast<std::uint32_t>(RE::COL_LAYER::kCharController);

            (void)Cell->Pick(Pick);

            if (!Pick.HasHit())
                return 1.0f;

            const float Hit = Start + (1.0f - Start) * Pick.GetHitFraction();

            if (Solid(Pick.GetBody()))
                return Hit;

            Start = Hit + RayStep / RayLength;
        }

        return 1.0f;
    }

    [[nodiscard]] float MeasureOverlap(RE::PlayerCharacter* Player)
    {
        const auto Cell = Player->GetParentCell();
        const auto Camera = RE::PlayerCamera::GetSingleton();
        const auto Root = Camera ? Camera->cameraRoot.get() : nullptr;

        if (!Cell || !Root)
            return 0.0f;

        const auto  Eye = Root->world.translate;
        const auto  Apart = Eye - Player->data.location;
        const float Reach = HandReach + Length + Settings::WallProximityDistance();

        if (Apart.x * Apart.x + Apart.y * Apart.y + Apart.z * Apart.z > FarthestCamera * FarthestCamera)
            return 0.0f;

        const float SineYaw = std::sin(Player->data.angle.z);
        const float CosineYaw = std::cos(Player->data.angle.z);
        const float SinePitch = std::sin(Player->data.angle.x);
        const float CosinePitch = std::cos(Player->data.angle.x);

        const RE::NiPoint3 Ahead{ SineYaw * CosinePitch, CosineYaw * CosinePitch, -SinePitch };
        const RE::NiPoint3 Right{ CosineYaw, -SineYaw, 0.0f };
        const RE::NiPoint3 Up{ SineYaw * SinePitch, CosineYaw * SinePitch, CosinePitch };

        float Free = 1.0f;

        for (const auto& [Side, Height] : RayEnds)
            Free = (std::min)(Free, FreeFraction(Cell, Eye, Eye + Ahead * Reach + Right * Side + Up * Height, Reach));

        return Reach * (1.0f - Free);
    }

    [[nodiscard]] float WantedAmount(RE::PlayerCharacter* Player)
    {
        using ViewmodelSituation::Situation;

        if (!Rule)
            return 0.0f;

        switch (ViewmodelSituation::Of(Player))
        {
            case Situation::Free:
                return 1.0f;
            case Situation::Aiming:
                return Settings::WallProximityAiming();
            case Situation::Sprinting:
                return Settings::WallProximitySprinting();
            case Situation::Reloading:
                return Settings::WallProximityReloading();
            case Situation::Inspecting:
                return Settings::WallProximityInspecting();
            case Situation::Hidden:
                return 0.0f;
        }

        return 0.0f;
    }

    void LogNear(float Wanted)
    {
        const bool Near = Wanted > 0.0f;

        if (Near != WasNear && Settings::VerboseLog())
            REX::INFO("Wall proximity: {}", Near ? std::format("the weapon reaches {:.1f} units into something", Wanted) : "clear"s);

        WasNear = Near;
    }
}

namespace ViewmodelWalls
{
    void Tick(RE::PlayerCharacter* Player, float Delta)
    {
        if (!Player || !Settings::WallProximity() || Player->Is3rdPersonVisible())
        {
            if (Running)
                Reset();

            return;
        }

        if (Delta <= 0.0f)
            return;

        Running = true;
        Delta = (std::min)(Delta, MaximumDelta);
        UpdateWeapon(Player, Delta);

        const float WantedNow = WantedAmount(Player);
        Amount += (WantedNow - Amount) * (1.0f - std::exp(-Delta / AmountSeconds));

        const float Wanted = WantedNow > 0.0f ? MeasureOverlap(Player) : 0.0f;
        LogNear(Wanted);
        Overlap.Step(Wanted, std::lerp(QuickFrequency, SmoothFrequency, Settings::WallProximitySmoothness()), Damping, Delta);

        ViewmodelMotion::Set(ViewmodelMotion::Layer::Walls, ViewmodelMath::NearWall((std::max)(Overlap.Position, 0.0f) * Amount, Settings::WallProximityPullBack(),
            { Settings::WallProximityRaise(), Settings::WallProximityTilt(), -Settings::WallProximityTurn() }));
    }

    void Reset()
    {
        Overlap = {};
        Amount = 0.0f;
        Running = false;
        WasNear = false;
        SeenWeapon = false;
        LastBase = nullptr;
        LastInstance = nullptr;
        Length = UnknownLength;
        SinceMeasure = 0.0f;
        Rule.reset();
        ViewmodelMotion::Set(ViewmodelMotion::Layer::Walls, {});
    }
}
