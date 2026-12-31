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

#include "ViewmodelInertia.h"
#include "Config/WeaponConfig.h"
#include "Core/EquippedWeapon.h"
#include "Settings/Settings.h"
#include "Viewmodel/ViewmodelMotion.h"
#include "Viewmodel/ViewmodelSituation.h"

#include <numbers>

namespace
{
    using ViewmodelMath::Spring;

    constexpr float HavokScale = 0.0142875f;
    constexpr float FullTurn = 2.0f * std::numbers::pi_v<float>;

    constexpr float TurnRateScale = 4.0f;
    constexpr float MoveSpeedScale = 350.0f;
    constexpr float FallSpeedScale = 400.0f;
    constexpr float FallSpeedIgnored = 100.0f;
    constexpr float MaximumSpeed = 4000.0f;

    constexpr float YawDegrees = 4.0f;
    constexpr float YawOffset = 1.2f;
    constexpr float YawRollDegrees = 2.5f;
    constexpr float PitchDegrees = 3.0f;
    constexpr float PitchOffset = 0.8f;
    constexpr float StrafeOffset = 1.0f;
    constexpr float StrafeRollDegrees = 3.0f;
    constexpr float ForwardOffset = 0.9f;
    constexpr float ForwardDrop = 0.3f;
    constexpr float FallOffset = 1.2f;
    constexpr float FallDegrees = 1.5f;

    constexpr float LandingFallSpeed = 250.0f;
    constexpr float LandedSpeed = 50.0f;
    constexpr float HardLandingSpeed = 700.0f;
    constexpr float LandingKick = 20.0f;
    constexpr float LandingKickDegrees = 40.0f;

    constexpr float QuickFrequency = 16.0f;
    constexpr float SmoothFrequency = 6.0f;
    constexpr float Damping = 0.55f;
    constexpr float WeightOnAmount = 0.5f;
    constexpr float WeightOnFrequency = -0.35f;

    constexpr float LeadAmount = 0.6f;

    constexpr float AmountSeconds = 0.08f;
    constexpr float MaximumDelta = 0.1f;

    enum Channel : std::size_t
    {
        TurnYaw,
        TurnPitch,
        Strafe,
        Forward,
        Fall,

        ChannelCount
    };

    enum Strength : std::size_t
    {
        Turning,
        TurningTilt,
        Movement,
        MovementTilt,
        Falling,

        StrengthCount
    };

    std::array<Spring, ChannelCount> Springs{};
    std::array<float, StrengthCount> Strengths{};
    Spring LandingOffset;
    Spring LandingPitch;

    bool  HaveAngles{ false };
    float LastYaw{ 0.0f };
    float LastPitch{ 0.0f };
    float FallSpeed{ 0.0f };
    float Amount{ 0.0f };
    bool  Running{ false };

    bool                             SeenWeapon{ false };
    RE::TESObjectWEAP*               LastBase{ nullptr };
    RE::TESObjectWEAP::InstanceData* LastInstance{ nullptr };
    std::uint32_t                    LastGeneration{ 0 };

    std::optional<WeaponConfig::ViewmodelInertiaRule> Rule;

    [[nodiscard]] float Wrap(float Angle)
    {
        return std::remainder(Angle, FullTurn);
    }

    [[nodiscard]] float Lag(float Value)
    {
        return Value > 0.0f ? -Value * LeadAmount : -Value;
    }

    [[nodiscard]] float ChosenLag(float Value)
    {
        return Lag(Rule && Rule->Lead ? std::copysign(Value, *Rule->Lead ? 1.0f : -1.0f) : Value);
    }

    [[nodiscard]] std::array<float, StrengthCount> WantedStrengths()
    {
        return { ChosenLag(Settings::ViewmodelInertiaTurning()), Settings::ViewmodelInertiaTurningTilt(), ChosenLag(Settings::ViewmodelInertiaMovement()),
            Settings::ViewmodelInertiaMovementTilt(), Lag(Settings::ViewmodelInertiaFalling()) };
    }

    void UpdateWeapon(RE::PlayerCharacter* Player)
    {
        std::optional<Core::EquippedWeapon> Weapon;

        if (!Core::TryGetEquippedWeapon(Player, Weapon))
            return;

        const auto Base = Weapon ? Weapon->Base : nullptr;
        const auto Instance = Weapon ? Weapon->Instance : nullptr;

        if (SeenWeapon && Base == LastBase && Instance == LastInstance && LastGeneration == WeaponConfig::Generation())
            return;

        SeenWeapon = true;
        LastBase = Base;
        LastInstance = Instance;
        LastGeneration = WeaponConfig::Generation();
        Rule = WeaponConfig::MatchViewmodelInertia(Base, Instance);

        if (Settings::VerboseLog())
            REX::INFO("Viewmodel inertia: {:08X} {}", Base ? Base->GetFormID() : 0u, Rule ? std::format("weighs {:.2f}{}", Rule->Weight, !Rule->Lead ? "" : *Rule->Lead ? ", leads" : ", lags") : "is excluded"s);
    }

    [[nodiscard]] RE::NiPoint3 VelocityOf(const RE::PlayerCharacter* Player)
    {
        const auto Process = Player->currentProcess;
        const auto Controller = Process && Process->middleHigh ? Process->middleHigh->charController.get() : nullptr;

        if (!Controller)
            return {};

        RE::hkVector4f Velocity;
        Controller->GetLinearVelocityImpl(Velocity);
        const RE::NiPoint3 Units{ Velocity.x / HavokScale, Velocity.y / HavokScale, Velocity.z / HavokScale };
        const float        Speed = std::sqrt(Units.x * Units.x + Units.y * Units.y + Units.z * Units.z);

        return std::isfinite(Speed) && Speed < MaximumSpeed ? Units : RE::NiPoint3{};
    }

    [[nodiscard]] float WantedAmount(RE::PlayerCharacter* Player)
    {
        using ViewmodelSituation::Situation;

        if (!Rule)
            return 0.0f;

        switch (ViewmodelSituation::Of(Player))
        {
            case Situation::Free:
                return 1.0f;
            case Situation::Aiming:
                return Settings::ViewmodelInertiaAiming();
            case Situation::Sprinting:
                return Settings::ViewmodelInertiaSprinting();
            case Situation::Reloading:
                return Settings::ViewmodelInertiaReloading();
            case Situation::Inspecting:
                return Settings::ViewmodelInertiaInspecting();
            case Situation::Hidden:
                return 0.0f;
        }

        return 0.0f;
    }

    void Land(float VerticalSpeed)
    {
        FallSpeed = (std::max)(FallSpeed, -VerticalSpeed);

        if (std::abs(VerticalSpeed) > LandedSpeed)
            return;

        if (FallSpeed > LandingFallSpeed)
        {
            const float Strength = (std::min)(FallSpeed / HardLandingSpeed, 1.0f);
            LandingOffset.Velocity -= LandingKick * Strength;
            LandingPitch.Velocity -= LandingKickDegrees * Strength;

            if (Settings::VerboseLog())
                REX::INFO("Viewmodel inertia: landed at {:.0f} units/s", FallSpeed);
        }

        FallSpeed = 0.0f;
    }

    [[nodiscard]] float BeyondIgnored(float VerticalSpeed)
    {
        return std::copysign((std::max)(std::abs(VerticalSpeed) - FallSpeedIgnored, 0.0f), VerticalSpeed);
    }

    void Publish(float Scale)
    {
        const float Yaw = Springs[TurnYaw].Position * Scale;
        const float Pitch = Springs[TurnPitch].Position * Scale * Strengths[Turning];
        const float Side = Springs[Strafe].Position * Scale;
        const float Ahead = Springs[Forward].Position * Scale;
        const float Drop = Scale * Strengths[Falling];
        const float Vertical = Springs[Fall].Position * Drop;
        const float WalkDrop = std::abs(Ahead) * (std::max)(Strengths[Movement], 0.0f);

        ViewmodelMotion::Set(ViewmodelMotion::Layer::Inertia,
            { { -Yaw * Strengths[Turning] * YawOffset - Side * Strengths[Movement] * StrafeOffset, -Ahead * Strengths[Movement] * ForwardOffset,
                  Pitch * PitchOffset - WalkDrop * ForwardDrop - Vertical * FallOffset + LandingOffset.Position * Drop },
                { Pitch * PitchDegrees - Vertical * FallDegrees + LandingPitch.Position * Drop,
                    Yaw * Strengths[TurningTilt] * YawRollDegrees + Side * Strengths[MovementTilt] * StrafeRollDegrees, Yaw * Strengths[Turning] * YawDegrees } });
    }
}

namespace ViewmodelInertia
{
    void Tick(RE::PlayerCharacter* Player, float Delta)
    {
        if (!Player || !Settings::ViewmodelInertia() || Player->Is3rdPersonVisible())
        {
            if (Running)
                Reset();

            return;
        }

        if (Delta <= 0.0f)
            return;

        Running = true;
        Delta = (std::min)(Delta, MaximumDelta);
        UpdateWeapon(Player);

        const float Yaw = Player->data.angle.z;
        const float Pitch = Player->data.angle.x;
        const float YawRate = HaveAngles ? Wrap(Yaw - LastYaw) / Delta : 0.0f;
        const float PitchRate = HaveAngles ? Wrap(Pitch - LastPitch) / Delta : 0.0f;
        HaveAngles = true;
        LastYaw = Yaw;
        LastPitch = Pitch;

        const auto  Velocity = VelocityOf(Player);
        const float Sine = std::sin(Yaw);
        const float Cosine = std::cos(Yaw);
        const float Rightward = Velocity.x * Cosine - Velocity.y * Sine;
        const float Onward = Velocity.x * Sine + Velocity.y * Cosine;
        Land(Velocity.z);

        const std::array<float, ChannelCount> Targets{ std::tanh(YawRate / TurnRateScale), std::tanh(PitchRate / TurnRateScale),
            std::tanh(Rightward / MoveSpeedScale), std::tanh(Onward / MoveSpeedScale), std::tanh(BeyondIgnored(Velocity.z) / FallSpeedScale) };

        const float Heaviness = Rule ? Rule->Weight : 1.0f;
        const float Frequency = std::lerp(QuickFrequency, SmoothFrequency, Settings::ViewmodelInertiaSmoothness()) * std::pow(Heaviness, WeightOnFrequency);

        for (std::size_t i = 0; i < ChannelCount; ++i)
            Springs[i].Step(Targets[i], Frequency, Damping, Delta);

        LandingOffset.Step(0.0f, Frequency, Damping, Delta);
        LandingPitch.Step(0.0f, Frequency, Damping, Delta);

        const float Blend = 1.0f - std::exp(-Delta / AmountSeconds);
        Amount += (WantedAmount(Player) - Amount) * Blend;
        const auto Wanted = WantedStrengths();

        for (std::size_t i = 0; i < StrengthCount; ++i)
            Strengths[i] += (Wanted[i] - Strengths[i]) * Blend;

        Publish(Amount * std::pow(Heaviness, WeightOnAmount));
    }

    void Reset()
    {
        Springs = {};
        Strengths = {};
        LandingOffset = {};
        LandingPitch = {};
        HaveAngles = false;
        FallSpeed = 0.0f;
        Amount = 0.0f;
        Running = false;
        SeenWeapon = false;
        LastBase = nullptr;
        LastInstance = nullptr;
        Rule.reset();
        ViewmodelMotion::Set(ViewmodelMotion::Layer::Inertia, {});
    }
}
