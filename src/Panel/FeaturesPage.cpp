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
        const char*           Name;
        const char*           Description;
        Source                From;
        std::optional<Option> Toggle;
    };

    struct GroupText
    {
        const char*              Name;
        std::vector<FeatureText> Features;
    };

    [[nodiscard]] const std::vector<GroupText>& Groups()
    {
        static const std::vector<GroupText> List{
            { "Reload",
                {
                    { "Looped reload", "Shotguns and other weapons that load one round at a time loop the reload until the magazine is full or you stop it, as in Fallout 76.",
                        Source::Weapon, std::nullopt },
                    { "Sighted reload", "Reloading while aiming keeps the sights up, with the weapon's own aimed reload clips.", Source::Weapon, std::nullopt },
                    { "Tactical reload", "A reload with rounds left plays a faster tactical reload clip.", Source::Weapon, std::nullopt },
                    { "Bullet in the chamber", "A reload with rounds left fills the magazine to its capacity plus one.", Source::Option, Option::BulletInChamber },
                    { "Drop unspent ammo", "A reload with rounds left drops them on the ground.", Source::Option, Option::DropUnspentAmmo },
                    { "Manual reload", "Only the reload button reloads; the trigger dry fires on an empty magazine.", Source::Option, Option::ManualReload },
                } },
            { "Movement",
                {
                    { "Sprint transitions", "Clips for starting and stopping the sprint, and for drawing a weapon while sprinting.", Source::Weapon, std::nullopt },
                    { "Tactical sprint", "Pressing sprint again while sprinting runs faster, draining more action points.", Source::Option, Option::TacticalSprint },
                    { "Slide", "Crouching while sprinting slides forward, with its own sound for each surface. Slopes carry it on; climbs cut it short.", Source::Option, Option::Slide },
                    { "Third person sprint field of view", "The wider field of view of the sprint in third person.", Source::Option, Option::ThirdPersonSprintFOV },
                    { "Full equip on weapon switch", "Switching weapons plays the full equip animation instead of the quick one.", Source::Option, Option::FullEquipOnSwitch },
                } },
            { "Weapon",
                {
                    { "Inspect, ammo check and special attack", "Clips played from a hotkey or a mod's script. The ammo check shows how full the magazine is.",
                        Source::Weapon, std::nullopt },
                    { "Fire mode switch", "Switches between automatic and semi-automatic with a clip and a pose for each mode; the choice stays in the save.", Source::Weapon,
                        std::nullopt },
                    { "Slide lock", "With an empty magazine the slide or bolt stays back until the reload.", Source::Weapon, std::nullopt },
                    { "Last shot", "The last round of the magazine plays its own fire clip.", Source::Weapon, std::nullopt },
                    { "Aim in and aim out", "Clips for raising and lowering the sights.", Source::Weapon, std::nullopt },
                    { "Lower and raise the weapon", "A hotkey lowers the weapon and raises it again.", Source::Always, std::nullopt },
                    { "Sighted fire jiggle", "The weapon shakes a little after each shot fired while aiming.", Source::Option, Option::SightedFireJiggle },
                    { "Aim sway and hold breath", "Scopes sway, and the breath key steadies them, with the game's scopes, 3D scopes and, if you want, without a scope.",
                        Source::Option, std::nullopt },
                } },
            { "Combat",
                {
                    { "Hold to block", "Melee: the block lasts while you hold the button.", Source::Option, Option::HoldBlock },
                    { "Fire while sprinting", "Firing while sprinting does not stop the sprint.", Source::Option, Option::FireWhileSprinting },
                    { "Fire charged shot on full charge", "Charged weapons fire by themselves when the charge is full.", Source::Option, Option::FusionCharge },
                    { "Hold to fire semi-automatic", "Semi-automatic guns keep firing while you hold the trigger.", Source::Option, Option::SemiAutoHold },
                } },
            { "Animation",
                {
                    { "Animation replacer", "Plays another animation file for a clip when the weapon's conditions pass: ammo, aiming, movement, perks and more.",
                        Source::Weapon, std::nullopt },
                    { "Arm animations", "Animations for one arm over the weapon, such as using a stimpak with the left hand.", Source::Mods, std::nullopt },
                    { "Animation annotations", "An animation can fire another ammo (from the weapon or the left hand), use an item, cast a spell or send its own events.", Source::Mods, std::nullopt },
                    { "Dynamic loops", "Part of an animation loops until a mod ends it.", Source::Mods, std::nullopt },
                    { "Third person fixes", "Fixes to the vanilla third person weapon animations: reloads, bolt action timing and the automatic fire rate.", Source::Always,
                        std::nullopt },
                } },
            { "Interface",
                {
                    { "Weapon HUD", "Replaces the ammo counter with a weapon module: name, ammo, fire mode, grenades and magazines.", Source::Option, Option::WeaponHUD },
                    { "Exclusions", "Take any feature away from a weapon or from every weapon with a keyword, on Tools > Exclusions.", Source::Always, std::nullopt },
                } },
        };

        return List;
    }

    void DrawFeature(dmui::Client& Client, const FeatureText& Feature)
    {
        (void)dmui::DrawStyledText(Client, Feature.Name, { .tone = dmui::TextTone::kAccent });
        dmui::ui::SameLine();

        switch (Feature.From)
        {
        case Source::Weapon:
            Panel::DrawMuted(Client, "  -  for the weapons whose mods turn it on");
            break;
        case Source::Mods:
            Panel::DrawMuted(Client, "  -  for the mods that use it");
            break;
        case Source::Always:
            Panel::DrawMuted(Client, "  -  always on");
            break;
        case Source::Option:
        {
            if (!Feature.Toggle)
            {
                Panel::DrawMuted(Client, "  -  settings");
                break;
            }

            const bool On = Settings::GetToggle(*Feature.Toggle);

            (void)dmui::DrawStyledText(Client, On ? "  -  setting: on" : "  -  setting: off", { .tone = On ? dmui::TextTone::kSuccess : dmui::TextTone::kMuted });
            break;
        }
        }

        Panel::DrawMuted(Client, Feature.Description);
        dmui::ui::Spacing();
    }
}

namespace Panel
{
    void DrawFeatures(dmui::Client& Client)
    {
        (void)Client.DrawSectionHeader("Features");
        DrawMuted(Client,
            "Everything Modern Weapon Behavior does. Weapon features work with the weapons whose mods turn them on in their JSON files; "
            "settings are on the Settings pages.");
        dmui::ui::Spacing();

        for (const auto& Group : Groups())
        {
            (void)Client.DrawSectionHeader(Group.Name);

            for (const auto& Feature : Group.Features)
                DrawFeature(Client, Feature);
        }
    }
}
