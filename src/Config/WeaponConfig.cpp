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

#include "WeaponConfig.h"
#include "Fire/AmmoFire.h"
#include "Settings/Settings.h"

#include <glaze/json.hpp>

#include <shared_mutex>
#include <variant>

namespace
{
    struct LoopOptions
    {
        std::optional<float> Delay;
    };

    struct SprintOptions
    {
        std::optional<bool> Start;
        std::optional<bool> Stop;
        std::optional<bool> Equip;
        std::optional<bool> TacticalStart;
        std::optional<bool> Tactical;
        std::optional<bool> TacticalStop;
    };

    struct SlideOptions
    {
        std::optional<bool> Start;
        std::optional<bool> Loop;
        std::optional<bool> End;
    };

    struct FireLastOptions
    {
        std::optional<bool> Ready;
        std::optional<bool> Sighted;
        std::optional<bool> FirstPerson;
        std::optional<bool> ThirdPerson;
    };

    struct TacticalOptions
    {
        std::optional<bool> FirstPerson;
        std::optional<bool> ThirdPerson;
    };

    struct ActionOptions
    {
        std::optional<bool> Empty;
    };

    struct AmmoCheckOptions
    {
        std::optional<bool>        Empty;
        std::optional<std::string> Bone;
    };

    struct BoneOptions
    {
        std::string          Name;
        std::optional<float> X;
        std::optional<float> Y;
        std::optional<float> Z;
        std::optional<float> Pitch;
        std::optional<float> Yaw;
        std::optional<float> Roll;
    };

    struct SlideLockOptions
    {
        std::optional<std::vector<BoneOptions>> Bones;
        std::optional<bool>                     DisableInEmptyReloads;
        std::optional<bool>                     DisableInFireLast;
        std::optional<float>                    BlendIn;
        std::optional<float>                    BlendOut;
        std::optional<std::string>              LockSound;
        std::optional<std::string>              ReleaseSound;
        std::optional<std::vector<std::string>> HideBones;
        std::optional<std::vector<std::string>> ShowBones;
    };

    struct ViewmodelInertiaOptions
    {
        std::optional<float> Weight;
        std::optional<bool>  Lead;
    };

    struct WallProximityOptions
    {
        std::optional<float> Length;
    };

    struct HitReactionOptions
    {
        std::optional<float> Strength;
    };

    struct CompareOptions
    {
        std::optional<double> LessThan;
        std::optional<double> LessOrEqual;
        std::optional<double> EqualTo;
        std::optional<double> GreaterOrEqual;
        std::optional<double> GreaterThan;
    };

    struct PerkOptions
    {
        std::string                 Perk;
        std::optional<std::int32_t> MinimumRank;
    };

    using PerkValue = std::variant<std::string, PerkOptions>;

    struct ActorValueOptions
    {
        std::string           ActorValue;
        std::optional<double> LessThan;
        std::optional<double> LessOrEqual;
        std::optional<double> EqualTo;
        std::optional<double> GreaterOrEqual;
        std::optional<double> GreaterThan;
    };

    struct GlobalOptions
    {
        std::string           Global;
        std::optional<double> LessThan;
        std::optional<double> LessOrEqual;
        std::optional<double> EqualTo;
        std::optional<double> GreaterOrEqual;
        std::optional<double> GreaterThan;
    };

    struct GraphVariableOptions
    {
        std::string           Name;
        std::string           Type;
        std::optional<bool>   IsTrue;
        std::optional<double> LessThan;
        std::optional<double> LessOrEqual;
        std::optional<double> EqualTo;
        std::optional<double> GreaterOrEqual;
        std::optional<double> GreaterThan;
    };

    struct KeywordCheckOptions
    {
        std::string              Subject;
        std::vector<std::string> Keywords;
    };

    struct PersonOptions
    {
        std::optional<bool> FirstPerson;
        std::optional<bool> ThirdPerson;
    };

    using PersonValue = std::variant<bool, PersonOptions>;

    struct ActorGraphOptions
    {
        std::optional<PersonValue> Player;
        std::optional<PersonValue> PowerArmor;
    };

    struct AnimationWhenOptions
    {
        std::optional<std::vector<KeywordCheckOptions>>  HasKeywords;
        std::optional<std::vector<KeywordCheckOptions>>  DoesNotHaveKeywords;
        std::optional<CompareOptions>                    CurrentLoadedAmmo;
        std::optional<CompareOptions>                    MagazinePercent;
        std::optional<CompareOptions>                    ReserveAmmo;
        std::optional<std::vector<std::string>>          AmmoTypes;
        std::optional<std::string>                       FireMode;
        std::optional<bool>                              IsAiming;
        std::optional<bool>                              IsSprinting;
        std::optional<bool>                              IsTacticalSprinting;
        std::optional<bool>                              IsSliding;
        std::optional<bool>                              IsSneaking;
        std::optional<bool>                              IsMoving;
        std::optional<bool>                              IsJumping;
        std::optional<bool>                              IsSwimming;
        std::optional<bool>                              IsInCombat;
        std::optional<std::vector<std::string>>          MovementDirection;
        std::optional<std::vector<PerkValue>>            HasPerks;
        std::optional<std::vector<std::string>>          HasMagicEffects;
        std::optional<std::vector<ActorValueOptions>>    ActorValues;
        std::optional<std::vector<GlobalOptions>>        Globals;
        std::optional<std::vector<GraphVariableOptions>> GraphVariables;
        std::optional<std::vector<std::string>>          MatchesConditionsOf;
        std::optional<double>                            Chance;
        std::optional<std::vector<AnimationWhenOptions>> AnyOf;
        std::optional<std::vector<AnimationWhenOptions>> NoneOf;
        std::optional<ActorGraphOptions>                 ActorGraph;
    };

    struct WeaponModeSetOptions
    {
        std::optional<std::string>              Name;
        std::optional<std::vector<std::string>> Parts;
        std::optional<AnimationWhenOptions>     When;
        std::optional<AnimationWhenOptions>     LeaveWhen;
        std::optional<std::vector<BoneOptions>> Bones;
    };

    struct WeaponGraphEventOptions
    {
        std::string                         Event;
        std::optional<AnimationWhenOptions> When;
    };

    struct WeaponModeClipOptions
    {
        std::optional<bool> FirstPerson;
        std::optional<bool> ThirdPerson;
        std::optional<bool> PowerArmor;
    };

    struct WeaponModeOptions
    {
        std::optional<std::vector<WeaponModeSetOptions>>         Modes;
        std::optional<std::variant<bool, WeaponModeClipOptions>> Animation;
        std::optional<float>                                     Blend;
    };

    struct RemovedFireModeOptions
    {
        std::optional<std::vector<BoneOptions>> AutoBones;
        std::optional<std::vector<BoneOptions>> SingleBones;
        std::optional<float>                    Blend;
    };

    struct AnimationVariantOptions
    {
        std::string                  File;
        std::optional<std::uint32_t> Weight;
    };

    using AnimationFileValue = std::variant<std::string, AnimationVariantOptions>;

    using AnimationWithValue = std::variant<std::string, std::vector<AnimationFileValue>>;

    struct AnimationOptions
    {
        std::string                         Replace;
        std::optional<AnimationWithValue>   With;
        std::optional<std::string>          VariantOrder;
        std::optional<bool>                 PickAgainEachLoop;
        std::optional<bool>                 RecheckWhilePlaying;
        std::optional<float>                BlendSeconds;
        std::optional<AnimationWhenOptions> When;
    };

    template <class Options>
    using FeatureValue = std::optional<std::variant<bool, Options>>;

    struct WeaponEntry
    {
        std::optional<std::string>     Plugin;
        std::optional<std::string>     Keyword;
        std::optional<std::string>     Weapon;
        std::optional<std::string>     FormList;
        FeatureValue<LoopOptions>      LoopedReload;
        FeatureValue<SprintOptions>    SprintTransitions;
        std::optional<bool>            SightedReload;
        FeatureValue<TacticalOptions>  TacticalReload;
        FeatureValue<ActionOptions>    Inspect;
        FeatureValue<AmmoCheckOptions> AmmoCheck;
        std::optional<bool>            SpecialAttack;
        FeatureValue<SlideLockOptions> SlideLock;
        std::optional<WeaponModeOptions> WeaponModeSwitch;
        std::optional<bool>            AimDownSight;
        FeatureValue<SlideOptions>     Slide;
        FeatureValue<FireLastOptions>  FireLast;
        std::optional<bool>            Overpenetration;
        std::optional<bool>            Ricochet;
        std::optional<bool>            InstantHit;
        std::optional<bool>            QuickReload;
        std::optional<bool>            BlockReload;

        std::optional<std::vector<WeaponGraphEventOptions>> WeaponGraphEvents;

        FeatureValue<ViewmodelInertiaOptions> ViewmodelInertia;
        FeatureValue<WallProximityOptions>    WallProximity;
        FeatureValue<HitReactionOptions>      HitReaction;

        std::optional<std::vector<AnimationOptions>> AnimationReplacements;

        FeatureValue<RemovedFireModeOptions> FireModeSwitch;
    };

    struct ConfigFile
    {
        std::vector<WeaponEntry> Entries;
    };

    struct ExclusionEntry
    {
        std::optional<std::string> Plugin;
        std::optional<std::string> Keyword;
        std::optional<std::string> Weapon;
        std::optional<std::string> FormList;
        std::vector<std::string>   Exclude;
    };

    struct ExclusionFile
    {
        std::vector<ExclusionEntry> Entries;
    };
}

template <>
struct glz::meta<LoopOptions>
{
    using T = LoopOptions;
    static constexpr auto value = object("delay", &T::Delay);
};

template <>
struct glz::meta<SprintOptions>
{
    using T = SprintOptions;
    static constexpr auto value = object("start", &T::Start, "stop", &T::Stop, "equip", &T::Equip, "tacticalStart", &T::TacticalStart, "tactical", &T::Tactical,
        "tacticalStop", &T::TacticalStop);
};

template <>
struct glz::meta<SlideOptions>
{
    using T = SlideOptions;
    static constexpr auto value = object("start", &T::Start, "loop", &T::Loop, "end", &T::End);
};

template <>
struct glz::meta<FireLastOptions>
{
    using T = FireLastOptions;
    static constexpr auto value = object("ready", &T::Ready, "sighted", &T::Sighted, "firstPerson", &T::FirstPerson, "thirdPerson", &T::ThirdPerson);
};

template <>
struct glz::meta<TacticalOptions>
{
    using T = TacticalOptions;
    static constexpr auto value = object("firstPerson", &T::FirstPerson, "thirdPerson", &T::ThirdPerson);
};

template <>
struct glz::meta<ActionOptions>
{
    using T = ActionOptions;
    static constexpr auto value = object("empty", &T::Empty);
};

template <>
struct glz::meta<AmmoCheckOptions>
{
    using T = AmmoCheckOptions;
    static constexpr auto value = object("empty", &T::Empty, "bone", &T::Bone);
};

template <>
struct glz::meta<BoneOptions>
{
    using T = BoneOptions;
    static constexpr auto value = object("name", &T::Name, "x", &T::X, "y", &T::Y, "z", &T::Z, "pitch", &T::Pitch, "yaw", &T::Yaw, "roll", &T::Roll);
};

template <>
struct glz::meta<SlideLockOptions>
{
    using T = SlideLockOptions;
    static constexpr auto value = object("bones", &T::Bones, "disableInEmptyReloads", &T::DisableInEmptyReloads, "disableInFireLast",
        &T::DisableInFireLast, "blendIn", &T::BlendIn, "blendOut", &T::BlendOut, "lockSound", &T::LockSound, "releaseSound", &T::ReleaseSound, "hideBones", &T::HideBones, "showBones",
        &T::ShowBones);
};

template <>
struct glz::meta<WeaponModeSetOptions>
{
    using T = WeaponModeSetOptions;
    static constexpr auto value = object("name", &T::Name, "parts", &T::Parts, "when", &T::When, "leaveWhen", &T::LeaveWhen, "bones", &T::Bones);
};

template <>
struct glz::meta<WeaponGraphEventOptions>
{
    using T = WeaponGraphEventOptions;
    static constexpr auto value = object("event", &T::Event, "when", &T::When);
};

template <>
struct glz::meta<WeaponModeClipOptions>
{
    using T = WeaponModeClipOptions;
    static constexpr auto value = object("firstPerson", &T::FirstPerson, "thirdPerson", &T::ThirdPerson, "powerArmor", &T::PowerArmor);
};

template <>
struct glz::meta<WeaponModeOptions>
{
    using T = WeaponModeOptions;
    static constexpr auto value = object("modes", &T::Modes, "animation", &T::Animation, "blend", &T::Blend);
};

template <>
struct glz::meta<RemovedFireModeOptions>
{
    using T = RemovedFireModeOptions;
    static constexpr auto value = object("autoBones", &T::AutoBones, "singleBones", &T::SingleBones, "blend", &T::Blend);
};

template <>
struct glz::meta<ViewmodelInertiaOptions>
{
    using T = ViewmodelInertiaOptions;
    static constexpr auto value = object("weight", &T::Weight, "lead", &T::Lead);
};

template <>
struct glz::meta<WallProximityOptions>
{
    using T = WallProximityOptions;
    static constexpr auto value = object("length", &T::Length);
};

template <>
struct glz::meta<HitReactionOptions>
{
    using T = HitReactionOptions;
    static constexpr auto value = object("strength", &T::Strength);
};

template <>
struct glz::meta<WeaponEntry>
{
    using T = WeaponEntry;
    static constexpr auto value = object("plugin", &T::Plugin, "keyword", &T::Keyword, "weapon", &T::Weapon, "formList", &T::FormList,
        "loopedReload", &T::LoopedReload,
        "sprintTransitions", &T::SprintTransitions, "sightedReload", &T::SightedReload, "tacticalReload", &T::TacticalReload,
        "inspect", &T::Inspect, "ammoCheck", &T::AmmoCheck, "specialAttack", &T::SpecialAttack, "slideLock", &T::SlideLock,
        "weaponModeSwitch", &T::WeaponModeSwitch, "fireModeSwitch", &T::FireModeSwitch, "aimDownSight", &T::AimDownSight, "slide", &T::Slide,
        "fireLast", &T::FireLast, "overpenetration", &T::Overpenetration, "ricochet", &T::Ricochet, "instantHit", &T::InstantHit,
        "quickReload", &T::QuickReload, "blockReload", &T::BlockReload, "weaponGraphEvents", &T::WeaponGraphEvents, "viewmodelInertia", &T::ViewmodelInertia, "wallProximity", &T::WallProximity, "hitReaction", &T::HitReaction,
        "animationReplacements", &T::AnimationReplacements);
};

template <>
struct glz::meta<CompareOptions>
{
    using T = CompareOptions;
    static constexpr auto value = object("lessThan", &T::LessThan, "lessOrEqual", &T::LessOrEqual, "equalTo", &T::EqualTo, "greaterOrEqual",
        &T::GreaterOrEqual, "greaterThan", &T::GreaterThan);
};

template <>
struct glz::meta<PerkOptions>
{
    using T = PerkOptions;
    static constexpr auto value = object("perk", &T::Perk, "minimumRank", &T::MinimumRank);
};

template <>
struct glz::meta<ActorValueOptions>
{
    using T = ActorValueOptions;
    static constexpr auto value = object("actorValue", &T::ActorValue, "lessThan", &T::LessThan, "lessOrEqual", &T::LessOrEqual, "equalTo",
        &T::EqualTo, "greaterOrEqual", &T::GreaterOrEqual, "greaterThan", &T::GreaterThan);
};

template <>
struct glz::meta<GlobalOptions>
{
    using T = GlobalOptions;
    static constexpr auto value = object("global", &T::Global, "lessThan", &T::LessThan, "lessOrEqual", &T::LessOrEqual, "equalTo", &T::EqualTo,
        "greaterOrEqual", &T::GreaterOrEqual, "greaterThan", &T::GreaterThan);
};

template <>
struct glz::meta<GraphVariableOptions>
{
    using T = GraphVariableOptions;
    static constexpr auto value = object("name", &T::Name, "type", &T::Type, "isTrue", &T::IsTrue, "lessThan", &T::LessThan, "lessOrEqual",
        &T::LessOrEqual, "equalTo", &T::EqualTo, "greaterOrEqual", &T::GreaterOrEqual, "greaterThan", &T::GreaterThan);
};

template <>
struct glz::meta<KeywordCheckOptions>
{
    using T = KeywordCheckOptions;
    static constexpr auto value = object("subject", &T::Subject, "keywords", &T::Keywords);
};

template <>
struct glz::meta<AnimationWhenOptions>
{
    using T = AnimationWhenOptions;
    static constexpr auto value = object("hasKeywords", &T::HasKeywords, "doesNotHaveKeywords", &T::DoesNotHaveKeywords, "currentLoadedAmmo",
        &T::CurrentLoadedAmmo, "magazinePercent", &T::MagazinePercent, "reserveAmmo", &T::ReserveAmmo, "ammoTypes", &T::AmmoTypes, "fireMode",
        &T::FireMode, "isAiming", &T::IsAiming, "isSprinting", &T::IsSprinting, "isTacticalSprinting", &T::IsTacticalSprinting, "isSliding", &T::IsSliding,
        "isSneaking", &T::IsSneaking, "isMoving", &T::IsMoving, "isJumping", &T::IsJumping, "isSwimming", &T::IsSwimming, "isInCombat", &T::IsInCombat,
        "movementDirection", &T::MovementDirection, "hasPerks", &T::HasPerks, "hasMagicEffects", &T::HasMagicEffects, "actorValues",
        &T::ActorValues, "globals", &T::Globals, "graphVariables", &T::GraphVariables, "matchesConditionsOf", &T::MatchesConditionsOf, "chance", &T::Chance, "anyOf",
        &T::AnyOf, "noneOf", &T::NoneOf, "actorGraph", &T::ActorGraph);
};

template <>
struct glz::meta<PersonOptions>
{
    using T = PersonOptions;
    static constexpr auto value = object("firstPerson", &T::FirstPerson, "thirdPerson", &T::ThirdPerson);
};

template <>
struct glz::meta<ActorGraphOptions>
{
    using T = ActorGraphOptions;
    static constexpr auto value = object("player", &T::Player, "powerArmor", &T::PowerArmor);
};

template <>
struct glz::meta<AnimationOptions>
{
    using T = AnimationOptions;
    static constexpr auto value = object("replace", &T::Replace, "with", &T::With, "variantOrder", &T::VariantOrder, "pickAgainEachLoop",
        &T::PickAgainEachLoop, "recheckWhilePlaying", &T::RecheckWhilePlaying, "blendSeconds", &T::BlendSeconds, "when", &T::When);
};

template <>
struct glz::meta<AnimationVariantOptions>
{
    using T = AnimationVariantOptions;
    static constexpr auto value = object("file", &T::File, "weight", &T::Weight);
};

template <>
struct glz::meta<ConfigFile>
{
    using T = ConfigFile;
    static constexpr auto value = object("entries", &T::Entries);
};

template <>
struct glz::meta<ExclusionEntry>
{
    using T = ExclusionEntry;
    static constexpr auto value = object("plugin", &T::Plugin, "keyword", &T::Keyword, "weapon", &T::Weapon, "formList", &T::FormList,
        "exclude", &T::Exclude);
};

template <>
struct glz::meta<ExclusionFile>
{
    using T = ExclusionFile;
    static constexpr auto value = object("entries", &T::Entries);
};

namespace
{
    constexpr auto ConfigFolder = "Data/F4SE/Plugins/MWB"sv;
    constexpr auto ExclusionFolder = "Data/F4SE/Plugins/MWB/Exclusions"sv;

    using WeaponConfig::Feature;

    constexpr std::array<std::pair<std::string_view, Feature>, 24> FeatureNames{ {
        { "loopedReload"sv, Feature::LoopedReload },
        { "sprintTransitions"sv, Feature::SprintTransitions },
        { "sightedReload"sv, Feature::SightedReload },
        { "tacticalReload"sv, Feature::TacticalReload },
        { "inspect"sv, Feature::Inspect },
        { "ammoCheck"sv, Feature::AmmoCheck },
        { "specialAttack"sv, Feature::SpecialAttack },
        { "slideLock"sv, Feature::SlideLock },
        { "weaponModeSwitch"sv, Feature::WeaponModeSwitch },
        { "bulletInChamber"sv, Feature::BulletInChamber },
        { "dropUnspentAmmo"sv, Feature::DropUnspentAmmo },
        { "aimDownSight"sv, Feature::AimDownSight },
        { "manualReload"sv, Feature::ManualReload },
        { "slide"sv, Feature::Slide },
        { "fireLast"sv, Feature::FireLast },
        { "overpenetration"sv, Feature::Overpenetration },
        { "ricochet"sv, Feature::Ricochet },
        { "instantHit"sv, Feature::InstantHit },
        { "quickReload"sv, Feature::QuickReload },
        { "viewmodelInertia"sv, Feature::ViewmodelInertia },
        { "wallProximity"sv, Feature::WallProximity },
        { "hitReaction"sv, Feature::HitReaction },
        { "blockReload"sv, Feature::BlockReload },
        { "weaponGraphEvents"sv, Feature::WeaponGraphEvents },
    } };

    constexpr glz::opts ReadOptions{ .comments = true };

    constexpr auto UTF8BOM = "\xEF\xBB\xBF"sv;

    using WeaponConfig::ActionRule;
    using WeaponConfig::BoneOffset;
    using WeaponConfig::FireLastRule;
    using WeaponConfig::WeaponGraphEventsRule;
    using WeaponConfig::WeaponModeRule;
    using WeaponConfig::LoopRule;
    using WeaponConfig::SightedRule;
    using WeaponConfig::SlideLockRule;
    using WeaponConfig::ViewmodelInertiaRule;
    using WeaponConfig::WallProximityRule;
    using WeaponConfig::HitReactionRule;
    using WeaponConfig::SlideRule;
    using WeaponConfig::SprintRule;
    using WeaponConfig::TacticalRule;

    template <class Visitor>
    bool AnyListForm(const RE::BGSListForm& List, Visitor&& Visit)
    {
        for (const auto Form : List.arrayOfForms)
        {
            if (Form && Visit(*Form))
                return true;
        }

        if (List.scriptAddedTempForms)
        {
            for (const auto AddedFormID : *List.scriptAddedTempForms)
            {
                const auto Form = RE::TESForm::GetFormByID(AddedFormID);

                if (Form && Visit(*Form))
                    return true;
            }
        }

        return false;
    }

    [[nodiscard]] bool ListHasWeapon(const RE::BGSListForm& List, const RE::TESObjectWEAP* Base)
    {
        return AnyListForm(List, [&](const RE::TESForm& Form) { return &Form == Base; });
    }

    [[nodiscard]] bool ListHasKeywordOf(const RE::BGSListForm& List, RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance)
    {
        return AnyListForm(List, [&](const RE::TESForm& Form)
        {
            const auto Keyword = Form.As<RE::BGSKeyword>();

            return Keyword && Base->HasKeyword(Keyword, Instance);
        });
    }

    struct RuleSource
    {
        const void*              Form{ nullptr };
        WeaponConfig::SourceKind Kind{ WeaponConfig::SourceKind::None };
        std::string              File;
        std::string              Name;
    };

    template <class Rule>
    struct RuleList
    {
        std::vector<std::pair<const RE::BGSKeyword*, Rule>>    Keywords;
        std::vector<std::pair<const RE::TESObjectWEAP*, Rule>> Weapons;
        std::vector<std::pair<const RE::BGSListForm*, Rule>>   FormLists;
        std::vector<RuleSource>                                Sources;

        void clear()
        {
            Keywords.clear();
            Weapons.clear();
            FormLists.clear();
            Sources.clear();
        }

        [[nodiscard]] const void* MatchForm(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance) const
        {
            if (!Base)
                return nullptr;

            for (const auto& Entry : Weapons)
            {
                if (Entry.first == Base)
                    return Entry.first;
            }

            for (const auto& Entry : FormLists)
            {
                if (ListHasWeapon(*Entry.first, Base))
                    return Entry.first;
            }

            for (const auto& Entry : Keywords)
            {
                if (Base->HasKeyword(Entry.first, Instance))
                    return Entry.first;
            }

            for (const auto& Entry : FormLists)
            {
                if (ListHasKeywordOf(*Entry.first, Base, Instance))
                    return Entry.first;
            }

            return nullptr;
        }

        [[nodiscard]] RuleSource SourceOf(const void* Form) const
        {
            const auto Known = std::ranges::find(Sources, Form, &RuleSource::Form);

            return Known != Sources.end() ? *Known : RuleSource{ .Form = Form };
        }

        [[nodiscard]] std::size_t size() const
        {
            return Keywords.size() + Weapons.size() + FormLists.size();
        }

        [[nodiscard]] std::optional<Rule> MatchWeapon(const RE::TESObjectWEAP* Base) const
        {
            for (const auto& [Weapon, WeaponRule] : Weapons)
            {
                if (Weapon == Base)
                    return WeaponRule;
            }

            for (const auto& [List, ListRule] : FormLists)
            {
                if (ListHasWeapon(*List, Base))
                    return ListRule;
            }

            return std::nullopt;
        }

        template <class Visitor>
        void VisitKeywordMatches(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance, Visitor&& Visit) const
        {
            for (const auto& [Keyword, KeywordRule] : Keywords)
            {
                if (Base->HasKeyword(Keyword, Instance) && Visit(KeywordRule))
                    return;
            }

            for (const auto& [List, ListRule] : FormLists)
            {
                if (ListHasKeywordOf(*List, Base, Instance) && Visit(ListRule))
                    return;
            }
        }

        [[nodiscard]] std::optional<Rule> Match(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance) const
        {
            if (!Base)
                return std::nullopt;

            if (auto WeaponRule = MatchWeapon(Base))
                return WeaponRule;

            std::optional<Rule> KeywordRule;

            VisitKeywordMatches(Base, Instance, [&](const Rule& Found)
            {
                KeywordRule = Found;
                return true;
            });

            return KeywordRule;
        }
    };

    RuleList<LoopRule>      LoopRules;
    RuleList<SprintRule>    SprintRules;
    RuleList<SightedRule>   SightedRules;
    RuleList<TacticalRule>  TacticalRules;
    RuleList<ActionRule>    InspectRules;
    RuleList<ActionRule>    AmmoCheckRules;
    RuleList<SightedRule>   SpecialAttackRules;
    RuleList<SlideLockRule> SlideLockRules;
    RuleList<WeaponModeRule>  WeaponModeRules;

    std::vector<WeaponConfig::WeaponModeList> WeaponModeListsRead;

    RuleList<WeaponGraphEventsRule> WeaponGraphEventRules;

    std::vector<WeaponConfig::WeaponGraphEventList> WeaponGraphEventListsRead;

    RuleList<SightedRule>   AimDownSightRules;
    RuleList<SlideRule>     SlideRules;
    RuleList<FireLastRule>  FireLastRules;
    RuleList<SightedRule>   OverpenetrationRules;
    RuleList<SightedRule>   RicochetRules;
    RuleList<SightedRule>   InstantHitRules;
    RuleList<SightedRule>   QuickReloadRules;
    RuleList<SightedRule>   BlockReloadRules;

    RuleList<ViewmodelInertiaRule> ViewmodelInertiaRules;
    RuleList<WallProximityRule>    WallProximityRules;
    RuleList<HitReactionRule>      HitReactionRules;

    std::array<RuleList<SightedRule>, static_cast<std::size_t>(Feature::Count)> ExclusionRules;

    struct AnimationTarget
    {
        const RE::TESObjectWEAP* Weapon{ nullptr };
        const RE::BGSListForm*   List{ nullptr };
        const RE::BGSKeyword*    Keyword{ nullptr };
    };

    std::vector<WeaponConfig::AnimationRule> AnimationRuleList;
    std::vector<AnimationTarget>             AnimationTargets;
    std::vector<std::string>                 SkippedAnimationList;

    constexpr int AnimationPassCount = 5;

    std::shared_mutex                                                            PlayerLock;
    std::array<RuleList<SightedRule>, static_cast<std::size_t>(Feature::Count)> PlayerExclusionRules;
    std::vector<WeaponConfig::PlayerExclusion>                                   PlayerData;
    std::atomic<std::uint32_t>                                                   ConfigGeneration{ 0 };

    [[nodiscard]] bool IsExcluded(Feature TargetFeature, RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance)
    {
        const auto Index = static_cast<std::size_t>(TargetFeature);

        if (ExclusionRules[Index].Match(Base, Instance))
            return true;

        std::shared_lock Lock{ PlayerLock };

        return PlayerExclusionRules[Index].Match(Base, Instance).has_value();
    }

    template <class Rule>
    [[nodiscard]] std::optional<Rule> MatchUnlessExcluded(const RuleList<Rule>& List, Feature TargetFeature, RE::TESObjectWEAP* Base,
        const RE::TESObjectWEAP::InstanceData* Instance)
    {
        return IsExcluded(TargetFeature, Base, Instance) ? std::nullopt : List.Match(Base, Instance);
    }

    [[nodiscard]] bool IsFormID(std::string_view Text)
    {
        return Text.starts_with("0x"sv) || Text.starts_with("0X"sv);
    }

    [[nodiscard]] std::optional<std::uint32_t> ParseHex(std::string_view Text)
    {
        Text.remove_prefix(2);

        std::uint32_t Value = 0;
        const auto [End, Error] = std::from_chars(Text.data(), Text.data() + Text.size(), Value, 16);

        if (Text.empty() || Error != std::errc{} || End != Text.data() + Text.size())
            return std::nullopt;

        return Value;
    }

    [[nodiscard]] bool IsLoaded(std::string_view Plugin)
    {
        const auto DataHandler = RE::TESDataHandler::GetSingleton();

        return DataHandler && DataHandler->LookupModByName(Plugin);
    }

    [[nodiscard]] RE::TESForm* LookupForm(std::string_view Plugin, std::uint32_t FormID)
    {
        const auto DataHandler = RE::TESDataHandler::GetSingleton();
        const auto File = DataHandler ? DataHandler->LookupModByName(Plugin) : nullptr;

        if (!File || File->compileIndex == 0xFF)
            return nullptr;

        const bool IsLight = File->compileIndex == 0xFE;
        const auto ResolvedFormID = IsLight ?
            (0xFEu << 24) | (static_cast<std::uint32_t>(File->smallFileCompileIndex) << 12) | (FormID & 0xFFF) :
            (static_cast<std::uint32_t>(File->compileIndex) << 24) | (FormID & 0xFFFFFF);

        return RE::TESForm::GetFormByID(ResolvedFormID);
    }

    template <class T>
    [[nodiscard]] const T* LookupFormID(const std::optional<std::string>& Plugin, std::string_view ID, std::string_view Kind, std::string_view Where)
    {
        if (!Plugin)
        {
            REX::WARN("  {}: FormID {} needs \"plugin\"", Where, ID);
            return nullptr;
        }

        const auto ParsedFormID = ParseHex(ID);

        if (!ParsedFormID)
        {
            REX::WARN("  {}: '{}' is not a hexadecimal FormID", Where, ID);
            return nullptr;
        }

        const auto Form = LookupForm(*Plugin, *ParsedFormID);

        if (!Form)
        {
            REX::WARN("  {}: no form {:X} in '{}'", Where, *ParsedFormID, *Plugin);
            return nullptr;
        }

        const auto Typed = Form->As<T>();

        if (!Typed)
            REX::WARN("  {}: {:08X} is not a {}", Where, Form->GetFormID(), Kind);

        return Typed;
    }

    [[nodiscard]] const RE::BGSKeyword* FindKeywordID(const std::optional<std::string>& Plugin, const std::string& ID, std::string_view Where)
    {
        if (IsFormID(ID))
            return LookupFormID<RE::BGSKeyword>(Plugin, ID, "keyword", Where);

        const auto Keyword = RE::TESForm::GetFormByEditorID<RE::BGSKeyword>(ID);

        if (!Keyword)
            REX::WARN("  {}: no keyword with editor ID '{}'", Where, ID);

        return Keyword;
    }

    template <class Entry>
    [[nodiscard]] const RE::BGSKeyword* FindKeyword(const Entry& FormEntry, std::string_view Where)
    {
        return FindKeywordID(FormEntry.Plugin, *FormEntry.Keyword, Where);
    }

    template <class Entry>
    [[nodiscard]] const RE::TESObjectWEAP* FindWeapon(const Entry& FormEntry, std::string_view Where)
    {
        const std::string& ID = *FormEntry.Weapon;

        if (!IsFormID(ID))
        {
            REX::WARN("  {}: weapon '{}' needs a FormID starting with \"0x\": the game drops weapon editor IDs", Where, ID);
            return nullptr;
        }

        return LookupFormID<RE::TESObjectWEAP>(FormEntry.Plugin, ID, "weapon", Where);
    }

    template <class Entry>
    [[nodiscard]] const RE::BGSListForm* FindFormList(const Entry& FormEntry, std::string_view Where)
    {
        const std::string& ID = *FormEntry.FormList;

        if (!IsFormID(ID))
        {
            REX::WARN("  {}: form list '{}' needs a FormID starting with \"0x\": the game drops form list editor IDs", Where, ID);
            return nullptr;
        }

        const auto List = LookupFormID<RE::BGSListForm>(FormEntry.Plugin, ID, "form list", Where);

        if (!List)
            return nullptr;

        std::size_t Weapons = 0;
        std::size_t Keywords = 0;
        std::size_t Ignored = 0;

        AnyListForm(*List, [&](const RE::TESForm& Form)
        {
            if (Form.Is<RE::TESObjectWEAP>())
                ++Weapons;
            else if (Form.Is<RE::BGSKeyword>())
                ++Keywords;
            else
                ++Ignored;

            return false;
        });

        REX::INFO("  {}: form list {:08X} holds {} weapon(s) and {} keyword(s){}", Where, List->GetFormID(), Weapons, Keywords,
            Ignored ? std::format("; {} other item(s) ignored", Ignored) : std::string{});

        return List;
    }

    template <class Entry>
    [[nodiscard]] bool HasOneForm(const Entry& FormEntry, std::string_view Where)
    {
        const int Count = FormEntry.Keyword.has_value() + FormEntry.Weapon.has_value() + FormEntry.FormList.has_value();

        if (Count != 1)
            REX::WARN("  {}: needs one of \"keyword\", \"weapon\" or \"formList\"", Where);

        return Count == 1;
    }

    template <class Entry, class Visitor>
    void VisitEntryForm(const Entry& FormEntry, std::string_view Where, Visitor&& Visit)
    {
        if (FormEntry.Keyword)
        {
            if (const auto Keyword = FindKeyword(FormEntry, Where))
                Visit(Keyword);
        }
        else if (FormEntry.Weapon)
        {
            if (const auto Weapon = FindWeapon(FormEntry, Where))
                Visit(Weapon);
        }
        else if (const auto List = FindFormList(FormEntry, Where))
        {
            Visit(List);
        }
    }

    [[nodiscard]] std::optional<LoopRule> MakeRule(const LoopOptions& Options, std::string_view Where)
    {
        if (Options.Delay && *Options.Delay < 0.0f)
        {
            REX::WARN("  {}: delay {} is not a number of seconds >= 0", Where, *Options.Delay);
            return std::nullopt;
        }

        return LoopRule{ .Delay = Options.Delay };
    }

    [[nodiscard]] std::optional<SprintRule> MakeRule(const SprintOptions& Options, std::string_view Where)
    {
        const SprintRule Rule{
            .Start = Options.Start.value_or(true),
            .Stop = Options.Stop.value_or(true),
            .Equip = Options.Equip.value_or(false),
            .TacticalStart = Options.TacticalStart.value_or(false),
            .Tactical = Options.Tactical.value_or(false),
            .TacticalStop = Options.TacticalStop.value_or(false),
        };

        if (Rule == SprintRule{ .Start = false, .Stop = false })
        {
            REX::WARN("  {}: every clip is off, it does nothing", Where);
            return std::nullopt;
        }

        return Rule;
    }

    [[nodiscard]] std::optional<SlideRule> MakeRule(const SlideOptions& Options, std::string_view Where)
    {
        const SlideRule Rule{ .Start = Options.Start.value_or(true), .Loop = Options.Loop.value_or(false), .End = Options.End.value_or(false) };

        if (!Rule.Start && !Rule.Loop && !Rule.End)
        {
            REX::WARN("  {}: every clip is off, it does nothing", Where);
            return std::nullopt;
        }

        return Rule;
    }

    [[nodiscard]] std::optional<FireLastRule> MakeRule(const FireLastOptions& Options, std::string_view Where)
    {
        const FireLastRule Rule{ .Ready = Options.Ready.value_or(true),
                                 .Sighted = Options.Sighted.value_or(true),
                                 .FirstPerson = Options.FirstPerson.value_or(true),
                                 .ThirdPerson = Options.ThirdPerson.value_or(false) };

        if (!Rule.Ready && !Rule.Sighted)
        {
            REX::WARN("  {}: \"ready\" and \"sighted\" both false, it does nothing", Where);
            return std::nullopt;
        }

        if (!Rule.FirstPerson && !Rule.ThirdPerson)
        {
            REX::WARN("  {}: \"firstPerson\" and \"thirdPerson\" both false, it does nothing", Where);
            return std::nullopt;
        }

        return Rule;
    }

    [[nodiscard]] std::optional<TacticalRule> MakeRule(const TacticalOptions& Options, std::string_view Where)
    {
        const TacticalRule Rule{ .FirstPerson = Options.FirstPerson.value_or(true), .ThirdPerson = Options.ThirdPerson.value_or(false) };

        if (!Rule.FirstPerson && !Rule.ThirdPerson)
        {
            REX::WARN("  {}: \"firstPerson\" and \"thirdPerson\" both false, it does nothing", Where);
            return std::nullopt;
        }

        return Rule;
    }

    [[nodiscard]] std::optional<std::vector<BoneOffset>> MakeBones(const std::vector<BoneOptions>& BoneList, std::string_view Key, std::string_view Where)
    {
        std::vector<BoneOffset> Bones;

        for (std::size_t i = 0; i < BoneList.size(); ++i)
        {
            const auto& Bone = BoneList[i];

            if (Bone.Name.empty())
            {
                REX::WARN("  {}: {}[{}] needs \"name\"", Where, Key, i);
                return std::nullopt;
            }

            RE::BSFixedString CaseInsensitiveName{ Bone.Name };

            if (std::ranges::any_of(Bones, [&](const auto& Known) { return Known.Name == CaseInsensitiveName; }))
            {
                REX::WARN("  {}: bone '{}' listed twice in {}", Where, Bone.Name, Key);
                return std::nullopt;
            }

            Bones.push_back({ std::move(CaseInsensitiveName), { Bone.X.value_or(0.0f), Bone.Y.value_or(0.0f), Bone.Z.value_or(0.0f) },
                { Bone.Pitch.value_or(0.0f), Bone.Roll.value_or(0.0f), Bone.Yaw.value_or(0.0f) } });
        }

        return Bones;
    }

    [[nodiscard]] const RE::BGSSoundDescriptorForm* FindSound(const std::optional<std::string>& EntryPlugin, std::string_view Reference, std::string_view Key,
        std::string_view Where)
    {
        const auto KeyWhere = std::format("{} {}", Where, Key);

        if (Reference.empty())
        {
            REX::WARN("  {}: empty sound", KeyWhere);
            return nullptr;
        }

        if (const auto Separator = Reference.find('|'); Separator != std::string_view::npos)
        {
            const std::optional<std::string> Plugin{ std::string{ Reference.substr(0, Separator) } };
            const auto                       ID = Reference.substr(Separator + 1);

            if (!IsFormID(ID))
            {
                REX::WARN("  {}: '{}' needs a FormID starting with \"0x\" after the '|'", KeyWhere, Reference);
                return nullptr;
            }

            return LookupFormID<RE::BGSSoundDescriptorForm>(Plugin, ID, "sound descriptor", KeyWhere);
        }

        if (IsFormID(Reference))
            return LookupFormID<RE::BGSSoundDescriptorForm>(EntryPlugin, Reference, "sound descriptor", KeyWhere);

        const auto Sound = RE::TESForm::GetFormByEditorID<RE::BGSSoundDescriptorForm>(Reference);

        if (!Sound)
            REX::WARN("  {}: no sound descriptor with editor ID '{}'", KeyWhere, Reference);

        return Sound;
    }

    [[nodiscard]] std::optional<std::vector<RE::BSFixedString>> MakeNodeNames(const std::vector<std::string>& Names, std::string_view Key, std::string_view Where)
    {
        std::vector<RE::BSFixedString> Nodes;

        for (const auto& Name : Names)
        {
            if (Name.empty())
            {
                REX::WARN("  {}: empty name in {}", Where, Key);
                return std::nullopt;
            }

            RE::BSFixedString CaseInsensitiveName{ Name };

            if (std::ranges::find(Nodes, CaseInsensitiveName) != Nodes.end())
            {
                REX::WARN("  {}: '{}' listed twice in {}", Where, Name, Key);
                return std::nullopt;
            }

            Nodes.push_back(std::move(CaseInsensitiveName));
        }

        return Nodes;
    }

    [[nodiscard]] std::optional<SlideLockRule> MakeRule(const SlideLockOptions& Options, const std::optional<std::string>& Plugin, std::string_view Where)
    {
        if (!Options.Bones || Options.Bones->empty())
        {
            REX::WARN("  {}: needs \"bones\", the list of bones to move", Where);
            return std::nullopt;
        }

        for (const auto [Key, Value] : { std::pair{ "blendIn"sv, Options.BlendIn }, std::pair{ "blendOut"sv, Options.BlendOut } })
        {
            if (Value && *Value < 0.0f)
            {
                REX::WARN("  {}: {} {} is not a number of seconds >= 0", Where, Key, *Value);
                return std::nullopt;
            }
        }

        auto Bones = MakeBones(*Options.Bones, "bones"sv, Where);

        if (!Bones)
            return std::nullopt;

        SlideLockRule Rule{ .Bones = std::move(*Bones),
            .DisableInEmptyReloads = Options.DisableInEmptyReloads.value_or(false),
            .DisableInFireLast = Options.DisableInFireLast.value_or(false),
            .BlendIn = Options.BlendIn.value_or(0.0f),
            .BlendOut = Options.BlendOut.value_or(0.0f) };

        for (const auto& [Key, Source, Target] : { std::tuple{ "lockSound"sv, &Options.LockSound, &Rule.LockSound },
                 std::tuple{ "releaseSound"sv, &Options.ReleaseSound, &Rule.ReleaseSound } })
        {
            if (!*Source)
                continue;

            *Target = FindSound(Plugin, **Source, Key, Where);

            if (!*Target)
                return std::nullopt;
        }

        for (const auto& [Key, Source, Target] : { std::tuple{ "hideBones"sv, &Options.HideBones, &Rule.HideNodes },
                 std::tuple{ "showBones"sv, &Options.ShowBones, &Rule.ShowNodes } })
        {
            if (!*Source)
                continue;

            auto Made = MakeNodeNames(**Source, Key, Where);

            if (!Made)
                return std::nullopt;

            *Target = std::move(*Made);
        }

        for (const auto& Hidden : Rule.HideNodes)
        {
            if (std::ranges::find(Rule.ShowNodes, Hidden) != Rule.ShowNodes.end())
            {
                REX::WARN("  {}: '{}' is in both hideBones and showBones", Where, Hidden.c_str());
                return std::nullopt;
            }
        }

        return Rule;
    }

    [[nodiscard]] std::string Describe(const LoopRule& Rule)
    {
        return Rule.Delay ? std::format(", delay {:.3f}s", *Rule.Delay) : std::string{};
    }

    [[nodiscard]] std::string Describe(const SprintRule& Rule)
    {
        const auto OnOff = [](bool Value) { return Value ? "on" : "off"; };

        return std::format(", start {}, stop {}, equip {}, tactical start {}, tactical {}, tactical stop {}", OnOff(Rule.Start), OnOff(Rule.Stop),
            OnOff(Rule.Equip), OnOff(Rule.TacticalStart), OnOff(Rule.Tactical), OnOff(Rule.TacticalStop));
    }

    [[nodiscard]] std::string Describe(const SlideRule& Rule)
    {
        const auto OnOff = [](bool Value) { return Value ? "on" : "off"; };

        return std::format(", start {}, loop {}, end {}", OnOff(Rule.Start), OnOff(Rule.Loop), OnOff(Rule.End));
    }

    [[nodiscard]] std::string Describe(const FireLastRule& Rule)
    {
        const auto OnOff = [](bool Value) { return Value ? "on" : "off"; };

        return std::format(", ready {}, sighted {}, first person {}, third person {}", OnOff(Rule.Ready), OnOff(Rule.Sighted), OnOff(Rule.FirstPerson),
                           OnOff(Rule.ThirdPerson));
    }

    [[nodiscard]] std::string Describe(const SightedRule&)
    {
        return {};
    }

    [[nodiscard]] ActionRule MakeRule(const AmmoCheckOptions& Options, std::string_view Where)
    {
        ActionRule Rule{ .Empty = Options.Empty.value_or(false) };

        if (Options.Bone)
        {
            if (Options.Bone->empty())
                REX::WARN("  {}: \"bone\" is empty; the default bone is used", Where);
            else
                Rule.Bone = *Options.Bone;
        }

        return Rule;
    }

    [[nodiscard]] std::string Describe(const ActionRule& Rule)
    {
        auto Text = Rule.Empty ? ", empty clip"s : std::string{};

        if (!Rule.Bone.empty())
            Text += std::format(", display at {}", Rule.Bone.c_str());

        return Text;
    }

    [[nodiscard]] std::string Describe(const TacticalRule& Rule)
    {
        return Rule.FirstPerson && Rule.ThirdPerson ? ", first and third person"s :
               Rule.ThirdPerson                     ? ", third person only"s :
                                                      std::string{};
    }

    [[nodiscard]] std::string DescribeBones(const std::vector<BoneOffset>& Bones, std::string_view Key)
    {
        std::string Text;

        for (const auto& Bone : Bones)
        {
            Text += std::format("{}{} ({}, {}, {}; pitch {}, roll {}, yaw {})", Text.empty() ? std::format(", {} ", Key) : ", "s, Bone.Name.c_str(),
                Bone.Offset[0], Bone.Offset[1], Bone.Offset[2], Bone.Rotation[0], Bone.Rotation[1], Bone.Rotation[2]);
        }

        return Text;
    }

    [[nodiscard]] std::string DescribeNodes(const std::vector<RE::BSFixedString>& Nodes, std::string_view Key)
    {
        std::string Text;

        for (const auto& Node : Nodes)
            Text += std::format("{}{}", Text.empty() ? std::format(", {} ", Key) : ", "s, Node.c_str());

        return Text;
    }

    [[nodiscard]] std::string Describe(const SlideLockRule& Rule)
    {
        const auto Sound = [](std::string_view Key, const RE::BGSSoundDescriptorForm* Form)
        {
            return Form ? std::format(", {} {:08X}", Key, Form->GetFormID()) : std::string{};
        };

        return std::format("{}{}{}, blend in {:.3f}s, out {:.3f}s{}{}{}{}", DescribeBones(Rule.Bones, "bones"sv),
            Rule.DisableInEmptyReloads ? ", off in empty reloads" : "", Rule.DisableInFireLast ? ", off in the last shot" : "", Rule.BlendIn, Rule.BlendOut, Sound("lock sound"sv, Rule.LockSound),
            Sound("release sound"sv, Rule.ReleaseSound), DescribeNodes(Rule.HideNodes, "hides"sv), DescribeNodes(Rule.ShowNodes, "shows"sv));
    }

    constexpr float LightestWeight = 0.25f;
    constexpr float HeaviestWeight = 4.0f;

    [[nodiscard]] std::optional<ViewmodelInertiaRule> MakeRule(const ViewmodelInertiaOptions& Options, std::string_view Where)
    {
        const ViewmodelInertiaRule Rule{ .Weight = Options.Weight.value_or(1.0f), .Lead = Options.Lead };

        if (Rule.Weight < LightestWeight || Rule.Weight > HeaviestWeight)
        {
            REX::WARN("  {}: weight {} is not between {} and {}", Where, Rule.Weight, LightestWeight, HeaviestWeight);
            return std::nullopt;
        }

        return Rule;
    }

    [[nodiscard]] std::string Describe(const ViewmodelInertiaRule& Rule)
    {
        return std::format(", weight {:.2f}{}", Rule.Weight, !Rule.Lead ? "" : *Rule.Lead ? ", leads" : ", lags");
    }

    constexpr float LongestWeapon = 150.0f;

    [[nodiscard]] std::optional<WallProximityRule> MakeRule(const WallProximityOptions& Options, std::string_view Where)
    {
        if (Options.Length && (*Options.Length < 0.0f || *Options.Length > LongestWeapon))
        {
            REX::WARN("  {}: length {} is not between 0 and {}", Where, *Options.Length, LongestWeapon);
            return std::nullopt;
        }

        return WallProximityRule{ .Length = Options.Length };
    }

    [[nodiscard]] std::string Describe(const WallProximityRule& Rule)
    {
        return Rule.Length ? std::format(", length {:.1f}", *Rule.Length) : ", measured length"s;
    }

    constexpr float StrongestReaction = 4.0f;

    [[nodiscard]] std::optional<HitReactionRule> MakeRule(const HitReactionOptions& Options, std::string_view Where)
    {
        const HitReactionRule Rule{ .Strength = Options.Strength.value_or(1.0f) };

        if (Rule.Strength < 0.0f || Rule.Strength > StrongestReaction)
        {
            REX::WARN("  {}: strength {} is not between 0 and {}", Where, Rule.Strength, StrongestReaction);
            return std::nullopt;
        }

        return Rule;
    }

    [[nodiscard]] std::string Describe(const HitReactionRule& Rule)
    {
        return std::format(", strength {:.2f}", Rule.Strength);
    }

    [[nodiscard]] std::string Describe(const WeaponModeRule& Rule)
    {
        return std::format(", {} modes{}", Rule.Modes->size(), Rule.AnimatedGraphs == 0 ? ", no animation" : "");
    }

    [[nodiscard]] std::string Describe(const WeaponGraphEventsRule& Rule)
    {
        return std::format(", {} events", Rule.Events->size());
    }

    template <class Options>
    [[nodiscard]] std::optional<Options> Resolve(const FeatureValue<Options>& Value)
    {
        if (!Value)
            return std::nullopt;

        if (const auto On = std::get_if<bool>(&*Value))
            return *On ? std::optional<Options>{ Options{} } : std::nullopt;

        return std::get<Options>(*Value);
    }

    template <class T, class Rule>
    bool AddRule(std::vector<std::pair<const T*, Rule>>& List, const T* Form, const Rule& NewRule, std::string_view Kind, std::string_view Where)
    {
        const auto Known = std::ranges::find(List, Form, &std::pair<const T*, Rule>::first);

        if (Known != List.end())
        {
            REX::INFO("  {}: {} {:08X} already listed, ignored here", Where, Kind, Form->GetFormID());
            return false;
        }

        List.emplace_back(Form, NewRule);
        REX::INFO("  {}: {} {:08X}{}", Where, Kind, Form->GetFormID(), Describe(NewRule));

        return true;
    }

    [[nodiscard]] std::string FormName(const RE::TESForm& Form)
    {
        if (Form.Is<RE::BGSKeyword>())
        {
            const auto EditorID = Form.GetFormEditorID();

            if (EditorID && *EditorID)
                return EditorID;
        }
        else if (Form.Is<RE::TESObjectWEAP>())
        {
            const auto Name = RE::TESFullName::GetFullName(Form);

            if (!Name.empty())
                return std::string{ Name };
        }

        return std::format("{:08X}", Form.GetFormID());
    }

    [[nodiscard]] std::string_view FileOf(std::string_view Where)
    {
        return Where.substr(0, Where.find(" entries["sv));
    }

    template <class T, class Rule>
    void AddRule(RuleList<Rule>& List, const T* Form, const Rule& NewRule, std::string_view Where)
    {
        using WeaponConfig::SourceKind;

        bool       Added = false;
        SourceKind Kind = SourceKind::Weapon;

        if constexpr (std::is_same_v<T, RE::BGSKeyword>)
        {
            Added = AddRule(List.Keywords, Form, NewRule, "keyword", Where);
            Kind = SourceKind::Keyword;
        }
        else if constexpr (std::is_same_v<T, RE::BGSListForm>)
        {
            Added = AddRule(List.FormLists, Form, NewRule, "form list", Where);
            Kind = SourceKind::FormList;
        }
        else
        {
            Added = AddRule(List.Weapons, Form, NewRule, "weapon", Where);
        }

        if (Added)
            List.Sources.push_back({ .Form = Form, .Kind = Kind, .File = std::string{ FileOf(Where) }, .Name = FormName(*Form) });
    }

    [[nodiscard]] std::string LowerText(std::string_view Text)
    {
        std::string Result{ Text };
        std::ranges::transform(Result, Result.begin(), [](unsigned char Character) { return static_cast<char>(std::tolower(Character)); });

        return Result;
    }

    [[nodiscard]] std::string ClipStem(std::string_view Clip)
    {
        if (const auto Slash = Clip.find_last_of("\\/"); Slash != std::string_view::npos)
            Clip.remove_prefix(Slash + 1);

        if (const auto Dot = Clip.find_last_of('.'); Dot != std::string_view::npos)
            Clip = Clip.substr(0, Dot);

        return LowerText(Clip);
    }

    [[nodiscard]] bool FindKeywords(const std::vector<std::string>& IDs, const std::optional<std::string>& Plugin, std::string_view Where,
        std::vector<const RE::BGSKeyword*>& Out)
    {
        for (const auto& ID : IDs)
        {
            const auto Keyword = FindKeywordID(Plugin, ID, Where);

            if (!Keyword)
                return false;

            Out.push_back(Keyword);
        }

        return true;
    }

    [[nodiscard]] bool AddKeywordChecks(const std::optional<std::vector<KeywordCheckOptions>>& Checks, std::string_view Key, const std::optional<std::string>& Plugin,
        std::string_view Where, std::vector<const RE::BGSKeyword*>& Weapon, std::vector<const RE::BGSKeyword*>& Actor)
    {
        if (!Checks)
            return true;

        for (const auto& Check : *Checks)
        {
            const auto Subject = LowerText(Check.Subject);
            auto*      Out = Subject == "weapon"sv ? &Weapon : Subject == "actor"sv ? &Actor : nullptr;

            if (!Out)
            {
                REX::WARN("  {}: \"{}\" needs \"subject\": \"weapon\" or \"actor\" (got '{}')", Where, Key, Check.Subject);
                return false;
            }

            if (Check.Keywords.empty())
            {
                REX::WARN("  {}: \"{}\" has a \"{}\" item without keywords", Where, Key, Check.Subject);
                return false;
            }

            if (!FindKeywords(Check.Keywords, Plugin, Where, *Out))
            {
                REX::WARN("  {}: a keyword in \"{}\" was not found", Where, Key);
                return false;
            }
        }

        return true;
    }

    [[nodiscard]] CompareOptions ComparisonsOf(const auto& Options)
    {
        return { .LessThan = Options.LessThan, .LessOrEqual = Options.LessOrEqual, .EqualTo = Options.EqualTo, .GreaterOrEqual = Options.GreaterOrEqual,
            .GreaterThan = Options.GreaterThan };
    }

    [[nodiscard]] bool ReadComparisons(const CompareOptions& Options, std::string_view Key, std::string_view Where, std::optional<double> Lowest,
        std::vector<WeaponConfig::Comparison>& Out)
    {
        using Kind = WeaponConfig::Comparison::Kind;

        const std::array<std::pair<std::optional<double>, Kind>, 5> Items{ { { Options.LessThan, Kind::Less }, { Options.LessOrEqual, Kind::LessOrEqual },
            { Options.EqualTo, Kind::Equal }, { Options.GreaterOrEqual, Kind::GreaterOrEqual }, { Options.GreaterThan, Kind::Greater } } };

        double Low = Lowest.value_or(-std::numeric_limits<double>::infinity());
        double High = std::numeric_limits<double>::infinity();
        bool   LowOpen = false;
        bool   HighOpen = false;

        const auto Raise = [&](double Value, bool Open)
        {
            if (Value > Low || (Value == Low && Open))
            {
                Low = Value;
                LowOpen = Open;
            }
        };

        const auto Drop = [&](double Value, bool Open)
        {
            if (Value < High || (Value == High && Open))
            {
                High = Value;
                HighOpen = Open;
            }
        };

        for (const auto& [Value, Operator] : Items)
        {
            if (!Value)
                continue;

            if (!std::isfinite(*Value) || (Lowest && *Value < *Lowest))
            {
                REX::WARN("  {}: \"{}\" takes numbers of {} or more", Where, Key, Lowest.value_or(0.0));
                return false;
            }

            Out.push_back({ .Operator = Operator, .Value = *Value });

            switch (Operator)
            {
            case Kind::Less:
                Drop(*Value, true);
                break;
            case Kind::LessOrEqual:
                Drop(*Value, false);
                break;
            case Kind::Equal:
                Raise(*Value, false);
                Drop(*Value, false);
                break;
            case Kind::GreaterOrEqual:
                Raise(*Value, false);
                break;
            case Kind::Greater:
                Raise(*Value, true);
                break;
            }
        }

        if (Out.empty())
        {
            REX::WARN("  {}: \"{}\" needs lessThan, lessOrEqual, equalTo, greaterOrEqual or greaterThan", Where, Key);
            return false;
        }

        if (Low > High || (Low == High && (LowOpen || HighOpen)))
        {
            REX::WARN("  {}: \"{}\" can never be true", Where, Key);
            return false;
        }

        return true;
    }

    template <class T>
    [[nodiscard]] const T* FindFormReference(const std::optional<std::string>& Plugin, std::string_view Reference, std::string_view Kind,
        std::string_view Where)
    {
        if (const auto Bar = Reference.find('|'); Bar != std::string_view::npos)
        {
            const std::optional<std::string> Named{ std::string{ Reference.substr(0, Bar) } };
            const auto                       ID = Reference.substr(Bar + 1);

            if (!IsFormID(ID))
            {
                REX::WARN("  {}: '{}' needs a FormID starting with \"0x\" after the |", Where, Reference);
                return nullptr;
            }

            return LookupFormID<T>(Named, ID, Kind, Where);
        }

        if (IsFormID(Reference))
            return LookupFormID<T>(Plugin, Reference, Kind, Where);

        const T* Found = nullptr;

        if constexpr (std::is_same_v<T, RE::TESAmmo>)
            Found = AmmoFire::LookupAmmo(Reference);

        if (!Found)
            Found = RE::TESForm::GetFormByEditorID<T>(std::string{ Reference });

        if (!Found)
            REX::WARN("  {}: no {} with editor ID '{}' (the game drops the editor ID of many forms: use \"0x...\" or \"Plugin.esp|0x...\")", Where,
                Kind, Reference);

        return Found;
    }

    template <class T>
    [[nodiscard]] bool FindFormReferences(const std::vector<std::string>& References, const std::optional<std::string>& Plugin, std::string_view Kind,
        std::string_view Key, std::string_view Where, std::vector<const T*>& Out)
    {
        if (References.empty())
        {
            REX::WARN("  {}: \"{}\" is empty", Where, Key);
            return false;
        }

        for (const auto& Reference : References)
        {
            const auto Form = FindFormReference<T>(Plugin, Reference, Kind, Where);

            if (!Form)
                return false;

            Out.push_back(Form);
        }

        return true;
    }

    [[nodiscard]] std::optional<bool> ReadFireMode(std::string_view Mode)
    {
        const auto Lower = LowerText(Mode);

        if (Lower == "automatic"sv)
            return true;

        if (Lower == "semiautomatic"sv)
            return false;

        return std::nullopt;
    }

    [[nodiscard]] std::optional<std::uint8_t> ReadDirections(const std::vector<std::string>& Names)
    {
        namespace Direction = WeaponConfig::MovementDirection;

        std::uint8_t Bits = 0;

        for (const auto& Name : Names)
        {
            const auto Lower = LowerText(Name);

            if (Lower == "forward"sv)
                Bits |= Direction::Forward;
            else if (Lower == "backward"sv)
                Bits |= Direction::Backward;
            else if (Lower == "left"sv)
                Bits |= Direction::Left;
            else if (Lower == "right"sv)
                Bits |= Direction::Right;
            else
                return std::nullopt;
        }

        return Bits ? std::optional{ Bits } : std::nullopt;
    }

    constexpr std::size_t MaxConditionDepth = 8;

    [[nodiscard]] bool ReadConditions(const AnimationWhenOptions& When, const std::optional<std::string>& Plugin, std::string_view Where,
        std::size_t Depth, WeaponConfig::AnimationConditions& Out, std::optional<float>& Chance);

    [[nodiscard]] bool ReadConditionGroup(const std::optional<std::vector<AnimationWhenOptions>>& Group, std::string_view Key,
        const std::optional<std::string>& Plugin, std::string_view Where, std::size_t Depth, std::vector<WeaponConfig::AnimationConditions>& Blocks)
    {
        if (!Group)
            return true;

        if (Group->empty())
        {
            REX::WARN("  {}: \"{}\" is empty", Where, Key);
            return false;
        }

        for (std::size_t i = 0; i < Group->size(); ++i)
        {
            const auto           BlockWhere = std::format("{} {}[{}]", Where, Key, i);
            std::optional<float> Unused;

            if (!ReadConditions((*Group)[i], Plugin, BlockWhere, Depth + 1, Blocks.emplace_back(), Unused))
                return false;
        }

        return true;
    }

    [[nodiscard]] bool ReadPerks(const std::vector<PerkValue>& Perks, const std::optional<std::string>& Plugin, std::string_view Where,
        std::vector<WeaponConfig::PerkCheck>& Out)
    {
        for (const auto& Value : Perks)
        {
            const auto  Options = std::holds_alternative<std::string>(Value) ? PerkOptions{ .Perk = std::get<std::string>(Value) } : std::get<PerkOptions>(Value);
            const auto* Perk = FindFormReference<RE::BGSPerk>(Plugin, Options.Perk, "perk", Where);

            if (!Perk)
                return false;

            const auto Rank = Options.MinimumRank.value_or(1);

            if (Rank < 1 || Rank > 255)
            {
                REX::WARN("  {}: \"minimumRank\" {} of '{}' is not between 1 and 255", Where, Rank, Options.Perk);
                return false;
            }

            Out.push_back({ .Perk = Perk, .MinimumRank = static_cast<std::uint8_t>(Rank) });
        }

        return true;
    }

    [[nodiscard]] bool ReadActorValues(const std::vector<ActorValueOptions>& Values, std::string_view Where, std::vector<WeaponConfig::ActorValueCheck>& Out)
    {
        for (const auto& Options : Values)
        {
            const auto Info = RE::TESForm::GetFormByEditorID<RE::ActorValueInfo>(Options.ActorValue);

            if (!Info)
            {
                REX::WARN("  {}: no actor value '{}' (\"actorValue\" takes the editor ID, e.g. Agility, Health, ActionPoints)", Where, Options.ActorValue);
                return false;
            }

            WeaponConfig::ActorValueCheck Check{ .Value = Info };

            if (!ReadComparisons(ComparisonsOf(Options), "actorValues", Where, std::nullopt, Check.Checks))
                return false;

            Out.push_back(std::move(Check));
        }

        return true;
    }

    [[nodiscard]] bool ReadGraphVariables(const std::vector<GraphVariableOptions>& Variables, std::string_view Where,
        std::vector<WeaponConfig::GraphVariableCheck>& Out)
    {
        using WeaponConfig::GraphVariableType;

        for (const auto& Options : Variables)
        {
            if (Options.Name.empty())
            {
                REX::WARN("  {}: a \"graphVariables\" item needs \"name\"", Where);
                return false;
            }

            const auto Type = LowerText(Options.Type);

            WeaponConfig::GraphVariableCheck Check{ .Name = RE::BSFixedString{ Options.Name } };

            if (Type == "bool"sv)
            {
                Check.Type = GraphVariableType::Bool;
                Check.IsTrue = Options.IsTrue;

                if (!Check.IsTrue)
                {
                    REX::WARN("  {}: bool graph variable '{}' needs \"isTrue\"", Where, Options.Name);
                    return false;
                }
            }
            else if (Type == "int"sv || Type == "float"sv)
            {
                Check.Type = Type == "int"sv ? GraphVariableType::Int : GraphVariableType::Float;

                if (Options.IsTrue)
                {
                    REX::WARN("  {}: \"isTrue\" is only for bool graph variables ('{}' is {})", Where, Options.Name, Options.Type);
                    return false;
                }

                if (!ReadComparisons(ComparisonsOf(Options), "graphVariables", Where, std::nullopt, Check.Checks))
                    return false;
            }
            else
            {
                REX::WARN("  {}: graph variable '{}' needs \"type\": \"bool\", \"int\" or \"float\"", Where, Options.Name);
                return false;
            }

            Out.push_back(std::move(Check));
        }

        return true;
    }

    [[nodiscard]] bool ReadGlobals(const std::vector<GlobalOptions>& Globals, const std::optional<std::string>& Plugin, std::string_view Where,
        std::vector<WeaponConfig::GlobalCheck>& Out)
    {
        for (const auto& Options : Globals)
        {
            WeaponConfig::GlobalCheck Check{ .Global = FindFormReference<RE::TESGlobal>(Plugin, Options.Global, "global", Where) };

            if (!Check.Global || !ReadComparisons(ComparisonsOf(Options), "globals", Where, std::nullopt, Check.Checks))
                return false;

            Out.push_back(std::move(Check));
        }

        return true;
    }

    [[nodiscard]] bool ReadConditions(const AnimationWhenOptions& When, const std::optional<std::string>& Plugin, std::string_view Where,
        std::size_t Depth, WeaponConfig::AnimationConditions& Out, std::optional<float>& Chance)
    {
        if (Depth > MaxConditionDepth)
        {
            REX::WARN("  {}: \"anyOf\"/\"noneOf\" nested more than {} deep", Where, MaxConditionDepth);
            return false;
        }

        if (Depth > 0 && When.ActorGraph)
        {
            REX::WARN("  {}: \"actorGraph\" only works directly in \"when\", not inside \"anyOf\"/\"noneOf\"", Where);
            return false;
        }

        if (Depth > 0 && When.Chance)
        {
            REX::WARN("  {}: \"chance\" only works directly in \"when\", not inside \"anyOf\"/\"noneOf\"", Where);
            return false;
        }

        if (!AddKeywordChecks(When.HasKeywords, "hasKeywords", Plugin, Where, Out.WeaponKeywords, Out.ActorKeywords) ||
            !AddKeywordChecks(When.DoesNotHaveKeywords, "doesNotHaveKeywords", Plugin, Where, Out.NotWeaponKeywords, Out.NotActorKeywords))
            return false;

        if (When.CurrentLoadedAmmo && !ReadComparisons(*When.CurrentLoadedAmmo, "currentLoadedAmmo", Where, 0.0, Out.LoadedAmmo))
            return false;

        if (When.MagazinePercent && !ReadComparisons(*When.MagazinePercent, "magazinePercent", Where, 0.0, Out.MagazinePercent))
            return false;

        if (When.ReserveAmmo && !ReadComparisons(*When.ReserveAmmo, "reserveAmmo", Where, 0.0, Out.ReserveAmmo))
            return false;

        if (When.AmmoTypes && !FindFormReferences<RE::TESAmmo>(*When.AmmoTypes, Plugin, "ammo", "ammoTypes", Where, Out.AmmoTypes))
            return false;

        if (When.FireMode)
        {
            Out.Automatic = ReadFireMode(*When.FireMode);

            if (!Out.Automatic)
            {
                REX::WARN("  {}: \"fireMode\" '{}' is not \"automatic\" or \"semiAutomatic\"", Where, *When.FireMode);
                return false;
            }
        }

        Out.Aiming = When.IsAiming;
        Out.Sprinting = When.IsSprinting;
        Out.TacticalSprinting = When.IsTacticalSprinting;
        Out.Sliding = When.IsSliding;
        Out.Sneaking = When.IsSneaking;
        Out.Moving = When.IsMoving;
        Out.Jumping = When.IsJumping;
        Out.Swimming = When.IsSwimming;
        Out.InCombat = When.IsInCombat;

        if (When.MovementDirection)
        {
            const auto Directions = ReadDirections(*When.MovementDirection);

            if (!Directions)
            {
                REX::WARN("  {}: \"movementDirection\" takes a list of \"forward\", \"backward\", \"left\", \"right\"", Where);
                return false;
            }

            Out.Directions = *Directions;
        }

        if (When.HasPerks && !ReadPerks(*When.HasPerks, Plugin, Where, Out.Perks))
            return false;

        if (When.HasMagicEffects &&
            !FindFormReferences<RE::EffectSetting>(*When.HasMagicEffects, Plugin, "magic effect", "hasMagicEffects", Where, Out.MagicEffects))
            return false;

        if (When.ActorValues && !ReadActorValues(*When.ActorValues, Where, Out.ActorValues))
            return false;

        if (When.Globals && !ReadGlobals(*When.Globals, Plugin, Where, Out.Globals))
            return false;

        if (When.GraphVariables && !ReadGraphVariables(*When.GraphVariables, Where, Out.GraphVariables))
            return false;

        if (When.MatchesConditionsOf)
        {
            if (!FindFormReferences<RE::TESForm>(*When.MatchesConditionsOf, Plugin, "form", "matchesConditionsOf", Where, Out.ConditionForms))
                return false;

            for (const auto Form : Out.ConditionForms)
            {
                if (!WeaponConfig::ConditionsOf(Form))
                {
                    REX::WARN("  {}: \"matchesConditionsOf\" takes an IDLE, PERK or MGEF; {:08X} is none", Where, Form->GetFormID());
                    return false;
                }
            }
        }

        if (When.Chance)
        {
            if (!std::isfinite(*When.Chance) || *When.Chance <= 0.0 || *When.Chance > 100.0)
            {
                REX::WARN("  {}: \"chance\" {} is not more than 0 and up to 100", Where, *When.Chance);
                return false;
            }

            Chance = static_cast<float>(*When.Chance);
        }

        return ReadConditionGroup(When.AnyOf, "anyOf", Plugin, Where, Depth, Out.AnyOf) &&
               ReadConditionGroup(When.NoneOf, "noneOf", Plugin, Where, Depth, Out.NoneOf);
    }

    [[nodiscard]] bool ReadModeConditions(const AnimationWhenOptions& When, const std::optional<std::string>& Plugin, std::string_view Where,
        WeaponConfig::AnimationConditions& Out)
    {
        if (When.Chance || When.ActorGraph)
        {
            REX::WARN("  {}: \"chance\" and \"actorGraph\" are only for \"animationReplacements\"", Where);
            return false;
        }

        std::optional<float> Unused;

        return ReadConditions(When, Plugin, Where, 0, Out, Unused);
    }

    [[nodiscard]] std::optional<WeaponConfig::WeaponModeSet> ReadMode(const WeaponModeSetOptions& Options, std::size_t Index, const std::optional<std::string>& Plugin,
        std::string_view Where)
    {
        WeaponConfig::WeaponModeSet Mode{ .Name = Options.Name.value_or(std::format("mode {}", Index + 1)) };

        if (!Options.Parts)
        {
            REX::WARN("  {}: needs \"parts\", the weapon mods of this mode ([] for none)", Where);
            return std::nullopt;
        }

        for (const auto& Reference : *Options.Parts)
        {
            const auto Part = const_cast<RE::BGSMod::Attachment::Mod*>(FindFormReference<RE::BGSMod::Attachment::Mod>(Plugin, Reference, "weapon mod", Where));

            if (!Part)
                return std::nullopt;

            if (std::ranges::any_of(Mode.Parts, [&](const auto Other) { return Other->attachPoint.keywordIndex == Part->attachPoint.keywordIndex; }))
            {
                REX::WARN("  {}: '{}' goes in the same attach point as another part of the mode", Where, Reference);
                return std::nullopt;
            }

            Mode.Parts.push_back(Part);
        }

        if (Options.When && !ReadModeConditions(*Options.When, Plugin, std::format("{} when", Where), Mode.When))
            return std::nullopt;

        if (Options.LeaveWhen && !ReadModeConditions(*Options.LeaveWhen, Plugin, std::format("{} leaveWhen", Where), Mode.LeaveWhen.emplace()))
            return std::nullopt;

        if (Options.Bones)
        {
            auto Bones = MakeBones(*Options.Bones, "bones"sv, Where);

            if (!Bones)
                return std::nullopt;

            Mode.Bones = std::move(*Bones);
        }

        return Mode;
    }

    [[nodiscard]] std::uint8_t AnimatedGraphs(const WeaponModeOptions& Options)
    {
        namespace Graph = WeaponConfig::AnimationGraph;

        WeaponModeClipOptions Clips;

        if (Options.Animation)
        {
            if (const auto Simple = std::get_if<bool>(&*Options.Animation))
                Clips.FirstPerson = *Simple;
            else
                Clips = std::get<WeaponModeClipOptions>(*Options.Animation);
        }

        return static_cast<std::uint8_t>((Clips.FirstPerson.value_or(true) ? Graph::PlayerFirstPerson | Graph::PowerArmorFirstPerson : 0) |
                                         (Clips.ThirdPerson.value_or(false) ? Graph::PlayerThirdPerson : 0) |
                                         (Clips.PowerArmor.value_or(false) ? Graph::PowerArmorThirdPerson : 0));
    }

    [[nodiscard]] std::optional<WeaponModeRule> ReadModes(const WeaponModeOptions& Options, const std::optional<std::string>& Plugin, std::string_view Where)
    {
        if (!Options.Modes || Options.Modes->size() < 2)
        {
            REX::WARN("  {}: \"modes\" needs two or more", Where);
            return std::nullopt;
        }

        if (Options.Blend && *Options.Blend < 0.0f)
        {
            REX::WARN("  {}: blend {} is not a number of seconds >= 0", Where, *Options.Blend);
            return std::nullopt;
        }

        std::vector<WeaponConfig::WeaponModeSet> Modes;

        for (std::size_t i = 0; i < Options.Modes->size(); ++i)
        {
            const auto ModeWhere = std::format("{} modes[{}]", Where, i);
            auto       Mode = ReadMode((*Options.Modes)[i], i, Plugin, ModeWhere);

            if (!Mode)
                return std::nullopt;

            for (const auto& Other : Modes)
            {
                if (Other.Name == Mode->Name || std::ranges::is_permutation(Other.Parts, Mode->Parts))
                {
                    REX::WARN("  {}: same name or same parts as the mode '{}'", ModeWhere, Other.Name);
                    return std::nullopt;
                }
            }

            Modes.push_back(std::move(*Mode));
        }

        WeaponModeRule Rule{ .Modes = std::make_shared<const std::vector<WeaponConfig::WeaponModeSet>>(std::move(Modes)), .Blend = Options.Blend.value_or(0.0f),
            .AnimatedGraphs = AnimatedGraphs(Options) };

        WeaponModeListsRead.push_back(Rule.Modes);

        return Rule;
    }

    [[nodiscard]] std::optional<WeaponGraphEventsRule> ReadGraphEvents(const std::vector<WeaponGraphEventOptions>& Options, const std::optional<std::string>& Plugin,
        std::string_view Where)
    {
        std::vector<WeaponConfig::WeaponGraphEventRule> Events;

        for (std::size_t i = 0; i < Options.size(); ++i)
        {
            const auto EventWhere = std::format("{}[{}]", Where, i);

            if (Options[i].Event.empty())
            {
                REX::WARN("  {}: \"event\" is empty, skipped", EventWhere);
                continue;
            }

            WeaponConfig::WeaponGraphEventRule Event{ .Event = Options[i].Event };

            if (Options[i].When && !ReadModeConditions(*Options[i].When, Plugin, std::format("{} when", EventWhere), Event.When))
                continue;

            Events.push_back(std::move(Event));
        }

        if (Events.empty())
            return std::nullopt;

        WeaponGraphEventsRule Rule{ .Events = std::make_shared<const std::vector<WeaponConfig::WeaponGraphEventRule>>(std::move(Events)) };

        WeaponGraphEventListsRead.push_back(Rule.Events);

        return Rule;
    }

    [[nodiscard]] std::uint8_t PersonGraphs(const std::optional<PersonValue>& Value, std::uint8_t First, std::uint8_t Third)
    {
        if (!Value)
            return 0;

        if (const auto All = std::get_if<bool>(&*Value))
            return *All ? static_cast<std::uint8_t>(First | Third) : std::uint8_t{ 0 };

        const auto& Person = std::get<PersonOptions>(*Value);

        return static_cast<std::uint8_t>((Person.FirstPerson.value_or(false) ? First : 0) | (Person.ThirdPerson.value_or(false) ? Third : 0));
    }

    [[nodiscard]] std::uint8_t ReadActorGraph(const ActorGraphOptions& Graph)
    {
        using namespace WeaponConfig::AnimationGraph;

        return static_cast<std::uint8_t>(PersonGraphs(Graph.Player, PlayerFirstPerson, PlayerThirdPerson) |
                                         PersonGraphs(Graph.PowerArmor, PowerArmorFirstPerson, PowerArmorThirdPerson));
    }

    [[nodiscard]] std::optional<WeaponConfig::AnimationRule> MakeRule(const AnimationOptions& Options, const std::optional<std::string>& Plugin,
        std::string_view Where)
    {
        WeaponConfig::AnimationRule Rule;
        Rule.Clip = ClipStem(Options.Replace);
        Rule.PickAgainEachLoop = Options.PickAgainEachLoop.value_or(false);
        Rule.RecheckWhilePlaying = Options.RecheckWhilePlaying.value_or(false);
        Rule.BlendSeconds = Options.BlendSeconds;
        Rule.Where = std::string{ Where };

        if (Rule.Clip.empty())
        {
            REX::WARN("  {}: needs \"replace\", the name of the animation file the clip plays (e.g. WPNFireSingleReady)", Where);
            return std::nullopt;
        }

        if (Rule.BlendSeconds && (*Rule.BlendSeconds < 0.0f || *Rule.BlendSeconds > 5.0f))
        {
            REX::WARN("  {}: \"blendSeconds\" {} is not between 0 and 5", Where, *Rule.BlendSeconds);
            return std::nullopt;
        }

        if (!Options.With)
        {
            REX::WARN("  {}: needs \"with\", the animation file (or files) to play instead", Where);
            return std::nullopt;
        }

        if (const auto Single = std::get_if<std::string>(&*Options.With))
            Rule.Variants.push_back({ .File = *Single });
        else
        {
            for (const auto& Value : std::get<std::vector<AnimationFileValue>>(*Options.With))
            {
                if (const auto Text = std::get_if<std::string>(&Value))
                    Rule.Variants.push_back({ .File = *Text });
                else
                {
                    const auto& Variant = std::get<AnimationVariantOptions>(Value);
                    Rule.Variants.push_back({ .File = Variant.File, .Weight = Variant.Weight.value_or(1) });
                }
            }
        }

        if (Rule.Variants.empty())
        {
            REX::WARN("  {}: \"with\" is empty", Where);
            return std::nullopt;
        }

        for (const auto& Variant : Rule.Variants)
        {
            auto File = "\\" + LowerText(Variant.File);
            std::ranges::replace(File, '/', '\\');

            if (File.find("\\animations\\") == std::string::npos)
            {
                REX::WARN("  {}: '{}' is not under an Animations folder", Where, Variant.File);
                return std::nullopt;
            }

            if (Variant.Weight == 0)
            {
                REX::WARN("  {}: \"weight\" of '{}' is 0; leave the file out instead", Where, Variant.File);
                return std::nullopt;
            }
        }

        if (Options.VariantOrder)
        {
            const auto Order = LowerText(*Options.VariantOrder);

            if (Order == "sequential"sv)
                Rule.Sequential = true;
            else if (Order != "random"sv)
            {
                REX::WARN("  {}: \"variantOrder\" '{}' is not \"random\" or \"sequential\"", Where, *Options.VariantOrder);
                return std::nullopt;
            }
        }

        if (!Options.When)
            return Rule;

        const auto& When = *Options.When;

        if (!ReadConditions(When, Plugin, Where, 0, Rule.When, Rule.Chance))
            return std::nullopt;

        if (When.ActorGraph)
        {
            Rule.Graphs = ReadActorGraph(*When.ActorGraph);

            if (Rule.Graphs == 0)
            {
                REX::WARN("  {}: \"actorGraph\" turns no graph on", Where);
                return std::nullopt;
            }
        }

        const auto Playable = std::ranges::any_of(Rule.Variants, [&](const WeaponConfig::AnimationVariant& Variant) { return (WeaponConfig::AnimationGraph::OfFile(Variant.File) & Rule.Graphs) != 0; });

        if (!Playable)
        {
            REX::WARN("  {}: none of its files is in a graph that \"actorGraph\" turns on (the folder decides: _1stPerson, PowerArmor)", Where);
            return std::nullopt;
        }

        return Rule;
    }

    void AddAnimations(const std::vector<AnimationOptions>& Animations, const std::optional<std::string>& Plugin, const AnimationTarget& Target,
        std::string_view TargetName, std::string_view Where)
    {
        for (std::size_t i = 0; i < Animations.size(); ++i)
        {
            const auto AnimationWhere = std::format("{} animationReplacements[{}]", Where, i);

            if (auto Rule = MakeRule(Animations[i], Plugin, AnimationWhere))
            {
                REX::INFO("  {}: {}, {} -> {} file(s){}{}{}", AnimationWhere, TargetName, Rule->Clip, Rule->Variants.size(),
                    Rule->Sequential ? ", sequential" : "", Rule->PickAgainEachLoop ? ", pick again each loop" : "", Rule->RecheckWhilePlaying ? ", recheck while playing" : "");
                AnimationRuleList.push_back(std::move(*Rule));
                AnimationTargets.push_back(Target);
            }
            else
                SkippedAnimationList.push_back(AnimationWhere);
        }
    }

    template <class T>
    void AddFeatures(const WeaponEntry& Entry, const T* Form, std::string_view Where)
    {
        if (Entry.AnimationReplacements)
        {
            AnimationTarget Target;

            if constexpr (std::is_same_v<T, RE::BGSKeyword>)
                Target.Keyword = Form;
            else if constexpr (std::is_same_v<T, RE::BGSListForm>)
                Target.List = Form;
            else
                Target.Weapon = Form;

            AddAnimations(*Entry.AnimationReplacements, Entry.Plugin, Target, std::format("{} {:08X}", FormName(*Form), Form->GetFormID()), Where);
        }

        if (const auto Options = Resolve(Entry.LoopedReload))
        {
            const auto FeatureWhere = std::format("{} loopedReload", Where);

            if (const auto Rule = MakeRule(*Options, FeatureWhere))
                AddRule(LoopRules, Form, *Rule, FeatureWhere);
        }

        if (const auto Options = Resolve(Entry.SprintTransitions))
        {
            const auto FeatureWhere = std::format("{} sprintTransitions", Where);

            if (const auto Rule = MakeRule(*Options, FeatureWhere))
                AddRule(SprintRules, Form, *Rule, FeatureWhere);
        }

        if (Entry.SightedReload.value_or(false))
            AddRule(SightedRules, Form, SightedRule{}, std::format("{} sightedReload", Where));

        if (const auto Options = Resolve(Entry.TacticalReload))
        {
            const auto FeatureWhere = std::format("{} tacticalReload", Where);

            if (const auto Rule = MakeRule(*Options, FeatureWhere))
                AddRule(TacticalRules, Form, *Rule, FeatureWhere);
        }

        if (const auto Options = Resolve(Entry.Inspect))
            AddRule(InspectRules, Form, ActionRule{ .Empty = Options->Empty.value_or(false) }, std::format("{} inspect", Where));

        if (const auto Options = Resolve(Entry.AmmoCheck))
        {
            const auto FeatureWhere = std::format("{} ammoCheck", Where);

            AddRule(AmmoCheckRules, Form, MakeRule(*Options, FeatureWhere), FeatureWhere);
        }

        if (Entry.SpecialAttack.value_or(false))
            AddRule(SpecialAttackRules, Form, SightedRule{}, std::format("{} specialAttack", Where));

        if (const auto Options = Resolve(Entry.SlideLock))
        {
            const auto FeatureWhere = std::format("{} slideLock", Where);

            if (const auto Rule = MakeRule(*Options, Entry.Plugin, FeatureWhere))
                AddRule(SlideLockRules, Form, *Rule, FeatureWhere);
        }

        if (Entry.WeaponModeSwitch)
        {
            const auto FeatureWhere = std::format("{} weaponModeSwitch", Where);

            if (const auto Rule = ReadModes(*Entry.WeaponModeSwitch, Entry.Plugin, FeatureWhere))
                AddRule(WeaponModeRules, Form, *Rule, FeatureWhere);
        }

        if (Entry.WeaponGraphEvents)
        {
            const auto FeatureWhere = std::format("{} weaponGraphEvents", Where);

            if (const auto Rule = ReadGraphEvents(*Entry.WeaponGraphEvents, Entry.Plugin, FeatureWhere))
                AddRule(WeaponGraphEventRules, Form, *Rule, FeatureWhere);
        }

        if (Entry.AimDownSight.value_or(false))
            AddRule(AimDownSightRules, Form, SightedRule{}, std::format("{} aimDownSight", Where));

        if (const auto Options = Resolve(Entry.Slide))
        {
            const auto FeatureWhere = std::format("{} slide", Where);

            if (const auto Rule = MakeRule(*Options, FeatureWhere))
                AddRule(SlideRules, Form, *Rule, FeatureWhere);
        }

        if (const auto Options = Resolve(Entry.FireLast))
        {
            const auto FeatureWhere = std::format("{} fireLast", Where);

            if (const auto Rule = MakeRule(*Options, FeatureWhere))
                AddRule(FireLastRules, Form, *Rule, FeatureWhere);
        }

        if (Entry.Overpenetration.value_or(false))
            AddRule(OverpenetrationRules, Form, SightedRule{}, std::format("{} overpenetration", Where));

        if (Entry.Ricochet.value_or(false))
            AddRule(RicochetRules, Form, SightedRule{}, std::format("{} ricochet", Where));

        if (Entry.InstantHit.value_or(false))
            AddRule(InstantHitRules, Form, SightedRule{}, std::format("{} instantHit", Where));

        if (Entry.QuickReload.value_or(false))
            AddRule(QuickReloadRules, Form, SightedRule{}, std::format("{} quickReload", Where));

        if (Entry.BlockReload.value_or(false))
            AddRule(BlockReloadRules, Form, SightedRule{}, std::format("{} blockReload", Where));

        if (const auto Options = Resolve(Entry.ViewmodelInertia))
        {
            const auto FeatureWhere = std::format("{} viewmodelInertia", Where);

            if (const auto Rule = MakeRule(*Options, FeatureWhere))
                AddRule(ViewmodelInertiaRules, Form, *Rule, FeatureWhere);
        }

        if (const auto Options = Resolve(Entry.WallProximity))
        {
            const auto FeatureWhere = std::format("{} wallProximity", Where);

            if (const auto Rule = MakeRule(*Options, FeatureWhere))
                AddRule(WallProximityRules, Form, *Rule, FeatureWhere);
        }

        if (const auto Options = Resolve(Entry.HitReaction))
        {
            const auto FeatureWhere = std::format("{} hitReaction", Where);

            if (const auto Rule = MakeRule(*Options, FeatureWhere))
                AddRule(HitReactionRules, Form, *Rule, FeatureWhere);
        }
    }

    void AddEntry(const WeaponEntry& Entry, std::string_view Where)
    {
        const bool TurnsWeaponFeatureOn = Resolve(Entry.LoopedReload) || Resolve(Entry.SprintTransitions) || Entry.SightedReload.value_or(false) ||
                                          Resolve(Entry.TacticalReload) || Resolve(Entry.Inspect) || Resolve(Entry.AmmoCheck) ||
                                          Entry.SpecialAttack.value_or(false) || Resolve(Entry.SlideLock) || Entry.WeaponModeSwitch ||
                                          Entry.AimDownSight.value_or(false) || Resolve(Entry.Slide) || Resolve(Entry.FireLast) ||
                                          Entry.Overpenetration.value_or(false) || Entry.Ricochet.value_or(false) || Entry.InstantHit.value_or(false) ||
                                          Entry.QuickReload.value_or(false) || Entry.BlockReload.value_or(false) || Entry.WeaponGraphEvents || Resolve(Entry.ViewmodelInertia) || Resolve(Entry.WallProximity) ||
                                          Resolve(Entry.HitReaction);

        if (Resolve(Entry.FireModeSwitch))
            REX::WARN("  {}: \"fireModeSwitch\" no longer exists and is ignored. Use \"weaponModeSwitch\", with the weapon mods of each mode.", Where);

        const bool ReplacesAnimations = Entry.AnimationReplacements && !Entry.AnimationReplacements->empty();
        const bool Global = !Entry.Keyword && !Entry.Weapon && !Entry.FormList;

        if (Global && TurnsWeaponFeatureOn)
        {
            REX::WARN("  {}: needs one of \"keyword\", \"weapon\" or \"formList\" (only \"animationReplacements\" works without one)", Where);
            return;
        }

        if (!Global && !HasOneForm(Entry, Where))
            return;

        if (!TurnsWeaponFeatureOn && !ReplacesAnimations)
        {
            REX::WARN("  {}: turns no feature on", Where);
            return;
        }

        if (Entry.Plugin && !IsLoaded(*Entry.Plugin))
        {
            REX::INFO("  {}: '{}' is not loaded, skipped", Where, *Entry.Plugin);
            return;
        }

        if (Global)
        {
            AddAnimations(*Entry.AnimationReplacements, Entry.Plugin, AnimationTarget{}, "global", Where);
            return;
        }

        VisitEntryForm(Entry, Where, [&](const auto* Form) { AddFeatures(Entry, Form, Where); });
    }

    void AddExclusion(const ExclusionEntry& Entry, std::string_view Where)
    {
        if (!HasOneForm(Entry, Where))
            return;

        std::vector<Feature> Features;

        for (const auto& Name : Entry.Exclude)
        {
            const auto Known = std::ranges::find(FeatureNames, std::string_view{ Name }, &std::pair<std::string_view, Feature>::first);

            if (Known == FeatureNames.end())
            {
                REX::WARN("  {}: '{}' is not a feature, ignored", Where, Name);
                continue;
            }

            Features.push_back(Known->second);
        }

        if (Features.empty())
        {
            REX::WARN("  {}: excludes no feature", Where);
            return;
        }

        if (Entry.Plugin && !IsLoaded(*Entry.Plugin))
        {
            REX::INFO("  {}: '{}' is not loaded, skipped", Where, *Entry.Plugin);
            return;
        }

        const auto Add = [&](const auto* Form)
        {
            for (const auto ExcludedFeature : Features)
            {
                const auto Name = std::ranges::find(FeatureNames, ExcludedFeature, &std::pair<std::string_view, Feature>::second)->first;

                AddRule(ExclusionRules[static_cast<std::size_t>(ExcludedFeature)], Form, SightedRule{}, std::format("{} excludes {}", Where, Name));
            }
        };

        VisitEntryForm(Entry, Where, Add);
    }

    [[nodiscard]] std::optional<std::string> ReadText(const std::filesystem::path& Path)
    {
        std::ifstream File{ Path, std::ios::binary };

        if (!File.is_open())
        {
            REX::WARN("Cannot open {}", Path.filename().string());
            return std::nullopt;
        }

        std::string Buffer{ std::istreambuf_iterator<char>{ File }, std::istreambuf_iterator<char>{} };

        if (Buffer.starts_with(UTF8BOM))
            Buffer.erase(0, UTF8BOM.size());

        return Buffer;
    }

    template <class File>
    void ParseFile(const std::filesystem::path& Path, std::string_view Label)
    {
        const auto Name = std::format("{}{}", Label, Path.filename().string());
        const auto Buffer = ReadText(Path);

        if (!Buffer)
            return;

        REX::INFO("Reading {}", Name);

        File Parsed;

        if (const auto Error = glz::read<ReadOptions>(Parsed, *Buffer))
        {
            REX::WARN("  {}: not read, nothing in it is used\n{}", Name, glz::format_error(Error, *Buffer));
            return;
        }

        for (std::size_t i = 0; i < Parsed.Entries.size(); ++i)
        {
            const auto Where = std::format("{} entries[{}]", Name, i);

            if constexpr (std::is_same_v<File, ExclusionFile>)
                AddExclusion(Parsed.Entries[i], Where);
            else
                AddEntry(Parsed.Entries[i], Where);
        }
    }

    [[nodiscard]] std::vector<std::filesystem::path> JsonFiles(std::string_view Folder)
    {
        std::vector<std::filesystem::path> Files;
        std::error_code                    Error;

        if (!std::filesystem::is_directory(Folder, Error))
            return Files;

        for (const auto& Entry : std::filesystem::directory_iterator(Folder, Error))
        {
            const auto Extension = Entry.path().extension().string();

            if (Entry.is_regular_file() && _stricmp(Extension.c_str(), ".json") == 0)
                Files.push_back(Entry.path());
        }

        std::ranges::sort(Files);

        return Files;
    }

    using WeaponConfig::PlayerExclusion;

    const std::filesystem::path PlayerFile{ "Data/MCM/Settings/MWB_Exclusions.json" };

    template <class Visitor>
    void VisitFeatureList(Feature TargetFeature, Visitor&& Visit)
    {
        switch (TargetFeature)
        {
            case Feature::LoopedReload:
                Visit(LoopRules);
                break;
            case Feature::SprintTransitions:
                Visit(SprintRules);
                break;
            case Feature::SightedReload:
                Visit(SightedRules);
                break;
            case Feature::TacticalReload:
                Visit(TacticalRules);
                break;
            case Feature::Inspect:
                Visit(InspectRules);
                break;
            case Feature::AmmoCheck:
                Visit(AmmoCheckRules);
                break;
            case Feature::SpecialAttack:
                Visit(SpecialAttackRules);
                break;
            case Feature::SlideLock:
                Visit(SlideLockRules);
                break;
            case Feature::WeaponModeSwitch:
                Visit(WeaponModeRules);
                break;
            case Feature::AimDownSight:
                Visit(AimDownSightRules);
                break;
            case Feature::Slide:
                Visit(SlideRules);
                break;
            case Feature::FireLast:
                Visit(FireLastRules);
                break;
            case Feature::Overpenetration:
                Visit(OverpenetrationRules);
                break;
            case Feature::Ricochet:
                Visit(RicochetRules);
                break;
            case Feature::InstantHit:
                Visit(InstantHitRules);
                break;
            case Feature::QuickReload:
                Visit(QuickReloadRules);
                break;
            case Feature::BlockReload:
                Visit(BlockReloadRules);
                break;
            case Feature::WeaponGraphEvents:
                Visit(WeaponGraphEventRules);
                break;
            case Feature::ViewmodelInertia:
                Visit(ViewmodelInertiaRules);
                break;
            case Feature::WallProximity:
                Visit(WallProximityRules);
                break;
            case Feature::HitReaction:
                Visit(HitReactionRules);
                break;
            default:
                break;
        }
    }

    [[nodiscard]] bool KeywordUsed(const RE::BGSKeyword* Keyword)
    {
        const auto InList = [&](const auto& List)
        {
            return std::ranges::any_of(List.Keywords, [&](const auto& Entry) { return Entry.first == Keyword; }) ||
                   std::ranges::any_of(List.FormLists, [&](const auto& Entry)
                   {
                       return AnyListForm(*Entry.first, [&](const RE::TESForm& Form) { return &Form == Keyword; });
                   });
        };

        bool Used = false;

        for (std::size_t i = 0; i < static_cast<std::size_t>(Feature::Count) && !Used; ++i)
        {
            VisitFeatureList(static_cast<Feature>(i), [&](const auto& List) { Used = InList(List); });
            Used = Used || InList(ExclusionRules[i]);
        }

        return Used;
    }

    [[nodiscard]] std::optional<std::pair<std::string, std::uint32_t>> FileAndLocalID(const RE::TESForm& Form)
    {
        if (Form.IsCreated())
            return std::nullopt;

        const auto File = Form.GetFile(0);

        if (!File)
            return std::nullopt;

        const bool IsLight = File->compileIndex == 0xFE;
        const auto LocalID = Form.GetFormID() & (IsLight ? 0xFFFu : 0xFFFFFFu);

        return std::pair{ std::string{ File->GetFilename() }, LocalID };
    }

    [[nodiscard]] bool SamePlugin(std::string_view Left, std::string_view Right)
    {
        return Left.size() == Right.size() && _strnicmp(Left.data(), Right.data(), Left.size()) == 0;
    }

    [[nodiscard]] bool Hits(const PlayerExclusion& Entry, RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance)
    {
        if (!Entry.Form || !Base)
            return false;

        if (Entry.Keyword)
            return Base->HasKeyword(Entry.Form->As<RE::BGSKeyword>(), Instance);

        return Entry.Form == Base;
    }

    void RebuildPlayerRules()
    {
        for (auto& List : PlayerExclusionRules)
            List.clear();

        for (const auto& Entry : PlayerData)
        {
            if (!Entry.Form)
                continue;

            for (const auto ExcludedFeature : Entry.Features)
            {
                auto& List = PlayerExclusionRules[static_cast<std::size_t>(ExcludedFeature)];

                if (Entry.Keyword)
                    List.Keywords.emplace_back(Entry.Form->As<RE::BGSKeyword>(), SightedRule{});
                else
                    List.Weapons.emplace_back(Entry.Form->As<RE::TESObjectWEAP>(), SightedRule{});
            }
        }

        ++ConfigGeneration;
    }

    void SavePlayerExclusions()
    {
        ExclusionFile Out;

        for (const auto& Entry : PlayerData)
        {
            if (Entry.Features.empty())
                continue;

            ExclusionEntry Written{ .Plugin = Entry.Plugin };
            const auto     ID = std::format("0x{:06X}", Entry.LocalID);

            if (Entry.Keyword)
                Written.Keyword = ID;
            else
                Written.Weapon = ID;

            for (const auto ExcludedFeature : Entry.Features)
                Written.Exclude.emplace_back(WeaponConfig::FeatureKey(ExcludedFeature));

            Out.Entries.push_back(std::move(Written));
        }

        std::string Buffer;

        if (const auto Error = glz::write<glz::opts{ .prettify = true }>(Out, Buffer))
        {
            REX::WARN("Player exclusions: cannot write the JSON");
            return;
        }

        std::error_code Error;
        std::filesystem::create_directories(PlayerFile.parent_path(), Error);

        auto Temporary = PlayerFile;
        Temporary += ".tmp";

        {
            std::ofstream File{ Temporary, std::ios::binary | std::ios::trunc };

            if (!File.is_open())
            {
                REX::WARN("Player exclusions: cannot write {}", Temporary.string());
                return;
            }

            File << Buffer;
        }

        std::filesystem::rename(Temporary, PlayerFile, Error);

        if (Error)
            REX::WARN("Player exclusions: cannot replace {} ({})", PlayerFile.string(), Error.message());
        else
            REX::INFO("Player exclusions: {} entries saved", Out.Entries.size());
    }

    void AddPlayerEntry(std::vector<PlayerExclusion>& Entries, const ExclusionEntry& Entry, std::string_view Where)
    {
        if (!Entry.Plugin || Entry.FormList || Entry.Keyword.has_value() == Entry.Weapon.has_value())
        {
            REX::WARN("  {}: needs \"plugin\" and one of \"keyword\" or \"weapon\"", Where);
            return;
        }

        const bool  Keyword = Entry.Keyword.has_value();
        const auto& ID = Keyword ? *Entry.Keyword : *Entry.Weapon;
        const auto  LocalID = IsFormID(ID) ? ParseHex(ID) : std::nullopt;

        if (!LocalID)
        {
            REX::WARN("  {}: '{}' is not a FormID starting with \"0x\"", Where, ID);
            return;
        }

        PlayerExclusion Made{ .Plugin = *Entry.Plugin, .LocalID = *LocalID, .Keyword = Keyword };

        if (IsLoaded(Made.Plugin))
        {
            const auto Form = LookupForm(Made.Plugin, Made.LocalID);

            if (Form && (Keyword ? Form->Is<RE::BGSKeyword>() : Form->Is<RE::TESObjectWEAP>()))
                Made.Form = Form;
            else
                REX::WARN("  {}: no {} {} in '{}'", Where, Keyword ? "keyword" : "weapon", ID, Made.Plugin);
        }

        for (const auto& Name : Entry.Exclude)
        {
            const auto Known = WeaponConfig::FeatureFromKey(Name);

            if (!Known)
            {
                REX::WARN("  {}: '{}' is not a feature, ignored", Where, Name);
                continue;
            }

            if (std::ranges::find(Made.Features, *Known) == Made.Features.end())
                Made.Features.push_back(*Known);
        }

        if (Made.Features.empty())
            return;

        const auto Same = std::ranges::find_if(Entries, [&](const PlayerExclusion& Known)
        {
            return Known.Keyword == Made.Keyword && Known.LocalID == Made.LocalID && SamePlugin(Known.Plugin, Made.Plugin);
        });

        if (Same == Entries.end())
        {
            Entries.push_back(std::move(Made));
            return;
        }

        for (const auto Added : Made.Features)
        {
            if (std::ranges::find(Same->Features, Added) == Same->Features.end())
                Same->Features.push_back(Added);
        }
    }

    void LoadPlayerExclusions()
    {
        std::vector<PlayerExclusion> Loaded;
        std::error_code              Error;

        if (std::filesystem::is_regular_file(PlayerFile, Error))
        {
            if (const auto Buffer = ReadText(PlayerFile))
            {
                ExclusionFile Parsed;

                if (const auto ParseError = glz::read<ReadOptions>(Parsed, *Buffer))
                {
                    REX::WARN("Player exclusions: {} not read, nothing in it is used\n{}", PlayerFile.string(), glz::format_error(ParseError, *Buffer));
                }
                else
                {
                    for (std::size_t i = 0; i < Parsed.Entries.size(); ++i)
                        AddPlayerEntry(Loaded, Parsed.Entries[i], std::format("MWB_Exclusions.json entries[{}]", i));
                }
            }
        }

        std::unique_lock Lock{ PlayerLock };
        PlayerData = std::move(Loaded);

        for (auto& Entry : PlayerData)
            std::ranges::sort(Entry.Features);

        RebuildPlayerRules();
        REX::INFO("Player exclusions: {} entries", PlayerData.size());
    }

    [[nodiscard]] bool IsGlobal(const AnimationTarget& Target)
    {
        return !Target.Weapon && !Target.List && !Target.Keyword;
    }

    [[nodiscard]] bool TargetHits(const AnimationTarget& Target, int Pass, RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance)
    {
        if (Pass == AnimationPassCount - 1)
            return IsGlobal(Target);

        if (!Base)
            return false;

        switch (Pass)
        {
        case 0:
            return Target.Weapon == Base;
        case 1:
            return Target.List && ListHasWeapon(*Target.List, Base);
        case 2:
            return Target.Keyword && Base->HasKeyword(Target.Keyword, Instance);
        default:
            return Target.List && ListHasKeywordOf(*Target.List, Base, Instance);
        }
    }
}

namespace WeaponConfig
{
    void Load()
    {
        LoopRules.clear();
        SprintRules.clear();
        SightedRules.clear();
        TacticalRules.clear();
        InspectRules.clear();
        AmmoCheckRules.clear();
        SpecialAttackRules.clear();
        SlideLockRules.clear();
        WeaponModeRules.clear();
        AimDownSightRules.clear();
        SlideRules.clear();
        FireLastRules.clear();
        OverpenetrationRules.clear();
        RicochetRules.clear();
        InstantHitRules.clear();
        QuickReloadRules.clear();
        BlockReloadRules.clear();
        WeaponModeListsRead.clear();
        WeaponGraphEventRules.clear();
        WeaponGraphEventListsRead.clear();
        ViewmodelInertiaRules.clear();
        WallProximityRules.clear();
        HitReactionRules.clear();
        AnimationRuleList.clear();
        AnimationTargets.clear();
        SkippedAnimationList.clear();

        for (auto& List : ExclusionRules)
            List.clear();

        std::error_code Error;

        if (!std::filesystem::is_directory(ConfigFolder, Error))
        {
            REX::WARN("{} does not exist: no weapon uses any feature", ConfigFolder);
            return;
        }

        const auto Files = JsonFiles(ConfigFolder);

        for (const auto& Path : Files)
            ParseFile<ConfigFile>(Path, ""sv);

        const auto ExclusionFiles = JsonFiles(ExclusionFolder);

        for (const auto& Path : ExclusionFiles)
            ParseFile<ExclusionFile>(Path, "Exclusions/"sv);

        std::size_t ExclusionCount = 0;

        for (const auto& List : ExclusionRules)
            ExclusionCount += List.size();

        REX::INFO("Exclusions: {} from {} file(s)", ExclusionCount, ExclusionFiles.size());

        const std::size_t FormListCount = LoopRules.FormLists.size() + SprintRules.FormLists.size() + SightedRules.FormLists.size() +
                                          TacticalRules.FormLists.size() + InspectRules.FormLists.size() + AmmoCheckRules.FormLists.size() +
                                          SpecialAttackRules.FormLists.size() + SlideLockRules.FormLists.size() + WeaponModeRules.FormLists.size() +
                                          AimDownSightRules.FormLists.size() + SlideRules.FormLists.size() + FireLastRules.FormLists.size() +
                                          OverpenetrationRules.FormLists.size() + RicochetRules.FormLists.size() + InstantHitRules.FormLists.size() +
                                          QuickReloadRules.FormLists.size() + BlockReloadRules.FormLists.size() + WeaponGraphEventRules.FormLists.size() + ViewmodelInertiaRules.FormLists.size() +
                                          WallProximityRules.FormLists.size() + HitReactionRules.FormLists.size();

        REX::INFO("Form lists: {} feature(s) turned on by a form list", FormListCount);

        REX::INFO("Looped reload: {} keyword(s) and {} weapon(s); sprint transitions: {} keyword(s) and {} weapon(s); "
                  "sighted reload: {} keyword(s) and {} weapon(s); tactical reload: {} keyword(s) and {} weapon(s); inspect / ammo check "
                  "/ special attack: {} / {} / {} entries; slide lock: {} keyword(s) and {} weapon(s); weapon mode switch: {} keyword(s) and {} "
                  "weapon(s); aim down sight clips: {} keyword(s) and {} weapon(s); slide clip: {} keyword(s) and {} weapon(s); last shot clips: {} keyword(s) and {} "
                  "weapon(s); from {} file(s)",
            LoopRules.Keywords.size(), LoopRules.Weapons.size(), SprintRules.Keywords.size(), SprintRules.Weapons.size(),
            SightedRules.Keywords.size(), SightedRules.Weapons.size(), TacticalRules.Keywords.size(), TacticalRules.Weapons.size(),
            InspectRules.size(), AmmoCheckRules.size(), SpecialAttackRules.size(), SlideLockRules.Keywords.size(), SlideLockRules.Weapons.size(),
            WeaponModeRules.Keywords.size(), WeaponModeRules.Weapons.size(), AimDownSightRules.Keywords.size(), AimDownSightRules.Weapons.size(),
            SlideRules.Keywords.size(), SlideRules.Weapons.size(), FireLastRules.Keywords.size(), FireLastRules.Weapons.size(), Files.size());

        REX::INFO("Overpenetration / ricochet / instant hit / quick reload: {} / {} / {} / {} entries", OverpenetrationRules.size(), RicochetRules.size(),
            InstantHitRules.size(), QuickReloadRules.size());

        REX::INFO("Viewmodel inertia weights: {} entries", ViewmodelInertiaRules.size());
        REX::INFO("Wall proximity lengths: {} entries", WallProximityRules.size());
        REX::INFO("Hit reaction strengths: {} entries", HitReactionRules.size());

        REX::INFO("Block reload: {} entries, weapon mode switch: {} entries, weapon graph events: {} entries", BlockReloadRules.size(), WeaponModeListsRead.size(),
            WeaponGraphEventListsRead.size());

        REX::INFO("Animation replacements: {} rule(s)", AnimationRuleList.size());

        LoadPlayerExclusions();
    }

    std::uint8_t AnimationGraph::OfFile(std::string_view Path)
    {
        auto File = "\\" + LowerText(Path);
        std::ranges::replace(File, '/', '\\');

        const bool FirstPerson = File.find("\\_1stperson\\") != std::string::npos;
        const bool InPowerArmor = File.find("\\actors\\powerarmor\\") != std::string::npos;

        if (InPowerArmor)
            return FirstPerson ? PowerArmorFirstPerson : PowerArmorThirdPerson;

        return FirstPerson ? PlayerFirstPerson : PlayerThirdPerson;
    }

    bool Compare(double Value, const std::vector<Comparison>& Checks)
    {
        for (const auto& Check : Checks)
        {
            bool Passed = false;

            switch (Check.Operator)
            {
            case Comparison::Kind::Less:
                Passed = Value < Check.Value;
                break;
            case Comparison::Kind::LessOrEqual:
                Passed = Value <= Check.Value;
                break;
            case Comparison::Kind::Equal:
                Passed = Value == Check.Value;
                break;
            case Comparison::Kind::GreaterOrEqual:
                Passed = Value >= Check.Value;
                break;
            case Comparison::Kind::Greater:
                Passed = Value > Check.Value;
                break;
            }

            if (!Passed)
                return false;
        }

        return true;
    }

    const RE::TESCondition* ConditionsOf(const RE::TESForm* Form)
    {
        if (!Form)
            return nullptr;

        if (const auto Idle = Form->As<RE::TESIdleForm>())
            return &Idle->conditions;

        if (const auto Perk = Form->As<RE::BGSPerk>())
            return &Perk->perkConditions;

        if (const auto Effect = Form->As<RE::EffectSetting>())
            return &Effect->conditions;

        return nullptr;
    }

    const std::vector<AnimationRule>& AnimationRules()
    {
        return AnimationRuleList;
    }

    const std::vector<WeaponModeList>& WeaponModeLists()
    {
        return WeaponModeListsRead;
    }

    const std::vector<WeaponGraphEventList>& WeaponGraphEventLists()
    {
        return WeaponGraphEventListsRead;
    }

    const std::vector<std::string>& SkippedAnimationRules()
    {
        return SkippedAnimationList;
    }

    std::string AnimationRuleTarget(std::size_t Rule)
    {
        if (Rule >= AnimationTargets.size())
            return {};

        const auto& Target = AnimationTargets[Rule];

        if (Target.Weapon)
            return "weapon " + FormName(*Target.Weapon);

        if (Target.Keyword)
            return "keyword " + FormName(*Target.Keyword);

        return Target.List ? "form list " + FormName(*Target.List) : std::string{ "global" };
    }

    std::vector<std::size_t> AnimationRulesFor(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance)
    {
        std::vector<std::size_t> Found;

        for (int Pass = 0; Pass < AnimationPassCount; ++Pass)
        {
            for (std::size_t i = 0; i < AnimationTargets.size(); ++i)
            {
                const bool Hit = TargetHits(AnimationTargets[i], Pass, Base, Instance);

                if (Hit && std::ranges::find(Found, i) == Found.end())
                    Found.push_back(i);
            }
        }

        return Found;
    }

    const AnimationRule* FindAnimationRule(std::string_view Clip, RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance,
        const std::function<bool(const AnimationRule&)>& Accept)
    {
        for (int Pass = 0; Pass < AnimationPassCount; ++Pass)
        {
            for (std::size_t i = 0; i < AnimationRuleList.size(); ++i)
            {
                const auto& Rule = AnimationRuleList[i];

                if (Rule.Clip != Clip)
                    continue;

                if (TargetHits(AnimationTargets[i], Pass, Base, Instance) && Accept(Rule))
                    return &Rule;
            }
        }

        return nullptr;
    }

    std::optional<LoopRule> MatchLoop(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance)
    {
        return MatchUnlessExcluded(LoopRules, Feature::LoopedReload, Base, Instance);
    }

    std::optional<SprintRule> MatchSprint(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance)
    {
        return MatchUnlessExcluded(SprintRules, Feature::SprintTransitions, Base, Instance);
    }

    bool MatchSighted(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance)
    {
        return MatchUnlessExcluded(SightedRules, Feature::SightedReload, Base, Instance).has_value();
    }

    bool MatchAimDownSight(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance)
    {
        return MatchUnlessExcluded(AimDownSightRules, Feature::AimDownSight, Base, Instance).has_value();
    }

    std::optional<SlideRule> MatchSlide(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance)
    {
        return MatchUnlessExcluded(SlideRules, Feature::Slide, Base, Instance);
    }

    std::optional<FireLastRule> MatchFireLast(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance)
    {
        return MatchUnlessExcluded(FireLastRules, Feature::FireLast, Base, Instance);
    }

    std::optional<ActionRule> MatchAction(WeaponAction Action, RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance)
    {
        switch (Action)
        {
            case WeaponAction::Inspect:
                return MatchUnlessExcluded(InspectRules, Feature::Inspect, Base, Instance);
            case WeaponAction::AmmoCheck:
                return MatchUnlessExcluded(AmmoCheckRules, Feature::AmmoCheck, Base, Instance);
            case WeaponAction::SpecialAttack:
                return MatchUnlessExcluded(SpecialAttackRules, Feature::SpecialAttack, Base, Instance) ? std::optional<ActionRule>{ ActionRule{} } : std::nullopt;
        }

        return std::nullopt;
    }

    std::optional<TacticalRule> MatchTactical(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance)
    {
        if (!Base || IsExcluded(Feature::TacticalReload, Base, Instance))
            return std::nullopt;

        if (auto WeaponRule = TacticalRules.MatchWeapon(Base))
            return WeaponRule;

        std::optional<TacticalRule> MergedFromKeywords;

        TacticalRules.VisitKeywordMatches(Base, Instance, [&](const TacticalRule& KeywordRule)
        {
            MergedFromKeywords = MergedFromKeywords ? TacticalRule{ .FirstPerson = MergedFromKeywords->FirstPerson || KeywordRule.FirstPerson,
                                                          .ThirdPerson = MergedFromKeywords->ThirdPerson || KeywordRule.ThirdPerson } :
                                                      KeywordRule;
            return false;
        });

        return MergedFromKeywords;
    }

    std::optional<SlideLockRule> MatchSlideLock(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance)
    {
        return MatchUnlessExcluded(SlideLockRules, Feature::SlideLock, Base, Instance);
    }

    std::optional<WeaponModeRule> MatchWeaponMode(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance)
    {
        return MatchUnlessExcluded(WeaponModeRules, Feature::WeaponModeSwitch, Base, Instance);
    }

    std::optional<WeaponGraphEventsRule> MatchWeaponGraphEvents(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance)
    {
        return MatchUnlessExcluded(WeaponGraphEventRules, Feature::WeaponGraphEvents, Base, Instance);
    }

    bool MatchOverpenetration(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance)
    {
        return MatchUnlessExcluded(OverpenetrationRules, Feature::Overpenetration, Base, Instance).has_value();
    }

    bool MatchRicochet(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance)
    {
        return MatchUnlessExcluded(RicochetRules, Feature::Ricochet, Base, Instance).has_value();
    }

    bool MatchInstantHit(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance)
    {
        return MatchUnlessExcluded(InstantHitRules, Feature::InstantHit, Base, Instance).has_value();
    }

    bool MatchQuickReload(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance)
    {
        return MatchUnlessExcluded(QuickReloadRules, Feature::QuickReload, Base, Instance).has_value();
    }

    bool MatchBlockReload(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance)
    {
        return MatchUnlessExcluded(BlockReloadRules, Feature::BlockReload, Base, Instance).has_value();
    }

    std::optional<ViewmodelInertiaRule> MatchViewmodelInertia(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance)
    {
        if (!Base)
            return ViewmodelInertiaRule{};

        if (IsExcluded(Feature::ViewmodelInertia, Base, Instance))
            return std::nullopt;

        return MatchUnlessExcluded(ViewmodelInertiaRules, Feature::ViewmodelInertia, Base, Instance).value_or(ViewmodelInertiaRule{});
    }

    std::optional<WallProximityRule> MatchWallProximity(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance)
    {
        if (!Base)
            return WallProximityRule{};

        if (IsExcluded(Feature::WallProximity, Base, Instance))
            return std::nullopt;

        return MatchUnlessExcluded(WallProximityRules, Feature::WallProximity, Base, Instance).value_or(WallProximityRule{});
    }

    std::optional<float> MatchHitReaction(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance)
    {
        if (!Base)
            return 1.0f;

        if (IsExcluded(Feature::HitReaction, Base, Instance))
            return std::nullopt;

        return MatchUnlessExcluded(HitReactionRules, Feature::HitReaction, Base, Instance).value_or(HitReactionRule{}).Strength;
    }

    bool Excluded(Feature TargetFeature, RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance)
    {
        return IsExcluded(TargetFeature, Base, Instance);
    }

    RE::TESForm* LookupPluginForm(std::string_view Plugin, std::uint32_t FormID)
    {
        return LookupForm(Plugin, FormID);
    }

    std::uint32_t Generation()
    {
        return ConfigGeneration.load();
    }

    std::string_view FeatureKey(Feature TargetFeature)
    {
        const auto Known = std::ranges::find(FeatureNames, TargetFeature, &std::pair<std::string_view, Feature>::second);

        return Known != FeatureNames.end() ? Known->first : std::string_view{};
    }

    std::optional<Feature> FeatureFromKey(std::string_view Key)
    {
        const auto Known = std::ranges::find(FeatureNames, Key, &std::pair<std::string_view, Feature>::first);

        return Known != FeatureNames.end() ? std::optional{ Known->second } : std::nullopt;
    }

    std::vector<FeatureReport> Report(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance)
    {
        std::vector<FeatureReport> Reports;

        if (!Base)
            return Reports;

        std::shared_lock Lock{ PlayerLock };

        for (const auto& Named : FeatureNames)
        {
            const auto Which = Named.second;
            const auto Index = static_cast<std::size_t>(Which);
            FeatureReport Made{ .Which = Which };
            std::optional<RuleSource> Raw;

            VisitFeatureList(Which, [&](const auto& List)
            {
                if (const auto Form = List.MatchForm(Base, Instance))
                    Raw = List.SourceOf(Form);
            });

            bool OptionOn = (Which != Feature::ViewmodelInertia || Settings::ViewmodelInertia()) && (Which != Feature::WallProximity || Settings::WallProximity()) &&
                            (Which != Feature::HitReaction || Settings::HitReaction());

            if (!Raw)
            {
                switch (Which)
                {
                    case Feature::AmmoCheck:
                        Raw = RuleSource{ .Kind = SourceKind::EveryGun };
                        OptionOn = Settings::AmmoCheckEveryGun();
                        break;
                    case Feature::BulletInChamber:
                        Raw = RuleSource{ .Kind = SourceKind::PlayerOption };
                        OptionOn = Settings::BulletInChamber();
                        break;
                    case Feature::DropUnspentAmmo:
                        Raw = RuleSource{ .Kind = SourceKind::PlayerOption };
                        OptionOn = Settings::DropUnspentAmmo();
                        break;
                    case Feature::ManualReload:
                        Raw = RuleSource{ .Kind = SourceKind::PlayerOption };
                        OptionOn = Settings::ManualReload();
                        break;
                    case Feature::ViewmodelInertia:
                    case Feature::WallProximity:
                    case Feature::HitReaction:
                        Raw = RuleSource{ .Kind = SourceKind::PlayerOption };
                        break;
                    default:
                        break;
                }
            }

            if (!Raw)
            {
                Reports.push_back(std::move(Made));
                continue;
            }

            RuleSource Shown = *Raw;
            Made.State = OptionOn ? FeatureState::On : FeatureState::OptionOff;

            if (const auto Form = ExclusionRules[Index].MatchForm(Base, Instance))
            {
                Made.State = FeatureState::ExcludedByMod;
                Shown = ExclusionRules[Index].SourceOf(Form);
            }
            else if (const auto PlayerForm = PlayerExclusionRules[Index].MatchForm(Base, Instance))
            {
                const auto Excluder = static_cast<const RE::TESForm*>(PlayerForm);
                Made.State = FeatureState::ExcludedByPlayer;
                Shown = RuleSource{ .Kind = Excluder->Is<RE::BGSKeyword>() ? SourceKind::Keyword : SourceKind::Weapon, .Name = FormName(*Excluder) };
            }

            Made.Kind = Shown.Kind;
            Made.File = std::move(Shown.File);
            Made.Name = std::move(Shown.Name);
            Reports.push_back(std::move(Made));
        }

        return Reports;
    }

    std::vector<const RE::BGSKeyword*> TargetKeywords(RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance)
    {
        std::vector<const RE::BGSKeyword*> Keywords;

        if (!Base)
            return Keywords;

        const auto Add = [&](RE::BGSKeyword* Keyword)
        {
            if (!Keyword || std::ranges::find(Keywords, Keyword) != Keywords.end())
                return RE::BSContainer::ForEachResult::kContinue;

            const auto EditorID = Keyword->GetFormEditorID();
            const bool Anims = EditorID && _strnicmp(EditorID, "Anims", 5) == 0;

            if ((Anims || KeywordUsed(Keyword)) && FileAndLocalID(*Keyword))
                Keywords.push_back(Keyword);

            return RE::BSContainer::ForEachResult::kContinue;
        };

        Base->ForEachKeyword(Add);

        if (Instance && Instance->keywords)
            Instance->keywords->ForEachKeyword(Add);

        return Keywords;
    }

    bool TogglePlayerExclusion(const RE::TESForm* Target, Feature TargetFeature, RE::TESObjectWEAP* Base, const RE::TESObjectWEAP::InstanceData* Instance)
    {
        if (!Target || !Base || TargetFeature >= Feature::Count)
            return false;

        std::unique_lock Lock{ PlayerLock };

        if (PlayerExclusionRules[static_cast<std::size_t>(TargetFeature)].Match(Base, Instance))
        {
            for (auto& Entry : PlayerData)
            {
                if (Hits(Entry, Base, Instance))
                    std::erase(Entry.Features, TargetFeature);
            }

            REX::INFO("Player exclusions: {} back on for {:08X}", FeatureKey(TargetFeature), Base->GetFormID());
        }
        else
        {
            const auto Origin = FileAndLocalID(*Target);

            if (!Origin)
                return false;

            auto Entry = std::ranges::find_if(PlayerData, [&](const PlayerExclusion& Known) { return Known.Form == Target; });

            if (Entry == PlayerData.end())
            {
                PlayerData.push_back({ .Plugin = Origin->first, .LocalID = Origin->second, .Keyword = Target->Is<RE::BGSKeyword>(), .Form = Target });
                Entry = std::prev(PlayerData.end());
            }

            if (std::ranges::find(Entry->Features, TargetFeature) == Entry->Features.end())
            {
                Entry->Features.push_back(TargetFeature);
                std::ranges::sort(Entry->Features);
            }

            REX::INFO("Player exclusions: {} excluded for {} {:08X}", FeatureKey(TargetFeature), Entry->Keyword ? "keyword" : "weapon", Target->GetFormID());
        }

        std::erase_if(PlayerData, [](const PlayerExclusion& Entry) { return Entry.Features.empty(); });
        RebuildPlayerRules();
        SavePlayerExclusions();

        return true;
    }

    std::vector<PlayerExclusion> PlayerExclusions()
    {
        std::shared_lock Lock{ PlayerLock };

        return PlayerData;
    }

    bool RemovePlayerExclusion(std::size_t Index, std::optional<Feature> TargetFeature)
    {
        std::unique_lock Lock{ PlayerLock };

        if (Index >= PlayerData.size())
            return false;

        if (TargetFeature)
            std::erase(PlayerData[Index].Features, *TargetFeature);
        else
            PlayerData[Index].Features.clear();

        REX::INFO("Player exclusions: {} removed from {} 0x{:06X} ({})", TargetFeature ? FeatureKey(*TargetFeature) : "everything"sv,
            PlayerData[Index].Plugin, PlayerData[Index].LocalID, PlayerData[Index].Keyword ? "keyword" : "weapon");

        std::erase_if(PlayerData, [](const PlayerExclusion& Entry) { return Entry.Features.empty(); });
        RebuildPlayerRules();
        SavePlayerExclusions();

        return true;
    }
}
