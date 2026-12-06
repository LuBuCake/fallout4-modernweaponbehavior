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
#include "Papyrus/Papyrus.h"
#include "Settings/Settings.h"

#include <DearModdingUI/Client.h>
#include <DearModdingUI/UI.h>

namespace
{
    using Settings::Option;

    constexpr auto ClientID = "lubucake.modern-weapon-behavior";
    constexpr auto ClientName = "Modern Weapon Behavior";
    constexpr auto SettingsCategory = "settings";
    constexpr auto ToolsCategory = "tools";
    constexpr auto AuthorsCategory = "authors";
    constexpr auto NexusPage = "https://www.nexusmods.com/fallout4/mods/109700";
    constexpr auto SourcePage = "https://github.com/LuBuCake/fallout4-modernweaponbehavior";

    struct OptionText
    {
        Option                Which;
        const char*           ID;
        const char*           Label;
        const char*           Description;
        std::optional<Option> Parent;
    };

    struct GroupText
    {
        const char*             ID;
        const char*             Label;
        std::vector<OptionText> Options;
    };

    struct PageText
    {
        const char*            ID;
        const char*            Label;
        const char*            Summary;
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
        static dmui::Client Made{ ClientID, ClientName, PluginVersion(), "crosshair" };

        return Made;
    }

    void Committed(Option Which)
    {
        Settings::Save();

        if (Which == Option::FireModeSwitch && Settings::FireModeSwitchPending())
            (void)Host().PostNotification(DMUI_STATUS_SEVERITY_INFO, "Fire mode switch changes the next time you start the game.", 4000);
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
            .label = Text.Label,
            .description = Text.Description,
            .control = dmui::CheckboxSettingControl{},
            .defaultValue = Settings::DefaultToggle(Which),
            .binding = dmui::BindSetting(
                [Which] { return Settings::GetToggle(Which); },
                [Which](bool Value)
                {
                    Settings::SetToggle(Which, Value);
                    return Settings::GetToggle(Which);
                }),
            .applyTiming = Which == Option::FireModeSwitch ? dmui::SettingApplyTiming::kNextLaunch : dmui::SettingApplyTiming::kImmediate,
            .isEnabled = EnabledBy(Text.Parent),
            .isModified = [Which] { return Settings::GetToggle(Which) != Settings::DefaultToggle(Which); },
            .onEdit = [Which](const dmui::SettingEditEvent& Edit)
            {
                if (Edit.completed)
                    Committed(Which);
            },
        };
    }

    [[nodiscard]] dmui::SettingDescriptor NumberRow(const OptionText& Text)
    {
        const auto Which = Text.Which;
        const auto Limits = Settings::NumberRange(Which);

        return {
            .id = Text.ID,
            .label = Text.Label,
            .description = Text.Description,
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
            .onEdit = [Which](const dmui::SettingEditEvent& Edit)
            {
                if (Edit.completed)
                    Committed(Which);
            },
        };
    }

    [[nodiscard]] std::vector<PageText> SettingsPages()
    {
        return {
            { "reload", "Reload", "Bullet in the chamber, unspent ammo and manual reload.", "arrows-clockwise",
                { { "reload", "Reload",
                    { { Option::BulletInChamber, "bullet-in-chamber", "Bullet in the chamber",
                          "A reload with rounds left in the magazine fills it to its capacity plus one: the round in the chamber. A reload from empty fills it to the capacity. "
                          "Not for looped reloads, single-shot weapons, fusion cores and the weapons in the exclusions (revolvers and other weapons without a chamber).",
                          std::nullopt },
                        { Option::BulletInChamberTacticalOnly, "bullet-in-chamber-tactical", "Only with tactical reload",
                            "Only weapons with the tactical reload in first person get the extra round.", Option::BulletInChamber },
                        { Option::DropUnspentAmmo, "drop-unspent-ammo", "Drop unspent ammo on reload",
                            "A reload started with rounds left in the magazine drops them on the ground, in one stack. With Bullet in the chamber on, the round in the chamber stays.",
                            std::nullopt },
                        { Option::ManualReload, "manual-reload", "Manual reload",
                            "Only the reload button reloads: emptying the magazine no longer starts a reload, and pulling the trigger on an empty magazine dry fires.",
                            std::nullopt } } } } },
            { "weapons", "Weapons", "Slide lock, fire mode switch, aiming and combat.", "gun",
                { { "weapon", "Weapon",
                      { { Option::SlideLock, "slide-lock", "Slide lock",
                            "With an empty magazine, the slide or bolt stays back (the bones a weapon's JSON lists).", std::nullopt },
                          { Option::FireModeSwitch, "fire-mode-switch", "Fire mode switch",
                              "Switches the weapon in your hands between automatic and semi-automatic, and keeps the choice in the save. "
                              "Off: loading a save takes the switched weapons back to the mode their mods give them. Applies the next time you start the game.",
                              std::nullopt },
                          { Option::FireModeEveryGun, "fire-mode-every-gun", "Fire mode switch on every gun (experimental)",
                              "The hotkey also switches guns with no fire mode switch of their own: no animation, the switch is instant, at most one every half second.",
                              Option::FireModeSwitch },
                          { Option::FullEquipOnSwitch, "full-equip", "Full equip on weapon switch",
                              "Switching weapons while one is drawn plays the full equip animation instead of the quick one.", std::nullopt } } },
                    { "aiming", "Aiming",
                        { { Option::SightedFireJiggle, "sighted-fire-jiggle", "Sighted fire jiggle",
                              "First person: the weapon shakes a little after each shot fired while aiming (the vanilla jiggle).", std::nullopt },
                            { Option::AimWobbleVanillaScopes, "sway-regular-scopes", "Sway with regular scopes",
                                "The sway of the sights in the game's scope view. The breath key (Alt / L3) steadies it.", std::nullopt },
                            { Option::AimWobble3DScopes, "sway-3d-scopes", "Sway with 3D scopes",
                                "The same sway with 3D scopes, such as See Through Scopes'.", std::nullopt },
                            { Option::AimWobbleNoScope, "sway-no-scope", "Sway without a scope",
                                "Iron sights and reflex sights sway as a 3D scope does (the game has no sway there).", std::nullopt },
                            { Option::HoldBreathRecenterTime, "hold-breath-recenter-time", "Hold breath recenter time",
                                "Holding your breath with a 3D scope or no scope, the aiming animation goes back to its centered start in this many seconds. 0 is at once.",
                                std::nullopt } } },
                    { "combat", "Combat",
                        { { Option::HoldBlock, "hold-block", "Hold to block",
                              "Melee: the block lasts while you hold the block button. You move 50% slower and your action points do not refill.", std::nullopt },
                            { Option::FireWhileSprinting, "fire-while-sprinting", "Fire while sprinting",
                                "Guns, first person: firing while you sprint does not stop the sprint; the sprint goes back on after the shot.", std::nullopt },
                            { Option::FusionCharge, "fusion-charge", "Fire charged shot on full charge",
                                "Weapons charged by holding the trigger fire by themselves when the charge is full; letting go before that cancels the shot.", std::nullopt },
                            { Option::SemiAutoHold, "semi-auto-hold", "Hold to fire semi-automatic",
                                "Semi-automatic guns keep firing while you hold the trigger, as fast as a new press would be taken.", std::nullopt } } } } },
            { "movement", "Movement", "Tactical sprint, slide and the sprint camera.", "person-simple-run",
                { { "tactical-sprint", "Tactical sprint",
                      { { Option::TacticalSprint, "tactical-sprint", "Tactical sprint",
                            "First person: pressing sprint again while you sprint turns on the tactical sprint, faster and draining more action points.", std::nullopt },
                          { Option::TacticalSprintSpeed, "tactical-sprint-speed", "Speed", "The tactical sprint's speed, times the sprint's.", Option::TacticalSprint },
                          { Option::TacticalSprintActionPoints, "tactical-sprint-action-points", "Action points drain",
                              "The action points (or power armor battery) it drains, times the sprint's.", Option::TacticalSprint },
                          { Option::TacticalSprintAnimation, "tactical-sprint-animation", "Animation speed",
                              "The speed of the sprint animation, for weapons without a tactical sprint animation of their own.", Option::TacticalSprint },
                          { Option::TacticalSprintOnlyDrains, "tactical-sprint-only-drains", "Only tactical sprint drains AP",
                              "The normal sprint no longer drains action points, also in power armor, but they come back slower while you sprint, after the game's usual delay. Running out during the tactical sprint tires you out as usual.",
                              Option::TacticalSprint },
                          { Option::TacticalSprintRegen, "tactical-sprint-regen", "Action points regen while sprinting",
                              "With only the tactical sprint draining: how much of the usual action point regen you keep during the normal sprint. 0 is none, 1 is all of it.",
                              Option::TacticalSprintOnlyDrains } } },
                    { "slide", "Slide",
                        { { Option::Slide, "slide", "Slide",
                              "First person: crouching while you sprint slides forward. For a moment you cannot aim, fire, reload or stand up; then crouching again stands you up.",
                              std::nullopt },
                            { Option::SlideDuration, "slide-duration", "Duration", "How long the slide lasts, in seconds.", Option::Slide },
                            { Option::SlideCommittedTime, "slide-committed-time", "Committed time",
                                "How long you cannot aim, fire, reload or stand up, in seconds (up to the slide's duration).", Option::Slide },
                            { Option::SlideSpeed, "slide-speed", "Speed", "The slide's starting speed, times the sprint's it came from.", Option::Slide },
                            { Option::SlideSlopeSpeed, "slide-slope-speed", "Downhill speed",
                                "Sliding down a slope speeds the slide up, the steeper the faster, up to this times its starting speed, and keeps it going past its duration while it does. Sliding uphill ends it.",
                                Option::Slide },
                            { Option::SlideUphillGrace, "slide-uphill-grace", "Uphill grace",
                                "The share of the slide's duration, from its start, in which going uphill does not end it.", Option::Slide },
                            { Option::SlideSteerResistance, "slide-steer-resistance", "Steering resistance",
                                "Steering the slide with left and right: 0 turns at once, 1 keeps the direction it started in.", Option::Slide } } },
                    { "camera", "Camera",
                        { { Option::ThirdPersonSprintFOV, "third-person-sprint-fov", "Third person sprint field of view",
                              "The wider field of view of the sprint in third person.", std::nullopt } } } } },
            { "interface", "Interface", "The weapon HUD and the ammo check.", "monitor",
                { { "hud", "HUD",
                    { { Option::WeaponHUD, "weapon-hud", "Weapon HUD",
                          "Replaces the vanilla ammo counter with a weapon module: weapon name, ammo, fire mode, grenades and the magazine count.", std::nullopt },
                        { Option::AmmoCheckEveryGun, "ammo-check-every-gun", "Ammo check on every gun",
                            "The ammo check also works with guns that have no ammo check of their own: no animation, only how full the magazine is.", std::nullopt } } } } },
            { "debug", "Debug", "Detailed log for mod authors.", "bug",
                { { "authors", "Mod authors",
                    { { Option::VerboseLog, "verbose-log", "Detailed log",
                          "Logs every step of every feature to MWB.log (Documents\\My Games\\Fallout4\\F4SE). For mod authors testing their weapons.", std::nullopt } } } } },
        };
    }

    [[nodiscard]] dmui::SettingsPage MakeSettingsPage(const PageText& Text)
    {
        dmui::SettingsPage Page;
        std::vector<Option> Options;

        for (const auto& Group : Text.Groups)
        {
            dmui::SettingGroup Made{ .id = Group.ID, .label = Group.Label };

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

    void DrawHome()
    {
        auto& Client = Host();
        const auto Plugin = F4SE::PluginVersionData::GetSingleton();
        const auto Version = Plugin ? std::format("{}.{}.{}", Plugin->GetPluginVersion().major(), Plugin->GetPluginVersion().minor(), Plugin->GetPluginVersion().patch()) : "?"s;
        const auto Runtime = std::format("{}", REX::FModule::GetExecutingModule().GetFileVersion());

        (void)Client.DrawSectionHeader(ClientName);
        (void)dmui::DrawStyledText(Client,
            "All-in-one overhaul of Fallout 4's weapon behaviors, in first and third person. Settings apply at once and are saved to "
            "Data\\F4SE\\Plugins\\MWB_Custom.ini; which weapons use each feature comes from the JSON files in Data\\F4SE\\Plugins\\MWB.",
            { .tone = dmui::TextTone::kMuted, .wrapped = true });
        dmui::ui::Spacing();
        (void)dmui::DrawLabeledValue(Client, "Version", Version, { .valueStyle = { .tone = dmui::TextTone::kAccent } });
        (void)dmui::DrawLabeledValue(Client, "Game runtime", Runtime);
        (void)dmui::DrawLabeledValue(Client, "Detailed log", Settings::VerboseLog() ? "On" : "Off");
        dmui::ui::Spacing();

        const std::array Links{
            dmui::Link{ .label = "Nexus Mods", .external = { .targetKind = DMUI_EXTERNAL_TARGET_URI, .target = NexusPage }, .action = dmui::LinkAction::kOpenExternal },
            dmui::Link{ .label = "Source code", .external = { .targetKind = DMUI_EXTERNAL_TARGET_URI, .target = SourcePage }, .action = dmui::LinkAction::kOpenExternal },
        };

        (void)Client.DrawLinkRow("links", Links);
    }

    void AddHotkey(const char* ID, const char* Name, bool (*Run)())
    {
        const auto Added = Host().AddHotkeyAction(ID, Name, "none", [Run](bool Pressed)
        {
            if (Pressed)
                (void)Run();
        }, DMUI_HOTKEY_CONTEXT_GAMEPLAY_UNOBSTRUCTED);

        if (!Added)
            REX::WARN("Panel: cannot register the hotkey {} ({})", ID, DMUI_ResultToString(Host().LastResult()));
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

        (void)Client.AddCategory({ .id = SettingsCategory, .displayName = "Settings", .sortKey = 0, .iconName = "sliders" });
        (void)Client.AddCategory({ .id = ToolsCategory, .displayName = "Tools", .sortKey = 1, .iconName = "wrench" });
        (void)Client.AddCategory({ .id = AuthorsCategory, .displayName = "For mod authors", .sortKey = 2, .iconName = "code-block" });

        (void)Client.AddPage({ .id = "home", .displayName = "Home", .summary = "Version, runtime and links.", .sortKey = -1, .iconName = "house" }, [] { DrawHome(); });

        (void)Client.AddPage({ .id = "features", .displayName = "Features", .summary = "Everything Modern Weapon Behavior does.", .sortKey = 0, .iconName = "list-bullets" },
            [] { DrawFeatures(Host()); });

        std::int32_t SortKey = 0;

        for (const auto& Text : SettingsPages())
        {
            (void)Client.AddSettingsPage(
                { .id = Text.ID, .displayName = Text.Label, .categoryId = SettingsCategory, .summary = Text.Summary, .sortKey = SortKey++, .iconName = Text.Icon },
                MakeSettingsPage(Text));
        }

        (void)Client.AddPage(
            { .id = "exclusions", .displayName = "Exclusions", .categoryId = ToolsCategory, .summary = "Take features away from weapons and keywords.", .sortKey = 0, .iconName = "prohibit" },
            [] { DrawExclusions(Host()); });

        (void)Client.AddPage(
            { .id = "weapon-in-hand", .displayName = "Weapon in hand", .categoryId = AuthorsCategory, .summary = "What Modern Weapon Behavior reads for the weapon you hold.", .sortKey = 0, .iconName = "crosshair-simple" },
            [] { DrawWeapon(Host()); });
        (void)Client.AddPage(
            { .id = "animation-replacer", .displayName = "Animation Replacer", .categoryId = AuthorsCategory, .summary = "The rules, which pass right now and what each clip played.", .sortKey = 1, .iconName = "film-strip" },
            [] { DrawReplacer(Host()); });
        (void)Client.AddPage(
            { .id = "log", .displayName = "Log", .categoryId = AuthorsCategory, .summary = "MWB.log as it is written, with search.", .sortKey = 2, .iconName = "terminal-window" },
            [] { DrawLog(Host()); });
        (void)Client.AddPage({ .id = "changelog", .displayName = "Changelog", .summary = "What changed in each version.", .sortKey = 99, .iconName = "clock-counter-clockwise" },
            [] { DrawChangelog(Host()); });

        AddHotkey("mwb.inspect", "Inspect weapon", &Papyrus::Inspect);
        AddHotkey("mwb.ammo-check", "Check ammo", &Papyrus::AmmoCheck);
        AddHotkey("mwb.switch-fire-mode", "Switch fire mode", &Papyrus::SwitchFireMode);
        AddHotkey("mwb.lower-weapon", "Lower / raise weapon", &Papyrus::ToggleLowerWeapon);

        RegisterOverlay(Client);

        REX::INFO("Panel: registered with Dear Modding UI (ABI 2.{})", Client.AbiMinor());
    }
}
