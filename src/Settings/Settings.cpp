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

#include "Settings.h"

#include <SimpleIni.h>
#undef ERROR

namespace
{
    using Settings::Option;

    struct Entry
    {
        const char* Section;
        const char* Key;
        bool        Toggle;
        float       Fallback;
        float       Minimum;
        float       Maximum;
    };

    constexpr std::size_t OptionCount = static_cast<std::size_t>(Option::Count);

    constexpr std::array<Entry, OptionCount> Entries{ {
        { "General", "bVerboseLog", true, 0.0f, 0.0f, 1.0f },
        { "BulletInChamber", "bEnabled", true, 0.0f, 0.0f, 1.0f },
        { "BulletInChamber", "bTacticalReloadOnly", true, 0.0f, 0.0f, 1.0f },
        { "DropUnspentAmmo", "bEnabled", true, 0.0f, 0.0f, 1.0f },
        { "ManualReload", "bEnabled", true, 0.0f, 0.0f, 1.0f },
        { "SlideLock", "bEnabled", true, 1.0f, 0.0f, 1.0f },
        { "WeaponHUD", "bEnabled", true, 0.0f, 0.0f, 1.0f },
        { "AmmoCheck", "bEveryGun", true, 0.0f, 0.0f, 1.0f },
        { "ThirdPersonSprintFOV", "bEnabled", true, 1.0f, 0.0f, 1.0f },
        { "AimWobble", "bVanillaScopes", true, 1.0f, 0.0f, 1.0f },
        { "AimWobble", "b3DScopes", true, 0.0f, 0.0f, 1.0f },
        { "AimWobble", "bNoScope", true, 0.0f, 0.0f, 1.0f },
        { "HoldBlock", "bEnabled", true, 0.0f, 0.0f, 1.0f },
        { "FireWhileSprinting", "bEnabled", true, 0.0f, 0.0f, 1.0f },
        { "FusionCharge", "bEnabled", true, 0.0f, 0.0f, 1.0f },
        { "SemiAutoHold", "bEnabled", true, 0.0f, 0.0f, 1.0f },
        { "SightedFireJiggle", "bEnabled", true, 1.0f, 0.0f, 1.0f },
        { "FullEquipOnSwitch", "bEnabled", true, 0.0f, 0.0f, 1.0f },
        { "TacticalSprint", "bEnabled", true, 0.0f, 0.0f, 1.0f },
        { "Slide", "bEnabled", true, 0.0f, 0.0f, 1.0f },
        { "TacticalSprint", "fSpeedMult", false, 1.3f, 1.0f, 3.0f },
        { "TacticalSprint", "fActionPointsMult", false, 1.3f, 1.0f, 3.0f },
        { "TacticalSprint", "fAnimationSpeedMult", false, 1.25f, 1.0f, 3.0f },
        { "Slide", "fDuration", false, 0.75f, 0.1f, 2.0f },
        { "Slide", "fCommittedTime", false, 0.05f, 0.0f, 2.0f },
        { "Slide", "fSpeedMult", false, 1.25f, 1.0f, 3.0f },
        { "Slide", "fSlopeSpeedMult", false, 1.25f, 1.0f, 3.0f },
        { "Slide", "fUphillGrace", false, 0.5f, 0.0f, 1.0f },
        { "Slide", "fSteerResistance", false, 0.5f, 0.0f, 1.0f },
        { "TacticalSprint", "bOnlyTacticalDrains", true, 0.0f, 0.0f, 1.0f },
        { "TacticalSprint", "fSprintRegenMult", false, 0.33f, 0.0f, 1.0f },
        { "AimWobble", "bHoldBreathCenters", true, 0.0f, 0.0f, 1.0f },
        { "AimFOV", "bViewmodelZoomMatchesWorld", true, 1.0f, 0.0f, 1.0f },
        { "CrouchCollision", "bEnabled", true, 0.0f, 0.0f, 1.0f },
        { "WeaponHUD", "bAlwaysVisible", true, 0.0f, 0.0f, 1.0f },
        { "ViewmodelInertia", "bEnabled", true, 0.0f, 0.0f, 1.0f },
        { "ViewmodelInertia", "fTurning", false, -2.0f, -5.0f, 5.0f },
        { "ViewmodelInertia", "fMovement", false, -2.0f, -5.0f, 5.0f },
        { "ViewmodelInertia", "fAiming", false, 0.0f, 0.0f, 1.0f },
        { "ViewmodelInertia", "fSmoothness", false, 0.5f, 0.0f, 1.0f },
        { "ViewmodelInertia", "fFalling", false, -2.0f, -5.0f, 5.0f },
        { "ViewmodelInertia", "fSprinting", false, 0.5f, 0.0f, 1.0f },
        { "ViewmodelInertia", "fReloading", false, 0.6f, 0.0f, 1.0f },
        { "ViewmodelInertia", "fInspecting", false, 1.0f, 0.0f, 1.0f },
        { "ViewmodelInertia", "fTurningTilt", false, 2.0f, -5.0f, 5.0f },
        { "ViewmodelInertia", "fMovementTilt", false, 2.0f, -5.0f, 5.0f },
        { "WallProximity", "bEnabled", true, 0.0f, 0.0f, 1.0f },
        { "WallProximity", "fDistance", false, 5.0f, 0.0f, 40.0f },
        { "WallProximity", "fPullBack", false, 10.0f, 0.0f, 30.0f },
        { "WallProximity", "fRaise", false, 0.0f, -60.0f, 60.0f },
        { "WallProximity", "fTurn", false, 0.0f, -60.0f, 60.0f },
        { "WallProximity", "fTilt", false, 0.0f, -60.0f, 60.0f },
        { "WallProximity", "fAiming", false, 0.0f, 0.0f, 1.0f },
        { "WallProximity", "fSprinting", false, 1.0f, 0.0f, 1.0f },
        { "WallProximity", "fReloading", false, 1.0f, 0.0f, 1.0f },
        { "WallProximity", "fInspecting", false, 1.0f, 0.0f, 1.0f },
        { "WallProximity", "fSmoothness", false, 0.5f, 0.0f, 1.0f },
        { "HitReaction", "bEnabled", true, 0.0f, 0.0f, 1.0f },
        { "HitReaction", "fPush", false, 2.0f, 0.0f, 5.0f },
        { "HitReaction", "fRotation", false, 2.0f, 0.0f, 5.0f },
        { "HitReaction", "fTilt", false, 2.0f, 0.0f, 5.0f },
        { "HitReaction", "fWeakest", false, 0.35f, 0.0f, 1.0f },
        { "HitReaction", "fExplosions", false, 1.5f, 0.0f, 3.0f },
        { "HitReaction", "fShake", false, 2.0f, 0.0f, 5.0f },
        { "HitReaction", "fBlocking", false, 0.5f, 0.0f, 1.0f },
        { "HitReaction", "fPowerArmor", false, 0.5f, 0.0f, 1.0f },
        { "HitReaction", "fAiming", false, 0.4f, 0.0f, 1.0f },
        { "HitReaction", "fSprinting", false, 1.0f, 0.0f, 1.0f },
        { "HitReaction", "fReloading", false, 1.0f, 0.0f, 1.0f },
        { "HitReaction", "fInspecting", false, 1.0f, 0.0f, 1.0f },
        { "HitReaction", "fSmoothness", false, 0.5f, 0.0f, 1.0f },
        { "VanillaMovement", "fTurning", false, 1.0f, 0.0f, 2.0f },
        { "VanillaMovement", "fTurningAiming", false, 1.0f, 0.0f, 2.0f },
        { "VanillaMovement", "bStopping", true, 1.0f, 0.0f, 1.0f },
        { "VanillaMovement", "bCrouching", true, 1.0f, 0.0f, 1.0f },
        { "VanillaMovement", "fJumping", false, 1.0f, 0.0f, 1.0f },
        { "VanillaMovement", "bLowerNearObjects", true, 1.0f, 0.0f, 1.0f },
        { "WallProximity", "fCrouched", false, 0.0f, 0.0f, 1.0f },
        { "Lean", "bEnabled", true, 0.0f, 0.0f, 1.0f },
        { "Lean", "bToggle", true, 0.0f, 0.0f, 1.0f },
        { "Lean", "bAutomatic", true, 0.0f, 0.0f, 1.0f },
        { "Lean", "bReplaceVanilla", true, 1.0f, 0.0f, 1.0f },
        { "Lean", "fDistance", false, 30.0f, 5.0f, 50.0f },
        { "Lean", "fAngle", false, 12.0f, 0.0f, 30.0f },
        { "Lean", "fSmoothness", false, 0.5f, 0.0f, 1.0f },
    } };

    struct RetiredKey
    {
        const char* Section;
        const char* Key;
    };

    constexpr std::array<RetiredKey, 1> RetiredKeys{ {
        { "AimWobble", "fHoldBreathRecenterTime" },
    } };

    struct RenamedKey
    {
        Option      Which;
        const char* Key;
    };

    constexpr std::array<RenamedKey, 2> RenamedKeys{ {
        { Option::WeaponHUD, "bShow" },
        { Option::AimWobble3DScopes, "bSway3DScopes" },
    } };

    constexpr float SameValue = 0.0001f;

    constexpr auto BaseFile = "Data/F4SE/Plugins/MWB.ini";
    constexpr auto CustomFile = "Data/F4SE/Plugins/MWB_Custom.ini";
    constexpr auto McmFile = "Data/MCM/Settings/ModernWeaponBehavior.ini";

    std::array<float, OptionCount>              Defaults{};
    std::array<std::atomic<float>, OptionCount> Values{};
    std::mutex                                  SaveLock;

    [[nodiscard]] std::size_t IndexOf(Option Which)
    {
        return std::min(static_cast<std::size_t>(Which), OptionCount - 1);
    }

    [[nodiscard]] float Fit(std::size_t Index, float Value)
    {
        const auto& Known = Entries[Index];

        if (Known.Toggle)
            return Value != 0.0f ? 1.0f : 0.0f;

        if (!std::isfinite(Value))
            return Known.Fallback;

        return std::clamp(Value, Known.Minimum, Known.Maximum);
    }

    [[nodiscard]] float Current(Option Which)
    {
        return Values[IndexOf(Which)].load(std::memory_order_relaxed);
    }

    [[nodiscard]] std::string Text(std::size_t Index, float Value)
    {
        return Entries[Index].Toggle ? (Value != 0.0f ? "true"s : "false"s) : std::format("{:.2f}", Value);
    }

    [[nodiscard]] bool Opened(CSimpleIniA& Ini, const char* Path)
    {
        Ini.SetUnicode(true);

        return std::filesystem::exists(Path) && Ini.LoadFile(Path) >= 0;
    }

    [[nodiscard]] const char* KeyIn(const CSimpleIniA& Ini, std::size_t Index)
    {
        const auto& Known = Entries[Index];

        if (Ini.GetValue(Known.Section, Known.Key))
            return Known.Key;

        for (const auto& Renamed : RenamedKeys)
        {
            if (IndexOf(Renamed.Which) == Index && Ini.GetValue(Known.Section, Renamed.Key))
                return Renamed.Key;
        }

        return nullptr;
    }

    [[nodiscard]] float ReadValue(const CSimpleIniA& Ini, std::size_t Index, float Otherwise)
    {
        const auto& Known = Entries[Index];
        const auto  Key = KeyIn(Ini, Index);

        if (!Key)
            return Otherwise;

        if (Known.Toggle)
            return Ini.GetBoolValue(Known.Section, Key, Otherwise != 0.0f) ? 1.0f : 0.0f;

        return Fit(Index, static_cast<float>(Ini.GetDoubleValue(Known.Section, Key, Otherwise)));
    }

    void WriteCustom()
    {
        std::scoped_lock Lock{ SaveLock };

        CSimpleIniA Ini;
        (void)Opened(Ini, CustomFile);

        for (std::size_t Index = 0; Index < OptionCount; ++Index)
        {
            const auto& Known = Entries[Index];
            const auto  Value = Values[Index].load(std::memory_order_relaxed);

            if (std::abs(Value - Defaults[Index]) < SameValue)
                Ini.Delete(Known.Section, Known.Key, true);
            else
                Ini.SetValue(Known.Section, Known.Key, Text(Index, Value).c_str());
        }

        for (const auto& Retired : RetiredKeys)
            Ini.Delete(Retired.Section, Retired.Key, true);

        for (const auto& Renamed : RenamedKeys)
            Ini.Delete(Entries[IndexOf(Renamed.Which)].Section, Renamed.Key, true);

        if (Ini.SaveFile(CustomFile) < 0)
            REX::WARN("Settings: cannot write {}", CustomFile);
    }

    void LogValues(std::string_view When)
    {
        std::string Line;

        for (std::size_t Index = 0; Index < OptionCount; ++Index)
            Line += std::format("{}{}.{}={}", Line.empty() ? "" : ", ", Entries[Index].Section, Entries[Index].Key, Text(Index, Values[Index].load(std::memory_order_relaxed)));

        REX::INFO("Settings ({}): {}", When, Line);
    }
}

namespace Settings
{
    void Load()
    {
        CSimpleIniA Base;
        (void)Opened(Base, BaseFile);

        for (std::size_t Index = 0; Index < OptionCount; ++Index)
        {
            Defaults[Index] = ReadValue(Base, Index, Entries[Index].Fallback);
            Values[Index].store(Defaults[Index], std::memory_order_relaxed);
        }

        CSimpleIniA Custom;

        if (Opened(Custom, CustomFile))
        {
            for (std::size_t Index = 0; Index < OptionCount; ++Index)
                Values[Index].store(ReadValue(Custom, Index, Defaults[Index]), std::memory_order_relaxed);
        }
        else if (CSimpleIniA Mcm; Opened(Mcm, McmFile))
        {
            for (std::size_t Index = 0; Index < OptionCount; ++Index)
                Values[Index].store(ReadValue(Mcm, Index, Defaults[Index]), std::memory_order_relaxed);

            WriteCustom();
            REX::INFO("Settings: the values of the old MCM menu went to MWB_Custom.ini");
        }

        LogValues("startup");
    }

    bool IsToggle(Option Which)
    {
        return Entries[IndexOf(Which)].Toggle;
    }

    bool GetToggle(Option Which)
    {
        return Current(Which) != 0.0f;
    }

    bool DefaultToggle(Option Which)
    {
        return Defaults[IndexOf(Which)] != 0.0f;
    }

    void SetToggle(Option Which, bool Value)
    {
        SetNumber(Which, Value ? 1.0f : 0.0f);
    }

    float GetNumber(Option Which)
    {
        return Current(Which);
    }

    float DefaultNumber(Option Which)
    {
        return Defaults[IndexOf(Which)];
    }

    Range NumberRange(Option Which)
    {
        const auto& Known = Entries[IndexOf(Which)];

        return { Known.Minimum, Known.Maximum };
    }

    void SetNumber(Option Which, float Value)
    {
        const auto Index = IndexOf(Which);
        const auto Fitted = Fit(Index, Value);

        if (std::abs(Values[Index].exchange(Fitted, std::memory_order_relaxed) - Fitted) < SameValue)
            return;

        REX::INFO("Settings: {}.{} = {}", Entries[Index].Section, Entries[Index].Key, Text(Index, Fitted));
    }

    void Save()
    {
        WriteCustom();
    }

    bool VerboseLog()
    {
        return GetToggle(Option::VerboseLog);
    }

    bool BulletInChamber()
    {
        return GetToggle(Option::BulletInChamber);
    }

    bool BulletInChamberTacticalOnly()
    {
        return GetToggle(Option::BulletInChamberTacticalOnly);
    }

    bool DropUnspentAmmo()
    {
        return GetToggle(Option::DropUnspentAmmo);
    }

    bool ManualReload()
    {
        return GetToggle(Option::ManualReload);
    }

    bool SlideLock()
    {
        return GetToggle(Option::SlideLock);
    }

    bool WeaponHUD()
    {
        return GetToggle(Option::WeaponHUD);
    }

    bool WeaponHUDAlwaysVisible()
    {
        return GetToggle(Option::WeaponHUDAlwaysVisible);
    }

    bool AmmoCheckEveryGun()
    {
        return GetToggle(Option::AmmoCheckEveryGun);
    }

    bool ThirdPersonSprintFOV()
    {
        return GetToggle(Option::ThirdPersonSprintFOV);
    }

    bool AimWobbleVanillaScopes()
    {
        return GetToggle(Option::AimWobbleVanillaScopes);
    }

    bool AimWobble3DScopes()
    {
        return GetToggle(Option::AimWobble3DScopes);
    }

    bool AimWobbleNoScope()
    {
        return GetToggle(Option::AimWobbleNoScope);
    }

    bool HoldBlock()
    {
        return GetToggle(Option::HoldBlock);
    }

    bool FireWhileSprinting()
    {
        return GetToggle(Option::FireWhileSprinting);
    }

    bool FusionCharge()
    {
        return GetToggle(Option::FusionCharge);
    }

    bool SemiAutoHold()
    {
        return GetToggle(Option::SemiAutoHold);
    }

    bool SightedFireJiggle()
    {
        return GetToggle(Option::SightedFireJiggle);
    }

    bool FullEquipOnSwitch()
    {
        return GetToggle(Option::FullEquipOnSwitch);
    }

    bool TacticalSprint()
    {
        return GetToggle(Option::TacticalSprint);
    }

    bool Slide()
    {
        return GetToggle(Option::Slide);
    }

    float TacticalSprintSpeed()
    {
        return GetNumber(Option::TacticalSprintSpeed);
    }

    float TacticalSprintActionPoints()
    {
        return GetNumber(Option::TacticalSprintActionPoints);
    }

    float TacticalSprintAnimation()
    {
        return GetNumber(Option::TacticalSprintAnimation);
    }

    float SlideDuration()
    {
        return GetNumber(Option::SlideDuration);
    }

    float SlideCommittedTime()
    {
        return std::clamp(GetNumber(Option::SlideCommittedTime), 0.0f, SlideDuration());
    }

    float SlideSpeed()
    {
        return GetNumber(Option::SlideSpeed);
    }

    float SlideSlopeSpeed()
    {
        return GetNumber(Option::SlideSlopeSpeed);
    }

    float SlideUphillGrace()
    {
        return GetNumber(Option::SlideUphillGrace);
    }

    float SlideSteerResistance()
    {
        return GetNumber(Option::SlideSteerResistance);
    }

    bool TacticalSprintOnlyDrains()
    {
        return GetToggle(Option::TacticalSprintOnlyDrains);
    }

    float TacticalSprintRegen()
    {
        return GetNumber(Option::TacticalSprintRegen);
    }

    bool HoldBreathCenters()
    {
        return GetToggle(Option::HoldBreathCenters);
    }

    bool ViewmodelZoomMatchesWorld()
    {
        return GetToggle(Option::ViewmodelZoomMatchesWorld);
    }

    bool CrouchCollision()
    {
        return GetToggle(Option::CrouchCollision);
    }

    bool ViewmodelInertia()
    {
        return GetToggle(Option::ViewmodelInertia);
    }

    float ViewmodelInertiaTurning()
    {
        return GetNumber(Option::ViewmodelInertiaTurning);
    }

    float ViewmodelInertiaMovement()
    {
        return GetNumber(Option::ViewmodelInertiaMovement);
    }

    float ViewmodelInertiaAiming()
    {
        return GetNumber(Option::ViewmodelInertiaAiming);
    }

    float ViewmodelInertiaSmoothness()
    {
        return GetNumber(Option::ViewmodelInertiaSmoothness);
    }

    float ViewmodelInertiaFalling()
    {
        return GetNumber(Option::ViewmodelInertiaFalling);
    }

    float ViewmodelInertiaSprinting()
    {
        return GetNumber(Option::ViewmodelInertiaSprinting);
    }

    float ViewmodelInertiaReloading()
    {
        return GetNumber(Option::ViewmodelInertiaReloading);
    }

    float ViewmodelInertiaInspecting()
    {
        return GetNumber(Option::ViewmodelInertiaInspecting);
    }

    float ViewmodelInertiaTurningTilt()
    {
        return GetNumber(Option::ViewmodelInertiaTurningTilt);
    }

    float ViewmodelInertiaMovementTilt()
    {
        return GetNumber(Option::ViewmodelInertiaMovementTilt);
    }

    bool WallProximity()
    {
        return GetToggle(Option::WallProximity);
    }

    float WallProximityDistance()
    {
        return GetNumber(Option::WallProximityDistance);
    }

    float WallProximityPullBack()
    {
        return GetNumber(Option::WallProximityPullBack);
    }

    float WallProximityRaise()
    {
        return GetNumber(Option::WallProximityRaise);
    }

    float WallProximityTurn()
    {
        return GetNumber(Option::WallProximityTurn);
    }

    float WallProximityTilt()
    {
        return GetNumber(Option::WallProximityTilt);
    }

    float WallProximityAiming()
    {
        return GetNumber(Option::WallProximityAiming);
    }

    float WallProximitySprinting()
    {
        return GetNumber(Option::WallProximitySprinting);
    }

    float WallProximityReloading()
    {
        return GetNumber(Option::WallProximityReloading);
    }

    float WallProximityInspecting()
    {
        return GetNumber(Option::WallProximityInspecting);
    }

    float WallProximitySmoothness()
    {
        return GetNumber(Option::WallProximitySmoothness);
    }

    bool HitReaction()
    {
        return GetToggle(Option::HitReaction);
    }

    float HitReactionPush()
    {
        return GetNumber(Option::HitReactionPush);
    }

    float HitReactionRotation()
    {
        return GetNumber(Option::HitReactionRotation);
    }

    float HitReactionTilt()
    {
        return GetNumber(Option::HitReactionTilt);
    }

    float HitReactionWeakest()
    {
        return GetNumber(Option::HitReactionWeakest);
    }

    float HitReactionExplosions()
    {
        return GetNumber(Option::HitReactionExplosions);
    }

    float HitReactionShake()
    {
        return GetNumber(Option::HitReactionShake);
    }

    float HitReactionBlocking()
    {
        return GetNumber(Option::HitReactionBlocking);
    }

    float HitReactionPowerArmor()
    {
        return GetNumber(Option::HitReactionPowerArmor);
    }

    float HitReactionAiming()
    {
        return GetNumber(Option::HitReactionAiming);
    }

    float HitReactionSprinting()
    {
        return GetNumber(Option::HitReactionSprinting);
    }

    float HitReactionReloading()
    {
        return GetNumber(Option::HitReactionReloading);
    }

    float HitReactionInspecting()
    {
        return GetNumber(Option::HitReactionInspecting);
    }

    float HitReactionSmoothness()
    {
        return GetNumber(Option::HitReactionSmoothness);
    }

    float VanillaTurning()
    {
        return GetNumber(Option::VanillaTurning);
    }

    float VanillaTurningAiming()
    {
        return GetNumber(Option::VanillaTurningAiming);
    }

    bool VanillaStopping()
    {
        return GetToggle(Option::VanillaStopping);
    }

    bool VanillaCrouching()
    {
        return GetToggle(Option::VanillaCrouching);
    }

    float VanillaJumping()
    {
        return GetNumber(Option::VanillaJumping);
    }

    bool VanillaGunDown()
    {
        return GetToggle(Option::VanillaGunDown);
    }

    float WallProximityCrouched()
    {
        return GetNumber(Option::WallProximityCrouched);
    }

    bool Lean()
    {
        return GetToggle(Option::Lean);
    }

    bool LeanToggle()
    {
        return GetToggle(Option::LeanToggle);
    }

    bool LeanAutomatic()
    {
        return GetToggle(Option::LeanAutomatic);
    }

    bool LeanReplacesVanilla()
    {
        return GetToggle(Option::LeanReplacesVanilla);
    }

    float LeanDistance()
    {
        return GetNumber(Option::LeanDistance);
    }

    float LeanAngle()
    {
        return GetNumber(Option::LeanAngle);
    }

    float LeanSmoothness()
    {
        return GetNumber(Option::LeanSmoothness);
    }
}
