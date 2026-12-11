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

    void Committed(Option Which)
    {
        Settings::Save();

        if (Which == Option::FireModeSwitch && Settings::FireModeSwitchPending())
            (void)Host().PostNotification(DMUI_STATUS_SEVERITY_INFO,
                Tr("Toast_FireModeRestart", "Fire mode switch changes the next time you start the game.").c_str(), 4000);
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
            { "reload", Loc("Page_Reload", "Reload"), Loc("Page_Reload_Summary", "Bullet in the chamber, unspent ammo and manual reload."), "arrows-clockwise",
                { { "reload", Loc("Group_Reload", "Reload"),
                    { { Option::BulletInChamber, "bullet-in-chamber", Loc("Option_BulletInChamber", "Bullet in the chamber"),
                          Loc("Option_BulletInChamber_Info",
                              "A reload with rounds left in the magazine fills it to its capacity plus one: the round in the chamber. A reload from empty fills it to the capacity. "
                              "Not for looped reloads, single-shot weapons, fusion cores and the weapons in the exclusions (revolvers and other weapons without a chamber)."),
                          std::nullopt },
                        { Option::BulletInChamberTacticalOnly, "bullet-in-chamber-tactical", Loc("Option_BulletInChamberTacticalOnly", "Only with tactical reload"),
                            Loc("Option_BulletInChamberTacticalOnly_Info", "Only weapons with the tactical reload in first person get the extra round."), Option::BulletInChamber },
                        { Option::DropUnspentAmmo, "drop-unspent-ammo", Loc("Option_DropUnspentAmmo", "Drop unspent ammo on reload"),
                            Loc("Option_DropUnspentAmmo_Info",
                                "A reload started with rounds left in the magazine drops them on the ground, in one stack. With Bullet in the chamber on, the round in the chamber stays."),
                            std::nullopt },
                        { Option::ManualReload, "manual-reload", Loc("Option_ManualReload", "Manual reload"),
                            Loc("Option_ManualReload_Info",
                                "Only the reload button reloads: emptying the magazine no longer starts a reload, and pulling the trigger on an empty magazine dry fires."),
                            std::nullopt } } } } },
            { "weapons", Loc("Page_Weapons", "Weapons"), Loc("Page_Weapons_Summary", "Slide lock, fire mode switch, aiming and combat."), "gun",
                { { "weapon", Loc("Group_Weapon", "Weapon"),
                      { { Option::SlideLock, "slide-lock", Loc("Option_SlideLock", "Slide lock"),
                            Loc("Option_SlideLock_Info", "With an empty magazine, the slide or bolt stays back (the bones a weapon's JSON lists)."), std::nullopt },
                          { Option::FireModeSwitch, "fire-mode-switch", Loc("Option_FireModeSwitch", "Fire mode switch"),
                              Loc("Option_FireModeSwitch_Info",
                                  "Switches the weapon in your hands between automatic and semi-automatic, and keeps the choice in the save. "
                                  "Off: loading a save takes the switched weapons back to the mode their mods give them. Applies the next time you start the game."),
                              std::nullopt },
                          { Option::FireModeEveryGun, "fire-mode-every-gun", Loc("Option_FireModeEveryGun", "Fire mode switch on every gun (experimental)"),
                              Loc("Option_FireModeEveryGun_Info",
                                  "The hotkey also switches guns with no fire mode switch of their own: no animation, the switch is instant, at most one every half second."),
                              Option::FireModeSwitch },
                          { Option::FullEquipOnSwitch, "full-equip", Loc("Option_FullEquipOnSwitch", "Full equip on weapon switch"),
                              Loc("Option_FullEquipOnSwitch_Info", "Switching weapons while one is drawn plays the full equip animation instead of the quick one."),
                              std::nullopt } } },
                    { "aiming", Loc("Group_Aiming", "Aiming"),
                        { { Option::SightedFireJiggle, "sighted-fire-jiggle", Loc("Option_SightedFireJiggle", "Sighted fire jiggle"),
                              Loc("Option_SightedFireJiggle_Info", "First person: the weapon shakes a little after each shot fired while aiming (the vanilla jiggle)."),
                              std::nullopt },
                            { Option::AimWobbleVanillaScopes, "sway-regular-scopes", Loc("Option_AimWobbleVanillaScopes", "Sway with regular scopes"),
                                Loc("Option_AimWobbleVanillaScopes_Info", "The sway of the sights in the game's scope view. The breath key (Alt / L3) steadies it."),
                                std::nullopt },
                            { Option::AimWobble3DScopes, "sway-3d-scopes", Loc("Option_AimWobble3DScopes", "Sway with 3D scopes"),
                                Loc("Option_AimWobble3DScopes_Info", "The same sway with 3D scopes, such as See Through Scopes'."), std::nullopt },
                            { Option::AimWobbleNoScope, "sway-no-scope", Loc("Option_AimWobbleNoScope", "Sway without a scope"),
                                Loc("Option_AimWobbleNoScope_Info", "Iron sights and reflex sights sway as a 3D scope does (the game has no sway there)."), std::nullopt },
                            { Option::HoldBreathCenters, "hold-breath-centers", Loc("Option_HoldBreathCenters", "Holding breath centers the aim"),
                                Loc("Option_HoldBreathCenters_Info",
                                    "Holding your breath fades the sway out in half a second, so the sights glide back to the center, and fades it back in when you let go. "
                                    "Off = the game's way: the sway only freezes where it is. Recommended with sway without a scope."),
                                std::nullopt },
                            { Option::ViewmodelZoomMatchesWorld, "viewmodel-zoom-matches-world", Loc("Option_ViewmodelZoomMatchesWorld", "Weapon zoom matches the world"),
                                Loc("Option_ViewmodelZoomMatchesWorld_Info",
                                    "With a weapon field of view different from the world's, aiming with a zoom magnifies the weapon and the scope as much as the world. "
                                    "Off = the game's way, which zooms the weapon too much when the world's field of view is higher. Equal fields of view look the same either way."),
                                std::nullopt } } },
                    { "combat", Loc("Group_Combat", "Combat"),
                        { { Option::HoldBlock, "hold-block", Loc("Option_HoldBlock", "Hold to block"),
                              Loc("Option_HoldBlock_Info", "Melee: the block lasts while you hold the block button. You move 50% slower and your action points do not refill."),
                              std::nullopt },
                            { Option::FireWhileSprinting, "fire-while-sprinting", Loc("Option_FireWhileSprinting", "Fire while sprinting"),
                                Loc("Option_FireWhileSprinting_Info", "Guns, first person: firing while you sprint does not stop the sprint; the sprint goes back on after the shot."),
                                std::nullopt },
                            { Option::FusionCharge, "fusion-charge", Loc("Option_FusionCharge", "Fire charged shot on full charge"),
                                Loc("Option_FusionCharge_Info",
                                    "Weapons charged by holding the trigger fire by themselves when the charge is full; letting go before that cancels the shot."),
                                std::nullopt },
                            { Option::SemiAutoHold, "semi-auto-hold", Loc("Option_SemiAutoHold", "Hold to fire semi-automatic"),
                                Loc("Option_SemiAutoHold_Info", "Semi-automatic guns keep firing while you hold the trigger, as fast as a new press would be taken."),
                                std::nullopt } } } } },
            { "movement", Loc("Page_Movement", "Movement"), Loc("Page_Movement_Summary", "Tactical sprint, slide, crouch collision and the sprint camera."), "person-simple-run",
                { { "tactical-sprint", Loc("Group_TacticalSprint", "Tactical sprint"),
                      { { Option::TacticalSprint, "tactical-sprint", Loc("Option_TacticalSprint", "Tactical sprint"),
                            Loc("Option_TacticalSprint_Info",
                                "First person: pressing sprint again while you sprint turns on the tactical sprint, faster and draining more action points."),
                            std::nullopt },
                          { Option::TacticalSprintSpeed, "tactical-sprint-speed", Loc("Option_TacticalSprintSpeed", "Speed"),
                              Loc("Option_TacticalSprintSpeed_Info", "The tactical sprint's speed, times the sprint's."), Option::TacticalSprint },
                          { Option::TacticalSprintActionPoints, "tactical-sprint-action-points", Loc("Option_TacticalSprintActionPoints", "Action points drain"),
                              Loc("Option_TacticalSprintActionPoints_Info", "The action points (or power armor battery) it drains, times the sprint's."),
                              Option::TacticalSprint },
                          { Option::TacticalSprintAnimation, "tactical-sprint-animation", Loc("Option_TacticalSprintAnimation", "Animation speed"),
                              Loc("Option_TacticalSprintAnimation_Info", "The speed of the sprint animation, for weapons without a tactical sprint animation of their own."),
                              Option::TacticalSprint },
                          { Option::TacticalSprintOnlyDrains, "tactical-sprint-only-drains", Loc("Option_TacticalSprintOnlyDrains", "Only tactical sprint drains AP"),
                              Loc("Option_TacticalSprintOnlyDrains_Info",
                                  "The normal sprint no longer drains action points, also in power armor, but they come back slower while you sprint, after the game's usual delay. "
                                  "Running out during the tactical sprint tires you out as usual."),
                              Option::TacticalSprint },
                          { Option::TacticalSprintRegen, "tactical-sprint-regen", Loc("Option_TacticalSprintRegen", "Action points regen while sprinting"),
                              Loc("Option_TacticalSprintRegen_Info",
                                  "With only the tactical sprint draining: how much of the usual action point regen you keep during the normal sprint. 0 is none, 1 is all of it."),
                              Option::TacticalSprintOnlyDrains } } },
                    { "slide", Loc("Group_Slide", "Slide"),
                        { { Option::Slide, "slide", Loc("Option_Slide", "Slide"),
                              Loc("Option_Slide_Info",
                                  "First person: crouching while you sprint slides forward. For a moment you cannot aim, fire, reload or stand up; then crouching again stands you up."),
                              std::nullopt },
                            { Option::SlideDuration, "slide-duration", Loc("Option_SlideDuration", "Duration"), Loc("Option_SlideDuration_Info", "How long the slide lasts, in seconds."),
                                Option::Slide },
                            { Option::SlideCommittedTime, "slide-committed-time", Loc("Option_SlideCommittedTime", "Committed time"),
                                Loc("Option_SlideCommittedTime_Info", "How long you cannot aim, fire, reload or stand up, in seconds (up to the slide's duration)."), Option::Slide },
                            { Option::SlideSpeed, "slide-speed", Loc("Option_SlideSpeed", "Speed"),
                                Loc("Option_SlideSpeed_Info", "The slide's starting speed, times the sprint's it came from."), Option::Slide },
                            { Option::SlideSlopeSpeed, "slide-slope-speed", Loc("Option_SlideSlopeSpeed", "Downhill speed"),
                                Loc("Option_SlideSlopeSpeed_Info",
                                    "Sliding down a slope speeds the slide up, the steeper the faster, up to this times its starting speed, and keeps it going past its duration while it does. "
                                    "Sliding uphill ends it."),
                                Option::Slide },
                            { Option::SlideUphillGrace, "slide-uphill-grace", Loc("Option_SlideUphillGrace", "Uphill grace"),
                                Loc("Option_SlideUphillGrace_Info", "The share of the slide's duration, from its start, in which going uphill does not end it."), Option::Slide },
                            { Option::SlideSteerResistance, "slide-steer-resistance", Loc("Option_SlideSteerResistance", "Steering resistance"),
                                Loc("Option_SlideSteerResistance_Info", "Steering the slide with left and right: 0 turns at once, 1 keeps the direction it started in."),
                                Option::Slide } } },
                    { "crouch", Loc("Group_Crouch", "Crouching"),
                        { { Option::CrouchCollision, "crouch-collision", Loc("Option_CrouchCollision", "Crouch collision"),
                              Loc("Option_CrouchCollision_Info",
                                  "Crouching makes your body shorter, so you can get under low obstacles. Under one, you stay crouched until there is room to stand. "
                                  "Off = the game's way: your body keeps its standing height while you crouch."),
                              std::nullopt } } },
                    { "camera", Loc("Group_Camera", "Camera"),
                        { { Option::ThirdPersonSprintFOV, "third-person-sprint-fov", Loc("Option_ThirdPersonSprintFOV", "Third person sprint field of view"),
                              Loc("Option_ThirdPersonSprintFOV_Info", "The wider field of view of the sprint in third person."), std::nullopt } } } } },
            { "interface", Loc("Page_Interface", "Interface"), Loc("Page_Interface_Summary", "The weapon HUD and the ammo check."), "monitor",
                { { "hud", Loc("Group_HUD", "HUD"),
                    { { Option::WeaponHUD, "weapon-hud", Loc("Option_WeaponHUD", "Weapon HUD"),
                          Loc("Option_WeaponHUD_Info",
                              "Replaces the vanilla ammo counter with a weapon module: weapon name, ammo, fire mode, grenades and the magazine count."),
                          std::nullopt },
                        { Option::AmmoCheckEveryGun, "ammo-check-every-gun", Loc("Option_AmmoCheckEveryGun", "Ammo check on every gun"),
                            Loc("Option_AmmoCheckEveryGun_Info",
                                "The ammo check also works with guns that have no ammo check of their own: no animation, only how full the magazine is."),
                            std::nullopt } } } } },
            { "debug", Loc("Page_Debug", "Debug"), Loc("Page_Debug_Summary", "Detailed log for mod authors."), "bug",
                { { "authors", Loc("Group_ModAuthors", "Mod authors"),
                    { { Option::VerboseLog, "verbose-log", Loc("Option_VerboseLog", "Detailed log"),
                          Loc("Option_VerboseLog_Info",
                              "Logs every step of every feature to MWB.log (Documents\\My Games\\Fallout4\\F4SE). For mod authors testing their weapons."),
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
                "All-in-one overhaul of Fallout 4's weapon behaviors, in first and third person. Settings apply at once and are saved to "
                "Data\\F4SE\\Plugins\\MWB_Custom.ini; which weapons use each feature comes from the JSON files in Data\\F4SE\\Plugins\\MWB."),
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

    void AddHotkey(const char* ID, const Panel::Text& Label, bool (*Run)())
    {
        const auto Added = Host().AddHotkeyAction(ID, Tr(Label).c_str(), "none", [Run](bool Pressed)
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

        (void)Client.AddCategory({ .id = SettingsCategory, .displayName = Name(Loc("Category_Settings", "Settings")), .sortKey = 0, .iconName = "sliders" });
        (void)Client.AddCategory({ .id = ToolsCategory, .displayName = Name(Loc("Category_Tools", "Tools")), .sortKey = 1, .iconName = "wrench" });
        (void)Client.AddCategory({ .id = AuthorsCategory, .displayName = Name(Loc("Category_Authors", "For mod authors")), .sortKey = 2, .iconName = "code-block" });

        (void)Client.AddPage({ .id = "home", .displayName = Name(Loc("Page_Home", "Home")), .summary = Name(Loc("Page_Home_Summary", "Version, runtime and links.")),
                                 .sortKey = -1, .iconName = "house" },
            [] { DrawHome(); });

        (void)Client.AddPage({ .id = "features", .displayName = Name(Loc("Page_Features", "Features")),
                                 .summary = Name(Loc("Page_Features_Summary", "Everything Modern Weapon Behavior does.")), .sortKey = 0, .iconName = "list-bullets" },
            [] { DrawFeatures(Host()); });

        std::int32_t SortKey = 0;

        for (const auto& Text : SettingsPages())
            AddSettingsPage(Client, Text, SortKey++);

        (void)Client.AddPage({ .id = "exclusions", .displayName = Name(Loc("Page_Exclusions", "Exclusions")), .categoryId = ToolsCategory,
                                 .summary = Name(Loc("Page_Exclusions_Summary", "Take features away from weapons and keywords.")), .sortKey = 0, .iconName = "prohibit" },
            [] { DrawExclusions(Host()); });

        (void)Client.AddPage({ .id = "weapon-in-hand", .displayName = Name(Loc("Common_WeaponInHand", "Weapon in hand")), .categoryId = AuthorsCategory,
                                 .summary = Name(Loc("Page_WeaponInHand_Summary", "What Modern Weapon Behavior reads for the weapon you hold.")), .sortKey = 0,
                                 .iconName = "crosshair-simple" },
            [] { DrawWeapon(Host()); });
        (void)Client.AddPage({ .id = "animation-replacer", .displayName = Name(Loc("Page_AnimationReplacer", "Animation Replacer")), .categoryId = AuthorsCategory,
                                 .summary = Name(Loc("Page_AnimationReplacer_Summary", "The rules, which pass right now and what each clip played.")), .sortKey = 1,
                                 .iconName = "film-strip" },
            [] { DrawReplacer(Host()); });
        (void)Client.AddPage({ .id = "log", .displayName = Name(Loc("Page_Log", "Log")), .categoryId = AuthorsCategory,
                                 .summary = Name(Loc("Page_Log_Summary", "MWB.log as it is written, with search.")), .sortKey = 2, .iconName = "terminal-window" },
            [] { DrawLog(Host()); });
        (void)Client.AddPage({ .id = "changelog", .displayName = Name(Loc("Page_Changelog", "Changelog")),
                                 .summary = Name(Loc("Page_Changelog_Summary", "What changed in each version.")), .sortKey = 99, .iconName = "clock-counter-clockwise" },
            [] { DrawChangelog(Host()); });

        AddHotkey("mwb.inspect", Loc("Hotkey_Inspect", "Inspect weapon"), &Papyrus::Inspect);
        AddHotkey("mwb.ammo-check", Loc("Hotkey_AmmoCheck", "Check ammo"), &Papyrus::AmmoCheck);
        AddHotkey("mwb.switch-fire-mode", Loc("Hotkey_SwitchFireMode", "Switch fire mode"), &Papyrus::SwitchFireMode);
        AddHotkey("mwb.lower-weapon", Loc("Hotkey_LowerWeapon", "Lower / raise weapon"), &Papyrus::ToggleLowerWeapon);

        RegisterOverlay(Client);

        REX::INFO("Panel: registered with Dear Modding UI (ABI 2.{}); game language {} at registration", Client.AbiMinor(),
            LanguageKnown() ? "known" : "not known yet");
    }
}
