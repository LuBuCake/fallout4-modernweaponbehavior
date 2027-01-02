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

#include <algorithm>
#include <array>
#include <cmath>

namespace ViewmodelMath
{
    using Vector = std::array<float, 3>;
    using Quaternion = std::array<float, 4>;

    struct Transform
    {
        Vector     T{};
        Quaternion Q{ 0.0f, 0.0f, 0.0f, 1.0f };
    };

    struct Motion
    {
        Vector Translation{};
        Vector Degrees{};
    };

    struct Spring
    {
        float Position{ 0.0f };
        float Velocity{ 0.0f };

        void Step(float Target, float Frequency, float Damping, float Delta)
        {
            const float Damped = Frequency * std::sqrt(1.0f - Damping * Damping);
            const float Decay = std::exp(-Damping * Frequency * Delta);
            const float Cosine = std::cos(Damped * Delta);
            const float Sine = std::sin(Damped * Delta);
            const float Offset = Position - Target;
            const float Drift = (Velocity + Damping * Frequency * Offset) / Damped;

            Position = Target + Decay * (Offset * Cosine + Drift * Sine);
            Velocity = Decay * (Velocity * Cosine - (Damping * Frequency * Velocity + Frequency * Frequency * Offset) / Damped * Sine);
        }
    };

    [[nodiscard]] inline Quaternion Multiply(const Quaternion& A, const Quaternion& B)
    {
        return { A[3] * B[0] + A[0] * B[3] + A[1] * B[2] - A[2] * B[1],
            A[3] * B[1] - A[0] * B[2] + A[1] * B[3] + A[2] * B[0],
            A[3] * B[2] + A[0] * B[1] - A[1] * B[0] + A[2] * B[3],
            A[3] * B[3] - A[0] * B[0] - A[1] * B[1] - A[2] * B[2] };
    }

    [[nodiscard]] inline Vector Rotate(const Quaternion& Q, const Vector& V)
    {
        const auto P = Multiply(Multiply(Q, { V[0], V[1], V[2], 0.0f }), { -Q[0], -Q[1], -Q[2], Q[3] });

        return { P[0], P[1], P[2] };
    }

    [[nodiscard]] inline Transform Compose(const Transform& A, const Transform& B)
    {
        const auto R = Rotate(A.Q, B.T);

        return { { A.T[0] + R[0], A.T[1] + R[1], A.T[2] + R[2] }, Multiply(A.Q, B.Q) };
    }

    [[nodiscard]] inline Transform Inverse(const Transform& A)
    {
        const Quaternion Q{ -A.Q[0], -A.Q[1], -A.Q[2], A.Q[3] };
        const auto       R = Rotate(Q, A.T);

        return { { -R[0], -R[1], -R[2] }, Q };
    }

    [[nodiscard]] inline Quaternion AboutAxis(std::size_t Axis, float Degrees)
    {
        constexpr float HalfRadians = 0.00872664626f;
        Quaternion      Q{ 0.0f, 0.0f, 0.0f, std::cos(Degrees * HalfRadians) };
        Q[Axis] = std::sin(Degrees * HalfRadians);

        return Q;
    }

    [[nodiscard]] inline Vector SoftLimit(const Vector& V, float Limit)
    {
        const float Length = std::sqrt(V[0] * V[0] + V[1] * V[1] + V[2] * V[2]);

        if (Length < 1e-6f)
            return V;

        const float Scale = Limit * std::tanh(Length / Limit) / Length;

        return { V[0] * Scale, V[1] * Scale, V[2] * Scale };
    }

    [[nodiscard]] inline float KickForUnitPeak(float Frequency, float Damping)
    {
        return Frequency * std::exp(Damping / std::sqrt(1.0f - Damping * Damping) * std::acos(Damping));
    }

    inline void AddKick(Spring& Side, Spring& Front, float SideKick, float FrontKick, float Strongest)
    {
        const float Speed = std::sqrt(Side.Velocity * Side.Velocity + Front.Velocity * Front.Velocity);
        const float Room = std::clamp(1.0f - Speed / Strongest, 0.0f, 1.0f);
        Side.Velocity += SideKick * Room;
        Front.Velocity += FrontKick * Room;

        const float After = std::sqrt(Side.Velocity * Side.Velocity + Front.Velocity * Front.Velocity);

        if (After <= Strongest)
            return;

        Side.Velocity *= Strongest / After;
        Front.Velocity *= Strongest / After;
    }

    [[nodiscard]] inline Motion NearWall(float Overlap, float PullBack, float AlreadyBack, const Vector& Tilt)
    {
        constexpr float TiltRange = 20.0f;
        const float     Closeness = std::tanh(Overlap / TiltRange);
        const float     Pulled = PullBack > 0.0f ? PullBack * (std::max)(std::tanh(Overlap / PullBack), AlreadyBack) : 0.0f;
        const float     Tilted = Closeness * Closeness;

        return { { 0.0f, -Pulled, 0.0f }, { Tilt[0] * Tilted, Tilt[1] * Tilted, Tilt[2] * Tilted } };
    }

    [[nodiscard]] inline Transform AroundPivot(const Motion& Moved, const Vector& Pivot)
    {
        const auto Turn = Multiply(Multiply(AboutAxis(2, Moved.Degrees[2]), AboutAxis(0, Moved.Degrees[0])), AboutAxis(1, Moved.Degrees[1]));
        const Transform ToPivot{ { Pivot[0] + Moved.Translation[0], Pivot[1] + Moved.Translation[1], Pivot[2] + Moved.Translation[2] }, Turn };

        return Compose(ToPivot, Transform{ { -Pivot[0], -Pivot[1], -Pivot[2] } });
    }

    [[nodiscard]] inline Transform MoveInView(const Transform& Camera, const Transform& Moved, const Transform& Bone)
    {
        constexpr float      HalfSquareRoot = 0.70710678f;
        constexpr Quaternion ViewToCamera{ -HalfSquareRoot, 0.0f, 0.0f, HalfSquareRoot };
        const auto           View = Compose(Camera, Transform{ {}, ViewToCamera });

        return Compose(Compose(Compose(View, Moved), Inverse(View)), Bone);
    }
}
