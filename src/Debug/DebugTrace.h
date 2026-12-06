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

#include "Hooks/ClipGeneratorHook.h"

namespace DebugTrace
{
    struct Snapshot
    {
        bool                          HasPlayer{ false };
        std::string                   Weapon;
        bool                          Gun{ false };
        RE::GUN_STATE                 State{ RE::GUN_STATE::kDrawn };
        bool                          ThirdPerson{ false };
        bool                          Automatic{ false };
        std::uint32_t                 Loaded{ 0 };
        std::uint32_t                 Capacity{ 0 };
        std::vector<Hooks::ClipState> Clips;
    };

    struct EventLine
    {
        std::string Tag;
        std::string Payload;
        float       SecondsAgo{ 0.0f };
    };

    void SetActive(bool Active);

    [[nodiscard]] bool Active();

    void OnPlayerEvent(const RE::BSAnimationGraphEvent& Event);

    void Tick(RE::PlayerCharacter* Player);

    [[nodiscard]] Snapshot Latest();

    [[nodiscard]] std::vector<EventLine> RecentEvents();
}
