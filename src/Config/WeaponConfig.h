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

#pragma once

#include <functional>

namespace WeaponConfig
{
    enum class Feature
    {
        LoopedReload,
        SprintTransitions,
        SightedReload,
        TacticalReload,
        Inspect,
        AmmoCheck,
        SpecialAttack,
        SlideLock,
        WeaponModeSwitch,
        BulletInChamber,
        DropUnspentAmmo,
        AimDownSight,
        ManualReload,
        Slide,
        FireLast,
        Overpenetration,
        Ricochet,
        InstantHit,
        QuickReload,
        ViewmodelInertia,
        WallProximity,
        HitReaction,
        BlockReload,
        WeaponGraphEvents,

        Count
    };

    struct LoopRule
    {
        std::optional<float> Delay;
    };

    struct SprintRule
    {
        bool Start{ true };
        bool Stop{ true };
        bool Equip{ false };
        bool TacticalStart{ false };
        bool Tactical{ false };
        bool TacticalStop{ false };

        bool operator==(const SprintRule&) const = default;
    };

    struct SlideRule
    {
        bool Start{ true };
        bool Loop{ false };
        bool End{ false };

        bool operator==(const SlideRule&) const = default;
    };

    struct FireLastRule
    {
        bool Ready{ true };
        bool Sighted{ true };
        bool FirstPerson{ true };
        bool ThirdPerson{ false };

        bool operator==(const FireLastRule&) const = default;
    };

    struct SightedRule
    {
        bool operator==(const SightedRule&) const = default;
    };

    struct TacticalRule
    {
        bool FirstPerson{ true };
        bool ThirdPerson{ false };

        bool operator==(const TacticalRule&) const = default;
    };

    struct ActionRule
    {
        bool              Empty{ false };
        RE::BSFixedString Bone;
    };

    struct BoneOffset
    {
        RE::BSFixedString    Name;
        std::array<float, 3> Offset{};
        std::array<float, 3> Rotation{};
    };

    struct SlideLockRule
    {
        std::vector<BoneOffset> Bones;
        bool                    DisableInEmptyReloads{ false };
        bool                    DisableInFireLast{ false };
        float                   BlendIn{ 0.0f };
        float                   BlendOut{ 0.0f };

        const RE::BGSSoundDescriptorForm* LockSound{ nullptr };
        const RE::BGSSoundDescriptorForm* ReleaseSound{ nullptr };
        std::vector<RE::BSFixedString>    HideNodes;
        std::vector<RE::BSFixedString>    ShowNodes;
    };

    struct ViewmodelInertiaRule
    {
        float               Weight{ 1.0f };
        std::optional<bool> Lead;

        bool operator==(const ViewmodelInertiaRule&) const = default;
    };

    struct WallProximityRule
    {
        std::optional<float> Length;

        bool operator==(const WallProximityRule&) const = default;
    };

    struct HitReactionRule
    {
        float Strength{ 1.0f };

        bool operator==(const HitReactionRule&) const = default;
    };

    struct WeaponModeSet;

    using WeaponModeList = std::shared_ptr<const std::vector<WeaponModeSet>>;

    struct WeaponModeRule
    {
        WeaponModeList Modes;
        float          Blend{ 0.0f };
        std::uint8_t   AnimatedGraphs{ 0 };
    };

    struct WeaponGraphEventRule;

    using WeaponGraphEventList = std::shared_ptr<const std::vector<WeaponGraphEventRule>>;

    struct WeaponGraphEventsRule
    {
        WeaponGraphEventList Events;
    };

    namespace AnimationGraph
    {
        inline constexpr std::uint8_t PlayerFirstPerson = 1 << 0;
        inline constexpr std::uint8_t PlayerThirdPerson = 1 << 1;
        inline constexpr std::uint8_t PowerArmorFirstPerson = 1 << 2;
        inline constexpr std::uint8_t PowerArmorThirdPerson = 1 << 3;
        inline constexpr std::uint8_t All = PlayerFirstPerson | PlayerThirdPerson | PowerArmorFirstPerson | PowerArmorThirdPerson;

        [[nodiscard]] std::uint8_t OfFile(std::string_view Path);
    }

    struct AnimationVariant
    {
        std::string   File;
        std::uint32_t Weight{ 1 };
    };

    struct Comparison
    {
        enum class Kind : std::uint8_t
        {
            Less,
            LessOrEqual,
            Equal,
            GreaterOrEqual,
            Greater,
        };

        Kind   Operator{ Kind::Equal };
        double Value{ 0.0 };
    };

    [[nodiscard]] bool Compare(double Value, const std::vector<Comparison>& Checks);

    namespace MovementDirection
    {
        inline constexpr std::uint8_t Forward = 1 << 0;
        inline constexpr std::uint8_t Backward = 1 << 1;
        inline constexpr std::uint8_t Left = 1 << 2;
        inline constexpr std::uint8_t Right = 1 << 3;
    }

    enum class GraphVariableType : std::uint8_t
    {
        Bool,
        Int,
        Float,
    };

    struct GraphVariableCheck
    {
        RE::BSFixedString       Name;
        GraphVariableType       Type{ GraphVariableType::Float };
        std::optional<bool>     IsTrue;
        std::vector<Comparison> Checks;
    };

    struct ActorValueCheck
    {
        const RE::ActorValueInfo* Value{ nullptr };
        std::vector<Comparison>   Checks;
    };

    struct PerkCheck
    {
        const RE::BGSPerk* Perk{ nullptr };
        std::uint8_t       MinimumRank{ 1 };
    };

    struct GlobalCheck
    {
        const RE::TESGlobal*    Global{ nullptr };
        std::vector<Comparison> Checks;
    };

    struct AnimationConditions
    {
        std::vector<const RE::BGSKeyword*>     WeaponKeywords;
        std::vector<const RE::BGSKeyword*>     NotWeaponKeywords;
        std::vector<const RE::BGSKeyword*>     ActorKeywords;
        std::vector<const RE::BGSKeyword*>     NotActorKeywords;
        std::vector<Comparison>                LoadedAmmo;
        std::vector<Comparison>                MagazinePercent;
        std::vector<Comparison>                ReserveAmmo;
        std::vector<const RE::TESAmmo*>        AmmoTypes;
        std::optional<bool>                    Automatic;
        std::optional<bool>                    Aiming;
        std::optional<bool>                    Sprinting;
        std::optional<bool>                    TacticalSprinting;
        std::optional<bool>                    Sliding;
        std::optional<bool>                    Sneaking;
        std::optional<bool>                    Moving;
        std::optional<bool>                    Jumping;
        std::optional<bool>                    Swimming;
        std::optional<bool>                    InCombat;
        std::uint8_t                           Directions{ 0 };
        std::vector<PerkCheck>                 Perks;
        std::vector<const RE::EffectSetting*>  MagicEffects;
        std::vector<ActorValueCheck>           ActorValues;
        std::vector<GlobalCheck>               Globals;
        std::vector<GraphVariableCheck>        GraphVariables;
        std::vector<const RE::TESForm*>        ConditionForms;
        std::vector<AnimationConditions>       AnyOf;
        std::vector<AnimationConditions>       NoneOf;
    };

    struct WeaponModeSet
    {
        std::string                               Name;
        std::vector<RE::BGSMod::Attachment::Mod*> Parts;
        AnimationConditions                       When;
        std::optional<AnimationConditions>        LeaveWhen;
        std::vector<BoneOffset>                   Bones;
    };

    struct WeaponGraphEventRule
    {
        RE::BSFixedString   Event;
        AnimationConditions When;
    };

    struct AnimationRule
    {
        std::string                   Clip;
        std::vector<AnimationVariant> Variants;
        bool                          Sequential{ false };
        bool                          PickAgainEachLoop{ false };
        bool                          RecheckWhilePlaying{ false };
        std::optional<float>          BlendSeconds;
        AnimationConditions           When;
        std::optional<float>          Chance;
        std::uint8_t                  Graphs{ AnimationGraph::All };
        std::string                   Where;
    };

    [[nodiscard]] const RE::TESCondition* ConditionsOf(const RE::TESForm* Form);

    void Load();

    [[nodiscard]] const std::vector<AnimationRule>& AnimationRules();

    [[nodiscard]] const std::vector<WeaponModeList>& WeaponModeLists();

    [[nodiscard]] const std::vector<WeaponGraphEventList>& WeaponGraphEventLists();

    [[nodiscard]] const std::vector<std::string>& SkippedAnimationRules();

    [[nodiscard]] std::string AnimationRuleTarget(std::size_t Rule);

    [[nodiscard]] std::vector<std::size_t> AnimationRulesFor(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance);

    [[nodiscard]] const AnimationRule* FindAnimationRule(std::string_view Clip, RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance,
        const std::function<bool(const AnimationRule&)>& Accept);

    [[nodiscard]] RE::TESForm* LookupPluginForm(std::string_view Plugin, std::uint32_t FormID);

    [[nodiscard]] bool Excluded(Feature TargetFeature, RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance);

    [[nodiscard]] std::optional<LoopRule>      MatchLoop(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance);
    [[nodiscard]] std::optional<SprintRule>    MatchSprint(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance);
    [[nodiscard]] bool                         MatchSighted(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance);
    [[nodiscard]] bool                         MatchAimDownSight(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance);
    [[nodiscard]] std::optional<SlideRule>     MatchSlide(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance);
    [[nodiscard]] std::optional<FireLastRule>  MatchFireLast(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance);
    [[nodiscard]] std::optional<TacticalRule>  MatchTactical(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance);
    [[nodiscard]] std::optional<WeaponModeRule>  MatchWeaponMode(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance);
    [[nodiscard]] std::optional<SlideLockRule> MatchSlideLock(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance);
    [[nodiscard]] bool                         MatchOverpenetration(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance);
    [[nodiscard]] bool                         MatchRicochet(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance);
    [[nodiscard]] bool                         MatchInstantHit(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance);
    [[nodiscard]] bool                         MatchQuickReload(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance);
    [[nodiscard]] bool                         MatchBlockReload(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance);

    [[nodiscard]] std::optional<WeaponGraphEventsRule> MatchWeaponGraphEvents(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance);

    [[nodiscard]] std::optional<ViewmodelInertiaRule> MatchViewmodelInertia(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance);

    [[nodiscard]] std::optional<WallProximityRule> MatchWallProximity(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance);

    [[nodiscard]] std::optional<float> MatchHitReaction(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance);

    enum class WeaponAction
    {
        Inspect,
        AmmoCheck,
        SpecialAttack,
    };

    [[nodiscard]] std::optional<ActionRule> MatchAction(WeaponAction Action, RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance);

    [[nodiscard]] std::uint32_t Generation();

    [[nodiscard]] std::string_view FeatureKey(Feature TargetFeature);

    [[nodiscard]] std::optional<Feature> FeatureFromKey(std::string_view Key);

    enum class FeatureState
    {
        NotApplicable,
        On,
        ExcludedByPlayer,
        ExcludedByMod,
        OptionOff,
    };

    enum class SourceKind
    {
        None,
        Weapon,
        Keyword,
        FormList,
        EveryGun,
        PlayerOption,
    };

    struct FeatureReport
    {
        Feature      Which{ Feature::Count };
        FeatureState State{ FeatureState::NotApplicable };
        SourceKind   Kind{ SourceKind::None };
        std::string  File;
        std::string  Name;
    };

    [[nodiscard]] std::vector<FeatureReport> Report(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance);

    [[nodiscard]] std::vector<const RE::BGSKeyword*> TargetKeywords(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance);

    bool TogglePlayerExclusion(const RE::TESForm* Target, Feature TargetFeature, RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance);

    struct PlayerExclusion
    {
        std::string          Plugin;
        std::uint32_t        LocalID{ 0 };
        bool                 Keyword{ false };
        const RE::TESForm*   Form{ nullptr };
        std::vector<Feature> Features;
    };

    [[nodiscard]] std::vector<PlayerExclusion> PlayerExclusions();

    bool RemovePlayerExclusion(std::size_t Index, std::optional<Feature> TargetFeature);
}
