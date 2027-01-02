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

namespace Settings
{
    enum class Option
    {
        VerboseLog,
        BulletInChamber,
        BulletInChamberTacticalOnly,
        DropUnspentAmmo,
        ManualReload,
        SlideLock,
        WeaponHUD,
        AmmoCheckEveryGun,
        ThirdPersonSprintFOV,
        AimWobbleVanillaScopes,
        AimWobble3DScopes,
        AimWobbleNoScope,
        HoldBlock,
        FireWhileSprinting,
        FusionCharge,
        SemiAutoHold,
        SightedFireJiggle,
        FullEquipOnSwitch,
        TacticalSprint,
        Slide,
        TacticalSprintSpeed,
        TacticalSprintActionPoints,
        TacticalSprintAnimation,
        SlideDuration,
        SlideCommittedTime,
        SlideSpeed,
        SlideSlopeSpeed,
        SlideUphillGrace,
        SlideSteerResistance,
        TacticalSprintOnlyDrains,
        TacticalSprintRegen,
        HoldBreathCenters,
        ViewmodelZoomMatchesWorld,
        CrouchCollision,
        WeaponHUDAlwaysVisible,
        ViewmodelInertia,
        ViewmodelInertiaTurning,
        ViewmodelInertiaMovement,
        ViewmodelInertiaAiming,
        ViewmodelInertiaSmoothness,
        ViewmodelInertiaFalling,
        ViewmodelInertiaSprinting,
        ViewmodelInertiaReloading,
        ViewmodelInertiaInspecting,
        ViewmodelInertiaTurningTilt,
        ViewmodelInertiaMovementTilt,
        WallProximity,
        WallProximityDistance,
        WallProximityPullBack,
        WallProximityRaise,
        WallProximityTurn,
        WallProximityTilt,
        WallProximityAiming,
        WallProximitySprinting,
        WallProximityReloading,
        WallProximityInspecting,
        WallProximitySmoothness,
        HitReaction,
        HitReactionPush,
        HitReactionRotation,
        HitReactionTilt,
        HitReactionWeakest,
        HitReactionExplosions,
        HitReactionShake,
        HitReactionBlocking,
        HitReactionPowerArmor,
        HitReactionAiming,
        HitReactionSprinting,
        HitReactionReloading,
        HitReactionInspecting,
        HitReactionSmoothness,
        VanillaTurning,
        VanillaTurningAiming,
        VanillaStopping,
        VanillaCrouching,
        VanillaJumping,
        VanillaGunDown,
        WallProximityCrouched,
        Lean,
        LeanToggle,
        LeanAutomatic,
        LeanReplacesVanilla,
        LeanDistance,
        LeanAngle,
        LeanSmoothness,

        Count
    };

    struct Range
    {
        float Minimum{ 0.0f };
        float Maximum{ 0.0f };
    };

    void Load();

    [[nodiscard]] bool IsToggle(Option Which);

    [[nodiscard]] bool GetToggle(Option Which);

    [[nodiscard]] bool DefaultToggle(Option Which);

    void SetToggle(Option Which, bool Value);

    [[nodiscard]] float GetNumber(Option Which);

    [[nodiscard]] float DefaultNumber(Option Which);

    [[nodiscard]] Range NumberRange(Option Which);

    void SetNumber(Option Which, float Value);

    void Save();

    [[nodiscard]] bool VerboseLog();

    [[nodiscard]] bool BulletInChamber();

    [[nodiscard]] bool BulletInChamberTacticalOnly();

    [[nodiscard]] bool DropUnspentAmmo();

    [[nodiscard]] bool ManualReload();

    [[nodiscard]] bool SlideLock();

    [[nodiscard]] bool WeaponHUD();

    [[nodiscard]] bool WeaponHUDAlwaysVisible();

    [[nodiscard]] bool AmmoCheckEveryGun();

    [[nodiscard]] bool ThirdPersonSprintFOV();

    [[nodiscard]] bool AimWobbleVanillaScopes();

    [[nodiscard]] bool AimWobble3DScopes();

    [[nodiscard]] bool AimWobbleNoScope();

    [[nodiscard]] bool HoldBlock();

    [[nodiscard]] bool FireWhileSprinting();

    [[nodiscard]] bool FusionCharge();

    [[nodiscard]] bool SemiAutoHold();

    [[nodiscard]] bool SightedFireJiggle();

    [[nodiscard]] bool FullEquipOnSwitch();

    [[nodiscard]] bool TacticalSprint();

    [[nodiscard]] bool Slide();

    [[nodiscard]] float TacticalSprintSpeed();

    [[nodiscard]] float TacticalSprintActionPoints();

    [[nodiscard]] float TacticalSprintAnimation();

    [[nodiscard]] float SlideDuration();

    [[nodiscard]] float SlideCommittedTime();

    [[nodiscard]] float SlideSpeed();

    [[nodiscard]] float SlideSlopeSpeed();

    [[nodiscard]] float SlideUphillGrace();

    [[nodiscard]] float SlideSteerResistance();

    [[nodiscard]] bool TacticalSprintOnlyDrains();

    [[nodiscard]] float TacticalSprintRegen();

    [[nodiscard]] bool HoldBreathCenters();

    [[nodiscard]] bool ViewmodelZoomMatchesWorld();

    [[nodiscard]] bool CrouchCollision();

    [[nodiscard]] bool ViewmodelInertia();

    [[nodiscard]] float ViewmodelInertiaTurning();

    [[nodiscard]] float ViewmodelInertiaMovement();

    [[nodiscard]] float ViewmodelInertiaAiming();

    [[nodiscard]] float ViewmodelInertiaSmoothness();

    [[nodiscard]] float ViewmodelInertiaFalling();

    [[nodiscard]] float ViewmodelInertiaSprinting();

    [[nodiscard]] float ViewmodelInertiaReloading();

    [[nodiscard]] float ViewmodelInertiaInspecting();

    [[nodiscard]] float ViewmodelInertiaTurningTilt();

    [[nodiscard]] float ViewmodelInertiaMovementTilt();

    [[nodiscard]] bool WallProximity();

    [[nodiscard]] float WallProximityDistance();

    [[nodiscard]] float WallProximityPullBack();

    [[nodiscard]] float WallProximityRaise();

    [[nodiscard]] float WallProximityTurn();

    [[nodiscard]] float WallProximityTilt();

    [[nodiscard]] float WallProximityAiming();

    [[nodiscard]] float WallProximitySprinting();

    [[nodiscard]] float WallProximityReloading();

    [[nodiscard]] float WallProximityInspecting();

    [[nodiscard]] float WallProximitySmoothness();

    [[nodiscard]] bool HitReaction();

    [[nodiscard]] float HitReactionPush();

    [[nodiscard]] float HitReactionRotation();

    [[nodiscard]] float HitReactionTilt();

    [[nodiscard]] float HitReactionWeakest();

    [[nodiscard]] float HitReactionExplosions();

    [[nodiscard]] float HitReactionShake();

    [[nodiscard]] float HitReactionBlocking();

    [[nodiscard]] float HitReactionPowerArmor();

    [[nodiscard]] float HitReactionAiming();

    [[nodiscard]] float HitReactionSprinting();

    [[nodiscard]] float HitReactionReloading();

    [[nodiscard]] float HitReactionInspecting();

    [[nodiscard]] float HitReactionSmoothness();

    [[nodiscard]] float VanillaTurning();

    [[nodiscard]] float VanillaTurningAiming();

    [[nodiscard]] bool VanillaStopping();

    [[nodiscard]] bool VanillaCrouching();

    [[nodiscard]] float VanillaJumping();

    [[nodiscard]] bool VanillaGunDown();

    [[nodiscard]] float WallProximityCrouched();

    [[nodiscard]] bool Lean();

    [[nodiscard]] bool LeanToggle();

    [[nodiscard]] bool LeanAutomatic();

    [[nodiscard]] bool LeanReplacesVanilla();

    [[nodiscard]] float LeanDistance();

    [[nodiscard]] float LeanAngle();

    [[nodiscard]] float LeanSmoothness();
}
