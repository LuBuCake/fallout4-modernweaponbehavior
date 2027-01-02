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
                    { Panel::Loc("Features_LoopedReload", "Looped reload"), Panel::Loc("Features_LoopedReload_Info", "Weapons that load one round at a time loop the reload until the magazine is full or you stop it, just like in FO76 and Starfield."),
                        Source::Weapon, std::nullopt },
                    { Panel::Loc("Features_SightedReload", "Sighted reload"), Panel::Loc("Features_SightedReload_Info", "Lets you keep aiming while reloading, just like in COD and similar games."), Source::Weapon, std::nullopt },
                    { Panel::Loc("Features_TacticalReload", "Tactical reload"), Panel::Loc("Features_TacticalReload_Info", "Plays a different reload animation when there are still rounds in the magazine."), Source::Weapon, std::nullopt },
                    { Panel::Loc("Features_BulletInTheChamber", "Bullet in the chamber"), Panel::Loc("Features_BulletInTheChamber_Info", "Reloading with rounds left in the magazine fills it to its capacity plus one."), Source::Option, Option::BulletInChamber },
                    { Panel::Loc("Features_DropUnspentAmmo", "Drop unspent ammo"), Panel::Loc("Features_DropUnspentAmmo_Info", "Reloading with rounds left in the magazine drops them on the ground."), Source::Option, Option::DropUnspentAmmo },
                    { Panel::Loc("Features_ManualReload", "Manual reload"), Panel::Loc("Features_ManualReload_Info", "Your weapon only reloads when you press the reload button."), Source::Option, Option::ManualReload },
                    { Panel::Loc("Features_QuickReload", "Quick reload"), Panel::Loc("Features_QuickReload_Info", "The emptier the magazine, the faster the reload."), Source::Weapon, std::nullopt },
                } },
            { Panel::Loc("FeatureGroup_Movement", "Movement"),
                {
                    { Panel::Loc("Features_SprintTransitions", "Sprint transitions"), Panel::Loc("Features_SprintTransitions_Info", "Custom animations for starting and stopping a sprint, and for equipping a weapon while sprinting."), Source::Weapon, std::nullopt },
                    { Panel::Loc("Features_TacticalSprint", "Tactical sprint"), Panel::Loc("Features_TacticalSprint_Info", "Press the sprint button again while sprinting to run even faster."), Source::Option, Option::TacticalSprint },
                    { Panel::Loc("Features_Slide", "Slide"), Panel::Loc("Features_Slide_Info", "Crouch while sprinting to slide forward. You go faster downhill, and going uphill ends the slide."), Source::Option, Option::Slide },
                    { Panel::Loc("Features_Lean", "Lean"), Panel::Loc("Features_Lean_Info", "Lean to the left and to the right with hotkeys, in first person, third person and Power Armor."), Source::Option, Option::Lean },
                    { Panel::Loc("Features_CrouchCollision", "Crouch collision"), Panel::Loc("Features_CrouchCollision_Info", "Makes your collision shorter while crouched, so you can go under low obstacles."),
                        Source::Option, Option::CrouchCollision },
                    { Panel::Loc("Features_ThirdPersonSprintFieldOfView", "Third person sprint field of view"), Panel::Loc("Features_ThirdPersonSprintFieldOfView_Info", "The vanilla effect that widens the field of view while sprinting in third person."), Source::Option, Option::ThirdPersonSprintFOV },
                    { Panel::Loc("Features_FullEquipOnWeaponSwitch", "Full equip on weapon switch"), Panel::Loc("Features_FullEquipOnWeaponSwitch_Info", "Switching weapons plays the full equip animation instead of the quick one."), Source::Option, Option::FullEquipOnSwitch },
                } },
            { Panel::Loc("FeatureGroup_Weapon", "Weapon"),
                {
                    { Panel::Loc("Features_InspectAmmoCheckAndSpecialAttack", "Inspect, ammo check and special attack"), Panel::Loc("Features_InspectAmmoCheckAndSpecialAttack_Info", "New animations that can be called from a hotkey or from a mod's script. The ammo check also shows how full the magazine is."),
                        Source::Weapon, std::nullopt },
                    { Panel::Loc("Features_WeaponModeSwitch", "Weapon mode switch"), Panel::Loc("Features_WeaponModeSwitch_Info", "Lets weapons that support it change how they work with the press of a key, without having to draw them again."), Source::Weapon,
                        std::nullopt },
                    { Panel::Loc("Features_SlideLock", "Slide lock"), Panel::Loc("Features_SlideLock_Info", "The slide or bolt stays back when the magazine is empty."), Source::Weapon, std::nullopt },
                    { Panel::Loc("Features_ViewmodelInertia", "Weapon inertia"), Panel::Loc("Features_ViewmodelInertia_Info", "Your weapon smoothly reacts when you look around, move, jump and land in first person."),
                        Source::Option, Option::ViewmodelInertia },
                    { Panel::Loc("Features_WallProximity", "Wall proximity"), Panel::Loc("Features_WallProximity_Info", "Your weapon pulls back when you get too close to walls and objects in first person."),
                        Source::Option, Option::WallProximity },
                    { Panel::Loc("Features_HitReaction", "Hit reaction"), Panel::Loc("Features_HitReaction_Info", "Your weapon is pushed away from the direction of the hits you take in first person."),
                        Source::Option, Option::HitReaction },
                    { Panel::Loc("Features_VanillaMovement", "Vanilla weapon movement"), Panel::Loc("Features_VanillaMovement_Info", "Lets you tone down or turn off the movement that the vanilla weapons already do when you turn, stop, crouch and jump, and stops them from lowering near objects."),
                        Source::Option, std::nullopt },
                    { Panel::Loc("Features_LastShot", "Last shot"), Panel::Loc("Features_LastShot_Info", "A different firing animation for the last round in the magazine."), Source::Weapon, std::nullopt },
                    { Panel::Loc("Features_AimInAndAimOut", "Aim in and aim out"), Panel::Loc("Features_AimInAndAimOut_Info", "Custom animations for entering and leaving ADS."), Source::Weapon, std::nullopt },
                    { Panel::Loc("Features_LowerAndRaiseTheWeapon", "Lower and raise the weapon"), Panel::Loc("Features_LowerAndRaiseTheWeapon_Info", "Lets you lower and raise your weapon with a hotkey."), Source::Always, std::nullopt },
                    { Panel::Loc("Features_ActionsCutTheEquip", "Actions cut the equip"), Panel::Loc("Features_ActionsCutTheEquip_Info", "You can fire, aim, bash, reload, etc. without waiting for the equip animation to finish. First person only."),
                        Source::Always, std::nullopt },
                    { Panel::Loc("Features_SightedFireJiggle", "Sighted fire jiggle"), Panel::Loc("Features_SightedFireJiggle_Info", "The vanilla shake that your weapon does after each shot while aiming."), Source::Option, Option::SightedFireJiggle },
                    { Panel::Loc("Features_WeaponZoomMatchesTheWorld", "Weapon zoom matches the world"), Panel::Loc("Features_WeaponZoomMatchesTheWorld_Info", "Fixes a vanilla issue that zooms your weapon and scope too much when the world and weapon fields of view are different."),
                        Source::Option, Option::ViewmodelZoomMatchesWorld },
                    { Panel::Loc("Features_AimSwayAndHoldBreath", "Aim sway and hold breath"), Panel::Loc("Features_AimSwayAndHoldBreath_Info", "Your aim sways and you can hold your breath to steady it. Works with vanilla scopes, 3D scopes and even without a scope."),
                        Source::Option, std::nullopt },
                } },
            { Panel::Loc("FeatureGroup_Combat", "Combat"),
                {
                    { Panel::Loc("Features_HoldToBlock", "Hold to block"), Panel::Loc("Features_HoldToBlock_Info", "With melee weapons, you keep blocking for as long as you hold the button."), Source::Option, Option::HoldBlock },
                    { Panel::Loc("Features_FireWhileSprinting", "Fire while sprinting"), Panel::Loc("Features_FireWhileSprinting_Info", "Lets you fire your guns while sprinting."), Source::Option, Option::FireWhileSprinting },
                    { Panel::Loc("Features_FireChargedShotOnFullCharge", "Fire charged shot on full charge"), Panel::Loc("Features_FireChargedShotOnFullCharge_Info", "Charged weapons fire on their own at full charge, similar to Destiny 2's fusion rifles."), Source::Option, Option::FusionCharge },
                    { Panel::Loc("Features_HoldToFireSemiAutomatic", "Hold to fire semi-automatic"), Panel::Loc("Features_HoldToFireSemiAutomatic_Info", "Semi-automatic guns keep firing while you hold the trigger."), Source::Option, Option::SemiAutoHold },
                    { Panel::Loc("Features_Overpenetration", "Overpenetration"), Panel::Loc("Features_Overpenetration_Info", "Shots go through up to three targets and stop at the first wall."), Source::Weapon, std::nullopt },
                    { Panel::Loc("Features_Ricochet", "Ricochet"), Panel::Loc("Features_Ricochet_Info", "Shots bounce once off walls and floors, dealing half the damage."), Source::Weapon, std::nullopt },
                    { Panel::Loc("Features_InstantHit", "Instant hit"), Panel::Loc("Features_InstantHit_Info", "Projectiles that stick where they land hit instantly, like a bullet."), Source::Weapon, std::nullopt },
                } },
            { Panel::Loc("FeatureGroup_Animation", "Animation"),
                {
                    { Panel::Loc("Features_AnimationReplacer", "Animation replacer"), Panel::Loc("Features_AnimationReplacer_Info", "Replaces animations in real time based on a set of conditions, similar to Skyrim's Open Animation Replacer."),
                        Source::Weapon, std::nullopt },
                    { Panel::Loc("Features_ArmAnimations", "Arm animations"), Panel::Loc("Features_ArmAnimations_Info", "Animations that only use one arm, so your weapon stays on the screen. Using a stimpak with the left hand, for example."), Source::Mods, std::nullopt },
                    { Panel::Loc("Features_AnimationAnnotations", "Animation annotations"), Panel::Loc("Features_AnimationAnnotations_Info", "Mods can fire any ammo, use an item or cast a spell from any animation."), Source::Mods, std::nullopt },
                    { Panel::Loc("Features_ThirdPersonFixes", "Third person fixes"), Panel::Loc("Features_ThirdPersonFixes_Info", "Fixes for vanilla third person issues related to reloads, bolt action weapons and the automatic fire rate."), Source::Always,
                        std::nullopt },
                } },
            { Panel::Loc("FeatureGroup_Interface", "Interface"),
                {
                    { Panel::Loc("Features_WeaponHUD", "Weapon HUD"), Panel::Loc("Features_WeaponHUD_Info", "Replaces the vanilla ammo counter with a new HUD that shows more information about your equipped weapon."), Source::Option, Option::WeaponHUD },
                    { Panel::Loc("Features_Exclusions", "Exclusions"), Panel::Loc("Features_Exclusions_Info", "Lets you remove features from any weapon or keyword, in Tools > Exclusions."), Source::Always, std::nullopt },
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
            Panel::DrawMuted(Client, Separated(Panel::Tr("Features_FromWeapons", "for weapons with support for it")));
            break;
        case Source::Mods:
            Panel::DrawMuted(Client, Separated(Panel::Tr("Features_FromMods", "for mods that use it")));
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
                "Everything that MWB does. Weapon features only work with weapons whose mods support them. The others can be changed in the Settings pages."));
        dmui::ui::Spacing();

        for (const auto& Group : Groups())
        {
            (void)Client.DrawSectionHeader(Tr(Group.Name).c_str());

            for (const auto& Feature : Group.Features)
                DrawFeature(Client, Feature);
        }
    }
}
