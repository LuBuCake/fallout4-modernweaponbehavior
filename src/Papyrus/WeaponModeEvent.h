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

namespace WeaponModeEvent
{
    struct Switched
    {
        RE::TESObjectWEAP* Weapon{ nullptr };
        std::string        From;
        std::string        To;
        std::int32_t       RoundsBefore{ 0 };
        std::int32_t       CapacityBefore{ 0 };
    };

    struct Unavailable
    {
        RE::TESObjectWEAP* Weapon{ nullptr };
        std::string        Mode;
    };

    void SendSwitched(const Switched& Event);

    void SendUnavailable(const Unavailable& Event);
}
