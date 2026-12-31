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

#include "Slide.h"
#include "Config/WeaponConfig.h"
#include "Core/EquippedWeapon.h"
#include "Hooks/ClipGeneratorHook.h"
#include "Movement/CrouchCollision.h"
#include "Settings/Settings.h"
#include "Sprint/SprintTransitions.h"

#include <numbers>

namespace
{
    constexpr float CrouchTimeout = 0.2f;
    constexpr float LoopRetryInterval = 0.1f;
    constexpr float StrayLoopTimeout = 0.3f;

    constexpr std::array SlideClips{ "MWB_WPNSlide"sv, "MWB_WPNSlideLoop"sv, "MWB_WPNSlideEnd"sv };
    constexpr std::array LoopClips{ "MWB_WPNSlideLoop"sv };

    constexpr float SlopeSmoothing = 0.15f;
    constexpr float SlopeMinimumRun = 4.0f;
    constexpr float SlopeMinimumDegrees = 5.0f;
    constexpr float SteepDegrees = 45.0f;
    constexpr float SlopeRegainRate = 1.0f;
    constexpr float StopSeconds = 0.25f;
    constexpr float SteerTurnRate = 4.0f;
    constexpr float SteerMinimumSide = 0.3f;

    constexpr std::ptrdiff_t CharacterStateOffset = 0x20;

    constexpr std::uint16_t SprintingBit = 0x100;
    constexpr std::uint32_t SneakingStance = 1;

    constexpr float Pi = std::numbers::pi_v<float>;

    constexpr std::size_t ButtonEventSlot = 0x08;

    constexpr std::size_t    AgentVtableIndex = 1;
    constexpr std::size_t    SmallDeltaSlot = 0x02;
    constexpr std::ptrdiff_t SmallDeltaOutputOffset = 0x08;
    constexpr std::size_t    OutputHeading = 2;
    constexpr std::size_t    OutputSpeed = 8;

    constexpr std::string_view PluginName = "Modern Weapon Behavior.esp"sv;
    constexpr std::uint16_t    LoopFadeOut = 120;
    constexpr REL::ID          GetLandTextureID{ 549652, 2192076 };
    constexpr std::uint32_t    SoundUsageFlags = 0x10;

    enum class SoundPart : std::uint8_t
    {
        kStart,
        kLoop,

        kCount
    };

    constexpr std::array<std::uint32_t, static_cast<std::size_t>(SoundPart::kCount)>    ImpactSetIDs{ 0x804, 0x805 };
    constexpr std::array<std::string_view, static_cast<std::size_t>(SoundPart::kCount)> SoundPartNames{ "start"sv, "loop"sv };

    constexpr std::array RefusedPrefixes{ "attack"sv, "bash"sv, "block"sv, "reload"sv, "throw"sv, "rifleSightedStart"sv, "boltCharge"sv };

    enum class Phase : std::uint8_t
    {
        kOff,
        kCommitted,
        kSliding
    };

    enum class NextClip : std::int32_t
    {
        kIdle = 0,
        kLoop = 1,
        kEnd = 2
    };

    enum class EndKind : std::uint8_t
    {
        kFinished,
        kCancelled,
        kAborted
    };

    enum class Ground : std::uint8_t
    {
        kFlat,
        kDownhill,
        kUphill
    };

    std::atomic<Phase> Current{ Phase::kOff };
    std::atomic<bool>  SwallowRelease{ false };
    float              Elapsed{ 0.0f };
    float              Lived{ 0.0f };
    float              Duration{ 0.0f };
    float              Commitment{ 0.0f };
    std::atomic<float> Progress{ 0.0f };
    bool               PlayPending{ false };
    std::atomic<bool>  OwnClip{ false };
    bool               Played{ false };
    float              LoopRetry{ 0.0f };
    bool               LoopWatch{ false };
    float              StrayLoop{ 0.0f };

    WeaponConfig::SlideRule StartRule{ .Start = false };
    bool               Crouched{ false };
    bool               SoundPending{ false };
    bool               SoundsStarted{ false };
    RE::BSSoundHandle  LoopHandle;

    std::array<RE::BGSImpactDataSet*, static_cast<std::size_t>(SoundPart::kCount)> ImpactSets{};
    bool                                                                          ImpactSetsSearched{ false };
    std::unordered_map<std::uint32_t, RE::BGSMaterialType*> Materials;

    std::atomic<float> SprintHeading{ 0.0f };
    std::atomic<float> SprintSpeed{ 0.0f };
    std::atomic<bool>  HaveSprintMovement{ false };
    std::atomic<float> StartHeading{ 0.0f };
    std::atomic<float> StartSpeed{ 0.0f };
    std::atomic<float> SlopeBoost{ 1.0f };
    std::atomic<float> SlopeHold{ 0.0f };
    bool               Steering{ false };

    RE::NiPoint3 LastPosition;
    bool         HaveLastPosition{ false };
    float        SlopeRise{ 0.0f };
    float        SlopeRun{ 0.0f };
    Ground       LastGround{ Ground::kFlat };
    bool         HeldBySlope{ false };
    bool         SlopeEnding{ false };

    [[nodiscard]] float Wrap(float Angle)
    {
        return std::remainder(Angle, 2.0f * Pi);
    }

    [[nodiscard]] bool TagStarts(const RE::BSFixedString& Tag, std::string_view Prefix)
    {
        const std::string_view Text{ Tag.c_str() };

        return Text.size() >= Prefix.size() && _strnicmp(Text.data(), Prefix.data(), Prefix.size()) == 0;
    }

    [[nodiscard]] bool InFirstPerson(RE::PlayerCharacter* Player)
    {
        return !Player->Is3rdPersonVisible();
    }

    [[nodiscard]] bool Sprinting(const RE::PlayerCharacter* Player)
    {
        return (static_cast<std::uint16_t>(Player->moveMode) & SprintingBit) != 0;
    }

    [[nodiscard]] bool Sneaking(const RE::PlayerCharacter* Player)
    {
        return Player->stance == SneakingStance;
    }

    bool Send(RE::PlayerCharacter* Player, const char* Event, bool LogRefused = true)
    {
        const bool Accepted = Player->NotifyAnimationGraphImpl(RE::BSFixedString{ Event });

        if (Settings::VerboseLog() && (Accepted || LogRefused))
            REX::INFO("Slide: {} {}", Event, Accepted ? "accepted" : "refused");

        return Accepted;
    }

    void SetNext(RE::PlayerCharacter* Player, NextClip Next)
    {
        static const RE::BSFixedString Variable{ "iMWB_SlideNext" };
        Player->SetGraphVariableInt(Variable, static_cast<std::int32_t>(Next));
    }

    [[nodiscard]] RE::BGSImpactDataSet* ImpactSet(SoundPart Part)
    {
        if (!ImpactSetsSearched)
        {
            ImpactSetsSearched = true;

            for (std::size_t i = 0; i < ImpactSets.size(); ++i)
            {
                const auto Form = WeaponConfig::LookupPluginForm(PluginName, ImpactSetIDs[i]);
                ImpactSets[i] = Form ? Form->As<RE::BGSImpactDataSet>() : nullptr;

                if (!ImpactSets[i])
                    REX::WARN("Slide: the {} sound set ({:03X} in {}) not found. The slide plays no {} sound.", SoundPartNames[i], ImpactSetIDs[i], PluginName, SoundPartNames[i]);
            }
        }

        return ImpactSets[static_cast<std::size_t>(Part)];
    }

    [[nodiscard]] RE::BGSMaterialType* MaterialFromID(std::uint32_t ID)
    {
        if (Materials.empty())
        {
            if (const auto DataHandler = RE::TESDataHandler::GetSingleton())
            {
                for (const auto Material : DataHandler->GetFormArray<RE::BGSMaterialType>())
                {
                    if (Material)
                        Materials.emplace(Material->materialID, Material);
                }
            }
        }

        const auto Found = Materials.find(ID);

        return Found != Materials.end() ? Found->second : nullptr;
    }

    [[nodiscard]] RE::TESLandTexture* LandTexture(RE::NiPoint3& Position)
    {
        using GetLandTexture_t = RE::TESLandTexture* (*)(RE::TES*, RE::NiPoint3&);
        static REL::Relocation<GetLandTexture_t> GetLandTexture{ GetLandTextureID };
        const auto Tes = RE::TES::GetSingleton();

        return Tes ? GetLandTexture(Tes, Position) : nullptr;
    }

    [[nodiscard]] RE::BGSMaterialType* GroundMaterial(RE::PlayerCharacter* Player)
    {
        const auto Process = Player->currentProcess;
        const auto Controller = Process && Process->middleHigh ? Process->middleHigh->charController.get() : nullptr;

        if (Controller && Controller->supportMaterial != 0)
        {
            if (const auto Material = MaterialFromID(Controller->supportMaterial))
                return Material;
        }

        const auto Cell = Player->GetParentCell();

        if (!Cell || !Cell->IsExterior())
            return nullptr;

        auto       Position = Player->GetPosition();
        const auto Texture = LandTexture(Position);

        return Texture ? Texture->materialType : nullptr;
    }

    [[nodiscard]] RE::BGSSoundDescriptorForm* SoundFor(SoundPart Part, RE::BGSMaterialType* Ground)
    {
        const auto Set = ImpactSet(Part);
        RE::BGSImpactData* Impact = nullptr;

        for (auto Material = Ground; Set && Material && !Impact; Material = Material->parentType)
        {
            if (const auto Found = Set->impactMap.find(Material); Found != Set->impactMap.end())
                Impact = Found->second;
        }

        return Impact ? (Impact->sound2 ? Impact->sound2 : Impact->sound1) : nullptr;
    }

    bool PlaySound(RE::PlayerCharacter* Player, SoundPart Part, RE::BGSMaterialType* Ground, RE::BSSoundHandle& Handle)
    {
        const auto Sound = SoundFor(Part, Ground);
        const auto Audio = RE::BSAudioManager::GetSingleton();
        bool SoundPlayed = false;

        if (Sound && Audio && Audio->GetSoundHandle(Handle, Sound, 0.0f, SoundUsageFlags) && Handle.IsValid())
        {
            Handle.SetPosition(Player->GetPosition());
            SoundPlayed = Handle.Play();
        }

        if (Settings::VerboseLog())
        {
            REX::INFO("Slide: {} sound on {} ({:08X}): {:08X} {}", SoundPartNames[static_cast<std::size_t>(Part)],
                Ground ? Ground->materialName.c_str() : "unknown ground", Ground ? Ground->GetFormID() : 0u, Sound ? Sound->GetFormID() : 0u,
                SoundPlayed ? "played" : "not played");
        }

        return SoundPlayed;
    }

    void StartSounds(RE::PlayerCharacter* Player)
    {
        const auto Ground = GroundMaterial(Player);
        RE::BSSoundHandle Start;

        PlaySound(Player, SoundPart::kStart, Ground, Start);
        PlaySound(Player, SoundPart::kLoop, Ground, LoopHandle);
        SoundsStarted = true;
    }

    void StopSounds()
    {
        if (!SoundsStarted)
            return;

        SoundsStarted = false;

        if (LoopHandle.IsValid())
            LoopHandle.FadeOutAndRelease(LoopFadeOut);

        LoopHandle = {};
    }

    [[nodiscard]] bool OnGround(RE::PlayerCharacter* Player)
    {
        const auto Process = Player->currentProcess;
        const auto Controller = Process && Process->middleHigh ? Process->middleHigh->charController.get() : nullptr;

        if (!Controller)
            return false;

        const auto State = *reinterpret_cast<const RE::hknpCharacterState::hknpCharacterStateType*>(
            reinterpret_cast<std::uintptr_t>(std::addressof(Controller->context)) + CharacterStateOffset);

        return State == RE::hknpCharacterState::hknpCharacterStateType::kOnGround;
    }

    [[nodiscard]] float SlopeDegrees(RE::PlayerCharacter* Player, float Delta)
    {
        const auto Position = Player->GetPosition();

        if (!std::exchange(HaveLastPosition, true))
        {
            LastPosition = Position;
            return 0.0f;
        }

        const float Rise = Position.z - LastPosition.z;
        const float Run = std::hypot(Position.x - LastPosition.x, Position.y - LastPosition.y);
        LastPosition = Position;

        if (!OnGround(Player))
        {
            SlopeRise = 0.0f;
            SlopeRun = 0.0f;
            return 0.0f;
        }

        const float Keep = Delta > 0.0f ? std::exp(-Delta / SlopeSmoothing) : 1.0f;
        SlopeRise = SlopeRise * Keep + Rise;
        SlopeRun = SlopeRun * Keep + Run;

        if (SlopeRun < SlopeMinimumRun)
            return 0.0f;

        return std::atan2(SlopeRise, SlopeRun) * 180.0f / Pi;
    }

    [[nodiscard]] Ground GroundFor(float Degrees)
    {
        if (Degrees <= -SlopeMinimumDegrees && Degrees > -SteepDegrees)
            return Ground::kDownhill;

        return Degrees >= SlopeMinimumDegrees ? Ground::kUphill : Ground::kFlat;
    }

    void FollowSlope(RE::PlayerCharacter* Player, float Delta)
    {
        const float Degrees = SlopeDegrees(Player, Delta);
        const auto  Now = GroundFor(Degrees);

        if (Now != std::exchange(LastGround, Now) && Settings::VerboseLog())
        {
            constexpr std::array GroundNames{ "flat ground"sv, "downhill"sv, "uphill"sv };
            REX::INFO("Slide: {} ({:.1f} degrees)", GroundNames[static_cast<std::size_t>(Now)], Degrees);
        }

        const float Steepness = Now == Ground::kDownhill && !SlopeEnding ?
                                    std::clamp((-Degrees - SlopeMinimumDegrees) / (SteepDegrees - SlopeMinimumDegrees), 0.0f, 1.0f) :
                                    0.0f;
        SlopeBoost = 1.0f + (Settings::SlideSlopeSpeed() - 1.0f) * Steepness;

        if (Now == Ground::kUphill && Elapsed < Duration && Elapsed >= Duration * Settings::SlideUphillGrace())
        {
            const float Time = Elapsed / Duration;
            SlopeHold = (std::max)(SlopeHold.load(), 1.0f - Time * Time);
            Elapsed = Duration;

            if (Settings::VerboseLog())
                REX::INFO("Slide: uphill, the slide's time is over");
        }

        if (Steepness > 0.0f)
        {
            const float Time = (std::min)(Elapsed / Duration, 1.0f);
            SlopeHold = (std::min)(1.0f, (std::max)(SlopeHold.load(), 1.0f - Time * Time) + Steepness * SlopeRegainRate * Delta);
        }
        else
        {
            SlopeHold = (std::max)(0.0f, SlopeHold.load() - Delta / StopSeconds);
        }

        Elapsed = (std::min)(Elapsed + Delta, Duration);

        if (Elapsed >= Duration && Steepness <= 0.0f && !std::exchange(SlopeEnding, true) && Settings::VerboseLog())
            REX::INFO("Slide: time over and no speed from the slope, stopping");
    }

    void Steer(RE::PlayerCharacter* Player, float Delta)
    {
        const auto  Controls = RE::PlayerControls::GetSingleton();
        const auto  Input = Controls ? Controls->data.moveInputVec : RE::NiPoint2{};
        const float Length = std::hypot(Input.x, Input.y);
        const bool  Side = Length > 0.0f && std::abs(Input.x) / Length >= SteerMinimumSide;

        if (Side != std::exchange(Steering, Side) && Settings::VerboseLog())
            REX::INFO("Slide: steering {} (input {:.2f}, {:.2f})", Side ? (Input.x < 0.0f ? "left" : "right") : "off", Input.x, Input.y);

        if (!Side)
            return;

        const float Target = Wrap(Player->data.angle.z + std::atan2(Input.x, (std::max)(Input.y, 0.0f)));
        const float Resistance = std::clamp(Settings::SlideSteerResistance(), 0.0f, 1.0f);
        const float Keep = Resistance <= 0.0f ? 0.0f : std::pow(Resistance, Delta * SteerTurnRate);
        const float From = StartHeading.load();
        StartHeading = Wrap(From + Wrap(Target - From) * (1.0f - Keep));
    }

    [[nodiscard]] WeaponConfig::SlideRule ClipsFor(RE::PlayerCharacter* Player)
    {
        const auto Weapon = Core::GetEquippedWeapon(Player);
        const auto Rule = Weapon && Weapon->Base && Weapon->Data ? WeaponConfig::MatchSlide(Weapon->Base, Weapon->Instance) : std::nullopt;

        return Rule.value_or(WeaponConfig::SlideRule{ .Start = false });
    }

    void EndClips(RE::PlayerCharacter* Player, EndKind Kind)
    {
        const bool PlayEnd = StartRule.End && Kind != EndKind::kAborted;
        SetNext(Player, PlayEnd ? NextClip::kEnd : NextClip::kIdle);

        if (Played)
        {
            if (Kind != EndKind::kFinished)
                Send(Player, "MWB_SlideEnd");
            else if (StartRule.Loop)
                Send(Player, "MWB_SlideLoopEnd");
        }
        else if (PlayEnd && !StartRule.Start && !StartRule.Loop && ClipsFor(Player) == StartRule)
        {
            Send(Player, "MWB_SlideEndPlay");
        }

        LoopWatch = Played && StartRule.Loop;
        StrayLoop = 0.0f;
    }

    void KeepLoop(RE::PlayerCharacter* Player, float Delta)
    {
        if (!StartRule.Loop || PlayPending)
            return;

        LoopRetry += Delta;

        if (LoopRetry < LoopRetryInterval)
            return;

        LoopRetry = 0.0f;

        if (!Hooks::FindActiveClip(SlideClips) && ClipsFor(Player) == StartRule && Send(Player, "MWB_SlideLoopPlay", false))
            Played = true;
    }

    void StopStrayLoop(RE::PlayerCharacter* Player, float Delta)
    {
        if (!LoopWatch || !InFirstPerson(Player))
            return;

        StrayLoop += Delta;

        if (StrayLoop < StrayLoopTimeout)
            return;

        StrayLoop = 0.0f;

        if (!Hooks::FindActiveClip(LoopClips))
        {
            LoopWatch = false;
            return;
        }

        SetNext(Player, NextClip::kIdle);
        Send(Player, "MWB_SlideEnd");
    }

    void End(RE::PlayerCharacter* Player, std::string_view Why, EndKind Kind)
    {
        if (Current.exchange(Phase::kOff) == Phase::kOff)
            return;

        if (Player)
            EndClips(Player, Kind);

        StopSounds();

        Elapsed = 0.0f;
        Lived = 0.0f;
        Progress = 0.0f;
        SlopeBoost = 1.0f;
        SlopeHold = 0.0f;
        HeldBySlope = false;
        SlopeEnding = false;
        Steering = false;
        HaveLastPosition = false;
        PlayPending = false;
        OwnClip = false;
        Played = false;
        Crouched = false;

        if (Settings::VerboseLog())
            REX::INFO("Slide: off, {}", Why);
    }

    void ToggleSneak(RE::PlayerInputHandler* Handler, const RE::ButtonEvent& Pressed, auto&& Original)
    {
        RE::ButtonEvent Release{ Pressed };
        *reinterpret_cast<std::uintptr_t*>(std::addressof(Release)) = *reinterpret_cast<const std::uintptr_t*>(std::addressof(Pressed));
        Release.value = 0.0f;
        Release.heldDownSecs = 0.0f;
        Original(Handler, &Release);
    }

    [[nodiscard]] bool CanStart(RE::PlayerCharacter* Player)
    {
        if (!Settings::Slide() || !Player || !InFirstPerson(Player) || !Player->sprintToggled || !Sprinting(Player) || Sneaking(Player) ||
            !HaveSprintMovement)
            return false;

        StartHeading = SprintHeading.load();
        StartSpeed = SprintSpeed.load() * Settings::SlideSpeed();

        return true;
    }

    [[nodiscard]] std::string_view VtableClassName(std::uintptr_t Vtable)
    {
        struct CompleteObjectLocator
        {
            std::uint32_t Signature;
            std::uint32_t Offset;
            std::uint32_t CdOffset;
            std::uint32_t TypeDescriptor;
        };

        const auto Locator = *reinterpret_cast<const CompleteObjectLocator* const*>(Vtable - sizeof(void*));

        if (!Locator)
            return {};

        const auto Base = REX::FModule::GetExecutingModule().GetBaseAddress();

        return reinterpret_cast<const char*>(Base + Locator->TypeDescriptor + 2 * sizeof(void*));
    }

    struct UpdateSmallDelta
    {
        static void Thunk(void* This, void* Data)
        {
            Original(This, Data);

            const auto Output = Data ? *reinterpret_cast<float**>(reinterpret_cast<std::uintptr_t>(Data) + SmallDeltaOutputOffset) : nullptr;

            if (!Output)
                return;

            const auto Player = RE::PlayerCharacter::GetSingleton();

            if (!Player)
                return;

            auto& Heading = Output[OutputHeading];
            auto& Speed = Output[OutputSpeed];
            const float Facing = Player->data.angle.z;

            if (Current.load() == Phase::kOff)
            {
                if (Sprinting(Player) && Speed > 0.0f)
                {
                    SprintHeading = Wrap(Heading + Facing);
                    SprintSpeed = Speed;
                    HaveSprintMovement = true;
                }

                return;
            }

            const float Time = Progress.load();
            const float Share = (std::max)(1.0f - Time * Time, SlopeHold.load());

            if (Share > 0.0f)
            {
                Speed += (std::max)(0.0f, StartSpeed.load() * SlopeBoost.load() - Speed) * Share;
                Heading = Wrap(StartHeading.load() - Facing);
            }
        }

        inline static REL::Relocation<decltype(Thunk)> Original;
    };

    struct SneakButton
    {
        static void Thunk(RE::PlayerInputHandler* This, const RE::ButtonEvent* Event)
        {
            if (!Event)
            {
                Original(This, Event);
                return;
            }

            auto& Handled = const_cast<RE::ButtonEvent*>(Event)->handled;

            if (Event->QJustPressed() && CrouchCollision::RefuseStand(RE::PlayerCharacter::GetSingleton(), "sneak"))
            {
                SwallowRelease = true;
                Handled = RE::InputEvent::HANDLED_RESULT::kStop;
                return;
            }

            if (Event->QJustPressed())
            {
                const auto Now = Current.load();

                if (Now == Phase::kCommitted)
                {
                    SwallowRelease = true;
                    Handled = RE::InputEvent::HANDLED_RESULT::kStop;
                    return;
                }

                if (Now == Phase::kSliding)
                {
                    ToggleSneak(This, *Event, Original);
                    SwallowRelease = true;
                    Handled = RE::InputEvent::HANDLED_RESULT::kStop;
                    End(RE::PlayerCharacter::GetSingleton(), "cancelled", EndKind::kCancelled);
                    return;
                }

                if (CanStart(RE::PlayerCharacter::GetSingleton()))
                {
                    ToggleSneak(This, *Event, Original);

                    Elapsed = 0.0f;
                    Lived = 0.0f;
                    SlopeBoost = 1.0f;
                    SlopeHold = 0.0f;
                    HeldBySlope = false;
                    SlopeEnding = false;
                    Steering = false;
                    HaveLastPosition = false;
                    SlopeRise = 0.0f;
                    SlopeRun = 0.0f;
                    LastGround = Ground::kFlat;
                    Duration = Settings::SlideDuration();
                    Commitment = Settings::SlideCommittedTime();
                    Progress = 0.0f;
                    StartRule = ClipsFor(RE::PlayerCharacter::GetSingleton());
                    LoopRetry = 0.0f;
                    LoopWatch = false;
                    PlayPending = StartRule.Start || StartRule.Loop;
                    OwnClip = PlayPending;
                    Played = false;
                    Crouched = false;
                    SoundPending = true;
                    Current = Phase::kCommitted;
                    SwallowRelease = true;
                    Handled = RE::InputEvent::HANDLED_RESULT::kStop;

                    if (Settings::VerboseLog())
                        REX::INFO("Slide: on, start clip {}, loop {}, end {}", StartRule.Start, StartRule.Loop, StartRule.End);

                    return;
                }
            }
            else if (Event->value == 0.0f && SwallowRelease.exchange(false))
            {
                Handled = RE::InputEvent::HANDLED_RESULT::kStop;
                return;
            }

            Original(This, Event);
        }

        inline static REL::Relocation<decltype(Thunk)> Original;
    };
}

namespace Slide
{
    void Install()
    {
        REL::Relocation<std::uintptr_t> Vtable{ RE::VTABLE::SneakHandler[0] };
        const auto Controls = RE::PlayerControls::GetSingleton();
        const auto Live = Controls && Controls->sneakHandler ? *reinterpret_cast<std::uintptr_t*>(Controls->sneakHandler) : 0;

        if (Live != Vtable.address())
        {
            REX::ERROR("Slide: sneak handler vtable mismatch (id {:X}, live {:X}). Slide disabled.", Vtable.address(), Live);
            return;
        }

        REL::Relocation<std::uintptr_t> AgentVtable{ RE::VTABLE::MovementHandlerAgentPlayerControls[AgentVtableIndex] };
        const auto AgentName = VtableClassName(AgentVtable.address());

        if (AgentName != ".?AVMovementHandlerAgentPlayerControls@@"sv)
        {
            REX::ERROR("Slide: the player's movement agent vtable id points at '{}'. Slide disabled.", AgentName);
            return;
        }

        SneakButton::Original = Vtable.write_vfunc(ButtonEventSlot, SneakButton::Thunk);
        UpdateSmallDelta::Original = AgentVtable.write_vfunc(SmallDeltaSlot, UpdateSmallDelta::Thunk);
        REX::INFO("Slide hooks installed");
    }

    bool Active()
    {
        return Current.load() != Phase::kOff;
    }

    bool PlaysClip()
    {
        return OwnClip;
    }

    bool Refuse(const RE::BSFixedString& Event)
    {
        if (Current.load() != Phase::kCommitted)
            return false;

        for (const auto Prefix : RefusedPrefixes)
        {
            if (TagStarts(Event, Prefix))
            {
                if (Settings::VerboseLog())
                    REX::INFO("Slide: {} refused while committed", Event.c_str());

                return true;
            }
        }

        return false;
    }

    void Tick(RE::PlayerCharacter* Player, float Delta)
    {
        if (!Player)
            return;

        if (Current.load() == Phase::kOff)
        {
            StopStrayLoop(Player, Delta);
            return;
        }

        if (!Settings::Slide())
        {
            End(Player, "option turned off", EndKind::kAborted);
            return;
        }

        if (!InFirstPerson(Player))
        {
            End(Player, "third person", EndKind::kAborted);
            return;
        }

        Lived += Delta;
        FollowSlope(Player, Delta);
        Steer(Player, Delta);
        Progress = (std::min)(Elapsed / Duration, 1.0f);

        if (Sneaking(Player))
        {
            Crouched = true;
        }
        else if (Crouched || Lived >= CrouchTimeout)
        {
            End(Player, Crouched ? "not crouched any more" : "the crouch was refused", Crouched ? EndKind::kCancelled : EndKind::kAborted);
            return;
        }

        if (SoundPending)
        {
            SoundPending = false;
            StartSounds(Player);
        }
        else if (LoopHandle.IsValid())
        {
            LoopHandle.SetPosition(Player->GetPosition());
        }

        if (PlayPending)
        {
            PlayPending = Sprint::InSprintingEquip();
            SetNext(Player, StartRule.Loop ? NextClip::kLoop : StartRule.End ? NextClip::kEnd : NextClip::kIdle);
            Played = Send(Player, StartRule.Start ? "MWB_SlidePlay" : "MWB_SlideLoopPlay");
            PlayPending = PlayPending && !Played;
        }
        else
        {
            KeepLoop(Player, Delta);
        }

        if (Elapsed >= Duration)
        {
            if (SlopeHold.load() <= 0.0f)
            {
                End(Player, HeldBySlope ? "done, held by the slope until it stopped" : "done", EndKind::kFinished);
                return;
            }

            if (!SlopeEnding && !std::exchange(HeldBySlope, true) && Settings::VerboseLog())
                REX::INFO("Slide: duration over, held by the slope");
        }

        if (Lived >= Commitment && Current.load() == Phase::kCommitted)
        {
            Current = Phase::kSliding;

            if (Settings::VerboseLog())
                REX::INFO("Slide: committed time over");
        }
    }

    void Reset()
    {
        Current = Phase::kOff;
        SwallowRelease = false;
        Elapsed = 0.0f;
        Lived = 0.0f;
        Progress = 0.0f;
        SlopeBoost = 1.0f;
        SlopeHold = 0.0f;
        HeldBySlope = false;
        SlopeEnding = false;
        Steering = false;
        HaveLastPosition = false;
        PlayPending = false;
        OwnClip = false;
        Played = false;
        Crouched = false;
        LoopRetry = 0.0f;
        LoopWatch = false;
        StrayLoop = 0.0f;
        StartRule = { .Start = false };
        SoundPending = false;
        HaveSprintMovement = false;
        ImpactSetsSearched = false;
        ImpactSets = {};

        if (SoundsStarted && LoopHandle.IsValid())
            LoopHandle.Stop();

        SoundsStarted = false;
        LoopHandle = {};
    }
}
