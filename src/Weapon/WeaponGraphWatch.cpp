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

#include "WeaponGraphWatch.h"
#include "Conditions/Conditions.h"
#include "Config/WeaponConfig.h"
#include "Core/EquippedWeapon.h"
#include "WeaponGraphEvent.h"

namespace
{
    using Clock = std::chrono::steady_clock;

    constexpr auto CheckInterval = std::chrono::milliseconds{ 100 };
    constexpr auto RepeatDelay = std::chrono::milliseconds{ 500 };

    struct SentEvents
    {
        RE::BSTSmartPointer<RE::TBO_InstanceData> Instance;
        WeaponConfig::WeaponGraphEventList        Events;
        std::vector<std::uint64_t>                Graphs;
        std::vector<bool>                         Holding;
        std::optional<Clock::time_point>          RepeatAt;
    };

    SentEvents        Sent;
    Clock::time_point NextCheck{};
}

namespace WeaponGraphWatch
{
    void Tick(RE::PlayerCharacter* Player)
    {
        const auto Now = Clock::now();

        if (!Player || Now < NextCheck)
            return;

        NextCheck = Now + CheckInterval;

        std::optional<Core::EquippedWeapon> Weapon;

        if (!Core::TryGetEquippedWeapon(Player, Weapon))
            return;

        const auto Rule = Weapon && Weapon->Base && Weapon->Instance ? WeaponConfig::MatchWeaponGraphEvents(Weapon->Base, Weapon->Instance) : std::nullopt;

        if (!Rule)
        {
            Sent = {};
            return;
        }

        auto       Graphs = WeaponGraphEvent::Graphs(Player);
        const bool Same = Sent.Instance.get() == Weapon->Instance && Sent.Events == Rule->Events && Sent.Graphs == Graphs;
        const bool Repeat = Same && Sent.RepeatAt && Now >= *Sent.RepeatAt;

        std::vector<bool> Holding;

        for (std::size_t i = 0; i < Rule->Events->size(); ++i)
        {
            const auto& Event = (*Rule->Events)[i];
            Holding.push_back(Conditions::Holds(Event.When, *Player, *Weapon));

            if (Holding[i] && (!Same || Repeat || !Sent.Holding[i]))
                WeaponGraphEvent::Send(Event.Event);
        }

        if (!Same)
            Sent = { .Instance = RE::BSTSmartPointer<RE::TBO_InstanceData>{ Weapon->Instance }, .Events = Rule->Events, .Graphs = std::move(Graphs), .RepeatAt = Now + RepeatDelay };
        else if (Repeat)
            Sent.RepeatAt.reset();

        Sent.Holding = std::move(Holding);
    }

    void Reset()
    {
        Sent = {};
    }
}
