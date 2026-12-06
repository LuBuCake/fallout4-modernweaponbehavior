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

#include "Common.h"

#include <DearModdingUI/UI.h>

namespace
{
    using WeaponConfig::Feature;
    using WeaponConfig::FeatureState;
    using WeaponConfig::SourceKind;

    constexpr int WeaponLockTries = 50;

    constexpr std::array<std::pair<Feature, const char*>, 15> FeatureLabels{ {
        { Feature::LoopedReload, "Looped reload" },
        { Feature::SprintTransitions, "Sprint transitions" },
        { Feature::SightedReload, "Sighted reload" },
        { Feature::TacticalReload, "Tactical reload" },
        { Feature::Inspect, "Inspect" },
        { Feature::AmmoCheck, "Ammo check" },
        { Feature::SpecialAttack, "Special attack" },
        { Feature::SlideLock, "Slide lock" },
        { Feature::FireModeSwitch, "Fire mode switch" },
        { Feature::BulletInChamber, "Bullet in the chamber" },
        { Feature::DropUnspentAmmo, "Drop unspent ammo" },
        { Feature::AimDownSight, "Aim in and aim out" },
        { Feature::ManualReload, "Manual reload" },
        { Feature::Slide, "Slide" },
        { Feature::FireLast, "Last shot" },
    } };
}

namespace Panel
{
    const char* GunStateLabel(RE::GUN_STATE State)
    {
        switch (State)
        {
        case RE::GUN_STATE::kDrawn:
            return "Drawn";
        case RE::GUN_STATE::kRelaxed:
            return "Relaxed (lowered)";
        case RE::GUN_STATE::kBlocked:
            return "Blocked";
        case RE::GUN_STATE::kAlert:
            return "Alert";
        case RE::GUN_STATE::kReloading:
            return "Reloading";
        case RE::GUN_STATE::kThrowing:
            return "Throwing";
        case RE::GUN_STATE::kSighted:
            return "Aiming";
        case RE::GUN_STATE::kFire:
            return "Firing";
        case RE::GUN_STATE::kFireSighted:
            return "Firing while aiming";
        default:
            return "Unknown";
        }
    }

    std::optional<Core::EquippedWeapon> WeaponInHand()
    {
        const auto Player = RE::PlayerCharacter::GetSingleton();

        if (!Player)
            return std::nullopt;

        std::optional<Core::EquippedWeapon> Weapon;

        for (int Try = 0; Try < WeaponLockTries; ++Try)
        {
            if (Core::TryGetEquippedWeapon(Player, Weapon))
                return Weapon && Weapon->Base ? Weapon : std::nullopt;

            std::this_thread::yield();
        }

        return std::nullopt;
    }

    std::string FormLabel(const RE::TESForm& Form)
    {
        if (Form.Is<RE::BGSKeyword>())
        {
            const auto EditorID = Form.GetFormEditorID();

            if (EditorID && *EditorID)
                return EditorID;
        }
        else
        {
            const auto Name = RE::TESFullName::GetFullName(Form);

            if (!Name.empty())
                return std::string{ Name };
        }

        return std::format("{:08X}", Form.GetFormID());
    }

    std::string FormOrigin(const RE::TESForm& Form)
    {
        const auto File = Form.GetFile(0);

        if (!File)
            return std::format("{:08X}", Form.GetFormID());

        const bool IsLight = File->compileIndex == 0xFE;

        return std::format("{} 0x{:06X}", File->GetFilename(), Form.GetFormID() & (IsLight ? 0xFFFu : 0xFFFFFFu));
    }

    std::string FeatureLabel(Feature Which)
    {
        const auto Known = std::ranges::find(FeatureLabels, Which, &std::pair<Feature, const char*>::first);

        return Known != FeatureLabels.end() ? Known->second : std::string{ WeaponConfig::FeatureKey(Which) };
    }

    const char* StateLabel(FeatureState State)
    {
        switch (State)
        {
        case FeatureState::On:
            return "On";
        case FeatureState::ExcludedByPlayer:
            return "Excluded by you";
        case FeatureState::ExcludedByMod:
            return "Excluded by a mod";
        case FeatureState::OptionOff:
            return "Off";
        default:
            return "Not used";
        }
    }

    dmui::TextTone StateTone(FeatureState State)
    {
        switch (State)
        {
        case FeatureState::On:
            return dmui::TextTone::kSuccess;
        case FeatureState::ExcludedByPlayer:
        case FeatureState::ExcludedByMod:
            return dmui::TextTone::kWarning;
        default:
            return dmui::TextTone::kMuted;
        }
    }

    std::string SourceLabel(const WeaponConfig::FeatureReport& Report)
    {
        std::string What;

        switch (Report.Kind)
        {
        case SourceKind::Weapon:
            What = "this weapon";
            break;
        case SourceKind::Keyword:
            What = "keyword " + Report.Name;
            break;
        case SourceKind::FormList:
            What = "form list " + Report.Name;
            break;
        case SourceKind::EveryGun:
            return "every gun (player option)";
        case SourceKind::PlayerOption:
            return "player option";
        default:
            return {};
        }

        return Report.File.empty() ? What : Report.File + "  -  " + What;
    }

    void DrawMuted(dmui::Client& Client, std::string_view Text)
    {
        (void)dmui::DrawStyledText(Client, Text, { .tone = dmui::TextTone::kMuted, .wrapped = true });
    }
}
