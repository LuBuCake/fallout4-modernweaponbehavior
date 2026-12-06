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

#include <DearModdingUI/UI.h>

namespace
{
    constexpr float IndentStep = 18.0f;

    [[nodiscard]] std::string FilesOf(const WeaponConfig::AnimationRule& Rule)
    {
        std::string Text;

        for (const auto& Variant : Rule.Variants)
        {
            if (!Text.empty())
                Text += ", ";

            Text += Variant.File;

            if (Rule.Variants.size() > 1 && !Rule.Sequential)
                Text += std::format(" (weight {})", Variant.Weight);
        }

        return Text;
    }

    [[nodiscard]] std::string OptionsOf(const WeaponConfig::AnimationRule& Rule)
    {
        std::vector<std::string> Parts;

        if (Rule.Variants.size() > 1)
            Parts.emplace_back(Rule.Sequential ? "sequential" : "random");

        if (Rule.PickAgainEachLoop)
            Parts.emplace_back("pick again each loop");

        if (Rule.RecheckWhilePlaying)
            Parts.emplace_back("recheck while playing");

        if (Rule.BlendSeconds)
            Parts.push_back(std::format("blend {:g}s", *Rule.BlendSeconds));

        if (Rule.Chance)
            Parts.push_back(std::format("chance {:g}%", *Rule.Chance));

        if (Rule.Graphs != WeaponConfig::AnimationGraph::All)
        {
            namespace Graph = WeaponConfig::AnimationGraph;

            std::string Graphs;

            for (const auto& [Bit, Name] : { std::pair{ Graph::PlayerFirstPerson, "1st" }, std::pair{ Graph::PlayerThirdPerson, "3rd" },
                     std::pair{ Graph::PowerArmorFirstPerson, "PA 1st" }, std::pair{ Graph::PowerArmorThirdPerson, "PA 3rd" } })
            {
                if ((Rule.Graphs & Bit) != 0)
                    Graphs += (Graphs.empty() ? "" : "/") + std::string{ Name };
            }

            Parts.push_back("graphs " + Graphs);
        }

        std::string Text;

        for (const auto& Part : Parts)
            Text += (Text.empty() ? "" : ", ") + Part;

        return Text.empty() ? "-"s : Text;
    }

    void DrawStatus(dmui::Client& Client)
    {
        const auto& Rules = WeaponConfig::AnimationRules();

        (void)Client.DrawSectionHeader("Animation Replacer");

        if (!AnimationReplacer::Enabled())
        {
            Panel::DrawMuted(Client, "No JSON file has a valid animationReplacements rule, so the module is off (it turns on by itself when a rule is loaded).");
            return;
        }

        (void)dmui::DrawLabeledValue(Client, "Rules", std::format("{}", Rules.size()));
        (void)dmui::DrawLabeledValue(Client, "Replacement files", std::format("{}", AnimationReplacer::FileCount()));

        bool Replacing = !AnimationReplacer::IsPaused();

        if (dmui::ui::Checkbox("Replace animations", &Replacing))
            AnimationReplacer::SetPaused(!Replacing);

        Panel::DrawMuted(Client,
            "Turn off to compare with the original animations. Clips already playing keep their file until they start again. "
            "This switch is not saved: the replacer is on again the next time the game starts.");
    }

    void DrawConditions(dmui::Client& Client, const AnimationReplacer::RuleCheck& Check)
    {
        if (Check.Lines.empty())
        {
            Panel::DrawMuted(Client, "No conditions: the rule always passes.");
            return;
        }

        for (const auto& Line : Check.Lines)
        {
            const float Width = IndentStep * static_cast<float>(Line.Depth + 1);
            const auto  Mark = !Line.Holds ? "   "sv : *Line.Holds ? "OK "sv : "NO "sv;
            const auto  Tone = !Line.Holds ? dmui::TextTone::kMuted : *Line.Holds ? dmui::TextTone::kSuccess : dmui::TextTone::kError;

            dmui::ui::Indent(Width);
            (void)dmui::DrawStyledText(Client, std::format("{} {}", Mark, Line.Label), { .tone = Tone, .wrapped = true });
            dmui::ui::Unindent(Width);
        }
    }

    void DrawWeaponRules(dmui::Client& Client)
    {
        (void)Client.DrawSectionHeader("Weapon in hand");

        const auto Weapon = Panel::WeaponInHand();

        if (!Weapon)
        {
            Panel::DrawMuted(Client, "Equip a weapon to see which rules cover it and which pass right now.");
            return;
        }

        const auto  Indices = WeaponConfig::AnimationRulesFor(Weapon->Base, Weapon->Instance);
        const auto& Rules = WeaponConfig::AnimationRules();

        (void)dmui::DrawLabeledValue(Client, Panel::FormLabel(*Weapon->Base), Panel::FormOrigin(*Weapon->Base), { .valueStyle = { .tone = dmui::TextTone::kMuted } });

        if (Indices.empty())
        {
            Panel::DrawMuted(Client, "No rule covers this weapon.");
            return;
        }

        Panel::DrawMuted(Client,
            "In the order the replacer tries them: rules for this weapon, then form lists with it, keywords, and form lists with its keywords. "
            "For each clip, the first rule that passes plays (chance aside, and if its file is in the clip's graph).");

        std::unordered_set<std::string> Chosen;

        for (const auto Index : Indices)
        {
            const auto& Rule = Rules[Index];
            const auto  Check = AnimationReplacer::CheckRule(Index, *Weapon);
            const bool  First = Check.Holds && Chosen.insert(Rule.Clip).second;
            const auto  Verdict = First ? "plays now" : Check.Holds ? "passes, but an earlier rule wins" : "does not pass";

            dmui::ui::PushID(static_cast<std::int32_t>(Index));

            if (dmui::ui::CollapsingHeader(std::format("{}  ->  {}  [{}]###rule", Rule.Clip, FilesOf(Rule), Verdict).c_str()))
            {
                (void)dmui::DrawLabeledValue(Client, "From", std::format("{}  ({})", Rule.Where, WeaponConfig::AnimationRuleTarget(Index)));
                (void)dmui::DrawLabeledValue(Client, "Options", OptionsOf(Rule));
                DrawConditions(Client, Check);
                dmui::ui::Spacing();
            }

            dmui::ui::PopID();
        }
    }

    void DrawRecent(dmui::Client& Client)
    {
        (void)Client.DrawSectionHeader("Last played");

        const auto Plays = AnimationReplacer::RecentPlays();

        if (Plays.empty())
        {
            Panel::DrawMuted(Client, "No clip that a rule covers has started yet.");
            return;
        }

        if (!dmui::ui::BeginTable("replacer-recent", 3, dmui::ui::TableFlags::kRowBg | dmui::ui::TableFlags::kBordersInnerH))
            return;

        dmui::ui::TableSetupColumn("Clip", dmui::ui::TableColumnFlags::kWidthStretch, 1.0f);
        dmui::ui::TableSetupColumn("Played", dmui::ui::TableColumnFlags::kWidthStretch, 2.2f);
        dmui::ui::TableSetupColumn("When", dmui::ui::TableColumnFlags::kWidthFixed, 90.0f);
        dmui::ui::TableHeadersRow();

        for (const auto& Play : Plays)
        {
            dmui::ui::TableNextRow();

            (void)dmui::ui::TableSetColumnIndex(0);
            dmui::ui::TextUnformatted(Play.Clip.c_str());

            (void)dmui::ui::TableSetColumnIndex(1);

            if (Play.File.empty())
                Panel::DrawMuted(Client, "the original (no rule passed)");
            else
            {
                dmui::ui::TextUnformatted(Play.File.c_str());
                Panel::DrawMuted(Client, Play.Where);
            }

            (void)dmui::ui::TableSetColumnIndex(2);
            Panel::DrawMuted(Client, std::format("{:.0f}s ago", Play.SecondsAgo));
        }

        dmui::ui::EndTable();
    }

    void DrawAllRules(dmui::Client& Client)
    {
        const auto& Rules = WeaponConfig::AnimationRules();
        const auto& Skipped = WeaponConfig::SkippedAnimationRules();

        if (!dmui::ui::CollapsingHeader(std::format("All rules ({} loaded, {} skipped)###all-rules", Rules.size(), Skipped.size()).c_str()))
            return;

        if (!Skipped.empty())
        {
            (void)dmui::DrawStyledText(Client, "Skipped (the reason is in MWB.log, on the line that starts with the same text; search it on the Log page):",
                { .tone = dmui::TextTone::kWarning, .wrapped = true });

            for (const auto& Where : Skipped)
                (void)Client.DrawBulletText(Where.c_str());

            dmui::ui::Spacing();
        }

        if (Rules.empty() || !dmui::ui::BeginTable("replacer-all", 4, dmui::ui::TableFlags::kRowBg | dmui::ui::TableFlags::kBordersInnerH))
            return;

        dmui::ui::TableSetupColumn("Clip", dmui::ui::TableColumnFlags::kWidthStretch, 1.0f);
        dmui::ui::TableSetupColumn("Plays", dmui::ui::TableColumnFlags::kWidthStretch, 1.8f);
        dmui::ui::TableSetupColumn("For", dmui::ui::TableColumnFlags::kWidthStretch, 1.0f);
        dmui::ui::TableSetupColumn("Where", dmui::ui::TableColumnFlags::kWidthStretch, 1.4f);
        dmui::ui::TableHeadersRow();

        dmui::ui::ListClipper Clipper;
        Clipper.Begin(static_cast<std::int32_t>(Rules.size()));

        while (Clipper.Step())
        {
            for (auto Row = Clipper.DisplayStart; Row < Clipper.DisplayEnd; ++Row)
            {
                const auto  Index = static_cast<std::size_t>(Row);
                const auto& Rule = Rules[Index];

                dmui::ui::TableNextRow();

                (void)dmui::ui::TableSetColumnIndex(0);
                dmui::ui::TextUnformatted(Rule.Clip.c_str());

                (void)dmui::ui::TableSetColumnIndex(1);
                (void)dmui::DrawStyledText(Client, FilesOf(Rule), { .wrapped = true });

                (void)dmui::ui::TableSetColumnIndex(2);
                Panel::DrawMuted(Client, WeaponConfig::AnimationRuleTarget(Index));

                (void)dmui::ui::TableSetColumnIndex(3);
                Panel::DrawMuted(Client, Rule.Where);
            }
        }

        dmui::ui::EndTable();
    }
}

namespace Panel
{
    void DrawReplacer(dmui::Client& Client)
    {
        DrawStatus(Client);
        dmui::ui::Spacing();
        DrawWeaponRules(Client);
        dmui::ui::Spacing();
        DrawRecent(Client);
        dmui::ui::Spacing();
        DrawAllRules(Client);
    }
}
