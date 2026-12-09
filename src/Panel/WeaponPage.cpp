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
#include "Core/GunState.h"

#include <DearModdingUI/UI.h>

namespace
{
    [[nodiscard]] const std::string& TypeLabel(const RE::TESObjectWEAP& Base)
    {
        const auto Type = Base.weaponData.type.get();

        if (Type == RE::WEAPON_TYPE::kGun)
            return Panel::Tr("WeaponType_Gun", "Gun");

        if (Type == RE::WEAPON_TYPE::kGrenade || Type == RE::WEAPON_TYPE::kMine)
            return Panel::Tr("WeaponType_Thrown", "Thrown");

        if (Type == RE::WEAPON_TYPE::kHandToHand)
            return Panel::Tr("WeaponType_Unarmed", "Unarmed");

        return Panel::Tr("WeaponType_Melee", "Melee");
    }

    [[nodiscard]] const RE::TESAmmo* AmmoOf(const Core::EquippedWeapon& Weapon)
    {
        if (Weapon.Data && Weapon.Data->ammo)
            return Weapon.Data->ammo;

        if (Weapon.Instance && Weapon.Instance->ammo)
            return Weapon.Instance->ammo;

        return Weapon.Base->weaponData.ammo;
    }

    void DrawLive(dmui::Client& Client, RE::PlayerCharacter& Player, const Core::EquippedWeapon& Weapon)
    {
        (void)Client.DrawSectionHeader(Panel::Tr("Weapon_RightNow", "Right now").c_str());

        const auto& Data = Weapon.Instance ? *Weapon.Instance : Weapon.Base->weaponData;

        (void)dmui::DrawLabeledValue(Client, Panel::Tr("Weapon_Type", "Type"), TypeLabel(*Weapon.Base));
        (void)dmui::DrawLabeledValue(Client, Panel::Tr("Weapon_Camera", "Camera"),
            Player.Is3rdPersonVisible() ? Panel::Tr("Common_ThirdPerson", "Third person") : Panel::Tr("Common_FirstPerson", "First person"));
        (void)dmui::DrawLabeledValue(Client, Panel::Tr("Common_GunState", "Gun state"), Panel::GunStateLabel(Core::GetGunState(&Player)));

        if (Weapon.Base->weaponData.type.get() != RE::WEAPON_TYPE::kGun)
            return;

        (void)dmui::DrawLabeledValue(Client, Panel::Tr("Common_FireMode", "Fire mode"),
            Data.flags.any(RE::WEAPON_FLAGS::kAutomatic) ? Panel::Tr("Common_Automatic", "Automatic") : Panel::Tr("Common_SemiAutomatic", "Semi-automatic"));

        const auto Ammo = AmmoOf(Weapon);

        if (!Ammo)
            return;

        const auto    Loaded = Weapon.Data ? Weapon.Data->ammoCount : 0u;
        std::uint32_t Owned = 0;
        Player.GetItemCount(Owned, const_cast<RE::TESAmmo*>(Ammo), false);

        const auto Reserve = Owned > Loaded ? Owned - Loaded : 0u;

        (void)dmui::DrawLabeledValue(Client, Panel::Tr("Weapon_Ammo", "Ammo"), Panel::FormLabel(*Ammo));
        (void)dmui::DrawLabeledValue(Client, Panel::Tr("Common_Magazine", "Magazine"),
            Panel::Fill(Panel::Tr("Weapon_MagazineValue", "{} / {}  ({} in reserve)"), { std::to_string(Loaded), std::to_string(Data.ammoCapacity), std::to_string(Reserve) }));
    }

    void DrawKeywords(dmui::Client& Client, const Core::EquippedWeapon& Weapon)
    {
        (void)Client.DrawSectionHeader(Panel::Tr("Weapon_Keywords", "Keywords that matter").c_str());
        Panel::DrawMuted(Client, Panel::Tr("Weapon_Keywords_Info", "The weapon's Anims keywords and the keywords any JSON entry or exclusion uses."));

        const auto Keywords = WeaponConfig::TargetKeywords(Weapon.Base, Weapon.Instance);

        if (Keywords.empty())
        {
            Panel::DrawMuted(Client, Panel::Tr("Common_None", "None."));
            return;
        }

        for (const auto Keyword : Keywords)
            (void)Client.DrawBulletText(std::format("{}  ({})", Panel::FormLabel(*Keyword), Panel::FormOrigin(*Keyword)).c_str());
    }

    void DrawFeatureTable(dmui::Client& Client, const Core::EquippedWeapon& Weapon)
    {
        (void)Client.DrawSectionHeader(Panel::Tr("Page_Features", "Features").c_str());
        Panel::DrawMuted(Client, Panel::Tr("Weapon_Features_Info", "Which JSON file and entry turn each feature on for this weapon. Exclude features on Tools > Exclusions."));

        if (!dmui::ui::BeginTable("weapon-in-hand-features", 3, dmui::ui::TableFlags::kRowBg | dmui::ui::TableFlags::kBordersInnerH))
            return;

        dmui::ui::TableSetupColumn(Panel::Tr("Column_Feature", "Feature").c_str(), dmui::ui::TableColumnFlags::kWidthStretch, 1.0f);
        dmui::ui::TableSetupColumn(Panel::Tr("Column_State", "State").c_str(), dmui::ui::TableColumnFlags::kWidthStretch, 0.7f);
        dmui::ui::TableSetupColumn(Panel::Tr("Column_From", "From").c_str(), dmui::ui::TableColumnFlags::kWidthStretch, 2.0f);
        dmui::ui::TableHeadersRow();

        for (const auto& Report : WeaponConfig::Report(Weapon.Base, Weapon.Instance))
        {
            dmui::ui::TableNextRow();

            (void)dmui::ui::TableSetColumnIndex(0);
            dmui::ui::TextUnformatted(Panel::FeatureLabel(Report.Which).c_str());

            (void)dmui::ui::TableSetColumnIndex(1);
            (void)dmui::DrawStyledText(Client, Panel::StateLabel(Report.State), { .tone = Panel::StateTone(Report.State) });

            (void)dmui::ui::TableSetColumnIndex(2);
            (void)dmui::DrawStyledText(Client, Panel::SourceLabel(Report), { .tone = dmui::TextTone::kMuted });
        }

        dmui::ui::EndTable();
    }

    void DrawReplacements(dmui::Client& Client, const Core::EquippedWeapon& Weapon)
    {
        (void)Client.DrawSectionHeader(Panel::Tr("Common_AnimationReplacer", "Animation replacer").c_str());

        const auto Rules = WeaponConfig::AnimationRulesFor(Weapon.Base, Weapon.Instance);

        Panel::DrawMuted(Client, Rules.empty() ? Panel::Tr("Weapon_NoRules", "No animationReplacements rule covers this weapon.") :
                                                 Panel::Fill(Panel::Tr("Weapon_Rules", "{} rule(s) cover this weapon. See Authors > Animation Replacer for which pass right now."),
                                                     { std::to_string(Rules.size()) }));
    }
}

namespace Panel
{
    void DrawWeapon(dmui::Client& Client)
    {
        (void)Client.DrawSectionHeader(Tr("Common_WeaponInHand", "Weapon in hand").c_str());

        bool Overlay = OverlayShown();

        if (dmui::ui::Checkbox(std::format("{}###overlay", Tr("Weapon_ShowOverlay", "Show the debug overlay")).c_str(), &Overlay))
            SetOverlayShown(Overlay);

        DrawMuted(Client, Tr("Weapon_ShowOverlay_Info",
                              "Clips playing, animation replacements and animation events, on screen while you play. "
                              "It also has a hotkey, Debug overlay, in Dear Modding UI's hotkey manager."));
        dmui::ui::Spacing();

        const auto Player = RE::PlayerCharacter::GetSingleton();
        const auto Weapon = WeaponInHand();

        if (!Player || !Weapon)
        {
            DrawMuted(Client, Tr("Weapon_NoWeapon", "Equip a weapon to see what Modern Weapon Behavior reads for it."));
            return;
        }

        (void)dmui::DrawLabeledValue(Client, FormLabel(*Weapon->Base), FormOrigin(*Weapon->Base), { .valueStyle = { .tone = dmui::TextTone::kMuted } });
        dmui::ui::Spacing();

        DrawLive(Client, *Player, *Weapon);
        dmui::ui::Spacing();
        DrawFeatureTable(Client, *Weapon);
        dmui::ui::Spacing();
        DrawKeywords(Client, *Weapon);
        dmui::ui::Spacing();
        DrawReplacements(Client, *Weapon);
    }
}
