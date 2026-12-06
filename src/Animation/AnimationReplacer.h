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

#include "Core/EquippedWeapon.h"

namespace AnimationReplacer
{
    struct ConditionLine
    {
        std::string         Label;
        std::optional<bool> Holds;
        std::uint32_t       Depth{ 0 };
    };

    struct RuleCheck
    {
        bool                       Holds{ false };
        std::vector<ConditionLine> Lines;
    };

    struct ClipPlay
    {
        std::string Clip;
        std::string File;
        std::string Where;
        float       SecondsAgo{ 0.0f };
    };

    void Install();

    [[nodiscard]] bool Enabled();

    void Tick(RE::PlayerCharacter* Player);

    [[nodiscard]] bool TrackingLoops();

    void AfterClipUpdate(void* Clip, const void* Context, float Before, float Delta);

    void OnClipDeactivated(const void* Clip);

    [[nodiscard]] const char* LoadKeyFor(std::string_view File);

    [[nodiscard]] bool NativeTo(const void* SubgraphData, std::string_view File);

    void QueueFor(void** Context, const std::unordered_set<std::string>& ClipStems);

    void SetPaused(bool Pause);

    [[nodiscard]] bool IsPaused();

    [[nodiscard]] std::size_t FileCount();

    [[nodiscard]] RuleCheck CheckRule(std::size_t RuleIndex, const Core::EquippedWeapon& Weapon);

    [[nodiscard]] std::vector<ClipPlay> RecentPlays();
}
