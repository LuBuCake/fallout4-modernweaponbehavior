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

#include "ExtraRounds.h"
#include "Core/EquippedWeapon.h"
#include "MagazineMemory.h"
#include "Settings/Settings.h"

namespace
{
    void LoadNow(std::uint32_t Rounds)
    {
        const auto Player = RE::PlayerCharacter::GetSingleton();
        const auto Weapon = Core::GetEquippedWeapon(Player);

        if (!Weapon || !Weapon->Data->ammo)
            return;

        const auto Carried = Player->GetInventoryObjectCount(Weapon->Data->ammo);

        if (Carried <= Weapon->Data->ammoCount)
            return;

        const auto Loaded = std::min(Rounds, Carried - Weapon->Data->ammoCount);

        MagazineMemory::Accept();
        Weapon->Data->ammoCount += Loaded;

        if (Settings::VerboseLog())
            REX::INFO("Load rounds: {} more in the magazine, now {}", Loaded, Weapon->Data->ammoCount);
    }

    void SetNow(std::uint32_t Rounds)
    {
        const auto Player = RE::PlayerCharacter::GetSingleton();
        const auto Weapon = Core::GetEquippedWeapon(Player);

        if (!Weapon || !Weapon->Data || !Weapon->Data->ammo)
            return;

        const auto Carried = static_cast<std::uint32_t>(Player->GetInventoryObjectCount(Weapon->Data->ammo));
        const auto Before = Weapon->Data->ammoCount;

        MagazineMemory::Accept();
        Weapon->Data->ammoCount = std::min(Rounds, Carried);

        if (Settings::VerboseLog())
            REX::INFO("Set loaded rounds: {} -> {}, {} carried", Before, Weapon->Data->ammoCount, Carried);
    }
}

namespace ExtraRounds
{
    void Load(std::uint32_t Rounds)
    {
        F4SE::GetTaskInterface()->AddTask([Rounds]() { LoadNow(Rounds); });
    }

    void Set(std::uint32_t Rounds)
    {
        F4SE::GetTaskInterface()->AddTask([Rounds]() { SetNow(Rounds); });
    }
}
