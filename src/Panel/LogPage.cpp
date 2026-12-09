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

#include <DearModdingUI/TextView.h>
#include <DearModdingUI/UI.h>
#include <REX/W32/OLE32.h>
#include <REX/W32/SHELL32.h>

#include <fstream>

namespace
{
    constexpr auto        RefreshInterval = std::chrono::milliseconds{ 500 };
    constexpr std::size_t MaximumBytes = 8 * 1024 * 1024;
    constexpr std::size_t MaximumMatches = 20000;
    constexpr std::size_t SearchBytes = 256;

    struct LogView
    {
        std::filesystem::path                 File;
        std::string                           Raw;
        std::string                           Text;
        std::vector<std::size_t>              Lines{ 0 };
        std::uintmax_t                        ReadUpTo{ 0 };
        std::uint64_t                         Revision{ 1 };
        std::chrono::steady_clock::time_point Checked{};
        std::string                           Search;
        std::string                           SearchedFor;
        std::uint64_t                         SearchedRevision{ 0 };
        std::vector<std::size_t>              Matches;
        std::uint64_t                         MatchRevision{ 1 };
        dmui::TextViewState                   State;
        bool                                  Follow{ true };
        bool                                  Missing{ false };
    };

    LogView View;

    [[nodiscard]] std::filesystem::path LogFile()
    {
        wchar_t*   Known = nullptr;
        const auto Result = REX::W32::SHGetKnownFolderPath(REX::W32::FOLDERID_Documents, REX::W32::KF_FLAG_DEFAULT, nullptr, &Known);
        const std::unique_ptr<wchar_t[], decltype(&REX::W32::CoTaskMemFree)> Owned(Known, REX::W32::CoTaskMemFree);

        if (!Owned || Result != 0)
            return {};

        return std::filesystem::path{ Owned.get() } / std::format("My Games/{}/F4SE/MWB.log", F4SE::GetSaveFolderName());
    }

    [[nodiscard]] std::string Utf8(const std::filesystem::path& Path)
    {
        const auto Text = Path.u8string();

        return { Text.begin(), Text.end() };
    }

    [[nodiscard]] std::size_t SequenceLength(std::string_view Bytes, std::size_t At)
    {
        const auto Byte = [&](std::size_t Index) { return static_cast<unsigned char>(Bytes[Index]); };
        const auto Lead = Byte(At);

        std::size_t   Length = 0;
        unsigned char Lowest = 0x80;
        unsigned char Highest = 0xBF;

        if (Lead >= 0xC2 && Lead <= 0xDF)
            Length = 2;
        else if (Lead >= 0xE0 && Lead <= 0xEF)
        {
            Length = 3;
            Lowest = Lead == 0xE0 ? 0xA0 : 0x80;
            Highest = Lead == 0xED ? 0x9F : 0xBF;
        }
        else if (Lead >= 0xF0 && Lead <= 0xF4)
        {
            Length = 4;
            Lowest = Lead == 0xF0 ? 0x90 : 0x80;
            Highest = Lead == 0xF4 ? 0x8F : 0xBF;
        }

        if (Length == 0 || At + Length > Bytes.size() || Byte(At + 1) < Lowest || Byte(At + 1) > Highest)
            return 0;

        for (std::size_t Next = At + 2; Next < At + Length; ++Next)
        {
            if ((Byte(Next) & 0xC0) != 0x80)
                return 0;
        }

        return Length;
    }

    void Rebuild()
    {
        View.Text.clear();
        View.Text.reserve(View.Raw.size());

        for (std::size_t At = 0; At < View.Raw.size();)
        {
            const auto Character = static_cast<unsigned char>(View.Raw[At]);

            if (Character == '\r' || Character == 0)
            {
                ++At;
                continue;
            }

            if (Character < 0x80)
            {
                View.Text += static_cast<char>(Character);
                ++At;
                continue;
            }

            if (const auto Length = SequenceLength(View.Raw, At); Length > 0)
            {
                View.Text.append(View.Raw, At, Length);
                At += Length;
            }
            else
            {
                View.Text += '?';
                ++At;
            }
        }

        while (!View.Text.empty() && View.Text.back() == '\n')
            View.Text.pop_back();

        View.Lines.assign(1, 0);

        for (auto Position = View.Text.find('\n'); Position != std::string::npos; Position = View.Text.find('\n', Position + 1))
            View.Lines.push_back(Position + 1);

        ++View.Revision;
    }

    void Refresh()
    {
        const auto Now = std::chrono::steady_clock::now();

        if (Now - View.Checked < RefreshInterval)
            return;

        View.Checked = Now;

        if (View.File.empty())
            View.File = LogFile();

        std::error_code Error;
        const auto      Size = std::filesystem::file_size(View.File, Error);

        View.Missing = static_cast<bool>(Error);

        if (Error || Size == View.ReadUpTo)
            return;

        if (Size < View.ReadUpTo)
        {
            View.Raw.clear();
            View.ReadUpTo = 0;
        }

        std::ifstream Stream{ View.File, std::ios::binary };

        if (!Stream)
            return;

        Stream.seekg(static_cast<std::streamoff>(View.ReadUpTo));

        std::string Added(static_cast<std::size_t>(Size - View.ReadUpTo), '\0');
        Stream.read(Added.data(), static_cast<std::streamsize>(Added.size()));
        Added.resize(static_cast<std::size_t>(Stream.gcount()));

        if (Added.empty())
            return;

        View.ReadUpTo += Added.size();
        View.Raw += Added;

        if (View.Raw.size() > MaximumBytes)
        {
            auto Cut = View.Raw.find('\n', View.Raw.size() - MaximumBytes);
            Cut = Cut == std::string::npos ? View.Raw.size() - MaximumBytes : Cut + 1;
            View.Raw.erase(0, Cut);
        }

        Rebuild();
    }

    void FindMatches()
    {
        if (View.SearchedFor == View.Search && View.SearchedRevision == View.Revision)
            return;

        View.SearchedFor = View.Search;
        View.SearchedRevision = View.Revision;
        View.Matches.clear();
        ++View.MatchRevision;

        if (View.Search.empty())
            return;

        const auto Lower = [](char Character) { return static_cast<char>(std::tolower(static_cast<unsigned char>(Character))); };
        auto Needle = View.Search;
        auto Haystack = View.Text;

        std::ranges::transform(Needle, Needle.begin(), Lower);
        std::ranges::transform(Haystack, Haystack.begin(), Lower);

        for (auto Position = Haystack.find(Needle); Position != std::string::npos && View.Matches.size() < MaximumMatches;
             Position = Haystack.find(Needle, Position + Needle.size()))
            View.Matches.push_back(Position);
    }

    void DrawControls(dmui::Client& Client)
    {
        bool Verbose = Settings::VerboseLog();

        if (dmui::ui::Checkbox(std::format("{}###verbose", Panel::Tr("Option_VerboseLog", "Detailed log")).c_str(), &Verbose))
        {
            Settings::SetToggle(Settings::Option::VerboseLog, Verbose);
            Settings::Save();
        }

        dmui::ui::SameLine();
        (void)dmui::ui::Checkbox(std::format("{}###follow", Panel::Tr("Log_Follow", "Follow the end")).c_str(), &View.Follow);
        dmui::ui::SameLine();

        if (dmui::ui::Button(std::format("{}###open-folder", Panel::Tr("Log_OpenFolder", "Open the folder")).c_str()))
        {
            const auto Folder = Utf8(View.File.parent_path());

            if (!Client.OpenExternal({ .targetKind = DMUI_EXTERNAL_TARGET_DIRECTORY, .target = Folder.c_str() }))
                REX::WARN("Log page: cannot open {} ({})", Folder, DMUI_ResultToString(Client.LastResult()));
        }
    }
}

namespace Panel
{
    void DrawLog(dmui::Client& Client)
    {
        Refresh();

        (void)Client.DrawSectionHeader("MWB.log");
        DrawMuted(Client, View.Missing ? Fill(Tr("Log_Missing", "{} does not exist yet."), { Utf8(View.File) }) : Utf8(View.File));
        DrawControls(Client);

        if (View.Text.empty())
            return;

        (void)Client.DrawSearchInput("log-search", Tr("Log_Search", "Search the log").c_str(), View.Search, SearchBytes);
        FindMatches();

        dmui::TextViewRequest Request{
            .text = View.Text,
            .lineOffsets = View.Lines,
            .matchByteOffsets = View.Matches,
            .matchByteLength = View.Search.size(),
            .contentRevision = View.Revision,
            .matchRevision = View.MatchRevision,
            .viewport = dmui::ui::GetContentRegionAvail(),
        };

        if (!View.Search.empty())
        {
            dmui::ui::SameLine();

            if (dmui::ui::Button(std::format("{}###previous", Tr("Log_Previous", "Previous")).c_str()))
                (void)dmui::SelectPreviousTextMatch(Request, View.State);

            dmui::ui::SameLine();

            if (dmui::ui::Button(std::format("{}###next", Tr("Log_Next", "Next")).c_str()))
                (void)dmui::SelectNextTextMatch(Request, View.State);

            dmui::ui::SameLine();
            DrawMuted(Client, View.Matches.size() >= MaximumMatches ? Fill(Tr("Log_ManyMatches", "{}+ matches"), { std::to_string(MaximumMatches) }) :
                                                                     Fill(Tr("Log_Matches", "{} match(es)"), { std::to_string(View.Matches.size()) }));
            Request.viewport = dmui::ui::GetContentRegionAvail();
        }

        if (View.Follow && View.Search.empty() && View.State.contentRevision != View.Revision && !View.Lines.empty())
            (void)dmui::RevealTextOffset(Request, View.State, View.Lines.back());

        (void)Client.DrawTextView("mwb-log", Request, View.State);
    }
}
