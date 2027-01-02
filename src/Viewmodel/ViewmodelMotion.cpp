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

#include "ViewmodelMotion.h"
#include "Core/HavokPose.h"

namespace
{
    using namespace ViewmodelMath;

    constexpr std::size_t COM = 1;
    constexpr std::size_t Camera = 78;

    constexpr float  StillMotion = 0.0005f;
    constexpr Vector Pivot{ 6.0f, 14.0f, -8.0f };

    struct Limit
    {
        float Offset;
        float Degrees;
    };

    constexpr std::array<Limit, static_cast<std::size_t>(ViewmodelMotion::Layer::Count)> Limits{ { { 9.0f, 24.0f }, { 60.0f, 150.0f }, { 10.0f, 25.0f } } };

    std::array<Motion, static_cast<std::size_t>(ViewmodelMotion::Layer::Count)> Layers{};

    std::atomic<const void*> MovedCharacter{ nullptr };
    std::mutex               Lock;
    Transform                Moved;

    [[nodiscard]] Transform FromQs(const HavokPose::QsTransform& A)
    {
        return { { A.Translation[0], A.Translation[1], A.Translation[2] }, { A.Rotation[0], A.Rotation[1], A.Rotation[2], A.Rotation[3] } };
    }

    [[nodiscard]] bool Still(const Motion& One)
    {
        const auto Small = [](float Value) { return std::abs(Value) < StillMotion; };

        return std::ranges::all_of(One.Translation, Small) && std::ranges::all_of(One.Degrees, Small);
    }

    [[nodiscard]] bool Finite(const Motion& One)
    {
        const auto IsFinite = [](float Value) { return std::isfinite(Value); };

        return std::ranges::all_of(One.Translation, IsFinite) && std::ranges::all_of(One.Degrees, IsFinite);
    }
}

namespace ViewmodelMotion
{
    void Set(Layer Source, const Motion& One)
    {
        const auto Index = static_cast<std::size_t>(Source);
        Layers[Index] = { SoftLimit(One.Translation, Limits[Index].Offset), SoftLimit(One.Degrees, Limits[Index].Degrees) };
    }

    void Publish(RE::PlayerCharacter* Player)
    {
        Motion Total;

        for (const auto& One : Layers)
        {
            for (std::size_t i = 0; i < 3; ++i)
            {
                Total.Translation[i] += One.Translation[i];
                Total.Degrees[i] += One.Degrees[i];
            }
        }

        const bool FirstPerson = Player && !Player->Is3rdPersonVisible();
        const auto Character = !FirstPerson || Still(Total) || !Finite(Total) ? nullptr : HavokPose::ActiveCharacter(Player);

        if (Character)
        {
            const std::scoped_lock Guard{ Lock };
            Moved = AroundPivot(Total, Pivot);
        }

        MovedCharacter.store(Character, std::memory_order_relaxed);
    }

    void OnGenerate(const void* Character, void* Output)
    {
        if (Character != MovedCharacter.load(std::memory_order_relaxed))
            return;

        const auto Pose = HavokPose::Bones(Output);

        if (Pose.size() <= Camera)
            return;

        Transform Applied;

        {
            const std::scoped_lock Guard{ Lock };
            Applied = Moved;
        }

        const auto Result = MoveInView(FromQs(Pose[Camera]), Applied, FromQs(Pose[COM]));
        std::ranges::copy(Result.T, Pose[COM].Translation);
        std::ranges::copy(Result.Q, Pose[COM].Rotation);
    }

    void Reset()
    {
        Layers = {};
        MovedCharacter.store(nullptr, std::memory_order_relaxed);
    }
}
