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
    constexpr float RayReach = 2.0f;
    constexpr float RaySpread = 0.7f;

    constexpr REL::ID ScaleShapeID{ 401718, 2278116 };

    constexpr std::size_t ButtonEventSlot = 0x08;

    constexpr std::ptrdiff_t InstancesOffset = 0x60;
    constexpr std::ptrdiff_t InstanceCountOffset = 0x68;
    constexpr std::ptrdiff_t InstanceEmptyOffset = 0x60;
    constexpr std::ptrdiff_t InstanceShapeOffset = 0x50;
    constexpr std::ptrdiff_t InstanceLiftOffset = 0x38;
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
                REX::INFO("Crouch collision: part {} is shape type {} ({}), {:.1f} to {:.1f}, flags {:#x}", Index, std::to_underlying(Shape->GetType()),
                    Body ? "body" : "bumper", Bottom / HavokScale, Top / HavokScale, At<std::uint32_t>(Instance, InstanceFlagsOffset) & InstanceFlagBits);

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
                REX::INFO("Crouch collision: built from shape type {}, height {:.1f} -> {:.1f}, radius {:.1f}", std::to_underlying(Type),
                    Crouch.Standing / HavokScale, Crouch.Crouched / HavokScale, Crouch.Radius / HavokScale);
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

    [[nodiscard]] bool RayHits(RE::TESObjectCELL* Cell, const RE::NiPoint3& From, const RE::NiPoint3& To, const RE::hknpBody* Self)
    {
        RE::bhkPickData Pick;

        Pick.SetStartEnd(From, To);
        At<std::uint32_t>(std::addressof(Pick), PickFilterInfoOffset) = static_cast<std::uint32_t>(RE::COL_LAYER::kCharController);

        (void)Cell->Pick(Pick);

        return Pick.HasHit() && Pick.GetBody() != Self;
    }

    [[nodiscard]] bool Blocked(RE::PlayerCharacter* Player, const RE::bhkCharacterController* Owner)
    {
        const auto Cell = Player->GetParentCell();

        if (!Cell || Crouch.Standing <= Crouch.Crouched)
            return false;

        const auto  Self = Owner->GetBodyImpl();
        const auto& Feet = Player->data.location;
        const auto  Low = Feet.z + Crouch.Crouched / HavokScale + RayLift;
        const auto  High = Feet.z + Crouch.Standing / HavokScale + RayReach;
        const auto  Spread = Crouch.Radius / HavokScale * RaySpread;

        constexpr std::array<std::pair<float, float>, 5> Offsets{ { { 0.0f, 0.0f }, { 1.0f, 0.0f }, { -1.0f, 0.0f }, { 0.0f, 1.0f }, { 0.0f, -1.0f } } };

        for (const auto& [X, Y] : Offsets)
        {
            const RE::NiPoint3 From{ Feet.x + X * Spread, Feet.y + Y * Spread, Low };
            const RE::NiPoint3 To{ From.x, From.y, High };

            if (RayHits(Cell, From, To, Self))
                return true;
        }

        return false;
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

        const auto Owner = ControllerOf(Player);

        if (Owner != Controller)
        {
            Forget();
            Controller = Owner;
        }

        if (!Owner)
            return;

        const auto Standing = StandingShape(Owner);

        if (!Standing)
            return;

        if (Standing != Source)
        {
            if (Applied)
                Apply(Owner, Standing);

            Applied = false;
            Source = Standing;
            Unsupported = !Build(*Standing);
        }

        if (Unsupported)
            return;

        if (Player->IsSneaking())
        {
            WasBlocked = false;
            Apply(Owner, Crouch.Built);

            if (!Applied && Settings::VerboseLog())
                REX::INFO("Crouch collision: crouched");

            Applied = true;
            return;
        }

        if (!Applied)
            return;

        if (Blocked(Player, Owner))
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

    bool RefuseStand(RE::PlayerCharacter* Player, std::string_view Button)
    {
        if (!Player || !Applied || !Player->IsSneaking())
            return false;

        const auto Owner = ControllerOf(Player);

        if (!Owner || Owner != Controller)
            return false;

        const auto Refused = Blocked(Player, Owner);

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
