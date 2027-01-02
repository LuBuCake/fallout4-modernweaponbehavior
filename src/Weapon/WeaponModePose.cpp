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

#include "WeaponModePose.h"
#include "Config/WeaponConfig.h"
#include "Core/EquippedWeapon.h"
#include "Weapon/WeaponBones.h"
#include "Weapon/WeaponMode.h"

namespace
{
    using WeaponBones::Layer;
    using Bones = std::vector<WeaponConfig::BoneOffset>;

    struct Posed
    {
        RE::TESObjectWEAP*                Base{ nullptr };
        RE::TESObjectWEAP::InstanceData*  Instance{ nullptr };
        std::uint32_t                     Generation{ 0 };
        WeaponConfig::WeaponModeList      Modes;
        std::optional<std::size_t>        Mode;
        float                             Blend{ 0.0f };
    };

    std::optional<Posed> Shown;
    float                Progress{ 1.0f };

    [[nodiscard]] Bones BonesOf(const Posed& Pose)
    {
        return Pose.Modes && Pose.Mode ? (*Pose.Modes)[*Pose.Mode].Bones : Bones{};
    }

    void Show(const Posed& Next)
    {
        const bool SwitchedMode = Shown && Shown->Base == Next.Base && Shown->Modes && Shown->Modes == Next.Modes;
        const auto ID = Next.Base ? Next.Base->GetFormID() : 0u;

        if (SwitchedMode && Shown->Mode == Next.Mode)
        {
            Shown = Next;
            return;
        }

        const bool Blends = SwitchedMode && Next.Blend > 0.0f;

        WeaponBones::SetBones(Layer::LastMode, Blends ? BonesOf(*Shown) : Bones{}, ID);
        WeaponBones::SetBones(Layer::CurrentMode, BonesOf(Next), ID);
        Progress = Blends ? 0.0f : 1.0f;
        Shown = Next;
    }
}

namespace WeaponModePose
{
    void Tick(RE::PlayerCharacter* Player, float Delta)
    {
        if (!Player)
            return;

        std::optional<Core::EquippedWeapon> Weapon;

        if (!Core::TryGetEquippedWeapon(Player, Weapon))
            return;

        Posed Next{ .Base = Weapon ? Weapon->Base : nullptr, .Instance = Weapon ? Weapon->Instance : nullptr, .Generation = WeaponConfig::Generation() };

        if (!Shown || Shown->Base != Next.Base || Shown->Instance != Next.Instance || Shown->Generation != Next.Generation)
        {
            if (const auto Rule = Next.Base ? WeaponConfig::MatchWeaponMode(Next.Base, Next.Instance) : std::nullopt)
            {
                Next.Modes = Rule->Modes;
                Next.Blend = Rule->Blend;
                Next.Mode = Next.Instance ? WeaponMode::Current(Player, *Weapon, Rule->Modes) : std::nullopt;
            }

            Show(Next);
        }

        if (Progress < 1.0f)
            Progress = (std::min)(1.0f, Progress + Delta / Shown->Blend);

        const float Weight = WeaponBones::Smooth(Progress);
        WeaponBones::SetWeight(Layer::LastMode, 1.0f - Weight);
        WeaponBones::SetWeight(Layer::CurrentMode, Weight);
    }

    void Reset()
    {
        for (const auto PoseLayer : { Layer::LastMode, Layer::CurrentMode })
        {
            WeaponBones::SetBones(PoseLayer, {}, 0);
            WeaponBones::SetWeight(PoseLayer, 0.0f);
        }

        Shown.reset();
        Progress = 1.0f;
    }
}
