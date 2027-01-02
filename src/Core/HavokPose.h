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

namespace HavokPose
{
    inline constexpr std::ptrdiff_t GraphCharacter = 0x1C8;

    struct alignas(16) QsTransform
    {
        float Translation[4];
        float Rotation[4];
        float Scale[4];
    };
    static_assert(sizeof(QsTransform) == 0x30);

    [[nodiscard]] std::span<QsTransform> Bones(void* Output);

    [[nodiscard]] const void* ActiveCharacter(RE::PlayerCharacter* Player);
}
