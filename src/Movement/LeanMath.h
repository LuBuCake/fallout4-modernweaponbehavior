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

#include "Viewmodel/ViewmodelMath.h"

#include <span>

namespace LeanMath
{
    using ViewmodelMath::Compose;
    using ViewmodelMath::Inverse;
    using ViewmodelMath::Multiply;
    using ViewmodelMath::Quaternion;
    using ViewmodelMath::Rotate;
    using ViewmodelMath::Transform;
    using ViewmodelMath::Vector;

    enum Bone : std::size_t
    {
        Root = 0,
        COM = 1,
        Pelvis = 2,
        LeftThigh = 3,
        RightThigh = 6,
        Spine1 = 9,
        Spine2 = 10,
        Chest = 11,
        Neck = 12,

        BodyCount = 13
    };

    struct Body
    {
        float Shift{ 0.0f };
        float Bend{ 0.0f };
        float Pitch{ 0.0f };
    };

    [[nodiscard]] inline float Dot(const Vector& A, const Vector& B)
    {
        return A[0] * B[0] + A[1] * B[1] + A[2] * B[2];
    }

    [[nodiscard]] inline Vector Cross(const Vector& A, const Vector& B)
    {
        return { A[1] * B[2] - A[2] * B[1], A[2] * B[0] - A[0] * B[2], A[0] * B[1] - A[1] * B[0] };
    }

    [[nodiscard]] inline Vector Add(const Vector& A, const Vector& B)
    {
        return { A[0] + B[0], A[1] + B[1], A[2] + B[2] };
    }

    [[nodiscard]] inline Vector Subtract(const Vector& A, const Vector& B)
    {
        return { A[0] - B[0], A[1] - B[1], A[2] - B[2] };
    }

    [[nodiscard]] inline float Length(const Vector& A)
    {
        return std::sqrt(Dot(A, A));
    }

    [[nodiscard]] inline Quaternion Conjugate(const Quaternion& Q)
    {
        return { -Q[0], -Q[1], -Q[2], Q[3] };
    }

    [[nodiscard]] inline Quaternion About(const Vector& Axis, float Radians)
    {
        const float Sine = std::sin(Radians * 0.5f);

        return { Axis[0] * Sine, Axis[1] * Sine, Axis[2] * Sine, std::cos(Radians * 0.5f) };
    }

    [[nodiscard]] inline Quaternion Between(const Vector& From, const Vector& To)
    {
        const auto  Axis = Cross(From, To);
        const float Scalar = Length(From) * Length(To) + Dot(From, To);
        const float Norm = std::sqrt(Dot(Axis, Axis) + Scalar * Scalar);

        if (Norm < 1e-6f)
            return { 0.0f, 0.0f, 0.0f, 1.0f };

        return { Axis[0] / Norm, Axis[1] / Norm, Axis[2] / Norm, Scalar / Norm };
    }

    struct Leg
    {
        Transform Thigh;
        Transform Calf;
        Transform Foot;
        float     Upper{ 0.0f };
        float     Lower{ 0.0f };
        float     Reach{ 0.0f };
    };

    [[nodiscard]] inline Leg Measure(const std::array<Transform, BodyCount>& Pose, const Transform& PelvisModel, std::size_t First)
    {
        Leg Made;
        Made.Thigh = Compose(PelvisModel, Pose[First]);
        Made.Calf = Compose(Made.Thigh, Pose[First + 1]);
        Made.Foot = Compose(Made.Calf, Pose[First + 2]);
        Made.Upper = Length(Subtract(Made.Calf.T, Made.Thigh.T));
        Made.Lower = Length(Subtract(Made.Foot.T, Made.Calf.T));
        Made.Reach = Length(Subtract(Made.Foot.T, Made.Thigh.T));

        return Made;
    }

    [[nodiscard]] inline float NeededDrop(const Leg& Side, float Shift)
    {
        constexpr float Straightest = 0.995f;
        const auto      Way = Subtract(Side.Foot.T, Side.Thigh.T);
        const float     Across = (Way[0] - Shift) * (Way[0] - Shift) + Way[1] * Way[1];
        const float     Longest = (std::max)(Side.Reach, (Side.Upper + Side.Lower) * Straightest);
        const float     Height = std::sqrt((std::max)(Longest * Longest - Across, 0.0f));

        return (std::max)(-Way[2] - Height, 0.0f);
    }

    inline void PlantFoot(std::array<Transform, BodyCount>& Pose, std::size_t First, const Transform& PelvisModel, const Leg& Side, const Vector& Moved)
    {
        if (Side.Upper < 1.0f || Side.Lower < 1.0f)
            return;

        const auto BendFor = [&](float Reach)
        {
            return std::acos(std::clamp((Reach * Reach - Side.Upper * Side.Upper - Side.Lower * Side.Lower) / (2.0f * Side.Upper * Side.Lower), -1.0f, 1.0f));
        };

        const auto  Hip = Add(Side.Thigh.T, Moved);
        const auto  Wanted = Subtract(Side.Foot.T, Hip);
        const auto  Upper = Subtract(Side.Calf.T, Side.Thigh.T);
        const auto  Lower = Subtract(Side.Foot.T, Side.Calf.T);
        auto        Hinge = Cross(Upper, Lower);
        const float HingeLength = Length(Hinge);

        if (HingeLength > Side.Upper * Side.Lower * 0.02f)
            Hinge = { Hinge[0] / HingeLength, Hinge[1] / HingeLength, Hinge[2] / HingeLength };
        else
            Hinge = { -1.0f, 0.0f, 0.0f };

        const auto KneeTurn = About(Hinge, BendFor(Length(Wanted)) - BendFor(Side.Reach));
        const auto ThighTurn = Between(Add(Upper, Rotate(KneeTurn, Lower)), Wanted);
        const auto Thigh = Multiply(ThighTurn, Side.Thigh.Q);
        const auto Calf = Multiply(Multiply(ThighTurn, KneeTurn), Side.Calf.Q);

        Pose[First].Q = Multiply(Conjugate(PelvisModel.Q), Thigh);
        Pose[First + 1].Q = Multiply(Conjugate(Thigh), Calf);
        Pose[First + 2].Q = Multiply(Conjugate(Calf), Side.Foot.Q);
    }

    inline void LeanBody(std::array<Transform, BodyCount>& Pose, const Body& Lean)
    {
        constexpr float Radians = 0.0174532925f;
        constexpr float Spine1Share = 0.4f;
        constexpr float Spine2Share = 0.3f;
        constexpr float ChestShare = 0.3f;
        constexpr float NeckShare = -0.4f;

        const auto RootModel = Pose[Root];
        auto       COMModel = Compose(RootModel, Pose[COM]);
        const auto PelvisModel = Compose(COMModel, Pose[Pelvis]);
        const auto Left = Measure(Pose, PelvisModel, LeftThigh);
        const auto Right = Measure(Pose, PelvisModel, RightThigh);
        const auto Spine1Model = Compose(COMModel, Pose[Spine1]);
        const auto Spine2Model = Compose(Spine1Model, Pose[Spine2]);
        const auto ChestModel = Compose(Spine2Model, Pose[Chest]);

        const Vector Moved{ Lean.Shift, 0.0f, -(std::max)(NeededDrop(Left, Lean.Shift), NeededDrop(Right, Lean.Shift)) };
        const Vector Axis{ 0.0f, std::cos(Lean.Pitch), -std::sin(Lean.Pitch) };

        const auto Turn = [&](std::size_t Index, const Transform& Parent, float Share)
        {
            const auto Turned = Multiply(About(Axis, Lean.Bend * Share * Radians), Multiply(Parent.Q, Pose[Index].Q));
            Pose[Index].Q = Multiply(Conjugate(Parent.Q), Turned);
        };

        Turn(Spine1, COMModel, Spine1Share);
        Turn(Spine2, Spine1Model, Spine2Share);
        Turn(Chest, Spine2Model, ChestShare);
        Turn(Neck, ChestModel, NeckShare);
        PlantFoot(Pose, LeftThigh, PelvisModel, Left, Moved);
        PlantFoot(Pose, RightThigh, PelvisModel, Right, Moved);

        COMModel.T = Add(COMModel.T, Moved);
        Pose[COM] = Compose(Inverse(RootModel), COMModel);
    }

    [[nodiscard]] inline Transform LeanView(const Transform& Camera, float Side, float Degrees)
    {
        return Compose(ViewmodelMath::MoveInView(Camera, Transform{ { Side, 0.0f, 0.0f }, ViewmodelMath::AboutAxis(1, Degrees) }, Camera), Inverse(Camera));
    }
}
