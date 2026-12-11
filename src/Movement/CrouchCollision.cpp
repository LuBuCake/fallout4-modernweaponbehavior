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

#include "CrouchCollision.h"
#include "Settings/Settings.h"

namespace
{
    using ShapeType = RE::hknpShapeType::Enum;

    constexpr float HeightMult = 0.65f;
    constexpr float HavokScale = 0.0142875f;
    constexpr float MinimumSegment = 0.01f;
    constexpr float RayLift = 1.0f;
    constexpr float RaySpread = 0.7f;
    constexpr float RayStep = 0.5f;

    constexpr std::size_t RayPasses = 8;

    constexpr std::array PassThroughLayers{ RE::COL_LAYER::kSpell, RE::COL_LAYER::kTrigger, RE::COL_LAYER::kNonCollidable, RE::COL_LAYER::kCloudTrap,
        RE::COL_LAYER::kAcousticSpace, RE::COL_LAYER::kActorZone, RE::COL_LAYER::kProjectileZone, RE::COL_LAYER::kGasTrap, RE::COL_LAYER::kAvoidBox,
        RE::COL_LAYER::kCameraSphere };

    constexpr REL::ID ScaleShapeID{ 401718, 2278116 };

    constexpr std::size_t ButtonEventSlot = 0x08;

    constexpr std::ptrdiff_t InstancesOffset = 0x60;
    constexpr std::ptrdiff_t InstanceCountOffset = 0x68;
    constexpr std::ptrdiff_t InstanceEmptyOffset = 0x60;
    constexpr std::ptrdiff_t InstanceShapeOffset = 0x50;
    constexpr std::ptrdiff_t InstanceLiftOffset = 0x38;
    constexpr std::ptrdiff_t InstanceScaleOffset = 0x40;
    constexpr std::ptrdiff_t InstanceFlagsOffset = 0x0C;
    constexpr std::ptrdiff_t InstanceTagOffset = 0x58;
    constexpr std::uint32_t  InstanceFlagBits = 0xFF;
    constexpr std::uint16_t  BumperTag = 0;
    constexpr std::uintptr_t InstanceSize = 0x80;
    constexpr std::ptrdiff_t ConvexRadiusOffset = 0x14;
    constexpr std::ptrdiff_t ShapeUserDataOffset = 0x18;
    constexpr std::ptrdiff_t VertexAOffset = 0x50;
    constexpr std::ptrdiff_t VertexBOffset = 0x60;
    constexpr std::ptrdiff_t PickFilterInfoOffset = 0x0C;
    constexpr std::ptrdiff_t BodyFilterInfoOffset = 0x44;
    constexpr std::uint32_t  LayerBits = 0x7F;
    constexpr std::ptrdiff_t ProxyOffset = 0x470;
    constexpr std::ptrdiff_t ProxyShapeOffset = 0x20;
    constexpr std::ptrdiff_t CharacterStateOffset = 0x2C0;

    constexpr float DiagnosisInterval = 0.25f;
    constexpr float DiagnosisAfterStand = 2.0f;

    template <class T>
    [[nodiscard]] T& At(const void* Object, std::ptrdiff_t Offset)
    {
        return *reinterpret_cast<T*>(reinterpret_cast<std::uintptr_t>(Object) + Offset);
    }

    [[nodiscard]] float Rise(const RE::hknpShape* Shape)
    {
        return std::abs(At<RE::hkVector4f>(Shape, VertexAOffset).z - At<RE::hkVector4f>(Shape, VertexBOffset).z);
    }

    struct Capsule
    {
        RE::hknpShape* Built{ nullptr };
        float          Standing{ 0.0f };
        float          Crouched{ 0.0f };
        float          Radius{ 0.0f };
    };

    struct Part
    {
        const RE::hknpShape* Shape{ nullptr };
        float                Lift{ 0.0f };
        float                Bottom{ 0.0f };
        float                Top{ 0.0f };
        float                Radius{ 0.0f };
    };

    RE::bhkCharacterController* Controller{ nullptr };
    const RE::hknpShape*        Source{ nullptr };
    Capsule                     Crouch;
    bool                        Applied{ false };
    bool                        Unsupported{ false };
    bool                        WasBlocked{ false };

    void Release(RE::hknpShape*& Shape)
    {
        if (Shape)
            Shape->RemoveReference();

        Shape = nullptr;
    }

    void Forget()
    {
        Release(Crouch.Built);
        Crouch = {};
        Controller = nullptr;
        Source = nullptr;
        Applied = false;
        Unsupported = false;
        WasBlocked = false;
    }

    [[nodiscard]] RE::bhkCharacterController* ControllerOf(RE::PlayerCharacter* Player)
    {
        const auto Process = Player->currentProcess;

        return Process && Process->middleHigh ? Process->middleHigh->charController.get() : nullptr;
    }

    [[nodiscard]] const RE::hknpShape* StandingShape(const RE::bhkCharacterController* Owner)
    {
        const auto Index = static_cast<std::size_t>(std::to_underlying(Owner->shapeType.get()));

        return Index < std::size(Owner->shapes) ? Owner->shapes[Index].get() : nullptr;
    }

    [[nodiscard]] bool Upright(const RE::hknpShape* Shape)
    {
        const auto& A = At<RE::hkVector4f>(Shape, VertexAOffset);
        const auto& B = At<RE::hkVector4f>(Shape, VertexBOffset);
        const auto  Height = Rise(Shape);

        return Height > std::abs(A.x - B.x) && Height > std::abs(A.y - B.y);
    }

    [[nodiscard]] Part Measure(const RE::hknpShape* Shape, float Lift)
    {
        const auto& A = At<RE::hkVector4f>(Shape, VertexAOffset);
        const auto& B = At<RE::hkVector4f>(Shape, VertexBOffset);
        const auto  Radius = At<float>(Shape, ConvexRadiusOffset);

        return { Shape, Lift, Lift + std::min(A.z, B.z) - Radius, Lift + std::max(A.z, B.z) + Radius, Radius };
    }

    [[nodiscard]] RE::hknpShape* Lower(const Part& Piece, float Roof)
    {
        const auto& A = At<RE::hkVector4f>(Piece.Shape, VertexAOffset);
        const auto& B = At<RE::hkVector4f>(Piece.Shape, VertexBOffset);
        const auto& Low = A.z < B.z ? A : B;
        const auto& High = A.z < B.z ? B : A;
        const auto  Peak = std::max(Roof - Piece.Lift - Piece.Radius, Low.z + MinimumSegment);
        const auto  Top = RE::hkVector4f{ High.x, High.y, Peak, High.w };
        const auto  Built = RE::hknpCapsuleShape::CreateCapsuleShape(Low, Top, Piece.Radius);

        if (Built)
            At<std::uintptr_t>(Built, ShapeUserDataOffset) = At<std::uintptr_t>(Piece.Shape, ShapeUserDataOffset);

        return Built;
    }

    void Describe(Capsule& Out, float Floor, float Ceiling, float Radius)
    {
        Out.Standing = Ceiling - Floor;
        Out.Crouched = Out.Standing * HeightMult;
        Out.Radius = Radius;
    }

    [[nodiscard]] RE::hknpShape* LowerCapsule(const RE::hknpShape* Original, Capsule& Out)
    {
        if (!Upright(Original))
            return nullptr;

        const auto Piece = Measure(Original, 0.0f);

        Describe(Out, Piece.Bottom, Piece.Top, Piece.Radius);

        return Lower(Piece, Piece.Bottom + Out.Crouched);
    }

    [[nodiscard]] RE::hknpShape* LowerCompound(const RE::hknpShape& Original, Capsule& Out)
    {
        using ScaleShape_t = RE::hknpShape*(const RE::hknpShape*, const float*);

        static REL::Relocation<ScaleShape_t*> ScaleShape{ ScaleShapeID };

        alignas(16) const std::array<RE::hkVector4f, 4> Identity{ { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 1.0f } } };

        const auto& Frame = *reinterpret_cast<const RE::hkTransformf*>(Identity.data());
        const auto  Instances = At<std::uintptr_t>(std::addressof(Original), InstancesOffset);
        const auto  Count = At<std::int32_t>(std::addressof(Original), InstanceCountOffset);

        auto Seen = false;
        auto Lowest = 0.0f;
        auto Highest = 0.0f;
        auto Found = false;
        auto Floor = 0.0f;
        auto Ceiling = 0.0f;
        auto Width = 0.0f;

        for (std::int32_t Index = 0; Instances && Index < Count; ++Index)
        {
            const auto Instance = reinterpret_cast<const void*>(Instances + static_cast<std::uintptr_t>(Index) * InstanceSize);

            if (At<std::uint8_t>(Instance, InstanceEmptyOffset) != 0)
                continue;

            const auto Shape = At<const RE::hknpShape*>(Instance, InstanceShapeOffset);

            if (!Shape)
                continue;

            RE::hkAabb Box;

            Shape->CalcAabb(Frame, Box);

            const auto Lift = At<float>(Instance, InstanceLiftOffset);
            const auto Bottom = Lift + Box.min.z;
            const auto Top = Lift + Box.max.z;
            const auto Body = At<std::uint16_t>(Instance, InstanceTagOffset) != BumperTag;

            if (Settings::VerboseLog())
            {
                const auto& Scale = At<RE::hkVector4f>(Instance, InstanceScaleOffset);

                REX::INFO("Crouch collision: part {} is shape type {} ({}), {:.1f} to {:.1f}, flags {:#x}, scale {:.3f} {:.3f} {:.3f}", Index,
                    std::to_underlying(Shape->GetType()), Body ? "body" : "bumper", Bottom / HavokScale, Top / HavokScale,
                    At<std::uint32_t>(Instance, InstanceFlagsOffset) & InstanceFlagBits, Scale.x, Scale.y, Scale.z);
            }

            Lowest = Seen ? std::min(Lowest, Bottom) : Bottom;
            Highest = Seen ? std::max(Highest, Top) : Top;
            Seen = true;

            if (!Body)
                continue;

            Floor = Found ? std::min(Floor, Bottom) : Bottom;
            Ceiling = Found ? std::max(Ceiling, Top) : Top;
            Width = std::max(Width, (Box.max.x - Box.min.x) * 0.5f);
            Found = true;
        }

        if (!Found)
        {
            Floor = Lowest;
            Ceiling = Highest;
        }

        if (!Seen || Ceiling <= Floor)
            return nullptr;

        Describe(Out, Floor, Ceiling, Width);

        alignas(16) constexpr float Unit[4]{ 1.0f, 1.0f, 1.0f, 1.0f };
        alignas(16) constexpr float Squash[4]{ 1.0f, 1.0f, HeightMult, 1.0f };

        const auto Draft = ScaleShape(std::addressof(Original), Unit);

        if (!Draft)
            return nullptr;

        const auto Drafted = At<std::uintptr_t>(Draft, InstancesOffset);
        const auto Total = At<std::int32_t>(Draft, InstanceCountOffset);
        const auto Drop = Floor * (1.0f - HeightMult) / HeightMult;

        for (std::int32_t Index = 0; Drafted && Index < Total; ++Index)
        {
            const auto Instance = reinterpret_cast<void*>(Drafted + static_cast<std::uintptr_t>(Index) * InstanceSize);

            if (At<std::uint8_t>(Instance, InstanceEmptyOffset) == 0)
                At<float>(Instance, InstanceLiftOffset) += Drop;
        }

        const auto Copy = ScaleShape(Draft, Squash);

        Draft->RemoveReference();

        return Copy;
    }

    [[nodiscard]] std::pair<float, float> Span(const RE::hknpShape& Shape)
    {
        alignas(16) const std::array<RE::hkVector4f, 4> Identity{ { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 1.0f } } };

        RE::hkAabb Box;

        Shape.CalcAabb(*reinterpret_cast<const RE::hkTransformf*>(Identity.data()), Box);

        return { Box.min.z / HavokScale, Box.max.z / HavokScale };
    }

    [[nodiscard]] bool Build(const RE::hknpShape& Original)
    {
        Release(Crouch.Built);
        Crouch = {};

        const auto Type = Original.GetType();

        switch (Type)
        {
            case ShapeType::kCapsule:
                Crouch.Built = LowerCapsule(std::addressof(Original), Crouch);
                break;
            case ShapeType::kStaticCompound:
            case ShapeType::kDynamicCompound:
                Crouch.Built = LowerCompound(Original, Crouch);
                break;
            default:
                break;
        }

        if (Settings::VerboseLog())
        {
            if (Crouch.Built)
            {
                const auto [StandingBottom, StandingTop] = Span(Original);
                const auto [CrouchedBottom, CrouchedTop] = Span(*Crouch.Built);

                REX::INFO("Crouch collision: built from shape type {}, height {:.1f} -> {:.1f}, radius {:.1f}", std::to_underlying(Type),
                    Crouch.Standing / HavokScale, Crouch.Crouched / HavokScale, Crouch.Radius / HavokScale);
                REX::INFO("Crouch collision: engine bounds, standing {:.2f} to {:.2f}, crouched {:.2f} to {:.2f} (bottom moved {:+.2f})", StandingBottom,
                    StandingTop, CrouchedBottom, CrouchedTop, CrouchedBottom - StandingBottom);
            }
            else
                REX::INFO("Crouch collision: shape type {} has no upright capsule, the player keeps the standing shape", std::to_underlying(Type));
        }

        return Crouch.Built != nullptr;
    }

    void Apply(RE::bhkCharacterController* Owner, const RE::hknpShape* Shape)
    {
        RE::hkVector4f Position;

        Owner->GetPositionImpl(Position, false);
        Owner->SetShapeImpl(const_cast<RE::hknpShape*>(Shape), Position);
    }

    [[nodiscard]] std::string FormCode(const RE::TESForm& Form)
    {
        const auto Code = RE::TESForm::GetFormCode(*Form.formType);

        std::string Out;

        for (std::uint32_t Shift = 0; Shift < 32; Shift += 8)
        {
            const auto Letter = static_cast<char>((Code >> Shift) & 0xFF);

            if (Letter)
                Out.push_back(Letter);
        }

        return Out;
    }

    [[nodiscard]] std::string FormOrigin(const RE::TESForm& Form)
    {
        const auto File = Form.GetFile(0);

        if (!File)
            return std::format("{:08X}", Form.GetFormID());

        const bool IsLight = File->compileIndex == 0xFE;

        return std::format("{} 0x{:06X}", File->GetFilename(), Form.GetFormID() & (IsLight ? 0xFFFu : 0xFFFFFFu));
    }

    void ReportHit(std::size_t Ray, RE::bhkPickData& Pick, const RE::NiPoint3& From, const RE::NiPoint3& To, const RE::NiPoint3& Feet)
    {
        const auto Body = Pick.GetBody();
        const auto Fraction = Pick.GetHitFraction();
        const auto HitZ = From.z + (To.z - From.z) * Fraction;
        const auto Info = Body ? At<std::uint32_t>(Body, BodyFilterInfoOffset) : 0u;
        const auto Node = Pick.GetNiAVObject();
        const auto NodeName = Node ? std::string_view{ Node->GetName().c_str() } : std::string_view{ "none" };
        const auto Ref = Node ? RE::TESObjectREFR::FindReferenceFor3D(Node) : nullptr;

        REX::INFO("Crouch collision: ray {} hit at {:.1f} above the feet (ray {:.1f} to {:.1f}), layer {} (filter {:#010x}), node '{}'", Ray, HitZ - Feet.z,
            From.z - Feet.z, To.z - Feet.z, Info & LayerBits, Info, NodeName);

        if (!Ref)
        {
            REX::INFO("Crouch collision: ray {} hit has no reference", Ray);
            return;
        }

        const auto Base = Ref->GetObjectReference();
        const auto Model = Base ? Base->As<RE::TESModel>() : nullptr;
        const auto ModelPath = Model ? std::string_view{ Model->GetModel() } : std::string_view{ "none" };

        REX::INFO("Crouch collision: ray {} reference {} ({}), base {} ({}), model '{}'", Ray, FormOrigin(*Ref), FormCode(*Ref),
            Base ? FormOrigin(*Base) : std::string{ "none" }, Base ? FormCode(*Base) : std::string{ "none" }, ModelPath);
    }

    [[nodiscard]] std::uint32_t LayerOf(const RE::hknpBody* Body)
    {
        return Body ? At<std::uint32_t>(Body, BodyFilterInfoOffset) & LayerBits : 0u;
    }

    [[nodiscard]] bool PassesThrough(const RE::hknpBody* Body, const RE::hknpBody* Self)
    {
        if (!Body || Body == Self)
            return true;

        const auto Layer = LayerOf(Body);

        return std::ranges::any_of(PassThroughLayers, [Layer](RE::COL_LAYER Each) { return static_cast<std::uint32_t>(Each) == Layer; });
    }

    [[nodiscard]] bool RayHits(RE::TESObjectCELL* Cell, const RE::NiPoint3& From, const RE::NiPoint3& To, const RE::hknpBody* Self, std::size_t Ray, bool Report,
        const RE::NiPoint3& Feet)
    {
        auto Start = From;

        for (std::size_t Pass = 0; Pass < RayPasses && Start.z < To.z; ++Pass)
        {
            RE::bhkPickData Pick;

            Pick.SetStartEnd(Start, To);
            At<std::uint32_t>(std::addressof(Pick), PickFilterInfoOffset) = static_cast<std::uint32_t>(RE::COL_LAYER::kCharController);

            (void)Cell->Pick(Pick);

            if (!Pick.HasHit())
                return false;

            const auto Body = Pick.GetBody();
            const auto HitZ = Start.z + (To.z - Start.z) * Pick.GetHitFraction();

            if (PassesThrough(Body, Self))
            {
                if (Report)
                    REX::INFO("Crouch collision: ray {} passes through layer {} at {:.1f} above the feet", Ray, LayerOf(Body), HitZ - Feet.z);

                Start.z = HitZ + RayStep;
                continue;
            }

            if (Report)
                ReportHit(Ray, Pick, Start, To, Feet);

            return true;
        }

        return false;
    }

    [[nodiscard]] bool Blocked(RE::PlayerCharacter* Player, const RE::bhkCharacterController* Owner, bool Report)
    {
        const auto Cell = Player->GetParentCell();

        if (!Cell || Crouch.Standing <= Crouch.Crouched)
            return false;

        const auto  Self = Owner->GetBodyImpl();
        const auto& Feet = Player->data.location;
        const auto  Low = Feet.z + Crouch.Crouched / HavokScale + RayLift;
        const auto  High = Feet.z + Crouch.Standing / HavokScale;
        const auto  Spread = Crouch.Radius / HavokScale * RaySpread;

        constexpr std::array<std::pair<float, float>, 5> Offsets{ { { 0.0f, 0.0f }, { 1.0f, 0.0f }, { -1.0f, 0.0f }, { 0.0f, 1.0f }, { 0.0f, -1.0f } } };

        auto Hit = false;

        for (std::size_t Ray = 0; Ray < Offsets.size(); ++Ray)
        {
            const auto& [X, Y] = Offsets[Ray];
            const RE::NiPoint3 From{ Feet.x + X * Spread, Feet.y + Y * Spread, Low };
            const RE::NiPoint3 To{ From.x, From.y, High };

            if (RayHits(Cell, From, To, Self, Ray, Report, Feet))
            {
                Hit = true;

                if (!Report)
                    return true;
            }
        }

        if (Hit && Report)
            REX::INFO("Crouch collision: player at {:.1f}, {:.1f}, {:.1f} in cell {}", Feet.x, Feet.y, Feet.z, FormOrigin(*Cell));

        return Hit;
    }
    void StandUp(RE::PlayerCharacter* Player, RE::bhkCharacterController* Owner, const RE::hknpShape* Standing)
    {
        if (!Applied)
            return;

        if (Blocked(Player, Owner, !WasBlocked && Settings::VerboseLog()))
        {
            if (!WasBlocked && Settings::VerboseLog())
                REX::INFO("Crouch collision: standing up under something, the crouched shape stays until there is room");

            WasBlocked = true;
            Apply(Owner, Crouch.Built);
            return;
        }

        Apply(Owner, Standing);
        Applied = false;
        WasBlocked = false;

        if (Settings::VerboseLog())
            REX::INFO("Crouch collision: standing");
    }

    struct Diagnosis
    {
        using Clock = std::chrono::steady_clock;

        Clock::time_point Start{};
        Clock::time_point Last{};
        Clock::time_point Seen{};
        float             StartFeet{ 0.0f };
        bool              Watching{ false };
    };

    Diagnosis Watch;

    [[nodiscard]] std::string_view ProxyShapeName(const RE::bhkCharacterController* Owner, const RE::hknpShape* Standing)
    {
        static const auto ProxyVtable = REL::Relocation<std::uintptr_t>{ RE::VTABLE::bhkCharProxyController[1] }.address();

        if (At<std::uintptr_t>(Owner, 0) != ProxyVtable)
            return "not a proxy";

        const auto Proxy = At<const void*>(Owner, ProxyOffset);

        if (!Proxy)
            return "no proxy";

        const auto Live = At<const RE::hknpShape*>(Proxy, ProxyShapeOffset);

        if (Live && Live == Crouch.Built)
            return "crouched";

        return Live && Live == Standing ? "standing" : "other";
    }

    [[nodiscard]] float CameraHeight(const RE::NiPoint3& Feet)
    {
        const auto Camera = RE::PlayerCamera::GetSingleton();

        return Camera && Camera->cameraRoot ? Camera->cameraRoot->world.translate.z - Feet.z : 0.0f;
    }

    [[nodiscard]] std::uint32_t CameraStateOf()
    {
        const auto Camera = RE::PlayerCamera::GetSingleton();

        return Camera && Camera->currentState ? std::to_underlying(Camera->currentState->id.get()) : 0xFFu;
    }

    void Diagnose(RE::PlayerCharacter* Player)
    {
        if (!Settings::VerboseLog())
        {
            Watch.Watching = false;
            return;
        }

        const auto Owner = ControllerOf(Player);

        if (!Owner || Unsupported || (!Settings::CrouchCollision() && !Applied))
        {
            Watch.Watching = false;
            return;
        }

        const auto Now = Diagnosis::Clock::now();
        const auto Sneaking = Player->IsSneaking();

        if (Sneaking || Applied)
            Watch.Seen = Now;
        else if (!Watch.Watching || std::chrono::duration<float>(Now - Watch.Seen).count() > DiagnosisAfterStand)
        {
            if (Watch.Watching)
                REX::INFO("Crouch diag: end");

            Watch.Watching = false;
            return;
        }

        const auto& Feet = Player->data.location;

        if (!Watch.Watching)
        {
            Watch.Watching = true;
            Watch.Start = Now;
            Watch.Last = {};
            Watch.StartFeet = Feet.z;
            REX::INFO("Crouch diag: start, crouched height {:.1f}, standing {:.1f}", Crouch.Crouched / HavokScale, Crouch.Standing / HavokScale);
        }

        if (Watch.Last != Diagnosis::Clock::time_point{} && std::chrono::duration<float>(Now - Watch.Last).count() < DiagnosisInterval)
            return;

        Watch.Last = Now;

        RE::hkVector4f Position;
        RE::hkVector4f Velocity;

        Owner->GetPositionImpl(Position, false);
        Owner->GetLinearVelocityImpl(Velocity);

        REX::INFO("Crouch diag: t {:.2f}, sneaking {} applied {} blocked {}, feet {:.2f} ({:+.2f}), proxy {:.2f}, camera {:.2f} above the feet (state {}), "
                  "vel z {:.2f}, shape {} (type {}), char state {} support {} fall {:.2f}",
            std::chrono::duration<float>(Now - Watch.Start).count(), Sneaking, Applied, WasBlocked, Feet.z, Feet.z - Watch.StartFeet, Position.z / HavokScale,
            CameraHeight(Feet), CameraStateOf(), Velocity.z / HavokScale, ProxyShapeName(Owner, StandingShape(Owner)),
            std::to_underlying(Owner->shapeType.get()), At<std::int32_t>(Owner, CharacterStateOffset),
            Owner->supportCount, Owner->fallTime);
    }

    struct JumpButton
    {
        static void Thunk(RE::PlayerInputHandler* This, const RE::ButtonEvent* Event)
        {
            if (Event)
            {
                auto& Handled = const_cast<RE::ButtonEvent*>(Event)->handled;

                if (Event->QJustPressed() && CrouchCollision::RefuseStand(RE::PlayerCharacter::GetSingleton(), "jump"))
                    Swallowing = true;

                if (Swallowing)
                {
                    if (Event->value == 0.0f)
                        Swallowing = false;

                    Handled = RE::InputEvent::HANDLED_RESULT::kStop;
                    return;
                }
            }

            Original(This, Event);
        }

        inline static bool                             Swallowing{ false };
        inline static REL::Relocation<decltype(Thunk)> Original;
    };
}

namespace CrouchCollision
{
    void Install()
    {
        REL::Relocation<std::uintptr_t> Vtable{ RE::VTABLE::JumpHandler[0] };
        const auto Controls = RE::PlayerControls::GetSingleton();
        const auto Live = Controls && Controls->jumpHandler ? *reinterpret_cast<std::uintptr_t*>(Controls->jumpHandler) : 0;

        if (Live != Vtable.address())
        {
            REX::ERROR("Crouch collision: jump handler vtable mismatch (id {:X}, live {:X}). Jumping is not held back under low ceilings.", Vtable.address(), Live);
            return;
        }

        JumpButton::Original = Vtable.write_vfunc(ButtonEventSlot, JumpButton::Thunk);
        REX::INFO("Crouch collision jump hook installed");
    }

    void Tick(RE::PlayerCharacter* Player)
    {
        if (!Player)
            return;

        Step(Player);
        Diagnose(Player);
    }

    void Step(RE::PlayerCharacter* Player)
    {
        const auto Owner = ControllerOf(Player);

        if (Owner != Controller)
        {
            Forget();
            Controller = Owner;
        }

        if (!Owner)
            return;

        const auto Enabled = Settings::CrouchCollision();

        if (!Enabled && !Applied)
        {
            if (Source)
            {
                Release(Crouch.Built);
                Crouch = {};
                Source = nullptr;
                Unsupported = false;
            }

            return;
        }

        const auto Standing = StandingShape(Owner);

        if (!Standing)
            return;

        if (Standing != Source)
        {
            if (Applied)
                Apply(Owner, Standing);

            Applied = false;
            Source = Standing;

            if (Settings::VerboseLog())
                REX::INFO("Crouch collision: standing shape changed, controller shape type {} (sized {}), scale {:.3f}, sneaking {}",
                    std::to_underlying(Owner->shapeType.get()), std::to_underlying(Owner->sizedShapeType.get()), Owner->scale, Player->IsSneaking());

            Unsupported = !Build(*Standing);
        }

        if (Unsupported)
            return;

        if (!Enabled)
        {
            StandUp(Player, Owner, Standing);
            return;
        }

        if (Player->IsSneaking())
        {
            WasBlocked = false;
            Apply(Owner, Crouch.Built);

            if (!Applied && Settings::VerboseLog())
                REX::INFO("Crouch collision: crouched");

            Applied = true;
            return;
        }

        StandUp(Player, Owner, Standing);
    }

    bool RefuseStand(RE::PlayerCharacter* Player, std::string_view Button)
    {
        if (!Player || !Applied || !Player->IsSneaking())
            return false;

        const auto Owner = ControllerOf(Player);

        if (!Owner || Owner != Controller)
            return false;

        const auto Refused = Blocked(Player, Owner, !Button.empty() && Settings::VerboseLog());

        if (Refused && !Button.empty() && Settings::VerboseLog())
            REX::INFO("Crouch collision: no room to stand, the {} button is held back", Button);

        return Refused;
    }

    void Reset()
    {
        const auto Player = RE::PlayerCharacter::GetSingleton();

        if (Applied && Player && Controller && ControllerOf(Player) == Controller)
        {
            if (const auto Standing = StandingShape(Controller))
                Apply(Controller, Standing);
        }

        Forget();
    }
}
