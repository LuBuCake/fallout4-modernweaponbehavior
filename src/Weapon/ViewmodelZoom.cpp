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

#include "ViewmodelZoom.h"
#include "Settings/Settings.h"

#include <cmath>
#include <numbers>

namespace
{
    constexpr REL::ID PreRenderID{ 378257, 2228974 };
    constexpr REL::ID ViewmodelFOVID{ 50495, 2248399 };

    constexpr std::size_t  ScanSize = 0x800;
    constexpr std::uint8_t CallOpcode = 0xE8;
    constexpr std::size_t  CallInstructionSize = 5;

    constexpr float MinimumFOV = 1.0f;
    constexpr float MaximumFOV = 179.0f;
    constexpr float HalfDegreeInRadians = std::numbers::pi_v<float> / 360.0f;
    constexpr float DoubleRadianInDegrees = 360.0f / std::numbers::pi_v<float>;

    [[nodiscard]] bool Usable(float FOV)
    {
        return std::isfinite(FOV) && FOV >= MinimumFOV && FOV <= MaximumFOV;
    }

    [[nodiscard]] float Matched(float Viewmodel, float World, float Adjust)
    {
        const auto Aimed = World + Adjust;

        if (!Usable(Viewmodel) || !Usable(World) || !Usable(Aimed))
            return Viewmodel + Adjust;

        const auto Ratio = std::tan(Aimed * HalfDegreeInRadians) / std::tan(World * HalfDegreeInRadians);
        const auto Result = std::atan(std::tan(Viewmodel * HalfDegreeInRadians) * Ratio) * DoubleRadianInDegrees;

        return std::isfinite(Result) ? std::clamp(Result, MinimumFOV, MaximumFOV) : Viewmodel + Adjust;
    }

    struct ViewmodelFOV
    {
        static float Thunk(RE::PlayerCamera* Camera)
        {
            const auto Chained = Original(Camera);

            if (!Camera || !Camera->adjustFOV || Camera->fovAdjustCurrent == 0.0f || !Settings::ViewmodelZoomMatchesWorld())
                return Chained;

            return Matched(Chained - Camera->fovAdjustCurrent, Camera->worldFOV, Camera->fovAdjustCurrent);
        }

        inline static REL::Relocation<decltype(Thunk)> Original;
    };

    [[nodiscard]] std::optional<std::uintptr_t> FindCall(std::uintptr_t Begin, std::uintptr_t Target)
    {
        std::optional<std::uintptr_t> Found;

        for (std::size_t i = 0; i + CallInstructionSize <= ScanSize; ++i)
        {
            const auto At = Begin + i;

            if (*reinterpret_cast<const std::uint8_t*>(At) != CallOpcode)
                continue;

            const auto Displacement = *reinterpret_cast<const std::int32_t*>(At + 1);

            if (static_cast<std::uintptr_t>(static_cast<std::intptr_t>(At + CallInstructionSize) + Displacement) != Target)
                continue;

            if (Found)
                return std::nullopt;

            Found = At;
        }

        return Found;
    }
}

namespace ViewmodelZoom
{
    void Install()
    {
        const auto Caller = REL::Relocation<std::uintptr_t>{ PreRenderID }.address();
        const auto Target = REL::Relocation<std::uintptr_t>{ ViewmodelFOVID }.address();
        const auto Site = FindCall(Caller, Target);

        if (!Site)
        {
            REX::WARN("The viewmodel field of view call was not found in {:X} (another mod may have it). Viewmodel zoom matching the world disabled.", Caller);
            return;
        }

        ViewmodelFOV::Original = REL::GetTrampoline().write_call<5>(*Site, ViewmodelFOV::Thunk);
        REX::INFO("Viewmodel zoom installed at {:X} (chaining to {:X})", *Site, ViewmodelFOV::Original.address());
    }
}
