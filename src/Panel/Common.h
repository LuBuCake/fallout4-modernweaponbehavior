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

#pragma once

#include "Config/WeaponConfig.h"
#include "Core/EquippedWeapon.h"
#include "Text.h"

#include <DearModdingUI/Client.h>

namespace Panel
{
    [[nodiscard]] std::optional<Core::EquippedWeapon> WeaponInHand();

    [[nodiscard]] std::string FormLabel(const RE::TESForm& Form);

    [[nodiscard]] std::string FormOrigin(const RE::TESForm& Form);

    [[nodiscard]] std::string FeatureLabel(WeaponConfig::Feature Which);

    [[nodiscard]] const char* StateLabel(WeaponConfig::FeatureState State);

    [[nodiscard]] dmui::TextTone StateTone(WeaponConfig::FeatureState State);

    [[nodiscard]] std::string SourceLabel(const WeaponConfig::FeatureReport& Report);

    [[nodiscard]] const char* GunStateLabel(RE::GUN_STATE State);

    void DrawMuted(dmui::Client& Client, std::string_view Text);

    void SetOverlayShown(bool Shown);

    [[nodiscard]] bool OverlayShown();

    void RegisterOverlay(dmui::Client& Client);

    void DrawFeatures(dmui::Client& Client);

    void DrawExclusions(dmui::Client& Client);

    void DrawWeapon(dmui::Client& Client);

    void DrawReplacer(dmui::Client& Client);

    void DrawLog(dmui::Client& Client);

    void DrawChangelog(dmui::Client& Client);
}
