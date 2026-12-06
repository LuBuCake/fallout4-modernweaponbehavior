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
    [[nodiscard]] const char* TypeLabel(const RE::TESObjectWEAP& Base)
    {
        const auto Type = Base.weaponData.type.get();

        if (Type == RE::WEAPON_TYPE::kGun)
            return "Gun";

        if (Type == RE::WEAPON_TYPE::kGrenade || Type == RE::WEAPON_TYPE::kMine)
            return "Thrown";

        if (Type == RE::WEAPON_TYPE::kHandToHand)
            return "Unarmed";

        return "Melee";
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
        (void)Client.DrawSectionHeader("Right now");

        const auto& Data = Weapon.Instance ? *Weapon.Instance : Weapon.Base->weaponData;

        (void)dmui::DrawLabeledValue(Client, "Type", TypeLabel(*Weapon.Base));
        (void)dmui::DrawLabeledValue(Client, "Camera", Player.Is3rdPersonVisible() ? "Third person" : "First person");
        (void)dmui::DrawLabeledValue(Client, "Gun state", Panel::GunStateLabel(Core::GetGunState(&Player)));

        if (Weapon.Base->weaponData.type.get() != RE::WEAPON_TYPE::kGun)
            return;

        (void)dmui::DrawLabeledValue(Client, "Fire mode", Data.flags.any(RE::WEAPON_FLAGS::kAutomatic) ? "Automatic" : "Semi-automatic");

        const auto Ammo = AmmoOf(Weapon);

        if (!Ammo)
            return;

        const auto    Loaded = Weapon.Data ? Weapon.Data->ammoCount : 0u;
        std::uint32_t Owned = 0;
        Player.GetItemCount(Owned, const_cast<RE::TESAmmo*>(Ammo), false);

        const auto Reserve = Owned > Loaded ? Owned - Loaded : 0u;

        (void)dmui::DrawLabeledValue(Client, "Ammo", Panel::FormLabel(*Ammo));
        (void)dmui::DrawLabeledValue(Client, "Magazine", std::format("{} / {}  ({} in reserve)", Loaded, Data.ammoCapacity, Reserve));
    }

    void DrawKeywords(dmui::Client& Client, const Core::EquippedWeapon& Weapon)
    {
        (void)Client.DrawSectionHeader("Keywords that matter");
        Panel::DrawMuted(Client, "The weapon's Anims keywords and the keywords any JSON entry or exclusion uses.");

        const auto Keywords = WeaponConfig::TargetKeywords(Weapon.Base, Weapon.Instance);

        if (Keywords.empty())
        {
            Panel::DrawMuted(Client, "None.");
            return;
        }

        for (const auto Keyword : Keywords)
            (void)Client.DrawBulletText(std::format("{}  ({})", Panel::FormLabel(*Keyword), Panel::FormOrigin(*Keyword)).c_str());
    }

    void DrawFeatureTable(dmui::Client& Client, const Core::EquippedWeapon& Weapon)
    {
        (void)Client.DrawSectionHeader("Features");
        Panel::DrawMuted(Client, "Which JSON file and entry turn each feature on for this weapon. Exclude features on Tools > Exclusions.");

        if (!dmui::ui::BeginTable("weapon-in-hand-features", 3, dmui::ui::TableFlags::kRowBg | dmui::ui::TableFlags::kBordersInnerH))
            return;

        dmui::ui::TableSetupColumn("Feature", dmui::ui::TableColumnFlags::kWidthStretch, 1.0f);
        dmui::ui::TableSetupColumn("State", dmui::ui::TableColumnFlags::kWidthStretch, 0.7f);
        dmui::ui::TableSetupColumn("From", dmui::ui::TableColumnFlags::kWidthStretch, 2.0f);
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
        (void)Client.DrawSectionHeader("Animation replacer");

        const auto Rules = WeaponConfig::AnimationRulesFor(Weapon.Base, Weapon.Instance);

        Panel::DrawMuted(Client, Rules.empty() ? "No animationReplacements rule covers this weapon."s :
                                                 std::format("{} rule(s) cover this weapon. See Authors > Animation Replacer for which pass right now.", Rules.size()));
    }
}

namespace Panel
{
    void DrawWeapon(dmui::Client& Client)
    {
        (void)Client.DrawSectionHeader("Weapon in hand");

        bool Overlay = OverlayShown();

        if (dmui::ui::Checkbox("Show the debug overlay", &Overlay))
            SetOverlayShown(Overlay);

        DrawMuted(Client, "Clips playing, animation replacements and animation events, on screen while you play. "
                          "It also has a hotkey, Debug overlay, in Dear Modding UI's hotkey manager.");
        dmui::ui::Spacing();

        const auto Player = RE::PlayerCharacter::GetSingleton();
        const auto Weapon = WeaponInHand();

        if (!Player || !Weapon)
        {
            DrawMuted(Client, "Equip a weapon to see what Modern Weapon Behavior reads for it.");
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
