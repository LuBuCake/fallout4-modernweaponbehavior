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

#include "VanillaMovement.h"
#include "Core/GunState.h"
#include "Settings/Settings.h"

namespace
{
    constexpr std::size_t    PollSlot = 1;
    constexpr std::ptrdiff_t ChannelValue = 0x18;
    constexpr std::ptrdiff_t RawOwner = 0x20;
    constexpr std::ptrdiff_t SmoothedOwner = 0x40;
    constexpr float          SmallestWeight = 0.01f;
    constexpr float          NoBlockedDistance = 1.0f;

    std::atomic<float> TurningScale{ 1.0f };

    template <std::ptrdiff_t Owner, std::size_t Index>
    struct PollChannel
    {
        static void Thunk(void* This, bool Force)
        {
            Original(This, Force);

            const auto Scale = TurningScale.load(std::memory_order_relaxed);

            if (Scale == 1.0f)
                return;

            const auto Address = reinterpret_cast<std::uintptr_t>(This);

            if (*reinterpret_cast<RE::Actor* const*>(Address + Owner) == RE::PlayerCharacter::GetSingleton())
                *reinterpret_cast<float*>(Address + ChannelValue) *= Scale;
        }

        inline static REL::Relocation<decltype(Thunk)> Original;
    };

    [[nodiscard]] bool IsChannelVtable(std::uintptr_t Vtable, std::string_view Name)
    {
        struct CompleteObjectLocator
        {
            std::uint32_t Signature;
            std::uint32_t Offset;
            std::uint32_t CdOffset;
            std::uint32_t TypeDescriptor;
        };

        const auto Locator = *reinterpret_cast<const CompleteObjectLocator* const*>(Vtable - sizeof(void*));

        if (!Locator || Locator->Offset != 0)
            return false;

        const auto             Base = REX::FModule::GetExecutingModule().GetBaseAddress();
        const std::string_view Type{ reinterpret_cast<const char*>(Base + Locator->TypeDescriptor + 2 * sizeof(void*)) };

        return Type.starts_with(".?AV?$BSTAnimationGraphDataChannel@"sv) && Type.contains(Name);
    }

    template <std::ptrdiff_t Owner, std::size_t Index>
    [[nodiscard]] bool InstallChannel(REL::ID VtableID, std::string_view Name)
    {
        REL::Relocation<std::uintptr_t> Vtable{ VtableID };

        if (!IsChannelVtable(Vtable.address(), Name))
        {
            REX::ERROR("Vtable id {:X} is not {}'s. The vanilla movement of the weapon while turning can't be changed.", Vtable.address(), Name);
            return false;
        }

        using Hook = PollChannel<Owner, Index>;
        Hook::Original = Vtable.write_vfunc(PollSlot, Hook::Thunk);
        return true;
    }

    [[nodiscard]] bool InFirstPerson()
    {
        const auto Camera = RE::PlayerCamera::GetSingleton();

        return Camera && Camera->currentState && Camera->currentState == Camera->cameraStates[RE::CameraState::kFirstPerson];
    }

    [[nodiscard]] float WantedTurning(const RE::PlayerCharacter* Player)
    {
        if (!InFirstPerson())
            return 1.0f;

        const auto State = Core::GetGunState(Player);
        const bool Aiming = State == RE::GUN_STATE::kSighted || State == RE::GUN_STATE::kFireSighted;

        return Aiming ? Settings::VanillaTurningAiming() : Settings::VanillaTurning();
    }

    void WriteInt(RE::PlayerCharacter* Player, const RE::BSFixedString& Variable, std::int32_t Wanted)
    {
        std::int32_t Current = 0;

        if (!Player->GetGraphVariableImplInt(Variable, Current) || Current == Wanted)
            return;

        Player->SetGraphVariableInt(Variable, Wanted);

        if (Settings::VerboseLog())
            REX::INFO("Vanilla movement: {} {} -> {}", Variable.c_str(), Current, Wanted);
    }

    void WriteWeight(RE::PlayerCharacter* Player, const RE::BSFixedString& Variable, float Value)
    {
        const auto Wanted = std::clamp(Value, SmallestWeight, 1.0f);
        float      Current = 0.0f;

        if (!Player->GetGraphVariableImplFloat(Variable, Current) || std::abs(Current - Wanted) < 0.001f)
            return;

        Player->SetGraphVariableFloat(Variable, Wanted);

        if (Settings::VerboseLog())
            REX::INFO("Vanilla movement: {} {:.2f} -> {:.2f}", Variable.c_str(), Current, Wanted);
    }

    void UpdateGunDown()
    {
        static const auto           Collection = RE::GameSettingCollection::GetSingleton();
        static const auto           Distance = Collection ? Collection->GetSetting("fPlayerCoverGunBlockedDistance") : nullptr;
        static std::optional<float> Vanilla;

        if (!Distance)
            return;

        const auto Current = Distance->GetFloat();

        if (Settings::VanillaGunDown())
        {
            if (!Vanilla)
                return;

            if (Current == NoBlockedDistance)
                Distance->SetFloat(*Vanilla);

            REX::INFO("Vanilla movement: the weapon is lowered near objects again, {:.1f} units", Distance->GetFloat());
            Vanilla.reset();
            return;
        }

        if (Current == NoBlockedDistance)
            return;

        Vanilla = Current;
        Distance->SetFloat(NoBlockedDistance);
        REX::INFO("Vanilla movement: the weapon is no longer lowered near objects, {:.1f} units before", Current);
    }
}

namespace VanillaMovement
{
    void Install()
    {
        const std::array Installed{
            InstallChannel<RawOwner, 0>(RE::VTABLE::BSTAnimationGraphDataChannel_Actor_float_PlayerControllerXRawChannel_[0], "PlayerControllerXRawChannel"sv),
            InstallChannel<RawOwner, 1>(RE::VTABLE::BSTAnimationGraphDataChannel_Actor_float_PlayerControllerYRawChannel_[0], "PlayerControllerYRawChannel"sv),
            InstallChannel<SmoothedOwner, 2>(RE::VTABLE::BSTAnimationGraphDataChannel_Actor_float_PlayerPitchDeltaSmoothedChannel_[0], "PlayerPitchDeltaSmoothedChannel"sv),
            InstallChannel<SmoothedOwner, 3>(RE::VTABLE::BSTAnimationGraphDataChannel_Actor_float_ActorTurnDeltaSmoothedChannel_[0], "ActorTurnDeltaSmoothedChannel"sv),
        };

        REX::INFO("Vanilla movement: {} of {} turning channels hooked", std::ranges::count(Installed, true), Installed.size());
    }

    void Tick(RE::PlayerCharacter* Player)
    {
        if (!Player)
            return;

        static const RE::BSFixedString StopJiggle{ "iMWB_StopJiggle" };
        static const RE::BSFixedString SneakJiggle{ "iMWB_SneakJiggle" };
        static const RE::BSFixedString JumpAdditive{ "fMWB_JumpAdditive" };
        static const RE::BSFixedString TurnJiggle{ "fMWB_TurnJiggle" };

        const auto Turning = WantedTurning(Player);

        TurningScale.store(Turning, std::memory_order_relaxed);
        WriteInt(Player, StopJiggle, Settings::VanillaStopping() ? 1 : 0);
        WriteInt(Player, SneakJiggle, Settings::VanillaCrouching() ? 1 : 0);
        WriteWeight(Player, JumpAdditive, Settings::VanillaJumping());
        WriteWeight(Player, TurnJiggle, Turning);
        UpdateGunDown();
    }
}
