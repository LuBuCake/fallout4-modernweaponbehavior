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

#include "FusionCharge.h"
#include "Core/GunState.h"
#include "Settings/Settings.h"

extern "C" __declspec(dllimport) unsigned long long __stdcall GetTickCount64();

namespace
{
    constexpr float         MillisecondsToSeconds = 0.001f;
    constexpr std::uint64_t FireClipTimeoutMilliseconds = 3000;

    constexpr std::array SightedCancelEvents{ "attackReleaseCharge"sv, "rifleSightedStart"sv };
    constexpr std::array ReadyCancelEvents{ "attackInterrupt"sv, "rifleSightedEnd"sv };
    constexpr std::array SwallowedEvents{ "attackReleaseChargingHold"sv, "attackRelease"sv };

    struct FireClip
    {
        const void*   Source{ nullptr };
        std::uint64_t EnteredAt{ 0 };
        bool          Playing{ false };
        bool          ChargeWindow{ false };
    };

    std::mutex              ClipLock;
    std::array<FireClip, 2> Clips{};

    std::atomic<bool> ChargeAccepted{ false };
    std::atomic<bool> SwallowRelease{ false };
    std::atomic<bool> PressDeferred{ false };
    bool              AutoFired{ false };
    bool              Restarting{ false };
    bool              QueuedByUs{ false };

    [[nodiscard]] bool TagIs(const RE::BSFixedString& Tag, std::string_view Name)
    {
        const std::string_view Text{ Tag.c_str() ? Tag.c_str() : "" };

        return Text.size() == Name.size() && _strnicmp(Text.data(), Name.data(), Text.size()) == 0;
    }

    [[nodiscard]] bool BeforeChargeWindow()
    {
        const auto             Now = GetTickCount64();
        const std::scoped_lock Guard{ ClipLock };

        return std::ranges::any_of(Clips, [&](const FireClip& Clip) {
            return Clip.Playing && !Clip.ChargeWindow && Now - Clip.EnteredAt < FireClipTimeoutMilliseconds;
        });
    }

    void DropOwnQueue(RE::AttackBlockHandler& Handler)
    {
        if (!std::exchange(QueuedByUs, false) || !Handler.rightAttackQueued)
            return;

        Handler.rightAttackQueued = false;

        if (Settings::VerboseLog())
            REX::INFO("Fusion charge: trigger released before the weapon took the next charge, queued attack dropped");
    }

    [[nodiscard]] bool Charging(const RE::AttackBlockHandler& Handler)
    {
        return ChargeAccepted.load() && Handler.rightAttackLastHeldSeconds < 0.0f;
    }

    [[nodiscard]] float ChargeSeconds(const RE::AttackBlockHandler& Handler)
    {
        return static_cast<float>(GetTickCount64() - Handler.rightAttackTimestamp) * MillisecondsToSeconds;
    }

    void Retarget(RE::ButtonEvent& Copy, const RE::ButtonEvent& From, float Value, float Held)
    {
        *reinterpret_cast<std::uintptr_t*>(std::addressof(Copy)) = *reinterpret_cast<const std::uintptr_t*>(std::addressof(From));
        Copy.value = Value;
        Copy.heldDownSecs = Held;
    }

    void ForwardHeldWithoutCharge(RE::AttackBlockHandler& Handler, const RE::ButtonEvent& Event, Hooks::AttackButtonFunction Forward)
    {
        Forward(&Handler, &Event);
        Handler.rightAttackHeldSeconds = 0.0f;
    }

    void ForwardSwallowed(RE::AttackBlockHandler& Handler, const RE::ButtonEvent& Event, Hooks::AttackButtonFunction Forward)
    {
        SwallowRelease = true;
        Forward(&Handler, &Event);
        SwallowRelease = false;
    }

    [[nodiscard]] std::optional<std::string_view> SendCancel(RE::PlayerCharacter* Player)
    {
        const auto State = Core::GetGunState(Player);
        const bool Sighted = State == RE::GUN_STATE::kSighted || State == RE::GUN_STATE::kFireSighted;

        for (const auto Name : Sighted ? SightedCancelEvents : ReadyCancelEvents)
        {
            if (Player->NotifyAnimationGraphImpl(RE::BSFixedString{ Name }))
                return Name;
        }

        return std::nullopt;
    }

    void Cancel(RE::PlayerCharacter* Player, float Share)
    {
        if (!Player)
            return;

        if (const auto Name = SendCancel(Player))
        {
            if (Settings::VerboseLog())
                REX::INFO("Fusion charge: released at {:.0f}%, charge cancelled with {}", Share * 100.0f, *Name);

            return;
        }

        REX::WARN("Fusion charge: released at {:.0f}%, but the graph refused every cancel event; the weapon may stay charging until the next shot", Share * 100.0f);
    }

    void OnHeld(RE::AttackBlockHandler& Handler, const RE::ButtonEvent& Event, const Hooks::AttackTrigger& Trigger, Hooks::AttackButtonFunction Forward)
    {
        if (Charging(Handler))
        {
            Restarting = false;
            QueuedByUs = false;

            const float Seconds = ChargeSeconds(Handler);

            if (Seconds >= Trigger.FullPowerSeconds)
            {
                RE::ButtonEvent Release{ Event };
                Retarget(Release, Event, 0.0f, Event.heldDownSecs);
                ChargeAccepted = false;
                Forward(&Handler, &Release);
                AutoFired = true;

                if (Settings::VerboseLog())
                    REX::INFO("Fusion charge: full after {:.2f}s (full power {:.2f}s), fired", Seconds, Trigger.FullPowerSeconds);

                ForwardHeldWithoutCharge(Handler, Event, Forward);
                return;
            }

            RE::ButtonEvent Held{ Event };
            Retarget(Held, Event, Event.value, Seconds);
            Forward(&Handler, &Held);
            return;
        }

        const bool Deferred = PressDeferred.load();

        if ((Deferred || Settings::SemiAutoHold()) && Trigger.Ready && !Trigger.Empty && !Handler.rightAttackQueued && !BeforeChargeWindow())
        {
            Handler.rightAttackQueued = true;
            QueuedByUs = true;

            if (!Restarting && Settings::VerboseLog())
            {
                if (Deferred)
                    REX::INFO("Fusion charge: the shot reached its charge window, charging the press made during it");
                else
                    REX::INFO("Fusion charge: trigger still held, charging again as soon as the weapon allows (hold to fire semi-automatic)");
            }

            Restarting = true;
        }

        ForwardHeldWithoutCharge(Handler, Event, Forward);
    }

    void OnRelease(RE::AttackBlockHandler& Handler, const RE::ButtonEvent& Event, const Hooks::AttackTrigger& Trigger, Hooks::AttackButtonFunction Forward)
    {
        Restarting = false;
        DropOwnQueue(Handler);
        const bool Deferred = PressDeferred.exchange(false);

        if (Charging(Handler))
        {
            const float Seconds = ChargeSeconds(Handler);
            ChargeAccepted = false;
            AutoFired = false;

            if (Seconds >= Trigger.FullPowerSeconds)
            {
                Forward(&Handler, &Event);
                PressDeferred = false;
                return;
            }

            ForwardSwallowed(Handler, Event, Forward);
            PressDeferred = false;
            Cancel(RE::PlayerCharacter::GetSingleton(), Seconds / Trigger.FullPowerSeconds);
            return;
        }

        if (AutoFired || Deferred)
        {
            ForwardSwallowed(Handler, Event, Forward);
            PressDeferred = false;

            if (Settings::VerboseLog())
                REX::INFO("Fusion charge: trigger released {}, release kept from the graph", AutoFired ? "after an automatic shot" : "before the shot reached its charge window");

            AutoFired = false;
            return;
        }

        Forward(&Handler, &Event);
        PressDeferred = false;
    }
}

namespace FusionCharge
{
    void OnButton(RE::AttackBlockHandler& Handler, const RE::ButtonEvent& Event, const Hooks::AttackTrigger& Trigger, Hooks::AttackButtonFunction Forward)
    {
        if (Event.QJustPressed())
        {
            AutoFired = false;
            Restarting = false;
            QueuedByUs = false;
            PressDeferred = false;
            Forward(&Handler, &Event);
            return;
        }

        if (Event.value != 0.0f)
            OnHeld(Handler, Event, Trigger, Forward);
        else
            OnRelease(Handler, Event, Trigger, Forward);
    }

    bool Refuse(const RE::BSFixedString& Event)
    {
        if (TagIs(Event, "attackStartChargingHold"sv) && Settings::FusionCharge() && BeforeChargeWindow())
        {
            if (!PressDeferred.exchange(true) && Settings::VerboseLog())
                REX::INFO("Fusion charge: attackStartChargingHold before the shot's charge window, kept until it opens");

            return true;
        }

        if (!SwallowRelease.load())
            return false;

        if (std::ranges::none_of(SwallowedEvents, [&](std::string_view Name) { return TagIs(Event, Name); }))
            return false;

        if (Settings::VerboseLog())
            REX::INFO("Fusion charge: {} kept from the graph", Event.c_str());

        return true;
    }

    void OnEventSent(const RE::BSFixedString& Event, bool Accepted)
    {
        if (Accepted && TagIs(Event, "attackStartChargingHold"sv))
        {
            ChargeAccepted = true;
            PressDeferred = false;
        }
    }

    void OnAnimationEvent(const RE::BSAnimationGraphEvent& Event, const void* Source)
    {
        if (!Source)
            return;

        const bool AttackState = TagIs(Event.tag, "attackState"sv);
        const bool Enter = AttackState && TagIs(Event.payload, "Enter"sv);
        const bool Exit = AttackState && TagIs(Event.payload, "Exit"sv);
        const bool Window = TagIs(Event.tag, "initiateStartCharge"sv);

        if (!Enter && !Exit && !Window)
            return;

        const std::scoped_lock Guard{ ClipLock };
        auto                   Clip = std::ranges::find(Clips, Source, &FireClip::Source);

        if (Clip == Clips.end())
        {
            if (!Enter)
                return;

            Clip = Clips[0].EnteredAt <= Clips[1].EnteredAt ? Clips.begin() : Clips.begin() + 1;
            Clip->Source = Source;
        }

        if (Enter)
        {
            Clip->EnteredAt = GetTickCount64();
            Clip->Playing = true;
            Clip->ChargeWindow = false;
        }
        else if (Exit)
        {
            Clip->Playing = false;
        }
        else
        {
            Clip->ChargeWindow = true;
        }
    }

    void Abort(RE::PlayerCharacter* Player)
    {
        const auto Name = SendCancel(Player);
        Reset();
        REX::INFO("Fusion charge: charge cut short with {}", Name.value_or("no event, the graph refused them all"sv));
    }

    void Reset()
    {
        ChargeAccepted = false;
        SwallowRelease = false;
        PressDeferred = false;
        AutoFired = false;
        Restarting = false;
        QueuedByUs = false;

        const std::scoped_lock Guard{ ClipLock };
        Clips = {};
    }
}
