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

#include "Conditions.h"
#include "Config/WeaponConfig.h"
#include "Core/GunState.h"
#include "Sprint/Slide.h"
#include "Sprint/TacticalSprint.h"

#include <array>
#include <memory>
#include <unordered_map>

namespace
{
    using ConditionSet = WeaponConfig::AnimationConditions;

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

    std::atomic<bool> Ready{ false };

    template <class T>
    void CacheForm(std::vector<const T*>& List, const T* Form)
    {
        if (Cached.Index.contains(Form))
            return;

        Cached.Index.emplace(Form, List.size());
        List.push_back(Form);
    }

    void CacheConditions(const ConditionSet& When)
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

    [[nodiscard]] bool ActorHas(const RE::Actor& Actor, const RE::BGSKeyword* Keyword)
    {
        return Actor.HasKeyword(Keyword) || (Actor.race && Actor.race->HasKeyword(Keyword));
    }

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

    [[nodiscard]] bool WeaponHolds(const ConditionSet& When, const Core::EquippedWeapon& Weapon)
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

    [[nodiscard]] bool ActorHolds(const ConditionSet& When, RE::Actor& Actor)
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

        for (const auto& Check : When.Globals)
        {
            if (!WeaponConfig::Compare(Check.Global->value, Check.Checks))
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

    [[nodiscard]] bool AllHold(const ConditionSet& When, RE::Actor& Actor, const Core::EquippedWeapon& Weapon)
    {
        if (!WeaponHolds(When, Weapon) || !ActorHolds(When, Actor))
            return false;

        if (!When.AnyOf.empty() && std::ranges::none_of(When.AnyOf, [&](const ConditionSet& Block) { return AllHold(Block, Actor, Weapon); }))
            return false;

        return std::ranges::none_of(When.NoneOf, [&](const ConditionSet& Block) { return AllHold(Block, Actor, Weapon); });
    }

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

    void ExplainInto(const ConditionSet& When, RE::Actor& Actor, const Core::EquippedWeapon& Weapon, std::uint32_t Depth, std::vector<Conditions::Line>& Out)
    {
        const auto Add = [&](std::string Label, const auto& Set)
        {
            ConditionSet One;
            Set(One);
            Out.push_back({ .Label = std::move(Label), .Holds = AllHold(One, Actor, Weapon), .Depth = Depth });
        };

        const auto AddFlag = [&](std::string_view Key, const std::optional<bool>& Wanted, std::optional<bool> ConditionSet::* Field)
        {
            if (Wanted)
                Add(std::format("{}: {}", Key, *Wanted), [&](ConditionSet& One) { One.*Field = Wanted; });
        };

        for (const auto Keyword : When.WeaponKeywords)
            Add("weapon has keyword " + FormText(Keyword), [&](ConditionSet& One) { One.WeaponKeywords = { Keyword }; });

        for (const auto Keyword : When.NotWeaponKeywords)
            Add("weapon does not have keyword " + FormText(Keyword), [&](ConditionSet& One) { One.NotWeaponKeywords = { Keyword }; });

        for (const auto Keyword : When.ActorKeywords)
            Add("actor has keyword " + FormText(Keyword), [&](ConditionSet& One) { One.ActorKeywords = { Keyword }; });

        for (const auto Keyword : When.NotActorKeywords)
            Add("actor does not have keyword " + FormText(Keyword), [&](ConditionSet& One) { One.NotActorKeywords = { Keyword }; });

        if (!When.LoadedAmmo.empty())
            Add("currentLoadedAmmo " + ComparisonText(When.LoadedAmmo), [&](ConditionSet& One) { One.LoadedAmmo = When.LoadedAmmo; });

        if (!When.MagazinePercent.empty())
            Add("magazinePercent " + ComparisonText(When.MagazinePercent), [&](ConditionSet& One) { One.MagazinePercent = When.MagazinePercent; });

        if (!When.ReserveAmmo.empty())
            Add("reserveAmmo " + ComparisonText(When.ReserveAmmo), [&](ConditionSet& One) { One.ReserveAmmo = When.ReserveAmmo; });

        if (!When.AmmoTypes.empty())
        {
            std::string Names;

            for (const auto Ammo : When.AmmoTypes)
                Names += (Names.empty() ? "" : ", ") + FormText(Ammo);

            Add("ammoTypes " + Names, [&](ConditionSet& One) { One.AmmoTypes = When.AmmoTypes; });
        }

        if (When.Automatic)
            Add(*When.Automatic ? "fireMode: automatic"s : "fireMode: semiAutomatic"s, [&](ConditionSet& One) { One.Automatic = When.Automatic; });

        AddFlag("isAiming", When.Aiming, &ConditionSet::Aiming);
        AddFlag("isSprinting", When.Sprinting, &ConditionSet::Sprinting);
        AddFlag("isTacticalSprinting", When.TacticalSprinting, &ConditionSet::TacticalSprinting);
        AddFlag("isSliding", When.Sliding, &ConditionSet::Sliding);
        AddFlag("isSneaking", When.Sneaking, &ConditionSet::Sneaking);
        AddFlag("isMoving", When.Moving, &ConditionSet::Moving);
        AddFlag("isJumping", When.Jumping, &ConditionSet::Jumping);
        AddFlag("isSwimming", When.Swimming, &ConditionSet::Swimming);
        AddFlag("isInCombat", When.InCombat, &ConditionSet::InCombat);

        if (When.Directions)
            Add("movementDirection " + DirectionText(When.Directions), [&](ConditionSet& One) { One.Directions = When.Directions; });

        for (const auto& Check : When.Perks)
            Add(std::format("has perk {} (rank {} or more)", FormText(Check.Perk), Check.MinimumRank), [&](ConditionSet& One) { One.Perks = { Check }; });

        for (const auto Effect : When.MagicEffects)
            Add("has magic effect " + FormText(Effect), [&](ConditionSet& One) { One.MagicEffects = { Effect }; });

        for (const auto& Check : When.ActorValues)
            Add(std::format("actor value {} {}", FormText(Check.Value), ComparisonText(Check.Checks)), [&](ConditionSet& One) { One.ActorValues = { Check }; });

        for (const auto& Check : When.Globals)
            Add(std::format("global {} {}", FormText(Check.Global), ComparisonText(Check.Checks)), [&](ConditionSet& One) { One.Globals = { Check }; });

        for (const auto& Check : When.GraphVariables)
        {
            const auto Test = Check.IsTrue ? std::format("is {}", *Check.IsTrue) : ComparisonText(Check.Checks);

            Add(std::format("graph variable {} {}", Check.Name.c_str(), Test), [&](ConditionSet& One) { One.GraphVariables = { Check }; });
        }

        for (const auto Form : When.ConditionForms)
            Add("matchesConditionsOf " + FormText(Form), [&](ConditionSet& One) { One.ConditionForms = { Form }; });

        if (!When.AnyOf.empty())
        {
            const bool Any = std::ranges::any_of(When.AnyOf, [&](const ConditionSet& Block) { return AllHold(Block, Actor, Weapon); });

            Out.push_back({ .Label = "anyOf (one block must pass)", .Holds = Any, .Depth = Depth });

            for (std::size_t i = 0; i < When.AnyOf.size(); ++i)
            {
                Out.push_back({ .Label = std::format("block {}", i + 1), .Holds = AllHold(When.AnyOf[i], Actor, Weapon), .Depth = Depth + 1 });
                ExplainInto(When.AnyOf[i], Actor, Weapon, Depth + 2, Out);
            }
        }

        if (!When.NoneOf.empty())
        {
            const bool None = std::ranges::none_of(When.NoneOf, [&](const ConditionSet& Block) { return AllHold(Block, Actor, Weapon); });

            Out.push_back({ .Label = "noneOf (no block may pass)", .Holds = None, .Depth = Depth });

            for (std::size_t i = 0; i < When.NoneOf.size(); ++i)
            {
                Out.push_back({ .Label = std::format("block {} (if it passes, the rule fails)", i + 1), .Holds = AllHold(When.NoneOf[i], Actor, Weapon), .Depth = Depth + 1 });
                ExplainInto(When.NoneOf[i], Actor, Weapon, Depth + 2, Out);
            }
        }
    }
}

namespace Conditions
{
    void Initialize()
    {
        if (Ready.load())
            return;

        for (const auto& Rule : WeaponConfig::AnimationRules())
            CacheConditions(Rule.When);

        for (const auto& Modes : WeaponConfig::WeaponModeLists())
        {
            for (const auto& Mode : *Modes)
            {
                CacheConditions(Mode.When);

                if (Mode.LeaveWhen)
                    CacheConditions(*Mode.LeaveWhen);
            }
        }

        for (const auto& Events : WeaponConfig::WeaponGraphEventLists())
        {
            for (const auto& Event : *Events)
                CacheConditions(Event.When);
        }

        Cached.PerkRanks = std::make_unique<std::atomic<std::uint8_t>[]>(Cached.Perks.size());
        Cached.EffectsActive = std::make_unique<std::atomic<bool>[]>(Cached.Effects.size());
        Cached.FormsPass = std::make_unique<std::atomic<bool>[]>(Cached.Forms.size());
        Ready.store(true, std::memory_order_release);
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

    bool Holds(const ConditionSet& When, RE::Actor& Actor, const Core::EquippedWeapon& Weapon)
    {
        return Ready.load(std::memory_order_acquire) && AllHold(When, Actor, Weapon);
    }

    void Explain(const ConditionSet& When, RE::Actor& Actor, const Core::EquippedWeapon& Weapon, std::vector<Line>& Lines)
    {
        if (Ready.load(std::memory_order_acquire))
            ExplainInto(When, Actor, Weapon, 0, Lines);
    }
}
