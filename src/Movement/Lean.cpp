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

#include "Lean.h"
#include "Core/CodeScan.h"
#include "Core/EquippedWeapon.h"
#include "Core/SolidRay.h"
#include "Movement/LeanPose.h"
#include "Reload/SightedReload.h"
#include "Settings/Settings.h"
#include "Viewmodel/ViewmodelSituation.h"

namespace
{
    constexpr REL::ID     AimButtonID{ 437499, 2234892 };
    constexpr REL::ID     CanAimID{ 1278889, 2233936 };
    constexpr std::size_t AimButtonScanSize = 0x200;

    constexpr std::size_t    CameraUpdateSlot = 0x0B;
    constexpr std::ptrdiff_t AimRefusedFlag = 0x8A;

    constexpr float QuickFrequency = 22.0f;
    constexpr float SmoothFrequency = 7.0f;
    constexpr float Damping = 0.95f;
    constexpr float MaximumDelta = 0.1f;
    constexpr float StillLean = 0.002f;

    constexpr float EyeMargin = 14.0f;
    constexpr float ArmorMargin = 22.0f;
    constexpr float ClosestMargin = 6.0f;
    constexpr float CameraMargin = 10.0f;
    constexpr float FarthestCamera = 400.0f;
    constexpr float UnknownEyeHeight = 110.0f;

    constexpr std::array<float, 2> RoomHeights{ 0.0f, -16.0f };

    constexpr float                AutomaticInterval = 0.05f;
    constexpr float                AutomaticRelease = 0.25f;
    constexpr float                BlockedDistance = 90.0f;
    constexpr float                ClearDistance = 160.0f;
    constexpr std::array<float, 3> AutomaticSteps{ 0.5f, 0.75f, 1.0f };

    constexpr float BodyShiftShare = 0.4f;
    constexpr float BodyBendShare = 0.85f;
    constexpr float GreatestBend = 35.0f;
    constexpr float GreatestBodyPitch = 0.785398f;

    std::optional<std::uintptr_t> CallSite;

    std::atomic<bool> LeftHeld{ false };
    std::atomic<bool> RightHeld{ false };
    std::atomic<int>  LastPressed{ 0 };
    std::atomic<int>  Toggled{ 0 };

    ViewmodelMath::Spring Leaning;
    int                   Automatic{ 0 };
    int                   LoggedSide{ 0 };
    float                 SinceAutomatic{ 0.0f };
    float                 SinceBlocked{ 0.0f };
    float                 ShownSide{ 0.0f };
    std::atomic<float>    CameraSide{ 0.0f };

    struct Sight
    {
        RE::TESObjectCELL* Cell{ nullptr };
        RE::NiPoint3       Eye;
        RE::NiPoint3       Forward;
        RE::NiPoint3       Right;
        float              BodyShare{ 1.0f };
        float              Margin{ EyeMargin };
    };

    [[nodiscard]] RE::ThirdPersonState* ThirdPersonCamera()
    {
        const auto Camera = RE::PlayerCamera::GetSingleton();
        const auto State = Camera ? Camera->currentState.get() : nullptr;

        return State && State == Camera->cameraStates[RE::CameraState::k3rdPerson].get() ? static_cast<RE::ThirdPersonState*>(State) : nullptr;
    }

    [[nodiscard]] bool CameraAllows()
    {
        const auto Camera = RE::PlayerCamera::GetSingleton();
        const auto State = Camera ? Camera->currentState.get() : nullptr;

        if (!State)
            return false;

        constexpr std::array Allowed{ RE::CameraState::kFirstPerson, RE::CameraState::kIronSights, RE::CameraState::kPCTransition, RE::CameraState::k3rdPerson };

        return std::ranges::any_of(Allowed, [&](RE::CameraState Each) { return State == Camera->cameraStates[Each].get(); });
    }

    [[nodiscard]] bool MenuHoldsPlayer()
    {
        static const std::array<RE::BSFixedString, 5> Menus{ "PipboyMenu", "DialogueMenu", "TerminalMenu", "LockpickingMenu", "VATSMenu" };
        const auto                                    UI = RE::UI::GetSingleton();

        return UI && std::ranges::any_of(Menus, [UI](const RE::BSFixedString& Name) { return UI->GetMenuOpen(Name); });
    }

    [[nodiscard]] bool CanLean(RE::PlayerCharacter* Player)
    {
        return CameraAllows() && !MenuHoldsPlayer() && !Player->IsDead(false) && ViewmodelSituation::Of(Player) != ViewmodelSituation::Situation::Sprinting;
    }

    [[nodiscard]] int Manual()
    {
        if (Settings::LeanToggle())
            return Toggled.load();

        const bool Left = LeftHeld.load();
        const bool Right = RightHeld.load();

        if (Left && Right)
            return LastPressed.load();

        return Right ? 1 : Left ? -1 : 0;
    }

    void OnButton(int Side, bool Pressed)
    {
        (Side < 0 ? LeftHeld : RightHeld) = Pressed;

        if (!Pressed)
            return;

        LastPressed = Side;
        Toggled = Toggled.load() == Side ? 0 : Side;
    }

    [[nodiscard]] std::optional<Sight> Look(RE::PlayerCharacter* Player)
    {
        static const RE::BSFixedString HeadNode{ "Head" };

        const auto Camera = RE::PlayerCamera::GetSingleton();
        const auto Root = Camera ? Camera->cameraRoot.get() : nullptr;
        const auto Cell = Player->GetParentCell();

        if (!Root || !Cell)
            return std::nullopt;

        const auto  ThirdPerson = ThirdPersonCamera();
        const float Heading = Player->data.angle.z;
        const auto& Facing = Root->world.rotate.entry[1];
        const float Yaw = ThirdPerson ? std::atan2(Facing.x, Facing.y) : Heading;
        const float Pitch = Player->data.angle.x;

        Sight Seen;
        Seen.Cell = Cell;
        Seen.Forward = { std::sin(Yaw) * std::cos(Pitch), std::cos(Yaw) * std::cos(Pitch), -std::sin(Pitch) };
        Seen.Right = { std::cos(Yaw), -std::sin(Yaw), 0.0f };
        Seen.BodyShare = std::cos(Yaw - Heading);
        Seen.Margin = RE::PowerArmor::ActorInPowerArmor(*Player) ? ArmorMargin : EyeMargin;

        if (!Player->Is3rdPersonVisible())
        {
            Seen.Eye = Root->world.translate - Seen.Right * ShownSide;
            const auto Apart = Seen.Eye - Player->data.location;

            if (Apart.x * Apart.x + Apart.y * Apart.y + Apart.z * Apart.z <= FarthestCamera * FarthestCamera)
                return Seen;
        }

        const auto Body = Player->Get3D();
        const auto Head = Body ? Body->GetObjectByName(HeadNode) : nullptr;
        Seen.Eye = Player->data.location;
        Seen.Eye.z += Head ? Head->world.translate.z - Player->data.location.z : UnknownEyeHeight;

        return Seen;
    }

    [[nodiscard]] float FreeLength(const Sight& Seen, int Side, float Distance)
    {
        const float Reach = Distance + Seen.Margin;
        float       Free = 1.0f;

        for (const auto Height : RoomHeights)
        {
            auto From = Seen.Eye;
            From.z += Height;
            Free = (std::min)(Free, SolidRay::FreeFraction(Seen.Cell, From, From + Seen.Right * (Reach * static_cast<float>(Side))));
        }

        return Free * Reach;
    }

    [[nodiscard]] bool Clear(const Sight& Seen, const RE::NiPoint3& From, float Distance)
    {
        return SolidRay::FreeFraction(Seen.Cell, From, From + Seen.Forward * Distance) >= 1.0f;
    }

    [[nodiscard]] int OpenSide(const Sight& Seen)
    {
        const float                Distance = Settings::LeanDistance();
        const std::array<int, 2>   Sides{ Automatic != 0 ? Automatic : 1, Automatic != 0 ? -Automatic : -1 };
        const std::array<float, 2> Rooms{ FreeLength(Seen, Sides[0], Distance) - Seen.Margin, FreeLength(Seen, Sides[1], Distance) - Seen.Margin };

        for (const auto Step : AutomaticSteps)
        {
            for (std::size_t i = 0; i < Sides.size(); ++i)
            {
                const float Offset = Distance * Step;

                if (Rooms[i] >= Offset && Clear(Seen, Seen.Eye + Seen.Right * (Offset * static_cast<float>(Sides[i])), ClearDistance))
                    return Sides[i];
            }
        }

        return 0;
    }

    [[nodiscard]] bool AimingGun(RE::PlayerCharacter* Player)
    {
        if (!Player->GetWeaponMagicDrawn())
            return false;

        const auto Weapon = Core::GetEquippedWeapon(Player);

        if (!Weapon || !Weapon->Base || Weapon->Base->weaponData.type.get() != RE::WEAPON_TYPE::kGun)
            return false;

        return SightedReload::AimButtonHeld() || ViewmodelSituation::Of(Player) == ViewmodelSituation::Situation::Aiming;
    }

    void UpdateAutomatic(RE::PlayerCharacter* Player, const Sight& Seen, float Delta)
    {
        if (!Settings::LeanAutomatic() || !AimingGun(Player))
        {
            Automatic = 0;
            SinceAutomatic = AutomaticInterval;
            SinceBlocked = 0.0f;
            return;
        }

        SinceAutomatic += Delta;
        SinceBlocked += Delta;

        if (SinceAutomatic < AutomaticInterval)
            return;

        SinceAutomatic = 0.0f;

        if (Clear(Seen, Seen.Eye, BlockedDistance))
        {
            if (SinceBlocked >= AutomaticRelease)
                Automatic = 0;

            return;
        }

        SinceBlocked = 0.0f;

        if (const auto Side = OpenSide(Seen); Side != 0)
            Automatic = Side;
    }

    void LogSide(int Side, float Room)
    {
        if (Side == std::exchange(LoggedSide, Side) || !Settings::VerboseLog())
            return;

        REX::INFO("Lean: {}{}, {:.1f} units free", Side > 0 ? "right" : Side < 0 ? "left" : "upright", Side != 0 && Manual() == 0 ? " (automatic)" : "", Room);
    }

    void Show(RE::PlayerCharacter* Player, const Sight& Seen)
    {
        const float Side = Leaning.Position * Settings::LeanDistance();

        if (!Player->Is3rdPersonVisible())
        {
            CameraSide = 0.0f;
            ShownSide = Side;
            LeanPose::ShowFirstPerson(Player, { Side, Leaning.Position * Settings::LeanAngle() });
            return;
        }

        const float Pitch = Player->GetWeaponMagicDrawn() ? std::clamp(Player->data.angle.x, -GreatestBodyPitch, GreatestBodyPitch) : 0.0f;
        const float Bend = (std::min)(Settings::LeanDistance() * BodyBendShare, GreatestBend) * Leaning.Position;

        CameraSide = Side;
        ShownSide = 0.0f;
        LeanPose::ShowThirdPerson(Player, { Side * BodyShiftShare * Seen.BodyShare, Bend * Seen.BodyShare, Pitch });
    }

    void Straighten()
    {
        Leaning = {};
        ShownSide = 0.0f;
        CameraSide = 0.0f;
        LeanPose::Hide();
    }

    void UpdateVanilla()
    {
        static const auto                                      Collection = RE::GameSettingCollection::GetSingleton();
        static const std::array<RE::Setting*, 2>               Counts{ Collection ? Collection->GetSetting("iPlayerCoverPeekIntervalCount") : nullptr,
            Collection ? Collection->GetSetting("iPlayerCoverPeekOverIntervalCount") : nullptr };
        static std::array<std::optional<std::int32_t>, 2> Vanilla;

        const bool Replace = Settings::Lean() && Settings::LeanReplacesVanilla();

        for (std::size_t i = 0; i < Counts.size(); ++i)
        {
            if (!Counts[i])
                continue;

            const auto Current = Counts[i]->GetInt();

            if (Replace && Current != 0)
            {
                Vanilla[i] = Current;
                Counts[i]->SetInt(0);
                REX::INFO("Lean: the vanilla lean is off ({} steps before)", Current);
            }
            else if (!Replace && Vanilla[i])
            {
                if (Current == 0)
                    Counts[i]->SetInt(*Vanilla[i]);

                Vanilla[i].reset();
                REX::INFO("Lean: the vanilla lean is back ({} steps)", Counts[i]->GetInt());
            }
        }
    }

    struct CanAim
    {
        static bool Thunk(RE::PlayerCharacter* Player)
        {
            if (Original(Player))
                return true;

            const auto Controls = RE::PlayerControls::GetSingleton();

            if (!Player || !Settings::Lean() || !Player->coverData.gunBlocked || Player->Is3rdPersonVisible() || !CanLean(Player) ||
                (Controls && *(reinterpret_cast<const std::uint8_t*>(Controls) + AimRefusedFlag) != 0))
                return false;

            if (Manual() != 0)
                return true;

            if (!Settings::LeanAutomatic())
                return false;

            const auto Seen = Look(Player);
            const auto Side = Seen ? OpenSide(*Seen) : 0;

            if (Side == 0)
                return false;

            Automatic = Side;
            SinceBlocked = 0.0f;
            return true;
        }

        inline static REL::Relocation<decltype(Thunk)> Original;
    };

    void MoveCamera(RE::ThirdPersonState* State)
    {
        const float Side = CameraSide.load();
        const auto  Player = RE::PlayerCharacter::GetSingleton();
        const auto  Camera = RE::PlayerCamera::GetSingleton();
        const auto  Root = Camera ? Camera->cameraRoot.get() : nullptr;

        if (Side == 0.0f || !Player || !Root || State != ThirdPersonCamera())
            return;

        const auto& Across = Root->local.rotate.entry[0];
        const float Length = std::sqrt(Across.x * Across.x + Across.y * Across.y);

        if (Length < 0.1f)
            return;

        const RE::NiPoint3 Way{ Across.x * std::copysign(1.0f / Length, Side), Across.y * std::copysign(1.0f / Length, Side), 0.0f };
        const float        Reach = std::abs(Side) + CameraMargin;
        const auto         Cell = Player->GetParentCell();
        const float        Free = Cell ? SolidRay::FreeFraction(Cell, State->translation, State->translation + Way * Reach) * Reach : Reach;

        State->translation += Way * std::clamp(Free - CameraMargin, 0.0f, std::abs(Side));
        Root->local.translate = State->translation;

        RE::NiUpdateData Data;
        Root->Update(Data);
    }

    struct ThirdPersonUpdate
    {
        static void Thunk(RE::ThirdPersonState* This, RE::BSTSmartPointer<RE::TESCameraState>& Next)
        {
            Original(This, Next);
            MoveCamera(This);
        }

        inline static REL::Relocation<decltype(Thunk)> Original;
    };

    void InstallCamera()
    {
        REL::Relocation<std::uintptr_t> Vtable{ RE::VTABLE::ThirdPersonState[0] };

        if (CodeScan::VtableClassName(Vtable.address()) != ".?AVThirdPersonState@@"sv)
        {
            REX::ERROR("Lean: vtable id {:X} is not ThirdPersonState's. The camera doesn't follow the lean in third person.", Vtable.address());
            return;
        }

        ThirdPersonUpdate::Original = Vtable.write_vfunc(CameraUpdateSlot, ThirdPersonUpdate::Thunk);
        REX::INFO("Lean: third person camera hooked");
    }
}

namespace Lean
{
    void FindCall()
    {
        CallSite = CodeScan::FindDirectCall(REL::Relocation<std::uintptr_t>{ AimButtonID }.address(), REL::Relocation<std::uintptr_t>{ CanAimID }.address(), AimButtonScanSize);
    }

    void Install()
    {
        InstallCamera();

        if (!CallSite || !CodeScan::IsDirectCall(*CallSite))
        {
            REX::WARN("Lean: the cover check of the aim button was not found. Aiming right in front of a wall waits for the lean to finish.");
            return;
        }

        CanAim::Original = REL::GetTrampoline().write_call<5>(*CallSite, CanAim::Thunk);
        REX::INFO("Lean: cover check of the aim button at {:X}, chaining to {:X}", *CallSite, CanAim::Original.address());
    }

    void LeftButton(bool Pressed)
    {
        OnButton(-1, Pressed);
    }

    void RightButton(bool Pressed)
    {
        OnButton(1, Pressed);
    }

    void Tick(RE::PlayerCharacter* Player, float Delta)
    {
        if (!Player)
            return;

        UpdateVanilla();

        if (!Settings::Lean())
        {
            if (Leaning.Position != 0.0f || Toggled.load() != 0)
                Reset();

            return;
        }

        if (Delta <= 0.0f)
            return;

        const auto Seen = Look(Player);
        const bool Allowed = Seen && CanLean(Player);

        if (!Allowed)
            Toggled = 0;

        if (!Seen)
        {
            Straighten();
            return;
        }

        UpdateAutomatic(Player, *Seen, Delta);

        const float Distance = Settings::LeanDistance();
        const int   Chosen = !Allowed ? 0 : Manual() != 0 ? Manual() : Automatic;
        const int   Facing = Chosen != 0 ? Chosen : Leaning.Position > StillLean ? 1 : Leaning.Position < -StillLean ? -1 : 0;
        const float Free = Facing != 0 ? FreeLength(*Seen, Facing, Distance) : 0.0f;
        const float Room = std::clamp((Free - Seen->Margin) / Distance, 0.0f, 1.0f);
        const float Limit = std::clamp((Free - ClosestMargin) / Distance, 0.0f, 1.0f);

        LogSide(Chosen, Free);
        Leaning.Step(static_cast<float>(Chosen) * Room, std::lerp(QuickFrequency, SmoothFrequency, Settings::LeanSmoothness()), Damping, (std::min)(Delta, MaximumDelta));

        if (Facing > 0 && Leaning.Position > Limit)
            Leaning = { Limit, 0.0f };
        else if (Facing < 0 && Leaning.Position < -Limit)
            Leaning = { -Limit, 0.0f };

        if (Chosen == 0 && std::abs(Leaning.Position) < StillLean && std::abs(Leaning.Velocity) < StillLean * 10.0f)
        {
            Straighten();
            return;
        }

        Show(Player, *Seen);
    }

    void Reset()
    {
        Toggled = 0;
        Automatic = 0;
        LoggedSide = 0;
        SinceAutomatic = 0.0f;
        SinceBlocked = 0.0f;
        Straighten();
    }
}
