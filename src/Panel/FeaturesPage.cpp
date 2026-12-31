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
#include "Settings/Settings.h"

#include <DearModdingUI/UI.h>

namespace
{
    using Settings::Option;

    enum class Source
    {
        Weapon,
        Option,
        Mods,
        Always,
    };

    struct FeatureText
    {
        Panel::Text           Name;
        Panel::Text           Description;
        Source                From;
        std::optional<Option> Toggle;
    };

    struct GroupText
    {
        Panel::Text              Name;
        std::vector<FeatureText> Features;
    };

    [[nodiscard]] const std::vector<GroupText>& Groups()
    {
        static const std::vector<GroupText> List{
            { Panel::Loc("FeatureGroup_Reload", "Reload"),
                {
                    { Panel::Loc("Features_LoopedReload", "Looped reload"), Panel::Loc("Features_LoopedReload_Info", "Shotguns and other weapons that load one round at a time loop the reload until the magazine is full or you stop it, as in Fallout 76."),
                        Source::Weapon, std::nullopt },
                    { Panel::Loc("Features_SightedReload", "Sighted reload"), Panel::Loc("Features_SightedReload_Info", "Reloading while aiming keeps the sights up, with the weapon's own aimed reload clips."), Source::Weapon, std::nullopt },
                    { Panel::Loc("Features_TacticalReload", "Tactical reload"), Panel::Loc("Features_TacticalReload_Info", "A reload with rounds left plays a faster tactical reload clip."), Source::Weapon, std::nullopt },
                    { Panel::Loc("Features_BulletInTheChamber", "Bullet in the chamber"), Panel::Loc("Features_BulletInTheChamber_Info", "A reload with rounds left fills the magazine to its capacity plus one."), Source::Option, Option::BulletInChamber },
                    { Panel::Loc("Features_DropUnspentAmmo", "Drop unspent ammo"), Panel::Loc("Features_DropUnspentAmmo_Info", "A reload with rounds left drops them on the ground."), Source::Option, Option::DropUnspentAmmo },
                    { Panel::Loc("Features_ManualReload", "Manual reload"), Panel::Loc("Features_ManualReload_Info", "Only the reload button reloads; the trigger dry fires on an empty magazine."), Source::Option, Option::ManualReload },
                    { Panel::Loc("Features_QuickReload", "Quick reload"), Panel::Loc("Features_QuickReload_Info", "The emptier the magazine, the faster the reload."), Source::Weapon, std::nullopt },
                } },
            { Panel::Loc("FeatureGroup_Movement", "Movement"),
                {
                    { Panel::Loc("Features_SprintTransitions", "Sprint transitions"), Panel::Loc("Features_SprintTransitions_Info", "Clips for starting and stopping the sprint, and for drawing a weapon while sprinting."), Source::Weapon, std::nullopt },
                    { Panel::Loc("Features_TacticalSprint", "Tactical sprint"), Panel::Loc("Features_TacticalSprint_Info", "Pressing sprint again while sprinting runs faster, draining more action points."), Source::Option, Option::TacticalSprint },
                    { Panel::Loc("Features_Slide", "Slide"), Panel::Loc("Features_Slide_Info", "Crouching while sprinting slides forward, with its own sound for each surface. Slopes carry it on; climbs cut it short."), Source::Option, Option::Slide },
                    { Panel::Loc("Features_CrouchCollision", "Crouch collision"), Panel::Loc("Features_CrouchCollision_Info", "Crouching makes your body shorter, so you can get under low obstacles. Under one, you stay crouched until there is room to stand."),
                        Source::Option, Option::CrouchCollision },
                    { Panel::Loc("Features_ThirdPersonSprintFieldOfView", "Third person sprint field of view"), Panel::Loc("Features_ThirdPersonSprintFieldOfView_Info", "The wider field of view of the sprint in third person."), Source::Option, Option::ThirdPersonSprintFOV },
                    { Panel::Loc("Features_FullEquipOnWeaponSwitch", "Full equip on weapon switch"), Panel::Loc("Features_FullEquipOnWeaponSwitch_Info", "Switching weapons plays the full equip animation instead of the quick one."), Source::Option, Option::FullEquipOnSwitch },
                } },
            { Panel::Loc("FeatureGroup_Weapon", "Weapon"),
                {
                    { Panel::Loc("Features_InspectAmmoCheckAndSpecialAttack", "Inspect, ammo check and special attack"), Panel::Loc("Features_InspectAmmoCheckAndSpecialAttack_Info", "Clips played from a hotkey or a mod's script. The ammo check shows how full the magazine is."),
                        Source::Weapon, std::nullopt },
                    { Panel::Loc("Features_FireModeSwitch", "Fire mode switch"), Panel::Loc("Features_FireModeSwitch_Info", "Switches between automatic and semi-automatic with a clip and a pose for each mode; the choice stays in the save."), Source::Weapon,
                        std::nullopt },
                    { Panel::Loc("Features_SlideLock", "Slide lock"), Panel::Loc("Features_SlideLock_Info", "With an empty magazine the slide or bolt stays back until the reload."), Source::Weapon, std::nullopt },
                    { Panel::Loc("Features_LastShot", "Last shot"), Panel::Loc("Features_LastShot_Info", "The last round of the magazine plays its own fire clip."), Source::Weapon, std::nullopt },
                    { Panel::Loc("Features_AimInAndAimOut", "Aim in and aim out"), Panel::Loc("Features_AimInAndAimOut_Info", "Clips for raising and lowering the sights."), Source::Weapon, std::nullopt },
                    { Panel::Loc("Features_LowerAndRaiseTheWeapon", "Lower and raise the weapon"), Panel::Loc("Features_LowerAndRaiseTheWeapon_Info", "A hotkey lowers the weapon and raises it again."), Source::Always, std::nullopt },
                    { Panel::Loc("Features_ActionsCutTheEquip", "Actions cut the equip"), Panel::Loc("Features_ActionsCutTheEquip_Info", "Firing, aiming, bashing, throwing a grenade, reloading or a weapon action cuts the draw animation short; jumping and sprinting carry on over it. First person."),
                        Source::Always, std::nullopt },
                    { Panel::Loc("Features_SightedFireJiggle", "Sighted fire jiggle"), Panel::Loc("Features_SightedFireJiggle_Info", "The weapon shakes a little after each shot fired while aiming."), Source::Option, Option::SightedFireJiggle },
                    { Panel::Loc("Features_WeaponZoomMatchesTheWorld", "Weapon zoom matches the world"), Panel::Loc("Features_WeaponZoomMatchesTheWorld_Info", "Aiming with a zoom magnifies the weapon and the scope as much as the world, even with a different weapon field of view."),
                        Source::Option, Option::ViewmodelZoomMatchesWorld },
                    { Panel::Loc("Features_AimSwayAndHoldBreath", "Aim sway and hold breath"), Panel::Loc("Features_AimSwayAndHoldBreath_Info", "Scopes sway, and the breath key steadies them, with the game's scopes, 3D scopes and, if you want, without a scope."),
                        Source::Option, std::nullopt },
                } },
            { Panel::Loc("FeatureGroup_Combat", "Combat"),
                {
                    { Panel::Loc("Features_HoldToBlock", "Hold to block"), Panel::Loc("Features_HoldToBlock_Info", "Melee: the block lasts while you hold the button."), Source::Option, Option::HoldBlock },
                    { Panel::Loc("Features_FireWhileSprinting", "Fire while sprinting"), Panel::Loc("Features_FireWhileSprinting_Info", "Firing while sprinting does not stop the sprint."), Source::Option, Option::FireWhileSprinting },
                    { Panel::Loc("Features_FireChargedShotOnFullCharge", "Fire charged shot on full charge"), Panel::Loc("Features_FireChargedShotOnFullCharge_Info", "Charged weapons fire by themselves when the charge is full."), Source::Option, Option::FusionCharge },
                    { Panel::Loc("Features_HoldToFireSemiAutomatic", "Hold to fire semi-automatic"), Panel::Loc("Features_HoldToFireSemiAutomatic_Info", "Semi-automatic guns keep firing while you hold the trigger."), Source::Option, Option::SemiAutoHold },
                    { Panel::Loc("Features_Overpenetration", "Overpenetration"), Panel::Loc("Features_Overpenetration_Info", "Shots go through up to three targets in a row and stop at the first wall."), Source::Weapon, std::nullopt },
                    { Panel::Loc("Features_Ricochet", "Ricochet"), Panel::Loc("Features_Ricochet_Info", "Shots bounce once off walls and floors, with half the damage."), Source::Weapon, std::nullopt },
                    { Panel::Loc("Features_InstantHit", "Instant hit"), Panel::Loc("Features_InstantHit_Info", "Projectiles that stick where they land hit at once, like a bullet, instead of flying there."), Source::Weapon, std::nullopt },
                } },
            { Panel::Loc("FeatureGroup_Animation", "Animation"),
                {
                    { Panel::Loc("Features_AnimationReplacer", "Animation replacer"), Panel::Loc("Features_AnimationReplacer_Info", "Plays another animation file for a clip when the weapon's conditions pass: ammo, aiming, movement, perks and more."),
                        Source::Weapon, std::nullopt },
                    { Panel::Loc("Features_ArmAnimations", "Arm animations"), Panel::Loc("Features_ArmAnimations_Info", "Animations for one arm over the weapon, such as using a stimpak with the left hand."), Source::Mods, std::nullopt },
                    { Panel::Loc("Features_AnimationAnnotations", "Animation annotations"), Panel::Loc("Features_AnimationAnnotations_Info", "An animation can fire another ammo (from the weapon or the left hand), use an item, cast a spell or send its own events."), Source::Mods, std::nullopt },
                    { Panel::Loc("Features_ThirdPersonFixes", "Third person fixes"), Panel::Loc("Features_ThirdPersonFixes_Info", "Fixes to the vanilla third person weapon animations: reloads, bolt action timing and the automatic fire rate."), Source::Always,
                        std::nullopt },
                } },
            { Panel::Loc("FeatureGroup_Interface", "Interface"),
                {
                    { Panel::Loc("Features_WeaponHUD", "Weapon HUD"), Panel::Loc("Features_WeaponHUD_Info", "Replaces the ammo counter with a weapon module: name, ammo, fire mode, grenades and magazines."), Source::Option, Option::WeaponHUD },
                    { Panel::Loc("Features_Exclusions", "Exclusions"), Panel::Loc("Features_Exclusions_Info", "Take any feature away from a weapon or from every weapon with a keyword, on Tools > Exclusions."), Source::Always, std::nullopt },
                } },
        };

        return List;
    }

    [[nodiscard]] std::string Separated(std::string_view Text)
    {
        return std::format("  -  {}", Text);
    }

    void DrawFeature(dmui::Client& Client, const FeatureText& Feature)
    {
        (void)dmui::DrawStyledText(Client, Panel::Tr(Feature.Name), { .tone = dmui::TextTone::kAccent });
        dmui::ui::SameLine();

        switch (Feature.From)
        {
        case Source::Weapon:
            Panel::DrawMuted(Client, Separated(Panel::Tr("Features_FromWeapons", "for the weapons whose mods turn it on")));
            break;
        case Source::Mods:
            Panel::DrawMuted(Client, Separated(Panel::Tr("Features_FromMods", "for the mods that use it")));
            break;
        case Source::Always:
            Panel::DrawMuted(Client, Separated(Panel::Tr("Features_AlwaysOn", "always on")));
            break;
        case Source::Option:
        {
            if (!Feature.Toggle)
            {
                Panel::DrawMuted(Client, Separated(Panel::Tr("Features_Settings", "settings")));
                break;
            }

            const bool On = Settings::GetToggle(*Feature.Toggle);

            (void)dmui::DrawStyledText(Client, Separated(On ? Panel::Tr("Features_SettingOn", "setting: on") : Panel::Tr("Features_SettingOff", "setting: off")),
                { .tone = On ? dmui::TextTone::kSuccess : dmui::TextTone::kMuted });
            break;
        }
        }

        Panel::DrawMuted(Client, Panel::Tr(Feature.Description));
        dmui::ui::Spacing();
    }
}

namespace Panel
{
    void DrawFeatures(dmui::Client& Client)
    {
        (void)Client.DrawSectionHeader(Tr("Page_Features", "Features").c_str());
        DrawMuted(Client,
            Tr("Features_About",
                "Everything Modern Weapon Behavior does. Weapon features work with the weapons whose mods turn them on in their JSON files; "
                "settings are on the Settings pages."));
        dmui::ui::Spacing();

        for (const auto& Group : Groups())
        {
            (void)Client.DrawSectionHeader(Tr(Group.Name).c_str());

            for (const auto& Feature : Group.Features)
                DrawFeature(Client, Feature);
        }
    }
}
