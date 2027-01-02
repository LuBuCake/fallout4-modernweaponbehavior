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

#include "HavokPose.h"

namespace
{
    constexpr std::ptrdiff_t TracksCount = 0x04;
    constexpr std::ptrdiff_t PoseHeader = 0x30;
    constexpr std::ptrdiff_t HeaderNumData = 0x02;
    constexpr std::ptrdiff_t HeaderDataOffset = 0x04;
    constexpr std::ptrdiff_t HeaderOnFraction = 0x08;
    constexpr std::ptrdiff_t HeaderFlags = 0x0C;
    constexpr std::uint8_t   HeaderFlagNotPose = 0x10;

    template <class T>
    [[nodiscard]] T Read(const void* Base, std::ptrdiff_t Offset)
    {
        return *reinterpret_cast<const T*>(reinterpret_cast<std::uintptr_t>(Base) + Offset);
    }
}

namespace HavokPose
{
    std::span<QsTransform> Bones(void* Output)
    {
        const auto Tracks = Read<std::byte*>(Output, 0);

        if (!Tracks || Read<std::int32_t>(Tracks, TracksCount) < 3)
            return {};

        const auto Header = Tracks + PoseHeader;
        const auto Count = Read<std::int16_t>(Header, HeaderNumData);

        if (Count <= 0 || Read<float>(Header, HeaderOnFraction) <= 0.0f || (Read<std::uint8_t>(Header, HeaderFlags) & HeaderFlagNotPose) != 0)
            return {};

        return { reinterpret_cast<QsTransform*>(Tracks + Read<std::int16_t>(Header, HeaderDataOffset)), static_cast<std::size_t>(Count) };
    }

    const void* ActiveCharacter(RE::PlayerCharacter* Player)
    {
        RE::BSTSmartPointer<RE::BSAnimationGraphManager> Manager;

        if (!Player || !Player->GetAnimationGraphManagerImpl(Manager) || !Manager || Manager->activeGraph >= Manager->graph.size())
            return nullptr;

        const auto Graph = Manager->graph[Manager->activeGraph].get();

        return Graph ? reinterpret_cast<const std::byte*>(Graph) + GraphCharacter : nullptr;
    }
}
