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

#include "Panel.h"
#include "Common.h"
#include "Movement/Lean.h"
#include "Papyrus/Papyrus.h"
#include "Settings/Settings.h"

#include <DearModdingUI/Client.h>
#include <DearModdingUI/UI.h>

namespace
{
    using Panel::Loc;
    using Panel::Tr;
    using Settings::Option;

    constexpr auto ClientName = "Modern Weapon Behavior";
    constexpr auto SettingsCategory = "settings";
    constexpr auto ToolsCategory = "tools";
    constexpr auto AuthorsCategory = "authors";
    constexpr auto NexusPage = "https://www.nexusmods.com/fallout4/mods/109700";
    constexpr auto SourcePage = "https://github.com/LuBuCake/fallout4-modernweaponbehavior";
    constexpr auto RegistrationAbiMinor = 2u;

    struct OptionText
    {
        Option                Which;
        const char*           ID;
        Panel::Text           Label;
        Panel::Text           Description;
        std::optional<Option> Parent;
    };

    struct GroupText
    {
        const char*             ID;
        Panel::Text             Label;
        std::vector<OptionText> Options;
    };

    struct PageText
    {
        const char*            ID;
        Panel::Text            Label;
        Panel::Text            Summary;
        const char*            Icon;
        std::vector<GroupText> Groups;
    };

    [[nodiscard]] dmui::Version PluginVersion()
    {
        const auto Plugin = F4SE::PluginVersionData::GetSingleton();

        if (!Plugin)
            return {};

        return { static_cast<std::uint16_t>(Plugin->GetPluginVersion().major()), static_cast<std::uint16_t>(Plugin->GetPluginVersion().minor()) };
    }

    [[nodiscard]] dmui::Client& Host()
    {
        static dmui::Client Made{ Panel::ClientID, ClientName, PluginVersion(), "crosshair" };

        return Made;
    }

    [[nodiscard]] const char* Name(const Panel::Text& Which)
    {
        return Panel::Registered(Which.Key, Which.English, Host().AbiMinor() >= RegistrationAbiMinor);
    }

    void Committed()
    {
        Settings::Save();
    }

    [[nodiscard]] std::function<bool()> EnabledBy(const std::optional<Option>& Parent)
    {
        if (!Parent)
            return {};

        return [Which = *Parent] { return Settings::GetToggle(Which); };
    }

    [[nodiscard]] dmui::SettingDescriptor ToggleRow(const OptionText& Text)
    {
        const auto Which = Text.Which;

        return {
            .id = Text.ID,
            .label = Tr(Text.Label),
            .description = Tr(Text.Description),
            .control = dmui::CheckboxSettingControl{},
            .defaultValue = Settings::DefaultToggle(Which),
            .binding = dmui::BindSetting(
                [Which] { return Settings::GetToggle(Which); },
                [Which](bool Value)
                {
                    Settings::SetToggle(Which, Value);
                    return Settings::GetToggle(Which);
                }),
            .applyTiming = dmui::SettingApplyTiming::kImmediate,
            .isEnabled = EnabledBy(Text.Parent),
            .isModified = [Which] { return Settings::GetToggle(Which) != Settings::DefaultToggle(Which); },
            .onEdit = [](const dmui::SettingEditEvent& Edit)
            {
                if (Edit.completed)
                    Committed();
            },
        };
    }

    [[nodiscard]] dmui::SettingDescriptor NumberRow(const OptionText& Text)
    {
        const auto Which = Text.Which;
        const auto Limits = Settings::NumberRange(Which);

        return {
            .id = Text.ID,
            .label = Tr(Text.Label),
            .description = Tr(Text.Description),
            .control = dmui::DoubleSettingControl{
                .range = dmui::NumericSettingRange<double>{ Limits.Minimum, Limits.Maximum },
                .quantization = dmui::NumericQuantization<double>{ 0.05, 0.0 },
                .format = "%.2f",
            },
            .defaultValue = static_cast<double>(Settings::DefaultNumber(Which)),
            .binding = dmui::BindSetting(
                [Which] { return static_cast<double>(Settings::GetNumber(Which)); },
                [Which](double Value)
                {
                    Settings::SetNumber(Which, static_cast<float>(Value));
                    return static_cast<double>(Settings::GetNumber(Which));
                }),
            .applyTiming = dmui::SettingApplyTiming::kImmediate,
            .isEnabled = EnabledBy(Text.Parent),
            .isModified = [Which] { return std::abs(Settings::GetNumber(Which) - Settings::DefaultNumber(Which)) > 0.001f; },
            .onEdit = [](const dmui::SettingEditEvent& Edit)
            {
                if (Edit.completed)
                    Committed();
            },
        };
    }

    [[nodiscard]] std::vector<PageText> SettingsPages()
    {
        return {
            { "reload", Loc("Page_Reload", "Reload"), Loc("Page_Reload_Summary", "Bullet in the chamber, unspent ammo and manual reload."), "arrows-clockwise",
                { { "reload", Loc("Group_Reload", "Reload"),
                    { { Option::BulletInChamber, "bullet-in-chamber", Loc("Option_BulletInChamber", "Bullet in the chamber"),
                          Loc("Option_BulletInChamber_Info",
                              "Reloading with rounds left in the magazine fills it to its capacity plus one, since there is still a round in the chamber. Reloading from empty only fills it to its capacity. Looped reloads, single-shot weapons, fusion cores and the weapons in the exclusions (like revolvers) don't use it."),
                          std::nullopt },
                        { Option::BulletInChamberTacticalOnly, "bullet-in-chamber-tactical", Loc("Option_BulletInChamberTacticalOnly", "Only with tactical reload"),
                            Loc("Option_BulletInChamberTacticalOnly_Info", "Only weapons with a first person tactical reload get the extra round."), Option::BulletInChamber },
                        { Option::DropUnspentAmmo, "drop-unspent-ammo", Loc("Option_DropUnspentAmmo", "Drop unspent ammo on reload"),
                            Loc("Option_DropUnspentAmmo_Info",
                                "Reloading with rounds left in the magazine drops them on the ground. If Bullet in the chamber is on, the round in the chamber stays in the weapon."),
                            std::nullopt },
                        { Option::ManualReload, "manual-reload", Loc("Option_ManualReload", "Manual reload"),
                            Loc("Option_ManualReload_Info",
                                "Your weapon only reloads when you press the reload button. Pulling the trigger on an empty magazine plays the dry fire sound instead."),
                            std::nullopt } } } } },
            { "weapons", Loc("Page_Weapons", "Weapons"), Loc("Page_Weapons_Summary", "Slide lock, weapon inertia, wall proximity, hit reaction, vanilla weapon movement, aiming and combat."), "gun",
                { { "weapon", Loc("Group_Weapon", "Weapon"),
                      { { Option::SlideLock, "slide-lock", Loc("Option_SlideLock", "Slide lock"),
                            Loc("Option_SlideLock_Info", "The slide or bolt stays back when the magazine is empty. It only works with weapons whose mods set it up."), std::nullopt },
                          { Option::FullEquipOnSwitch, "full-equip", Loc("Option_FullEquipOnSwitch", "Full equip on weapon switch"),
                              Loc("Option_FullEquipOnSwitch_Info", "Switching from one weapon to another plays the full equip animation instead of the quick one."),
                              std::nullopt } } },
                    { "viewmodel-inertia", Loc("Group_ViewmodelInertia", "Weapon inertia"),
                        { { Option::ViewmodelInertia, "viewmodel-inertia", Loc("Option_ViewmodelInertia", "Weapon inertia"),
                              Loc("Option_ViewmodelInertia_Info", "Your weapon smoothly reacts when you look around, move, jump and land in first person. It is only visual and doesn't change where you shoot."),
                              std::nullopt },
                            { Option::ViewmodelInertiaTurning, "viewmodel-inertia-turning", Loc("Option_ViewmodelInertiaTurning", "Looking around"),
                                Loc("Option_ViewmodelInertiaTurning_Info", "How much your weapon moves when you look around. It lags behind the camera below 0 and moves ahead of it above 0. 0 turns this part off."), Option::ViewmodelInertia },
                            { Option::ViewmodelInertiaTurningTilt, "viewmodel-inertia-turning-tilt", Loc("Option_ViewmodelInertiaTurningTilt", "Tilt when looking around"),
                                Loc("Option_ViewmodelInertiaTurningTilt_Info", "How much your weapon tilts when you look to the sides. It tilts to the side you are turning to above 0 and to the other side below 0. 0 turns this part off."), Option::ViewmodelInertia },
                            { Option::ViewmodelInertiaMovement, "viewmodel-inertia-movement", Loc("Option_ViewmodelInertiaMovement", "Movement"),
                                Loc("Option_ViewmodelInertiaMovement_Info", "How much your weapon moves when you walk. It lags behind you below 0 and moves ahead of you above 0. 0 turns this part off."), Option::ViewmodelInertia },
                            { Option::ViewmodelInertiaMovementTilt, "viewmodel-inertia-movement-tilt", Loc("Option_ViewmodelInertiaMovementTilt", "Tilt when moving"),
                                Loc("Option_ViewmodelInertiaMovementTilt_Info", "How much your weapon tilts when you walk sideways. It tilts to the side you are moving to above 0 and to the other side below 0. 0 turns this part off."), Option::ViewmodelInertia },
                            { Option::ViewmodelInertiaFalling, "viewmodel-inertia-falling", Loc("Option_ViewmodelInertiaFalling", "Jumping and landing"),
                                Loc("Option_ViewmodelInertiaFalling_Info", "How much your weapon moves when you jump, fall and land. Below 0 it lags behind, so it rises as you fall and dips when you land. Above 0 it does the opposite. 0 turns this part off."), Option::ViewmodelInertia },
                            { Option::ViewmodelInertiaAiming, "viewmodel-inertia-aiming", Loc("Option_ViewmodelInertiaAiming", "While aiming"),
                                Loc("Option_ViewmodelInertiaAiming_Info", "How much of the inertia is kept while aiming. The sights leave the center of the screen as the weapon moves, so 0 keeps them still."),
                                Option::ViewmodelInertia },
                            { Option::ViewmodelInertiaSprinting, "viewmodel-inertia-sprinting", Loc("Option_ViewmodelInertiaSprinting", "While sprinting"),
                                Loc("Option_ViewmodelInertiaSprinting_Info", "How much of the inertia is kept while sprinting and sliding."), Option::ViewmodelInertia },
                            { Option::ViewmodelInertiaReloading, "viewmodel-inertia-reloading", Loc("Option_ViewmodelInertiaReloading", "While reloading"),
                                Loc("Option_ViewmodelInertiaReloading_Info", "How much of the inertia is kept while reloading, throwing grenades and bashing."), Option::ViewmodelInertia },
                            { Option::ViewmodelInertiaInspecting, "viewmodel-inertia-inspecting", Loc("Option_ViewmodelInertiaInspecting", "While inspecting"),
                                Loc("Option_ViewmodelInertiaInspecting_Info", "How much of the inertia is kept while inspecting your weapon or checking its ammo."), Option::ViewmodelInertia },
                            { Option::ViewmodelInertiaSmoothness, "viewmodel-inertia-smoothness", Loc("Option_ViewmodelInertiaSmoothness", "Smoothness"),
                                Loc("Option_ViewmodelInertiaSmoothness_Info", "0 makes your weapon catch up quickly, and 1 makes it slow and floaty."), Option::ViewmodelInertia } } },
                    { "wall-proximity", Loc("Group_WallProximity", "Wall proximity"),
                        { { Option::WallProximity, "wall-proximity", Loc("Option_WallProximity", "Wall proximity"),
                              Loc("Option_WallProximity_Info", "Your weapon pulls back when you get too close to walls and objects in first person. You can still fire normally, and characters don't count."), std::nullopt },
                            { Option::WallProximityDistance, "wall-proximity-distance", Loc("Option_WallProximityDistance", "Extra distance"),
                                Loc("Option_WallProximityDistance_Info", "Your weapon starts to pull back when the muzzle is this close to a wall. The length of the weapon is measured on its own."), Option::WallProximity },
                            { Option::WallProximityPullBack, "wall-proximity-pull-back", Loc("Option_WallProximityPullBack", "Pull back"),
                                Loc("Option_WallProximityPullBack_Info", "How far back your weapon can go. If it goes too far, you may see where the arms end."), Option::WallProximity },
                            { Option::WallProximityCrouched, "wall-proximity-crouched", Loc("Option_WallProximityCrouched", "Pull back while crouched"),
                                Loc("Option_WallProximityCrouched_Info", "How far back your weapon stays while crouched, as a part of Pull back. At 0.30, it stays at 30% of it and only goes further back when a wall would push it past that. 0 turns this part off."), Option::WallProximity },
                            { Option::WallProximityRaise, "wall-proximity-raise", Loc("Option_WallProximityRaise", "Raise or lower"),
                                Loc("Option_WallProximityRaise_Info", "How many degrees your weapon turns up (above 0) or down (below 0) when you are very close."), Option::WallProximity },
                            { Option::WallProximityTurn, "wall-proximity-turn", Loc("Option_WallProximityTurn", "Turn to the side"),
                                Loc("Option_WallProximityTurn_Info", "How many degrees your weapon turns to the right (above 0) or to the left (below 0) when you are very close."), Option::WallProximity },
                            { Option::WallProximityTilt, "wall-proximity-tilt", Loc("Option_WallProximityTilt", "Tilt"),
                                Loc("Option_WallProximityTilt_Info", "How many degrees your weapon tilts to the right (above 0) or to the left (below 0) when you are very close."), Option::WallProximity },
                            { Option::WallProximityAiming, "wall-proximity-aiming", Loc("Option_WallProximityAiming", "While aiming"),
                                Loc("Option_WallProximityAiming_Info", "How much of the effect is kept while aiming. 0 keeps your sights in place."), Option::WallProximity },
                            { Option::WallProximitySprinting, "wall-proximity-sprinting", Loc("Option_WallProximitySprinting", "While sprinting"),
                                Loc("Option_WallProximitySprinting_Info", "How much of the effect is kept while sprinting and sliding."), Option::WallProximity },
                            { Option::WallProximityReloading, "wall-proximity-reloading", Loc("Option_WallProximityReloading", "While reloading"),
                                Loc("Option_WallProximityReloading_Info", "How much of the effect is kept while reloading, throwing grenades and bashing."), Option::WallProximity },
                            { Option::WallProximityInspecting, "wall-proximity-inspecting", Loc("Option_WallProximityInspecting", "While inspecting"),
                                Loc("Option_WallProximityInspecting_Info", "How much of the effect is kept while inspecting your weapon or checking its ammo."), Option::WallProximity },
                            { Option::WallProximitySmoothness, "wall-proximity-smoothness", Loc("Option_WallProximitySmoothness", "Smoothness"),
                                Loc("Option_WallProximitySmoothness_Info", "0 makes your weapon react quickly, and 1 makes it slow and smooth."), Option::WallProximity } } },
                    { "hit-reaction", Loc("Group_HitReaction", "Hit reaction"),
                        { { Option::HitReaction, "hit-reaction", Loc("Option_HitReaction", "Hit reaction"),
                              Loc("Option_HitReaction_Info", "Your weapon is pushed away from the direction of the hits you take in first person. Poison, radiation, bleeding and falls don't count."), std::nullopt },
                            { Option::HitReactionPush, "hit-reaction-push", Loc("Option_HitReactionPush", "Push"),
                                Loc("Option_HitReactionPush_Info", "How far your weapon is pushed when you are hit."), Option::HitReaction },
                            { Option::HitReactionRotation, "hit-reaction-rotation", Loc("Option_HitReactionRotation", "Rotation"),
                                Loc("Option_HitReactionRotation_Info", "How much your weapon turns away when you are hit."), Option::HitReaction },
                            { Option::HitReactionTilt, "hit-reaction-tilt", Loc("Option_HitReactionTilt", "Tilt"),
                                Loc("Option_HitReactionTilt_Info", "How much your weapon tilts when you are hit from the sides."), Option::HitReaction },
                            { Option::HitReactionWeakest, "hit-reaction-weakest", Loc("Option_HitReactionWeakest", "Weak hits"),
                                Loc("Option_HitReactionWeakest_Info", "How strong the reaction to the weakest hits is. It grows with the damage, up to 1 when a hit takes a quarter of your health."), Option::HitReaction },
                            { Option::HitReactionExplosions, "hit-reaction-explosions", Loc("Option_HitReactionExplosions", "Explosions"),
                                Loc("Option_HitReactionExplosions_Info", "How strong the reaction to explosions is compared to other hits."), Option::HitReaction },
                            { Option::HitReactionShake, "hit-reaction-shake", Loc("Option_HitReactionShake", "Explosion shake"),
                                Loc("Option_HitReactionShake_Info", "How much your weapon shakes for a moment after an explosion. 0 turns this part off."), Option::HitReaction },
                            { Option::HitReactionBlocking, "hit-reaction-blocking", Loc("Option_HitReactionBlocking", "While blocking"),
                                Loc("Option_HitReactionBlocking_Info", "How much of the reaction is kept when you block the hit."), Option::HitReaction },
                            { Option::HitReactionPowerArmor, "hit-reaction-power-armor", Loc("Option_HitReactionPowerArmor", "In Power Armor"),
                                Loc("Option_HitReactionPowerArmor_Info", "How much of the reaction is kept while wearing Power Armor."), Option::HitReaction },
                            { Option::HitReactionAiming, "hit-reaction-aiming", Loc("Option_HitReactionAiming", "While aiming"),
                                Loc("Option_HitReactionAiming_Info", "How much of the reaction is kept while aiming."), Option::HitReaction },
                            { Option::HitReactionSprinting, "hit-reaction-sprinting", Loc("Option_HitReactionSprinting", "While sprinting"),
                                Loc("Option_HitReactionSprinting_Info", "How much of the reaction is kept while sprinting and sliding."), Option::HitReaction },
                            { Option::HitReactionReloading, "hit-reaction-reloading", Loc("Option_HitReactionReloading", "While reloading"),
                                Loc("Option_HitReactionReloading_Info", "How much of the reaction is kept while reloading, throwing grenades and bashing."), Option::HitReaction },
                            { Option::HitReactionInspecting, "hit-reaction-inspecting", Loc("Option_HitReactionInspecting", "While inspecting"),
                                Loc("Option_HitReactionInspecting_Info", "How much of the reaction is kept while inspecting your weapon or checking its ammo."), Option::HitReaction },
                            { Option::HitReactionSmoothness, "hit-reaction-smoothness", Loc("Option_HitReactionSmoothness", "Smoothness"),
                                Loc("Option_HitReactionSmoothness_Info", "0 makes the reaction quick and sharp, and 1 makes it slow and soft."), Option::HitReaction } } },
                    { "vanilla-movement", Loc("Group_VanillaMovement", "Vanilla weapon movement"),
                        { { Option::VanillaTurning, "vanilla-turning", Loc("Option_VanillaTurning", "While turning"),
                              Loc("Option_VanillaTurning_Info", "How much your weapon follows the vanilla movement when you look around. 0 turns this part off."), std::nullopt },
                            { Option::VanillaTurningAiming, "vanilla-turning-aiming", Loc("Option_VanillaTurningAiming", "While turning and aiming"),
                                Loc("Option_VanillaTurningAiming_Info", "The same as the previous one, but while aiming."), std::nullopt },
                            { Option::VanillaStopping, "vanilla-stopping", Loc("Option_VanillaStopping", "Shake when you stop"),
                                Loc("Option_VanillaStopping_Info", "The vanilla shake that your weapon does when you stop moving, land or finish some actions."), std::nullopt },
                            { Option::VanillaCrouching, "vanilla-crouching", Loc("Option_VanillaCrouching", "Shake when you crouch"),
                                Loc("Option_VanillaCrouching_Info", "The vanilla shake that your weapon does when you crouch and stand up."), std::nullopt },
                            { Option::VanillaJumping, "vanilla-jumping", Loc("Option_VanillaJumping", "While jumping"),
                                Loc("Option_VanillaJumping_Info", "How much your weapon follows the vanilla movement when you jump, fall and land. 0 turns this part off."), std::nullopt },
                            { Option::VanillaGunDown, "vanilla-gun-down", Loc("Option_VanillaGunDown", "Lower the weapon near objects"),
                                Loc("Option_VanillaGunDown_Info", "Your character lowers the weapon when you get too close to something. Turning it off also disables the vanilla lean around corners while aiming. The weapon is still lowered when you talk to someone."), std::nullopt } } },
                    { "aiming", Loc("Group_Aiming", "Aiming"),
                        { { Option::SightedFireJiggle, "sighted-fire-jiggle", Loc("Option_SightedFireJiggle", "Sighted fire jiggle"),
                              Loc("Option_SightedFireJiggle_Info", "The vanilla shake that your weapon does after each shot while aiming in first person."),
                              std::nullopt },
                            { Option::AimWobbleVanillaScopes, "sway-regular-scopes", Loc("Option_AimWobbleVanillaScopes", "Sway with regular scopes"),
                                Loc("Option_AimWobbleVanillaScopes_Info", "Your aim sways while using the vanilla scopes. Hold your breath (Alt / L3) to steady it."),
                                std::nullopt },
                            { Option::AimWobble3DScopes, "sway-3d-scopes", Loc("Option_AimWobble3DScopes", "Sway with 3D scopes"),
                                Loc("Option_AimWobble3DScopes_Info", "Your aim also sways while using 3D scopes, like the ones from See Through Scopes."), std::nullopt },
                            { Option::AimWobbleNoScope, "sway-no-scope", Loc("Option_AimWobbleNoScope", "Sway without a scope"),
                                Loc("Option_AimWobbleNoScope_Info", "Your aim also sways with iron sights and reflex sights, which never happens in vanilla."), std::nullopt },
                            { Option::HoldBreathCenters, "hold-breath-centers", Loc("Option_HoldBreathCenters", "Holding breath centers the aim"),
                                Loc("Option_HoldBreathCenters_Info",
                                    "Holding your breath smoothly brings the aim back to the center in half a second, and the sway returns when you let go. In vanilla the sway just freezes where it is. Recommended if you use the sway without a scope."),
                                std::nullopt },
                            { Option::ViewmodelZoomMatchesWorld, "viewmodel-zoom-matches-world", Loc("Option_ViewmodelZoomMatchesWorld", "Weapon zoom matches the world"),
                                Loc("Option_ViewmodelZoomMatchesWorld_Info",
                                    "Fixes a vanilla issue that zooms your weapon and scope too much when aiming with a world field of view higher than the weapon's. Nothing changes if both are the same."),
                                std::nullopt } } },
                    { "combat", Loc("Group_Combat", "Combat"),
                        { { Option::HoldBlock, "hold-block", Loc("Option_HoldBlock", "Hold to block"),
                              Loc("Option_HoldBlock_Info", "With melee weapons, you keep blocking for as long as you hold the block button. While blocking, you move 50% slower and your action points don't recover."),
                              std::nullopt },
                            { Option::FireWhileSprinting, "fire-while-sprinting", Loc("Option_FireWhileSprinting", "Fire while sprinting"),
                                Loc("Option_FireWhileSprinting_Info", "Lets you fire your guns while sprinting in first person. You go right back to sprinting after the shot."),
                                std::nullopt },
                            { Option::FusionCharge, "fusion-charge", Loc("Option_FusionCharge", "Fire charged shot on full charge"),
                                Loc("Option_FusionCharge_Info",
                                    "Weapons that charge while you hold the trigger fire on their own at full charge, similar to Destiny 2's fusion rifles. Releasing the trigger earlier cancels the shot."),
                                std::nullopt },
                            { Option::SemiAutoHold, "semi-auto-hold", Loc("Option_SemiAutoHold", "Hold to fire semi-automatic"),
                                Loc("Option_SemiAutoHold_Info", "Semi-automatic guns keep firing while you hold the trigger, so you don't have to press it for every shot."),
                                std::nullopt } } } } },
            { "movement", Loc("Page_Movement", "Movement"), Loc("Page_Movement_Summary", "Tactical sprint, slide, lean, crouch collision and the sprint camera."), "person-simple-run",
                { { "tactical-sprint", Loc("Group_TacticalSprint", "Tactical sprint"),
                      { { Option::TacticalSprint, "tactical-sprint", Loc("Option_TacticalSprint", "Tactical sprint"),
                            Loc("Option_TacticalSprint_Info",
                                "Press the sprint button again while sprinting to run even faster, just like in Call of Duty. It drains more action points."),
                            std::nullopt },
                          { Option::TacticalSprintSpeed, "tactical-sprint-speed", Loc("Option_TacticalSprintSpeed", "Speed"),
                              Loc("Option_TacticalSprintSpeed_Info", "How fast the tactical sprint is compared to the normal sprint."), Option::TacticalSprint },
                          { Option::TacticalSprintActionPoints, "tactical-sprint-action-points", Loc("Option_TacticalSprintActionPoints", "Action points drain"),
                              Loc("Option_TacticalSprintActionPoints_Info", "How many action points the tactical sprint drains compared to the normal sprint. In power armor it drains the fusion core instead."),
                              Option::TacticalSprint },
                          { Option::TacticalSprintAnimation, "tactical-sprint-animation", Loc("Option_TacticalSprintAnimation", "Animation speed"),
                              Loc("Option_TacticalSprintAnimation_Info", "How fast the sprint animation plays with weapons that don't have their own tactical sprint animation."),
                              Option::TacticalSprint },
                          { Option::TacticalSprintOnlyDrains, "tactical-sprint-only-drains", Loc("Option_TacticalSprintOnlyDrains", "Only tactical sprint drains AP"),
                              Loc("Option_TacticalSprintOnlyDrains_Info",
                                  "The normal sprint no longer drains action points, even in power armor, but they recover more slowly while you sprint. Running out of them during the tactical sprint still tires you out."),
                              Option::TacticalSprint },
                          { Option::TacticalSprintRegen, "tactical-sprint-regen", Loc("Option_TacticalSprintRegen", "Action points regen while sprinting"),
                              Loc("Option_TacticalSprintRegen_Info",
                                  "How fast your action points recover during the normal sprint when only the tactical sprint drains them. 0 means they don't recover and 1 is the usual speed."),
                              Option::TacticalSprintOnlyDrains } } },
                    { "slide", Loc("Group_Slide", "Slide"),
                        { { Option::Slide, "slide", Loc("Option_Slide", "Slide"),
                              Loc("Option_Slide_Info",
                                  "Crouch while sprinting in first person to slide forward. You can't aim, fire, reload or stand up right at the start. After that, crouch again to stand up."),
                              std::nullopt },
                            { Option::SlideDuration, "slide-duration", Loc("Option_SlideDuration", "Duration"), Loc("Option_SlideDuration_Info", "How long the slide lasts, in seconds."),
                                Option::Slide },
                            { Option::SlideCommittedTime, "slide-committed-time", Loc("Option_SlideCommittedTime", "Committed time"),
                                Loc("Option_SlideCommittedTime_Info", "How long you can't aim, fire, reload or stand up after starting a slide, in seconds. It can't be longer than the slide."), Option::Slide },
                            { Option::SlideSpeed, "slide-speed", Loc("Option_SlideSpeed", "Speed"),
                                Loc("Option_SlideSpeed_Info", "How fast the slide starts compared to the sprint you were doing."), Option::Slide },
                            { Option::SlideSlopeSpeed, "slide-slope-speed", Loc("Option_SlideSlopeSpeed", "Downhill speed"),
                                Loc("Option_SlideSlopeSpeed_Info",
                                    "Sliding downhill makes you go faster and keeps the slide going, and steeper slopes speed you up more. This is the maximum speed compared to the slide's starting speed. Sliding uphill ends the slide."),
                                Option::Slide },
                            { Option::SlideUphillGrace, "slide-uphill-grace", Loc("Option_SlideUphillGrace", "Uphill grace"),
                                Loc("Option_SlideUphillGrace_Info", "How much of the slide, from its start, can go uphill without ending."), Option::Slide },
                            { Option::SlideSteerResistance, "slide-steer-resistance", Loc("Option_SlideSteerResistance", "Steering resistance"),
                                Loc("Option_SlideSteerResistance_Info", "How hard it is to steer the slide left and right. 0 turns immediately and 1 keeps the direction that you started in."),
                                Option::Slide } } },
                    { "lean", Loc("Group_Lean", "Lean"),
                        { { Option::Lean, "lean", Loc("Option_Lean", "Lean"),
                              Loc("Option_Lean_Info", "Lets you lean to the left and to the right with the Lean left and Lean right hotkeys, in first person, third person and Power Armor. Sprinting ends the lean, and walls limit how far you can go."), std::nullopt },
                            { Option::LeanToggle, "lean-toggle", Loc("Option_LeanToggle", "Press to toggle"),
                                Loc("Option_LeanToggle_Info", "Press the hotkey once to lean and again to go back, instead of holding it."), Option::Lean },
                            { Option::LeanAutomatic, "lean-automatic", Loc("Option_LeanAutomatic", "Lean automatically while aiming"),
                                Loc("Option_LeanAutomatic_Info", "Aiming a gun when something is right in front of you leans to the side that has a clear view, similar to vanilla. The hotkeys still work and come first."), Option::Lean },
                            { Option::LeanReplacesVanilla, "lean-replaces-vanilla", Loc("Option_LeanReplacesVanilla", "Turn off the vanilla lean"),
                                Loc("Option_LeanReplacesVanilla_Info", "Stops the vanilla lean, which moves your character to the side when you aim next to a corner. Your character can still rise to aim over low cover while crouched."), Option::Lean },
                            { Option::LeanDistance, "lean-distance", Loc("Option_LeanDistance", "Distance"),
                                Loc("Option_LeanDistance_Info", "How far to the side you can lean."), Option::Lean },
                            { Option::LeanAngle, "lean-angle", Loc("Option_LeanAngle", "Camera tilt"),
                                Loc("Option_LeanAngle_Info", "How many degrees the camera tilts in first person. 0 keeps it straight."), Option::Lean },
                            { Option::LeanSmoothness, "lean-smoothness", Loc("Option_LeanSmoothness", "Smoothness"),
                                Loc("Option_LeanSmoothness_Info", "0 makes the lean quick, and 1 makes it slow and smooth."), Option::Lean } } },
                    { "crouch", Loc("Group_Crouch", "Crouching"),
                        { { Option::CrouchCollision, "crouch-collision", Loc("Option_CrouchCollision", "Crouch collision"),
                              Loc("Option_CrouchCollision_Info",
                                  "Makes your collision shorter while crouched, so you can go under low obstacles. You stay crouched until there is enough room to stand up. In vanilla your collision keeps its standing height."),
                              std::nullopt } } },
                    { "camera", Loc("Group_Camera", "Camera"),
                        { { Option::ThirdPersonSprintFOV, "third-person-sprint-fov", Loc("Option_ThirdPersonSprintFOV", "Third person sprint field of view"),
                              Loc("Option_ThirdPersonSprintFOV_Info", "The vanilla effect that widens the field of view while sprinting in third person."), std::nullopt } } } } },
            { "interface", Loc("Page_Interface", "Interface"), Loc("Page_Interface_Summary", "The weapon HUD and the ammo check."), "monitor",
                { { "hud", Loc("Group_HUD", "HUD"),
                    { { Option::WeaponHUD, "weapon-hud", Loc("Option_WeaponHUD", "Weapon HUD"),
                          Loc("Option_WeaponHUD_Info",
                              "Replaces the vanilla ammo counter with a new HUD that shows the weapon's name, ammo, fire mode, grenades and magazine count."),
                          std::nullopt },
                        { Option::WeaponHUDAlwaysVisible, "weapon-hud-always-visible", Loc("Option_WeaponHUDAlwaysVisible", "Always visible"),
                            Loc("Option_WeaponHUDAlwaysVisible_Info",
                                "The weapon HUD stays on the screen while you have a gun out, without fading out after a few seconds. It is still hidden when the weapon is holstered and when the game hides the ammo counter, like in power armor."),
                            Option::WeaponHUD },
                        { Option::AmmoCheckEveryGun, "ammo-check-every-gun", Loc("Option_AmmoCheckEveryGun", "Ammo check on every gun"),
                            Loc("Option_AmmoCheckEveryGun_Info",
                                "Lets you check the ammo of guns that don't have an ammo check animation. It only shows how full the magazine is."),
                            std::nullopt } } } } },
            { "debug", Loc("Page_Debug", "Debug"), Loc("Page_Debug_Summary", "Detailed log for mod authors."), "bug",
                { { "authors", Loc("Group_ModAuthors", "Mod authors"),
                    { { Option::VerboseLog, "verbose-log", Loc("Option_VerboseLog", "Detailed log"),
                          Loc("Option_VerboseLog_Info",
                              "Logs everything that MWB does to MWB.log (Documents\\My Games\\Fallout4\\F4SE). Only useful if you are testing your own weapons or reporting a problem."),
                          std::nullopt } } } } },
        };
    }

    [[nodiscard]] dmui::SettingsPage MakeSettingsPage(const PageText& Text)
    {
        dmui::SettingsPage Page;
        std::vector<Option> Options;

        for (const auto& Group : Text.Groups)
        {
            dmui::SettingGroup Made{ .id = Group.ID, .label = Tr(Group.Label) };

            for (const auto& Row : Group.Options)
            {
                Made.settings.push_back(Settings::IsToggle(Row.Which) ? ToggleRow(Row) : NumberRow(Row));
                Options.push_back(Row.Which);
            }

            Page.groups.push_back(std::move(Made));
        }

        Page.actions = {
            .showReset = true,
            .reset = [Options]
            {
                for (const auto Which : Options)
                    Settings::SetNumber(Which, Settings::DefaultNumber(Which));

                Settings::Save();
            },
        };
        Page.filterOptions = { .showSearch = false, .showModifiedOnly = false };

        return Page;
    }

    void AddSettingsPage(dmui::Client& Client, const PageText& Text, std::int32_t SortKey)
    {
        (void)Client.AddPage({ .id = Text.ID, .displayName = Name(Text.Label), .categoryId = SettingsCategory, .summary = Name(Text.Summary), .sortKey = SortKey,
                                 .kind = DMUI_PAGE_KIND_SETTINGS, .iconName = Text.Icon },
            [Text, Made = std::optional<dmui::SettingsPage>{}, Final = false]() mutable
            {
                if (!Made || !Final)
                {
                    Final = Panel::LanguageKnown();
                    Made = MakeSettingsPage(Text);
                }

                Made->Draw(Host());
            });
    }

    void DrawHome()
    {
        auto& Client = Host();
        const auto Plugin = F4SE::PluginVersionData::GetSingleton();
        const auto Version = Plugin ? std::format("{}.{}.{}", Plugin->GetPluginVersion().major(), Plugin->GetPluginVersion().minor(), Plugin->GetPluginVersion().patch()) : "?"s;
        const auto Runtime = std::format("{}", REX::FModule::GetExecutingModule().GetFileVersion());

        (void)Client.DrawSectionHeader(ClientName);
        (void)dmui::DrawStyledText(Client,
            Tr("Home_About",
                "An all-in-one dependency for your weapon mods, featuring a plethora of new features to enhance Fallout 4's gunplay. Your settings are applied immediately and saved to Data\\F4SE\\Plugins\\MWB_Custom.ini. The JSON files in Data\\F4SE\\Plugins\\MWB define which weapons use each feature."),
            { .tone = dmui::TextTone::kMuted, .wrapped = true });
        dmui::ui::Spacing();
        (void)dmui::DrawLabeledValue(Client, Tr("Home_Version", "Version"), Version, { .valueStyle = { .tone = dmui::TextTone::kAccent } });
        (void)dmui::DrawLabeledValue(Client, Tr("Home_GameRuntime", "Game runtime"), Runtime);
        (void)dmui::DrawLabeledValue(Client, Tr("Option_VerboseLog", "Detailed log"), Settings::VerboseLog() ? Tr("Common_On", "On") : Tr("Common_Off", "Off"));
        dmui::ui::Spacing();

        const std::array Links{
            dmui::Link{ .label = "Nexus Mods", .external = { .targetKind = DMUI_EXTERNAL_TARGET_URI, .target = NexusPage }, .action = dmui::LinkAction::kOpenExternal },
            dmui::Link{ .label = Tr("Home_SourceCode", "Source code").c_str(), .external = { .targetKind = DMUI_EXTERNAL_TARGET_URI, .target = SourcePage },
                .action = dmui::LinkAction::kOpenExternal },
        };

        (void)Client.DrawLinkRow("links", Links);
    }

    void AddHeldHotkey(const char* ID, const Panel::Text& Label, std::function<void(bool)> Run)
    {
        const auto Added = Host().AddHotkeyAction(ID, Tr(Label).c_str(), "none", std::move(Run), DMUI_HOTKEY_CONTEXT_GAMEPLAY_UNOBSTRUCTED);

        if (!Added)
            REX::WARN("Panel: cannot register the hotkey {} ({})", ID, DMUI_ResultToString(Host().LastResult()));
    }

    void AddHotkey(const char* ID, const Panel::Text& Label, bool (*Run)())
    {
        AddHeldHotkey(ID, Label, [Run](bool Pressed)
        {
            if (Pressed)
                (void)Run();
        });
    }
}

namespace Panel
{
    void Install()
    {
        auto& Client = Host();

        if (!Client.Connect())
        {
            if (Client.HostPresent())
                REX::WARN("Panel: Dear Modding UI refused the connection ({}); no menu", DMUI_ResultToString(Client.LastResult()));
            else
                REX::INFO("Panel: Dear Modding UI is not installed; the settings come from MWB.ini and MWB_Custom.ini only");

            return;
        }

        (void)Client.AddCategory({ .id = SettingsCategory, .displayName = Name(Loc("Category_Settings", "Settings")), .sortKey = 0, .iconName = "sliders" });
        (void)Client.AddCategory({ .id = ToolsCategory, .displayName = Name(Loc("Category_Tools", "Tools")), .sortKey = 1, .iconName = "wrench" });
        (void)Client.AddCategory({ .id = AuthorsCategory, .displayName = Name(Loc("Category_Authors", "For mod authors")), .sortKey = 2, .iconName = "code-block" });

        (void)Client.AddPage({ .id = "home", .displayName = Name(Loc("Page_Home", "Home")), .summary = Name(Loc("Page_Home_Summary", "Version, runtime and links.")),
                                 .sortKey = -1, .iconName = "house" },
            [] { DrawHome(); });

        (void)Client.AddPage({ .id = "features", .displayName = Name(Loc("Page_Features", "Features")),
                                 .summary = Name(Loc("Page_Features_Summary", "Everything that MWB does.")), .sortKey = 0, .iconName = "list-bullets" },
            [] { DrawFeatures(Host()); });

        std::int32_t SortKey = 0;

        for (const auto& Text : SettingsPages())
            AddSettingsPage(Client, Text, SortKey++);

        (void)Client.AddPage({ .id = "exclusions", .displayName = Name(Loc("Page_Exclusions", "Exclusions")), .categoryId = ToolsCategory,
                                 .summary = Name(Loc("Page_Exclusions_Summary", "Remove features from the weapons and keywords you choose.")), .sortKey = 0, .iconName = "prohibit" },
            [] { DrawExclusions(Host()); });

        (void)Client.AddPage({ .id = "weapon-in-hand", .displayName = Name(Loc("Common_WeaponInHand", "Weapon in hand")), .categoryId = AuthorsCategory,
                                 .summary = Name(Loc("Page_WeaponInHand_Summary", "Everything that MWB knows about your equipped weapon.")), .sortKey = 0,
                                 .iconName = "crosshair-simple" },
            [] { DrawWeapon(Host()); });
        (void)Client.AddPage({ .id = "animation-replacer", .displayName = Name(Loc("Page_AnimationReplacer", "Animation Replacer")), .categoryId = AuthorsCategory,
                                 .summary = Name(Loc("Page_AnimationReplacer_Summary", "The replacement rules, which ones pass right now and what each animation played.")), .sortKey = 1,
                                 .iconName = "film-strip" },
            [] { DrawReplacer(Host()); });
        (void)Client.AddPage({ .id = "log", .displayName = Name(Loc("Page_Log", "Log")), .categoryId = AuthorsCategory,
                                 .summary = Name(Loc("Page_Log_Summary", "MWB.log in real time, with search.")), .sortKey = 2, .iconName = "terminal-window" },
            [] { DrawLog(Host()); });
        (void)Client.AddPage({ .id = "changelog", .displayName = Name(Loc("Page_Changelog", "Changelog")),
                                 .summary = Name(Loc("Page_Changelog_Summary", "What changed in each version.")), .sortKey = 99, .iconName = "clock-counter-clockwise" },
            [] { DrawChangelog(Host()); });

        AddHotkey("mwb.inspect", Loc("Hotkey_Inspect", "Inspect weapon"), &Papyrus::Inspect);
        AddHotkey("mwb.ammo-check", Loc("Hotkey_AmmoCheck", "Check ammo"), &Papyrus::AmmoCheck);
        AddHotkey("mwb.switch-fire-mode", Loc("Hotkey_SwitchWeaponMode", "Switch weapon mode"), &Papyrus::SwitchWeaponMode);
        AddHotkey("mwb.lower-weapon", Loc("Hotkey_LowerWeapon", "Lower / raise weapon"), &Papyrus::ToggleLowerWeapon);
        AddHeldHotkey("mwb.lean-left", Loc("Hotkey_LeanLeft", "Lean left"), &Lean::LeftButton);
        AddHeldHotkey("mwb.lean-right", Loc("Hotkey_LeanRight", "Lean right"), &Lean::RightButton);

        RegisterOverlay(Client);

        REX::INFO("Panel: registered with Dear Modding UI (ABI 2.{}); game language {} at registration", Client.AbiMinor(),
            LanguageKnown() ? "known" : "not known yet");
    }
}
