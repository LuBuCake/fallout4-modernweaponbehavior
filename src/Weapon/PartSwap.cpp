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

#include "PartSwap.h"
#include "Core/CodeScan.h"
#include "Core/EquippedWeapon.h"

namespace
{
    using InstancePointer = RE::BSTSmartPointer<RE::TBO_InstanceData>;
    using PartList = std::vector<RE::BGSMod::ObjectIndexData>;
    using ModList = std::vector<RE::BGSMod::Attachment::Mod*>;

    constexpr REL::VariantID EquipInstanceID{ 1474878, 2231415 };
    constexpr std::size_t    EquipInstanceScanSize = 0x700;

    std::optional<std::uintptr_t> GraphCall;
    bool                          Installed{ false };
    thread_local const RE::Actor* KeepGraphOf{ nullptr };

    struct HandleItemEquip
    {
        static void Thunk(RE::Actor* This, bool Equipping)
        {
            if (This && This == KeepGraphOf)
            {
                KeepGraphOf = nullptr;
                return;
            }

            Original(This, Equipping);
        }

        inline static REL::Relocation<decltype(Thunk)> Original;
    };

    struct EquippedStack
    {
        RE::BGSInventoryItem::Stack* Stack{ nullptr };
        std::uint32_t                Index{ 0 };
    };

    [[nodiscard]] EquippedStack FindEquipped(RE::BGSInventoryList& List, const RE::TESBoundObject* Base)
    {
        for (auto& Item : List.data)
        {
            if (Item.object != Base)
                continue;

            std::uint32_t Index = 0;

            for (auto Stack = Item.stackData.get(); Stack; Stack = Stack->nextStack.get(), ++Index)
            {
                if (Stack->IsEquipped())
                    return { Stack, Index };
            }
        }

        return {};
    }

    [[nodiscard]] PartList PartsOf(const RE::BGSObjectInstanceExtra* Extra)
    {
        if (!Extra || !Extra->values)
            return {};

        const auto Data = Extra->GetIndexData();

        return { Data.begin(), Data.end() };
    }

    [[nodiscard]] InstancePointer InstanceOf(const RE::ExtraDataList& Extra)
    {
        const auto Data = Extra.GetByType<RE::ExtraInstanceData>();

        return Data ? Data->data : InstancePointer{};
    }

    [[nodiscard]] std::string Describe(const PartList& Parts)
    {
        std::string Text;

        for (const auto& Part : Parts)
            Text += std::format("{}{:08X}", Text.empty() ? "" : " ", Part.objectID);

        return Text.empty() ? "(none)" : Text;
    }

    void Rebuild(RE::ExtraDataList& Extra, RE::TESBoundObject& Base)
    {
        Extra.RemoveExtra<RE::ExtraInstanceData>();
        Extra.CreateInstanceData(&Base, true);
    }

    void WriteParts(RE::ExtraDataList& Extra, RE::TESBoundObject& Base, const PartList& Parts, std::uint16_t ItemIndex)
    {
        Extra.RemoveExtra<RE::BGSObjectInstanceExtra>();

        const auto Mods = new RE::BGSObjectInstanceExtra();
        Mods->itemIndex = ItemIndex;

        for (const auto& Part : Parts)
        {
            if (const auto Mod = RE::TESForm::GetFormByID<RE::BGSMod::Attachment::Mod>(Part.objectID))
                Mods->AddMod(*Mod, Part.index, Part.rank, false);
        }

        if (Mods->values)
        {
            for (auto& Written : Mods->GetIndexData())
            {
                const auto Part = std::ranges::find(Parts, Written.objectID, &RE::BGSMod::ObjectIndexData::objectID);

                if (Part != Parts.end())
                    Written.disabled = Part->disabled;
            }
        }

        Extra.AddExtra(Mods);
        Rebuild(Extra, Base);
    }

    class SameExtra final : public RE::BGSInventoryItem::StackDataCompareFunctor
    {
    public:
        explicit SameExtra(const RE::ExtraDataList* Wanted) :
            Extra(Wanted)
        {}

        bool CompareData(const RE::BGSInventoryItem::Stack& Stack) override
        {
            return Stack.extra.get() == Extra;
        }

    private:
        const RE::ExtraDataList* Extra;
    };

    class ChangeParts final : public RE::BGSInventoryItem::StackDataWriteFunctor
    {
    public:
        ChangeParts(const ModList& WantedIn, const ModList& WantedOut) :
            In(WantedIn),
            Out(WantedOut)
        {
            shouldSplitStacks = true;
            transferEquippedToSplitStack = true;
        }

        void WriteDataImpl(RE::TESBoundObject& Base, RE::BGSInventoryItem::Stack& Stack) override
        {
            Extra = Stack.extra;

            auto       Mods = Extra ? Extra->GetByType<RE::BGSObjectInstanceExtra>() : nullptr;
            const auto Weapon = Base.As<RE::TESObjectWEAP>();

            if (!Mods || !Weapon)
                return;

            for (const auto Part : In)
                Mods->AddMod(*Part, 0, 1, true);

            auto       Parts = PartsOf(Mods);
            const auto Left = std::erase_if(Parts, [this](const auto& Part) { return std::ranges::find(Out, Part.objectID, [](const auto Mod) { return Mod->GetFormID(); }) != Out.end(); });

            if (Left > 0)
            {
                WriteParts(*Extra, Base, Parts, Mods->itemIndex);
                Mods = Extra->GetByType<RE::BGSObjectInstanceExtra>();
            }

            Mods->RemoveInvalidMods(&Weapon->attachParents);
            Accepted = std::ranges::all_of(In, [Mods](const auto Part) { return Mods->HasMod(*Part); });
            Rebuild(*Extra, Base);
        }

        RE::BSTSmartPointer<RE::ExtraDataList> Extra;
        bool                                   Accepted{ false };

    private:
        const ModList& In;
        const ModList& Out;
    };

    class RestoreParts final : public RE::BGSInventoryItem::StackDataWriteFunctor
    {
    public:
        RestoreParts(const PartList& WantedParts, std::uint16_t WantedIndex) :
            Parts(WantedParts),
            ItemIndex(WantedIndex)
        {}

        void WriteDataImpl(RE::TESBoundObject& Base, RE::BGSInventoryItem::Stack& Stack) override
        {
            if (Stack.extra)
                WriteParts(*Stack.extra, Base, Parts, ItemIndex);
        }

    private:
        const PartList& Parts;
        std::uint16_t   ItemIndex;
    };

    void Load(RE::PlayerCharacter* Player, const Core::EquippedWeapon& Weapon, const RE::TESAmmo* AmmoBefore, std::uint32_t Rounds, std::uint32_t Capacity)
    {
        if (!Weapon.Data || !Weapon.Instance)
            return;

        const auto Wanted = Weapon.Instance->ammo;

        if (Wanted && Weapon.Data->ammo != Wanted && Weapon.Item)
            Player->SetCurrentAmmo(Weapon.Item->equipIndex, Wanted);

        const std::uint32_t Size = Weapon.Instance->ammoCapacity;

        if (Weapon.Data->ammo == AmmoBefore)
            Weapon.Data->ammoCount = Size > 0 && Size != Capacity ? std::min(Rounds, Size) : Rounds;
        else if (Weapon.Data->ammo)
            Weapon.Data->ammoCount = std::min(Size, static_cast<std::uint32_t>(Player->GetInventoryObjectCount(Weapon.Data->ammo)));
    }

    [[nodiscard]] bool Refresh(RE::PlayerCharacter* Player, RE::TESObjectWEAP* Base)
    {
        const auto Manager = RE::ActorEquipManager::GetSingleton();
        const auto List = Player->inventoryList;

        if (!Manager || !List)
            return false;

        InstancePointer Instance;
        std::uint32_t   Index = 0;

        {
            const RE::BSAutoReadLock Lock{ List->rwLock };
            const auto               Equipped = FindEquipped(*List, Base);

            if (!Equipped.Stack || !Equipped.Stack->extra)
                return false;

            Instance = InstanceOf(*Equipped.Stack->extra);
            Index = Equipped.Index;
        }

        if (!Instance)
            return false;

        const auto Before = Core::GetEquippedWeapon(Player);
        const bool HadRounds = Before && Before->Base == Base && Before->Data;
        const auto Ammo = HadRounds ? Before->Data->ammo : nullptr;
        const auto Rounds = HadRounds ? static_cast<std::uint32_t>(Before->Data->ammoCount) : 0u;
        const auto Capacity = HadRounds && Before->Instance ? static_cast<std::uint32_t>(Before->Instance->ammoCapacity) : 0u;

        const RE::BGSObjectInstance Object{ Base, Instance.get() };

        KeepGraphOf = Player->GetWeaponMagicDrawn() ? Player : nullptr;

        const bool Asked = KeepGraphOf != nullptr;
        const bool Done = Manager->EquipObject(Player, Object, Index, 1, nullptr, false, false, false, true, false);
        const bool Kept = Asked && !KeepGraphOf;

        KeepGraphOf = nullptr;

        const auto After = Core::GetEquippedWeapon(Player);
        const bool Same = After && After->Base == Base && After->Instance == static_cast<RE::TESObjectWEAP::InstanceData*>(Instance.get());

        if (Same && HadRounds)
            Load(Player, *After, Ammo, Rounds, Capacity);

        REX::INFO("Part swap: equipped again {}, same instance {}, equip animation {}, {} -> {} rounds", Done, Same, Kept ? "skipped" : Asked ? "NOT skipped" : "not needed",
            Rounds, Same && After->Data ? static_cast<std::uint32_t>(After->Data->ammoCount) : 0u);

        return Same;
    }
}

namespace PartSwap
{
    void FindCall()
    {
        const REL::Relocation<std::uintptr_t> EquipInstance{ EquipInstanceID };
        const REL::Relocation<std::uintptr_t> Target{ RE::ID::Actor::HandleItemEquip };

        GraphCall = CodeScan::FindDirectCall(EquipInstance.address(), Target.address(), EquipInstanceScanSize);
    }

    void Install()
    {
        if (!GraphCall || !CodeScan::IsDirectCall(*GraphCall))
        {
            REX::WARN("Part swap: the equip call was not found. The \"modes\" of \"weaponModeSwitch\" stay off.");
            return;
        }

        HandleItemEquip::Original = REL::GetTrampoline().write_call<CodeScan::CallRel32Size>(*GraphCall, HandleItemEquip::Thunk);
        Installed = true;
        REX::INFO("Part swap installed");
    }

    bool Change(RE::PlayerCharacter* Player, const ModList& In, const ModList& Out)
    {
        const auto Weapon = Core::GetEquippedWeapon(Player);
        const auto List = Player ? Player->inventoryList : nullptr;

        if (!Installed || !Weapon || !List)
        {
            REX::WARN("Part swap: not done, {}", !Installed ? "the hook is not installed" : "no drawn weapon");
            return false;
        }

        const auto Base = Weapon->Base;

        RE::BSTSmartPointer<RE::ExtraDataList> Extra;

        {
            const RE::BSAutoReadLock Lock{ List->rwLock };
            const auto               Equipped = FindEquipped(*List, Base);

            if (Equipped.Stack)
                Extra = Equipped.Stack->extra;
        }

        const auto Mods = Extra ? Extra->GetByType<RE::BGSObjectInstanceExtra>() : nullptr;
        const auto Before = PartsOf(Mods);

        if (Before.empty())
        {
            REX::WARN("Part swap: not done, the weapon {:08X} has no parts of its own", Base->GetFormID());
            return false;
        }

        const auto ItemIndex = Mods->itemIndex;

        SameExtra   Compare{ Extra.get() };
        ChangeParts Write{ In, Out };
        List->FindAndWriteStackDataForItem(Base, Compare, Write);

        if (!Write.Extra)
        {
            REX::WARN("Part swap: not done, the stack of the weapon {:08X} was not written", Base->GetFormID());
            return false;
        }

        REX::INFO("Part swap: weapon {:08X}, parts {} -> {}", Base->GetFormID(), Describe(Before), Describe(PartsOf(Write.Extra->GetByType<RE::BGSObjectInstanceExtra>())));

        if (Write.Accepted && Refresh(Player, Base))
            return true;

        REX::WARN("Part swap: undone, {}", Write.Accepted ? "the weapon was not equipped again" : "the weapon does not take every part");

        SameExtra    Changed{ Write.Extra.get() };
        RestoreParts Undo{ Before, ItemIndex };
        List->FindAndWriteStackDataForItem(Base, Changed, Undo);

        if (!Refresh(Player, Base))
            REX::WARN("Part swap: the weapon {:08X} was not equipped again with its old parts", Base->GetFormID());

        return false;
    }

    std::vector<std::uint32_t> PartIDs(RE::PlayerCharacter* Player, const RE::TESObjectWEAP* Base)
    {
        std::vector<std::uint32_t> IDs;

        const auto List = Player ? Player->inventoryList : nullptr;

        if (!List)
            return IDs;

        const RE::BSAutoReadLock Lock{ List->rwLock };
        const auto               Equipped = FindEquipped(*List, Base);

        for (const auto& Part : PartsOf(Equipped.Stack && Equipped.Stack->extra ? Equipped.Stack->extra->GetByType<RE::BGSObjectInstanceExtra>() : nullptr))
            IDs.push_back(Part.objectID);

        std::ranges::sort(IDs);

        return IDs;
    }

    bool HasAll(RE::PlayerCharacter* Player, RE::TESObjectWEAP* Base, const ModList& Parts)
    {
        const auto List = Player ? Player->inventoryList : nullptr;

        if (!List)
            return false;

        const RE::BSAutoReadLock Lock{ List->rwLock };
        const auto               Equipped = FindEquipped(*List, Base);
        const auto               Attached = PartsOf(Equipped.Stack && Equipped.Stack->extra ? Equipped.Stack->extra->GetByType<RE::BGSObjectInstanceExtra>() : nullptr);

        return std::ranges::all_of(Parts, [&](const auto Part) { return std::ranges::find(Attached, Part->GetFormID(), &RE::BGSMod::ObjectIndexData::objectID) != Attached.end(); });
    }
}
