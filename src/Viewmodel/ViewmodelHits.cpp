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

#include "ViewmodelHits.h"
#include "Config/WeaponConfig.h"
#include "Core/EquippedWeapon.h"
#include "Settings/Settings.h"
#include "Viewmodel/ViewmodelMotion.h"
#include "Viewmodel/ViewmodelSituation.h"

#include <numbers>
#include <random>

namespace
{
    using ViewmodelMath::Spring;

    constexpr float PushOffset = 1.5f;
    constexpr float YawDegrees = 2.5f;
    constexpr float PitchDegrees = 2.0f;
    constexpr float RollDegrees = 2.5f;
    constexpr float ShakeOffset = 0.25f;
    constexpr float ShakeDegrees = 0.6f;

    constexpr float QuickFrequency = 28.0f;
    constexpr float SmoothFrequency = 10.0f;
    constexpr float Damping = 0.45f;
    constexpr float StrongestPeak = 1.5f;
    constexpr float SideVariation = 0.25f;

    constexpr float ShakeSeconds = 0.18f;
    constexpr float StrongestShake = 1.5f;
    constexpr float FullTurn = 2.0f * std::numbers::pi_v<float>;

    constexpr float HeavyHealthShare = 0.25f;
    constexpr float UnknownHealth = 100.0f;
    constexpr float AmountSeconds = 0.08f;
    constexpr float MaximumDelta = 0.1f;

    constexpr std::size_t    MaximumPending = 16;
    constexpr std::ptrdiff_t ImpactVelocityOffset = 0x20;

    struct PlayerHit
    {
        float Damage{ 0.0f };
        float TravelX{ 0.0f };
        float TravelY{ 0.0f };
        bool  Blocked{ false };
        bool  Explosion{ false };
    };

    std::mutex             PendingLock;
    std::vector<PlayerHit> Pending;

    Spring Side;
    Spring Front;
    float  Shake{ 0.0f };
    float  ShakeClock{ 0.0f };
    float  Amount{ 0.0f };
    bool   Running{ false };

    std::minstd_rand Random{ std::random_device{}() };

    [[nodiscard]] bool Flat(const RE::NiPoint3& Way)
    {
        return Way.x * Way.x + Way.y * Way.y < 1.0f;
    }

    [[nodiscard]] RE::NiPoint3 TravelOf(const RE::TESHitEvent& Event, const RE::PlayerCharacter* Player, bool Explosion)
    {
        const auto& Here = Player->data.location;
        const auto  Source = Event.hitData.sourceRef.get();
        const auto  Aggressor = Event.hitData.aggressor.get();
        const auto& Velocity = *reinterpret_cast<const RE::NiPoint3*>(reinterpret_cast<std::uintptr_t>(std::addressof(Event.hitData.impactData)) + ImpactVelocityOffset);

        if ((Explosion || !Aggressor) && Source && Source.get() != Player)
        {
            if (const auto Away = Here - Source->data.location; !Flat(Away))
                return Away;
        }

        if (Aggressor && Aggressor.get() != Player)
        {
            if (const auto Away = Here - Aggressor->data.location; !Flat(Away))
                return Away;
        }

        if (!Flat(Velocity))
            return Velocity;

        return { -std::sin(Player->data.angle.z), -std::cos(Player->data.angle.z), 0.0f };
    }

    [[nodiscard]] bool Hits(const RE::TESHitEvent& Event, const RE::PlayerCharacter* Player)
    {
        return Event.target.get() == Player || (Event.usesHitData && Event.hitData.target.get().get() == Player);
    }

    void LogIgnored(const RE::HitData& Hit, std::string_view Reason)
    {
        if (Settings::VerboseLog())
            REX::INFO("Hit reaction: ignored a hit of {:.1f} damage, {}", Hit.healthDamage, Reason);
    }

    class HitSink : public RE::BSTEventSink<RE::TESHitEvent>
    {
    public:
        RE::BSEventNotifyControl ProcessEvent(const RE::TESHitEvent& Event, RE::BSTEventSource<RE::TESHitEvent>*) override
        {
            const auto Player = RE::PlayerCharacter::GetSingleton();

            if (!Player || !Settings::HitReaction() || !Hits(Event, Player))
                return RE::BSEventNotifyControl::kContinue;

            if (!Event.usesHitData)
            {
                LogIgnored(Event.hitData, "the event has no hit data");
                return RE::BSEventNotifyControl::kContinue;
            }

            const auto& Hit = Event.hitData;
            const bool  Explosion = Hit.flags.any(RE::HitData::Flag::kExplosion);
            const bool  Blocked = Hit.flags.any(RE::HitData::Flag::kBlocked) || Hit.percentBlocked > 0.0f;

            if (Hit.healthDamage <= 0.0f && !Blocked && Hit.aggressor.get().get() == Player)
            {
                LogIgnored(Hit, "the player's own with no damage");
                return RE::BSEventNotifyControl::kContinue;
            }

            const auto  Travel = TravelOf(Event, Player, Explosion);
            const float Length = std::sqrt(Travel.x * Travel.x + Travel.y * Travel.y);

            if (!std::isfinite(Length) || Length <= 0.0f || !std::isfinite(Hit.healthDamage))
            {
                LogIgnored(Hit, "no direction");
                return RE::BSEventNotifyControl::kContinue;
            }

            const std::scoped_lock Guard{ PendingLock };

            if (Pending.size() < MaximumPending)
                Pending.push_back({ (std::max)(Hit.healthDamage, 0.0f), Travel.x / Length, Travel.y / Length, Blocked, Explosion });

            return RE::BSEventNotifyControl::kContinue;
        }
    };

    HitSink Sink;

    [[nodiscard]] std::vector<PlayerHit> TakePending()
    {
        const std::scoped_lock Guard{ PendingLock };

        return std::exchange(Pending, {});
    }

    [[nodiscard]] std::optional<float> WeaponStrength(RE::PlayerCharacter* Player)
    {
        const auto Weapon = Core::GetEquippedWeapon(Player);

        return WeaponConfig::MatchHitReaction(Weapon ? Weapon->Base : nullptr, Weapon ? Weapon->Instance : nullptr);
    }

    [[nodiscard]] float HealthOf(RE::PlayerCharacter* Player)
    {
        const auto  Values = RE::ActorValue::GetSingleton();
        const float Health = Values && Values->health ? Player->GetPermanentActorValue(*Values->health) : 0.0f;

        return Health > 0.0f ? Health : UnknownHealth;
    }

    void React(RE::PlayerCharacter* Player, const PlayerHit& Hit, float Health, float Weapon, float Frequency)
    {
        const float Heavy = std::clamp(Hit.Damage / (Health * HeavyHealthShare), 0.0f, 1.0f);
        const bool  Armored = RE::PowerArmor::ActorInPowerArmor(*Player);
        const float Strength = std::lerp(Settings::HitReactionWeakest(), 1.0f, Heavy) * Weapon * (Hit.Explosion ? Settings::HitReactionExplosions() : 1.0f) *
                               (Hit.Blocked ? Settings::HitReactionBlocking() : 1.0f) * (Armored ? Settings::HitReactionPowerArmor() : 1.0f);

        const float Sine = std::sin(Player->data.angle.z);
        const float Cosine = std::cos(Player->data.angle.z);
        const float Onward = Hit.TravelX * Sine + Hit.TravelY * Cosine;
        const float Rightward = Hit.TravelX * Cosine - Hit.TravelY * Sine + std::uniform_real_distribution{ -SideVariation, SideVariation }(Random);
        const float Kick = Strength * ViewmodelMath::KickForUnitPeak(Frequency, Damping);

        ViewmodelMath::AddKick(Side, Front, Rightward * Kick, Onward * Kick, StrongestPeak * ViewmodelMath::KickForUnitPeak(Frequency, Damping));

        if (Hit.Explosion)
            Shake = (std::min)(Shake + Strength, StrongestShake);

        if (Settings::VerboseLog())
            REX::INFO("Hit reaction: {:.1f} damage of {:.0f} health{}{}{}, pushed {:.2f} right and {:.2f} forward, strength {:.2f}", Hit.Damage, Health,
                Hit.Explosion ? ", explosion" : "", Hit.Blocked ? ", blocked" : "", Armored ? ", in Power Armor" : "", Rightward, Onward, Strength);
    }

    [[nodiscard]] float WantedAmount(RE::PlayerCharacter* Player)
    {
        using ViewmodelSituation::Situation;

        switch (ViewmodelSituation::Of(Player))
        {
            case Situation::Free:
                return 1.0f;
            case Situation::Aiming:
                return Settings::HitReactionAiming();
            case Situation::Sprinting:
                return Settings::HitReactionSprinting();
            case Situation::Reloading:
                return Settings::HitReactionReloading();
            case Situation::Inspecting:
                return Settings::HitReactionInspecting();
            case Situation::Hidden:
                return 0.0f;
        }

        return 0.0f;
    }

    [[nodiscard]] float Wave(float Frequency, float Phase)
    {
        return std::sin(ShakeClock * Frequency * FullTurn + Phase);
    }

    void Publish()
    {
        const float Push = Settings::HitReactionPush() * PushOffset * Amount;
        const float Turn = Settings::HitReactionRotation() * Amount;
        const float Roll = Settings::HitReactionTilt() * RollDegrees * Amount;
        const float Tremor = Shake * Settings::HitReactionShake() * Amount;

        ViewmodelMotion::Set(ViewmodelMotion::Layer::Hits,
            { { Side.Position * Push + Wave(13.0f, 0.0f) * Tremor * ShakeOffset, Front.Position * Push, Wave(17.0f, 1.0f) * Tremor * ShakeOffset },
                { -Front.Position * Turn * PitchDegrees + Wave(15.0f, 2.0f) * Tremor * ShakeDegrees, Side.Position * Roll + Wave(11.0f, 3.0f) * Tremor * ShakeDegrees,
                    -Side.Position * Turn * YawDegrees } });
    }
}

namespace ViewmodelHits
{
    void Install()
    {
        const auto Source = RE::TESHitEvent::GetEventSource();

        if (!Source)
        {
            REX::WARN("Hit reaction: the game has no hit event source. The weapon doesn't react to hits.");
            return;
        }

        Source->RegisterSink(std::addressof(Sink));
        REX::INFO("Hit reaction: listening to hits");
    }

    void Tick(RE::PlayerCharacter* Player, float Delta)
    {
        if (!Player || !Settings::HitReaction() || Player->Is3rdPersonVisible())
        {
            if (Running)
                Reset();

            return;
        }

        if (Delta <= 0.0f)
            return;

        if (!Running)
            (void)TakePending();

        Running = true;
        Delta = (std::min)(Delta, MaximumDelta);

        const float Frequency = std::lerp(QuickFrequency, SmoothFrequency, Settings::HitReactionSmoothness());

        if (const auto Hits = TakePending(); !Hits.empty())
        {
            if (const auto Weapon = WeaponStrength(Player))
            {
                const float Health = HealthOf(Player);

                for (const auto& Hit : Hits)
                    React(Player, Hit, Health, *Weapon, Frequency);
            }
            else if (Settings::VerboseLog())
            {
                REX::INFO("Hit reaction: the weapon is excluded");
            }
        }

        Side.Step(0.0f, Frequency, Damping, Delta);
        Front.Step(0.0f, Frequency, Damping, Delta);
        Shake *= std::exp(-Delta / ShakeSeconds);
        ShakeClock = Shake > 0.001f ? ShakeClock + Delta : 0.0f;
        Amount += (WantedAmount(Player) - Amount) * (1.0f - std::exp(-Delta / AmountSeconds));
        Publish();
    }

    void Reset()
    {
        (void)TakePending();
        Side = {};
        Front = {};
        Shake = 0.0f;
        ShakeClock = 0.0f;
        Amount = 0.0f;
        Running = false;
        ViewmodelMotion::Set(ViewmodelMotion::Layer::Hits, {});
    }
}
