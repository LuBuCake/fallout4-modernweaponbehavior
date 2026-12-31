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

#include "CodeScan.h"

namespace
{
    constexpr std::uint8_t CallRel32Opcode = 0xE8;
    constexpr std::size_t  CallRel32DisplacementOffset = 1;
}

namespace CodeScan
{
    bool IsDirectCall(std::uintptr_t Address)
    {
        return *reinterpret_cast<const std::uint8_t*>(Address) == CallRel32Opcode;
    }

    std::optional<std::uintptr_t> FindDirectCall(std::uintptr_t Begin, std::uintptr_t Target, std::size_t ScanSize)
    {
        for (std::size_t i = 0; i + CallRel32Size <= ScanSize; ++i)
        {
            const auto Address = Begin + i;

            if (!IsDirectCall(Address))
                continue;

            const auto Displacement = *reinterpret_cast<const std::int32_t*>(Address + CallRel32DisplacementOffset);

            if (static_cast<std::uintptr_t>(static_cast<std::intptr_t>(Address + CallRel32Size) + Displacement) == Target)
                return Address;
        }

        return std::nullopt;
    }

    std::string_view VtableClassName(std::uintptr_t Vtable)
    {
        struct CompleteObjectLocator
        {
            std::uint32_t Signature;
            std::uint32_t Offset;
            std::uint32_t CDOffset;
            std::uint32_t TypeDescriptorRVA;
        };

        const auto Locator = *reinterpret_cast<const CompleteObjectLocator* const*>(Vtable - sizeof(void*));

        if (!Locator)
            return {};

        const auto ModuleBase = REX::FModule::GetExecutingModule().GetBaseAddress();

        return reinterpret_cast<const char*>(ModuleBase + Locator->TypeDescriptorRVA + 2 * sizeof(void*));
    }
}
