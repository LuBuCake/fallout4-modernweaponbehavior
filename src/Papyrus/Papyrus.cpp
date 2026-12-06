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

#include "Papyrus.h"
#include "Animation/DynamicLoop.h"
#include "HUD/AmmoCheckDisplay.h"
#include "Weapon/FireMode.h"
#include "Weapon/LowerWeapon.h"
#include "Settings/Settings.h"

#include <variant>

namespace
{
    constexpr std::string_view ScriptName = "MWB";

    using GlobalFunctionSelf = std::monostate;

    bool Send(std::string_view Event)
    {
        const auto Player = RE::PlayerCharacter::GetSingleton();
        const bool Accepted = Player && Player->NotifyAnimationGraphImpl(RE::BSFixedString{ Event });

        if (Settings::VerboseLog())
            REX::INFO("Papyrus: {} {}", Event, Accepted ? "accepted" : "refused");

        return Accepted;
    }

    bool InspectNative(GlobalFunctionSelf)
    {
        return Papyrus::Inspect();
    }

    bool AmmoCheckNative(GlobalFunctionSelf)
    {
        return Papyrus::AmmoCheck();
    }

    bool SpecialAttack(GlobalFunctionSelf)
    {
        return Send("MWB_SpecialAttack");
    }

    bool StopArmAnimation(GlobalFunctionSelf)
    {
        return Send("MWB_ArmStop");
    }

    bool EndDynamicLoop(GlobalFunctionSelf, RE::Actor* Actor)
    {
        return DynamicLoop::End(Actor) > 0;
    }

    bool ReleaseDynamicLoop(GlobalFunctionSelf, RE::Actor* Actor)
    {
        return DynamicLoop::Release(Actor) > 0;
    }

    bool IsDynamicLoopActive(GlobalFunctionSelf, RE::Actor* Actor)
    {
        return DynamicLoop::Looping(Actor);
    }

    bool SwitchFireModeNative(GlobalFunctionSelf)
    {
        return Papyrus::SwitchFireMode();
    }

    bool ToggleLowerWeaponNative(GlobalFunctionSelf)
    {
        return Papyrus::ToggleLowerWeapon();
    }
}

namespace Papyrus
{
    void Register()
    {
        const auto PapyrusInterface = F4SE::GetPapyrusInterface();

        if (!PapyrusInterface)
        {
            REX::WARN("No F4SE Papyrus interface: MWB.Inspect, MWB.AmmoCheck, MWB.SpecialAttack, MWB.StopArmAnimation, MWB.SwitchFireMode, MWB.ToggleLowerWeapon and the dynamic loop functions will not exist");
            return;
        }

        PapyrusInterface->Register([](RE::BSScript::IVirtualMachine* VM)
        {
            if (!VM)
                return false;

            VM->BindNativeMethod(ScriptName, "Inspect", InspectNative);
            VM->BindNativeMethod(ScriptName, "AmmoCheck", AmmoCheckNative);
            VM->BindNativeMethod(ScriptName, "SpecialAttack", SpecialAttack);
            VM->BindNativeMethod(ScriptName, "StopArmAnimation", StopArmAnimation);
            VM->BindNativeMethod(ScriptName, "SwitchFireMode", SwitchFireModeNative);
            VM->BindNativeMethod(ScriptName, "ToggleLowerWeapon", ToggleLowerWeaponNative);
            VM->BindNativeMethod(ScriptName, "EndDynamicLoop", EndDynamicLoop);
            VM->BindNativeMethod(ScriptName, "ReleaseDynamicLoop", ReleaseDynamicLoop);
            VM->BindNativeMethod(ScriptName, "IsDynamicLoopActive", IsDynamicLoopActive);
            REX::INFO("Papyrus functions registered on \"{}\"", ScriptName);

            return true;
        });
    }

    bool Inspect()
    {
        return Send("MWB_Inspect");
    }

    bool AmmoCheck()
    {
        if (const auto Shown = AmmoCheckDisplay::ShowWithoutAnimation())
            return *Shown;

        return Send("MWB_AmmoCheck");
    }

    bool SwitchFireMode()
    {
        if (const auto Switched = FireMode::SwitchWithoutAnimation())
            return *Switched;

        return Send("MWB_SwitchFireModeStart");
    }

    bool ToggleLowerWeapon()
    {
        return LowerWeapon::Toggle();
    }
}
