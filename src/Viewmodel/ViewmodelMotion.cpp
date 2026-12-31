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

namespace
{
    using namespace ViewmodelMath;

    constexpr std::ptrdiff_t GraphCharacter = 0x1C8;
    constexpr std::ptrdiff_t TracksCount = 0x04;
    constexpr std::ptrdiff_t PoseHeader = 0x30;
    constexpr std::ptrdiff_t HeaderNumData = 0x02;
    constexpr std::ptrdiff_t HeaderDataOffset = 0x04;
    constexpr std::ptrdiff_t HeaderOnFraction = 0x08;
    constexpr std::ptrdiff_t HeaderFlags = 0x0C;
    constexpr std::uint8_t   HeaderFlagNotPose = 0x10;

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

    struct alignas(16) QsTransform
    {
        float Translation[4];
        float Rotation[4];
        float Scale[4];
    };
    static_assert(sizeof(QsTransform) == 0x30);

    std::array<Motion, static_cast<std::size_t>(ViewmodelMotion::Layer::Count)> Layers{};

    std::atomic<const void*> MovedCharacter{ nullptr };
    std::mutex               Lock;
    Transform                Moved;

    template <class T>
    [[nodiscard]] T Read(const void* Base, std::ptrdiff_t Offset)
    {
        return *reinterpret_cast<const T*>(reinterpret_cast<std::uintptr_t>(Base) + Offset);
    }

    [[nodiscard]] Transform FromQs(const QsTransform& A)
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

    [[nodiscard]] const void* FirstPersonCharacter(RE::PlayerCharacter* Player)
    {
        RE::BSTSmartPointer<RE::BSAnimationGraphManager> Manager;

        if (!Player || Player->Is3rdPersonVisible() || !Player->GetAnimationGraphManagerImpl(Manager) || !Manager ||
            Manager->activeGraph >= Manager->graph.size())
            return nullptr;

        const auto Graph = Manager->graph[Manager->activeGraph].get();

        return Graph ? reinterpret_cast<const std::byte*>(Graph) + GraphCharacter : nullptr;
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

        const auto Character = Still(Total) || !Finite(Total) ? nullptr : FirstPersonCharacter(Player);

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

        const auto Tracks = Read<std::byte*>(Output, 0);

        if (!Tracks || Read<std::int32_t>(Tracks, TracksCount) < 3)
            return;

        const auto Header = Tracks + PoseHeader;

        if (Read<float>(Header, HeaderOnFraction) <= 0.0f || (Read<std::uint8_t>(Header, HeaderFlags) & HeaderFlagNotPose) != 0 ||
            Read<std::int16_t>(Header, HeaderNumData) <= static_cast<std::int16_t>(Camera))
            return;

        const auto Pose = reinterpret_cast<QsTransform*>(Tracks + Read<std::int16_t>(Header, HeaderDataOffset));
        Transform  Applied;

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
