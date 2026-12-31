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

    std::size_t ChosenTarget{ 0 };

    [[nodiscard]] std::string TargetLabel(const RE::TESForm& Form, bool IsWeapon)
    {
        return IsWeapon ? Panel::Tr("Exclusions_ThisWeapon", "This weapon") : Panel::Fill(Panel::Tr("Exclusions_Keyword", "Keyword {}"), { Panel::FormLabel(Form) });
    }

    [[nodiscard]] bool CanToggle(FeatureState State)
    {
        return State == FeatureState::On || State == FeatureState::ExcludedByPlayer || State == FeatureState::OptionOff;
    }

    void DrawWeaponInHand(dmui::Client& Client)
    {
        (void)Client.DrawSectionHeader(Panel::Tr("Common_WeaponInHand", "Weapon in hand").c_str());

        const auto Weapon = Panel::WeaponInHand();

        if (!Weapon)
        {
            Panel::DrawMuted(Client, Panel::Tr("Exclusions_NoWeapon", "Equip a weapon to see which features it uses."));
            return;
        }

        (void)dmui::DrawLabeledValue(Client, Panel::FormLabel(*Weapon->Base), Panel::FormOrigin(*Weapon->Base), { .valueStyle = { .tone = dmui::TextTone::kMuted } });
        (void)dmui::DrawStyledText(Client,
            Panel::Tr("Exclusions_About",
                "Exclude a feature to remove it from this weapon or from every weapon with the chosen keyword. It takes effect immediately, and you can bring it back with Restore."),
            { .tone = dmui::TextTone::kMuted, .wrapped = true });
        dmui::ui::Spacing();

        std::vector<const RE::TESForm*> Targets{ Weapon->Base };

        for (const auto Keyword : WeaponConfig::TargetKeywords(Weapon->Base, Weapon->Instance))
            Targets.push_back(Keyword);

        ChosenTarget = std::min(ChosenTarget, Targets.size() - 1);

        if (dmui::ui::BeginCombo(std::format("{}###exclude-for", Panel::Tr("Exclusions_ExcludeFor", "Exclude for")).c_str(), TargetLabel(*Targets[ChosenTarget], ChosenTarget == 0).c_str()))
        {
            for (std::size_t Index = 0; Index < Targets.size(); ++Index)
            {
                dmui::ui::PushID(static_cast<std::int32_t>(Index));

                if (dmui::ui::Selectable(TargetLabel(*Targets[Index], Index == 0).c_str(), Index == ChosenTarget))
                    ChosenTarget = Index;

                dmui::ui::PopID();
            }

            dmui::ui::EndCombo();
        }

        dmui::ui::Spacing();

        if (!dmui::ui::BeginTable("weapon-features", 4, dmui::ui::TableFlags::kRowBg | dmui::ui::TableFlags::kBordersInnerH))
            return;

        dmui::ui::TableSetupColumn(Panel::Tr("Column_Feature", "Feature").c_str(), dmui::ui::TableColumnFlags::kWidthStretch, 1.0f);
        dmui::ui::TableSetupColumn(Panel::Tr("Column_State", "State").c_str(), dmui::ui::TableColumnFlags::kWidthStretch, 0.7f);
        dmui::ui::TableSetupColumn(Panel::Tr("Column_From", "From").c_str(), dmui::ui::TableColumnFlags::kWidthStretch, 1.6f);
        dmui::ui::TableSetupColumn("", dmui::ui::TableColumnFlags::kWidthFixed, 90.0f);
        dmui::ui::TableHeadersRow();

        for (const auto& Report : WeaponConfig::Report(Weapon->Base, Weapon->Instance))
        {
            dmui::ui::PushID(static_cast<std::int32_t>(Report.Which));
            dmui::ui::TableNextRow();

            (void)dmui::ui::TableSetColumnIndex(0);
            dmui::ui::TextUnformatted(Panel::FeatureLabel(Report.Which).c_str());

            (void)dmui::ui::TableSetColumnIndex(1);
            (void)dmui::DrawStyledText(Client, Panel::StateLabel(Report.State), { .tone = Panel::StateTone(Report.State) });

            (void)dmui::ui::TableSetColumnIndex(2);
            (void)dmui::DrawStyledText(Client, Panel::SourceLabel(Report), { .tone = dmui::TextTone::kMuted });

            (void)dmui::ui::TableSetColumnIndex(3);

            if (CanToggle(Report.State))
            {
                if (dmui::ui::Button(std::format("{}###toggle", Report.State == FeatureState::ExcludedByPlayer ? Panel::Tr("Exclusions_Restore", "Restore") : Panel::Tr("Exclusions_Exclude", "Exclude")).c_str(), { -1.0f, 0.0f }))
                    WeaponConfig::TogglePlayerExclusion(Targets[ChosenTarget], Report.Which, Weapon->Base, Weapon->Instance);
            }

            dmui::ui::PopID();
        }

        dmui::ui::EndTable();
    }

    void DrawMine(dmui::Client& Client)
    {
        (void)Client.DrawSectionHeader(Panel::Tr("Exclusions_Mine", "My exclusions").c_str());

        const auto Mine = WeaponConfig::PlayerExclusions();

        if (Mine.empty())
        {
            (void)dmui::DrawStyledText(Client, Panel::Tr("Exclusions_None", "You haven't excluded anything yet."), { .tone = dmui::TextTone::kMuted, .wrapped = true });
            return;
        }

        if (!dmui::ui::BeginTable("my-exclusions", 3, dmui::ui::TableFlags::kRowBg | dmui::ui::TableFlags::kBordersInnerH))
            return;

        dmui::ui::TableSetupColumn(Panel::Tr("Exclusions_ColumnTarget", "Weapon or keyword").c_str(), dmui::ui::TableColumnFlags::kWidthStretch, 1.0f);
        dmui::ui::TableSetupColumn(Panel::Tr("Exclusions_ColumnFeatures", "Excluded features (click to restore one)").c_str(), dmui::ui::TableColumnFlags::kWidthStretch, 2.0f);
        dmui::ui::TableSetupColumn("", dmui::ui::TableColumnFlags::kWidthFixed, 90.0f);
        dmui::ui::TableHeadersRow();

        std::optional<std::pair<std::size_t, std::optional<Feature>>> Removal;

        for (std::size_t Index = 0; Index < Mine.size(); ++Index)
        {
            const auto& Entry = Mine[Index];

            dmui::ui::PushID(static_cast<std::int32_t>(Index));
            dmui::ui::TableNextRow();

            (void)dmui::ui::TableSetColumnIndex(0);
            const auto Label = Entry.Form ? Panel::FormLabel(*Entry.Form) : Panel::Fill(Panel::Tr("Exclusions_PluginNotLoaded", "{} (plugin not loaded)"), { std::format("0x{:06X}", Entry.LocalID) });
            dmui::ui::TextUnformatted((Entry.Keyword ? Panel::Fill(Panel::Tr("Exclusions_Keyword", "Keyword {}"), { Label }) : Label).c_str());
            (void)dmui::DrawStyledText(Client, std::format("{} 0x{:06X}", Entry.Plugin, Entry.LocalID), { .tone = dmui::TextTone::kMuted });

            (void)dmui::ui::TableSetColumnIndex(1);

            for (std::size_t Position = 0; Position < Entry.Features.size(); ++Position)
            {
                const auto Which = Entry.Features[Position];

                if (Position > 0)
                    dmui::ui::SameLine();

                dmui::ui::PushID(static_cast<std::int32_t>(Which));

                if (dmui::ui::Button(std::format("{}  x", Panel::FeatureLabel(Which)).c_str()))
                    Removal = { Index, Which };

                dmui::ui::PopID();
            }

            (void)dmui::ui::TableSetColumnIndex(2);

            if (dmui::ui::Button(std::format("{}###remove-all", Panel::Tr("Exclusions_RemoveAll", "Remove all")).c_str(), { -1.0f, 0.0f }))
                Removal = { Index, std::nullopt };

            dmui::ui::PopID();
        }

        dmui::ui::EndTable();

        if (Removal)
            WeaponConfig::RemovePlayerExclusion(Removal->first, Removal->second);
    }
}

namespace Panel
{
    void DrawExclusions(dmui::Client& Client)
    {
        DrawWeaponInHand(Client);
        dmui::ui::Spacing();
        DrawMine(Client);
    }
}
