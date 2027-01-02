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

#include "WeaponGraphEvent.h"
#include "Settings/Settings.h"

namespace
{
    constexpr std::uint64_t PointerBits = 0x0000FFFFFFFFFFF8;

    void SendNow(const RE::BSFixedString& Tag)
    {
        const auto Player = RE::PlayerCharacter::GetSingleton();

        if (!Player)
            return;

        RE::BSTSmartPointer<RE::BSAnimationGraphManager> Manager;

        if (!static_cast<RE::IAnimationGraphManagerHolder*>(Player)->GetAnimationGraphManagerImpl(Manager) || !Manager)
            return;

        const RE::BSAnimationGraphEvent Event{ 0, Tag, RE::BSFixedString{} };
        static_cast<RE::BSTEventSink<RE::BSAnimationGraphEvent>*>(Manager.get())->ProcessEvent(Event, nullptr);

        if (Settings::VerboseLog())
            REX::INFO("Weapon graph: {} sent to {} dependent graph manager(s)", Tag.c_str(), Manager->subManagers.size());
    }
}

namespace WeaponGraphEvent
{
    void Send(const RE::BSFixedString& Tag)
    {
        F4SE::GetTaskInterface()->AddTask([Tag]() { SendNow(Tag); });
    }

    std::vector<std::uint64_t> Graphs(RE::PlayerCharacter* Player)
    {
        std::vector<std::uint64_t>                       Found;
        RE::BSTSmartPointer<RE::BSAnimationGraphManager> Manager;

        if (!Player || !static_cast<RE::IAnimationGraphManagerHolder*>(Player)->GetAnimationGraphManagerImpl(Manager) || !Manager)
            return Found;

        Found.push_back(reinterpret_cast<std::uint64_t>(Manager.get()));

        for (const auto& Dependent : Manager->subManagers)
            Found.push_back(Dependent.ptrAndFlagsStorage & PointerBits);

        return Found;
    }
}
