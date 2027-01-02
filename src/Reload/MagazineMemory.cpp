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

#include "MagazineMemory.h"
#include "Config/WeaponConfig.h"
#include "Core/EquippedWeapon.h"
#include "Settings/Settings.h"
#include "Weapon/PartSwap.h"

namespace
{
    using Clock = std::chrono::steady_clock;

    constexpr auto RefillWindow = std::chrono::milliseconds{ 1000 };

    constexpr std::uint32_t SaveID{ 'MWBF' };
    constexpr std::uint32_t RecordType{ 'MAGS' };
    constexpr std::uint32_t RecordVersion{ 1 };
    constexpr std::uint32_t MostRead{ 4096 };

    struct Magazine
    {
        std::uint32_t              Base{ 0 };
        std::vector<std::uint32_t> Parts;
        std::uint32_t              Rounds{ 0 };
    };

    struct InHand
    {
        RE::BSTSmartPointer<RE::TBO_InstanceData> Instance;
        const RE::EquippedWeaponData*             Data{ nullptr };
        std::uint32_t                             Base{ 0 };
        std::vector<std::uint32_t>                Parts;
        std::optional<std::uint32_t>              Limit;
        bool                                      Filled{ false };
        Clock::time_point                         LimitUntil{};
    };

    std::mutex            Lock;
    std::vector<Magazine> Magazines;
    InHand                Hand;

    [[nodiscard]] Magazine* Find(std::uint32_t Base, const std::vector<std::uint32_t>& Parts)
    {
        const auto Found = std::ranges::find_if(Magazines, [&](const Magazine& Entry) { return Entry.Base == Base && Entry.Parts == Parts; });

        return Found != Magazines.end() ? &*Found : nullptr;
    }

    void Save(const F4SE::SerializationInterface* Interface)
    {
        const std::scoped_lock Guard{ Lock };

        if (!Interface->OpenRecord(RecordType, RecordVersion))
            return;

        Interface->WriteRecordData(static_cast<std::uint32_t>(Magazines.size()));

        for (const auto& Entry : Magazines)
        {
            Interface->WriteRecordData(Entry.Base);
            Interface->WriteRecordData(Entry.Rounds);
            Interface->WriteRecordData(static_cast<std::uint32_t>(Entry.Parts.size()));

            for (const auto Part : Entry.Parts)
                Interface->WriteRecordData(Part);
        }
    }

    [[nodiscard]] bool Read(const F4SE::SerializationInterface* Interface, std::uint32_t& Value)
    {
        return Interface->ReadRecordData(Value) == sizeof(Value);
    }

    void ReadMagazines(const F4SE::SerializationInterface* Interface)
    {
        std::uint32_t Count = 0;

        if (!Read(Interface, Count) || Count > MostRead)
            return;

        for (std::uint32_t i = 0; i < Count; ++i)
        {
            Magazine      Entry;
            std::uint32_t Base = 0;
            std::uint32_t Parts = 0;

            if (!Read(Interface, Base) || !Read(Interface, Entry.Rounds) || !Read(Interface, Parts) || Parts > MostRead)
                return;

            const auto Weapon = Interface->ResolveFormID(Base);
            bool       Whole = Weapon.has_value();

            for (std::uint32_t k = 0; k < Parts; ++k)
            {
                std::uint32_t Part = 0;

                if (!Read(Interface, Part))
                    return;

                const auto Resolved = Interface->ResolveFormID(Part);

                if (Resolved)
                    Entry.Parts.push_back(*Resolved);
                else
                    Whole = false;
            }

            if (!Whole)
                continue;

            Entry.Base = *Weapon;
            std::ranges::sort(Entry.Parts);
            Magazines.push_back(std::move(Entry));
        }
    }

    void Load(const F4SE::SerializationInterface* Interface)
    {
        const std::scoped_lock Guard{ Lock };

        Magazines.clear();

        std::uint32_t Type = 0;
        std::uint32_t Version = 0;
        std::uint32_t Length = 0;

        while (Interface->GetNextRecordInfo(Type, Version, Length))
        {
            if (Type == RecordType && Version == RecordVersion)
                ReadMagazines(Interface);
        }
    }

    void Revert(const F4SE::SerializationInterface*)
    {
        const std::scoped_lock Guard{ Lock };

        Magazines.clear();
        Hand = {};
    }
}

namespace MagazineMemory
{
    void RegisterSave()
    {
        const auto Interface = F4SE::GetSerializationInterface();

        if (!Interface)
        {
            REX::WARN("Block reload: no F4SE serialization, the magazines will not be kept in the save");
            return;
        }

        Interface->SetUniqueID(SaveID);
        Interface->SetSaveCallback(Save);
        Interface->SetLoadCallback(Load);
        Interface->SetRevertCallback(Revert);
    }

    void Tick(RE::PlayerCharacter* Player)
    {
        std::optional<Core::EquippedWeapon> Weapon;

        if (!Player || !Core::TryGetEquippedWeapon(Player, Weapon))
            return;

        const std::scoped_lock Guard{ Lock };

        if (!Weapon || !Weapon->Base || !Weapon->Instance || !Weapon->Data || !WeaponConfig::MatchBlockReload(Weapon->Base, Weapon->Instance))
        {
            Hand = {};
            return;
        }

        const auto Time = Clock::now();
        const auto Before = static_cast<std::uint32_t>(Weapon->Data->ammoCount);

        if (Hand.Instance.get() != Weapon->Instance || Hand.Data != Weapon->Data)
        {
            Hand = { .Instance = RE::BSTSmartPointer<RE::TBO_InstanceData>{ Weapon->Instance }, .Data = Weapon->Data, .Base = Weapon->Base->GetFormID(),
                .Parts = PartSwap::PartIDs(Player, Weapon->Base), .LimitUntil = Time + RefillWindow };

            if (const auto Kept = Find(Hand.Base, Hand.Parts))
                Hand.Limit = Kept->Rounds;
        }

        if (Hand.Limit && Time >= Hand.LimitUntil)
            Hand.Limit.reset();

        if (Hand.Limit)
        {
            if (Before > *Hand.Limit)
            {
                Weapon->Data->ammoCount = *Hand.Limit;

                if (Settings::VerboseLog())
                    REX::INFO("Block reload: weapon {:08X} came back with {} rounds, {} kept", Hand.Base, Before, *Hand.Limit);
            }

            const auto Count = static_cast<std::uint32_t>(Weapon->Data->ammoCount);

            if (Count < *Hand.Limit && !Hand.Filled)
                return;

            Hand.Filled = true;
            Hand.Limit = Count;
        }

        const auto Rounds = static_cast<std::uint32_t>(Weapon->Data->ammoCount);

        if (const auto Kept = Find(Hand.Base, Hand.Parts))
            Kept->Rounds = Rounds;
        else
            Magazines.push_back({ .Base = Hand.Base, .Parts = Hand.Parts, .Rounds = Rounds });
    }

    void Accept()
    {
        const std::scoped_lock Guard{ Lock };

        Hand.Limit.reset();
    }

    void Forget(const RE::TESObjectWEAP* Base)
    {
        const std::scoped_lock Guard{ Lock };

        if (!Base)
            return;

        std::erase_if(Magazines, [&](const Magazine& Entry) { return Entry.Base == Base->GetFormID(); });
        Hand.Limit.reset();
    }

    void Reset()
    {
        const std::scoped_lock Guard{ Lock };

        Hand = {};
    }
}
