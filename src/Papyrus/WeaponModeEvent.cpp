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

#include "WeaponModeEvent.h"
#include "Settings/Settings.h"

namespace
{
    constexpr std::string_view SwitchedName = "MWB_WeaponModeSwitched";
    constexpr std::string_view UnavailableName = "MWB_WeaponModeUnavailable";

    template <class... Arguments>
    void Call(std::string_view Event, std::uint64_t Handle, const char* ScriptName, const char* CallbackName, Arguments&&... Values)
    {
        const auto Game = RE::GameVM::GetSingleton();
        const auto VM = Game ? Game->GetVM() : nullptr;

        if (!VM || !ScriptName || !CallbackName)
            return;

        const bool Sent = VM->DispatchMethodCall(Handle, RE::BSFixedString{ ScriptName }, RE::BSFixedString{ CallbackName }, nullptr, std::forward<Arguments>(Values)...);

        if (Settings::VerboseLog())
            REX::INFO("Weapon mode: {} {} to {}.{}", Event, Sent ? "sent" : "NOT sent", ScriptName, CallbackName);
    }

    void F4SEAPI CallSwitched(std::uint64_t Handle, const char* ScriptName, const char* CallbackName, void* Data)
    {
        const auto& Event = *static_cast<const WeaponModeEvent::Switched*>(Data);

        Call(SwitchedName, Handle, ScriptName, CallbackName, Event.Weapon, RE::BSFixedString{ Event.From }, RE::BSFixedString{ Event.To }, Event.RoundsBefore, Event.CapacityBefore);
    }

    void F4SEAPI CallUnavailable(std::uint64_t Handle, const char* ScriptName, const char* CallbackName, void* Data)
    {
        const auto& Event = *static_cast<const WeaponModeEvent::Unavailable*>(Data);

        Call(UnavailableName, Handle, ScriptName, CallbackName, Event.Weapon, RE::BSFixedString{ Event.Mode });
    }
}

namespace WeaponModeEvent
{
    void SendSwitched(const Switched& Event)
    {
        if (const auto Papyrus = F4SE::GetPapyrusInterface())
            Papyrus->GetExternalEventRegistrations(SwitchedName, const_cast<Switched*>(&Event), CallSwitched);
    }

    void SendUnavailable(const Unavailable& Event)
    {
        F4SE::GetTaskInterface()->AddTask([Event]()
        {
            if (const auto Papyrus = F4SE::GetPapyrusInterface())
                Papyrus->GetExternalEventRegistrations(UnavailableName, const_cast<Unavailable*>(&Event), CallUnavailable);
        });
    }
}
