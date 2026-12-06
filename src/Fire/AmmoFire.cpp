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

#include "AmmoFire.h"
#include "Core/EquippedWeapon.h"
#include "Settings/Settings.h"

#include <unordered_map>

namespace
{
    constexpr std::string_view AnnotationTag = "MWB_WeaponFireAmmo";
    constexpr std::string_view LeftHandAnnotationTag = "MWB_WeaponLeftFireAmmo";
    constexpr std::string_view LeftHandNodeName = "WeaponLeft";

    using FireSignature = void (*)(RE::BGSObjectInstance&, RE::TESObjectREFR*, std::uint32_t, RE::TESAmmo*, RE::AlchemyItem*);

    constexpr REL::ID        PlayFireSoundID{ 831387, 2232492 };
    constexpr REL::ID        SetOriginAndDirectionID{ 1314608, 2236960 };
    constexpr REL::ID        AimModelOnFireID{ 369173, 2214972 };
    constexpr REL::ID        PlayMuzzleFlashID{ 962811, 2236923 };
    constexpr REL::ID        GetMuzzleFlashID{ 1303576, 2232454 };
    constexpr std::size_t    FireScanSize = 0x1000;
    constexpr std::size_t    PlayMuzzleFlashScanSize = 0x8D;
    constexpr std::size_t    MuzzleFlashNodeOffset = 0x18;
    constexpr auto           PendingLeftHandLifetime = std::chrono::seconds{ 2 };
    constexpr std::int32_t   UseAmmoOffset = 0x780;
    constexpr std::size_t    SetFormEditorIDIndex = 0x3B;
    constexpr RE::TESFormID  DefaultUnarmedWeapon = 0x1F4;
    constexpr std::uint32_t  NoEquipIndex = 0xFFFFFFFF;

    constexpr std::uint8_t   CallRel32Opcode = 0xE8;
    constexpr std::size_t    CallRel32DisplacementOffset = 1;
    constexpr std::size_t    CallRel32Size = 5;

    constexpr std::uint8_t   IndirectCallOpcode = 0xFF;
    constexpr std::uint8_t   ModRMRegisterMask = 0xF8;
    constexpr std::uint8_t   ModRMCallRegisterDisp32 = 0x90;
    constexpr std::uint8_t   ModRMCallRspNeedsSIB = 0x94;
    constexpr std::size_t    CallDisp32DisplacementOffset = 2;
    constexpr std::size_t    CallDisp32Size = 6;

    struct PendingLeftHandShot
    {
        const RE::TESObjectREFR*              Shooter{ nullptr };
        const RE::BGSProjectile*              Projectile{ nullptr };
        std::chrono::steady_clock::time_point When;
    };

    struct LeftHandFlash
    {
        RE::NiPointer<RE::NiAVObject> WeaponNode;
        const RE::NiAVObject*         LeftHandNode{ nullptr };
    };

    thread_local RE::TESAmmo*            FiringAmmo = nullptr;
    thread_local bool                    FiringFromLeftHand = false;
    thread_local RE::EquippedWeaponData* FiringWeaponData = nullptr;
    bool                                 Installed = false;
    std::atomic<bool>                    ReportedNoLeftHand{ false };

    std::mutex                                          FlashLock;
    std::vector<PendingLeftHandShot>                    PendingLeftHand;
    std::unordered_map<const std::byte*, LeftHandFlash> LeftHandFlashes;

    std::mutex                                    Lock;
    std::unordered_map<std::string, RE::TESAmmo*> AmmoByEditorID;
    std::unordered_set<std::string>               ReportedMissing;

    [[nodiscard]] std::string Lowercase(std::string_view Text)
    {
        std::string Result{ Text };

        std::ranges::transform(Result, Result.begin(), [](unsigned char Character) { return static_cast<char>(std::tolower(Character)); });

        return Result;
    }

    [[nodiscard]] bool IEquals(std::string_view Left, std::string_view Right)
    {
        return std::ranges::equal(Left, Right, [](unsigned char LeftChar, unsigned char RightChar) { return std::tolower(LeftChar) == std::tolower(RightChar); });
    }

    struct SetFormEditorID
    {
        static bool Thunk(RE::TESAmmo* Ammo, const char* EditorID)
        {
            if (Ammo && EditorID && *EditorID)
            {
                const std::scoped_lock Guard{ Lock };
                AmmoByEditorID[Lowercase(EditorID)] = Ammo;
            }

            return Original(Ammo, EditorID);
        }

        inline static REL::Relocation<decltype(Thunk)> Original;
    };

    struct PlayFireSound
    {
        static void Thunk(void* Process, RE::Actor* Actor, std::uint32_t EquipIndex)
        {
            if (!FiringAmmo)
                Original(Process, Actor, EquipIndex);
        }

        inline static REL::Relocation<decltype(Thunk)> Original;
    };

    [[nodiscard]] bool IsFirstPersonPlayer(const RE::TESObjectREFR* Reference)
    {
        return Reference == RE::PlayerCharacter::GetSingleton() && !Reference->Is3rdPersonVisible();
    }

    [[nodiscard]] RE::NiAVObject* FindLeftHand(const RE::TESObjectREFR* Shooter)
    {
        static const RE::BSFixedString Name{ LeftHandNodeName };

        const auto Root = Shooter->Get3D(IsFirstPersonPlayer(Shooter));
        const auto Node = Root ? Root->GetObjectByName(Name) : nullptr;

        if (!Node && !ReportedNoLeftHand.exchange(true))
            REX::WARN("{}: {:08X} has no {} node, the shot leaves from the usual place", LeftHandAnnotationTag, Shooter->GetFormID(), LeftHandNodeName);

        return Node;
    }

    void MoveOriginToLeftHand(RE::ProjectileLaunchData& Data)
    {
        if (!Data.shooter)
            return;

        const auto Node = FindLeftHand(Data.shooter);

        if (!Node)
            return;

        RE::NiPoint3 Offset{};

        if (IsFirstPersonPlayer(Data.shooter) && FiringWeaponData && FiringWeaponData->fireNode)
            Offset = Data.origin - FiringWeaponData->fireNode->GetWorldTranslate();

        Data.origin = Node->GetWorldTranslate() + Offset;

        const std::scoped_lock Guard{ FlashLock };
        PendingLeftHand.push_back({ .Shooter = Data.shooter, .Projectile = Data.projectileBase, .When = std::chrono::steady_clock::now() });
    }

    [[nodiscard]] bool TakePendingLeftHand(const RE::TESObjectREFR* Shooter, const RE::TESBoundObject* Projectile)
    {
        const auto Now = std::chrono::steady_clock::now();

        std::erase_if(PendingLeftHand, [Now](const PendingLeftHandShot& Shot) { return Now - Shot.When > PendingLeftHandLifetime; });

        const auto Found = std::ranges::find_if(PendingLeftHand, [Shooter, Projectile](const PendingLeftHandShot& Shot) { return Shot.Shooter == Shooter && Shot.Projectile == Projectile; });

        if (Found == PendingLeftHand.end())
            return false;

        PendingLeftHand.erase(Found);

        return true;
    }

    void PlaceMuzzleFlash(std::byte* Flash, const RE::Projectile* Projectile, const RE::TESObjectREFR* Shooter)
    {
        auto& Node = *reinterpret_cast<RE::NiPointer<RE::NiAVObject>*>(Flash + MuzzleFlashNodeOffset);

        const std::scoped_lock Guard{ FlashLock };
        const bool             LeftHand = TakePendingLeftHand(Shooter, Projectile->GetObjectReference());

        if (const auto Swapped = LeftHandFlashes.find(Flash); Swapped != LeftHandFlashes.end())
        {
            if (Node.get() == Swapped->second.LeftHandNode)
                Node = Swapped->second.WeaponNode;

            LeftHandFlashes.erase(Swapped);
        }

        if (!LeftHand)
            return;

        const auto LeftHandNode = FindLeftHand(Shooter);

        if (!LeftHandNode)
            return;

        LeftHandFlashes.emplace(Flash, LeftHandFlash{ .WeaponNode = Node, .LeftHandNode = LeftHandNode });
        Node.reset(LeftHandNode);
    }

    struct SetOriginAndDirection
    {
        static bool Thunk(RE::ProjectileLaunchData& Data)
        {
            if (FiringAmmo && FiringAmmo->data.projectile)
                Data.projectileBase = FiringAmmo->data.projectile;

            const bool Result = Original(Data);

            if (Result && FiringAmmo && FiringFromLeftHand)
                MoveOriginToLeftHand(Data);

            return Result;
        }

        inline static REL::Relocation<decltype(Thunk)> Original;
    };

    struct AimModelOnFire
    {
        static void Thunk(RE::AimModel* AimModel, RE::Actor* Actor, float Random)
        {
            if (!FiringAmmo)
                Original(AimModel, Actor, Random);
        }

        inline static REL::Relocation<decltype(Thunk)> Original;
    };

    struct GetMuzzleFlash
    {
        static std::byte* Thunk(void* Process, RE::Projectile* Projectile, RE::TESObjectREFR* Shooter)
        {
            const auto Flash = Original(Process, Projectile, Shooter);

            if (Flash && Projectile && Shooter)
                PlaceMuzzleFlash(Flash, Projectile, Shooter);

            return Flash;
        }

        inline static REL::Relocation<decltype(Thunk)> Original;
    };

    struct UseAmmo
    {
        using UseAmmoSignature = std::uint32_t (*)(RE::Actor*, const RE::BGSObjectInstance&, std::uint32_t, std::uint32_t);

        static std::uint32_t Thunk(RE::Actor* Actor, const RE::BGSObjectInstance& Weapon, std::uint32_t EquipIndex, std::uint32_t Flag)
        {
            if (FiringAmmo)
                return 0;

            const auto VirtualTable = *reinterpret_cast<const UseAmmoSignature* const*>(Actor);

            return VirtualTable[UseAmmoOffset / sizeof(void*)](Actor, Weapon, EquipIndex, Flag);
        }
    };

    [[nodiscard]] std::string_view VtableClassName(std::uintptr_t Vtable)
    {
        struct CompleteObjectLocator
        {
            std::uint32_t Signature;
            std::uint32_t Offset;
            std::uint32_t CDOffset;
            std::uint32_t TypeDescriptorRVA;
        };

        const auto Locator = *reinterpret_cast<const CompleteObjectLocator* const*>(Vtable - sizeof(void*));

        if (!Locator)
            return {};

        const auto ModuleBase = REX::FModule::GetExecutingModule().GetBaseAddress();

        return reinterpret_cast<const char*>(ModuleBase + Locator->TypeDescriptorRVA + 2 * sizeof(void*));
    }

    [[nodiscard]] std::optional<std::uintptr_t> FindDirectCall(std::uintptr_t Begin, std::uintptr_t Target, std::size_t ScanSize = FireScanSize)
    {
        for (std::size_t i = 0; i + CallRel32Size <= ScanSize; ++i)
        {
            const auto Address = Begin + i;

            if (*reinterpret_cast<const std::uint8_t*>(Address) != CallRel32Opcode)
                continue;

            const auto Displacement = *reinterpret_cast<const std::int32_t*>(Address + CallRel32DisplacementOffset);

            if (static_cast<std::uintptr_t>(static_cast<std::intptr_t>(Address + CallRel32Size) + Displacement) == Target)
                return Address;
        }

        return std::nullopt;
    }

    [[nodiscard]] std::optional<std::uintptr_t> FindVirtualCall(std::uintptr_t Begin, std::int32_t Offset)
    {
        for (std::size_t i = 0; i + CallDisp32Size <= FireScanSize; ++i)
        {
            const auto Address = Begin + i;
            const auto Bytes = reinterpret_cast<const std::uint8_t*>(Address);

            if (Bytes[0] == IndirectCallOpcode && (Bytes[1] & ModRMRegisterMask) == ModRMCallRegisterDisp32 && Bytes[1] != ModRMCallRspNeedsSIB &&
                *reinterpret_cast<const std::int32_t*>(Address + CallDisp32DisplacementOffset) == Offset)
            {
                return Address;
            }
        }

        return std::nullopt;
    }

    [[nodiscard]] RE::TESAmmo* FindAmmo(std::string_view EditorID, std::string_view Annotation)
    {
        const auto             Key = Lowercase(EditorID);
        const std::scoped_lock Guard{ Lock };

        if (const auto Found = AmmoByEditorID.find(Key); Found != AmmoByEditorID.end())
            return Found->second;

        if (ReportedMissing.insert(Key).second)
            REX::WARN("{}: no AMMO with editor ID '{}'", Annotation, EditorID);

        return nullptr;
    }

    [[nodiscard]] bool MatchesAnnotation(std::string_view Tag, std::string_view Annotation)
    {
        if (Tag.size() == Annotation.size())
            return IEquals(Tag, Annotation);

        return Tag.size() > Annotation.size() && Tag[Annotation.size()] == '.' && IEquals(Tag.substr(0, Annotation.size()), Annotation);
    }

    void Fire(RE::Actor* Actor, RE::TESAmmo* Ammo, bool FromLeftHand)
    {
        static REL::Relocation<FireSignature> GameFire{ RE::ID::TESObjectWEAP::Fire };

        RE::TESObjectWEAP*      Base = nullptr;
        RE::TBO_InstanceData*   Data = nullptr;
        RE::EquippedWeaponData* WeaponData = nullptr;
        std::uint32_t           EquipIndex = NoEquipIndex;

        if (const auto Weapon = Core::GetEquippedWeapon(Actor); Weapon && Weapon->Item)
        {
            Base = Weapon->Base;
            Data = Weapon->Item->item.instanceData.get();
            WeaponData = Weapon->Data;
            EquipIndex = Weapon->Item->equipIndex.index;
        }
        else
        {
            Base = RE::TESForm::GetFormByID<RE::TESObjectWEAP>(DefaultUnarmedWeapon);

            if (!Base)
            {
                REX::WARN("MWB_WeaponFireAmmo: no weapon drawn and no DefaultUnarmedWeapon");
                return;
            }
        }

        RE::BGSObjectInstance Instance{ Base, Data };

        FiringAmmo = Ammo;
        FiringFromLeftHand = FromLeftHand;
        FiringWeaponData = WeaponData;
        GameFire(Instance, Actor, EquipIndex, Ammo, nullptr);
        FiringAmmo = nullptr;
        FiringFromLeftHand = false;
        FiringWeaponData = nullptr;

        if (Settings::VerboseLog())
        {
            REX::INFO("{}: {:08X} fired {:08X} from {:08X}{}", FromLeftHand ? LeftHandAnnotationTag : AnnotationTag, Actor->GetFormID(), Ammo->GetFormID(),
                Base->GetFormID(), EquipIndex == NoEquipIndex ? " (no weapon drawn)" : "");
        }
    }
}

namespace AmmoFire
{
    RE::TESAmmo* LookupAmmo(std::string_view EditorID)
    {
        const auto             Key = Lowercase(EditorID);
        const std::scoped_lock Guard{ Lock };

        const auto Found = AmmoByEditorID.find(Key);

        return Found != AmmoByEditorID.end() ? Found->second : nullptr;
    }

    void InstallEditorIDHook()
    {
        REL::Relocation<std::uintptr_t> Vtable{ RE::VTABLE::TESAmmo[0] };

        const auto ClassName = VtableClassName(Vtable.address());

        if (ClassName != ".?AVTESAmmo@@"sv)
        {
            REX::ERROR("TESAmmo vtable id points at '{}'. MWB_WeaponFireAmmo disabled.", ClassName);
            return;
        }

        SetFormEditorID::Original = Vtable.write_vfunc(SetFormEditorIDIndex, SetFormEditorID::Thunk);
    }

    void Install()
    {
        if (!SetFormEditorID::Original.address())
            return;

        const auto FireAddress = REL::Relocation<std::uintptr_t>{ RE::ID::TESObjectWEAP::Fire }.address();
        const auto SoundCall = FindDirectCall(FireAddress, PlayFireSoundID.address());
        const auto UseAmmoCall = FindVirtualCall(FireAddress, UseAmmoOffset);
        const auto LaunchCall = FindDirectCall(FireAddress, SetOriginAndDirectionID.address());
        const auto RecoilCall = FindDirectCall(FireAddress, AimModelOnFireID.address());

        if (!SoundCall || !UseAmmoCall || !LaunchCall || !RecoilCall)
        {
            REX::ERROR("MWB_WeaponFireAmmo: TESObjectWEAP::Fire at {:X} does not look as expected (sound call {}, ammo call {}, "
                       "launch call {}, recoil call {}). Disabled.",
                FireAddress, SoundCall.has_value(), UseAmmoCall.has_value(), LaunchCall.has_value(), RecoilCall.has_value());
            return;
        }

        auto& Trampoline = REL::GetTrampoline();

        PlayFireSound::Original = Trampoline.write_call<CallRel32Size>(*SoundCall, PlayFireSound::Thunk);
        SetOriginAndDirection::Original = Trampoline.write_call<CallRel32Size>(*LaunchCall, SetOriginAndDirection::Thunk);
        AimModelOnFire::Original = Trampoline.write_call<CallRel32Size>(*RecoilCall, AimModelOnFire::Thunk);
        static_cast<void>(Trampoline.write_call<CallDisp32Size>(*UseAmmoCall, UseAmmo::Thunk));
        Installed = true;

        if (const auto FlashCall = FindDirectCall(PlayMuzzleFlashID.address(), GetMuzzleFlashID.address(), PlayMuzzleFlashScanSize))
            GetMuzzleFlash::Original = Trampoline.write_call<CallRel32Size>(*FlashCall, GetMuzzleFlash::Thunk);
        else
            REX::WARN("{}: no muzzle flash call at {:X}; the flash stays on the weapon", LeftHandAnnotationTag, PlayMuzzleFlashID.address());

        const std::scoped_lock Guard{ Lock };
        REX::INFO("MWB_WeaponFireAmmo installed ({} ammo editor IDs)", AmmoByEditorID.size());
    }

    void OnAnimationEvent(RE::Actor* Actor, const RE::BSAnimationGraphEvent& Event)
    {
        if (!Installed || !Actor)
            return;

        const std::string_view Tag = Event.tag;
        const std::string_view Payload = Event.payload;
        const bool             FromLeftHand = MatchesAnnotation(Tag, LeftHandAnnotationTag);

        if (!FromLeftHand && !MatchesAnnotation(Tag, AnnotationTag))
            return;

        const auto Annotation = FromLeftHand ? LeftHandAnnotationTag : AnnotationTag;
        const auto EditorID = Tag.size() > Annotation.size() ? Tag.substr(Annotation.size() + 1) : Payload;

        if (Settings::VerboseLog())
            REX::INFO("{}: event from {:08X} (tag '{}', payload '{}')", Annotation, Actor->GetFormID(), Tag, Payload);

        if (EditorID.empty())
        {
            REX::WARN("{} without an editor ID", Annotation);
            return;
        }

        if (const auto Ammo = FindAmmo(EditorID, Annotation))
            Fire(Actor, Ammo, FromLeftHand);
    }
}
