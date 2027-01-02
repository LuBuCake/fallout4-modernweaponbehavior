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

#include "Movement/LeanMath.h"

namespace LeanPose
{
    struct View
    {
        float Side{ 0.0f };
        float Degrees{ 0.0f };
    };

    void ShowFirstPerson(RE::PlayerCharacter* Player, const View& Wanted);

    void ShowThirdPerson(RE::PlayerCharacter* Player, const LeanMath::Body& Wanted);

    void Hide();

    void OnGenerate(const void* Character, void* Output);
}
