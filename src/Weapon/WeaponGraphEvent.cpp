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
}
