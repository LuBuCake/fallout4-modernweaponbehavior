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

#include "ChargeState.h"

namespace
{
    using Clock = std::chrono::steady_clock;

    constexpr auto ShotAfterRelease = std::chrono::milliseconds{ 500 };

    std::mutex                       StateLock;
    bool                             Started{ false };
    std::optional<Clock::time_point> Released;

    [[nodiscard]] bool StartsWith(const RE::BSFixedString& Event, std::string_view Prefix)
    {
        const std::string_view Text{ Event.c_str() ? Event.c_str() : "" };

        return Text.size() >= Prefix.size() && _strnicmp(Text.data(), Prefix.data(), Prefix.size()) == 0;
    }
}

namespace ChargeState
{
    bool Charging()
    {
        const std::scoped_lock Lock{ StateLock };

        if (Started && Released && Clock::now() - *Released >= ShotAfterRelease)
            Started = false;

        return Started;
    }

    void OnEventSending(const RE::BSFixedString& Event)
    {
        if (!StartsWith(Event, "attackRelease"sv))
            return;

        const std::scoped_lock Lock{ StateLock };

        if (Started && !Released)
            Released = Clock::now();
    }

    void OnEventSent(const RE::BSFixedString& Event, bool Accepted)
    {
        if (!Accepted || !StartsWith(Event, "attackStartCharging"sv))
            return;

        const std::scoped_lock Lock{ StateLock };
        Started = true;
        Released.reset();
    }

    void OnAnimationEvent(const RE::BSAnimationGraphEvent& Event)
    {
        if (!StartsWith(Event.tag, "attackState"sv) || !StartsWith(Event.payload, "Enter"sv))
            return;

        const std::scoped_lock Lock{ StateLock };
        Started = false;
    }

    void Reset()
    {
        const std::scoped_lock Lock{ StateLock };
        Started = false;
        Released.reset();
    }
}
