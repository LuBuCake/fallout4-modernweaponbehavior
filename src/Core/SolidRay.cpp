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

#include "SolidRay.h"

namespace
{
    constexpr std::array SolidLayers{ RE::COL_LAYER::kStatic, RE::COL_LAYER::kAnimStatic, RE::COL_LAYER::kTransparent, RE::COL_LAYER::kTrees, RE::COL_LAYER::kProps,
        RE::COL_LAYER::kTerrain, RE::COL_LAYER::kTrap, RE::COL_LAYER::kGround, RE::COL_LAYER::kDebrisLarge, RE::COL_LAYER::kClutterLarge };

    constexpr std::ptrdiff_t PickFilterInfoOffset = 0x0C;
    constexpr std::ptrdiff_t BodyFilterInfoOffset = 0x44;
    constexpr std::uint32_t  LayerBits = 0x7F;

    constexpr std::size_t RayPasses = 8;
    constexpr float       RayStep = 0.5f;

    template <class T>
    [[nodiscard]] T& At(const void* Object, std::ptrdiff_t Offset)
    {
        return *reinterpret_cast<T*>(reinterpret_cast<std::uintptr_t>(Object) + Offset);
    }

    [[nodiscard]] bool Solid(const RE::hknpBody* Body)
    {
        const auto Layer = Body ? At<std::uint32_t>(Body, BodyFilterInfoOffset) & LayerBits : 0u;

        return std::ranges::any_of(SolidLayers, [Layer](RE::COL_LAYER Each) { return static_cast<std::uint32_t>(Each) == Layer; });
    }
}

namespace SolidRay
{
    float FreeFraction(RE::TESObjectCELL* Cell, const RE::NiPoint3& From, const RE::NiPoint3& To)
    {
        const auto  Way = To - From;
        const float Length = std::sqrt(Way.x * Way.x + Way.y * Way.y + Way.z * Way.z);
        float       Start = 0.0f;

        if (Length < RayStep)
            return 1.0f;

        for (std::size_t Pass = 0; Pass < RayPasses && Start < 1.0f; ++Pass)
        {
            RE::bhkPickData Pick;

            Pick.SetStartEnd(From + Way * Start, To);
            At<std::uint32_t>(std::addressof(Pick), PickFilterInfoOffset) = static_cast<std::uint32_t>(RE::COL_LAYER::kCharController);

            (void)Cell->Pick(Pick);

            if (!Pick.HasHit())
                return 1.0f;

            const float Hit = Start + (1.0f - Start) * Pick.GetHitFraction();

            if (Solid(Pick.GetBody()))
                return Hit;

            Start = Hit + RayStep / Length;
        }

        return 1.0f;
    }
}
