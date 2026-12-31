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

#include "Animation/AnimationReplacer.h"
#include "Common.h"
#include "Debug/DebugTrace.h"

#include <DearModdingUI/UI.h>

namespace
{
    constexpr float       RecentSeconds = 10.0f;
    constexpr std::size_t MaxReplacements = 6;

    dmui::Client*   Owner = nullptr;
    DMUI_PageHandle Page = DMUI_INVALID_PAGE_HANDLE;
    bool            Shown = false;

    [[nodiscard]] std::string LowerStem(std::string_view File)
    {
        if (const auto Dot = File.find_last_of('.'); Dot != std::string_view::npos)
            File = File.substr(0, Dot);

        std::string Result{ File };
        std::ranges::transform(Result, Result.begin(), [](unsigned char Character) { return static_cast<char>(std::tolower(Character)); });

        return Result;
    }

    [[nodiscard]] std::string Printable(std::string_view Text)
    {
        std::string Result;
        Result.reserve(Text.size());

        for (const char Character : Text)
        {
            const auto Code = static_cast<unsigned char>(Character);
            Result.push_back(Code >= 0x20 && Code < 0x7F ? Character : '?');
        }

        return Result;
    }

    void DrawHeading(dmui::Client& Client, std::string_view Text)
    {
        dmui::ui::Spacing();
        (void)dmui::DrawStyledText(Client, Text, { .tone = dmui::TextTone::kAccent });
    }

    void DrawState(dmui::Client& Client, const DebugTrace::Snapshot& State)
    {
        (void)dmui::DrawStyledText(Client, State.Weapon.empty() ? Panel::Tr("Overlay_NoWeapon", "No weapon") : State.Weapon, { .tone = dmui::TextTone::kAccent });
        dmui::ui::SameLine();
        Panel::DrawMuted(Client, "  " + (State.ThirdPerson ? Panel::Tr("Common_ThirdPerson", "Third person") : Panel::Tr("Common_FirstPerson", "First person")));

        (void)dmui::DrawLabeledValue(Client, Panel::Tr("Common_GunState", "Gun state"), Panel::GunStateLabel(State.State));

        if (State.Gun)
        {
            (void)dmui::DrawLabeledValue(Client, Panel::Tr("Common_Magazine", "Magazine"), std::format("{} / {}", State.Loaded, State.Capacity));
            (void)dmui::DrawLabeledValue(Client, Panel::Tr("Common_FireMode", "Fire mode"),
                State.Automatic ? Panel::Tr("Common_Automatic", "Automatic") : Panel::Tr("Common_SemiAutomatic", "Semi-automatic"));
        }

        if (AnimationReplacer::IsPaused())
            (void)dmui::DrawStyledText(Client, Panel::Tr("Overlay_ReplacerPaused", "Animation replacer paused"), { .tone = dmui::TextTone::kWarning });
    }

    void DrawClips(dmui::Client& Client, const DebugTrace::Snapshot& State, const std::vector<AnimationReplacer::ClipPlay>& Plays)
    {
        DrawHeading(Client, Panel::Tr("Overlay_Clips", "Current animations"));

        if (State.Clips.empty())
        {
            Panel::DrawMuted(Client, Panel::Tr("Common_None", "None."));
            return;
        }

        for (const auto& Clip : State.Clips)
        {
            dmui::ui::TextUnformatted(std::format("{}  {:.2f} / {:.2f} s", Clip.File.empty() ? Clip.Node : Clip.File, Clip.Time, Clip.Duration).c_str());

            const auto Stem = LowerStem(Clip.File);
            const auto Play = std::ranges::find(Plays, Stem, &AnimationReplacer::ClipPlay::Clip);

            if (Play != Plays.end() && !Play->File.empty())
            {
                dmui::ui::SameLine();
                (void)dmui::DrawStyledText(Client, std::format("  -> {}", Printable(Play->File)), { .tone = dmui::TextTone::kSuccess });
            }
        }
    }

    void DrawReplacements(dmui::Client& Client, const std::vector<AnimationReplacer::ClipPlay>& Plays)
    {
        DrawHeading(Client, Panel::Tr("Common_AnimationReplacer", "Animation replacer"));

        std::size_t Drawn = 0;

        for (const auto& Play : Plays)
        {
            if (Play.SecondsAgo > RecentSeconds || Drawn >= MaxReplacements)
                break;

            ++Drawn;
            const auto Text = Play.File.empty() ? std::format("{:4.1f}s  {}", Play.SecondsAgo, Panel::Fill(Panel::Tr("Overlay_Original", "{}: the original"), { Printable(Play.Clip) })) :
                                                  std::format("{:4.1f}s  {} -> {}", Play.SecondsAgo, Printable(Play.Clip), Printable(Play.File));

            (void)dmui::DrawStyledText(Client, Text, { .tone = Play.File.empty() ? dmui::TextTone::kMuted : dmui::TextTone::kSuccess });
        }

        if (Drawn == 0)
            Panel::DrawMuted(Client, Panel::Tr("Overlay_NoRule", "No rules were checked in the last 10 seconds."));
    }

    void DrawEvents(dmui::Client& Client)
    {
        DrawHeading(Client, Panel::Tr("Overlay_Events", "Animation events"));

        const auto Events = DebugTrace::RecentEvents();

        if (Events.empty())
        {
            Panel::DrawMuted(Client, Panel::Tr("Overlay_NoneYet", "None yet."));
            return;
        }

        for (const auto& Event : Events)
        {
            const auto Text = Event.Payload.empty() ? std::format("{:4.1f}s  {}", Event.SecondsAgo, Event.Tag) :
                                                      std::format("{:4.1f}s  {}  ({})", Event.SecondsAgo, Event.Tag, Event.Payload);
            const bool Ours = Event.Tag.starts_with("MWB") || Event.Tag.starts_with("mwb");

            (void)dmui::DrawStyledText(Client, Text, { .tone = Ours ? dmui::TextTone::kAccent : dmui::TextTone::kInherit });
        }
    }

    void Draw(dmui::Client& Client)
    {
        const auto State = DebugTrace::Latest();

        if (!State.HasPlayer)
        {
            Panel::DrawMuted(Client, Panel::Tr("Overlay_Waiting", "Waiting for the game..."));
            return;
        }

        const auto Plays = AnimationReplacer::RecentPlays();

        DrawState(Client, State);
        DrawClips(Client, State, Plays);
        DrawReplacements(Client, Plays);
        DrawEvents(Client);
    }
}

namespace Panel
{
    void SetOverlayShown(bool Show)
    {
        if (!Owner || Page == DMUI_INVALID_PAGE_HANDLE || Show == Shown)
            return;

        if (Show)
        {
            if (!Owner->RequestFrame(Page))
            {
                REX::WARN("Panel: cannot show the debug overlay ({})", DMUI_ResultToString(Owner->LastResult()));
                return;
            }

            DebugTrace::SetActive(true);
        }
        else
        {
            (void)Owner->ReleaseFrame(Page);
            DebugTrace::SetActive(false);
        }

        Shown = Show;
        REX::INFO("Panel: debug overlay {}", Shown ? "shown" : "hidden");
    }

    bool OverlayShown()
    {
        return Shown;
    }

    void RegisterOverlay(dmui::Client& Client)
    {
        const auto Added = Client.AddPage(
            { .id = "debug-overlay", .displayName = Panel::Tr("Overlay_Name", "Debug overlay").c_str(), .summary = Panel::Tr("Overlay_Summary", "Animations, replacements and animation events while you play.").c_str(), .kind = DMUI_PAGE_KIND_OVERLAY, .iconName = "bug" },
            [&Client] { Draw(Client); });

        if (!Added)
        {
            REX::WARN("Panel: cannot register the debug overlay ({})", DMUI_ResultToString(Client.LastResult()));
            return;
        }

        Owner = &Client;
        Page = *Added;

        (void)Client.ConfigureOverlay(Page, { .anchor = DMUI_OVERLAY_ANCHOR_TOP_RIGHT,
                                                .offset = { 24.0f, 96.0f },
                                                .size = { 520.0f, 560.0f },
                                                .minimumSize = { 320.0f, 200.0f },
                                                .opacity = 0.85f,
                                                .contentScale = 1.0f,
                                                .backgroundVisible = 1,
                                                .borderVisible = 1,
                                                .allowArrangement = 1 });

        const auto Hotkey = Client.AddHotkeyAction("mwb.debug-overlay", Tr("Hotkey_DebugOverlay", "Debug overlay (mod authors)").c_str(), "none", [](bool Pressed)
        {
            if (Pressed)
                SetOverlayShown(!OverlayShown());
        }, DMUI_HOTKEY_CONTEXT_HOST_INPUT_INACTIVE);

        if (!Hotkey)
            REX::WARN("Panel: cannot register the hotkey mwb.debug-overlay ({})", DMUI_ResultToString(Client.LastResult()));
    }
}
