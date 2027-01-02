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

    constexpr std::array<std::pair<Feature, Panel::Text>, 24> FeatureLabels{ {
        { Feature::LoopedReload, Panel::Loc("Feature_LoopedReload", "Looped reload") },
        { Feature::SprintTransitions, Panel::Loc("Feature_SprintTransitions", "Sprint transitions") },
        { Feature::SightedReload, Panel::Loc("Feature_SightedReload", "Sighted reload") },
        { Feature::TacticalReload, Panel::Loc("Feature_TacticalReload", "Tactical reload") },
        { Feature::Inspect, Panel::Loc("Feature_Inspect", "Inspect") },
        { Feature::AmmoCheck, Panel::Loc("Feature_AmmoCheck", "Ammo check") },
        { Feature::SpecialAttack, Panel::Loc("Feature_SpecialAttack", "Special attack") },
        { Feature::SlideLock, Panel::Loc("Feature_SlideLock", "Slide lock") },
        { Feature::WeaponModeSwitch, Panel::Loc("Feature_WeaponModeSwitch", "Weapon mode switch") },
        { Feature::BulletInChamber, Panel::Loc("Feature_BulletInChamber", "Bullet in the chamber") },
        { Feature::DropUnspentAmmo, Panel::Loc("Feature_DropUnspentAmmo", "Drop unspent ammo") },
        { Feature::AimDownSight, Panel::Loc("Feature_AimDownSight", "Aim in and aim out") },
        { Feature::ManualReload, Panel::Loc("Feature_ManualReload", "Manual reload") },
        { Feature::Slide, Panel::Loc("Feature_Slide", "Slide") },
        { Feature::FireLast, Panel::Loc("Feature_FireLast", "Last shot") },
        { Feature::Overpenetration, Panel::Loc("Feature_Overpenetration", "Overpenetration") },
        { Feature::Ricochet, Panel::Loc("Feature_Ricochet", "Ricochet") },
        { Feature::InstantHit, Panel::Loc("Feature_InstantHit", "Instant hit") },
        { Feature::QuickReload, Panel::Loc("Feature_QuickReload", "Quick reload") },
        { Feature::ViewmodelInertia, Panel::Loc("Feature_ViewmodelInertia", "Weapon inertia") },
        { Feature::WallProximity, Panel::Loc("Feature_WallProximity", "Wall proximity") },
        { Feature::HitReaction, Panel::Loc("Feature_HitReaction", "Hit reaction") },
        { Feature::BlockReload, Panel::Loc("Feature_BlockReload", "No reload") },
        { Feature::WeaponGraphEvents, Panel::Loc("Feature_WeaponGraphEvents", "Weapon graph events") },
    } };
}

namespace Panel
{
    const char* GunStateLabel(RE::GUN_STATE State)
    {
        switch (State)
        {
        case RE::GUN_STATE::kDrawn:
            return Tr("GunState_Drawn", "Drawn").c_str();
        case RE::GUN_STATE::kRelaxed:
            return Tr("GunState_Relaxed", "Relaxed (lowered)").c_str();
        case RE::GUN_STATE::kBlocked:
            return Tr("GunState_Blocked", "Blocked").c_str();
        case RE::GUN_STATE::kAlert:
            return Tr("GunState_Alert", "Alert").c_str();
        case RE::GUN_STATE::kReloading:
            return Tr("GunState_Reloading", "Reloading").c_str();
        case RE::GUN_STATE::kThrowing:
            return Tr("GunState_Throwing", "Throwing").c_str();
        case RE::GUN_STATE::kSighted:
            return Tr("GunState_Aiming", "Aiming").c_str();
        case RE::GUN_STATE::kFire:
            return Tr("GunState_Firing", "Firing").c_str();
        case RE::GUN_STATE::kFireSighted:
            return Tr("GunState_FiringAiming", "Firing while aiming").c_str();
        default:
            return Tr("GunState_Unknown", "Unknown").c_str();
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
        const auto Known = std::ranges::find(FeatureLabels, Which, &std::pair<Feature, Text>::first);

        return Known != FeatureLabels.end() ? Tr(Known->second) : std::string{ WeaponConfig::FeatureKey(Which) };
    }

    const char* StateLabel(FeatureState State)
    {
        switch (State)
        {
        case FeatureState::On:
            return Tr("Common_On", "On").c_str();
        case FeatureState::ExcludedByPlayer:
            return Tr("State_ExcludedByYou", "Excluded by you").c_str();
        case FeatureState::ExcludedByMod:
            return Tr("State_ExcludedByMod", "Excluded by a mod").c_str();
        case FeatureState::OptionOff:
            return Tr("Common_Off", "Off").c_str();
        default:
            return Tr("State_NotUsed", "Not used").c_str();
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
            What = Tr("Source_ThisWeapon", "this weapon");
            break;
        case SourceKind::Keyword:
            What = Fill(Tr("Source_Keyword", "keyword {}"), { Report.Name });
            break;
        case SourceKind::FormList:
            What = Fill(Tr("Source_FormList", "form list {}"), { Report.Name });
            break;
        case SourceKind::EveryGun:
            return Tr("Source_EveryGun", "every gun (player option)");
        case SourceKind::PlayerOption:
            return Tr("Source_PlayerOption", "player option");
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
