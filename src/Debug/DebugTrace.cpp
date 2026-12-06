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

#include "DebugTrace.h"
#include "Core/EquippedWeapon.h"
#include "Core/GunState.h"

namespace
{
    constexpr std::size_t MaxEvents = 16;
    constexpr std::size_t MaxClips = 12;
    constexpr std::size_t MaxText = 96;

    struct EventRecord
    {
        std::string                           Tag;
        std::string                           Payload;
        std::chrono::steady_clock::time_point When;
    };

    std::atomic<bool>       IsActive{ false };
    std::mutex              Lock;
    std::deque<EventRecord> Events;
    DebugTrace::Snapshot    Current;

    [[nodiscard]] std::string Printable(std::string_view Text)
    {
        std::string Result;
        Result.reserve(std::min(Text.size(), MaxText));

        for (const char Character : Text)
        {
            if (Result.size() >= MaxText)
                break;

            const auto Code = static_cast<unsigned char>(Character);
            Result.push_back(Code >= 0x20 && Code < 0x7F ? Character : '?');
        }

        return Result;
    }
}

namespace DebugTrace
{
    void SetActive(bool Active)
    {
        IsActive = Active;

        if (Active)
            return;

        const std::scoped_lock Guard{ Lock };
        Events.clear();
        Current = {};
    }

    bool Active()
    {
        return IsActive.load(std::memory_order_relaxed);
    }

    void OnPlayerEvent(const RE::BSAnimationGraphEvent& Event)
    {
        if (!Active())
            return;

        EventRecord Record{ .Tag = Printable(Event.tag.c_str() ? Event.tag.c_str() : ""),
            .Payload = Printable(Event.payload.c_str() ? Event.payload.c_str() : ""),
            .When = std::chrono::steady_clock::now() };

        const std::scoped_lock Guard{ Lock };

        Events.push_front(std::move(Record));

        if (Events.size() > MaxEvents)
            Events.pop_back();
    }

    void Tick(RE::PlayerCharacter* Player)
    {
        if (!Active() || !Player)
            return;

        Snapshot Next;
        Next.HasPlayer = true;
        Next.State = Core::GetGunState(Player);
        Next.ThirdPerson = Player->Is3rdPersonVisible();

        for (auto& Clip : Hooks::ActivePlayerClips(MaxClips))
        {
            Clip.Node = Printable(Clip.Node);
            Clip.File = Printable(Clip.File);
            Next.Clips.push_back(std::move(Clip));
        }

        std::optional<Core::EquippedWeapon> Weapon;
        const bool                          Read = Core::TryGetEquippedWeapon(Player, Weapon);

        if (Read && Weapon && Weapon->Base)
        {
            const auto Name = RE::TESFullName::GetFullName(*Weapon->Base);
            Next.Weapon = Name.empty() ? std::format("{:08X}", Weapon->Base->GetFormID()) : Printable(Name);
            Next.Gun = Weapon->Base->weaponData.type.get() == RE::WEAPON_TYPE::kGun;

            const auto& Data = Weapon->Instance ? *Weapon->Instance : Weapon->Base->weaponData;
            Next.Automatic = Data.flags.any(RE::WEAPON_FLAGS::kAutomatic);
            Next.Capacity = Data.ammoCapacity;
            Next.Loaded = Weapon->Data ? Weapon->Data->ammoCount : 0u;
        }

        const std::scoped_lock Guard{ Lock };

        if (!Read)
        {
            Next.Weapon = Current.Weapon;
            Next.Gun = Current.Gun;
            Next.Automatic = Current.Automatic;
            Next.Capacity = Current.Capacity;
            Next.Loaded = Current.Loaded;
        }

        Current = std::move(Next);
    }

    Snapshot Latest()
    {
        const std::scoped_lock Guard{ Lock };

        return Current;
    }

    std::vector<EventLine> RecentEvents()
    {
        std::vector<EventLine> Result;
        const auto             Now = std::chrono::steady_clock::now();

        const std::scoped_lock Guard{ Lock };
        Result.reserve(Events.size());

        for (const auto& Record : Events)
        {
            const std::chrono::duration<float> Ago = Now - Record.When;
            Result.push_back({ .Tag = Record.Tag, .Payload = Record.Payload, .SecondsAgo = Ago.count() });
        }

        return Result;
    }
}
