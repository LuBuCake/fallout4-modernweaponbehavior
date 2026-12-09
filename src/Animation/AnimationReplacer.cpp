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

#include "AnimationReplacer.h"
#include "Config/WeaponConfig.h"
#include "Core/EquippedWeapon.h"
#include "Core/GunState.h"
#include "Sprint/Slide.h"
#include "Sprint/TacticalSprint.h"
#include "Settings/Settings.h"

#include "Hooks/ClipGeneratorHook.h"

#include <array>
#include <cmath>
#include <cstring>
#include <memory>
#include <random>
#include <unordered_map>

namespace
{
    constexpr auto KeyPrefix = "MWBR_"sv;

    constexpr REL::ID GetBindingForClipGeneratorID{ 684039, 2257432 };
    constexpr REL::ID LoadBatchID{ 185467, 2258171 };
    constexpr REL::ID AddLoadRequestID{ 336043, 2256575 };
    constexpr REL::ID SubgraphFilesID{ 522222, 2257796 };

    constexpr std::size_t    GetBindingSlot = 1;
    constexpr std::size_t    ClipCopySize = 0x148;
    constexpr std::size_t    NoFile = static_cast<std::size_t>(-1);
    constexpr std::size_t    MaxRunningClips = 256;
    constexpr std::size_t    DeactivateSlot = 0xA;
    constexpr std::size_t    ActivateSlot = 0x7;
    constexpr std::size_t    GenerateSlot = 0x17;
    constexpr float          WrapTolerance = 0.0001f;
    constexpr float          DefaultInterruptBlend = 0.25f;
    constexpr std::ptrdiff_t NoRule = -1;
    constexpr std::ptrdiff_t TracksCount = 0x04;
    constexpr std::ptrdiff_t PoseHeader = 0x30;
    constexpr std::ptrdiff_t HeaderNumData = 0x02;
    constexpr std::ptrdiff_t HeaderDataOffset = 0x04;
    constexpr std::ptrdiff_t HeaderOnFraction = 0x08;
    constexpr std::ptrdiff_t HeaderFlags = 0x0C;
    constexpr std::uint8_t   HeaderFlagNotPose = 0x10;
    constexpr std::size_t    TransformFloats = 12;
    constexpr std::size_t    RotationFloat = 4;
    constexpr std::size_t    ScaleFloat = 8;
    constexpr std::ptrdiff_t ClipModeOffset = 0xBE;
    constexpr std::ptrdiff_t ClipUserDataOffset = 0x30;
    constexpr std::ptrdiff_t ClipAnimationNameOffset = 0x90;
    constexpr std::ptrdiff_t ContextBehaviorOffset = 0x8;
    constexpr std::ptrdiff_t CharacterBehaviorOffset = 0x80;
    constexpr std::ptrdiff_t BehaviorGraphOwnerOffset = 0x30;
    constexpr std::ptrdiff_t GraphOwnerOffset = 0x380;
    constexpr std::uintptr_t NormalClipUserData = 4;
    constexpr std::ptrdiff_t SubgraphFoldersOffset = 0x178;
    constexpr std::ptrdiff_t SubgraphFolderCountOffset = 0x188;
    constexpr std::ptrdiff_t SubgraphIdentifierOffset = 0x198;
    constexpr auto           AnimationsFolder = "\\animations\\"sv;

    struct FileList
    {
        const RE::BSFixedString* Data;
        std::uint32_t            Capacity;
        std::uint32_t            Padding;
        std::uint32_t            Size;
    };

    struct Replacement
    {
        std::string  Path;
        std::string  Normalized;
        std::string  Project;
        std::string  Key;
        std::uint8_t Graph{ 0 };
    };

    std::vector<Replacement>                                  Replacements;
    std::unordered_map<std::string, std::vector<std::size_t>> ByClip;
    std::unordered_map<std::string, std::size_t>              ByPath;
    std::vector<std::vector<std::size_t>>                     RuleFiles;
    std::unique_ptr<std::atomic<std::uint32_t>[]>             Sequence;
    std::unordered_set<std::string>                           RepickStems;
    std::unordered_set<std::string>                           InterruptStems;
    std::unordered_set<std::string>                           BlendStems;
    std::atomic<bool>                                         Ready{ false };

    struct StateCache
    {
        std::unordered_map<const void*, std::size_t>     Index;
        std::vector<const RE::BGSPerk*>                  Perks;
        std::vector<const RE::EffectSetting*>            Effects;
        std::vector<const RE::TESForm*>                  Forms;
        std::unique_ptr<std::atomic<std::uint8_t>[]>     PerkRanks;
        std::unique_ptr<std::atomic<bool>[]>             EffectsActive;
        std::unique_ptr<std::atomic<bool>[]>             FormsPass;
        bool                                             WantsReserve{ false };
        std::atomic<std::int64_t>                        Reserve{ -1 };
    };

    StateCache Cached;
    std::atomic<void*>                                        Manager{ nullptr };

    struct RunningClip
    {
        const void*                           Clip;
        std::string                           Stem;
        std::ptrdiff_t                        Rule{ NoRule };
        bool                                  Capture{ false };
        std::vector<float>                    Snapshot;
        float                                 BlendLeft{ 0.0f };
        float                                 BlendTotal{ 0.0f };
        std::chrono::steady_clock::time_point Since{ std::chrono::steady_clock::now() };
        std::uint32_t                         Updates{ 0 };
        std::uint32_t                         Wraps{ 0 };
        float                                 Highest{ 0.0f };
    };

    std::mutex               RunLock;
    std::vector<RunningClip> Running;
    std::atomic<std::size_t> RunCount{ 0 };

    template <class T>
    [[nodiscard]] T Read(const void* Base, std::ptrdiff_t Offset)
    {
        return *reinterpret_cast<const T*>(reinterpret_cast<std::uintptr_t>(Base) + Offset);
    }

    [[nodiscard]] std::string Lower(std::string_view Text)
    {
        std::string Result{ Text };
        std::ranges::transform(Result, Result.begin(), [](unsigned char Character) { return static_cast<char>(std::tolower(Character)); });

        return Result;
    }

    [[nodiscard]] std::string LowerStem(std::string_view Path)
    {
        if (const auto Slash = Path.find_last_of("\\/"); Slash != std::string_view::npos)
            Path.remove_prefix(Slash + 1);

        if (const auto Dot = Path.find_last_of('.'); Dot != std::string_view::npos)
            Path = Path.substr(0, Dot);

        return Lower(Path);
    }

    [[nodiscard]] std::string Normalize(std::string_view Path)
    {
        auto Result = Lower(Path);
        std::ranges::replace(Result, '/', '\\');

        for (const auto Prefix : { "data\\"sv, "meshes\\"sv })
        {
            if (std::string_view{ Result }.starts_with(Prefix))
                Result.erase(0, Prefix.size());
        }

        if (const auto Dot = Result.find_last_of('.'); Dot != std::string::npos && Result.find('\\', Dot) == std::string::npos)
            Result.erase(Dot);

        return Result;
    }

    [[nodiscard]] std::string ProjectOf(std::string_view Normalized)
    {
        const auto At = Normalized.find(AnimationsFolder);

        return At == std::string_view::npos ? std::string{} : std::string{ Normalized.substr(0, At + AnimationsFolder.size()) };
    }

    [[nodiscard]] std::string DirectoryOf(std::string_view Normalized)
    {
        const auto Slash = Normalized.find_last_of('\\');

        return Slash == std::string_view::npos ? std::string{} : std::string{ Normalized.substr(0, Slash) };
    }

    [[nodiscard]] std::vector<std::string> SubgraphFolders(const std::uint8_t* Data)
    {
        std::vector<std::string> Result;
        const auto               Folders = Read<const RE::BSFixedString*>(Data, SubgraphFoldersOffset);
        const auto               Count = Read<std::uint32_t>(Data, SubgraphFolderCountOffset);

        for (std::uint32_t i = 0; Folders && i < Count; ++i)
        {
            if (const auto Folder = Folders[i].c_str(); Folder && *Folder)
                Result.push_back(DirectoryOf(Normalize(std::string{ Folder } + "\\x")));
        }

        return Result;
    }

    [[nodiscard]] std::unordered_set<std::string> SubgraphProjects(const std::uint8_t* Data)
    {
        std::unordered_set<std::string> Projects;

        for (const auto& Folder : SubgraphFolders(Data))
        {
            if (auto Project = ProjectOf(Folder + "\\"); !Project.empty())
                Projects.insert(std::move(Project));
        }

        return Projects;
    }

    [[nodiscard]] std::string MakeKey(std::string_view Normalized)
    {
        std::uint64_t Hash = 0xCBF29CE484222325ull;

        for (const auto Character : Normalized)
        {
            Hash ^= static_cast<unsigned char>(Character);
            Hash *= 0x100000001B3ull;
        }

        return std::format("{}{:016X}", KeyPrefix, Hash);
    }

    [[nodiscard]] std::size_t AddFile(const std::string& Path)
    {
        const auto Normalized = Normalize(Path);

        if (const auto Known = ByPath.find(Normalized); Known != ByPath.end())
            return Known->second;

        auto Project = ProjectOf(Normalized);

        if (Project.empty())
        {
            REX::WARN("Animation replacer: {} is not under an Animations folder, ignored", Path);
            return NoFile;
        }

        const auto Index = Replacements.size();
        Replacements.push_back({ .Path = Path,
            .Normalized = Normalized,
            .Project = std::move(Project),
            .Key = MakeKey(Normalized),
            .Graph = WeaponConfig::AnimationGraph::OfFile(Normalized) });
        ByPath.emplace(Normalized, Index);
        REX::INFO("Animation replacer: {} loads as {}", Path, Replacements.back().Key);

        return Index;
    }

    template <class T>
    void CacheForm(std::vector<const T*>& List, const T* Form)
    {
        if (Cached.Index.contains(Form))
            return;

        Cached.Index.emplace(Form, List.size());
        List.push_back(Form);
    }

    void CacheConditions(const WeaponConfig::AnimationConditions& When)
    {
        for (const auto& Check : When.Perks)
            CacheForm(Cached.Perks, Check.Perk);

        for (const auto Effect : When.MagicEffects)
            CacheForm(Cached.Effects, Effect);

        for (const auto Form : When.ConditionForms)
            CacheForm(Cached.Forms, Form);

        if (!When.ReserveAmmo.empty())
            Cached.WantsReserve = true;

        for (const auto& Block : When.AnyOf)
            CacheConditions(Block);

        for (const auto& Block : When.NoneOf)
            CacheConditions(Block);
    }

    void Build()
    {
        const auto& Rules = WeaponConfig::AnimationRules();

        Sequence = std::make_unique<std::atomic<std::uint32_t>[]>(Rules.size());

        for (const auto& Rule : Rules)
        {
            auto& Files = RuleFiles.emplace_back();

            for (const auto& Variant : Rule.Variants)
            {
                const auto Index = AddFile(Variant.File);
                Files.push_back(Index);

                if (Index == NoFile)
                    continue;

                auto& ClipFiles = ByClip[Rule.Clip];

                if (std::ranges::find(ClipFiles, Index) == ClipFiles.end())
                    ClipFiles.push_back(Index);
            }

            if (Rule.PickAgainEachLoop)
                RepickStems.insert(Rule.Clip);

            if (Rule.RecheckWhilePlaying)
                InterruptStems.insert(Rule.Clip);

            if (Rule.RecheckWhilePlaying || Rule.BlendSeconds.value_or(0.0f) > 0.0f)
                BlendStems.insert(Rule.Clip);

            CacheConditions(Rule.When);
        }

        Cached.PerkRanks = std::make_unique<std::atomic<std::uint8_t>[]>(Cached.Perks.size());
        Cached.EffectsActive = std::make_unique<std::atomic<bool>[]>(Cached.Effects.size());
        Cached.FormsPass = std::make_unique<std::atomic<bool>[]>(Cached.Forms.size());
    }

    [[nodiscard]] std::size_t FirstVariant(const WeaponConfig::AnimationRule& Rule, std::size_t RuleIndex)
    {
        const auto Count = Rule.Variants.size();

        if (Count < 2)
            return 0;

        if (Rule.Sequential)
            return Sequence[RuleIndex].fetch_add(1, std::memory_order_relaxed) % Count;

        thread_local std::mt19937 Engine{ std::random_device{}() };

        std::uint64_t Total = 0;

        for (const auto& Variant : Rule.Variants)
            Total += Variant.Weight;

        auto Roll = std::uniform_int_distribution<std::uint64_t>{ 0, Total - 1 }(Engine);

        for (std::size_t i = 0; i < Count; ++i)
        {
            if (Roll < Rule.Variants[i].Weight)
                return i;

            Roll -= Rule.Variants[i].Weight;
        }

        return Count - 1;
    }

    [[nodiscard]] bool Tracked(const std::string& Stem)
    {
        return RepickStems.contains(Stem) || InterruptStems.contains(Stem);
    }

    void Track(const void* Clip, const std::string& Stem)
    {
        const std::scoped_lock Guard{ RunLock };

        RunningClip Fresh{ .Clip = Clip, .Stem = Stem, .Capture = BlendStems.contains(Stem) };

        if (const auto Known = std::ranges::find(Running, Clip, &RunningClip::Clip); Known != Running.end())
        {
            Fresh.Snapshot = std::move(Known->Snapshot);
            *Known = std::move(Fresh);
            return;
        }

        if (Running.size() >= MaxRunningClips)
            Running.erase(Running.begin());

        Running.push_back(std::move(Fresh));
        RunCount = Running.size();
    }

    void SetRule(const void* Clip, std::ptrdiff_t Rule)
    {
        const std::scoped_lock Guard{ RunLock };

        if (const auto Known = std::ranges::find(Running, Clip, &RunningClip::Clip); Known != Running.end())
            Known->Rule = Rule;
    }

    [[nodiscard]] float BlendOf(std::ptrdiff_t Rule, float Fallback)
    {
        const auto& Rules = WeaponConfig::AnimationRules();

        return Rule == NoRule ? Fallback : Rules[static_cast<std::size_t>(Rule)].BlendSeconds.value_or(Fallback);
    }

    [[nodiscard]] float Smooth(float Weight)
    {
        return Weight * Weight * (3.0f - 2.0f * Weight);
    }

    void BlendPose(float* Pose, const float* Frozen, std::size_t Bones, float Weight)
    {
        for (std::size_t Bone = 0; Bone < Bones; ++Bone)
        {
            const auto Current = Pose + Bone * TransformFloats;
            const auto Old = Frozen + Bone * TransformFloats;

            for (std::size_t i = 0; i < 3; ++i)
            {
                Current[i] += (Old[i] - Current[i]) * Weight;
                Current[ScaleFloat + i] += (Old[ScaleFloat + i] - Current[ScaleFloat + i]) * Weight;
            }

            const auto  Rotation = Current + RotationFloat;
            const auto  OldRotation = Old + RotationFloat;
            float       Dot = 0.0f;

            for (std::size_t i = 0; i < 4; ++i)
                Dot += Rotation[i] * OldRotation[i];

            const float Sign = Dot < 0.0f ? -1.0f : 1.0f;
            float       Length = 0.0f;

            for (std::size_t i = 0; i < 4; ++i)
            {
                Rotation[i] += (Sign * OldRotation[i] - Rotation[i]) * Weight;
                Length += Rotation[i] * Rotation[i];
            }

            if (Length > 0.0f)
            {
                const float Inverse = 1.0f / std::sqrt(Length);

                for (std::size_t i = 0; i < 4; ++i)
                    Rotation[i] *= Inverse;
            }
        }
    }

    [[nodiscard]] std::string ClipStemOf(const void* Clip)
    {
        const auto Name = reinterpret_cast<const char*>(Read<std::uintptr_t>(Clip, ClipAnimationNameOffset) & ~std::uintptr_t{ 1 });

        return Name && *Name ? LowerStem(Name) : std::string{};
    }

    struct Owner
    {
        RE::Actor* Actor{ nullptr };
    };

    [[nodiscard]] Owner OwnerOfContext(const void* Context)
    {
        auto Behavior = Read<const void*>(Context, ContextBehaviorOffset);

        if (!Behavior)
        {
            const auto Character = Read<const void*>(Context, 0);
            Behavior = Character ? Read<const void*>(Character, CharacterBehaviorOffset) : nullptr;
        }

        const auto Graph = Behavior ? Read<const void*>(Behavior, BehaviorGraphOwnerOffset) : nullptr;
        const auto Found = Graph ? Read<const void*>(Graph, GraphOwnerOffset) : nullptr;

        if (!Found)
            return {};

        static const std::uintptr_t PlayerVtable = REL::Relocation<std::uintptr_t>{ RE::VTABLE::PlayerCharacter[0] }.address();

        if (*static_cast<const std::uintptr_t*>(Found) != PlayerVtable)
            return {};

        return { .Actor = static_cast<RE::Actor*>(const_cast<void*>(Found)) };
    }

    [[nodiscard]] bool ActorHas(const RE::Actor& Actor, const RE::BGSKeyword* Keyword)
    {
        return Actor.HasKeyword(Keyword) || (Actor.race && Actor.race->HasKeyword(Keyword));
    }

    [[nodiscard]] bool GraphAllows(const WeaponConfig::AnimationRule& Rule, std::size_t File)
    {
        return (Rule.Graphs & Replacements[File].Graph) != 0;
    }

    enum class ChanceMode : std::uint8_t
    {
        Roll,
        Assume,
        KeepCurrent,
    };

    struct ChanceRoll
    {
        ChanceMode     How{ ChanceMode::Roll };
        std::ptrdiff_t Current{ NoRule };
    };

    constexpr std::uint16_t SprintingMoveBit = 0x100;
    constexpr float         MoveInputDeadZone = 0.1f;
    constexpr float         DirectionThreshold = 0.25f;

    [[nodiscard]] const RE::TESAmmo* CurrentAmmo(const Core::EquippedWeapon& Weapon)
    {
        if (Weapon.Data && Weapon.Data->ammo)
            return Weapon.Data->ammo;

        if (Weapon.Instance && Weapon.Instance->ammo)
            return Weapon.Instance->ammo;

        return Weapon.Base->weaponData.ammo;
    }

    [[nodiscard]] std::int64_t ReserveOf(RE::PlayerCharacter* Player)
    {
        const auto Weapon = Core::GetEquippedWeapon(Player);

        if (!Weapon || !Weapon->Base)
            return -1;

        const auto Ammo = const_cast<RE::TESAmmo*>(CurrentAmmo(*Weapon));

        if (!Ammo)
            return -1;

        std::uint32_t OwnedIncludingLoaded = 0;
        Player->GetItemCount(OwnedIncludingLoaded, Ammo, false);

        const auto Loaded = Weapon->Data ? static_cast<std::int64_t>(Weapon->Data->ammoCount) : 0;

        return (std::max)(static_cast<std::int64_t>(OwnedIncludingLoaded) - Loaded, std::int64_t{ 0 });
    }

    [[nodiscard]] Core::EquippedWeapon Held(const std::optional<Core::EquippedWeapon>& Equipped)
    {
        return Equipped && Equipped->Base ? *Equipped : Core::EquippedWeapon{};
    }

    [[nodiscard]] bool Matches(const std::optional<bool>& Wanted, bool Actual)
    {
        return !Wanted || *Wanted == Actual;
    }

    [[nodiscard]] std::optional<std::size_t> CachedIndex(const void* Form)
    {
        const auto Found = Cached.Index.find(Form);

        return Found != Cached.Index.end() ? std::optional{ Found->second } : std::nullopt;
    }

    [[nodiscard]] std::uint8_t MoveDirections(const RE::NiPoint2& Input)
    {
        namespace Direction = WeaponConfig::MovementDirection;

        std::uint8_t Bits = 0;

        if (Input.y > DirectionThreshold)
            Bits |= Direction::Forward;

        if (Input.y < -DirectionThreshold)
            Bits |= Direction::Backward;

        if (Input.x > DirectionThreshold)
            Bits |= Direction::Right;

        if (Input.x < -DirectionThreshold)
            Bits |= Direction::Left;

        return Bits;
    }

    [[nodiscard]] bool GraphVariableHolds(RE::Actor& Actor, const WeaponConfig::GraphVariableCheck& Check)
    {
        using WeaponConfig::GraphVariableType;

        switch (Check.Type)
        {
        case GraphVariableType::Bool:
        {
            bool Value = false;
            return Actor.GetGraphVariableImplBool(Check.Name, Value) && Value == Check.IsTrue.value_or(true);
        }
        case GraphVariableType::Int:
        {
            std::int32_t Value = 0;
            return Actor.GetGraphVariableImplInt(Check.Name, Value) && WeaponConfig::Compare(Value, Check.Checks);
        }
        case GraphVariableType::Float:
        {
            float Value = 0.0f;
            return Actor.GetGraphVariableImplFloat(Check.Name, Value) && WeaponConfig::Compare(Value, Check.Checks);
        }
        }

        return false;
    }

    [[nodiscard]] bool WeaponHolds(const WeaponConfig::AnimationConditions& When, const Core::EquippedWeapon& Weapon)
    {
        if (!Weapon.Base)
            return When.WeaponKeywords.empty() && When.LoadedAmmo.empty() && When.MagazinePercent.empty() && When.ReserveAmmo.empty() &&
                   When.AmmoTypes.empty() && !When.Automatic;

        for (const auto Keyword : When.WeaponKeywords)
        {
            if (!Weapon.Base->HasKeyword(Keyword, Weapon.Instance))
                return false;
        }

        for (const auto Keyword : When.NotWeaponKeywords)
        {
            if (Weapon.Base->HasKeyword(Keyword, Weapon.Instance))
                return false;
        }

        if (!When.LoadedAmmo.empty() && (!Weapon.Data || !WeaponConfig::Compare(Weapon.Data->ammoCount, When.LoadedAmmo)))
            return false;

        if (!When.MagazinePercent.empty())
        {
            const auto Capacity = Weapon.Instance ? Weapon.Instance->ammoCapacity : Weapon.Base->weaponData.ammoCapacity;

            if (!Weapon.Data || Capacity == 0)
                return false;

            const auto Percent = 100.0 * static_cast<double>(Weapon.Data->ammoCount) / static_cast<double>(Capacity);

            if (!WeaponConfig::Compare(Percent, When.MagazinePercent))
                return false;
        }

        if (!When.ReserveAmmo.empty())
        {
            const auto Reserve = Cached.Reserve.load(std::memory_order_relaxed);

            if (Reserve < 0 || !WeaponConfig::Compare(static_cast<double>(Reserve), When.ReserveAmmo))
                return false;
        }

        if (!When.AmmoTypes.empty() && std::ranges::find(When.AmmoTypes, CurrentAmmo(Weapon)) == When.AmmoTypes.end())
            return false;

        if (When.Automatic)
        {
            const auto& Data = Weapon.Instance ? *Weapon.Instance : Weapon.Base->weaponData;

            if (Data.flags.any(RE::WEAPON_FLAGS::kAutomatic) != *When.Automatic)
                return false;
        }

        return true;
    }

    [[nodiscard]] bool ActorHolds(const WeaponConfig::AnimationConditions& When, RE::Actor& Actor)
    {
        for (const auto Keyword : When.ActorKeywords)
        {
            if (!ActorHas(Actor, Keyword))
                return false;
        }

        for (const auto Keyword : When.NotActorKeywords)
        {
            if (ActorHas(Actor, Keyword))
                return false;
        }

        if (When.Aiming)
        {
            const auto State = Core::GetGunState(&Actor);

            if ((State == RE::GUN_STATE::kSighted || State == RE::GUN_STATE::kFireSighted) != *When.Aiming)
                return false;
        }

        if (!Matches(When.Sprinting, (static_cast<std::uint16_t>(Actor.moveMode) & SprintingMoveBit) != 0) ||
            !Matches(When.TacticalSprinting, TacticalSprint::Active()) || !Matches(When.Sliding, Slide::Active()) ||
            !Matches(When.Jumping, Actor.IsJumping()) ||
            !Matches(When.Swimming, Actor.IsSwimming()) || !Matches(When.InCombat, Actor.IsInCombat()))
            return false;

        if (When.Sneaking && Actor.IsSneaking() != *When.Sneaking)
            return false;

        if (When.Moving || When.Directions)
        {
            const auto       Controls = RE::PlayerControls::GetSingleton();
            const RE::NiPoint2 Input = Controls ? Controls->data.moveInputVec : RE::NiPoint2{};

            if (!Matches(When.Moving, Input.x * Input.x + Input.y * Input.y > MoveInputDeadZone * MoveInputDeadZone))
                return false;

            if (When.Directions && (MoveDirections(Input) & When.Directions) == 0)
                return false;
        }

        for (const auto& Check : When.Perks)
        {
            const auto Index = CachedIndex(Check.Perk);

            if (!Index || Cached.PerkRanks[*Index].load(std::memory_order_relaxed) < Check.MinimumRank)
                return false;
        }

        for (const auto Effect : When.MagicEffects)
        {
            const auto Index = CachedIndex(Effect);

            if (!Index || !Cached.EffectsActive[*Index].load(std::memory_order_relaxed))
                return false;
        }

        for (const auto& Check : When.ActorValues)
        {
            if (!WeaponConfig::Compare(Actor.GetActorValue(*Check.Value), Check.Checks))
                return false;
        }

        for (const auto& Check : When.GraphVariables)
        {
            if (!GraphVariableHolds(Actor, Check))
                return false;
        }

        for (const auto Form : When.ConditionForms)
        {
            const auto Index = CachedIndex(Form);

            if (!Index || !Cached.FormsPass[*Index].load(std::memory_order_relaxed))
                return false;
        }

        return true;
    }

    [[nodiscard]] bool Holds(const WeaponConfig::AnimationConditions& When, RE::Actor& Actor, const Core::EquippedWeapon& Weapon)
    {
        if (!WeaponHolds(When, Weapon) || !ActorHolds(When, Actor))
            return false;

        if (!When.AnyOf.empty() && std::ranges::none_of(When.AnyOf, [&](const WeaponConfig::AnimationConditions& Block) { return Holds(Block, Actor, Weapon); }))
            return false;

        return std::ranges::none_of(When.NoneOf, [&](const WeaponConfig::AnimationConditions& Block) { return Holds(Block, Actor, Weapon); });
    }

    [[nodiscard]] bool Passes(const WeaponConfig::AnimationRule& Rule, const Owner& Who, const Core::EquippedWeapon& Weapon, const ChanceRoll& Roll)
    {
        if (!Holds(Rule.When, *Who.Actor, Weapon))
            return false;

        if (!Rule.Chance)
            return true;

        switch (Roll.How)
        {
        case ChanceMode::Assume:
            return true;
        case ChanceMode::KeepCurrent:
            return Roll.Current != NoRule && &WeaponConfig::AnimationRules()[static_cast<std::size_t>(Roll.Current)] == &Rule;
        case ChanceMode::Roll:
            break;
        }

        thread_local std::mt19937 Engine{ std::random_device{}() };

        return std::uniform_real_distribution<float>{ 0.0f, 100.0f }(Engine) < *Rule.Chance;
    }

    struct PlayRecord
    {
        std::string                           File;
        std::string                           Where;
        std::chrono::steady_clock::time_point When;
    };

    std::atomic<bool>                           Paused{ false };
    std::mutex                                  PlayLock;
    std::unordered_map<std::string, PlayRecord> Plays;

    void RememberPlay(const std::string& Stem, const std::string* File, const WeaponConfig::AnimationRule* Rule)
    {
        const std::scoped_lock Guard{ PlayLock };

        Plays[Stem] = { .File = File ? *File : std::string{}, .Where = Rule ? Rule->Where : std::string{}, .When = std::chrono::steady_clock::now() };
    }

    using Conditions = WeaponConfig::AnimationConditions;
    using AnimationReplacer::ConditionLine;

    [[nodiscard]] std::string FormText(const RE::TESForm* Form)
    {
        if (!Form)
            return "?";

        if (const auto EditorID = Form->GetFormEditorID(); EditorID && *EditorID)
            return EditorID;

        if (const auto Name = RE::TESFullName::GetFullName(*Form); !Name.empty())
            return std::string{ Name };

        return std::format("{:08X}", Form->GetFormID());
    }

    [[nodiscard]] std::string ComparisonText(const std::vector<WeaponConfig::Comparison>& Checks)
    {
        std::string Text;

        for (const auto& Check : Checks)
        {
            if (!Text.empty())
                Text += " and ";

            switch (Check.Operator)
            {
            case WeaponConfig::Comparison::Kind::Less:
                Text += "< ";
                break;
            case WeaponConfig::Comparison::Kind::LessOrEqual:
                Text += "<= ";
                break;
            case WeaponConfig::Comparison::Kind::Equal:
                Text += "= ";
                break;
            case WeaponConfig::Comparison::Kind::GreaterOrEqual:
                Text += ">= ";
                break;
            case WeaponConfig::Comparison::Kind::Greater:
                Text += "> ";
                break;
            }

            Text += std::format("{:g}", Check.Value);
        }

        return Text;
    }

    [[nodiscard]] std::string DirectionText(std::uint8_t Directions)
    {
        constexpr std::array<std::pair<std::uint8_t, std::string_view>, 4> Names{ {
            { WeaponConfig::MovementDirection::Forward, "forward" },
            { WeaponConfig::MovementDirection::Backward, "backward" },
            { WeaponConfig::MovementDirection::Left, "left" },
            { WeaponConfig::MovementDirection::Right, "right" },
        } };

        std::string Text;

        for (const auto& [Bit, Name] : Names)
        {
            if ((Directions & Bit) == 0)
                continue;

            if (!Text.empty())
                Text += ", ";

            Text += Name;
        }

        return Text;
    }

    void ExplainInto(const Conditions& When, RE::Actor& Actor, const Core::EquippedWeapon& Weapon, std::uint32_t Depth, std::vector<ConditionLine>& Out)
    {
        const auto Add = [&](std::string Label, const auto& Set)
        {
            Conditions One;
            Set(One);
            Out.push_back({ .Label = std::move(Label), .Holds = Holds(One, Actor, Weapon), .Depth = Depth });
        };

        const auto AddFlag = [&](std::string_view Key, const std::optional<bool>& Wanted, std::optional<bool> Conditions::* Field)
        {
            if (Wanted)
                Add(std::format("{}: {}", Key, *Wanted), [&](Conditions& One) { One.*Field = Wanted; });
        };

        for (const auto Keyword : When.WeaponKeywords)
            Add("weapon has keyword " + FormText(Keyword), [&](Conditions& One) { One.WeaponKeywords = { Keyword }; });

        for (const auto Keyword : When.NotWeaponKeywords)
            Add("weapon does not have keyword " + FormText(Keyword), [&](Conditions& One) { One.NotWeaponKeywords = { Keyword }; });

        for (const auto Keyword : When.ActorKeywords)
            Add("actor has keyword " + FormText(Keyword), [&](Conditions& One) { One.ActorKeywords = { Keyword }; });

        for (const auto Keyword : When.NotActorKeywords)
            Add("actor does not have keyword " + FormText(Keyword), [&](Conditions& One) { One.NotActorKeywords = { Keyword }; });

        if (!When.LoadedAmmo.empty())
            Add("currentLoadedAmmo " + ComparisonText(When.LoadedAmmo), [&](Conditions& One) { One.LoadedAmmo = When.LoadedAmmo; });

        if (!When.MagazinePercent.empty())
            Add("magazinePercent " + ComparisonText(When.MagazinePercent), [&](Conditions& One) { One.MagazinePercent = When.MagazinePercent; });

        if (!When.ReserveAmmo.empty())
            Add("reserveAmmo " + ComparisonText(When.ReserveAmmo), [&](Conditions& One) { One.ReserveAmmo = When.ReserveAmmo; });

        if (!When.AmmoTypes.empty())
        {
            std::string Names;

            for (const auto Ammo : When.AmmoTypes)
                Names += (Names.empty() ? "" : ", ") + FormText(Ammo);

            Add("ammoTypes " + Names, [&](Conditions& One) { One.AmmoTypes = When.AmmoTypes; });
        }

        if (When.Automatic)
            Add(*When.Automatic ? "fireMode: automatic"s : "fireMode: semiAutomatic"s, [&](Conditions& One) { One.Automatic = When.Automatic; });

        AddFlag("isAiming", When.Aiming, &Conditions::Aiming);
        AddFlag("isSprinting", When.Sprinting, &Conditions::Sprinting);
        AddFlag("isTacticalSprinting", When.TacticalSprinting, &Conditions::TacticalSprinting);
        AddFlag("isSliding", When.Sliding, &Conditions::Sliding);
        AddFlag("isSneaking", When.Sneaking, &Conditions::Sneaking);
        AddFlag("isMoving", When.Moving, &Conditions::Moving);
        AddFlag("isJumping", When.Jumping, &Conditions::Jumping);
        AddFlag("isSwimming", When.Swimming, &Conditions::Swimming);
        AddFlag("isInCombat", When.InCombat, &Conditions::InCombat);

        if (When.Directions)
            Add("movementDirection " + DirectionText(When.Directions), [&](Conditions& One) { One.Directions = When.Directions; });

        for (const auto& Check : When.Perks)
            Add(std::format("has perk {} (rank {} or more)", FormText(Check.Perk), Check.MinimumRank), [&](Conditions& One) { One.Perks = { Check }; });

        for (const auto Effect : When.MagicEffects)
            Add("has magic effect " + FormText(Effect), [&](Conditions& One) { One.MagicEffects = { Effect }; });

        for (const auto& Check : When.ActorValues)
            Add(std::format("actor value {} {}", FormText(Check.Value), ComparisonText(Check.Checks)), [&](Conditions& One) { One.ActorValues = { Check }; });

        for (const auto& Check : When.GraphVariables)
        {
            const auto Test = Check.IsTrue ? std::format("is {}", *Check.IsTrue) : ComparisonText(Check.Checks);

            Add(std::format("graph variable {} {}", Check.Name.c_str(), Test), [&](Conditions& One) { One.GraphVariables = { Check }; });
        }

        for (const auto Form : When.ConditionForms)
            Add("matchesConditionsOf " + FormText(Form), [&](Conditions& One) { One.ConditionForms = { Form }; });

        if (!When.AnyOf.empty())
        {
            const bool Any = std::ranges::any_of(When.AnyOf, [&](const Conditions& Block) { return Holds(Block, Actor, Weapon); });

            Out.push_back({ .Label = "anyOf (one block must pass)", .Holds = Any, .Depth = Depth });

            for (std::size_t i = 0; i < When.AnyOf.size(); ++i)
            {
                Out.push_back({ .Label = std::format("block {}", i + 1), .Holds = Holds(When.AnyOf[i], Actor, Weapon), .Depth = Depth + 1 });
                ExplainInto(When.AnyOf[i], Actor, Weapon, Depth + 2, Out);
            }
        }

        if (!When.NoneOf.empty())
        {
            const bool None = std::ranges::none_of(When.NoneOf, [&](const Conditions& Block) { return Holds(Block, Actor, Weapon); });

            Out.push_back({ .Label = "noneOf (no block may pass)", .Holds = None, .Depth = Depth });

            for (std::size_t i = 0; i < When.NoneOf.size(); ++i)
            {
                Out.push_back({ .Label = std::format("block {} (if it passes, the rule fails)", i + 1), .Holds = Holds(When.NoneOf[i], Actor, Weapon), .Depth = Depth + 1 });
                ExplainInto(When.NoneOf[i], Actor, Weapon, Depth + 2, Out);
            }
        }
    }

    struct GetBinding
    {
        static void* Bind(void* This, void* Context, const void* Clip, const std::string& Key)
        {
            alignas(16) std::array<std::byte, ClipCopySize> Fake;
            std::memcpy(Fake.data(), Clip, ClipCopySize);
            *reinterpret_cast<const char**>(Fake.data() + ClipAnimationNameOffset) = Key.c_str();

            return Original(This, Context, Fake.data());
        }

        static void* Replace(void* This, void* Context, const void* Clip)
        {
            if (Read<std::uintptr_t>(Clip, ClipUserDataOffset) != NormalClipUserData)
                return nullptr;

            const auto Name = reinterpret_cast<const char*>(Read<std::uintptr_t>(Clip, ClipAnimationNameOffset) & ~std::uintptr_t{ 1 });

            if (!Name || !*Name)
                return nullptr;

            const auto Stem = LowerStem(Name);

            if (!ByClip.contains(Stem))
                return nullptr;

            const bool Tracking = Tracked(Stem);

            if (Tracking)
                Track(Clip, Stem);

            const auto Who = OwnerOfContext(Context);

            if (!Who.Actor)
                return nullptr;

            std::optional<Core::EquippedWeapon> Equipped;

            if (!Core::TryGetEquippedWeapon(Who.Actor, Equipped))
                return nullptr;

            const auto         Weapon = Held(Equipped);
            const auto&        Rules = WeaponConfig::AnimationRules();
            void*              Binding = nullptr;
            const std::string* Played = nullptr;

            const auto Chosen = WeaponConfig::FindAnimationRule(Stem, Weapon.Base, Weapon.Instance, [&](const WeaponConfig::AnimationRule& Rule)
            {
                const auto RuleIndex = static_cast<std::size_t>(&Rule - Rules.data());

                if (!Passes(Rule, Who, Weapon, { .How = ChanceMode::Roll }))
                    return false;

                const auto& Files = RuleFiles[RuleIndex];
                const auto  First = FirstVariant(Rule, RuleIndex);

                for (std::size_t Step = 0; Step < Files.size(); ++Step)
                {
                    const auto Variant = (First + Step) % Files.size();
                    const auto File = Files[Variant];

                    if (File == NoFile || !GraphAllows(Rule, File))
                        continue;

                    Binding = Bind(This, Context, Clip, Replacements[File].Key);

                    if (Binding)
                    {
                        Played = &Rule.Variants[Variant].File;
                        return true;
                    }
                }

                if (Settings::VerboseLog())
                    REX::INFO("Animation replacer: {} ({}) passed, but none of its files is loaded in this subgraph", Stem, Rule.Where);

                return false;
            });

            RememberPlay(Stem, Chosen ? Played : nullptr, Chosen);

            if (Chosen && Played && Settings::VerboseLog())
                REX::INFO("Animation replacer: {} plays {} for {:08X} ({})", Stem, *Played, Who.Actor->GetFormID(), Chosen->Where);

            if (Tracking)
                SetRule(Clip, Chosen ? static_cast<std::ptrdiff_t>(Chosen - Rules.data()) : NoRule);

            return Binding;
        }

        [[nodiscard]] static std::optional<std::ptrdiff_t> RuleNow(void* Context, const void* Clip, const std::string& Stem, const ChanceRoll& Roll)
        {
            const auto This = Manager.load(std::memory_order_relaxed);
            const auto Who = OwnerOfContext(Context);

            if (!This || !Who.Actor)
                return std::nullopt;

            std::optional<Core::EquippedWeapon> Equipped;

            if (!Core::TryGetEquippedWeapon(Who.Actor, Equipped))
                return std::nullopt;

            const auto  Weapon = Held(Equipped);
            const auto& Rules = WeaponConfig::AnimationRules();

            const auto Chosen = WeaponConfig::FindAnimationRule(Stem, Weapon.Base, Weapon.Instance, [&](const WeaponConfig::AnimationRule& Rule)
            {
                if (!Passes(Rule, Who, Weapon, Roll))
                    return false;

                for (const auto File : RuleFiles[static_cast<std::size_t>(&Rule - Rules.data())])
                {
                    if (File != NoFile && GraphAllows(Rule, File) && Bind(This, Context, Clip, Replacements[File].Key))
                        return true;
                }

                return false;
            });

            return Chosen ? static_cast<std::ptrdiff_t>(Chosen - Rules.data()) : NoRule;
        }

        static void* Thunk(void* This, void* Context, void* Clip)
        {
            if (Context && Clip && Ready.load(std::memory_order_acquire) && !Paused.load(std::memory_order_relaxed))
            {
                Manager.store(This, std::memory_order_relaxed);

                if (const auto Binding = Replace(This, Context, Clip))
                    return Binding;
            }

            return Original(This, Context, Clip);
        }

        inline static REL::Relocation<decltype(Thunk)> Original;
    };

    struct Generate
    {
        static void Thunk(void* Clip, const void* Context, const void* Children, void* Output, float TimeOffset)
        {
            Original(Clip, Context, Children, Output, TimeOffset);

            if (RunCount.load(std::memory_order_relaxed) == 0 || !Output)
                return;

            const auto Tracks = Read<std::byte*>(Output, 0);

            if (!Tracks || Read<std::int32_t>(Tracks, TracksCount) < 3)
                return;

            const auto Header = Tracks + PoseHeader;

            if (Read<float>(Header, HeaderOnFraction) <= 0.0f || (Read<std::uint8_t>(Header, HeaderFlags) & HeaderFlagNotPose) != 0)
                return;

            const auto Bones = static_cast<std::size_t>((std::max)(Read<std::int16_t>(Header, HeaderNumData), std::int16_t{ 0 }));
            const auto Pose = reinterpret_cast<float*>(Tracks + Read<std::int16_t>(Header, HeaderDataOffset));

            const std::scoped_lock Guard{ RunLock };

            const auto Known = std::ranges::find(Running, static_cast<const void*>(Clip), &RunningClip::Clip);

            if (Known == Running.end() || !Known->Capture)
                return;

            if (Known->BlendLeft > 0.0f && Known->BlendTotal > 0.0f && Known->Snapshot.size() == Bones * TransformFloats)
                BlendPose(Pose, Known->Snapshot.data(), Bones, Smooth(Known->BlendLeft / Known->BlendTotal));

            Known->Snapshot.assign(Pose, Pose + Bones * TransformFloats);
        }

        inline static REL::Relocation<decltype(Thunk)> Original;
    };
}

namespace AnimationReplacer
{
    void Install()
    {
        if (Ready.load())
            return;

        Build();

        if (Replacements.empty())
            return;

        REL::Relocation<std::uintptr_t> Vtable{ RE::VTABLE::AnimationFileManagerSingleton[0] };
        const auto                      Current = *reinterpret_cast<std::uintptr_t*>(Vtable.address() + GetBindingSlot * sizeof(void*));
        const auto                      Vanilla = REL::Relocation<std::uintptr_t>{ GetBindingForClipGeneratorID }.address();

        GetBinding::Original = Vtable.write_vfunc(GetBindingSlot, GetBinding::Thunk);

        if (!BlendStems.empty())
        {
            REL::Relocation<std::uintptr_t> ClipVtable{ RE::VTABLE::hkbClipGenerator[0] };
            Generate::Original = ClipVtable.write_vfunc(GenerateSlot, Generate::Thunk);
            REX::INFO("Animation replacer: clip generate hook installed for blends (chaining to {:X})", Generate::Original.address());
        }

        Ready.store(true, std::memory_order_release);
        REX::INFO("Animation replacer hook installed ({} rule(s), {} file(s), chaining to {:X}{})", RuleFiles.size(), Replacements.size(), Current,
            Current == Vanilla ? ", vanilla" : ", another mod");
    }

    bool Enabled()
    {
        return Ready.load(std::memory_order_acquire);
    }

    void Tick(RE::PlayerCharacter* Player)
    {
        if (!Player || !Ready.load(std::memory_order_acquire))
            return;

        for (std::size_t i = 0; i < Cached.Perks.size(); ++i)
            Cached.PerkRanks[i].store(Player->GetPerkRank(const_cast<RE::BGSPerk*>(Cached.Perks[i])), std::memory_order_relaxed);

        if (!Cached.Effects.empty())
        {
            std::vector<bool> Active(Cached.Effects.size(), false);

            if (const auto List = Player->GetActiveEffectList())
            {
                for (const auto& Effect : List->data)
                {
                    if (!Effect || !Effect->effect || !Effect->effect->effectSetting ||
                        Effect->flags.any(RE::ActiveEffect::Flags::kInactive, RE::ActiveEffect::Flags::kDispelled))
                        continue;

                    if (const auto Found = Cached.Index.find(Effect->effect->effectSetting); Found != Cached.Index.end() && Found->second < Active.size() &&
                                                                                             Cached.Effects[Found->second] == Effect->effect->effectSetting)
                        Active[Found->second] = true;
                }
            }

            for (std::size_t i = 0; i < Active.size(); ++i)
                Cached.EffectsActive[i].store(Active[i], std::memory_order_relaxed);
        }

        for (std::size_t i = 0; i < Cached.Forms.size(); ++i)
        {
            const auto Conditions = WeaponConfig::ConditionsOf(Cached.Forms[i]);
            Cached.FormsPass[i].store(Conditions && Conditions->IsTrue(Player, Player), std::memory_order_relaxed);
        }

        if (Cached.WantsReserve)
            Cached.Reserve.store(ReserveOf(Player), std::memory_order_relaxed);
    }

    bool TrackingLoops()
    {
        return RunCount.load(std::memory_order_relaxed) > 0;
    }

    void AfterClipUpdate(void* Clip, const void* Context, float Before, float Delta)
    {
        if (Paused.load(std::memory_order_relaxed))
            return;

        bool           Wrapped = false;
        bool           Reevaluate = false;
        std::ptrdiff_t Current = NoRule;
        std::string    Stem;

        {
            const std::scoped_lock Guard{ RunLock };

            const auto Known = std::ranges::find(Running, static_cast<const void*>(Clip), &RunningClip::Clip);

            if (Known == Running.end())
                return;

            if (Known->Stem != ClipStemOf(Clip))
            {
                Running.erase(Known);
                RunCount = Running.size();
                return;
            }

            const auto Local = Hooks::ClipLocalTime(Clip);
            ++Known->Updates;
            Known->Highest = (std::max)(Known->Highest, Local);

            if (Known->BlendLeft > 0.0f)
                Known->BlendLeft = (std::max)(Known->BlendLeft - Delta, 0.0f);

            Wrapped = RepickStems.contains(Known->Stem) && Hooks::ClipPlaybackSpeed(Clip) > 0.0f && Local + WrapTolerance < Before;

            if (Wrapped)
                ++Known->Wraps;

            Current = Known->Rule;
            Stem = Known->Stem;

            const auto& Rules = WeaponConfig::AnimationRules();
            Reevaluate = InterruptStems.contains(Stem) && (Current == NoRule || Rules[static_cast<std::size_t>(Current)].RecheckWhilePlaying);
        }

        if (!Context)
            return;

        bool Interrupted = false;

        if (Wrapped && Current == NoRule)
        {
            const auto Now = GetBinding::RuleNow(const_cast<void*>(Context), Clip, Stem, { .How = ChanceMode::Assume });
            Wrapped = Now && *Now != NoRule;
        }
        else if (!Wrapped && Reevaluate)
        {
            const auto Now = GetBinding::RuleNow(const_cast<void*>(Context), Clip, Stem, { .How = ChanceMode::KeepCurrent, .Current = Current });
            Interrupted = Now && *Now != Current;
        }

        if (!Wrapped && !Interrupted)
            return;

        std::vector<float> Frozen;

        {
            const std::scoped_lock Guard{ RunLock };

            if (const auto Known = std::ranges::find(Running, static_cast<const void*>(Clip), &RunningClip::Clip); Known != Running.end())
                Frozen = std::move(Known->Snapshot);
        }

        using NodeSignature = void (*)(void*, const void*);

        const auto Vtable = *static_cast<const std::uintptr_t* const*>(Clip);

        reinterpret_cast<NodeSignature>(Vtable[DeactivateSlot])(Clip, Context);
        reinterpret_cast<NodeSignature>(Vtable[ActivateSlot])(Clip, Context);

        std::ptrdiff_t Next = NoRule;
        float          Blend = 0.0f;

        {
            const std::scoped_lock Guard{ RunLock };

            if (const auto Known = std::ranges::find(Running, static_cast<const void*>(Clip), &RunningClip::Clip); Known != Running.end())
            {
                Next = Known->Rule;
                Blend = Next != NoRule ? BlendOf(Next, Interrupted ? DefaultInterruptBlend : 0.0f) :
                                         BlendOf(Current, Interrupted ? DefaultInterruptBlend : 0.0f);

                if (Known->Capture && Blend > 0.0f && !Frozen.empty())
                {
                    Known->Snapshot = std::move(Frozen);
                    Known->BlendLeft = Blend;
                    Known->BlendTotal = Blend;
                }
            }
        }

        if (Settings::VerboseLog())
            REX::INFO("Animation replacer: {} {}, chosen again (rule {} -> {}, blend {:.2f}s)", Stem, Wrapped ? "looped" : "interrupted", Current, Next,
                Blend);
    }

    void OnClipDeactivated(const void* Clip)
    {
        const std::scoped_lock Guard{ RunLock };

        const auto Known = std::ranges::find(Running, Clip, &RunningClip::Clip);

        if (Known == Running.end())
            return;

        if (Settings::VerboseLog())
        {
            const std::chrono::duration<float> Active = std::chrono::steady_clock::now() - Known->Since;

            REX::INFO("Animation replacer: {} (tracked) ends after {:.2f}s: mode {}, duration {:.3f}s, {} update(s), "
                      "local time up to {:.3f}s, {} wrap(s)",
                Known->Stem, Active.count(), Read<std::uint8_t>(Clip, ClipModeOffset), Hooks::ClipDuration(Clip), Known->Updates, Known->Highest,
                Known->Wraps);
        }

        Running.erase(Known);
        RunCount = Running.size();
    }

    const char* LoadKeyFor(std::string_view File)
    {
        if (!Enabled() || File.empty())
            return nullptr;

        const auto Found = ByPath.find(Normalize(File));

        return Found != ByPath.end() ? Replacements[Found->second].Key.c_str() : nullptr;
    }

    bool NativeTo(const void* SubgraphData, std::string_view File)
    {
        const auto Data = static_cast<const std::uint8_t*>(SubgraphData);

        if (!Data || File.empty())
            return false;

        const auto Normalized = Normalize(File);
        const auto Directory = DirectoryOf(Normalized);

        if (const auto Folders = SubgraphFolders(Data); std::ranges::find(Folders, Directory) != Folders.end())
            return true;

        using SubgraphFilesSignature = const FileList*(const void*);

        static REL::Relocation<SubgraphFilesSignature> SubgraphFiles{ SubgraphFilesID };
        const auto                                     List = SubgraphFiles(Data + SubgraphIdentifierOffset);

        for (std::uint32_t i = 0; List && List->Data && i < List->Size; ++i)
        {
            if (const auto Path = List->Data[i].c_str(); Path && *Path && Normalize(Path) == Normalized)
                return true;
        }

        return false;
    }

    void QueueFor(void** Context, const std::unordered_set<std::string>& ClipStems)
    {
        using LoadBatchSignature = void**(void*);
        using AddLoadRequestSignature = bool(void*, const char*);

        static REL::Relocation<LoadBatchSignature>      LoadBatch{ LoadBatchID };
        static REL::Relocation<AddLoadRequestSignature> AddLoadRequest{ AddLoadRequestID };

        const auto Data = static_cast<const std::uint8_t*>(Context[0]);

        if (!Data || !Enabled())
            return;

        const auto Projects = SubgraphProjects(Data);

        for (const auto& Stem : ClipStems)
        {
            const auto Found = ByClip.find(Stem);

            if (Found == ByClip.end())
                continue;

            for (const auto Index : Found->second)
            {
                const auto& Entry = Replacements[Index];

                if (!Projects.contains(Entry.Project))
                    continue;

                const auto Batch = LoadBatch(Context[1]);

                if (!Batch || !*Batch)
                    continue;

                const auto Queued = AddLoadRequest(*Batch, Entry.Path.c_str());

                if (Queued)
                    *reinterpret_cast<std::uint8_t*>(&Context[2]) = 1;

                if (Settings::VerboseLog() || !Queued)
                    REX::INFO("Animation replacer: {} {} for clip {}", Queued ? "queued" : "could not find", Entry.Path, Stem);
            }
        }
    }

    void SetPaused(bool Pause)
    {
        Paused.store(Pause, std::memory_order_relaxed);
        REX::INFO("Animation replacer: {} from the menu", Pause ? "paused" : "resumed");
    }

    bool IsPaused()
    {
        return Paused.load(std::memory_order_relaxed);
    }

    std::size_t FileCount()
    {
        return Enabled() ? Replacements.size() : 0;
    }

    RuleCheck CheckRule(std::size_t RuleIndex, const Core::EquippedWeapon& Weapon)
    {
        RuleCheck   Result;
        const auto  Player = RE::PlayerCharacter::GetSingleton();
        const auto& Rules = WeaponConfig::AnimationRules();

        if (!Player || RuleIndex >= Rules.size())
            return Result;

        const auto& Rule = Rules[RuleIndex];

        Result.Holds = Holds(Rule.When, *Player, Weapon);
        ExplainInto(Rule.When, *Player, Weapon, 0, Result.Lines);

        if (Rule.Chance)
            Result.Lines.push_back({ .Label = std::format("chance {:g}% (rolled each time the clip starts)", *Rule.Chance) });

        return Result;
    }

    std::vector<ClipPlay> RecentPlays()
    {
        std::vector<ClipPlay> Result;
        const auto            Now = std::chrono::steady_clock::now();

        {
            const std::scoped_lock Guard{ PlayLock };

            for (const auto& [Stem, Record] : Plays)
            {
                const std::chrono::duration<float> Ago = Now - Record.When;
                Result.push_back({ .Clip = Stem, .File = Record.File, .Where = Record.Where, .SecondsAgo = Ago.count() });
            }
        }

        std::ranges::sort(Result, {}, &ClipPlay::SecondsAgo);

        return Result;
    }
}
