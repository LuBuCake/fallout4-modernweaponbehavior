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

#include "LeanPose.h"
#include "Core/HavokPose.h"

namespace
{
    using LeanMath::Transform;

    constexpr std::size_t CameraBone = 78;

    constexpr std::array<std::size_t, 3> HeldBones{ LeanMath::COM, 80, 81 };

    std::atomic<const void*> LeaningCharacter{ nullptr };
    std::mutex               Lock;
    bool                     ThirdPerson{ false };
    LeanPose::View           FirstPersonView;
    LeanMath::Body           ThirdPersonBody;

    [[nodiscard]] Transform FromQs(const HavokPose::QsTransform& A)
    {
        return { { A.Translation[0], A.Translation[1], A.Translation[2] }, { A.Rotation[0], A.Rotation[1], A.Rotation[2], A.Rotation[3] } };
    }

    void Write(HavokPose::QsTransform& Target, const Transform& Source)
    {
        std::ranges::copy(Source.T, Target.Translation);
        std::ranges::copy(Source.Q, Target.Rotation);
    }
}

namespace LeanPose
{
    void ShowFirstPerson(RE::PlayerCharacter* Player, const View& Wanted)
    {
        {
            const std::scoped_lock Guard{ Lock };
            ThirdPerson = false;
            FirstPersonView = Wanted;
        }

        LeaningCharacter.store(HavokPose::ActiveCharacter(Player), std::memory_order_relaxed);
    }

    void ShowThirdPerson(RE::PlayerCharacter* Player, const LeanMath::Body& Wanted)
    {
        {
            const std::scoped_lock Guard{ Lock };
            ThirdPerson = true;
            ThirdPersonBody = Wanted;
        }

        LeaningCharacter.store(HavokPose::ActiveCharacter(Player), std::memory_order_relaxed);
    }

    void Hide()
    {
        LeaningCharacter.store(nullptr, std::memory_order_relaxed);
    }

    void OnGenerate(const void* Character, void* Output)
    {
        if (Character != LeaningCharacter.load(std::memory_order_relaxed))
            return;

        const auto Pose = HavokPose::Bones(Output);

        if (Pose.size() <= HeldBones.back())
            return;

        bool           Body = false;
        View           Seen;
        LeanMath::Body Bent;

        {
            const std::scoped_lock Guard{ Lock };
            Body = ThirdPerson;
            Seen = FirstPersonView;
            Bent = ThirdPersonBody;
        }

        if (!Body)
        {
            const auto Moved = LeanMath::LeanView(FromQs(Pose[CameraBone]), Seen.Side, Seen.Degrees);

            for (const auto Index : HeldBones)
                Write(Pose[Index], LeanMath::Compose(Moved, FromQs(Pose[Index])));

            Write(Pose[CameraBone], LeanMath::Compose(Moved, FromQs(Pose[CameraBone])));
            return;
        }

        std::array<Transform, LeanMath::BodyCount> Bones;

        for (std::size_t i = 0; i < Bones.size(); ++i)
            Bones[i] = FromQs(Pose[i]);

        LeanMath::LeanBody(Bones, Bent);

        for (std::size_t i = LeanMath::COM; i < Bones.size(); ++i)
            Write(Pose[i], Bones[i]);
    }
}
