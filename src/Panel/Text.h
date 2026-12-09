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

namespace Panel
{
    inline constexpr auto ClientID = "lubucake.modern-weapon-behavior";

    struct Text
    {
        const char* Key;
        const char* English;
    };

    [[nodiscard]] consteval Text Loc(const char* Key, const char* English)
    {
        return { Key, English };
    }

    [[nodiscard]] const std::string& Tr(std::string_view Key, std::string_view English);

    [[nodiscard]] const std::string& Tr(const Text& Which);

    [[nodiscard]] const char* Registered(std::string_view Key, std::string_view English, bool HostTranslates);

    [[nodiscard]] bool LanguageKnown();

    [[nodiscard]] std::string Fill(std::string_view Template, std::initializer_list<std::string_view> Values);
}
