/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Locomotion of a vehicle that is lifted and pulled by a Magnetron.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "always.h"

#include "magnetlocomotion.h"

#include "aircrafttracker.h"
#include "anim.h"
#include "building.h"
#include "buildingtype.h"
#include "bullet.h"
#include "cell.h"
#include "combat.h"
#include "debughandler.h"
#include "drivelocomotion.h"
#include "extension.h"
#include "foot.h"
#include "footext.h"
#include "house.h"
#include "housetype.h"
#include "hoverlocomotion.h"
#include "infantry.h"
#include "ionstorm.h"
#include "mechlocomotion.h"
#include "mouse.h"
#include "objecttype.h"
#include "rules.h"
#include "rulesext.h"
#include "team.h"
#include "technotypeext.h"
#include "tibsun_globals.h"
#include "tibsun_inline.h"
#include "unit.h"
#include "unittype.h"
#include "vinifera_globals.h"
#include "tunnellocomotion.h"
#include "voc.h"
#include "walklocomotion.h"
#include "warheadtype.h"
#include "warheadtypeext.h"
#include "weapontype.h"

#include <algorithm>
#include <cmath>
#include <new>


MagnetLocomotionClass::MagnetLocomotionClass() :
    LocomotionClass(),
    State(STATE_HELD),
    DestinationCoord(COORD_NONE),
    CurrentSpeed(0.0),
    FallSpeed(0),
    BounceSpeed(0),
    FallHeight(0),
    Warhead(WARHEAD_NONE)
{
}


IFACEMETHODIMP MagnetLocomotionClass::QueryInterface(REFIID riid, LPVOID *ppvObj)
{
    if (ppvObj != nullptr && riid == __uuidof(IPiggyback)) {
        *ppvObj = static_cast<IPiggyback *>(this);
        AddRef();
        return S_OK;
    }
    return LocomotionClass::QueryInterface(riid, ppvObj);
}


IFACEMETHODIMP MagnetLocomotionClass::GetClassID(CLSID *pClassID)
{
    if (pClassID == nullptr) {
        return E_POINTER;
    }
    *pClassID = __uuidof(MagnetLocomotionClass);
    return S_OK;
}


IFACEMETHODIMP MagnetLocomotionClass::Load(IStream *pStm)
{
    HRESULT hr = LocomotionClass::Locomotion_Load(pStm);
    if (SUCCEEDED(hr)) {
        new (this) MagnetLocomotionClass(NoInitClass());
    }
    return hr;
}


IFACEMETHODIMP_(Coord) MagnetLocomotionClass::Destination()
{
    return State == STATE_LANDED ? COORD_NONE : DestinationCoord;
}


IFACEMETHODIMP_(Coord) MagnetLocomotionClass::Head_To_Coord()
{
    return LinkedTo->PositionCoord;
}


/**
 *  The height of the ground below, or of the bridge if the vehicle is above it.
 */
int MagnetLocomotionClass::Floor_Height(const Coord &coord)
{
    int floor = Map.Get_Height_GL(coord);
    if (Map[coord].IsUnderBridge && coord.Z >= floor + BRIDGE_LEPTON_HEIGHT) {
        floor += BRIDGE_LEPTON_HEIGHT;
    }
    return floor;
}


/**
 *  How far a Magnetron or the jump of a parasite has this object off the ground
 *  or bridge. 0 if it stands there or is not lifted.
 */
int MagnetLocomotionClass::Lifted_Height(const FootClass *foot)
{
    const TechnoClassExtension *extension = Extension::Fetch(static_cast<const TechnoClass *>(foot));
    if (!extension->IsMagnetLifted && !extension->IsParasiteLeaping) {
        return 0;
    }
    return std::max(foot->PositionCoord.Z - Floor_Height(foot->PositionCoord), 0);
}


/**
 *  Did a Magnetron drop this object, and it now bounces on the ground?
 */
bool MagnetLocomotionClass::Is_Bouncing(const FootClass *foot)
{
    if (!Extension::Fetch(static_cast<const TechnoClass *>(foot))->IsMagnetLifted) {
        return false;
    }

    /**
     *  A lifted object always has this locomotor.
     */
    const ILocomotion *locomotion = foot->Locomotion;
    return locomotion != nullptr && static_cast<const MagnetLocomotionClass *>(locomotion)->State == STATE_BOUNCING;
}


IFACEMETHODIMP_(LayerType) MagnetLocomotionClass::In_Which_Layer()
{
    const Coord coord = LinkedTo->PositionCoord;
    const int height = coord.Z - Floor_Height(coord);
    if (height <= 0) {
        return LAYER_GROUND;
    }
    return height < Rule->JumpjetCruiseHeight ? LAYER_AIR : LAYER_TOP;
}


/**
 *  Shows the vehicle tilted while it rocks after the impact, as the drive
 *  locomotor does.
 */
IFACEMETHODIMP_(Matrix3D) MagnetLocomotionClass::Draw_Matrix(int *key)
{
    if (State != STATE_BOUNCING) {
        return LocomotionClass::Draw_Matrix(key);
    }

    /**
     *  The shadow lies on the slope of the ground, and so does the vehicle.
     *  Hover vehicles stay level.
     */
    const bool level = LinkedTo->TClass->Locomotor == __uuidof(HoverLocomotionClass);

    const float forwards = LinkedTo->AngleRotatedForwards;
    const float sideways = LinkedTo->AngleRotatedSideways;
    if (std::fabs(forwards) < 0.005f && std::fabs(sideways) < 0.005f) {
        return level ? LocomotionClass::Draw_Matrix(key) : LocomotionClass::Shadow_Matrix(key);
    }

    if (key != nullptr) {
        *key = -1;
    }

    /**
     *  Tilt over the lower edge instead of the center. The fields are half the
     *  size of the voxel body, set when the game loads it.
     */
    const float length = float(LinkedTo->TClass->field_200);
    const float width = float(LinkedTo->TClass->field_1F8);
    const float shift_x = length - std::cos(forwards) * length;
    const float shift_y = width - std::cos(sideways) * width;

    Matrix3D lift(true);
    lift.Translate_Z(std::fabs(std::sin(sideways)) * width + std::fabs(std::sin(forwards)) * length);

    Matrix3D tilt(true);
    tilt.Translate_X(forwards < 0.0f ? -shift_x : shift_x);
    tilt.Translate_Y(sideways > 0.0f ? -shift_y : shift_y);
    tilt.Rotate_X(sideways);
    tilt.Rotate_Y(forwards);

    const Matrix3D base = level ? LocomotionClass::Draw_Matrix(key) : LocomotionClass::Shadow_Matrix(key);
    return lift * base * tilt;
}


/**
 *  A vehicle that is taken off the map while it bounces frees its cell. The
 *  game itself only does so for objects on the ground.
 */
IFACEMETHODIMP_(void) MagnetLocomotionClass::Mark_All_Occupation_Bits(MarkType mark)
{
    if (State == STATE_BOUNCING && mark == MARK_UP) {
        LinkedTo->Clear_Occupy_Bit(DestinationCoord);
    }
}


/**
 *  The object that still holds the vehicle, or nullptr.
 */
TechnoClass *MagnetLocomotionClass::Holder() const
{
    TechnoClass *source = Extension::Fetch(LinkedTo)->MagnetSource;
    if (source == nullptr || !source->IsActive || source->IsInLimbo || source->Strength <= 0) {
        return nullptr;
    }
    return Extension::Fetch(source)->MagnetTarget == LinkedTo ? source : nullptr;
}


/**
 *  Moves the vehicle, as the jumpjet does while it takes off or lands.
 */
void MagnetLocomotionClass::Move(const Coord &coord)
{
    LinkedTo->Mark(MARK_UP);
    LinkedTo->PositionCoord = coord;
    LinkedTo->Mark(MARK_DOWN);

    const FootClassExtension *extension = Extension::Fetch(LinkedTo);
    const Cell oldcell = extension->Get_Last_Flight_Cell();
    const Cell newcell = LinkedTo->Get_Cell();
    if (oldcell != CELL_NONE && oldcell != newcell) {
        AircraftTracker->Update_Position(LinkedTo, oldcell, newcell);
    }
}


/**
 *  Slides the coordinate towards another one. Returns true once it is there.
 */
bool MagnetLocomotionClass::Slide_To(Coord &coord, const Coord &to, double speed) const
{
    const double dx = to.X - coord.X;
    const double dy = to.Y - coord.Y;
    const double distance = std::sqrt(dx * dx + dy * dy);
    if (distance <= std::max(speed, 1.0)) {
        coord.X = to.X;
        coord.Y = to.Y;
        return true;
    }
    coord.X += int(std::lround(dx * speed / distance));
    coord.Y += int(std::lround(dy * speed / distance));
    return false;
}


/**
 *  The next free cell beside the firer that the vehicle can stand on.
 */
Coord MagnetLocomotionClass::Landing_Spot(const TechnoClass *source, const FootClass *target)
{
    const Cell cell = Map.Nearby_Location(source->Center_Coord().As_Cell(), target->TClass->Speed, -1, MZONE_NORMAL, source->IsOnBridge);
    return Map[cell != CELL_NONE ? cell : target->PositionCoord.As_Cell()].Center_Coord();
}


/**
 *  Is another vehicle falling on the cell this one floats to?
 */
bool MagnetLocomotionClass::Is_Spot_Taken() const
{
    for (int i = 0; i < Units.Count(); ++i) {
        const UnitClass *unit = Units[i];
        if (unit == nullptr || unit == LinkedTo || !unit->IsActive || unit->IsInLimbo) {
            continue;
        }
        const TechnoClassExtension *extension = Extension::Fetch(static_cast<const TechnoClass *>(unit));
        if (!extension->IsMagnetLifted || unit->PositionCoord.As_Cell() != DestinationCoord.As_Cell()) {
            continue;
        }
        if (extension->MagnetSource == nullptr || Extension::Fetch(extension->MagnetSource)->MagnetTarget != unit) {
            return true;
        }
    }
    return false;
}


IFACEMETHODIMP_(bool) MagnetLocomotionClass::Process()
{
    /**
     *  The vehicle may lose this locomotor below, when it is destroyed.
     */
    ILocomotionPtr keep(static_cast<ILocomotion *>(this));

    const LayerType layer = In_Which_Layer();

    if (LinkedTo->IsSelected) {
        LinkedTo->Unselect();
    }

    switch (State) {
        case STATE_HELD:
            Process_Held();
            break;

        case STATE_FALLING:
            Process_Falling();
            break;

        case STATE_BOUNCING:
            Process_Bouncing();
            break;

        default:
            break;
    }

    if (LinkedTo->IsActive && !LinkedTo->IsInLimbo && In_Which_Layer() != layer) {
        Map.Submit(LinkedTo);
    }

    return false;
}


void MagnetLocomotionClass::Process_Held()
{
    Coord coord = LinkedTo->PositionCoord;
    const int cruise = std::max(Rule->JumpjetCruiseHeight, 2 * LEVEL_LEPTON_H);

    TechnoClass *holder = Holder();
    if (holder == nullptr) {
        State = STATE_FALLING;
        FallHeight = std::max(coord.Z - Floor_Height(coord), 0);
        FallSpeed = 0;
        DestinationCoord = Map[coord].Center_Coord();
        return;
    }

    /**
     *  Rise above whatever stands below.
     */
    int desired = Map[coord].Occupier_Height() + cruise;
    if (Map[coord].IsUnderBridge) {
        desired += BRIDGE_LEPTON_HEIGHT;
    }
    const int climb = std::max(int(Rule->JumpjetClimb), 1);
    if (coord.Z < desired) {
        coord.Z = std::min(coord.Z + climb, desired);
    } else if (coord.Z > desired) {
        coord.Z = std::max(coord.Z - climb, desired);
    }

    /**
     *  Float to the firer once off the ground.
     */
    bool arrived = false;
    if (coord.Z - Floor_Height(coord) > cruise / 4) {
        CurrentSpeed = std::min(CurrentSpeed + std::max(Rule->JumpjetAcceleration, 0.1), double(std::max(Rule->JumpjetSpeed, 1)));
        arrived = Slide_To(coord, DestinationCoord, CurrentSpeed);
    }

    Move(coord);

    /**
     *  It is there: let go. As in Yuri's Revenge the firer loses its target.
     */
    if (arrived && coord.Z >= desired) {
        if (Is_Spot_Taken()) {
            return;
        }

        /**
         *  Someone moved there in the meantime: look for another place.
         */
        if (Map[DestinationCoord].Cell_Occupier(Map[DestinationCoord].IsUnderBridge) != nullptr) {
            const Coord spot = Landing_Spot(holder, LinkedTo);
            if (spot.X != DestinationCoord.X || spot.Y != DestinationCoord.Y) {
                DestinationCoord = spot;
                return;
            }
        }

        Extension::Fetch(holder)->Magnet_Release(true);
    }
}


void MagnetLocomotionClass::Process_Falling()
{
    Coord coord = LinkedTo->PositionCoord;

    /**
     *  Center on the cell first, so that it lands on one cell only.
     */
    if (coord.X != DestinationCoord.X || coord.Y != DestinationCoord.Y) {
        Slide_To(coord, DestinationCoord, std::max(double(Rule->JumpjetSpeed), 8.0));
        Move(coord);
        return;
    }

    const int floor = Floor_Height(coord);
    FallSpeed++;
    coord.Z -= FallSpeed;

    if (coord.Z > floor) {
        Move(coord);
        return;
    }

    Land();
}


/**
 *  The vehicle bounces off the ground, lower each time. Its cell stays reserved
 *  meanwhile.
 */
void MagnetLocomotionClass::Process_Bouncing()
{
    if (BounceSpeed > 0) {
        Coord coord = DestinationCoord;
        FallSpeed++;
        coord.Z = LinkedTo->PositionCoord.Z - FallSpeed;

        if (coord.Z > DestinationCoord.Z) {
            Move(coord);
            LinkedTo->Set_Occupy_Bit(DestinationCoord);
            return;
        }

        /**
         *  On the ground again.
         */
        Move(DestinationCoord);
        LinkedTo->Set_Occupy_Bit(DestinationCoord);
        BounceSpeed = BounceSpeed * 2 / 5;
        if (BounceSpeed < 4) {
            BounceSpeed = 0;
        }
        FallSpeed = -BounceSpeed;
        if (BounceSpeed > 0) {
            return;
        }
    }

    /**
     *  Only the drive locomotor shows the rest of the rocking by itself.
     */
    if (LinkedTo->TClass->Locomotor != __uuidof(DriveLocomotionClass) && ++FallSpeed < 60 &&
        (LinkedTo->RockingForwardsPerFrame != 0.0f || LinkedTo->RockingSidewaysPerFrame != 0.0f)) {
        return;
    }

    Finish();
}


/**
 *  The vehicle hits the ground. The results are those of Yuri's Revenge: it is
 *  destroyed on vehicles, buildings and impassable ground, sinks in water,
 *  crushes infantry and otherwise survives.
 */
void MagnetLocomotionClass::Land()
{
    TechnoClassExtension *extension = Extension::Fetch(LinkedTo);
    UnitClass *unit = static_cast<UnitClass *>(LinkedTo);

    Coord coord = LinkedTo->PositionCoord;
    CellClass *cellptr = &Map[coord];
    const int ground = Map.Get_Height_GL(coord);
    const int floor = Floor_Height(coord);
    const bool bridge = floor != ground;

    for (ObjectClass *object = cellptr->Cell_Occupier(bridge); object != nullptr; object = object->Next) {
        if (object == LinkedTo) {
            continue;
        }
        if (object->RTTI == RTTI_UNIT) {
            Crash();
            return;
        }
        if (object->RTTI == RTTI_BUILDING) {
            const BuildingTypeClass *type = static_cast<BuildingClass *>(object)->Class;
            if (!type->IsInvisibleInGame && !type->IsLimpetMine) {
                Crash();
                return;
            }
        }
    }

    /**
     *  Infantry below is crushed, friend or foe.
     */
    ObjectClass *object = cellptr->Cell_Occupier(bridge);
    while (object != nullptr) {
        ObjectClass *next = object->Next;
        if (object->RTTI == RTTI_INFANTRY) {
            Static_Sound(object->Class_Of()->CrushSound, coord);
            object->Record_The_Kill(extension->MagnetSource != nullptr ? extension->MagnetSource : LinkedTo);
            object->Mark(MARK_UP);
            object->Limbo();
            object->Delete_Me();
        }
        object = next;
    }

    const MoveType move = LinkedTo->Can_Enter_Cell(cellptr, FACING_NONE, bridge ? cellptr->Height + BRIDGE_CELL_HEIGHT : cellptr->Height);
    const bool blocked = move == MOVE_NO || move == MOVE_DESTROYABLE || move == MOVE_FRIENDLY_DESTROYABLE || move == MOVE_CLOSED_GATE;
    const bool sinks = blocked && !bridge && cellptr->Land_Type() == LAND_WATER;
    if (blocked && !sinks) {
        Crash();
        return;
    }

    /**
     *  Down on the ground.
     */
    LinkedTo->Mark(MARK_UP);
    LinkedTo->IsOnBridge = bridge;
    coord.Z = floor;
    LinkedTo->PositionCoord = coord;
    LinkedTo->Mark(MARK_DOWN);

    State = STATE_LANDED;
    extension->IsMagnetLifted = false;
    if (Extension::Fetch(LinkedTo)->Get_Last_Flight_Cell() != CELL_NONE) {
        AircraftTracker->Untrack(LinkedTo);
    }

    if (sinks) {
        /**
         *  MagnetSource stays set, _Record_The_Kill credits it once the
         *  vehicle is gone.
         */
        LinkedTo->IsSinking = true;
        LinkedTo->Stun();
        new AnimClass(Rule->Wake, coord);
        return;
    }

    LinkedTo->Set_Occupy_Bit(coord);
    LinkedTo->Assign_Destination(nullptr);

    const WarheadTypeClassExtension *warhead = Warhead != WARHEAD_NONE ? Extension::Fetch(Warheads[Warhead]) : nullptr;

    /**
     *  Fall damage in relation to the height. No armor, it is no weapon.
     */
    TechnoClass *source = extension->MagnetSource;
    extension->MagnetSource = nullptr;
    const int cruise = std::max(Rule->JumpjetCruiseHeight, 2 * LEVEL_LEPTON_H);
    const double share = std::min(double(FallHeight) / cruise, 1.0);
    int damage = warhead != nullptr ? int(warhead->FallDamage * share * LinkedTo->TClass->MaxStrength) : 0;
    if (damage > 0) {
        LinkedTo->Take_Damage(damage, 0, Rule->C4Warhead, source, true);
        if (!LinkedTo->IsActive || LinkedTo->IsInLimbo || LinkedTo->Strength <= 0 || unit->DeathCounter >= 0) {
            return;
        }
    }

    if (warhead != nullptr) {
        Impact(warhead, share);
        if (State == STATE_BOUNCING) {
            return;
        }
    }

    Finish();
}


/**
 *  The visible part of the impact. A fall from a low height does less.
 */
void MagnetLocomotionClass::Impact(const WarheadTypeClassExtension *warhead, double share)
{
    const Coord coord = LinkedTo->PositionCoord;

    if (warhead->FallAnim != nullptr) {
        new AnimClass(warhead->FallAnim, coord);
    }
    if (warhead->FallSound != VOC_NONE) {
        Static_Sound(warhead->FallSound, coord);
    }

    /**
     *  Tilt to a random side. The game lets it swing back.
     */
    const bool rocks = warhead->FallRocking > 0.0 && LinkedTo->TClass->IsVoxel;
    if (rocks) {
        const double speed = std::min(0.03 * warhead->FallRocking * share, 0.1);
        const double angle = Random_Pick(0, 359) * 3.14159265358979 / 180.0;
        LinkedTo->AngleRotatedForwards = 0.0f;
        LinkedTo->AngleRotatedSideways = 0.0f;
        LinkedTo->RockingForwardsPerFrame = float(speed * std::cos(angle));
        LinkedTo->RockingSidewaysPerFrame = float(speed * std::sin(angle));
    }

    /**
     *  FallSpeed is the speed of the impact.
     */
    BounceSpeed = warhead->IsFallBounce ? std::min(FallSpeed * 2 / 5, 14) : 0;
    if (BounceSpeed < 4) {
        BounceSpeed = 0;
    }
    if (BounceSpeed == 0 && !rocks) {
        return;
    }

    /**
     *  Still no orders until it lies still.
     */
    FallSpeed = -BounceSpeed;
    DestinationCoord = coord;
    State = STATE_BOUNCING;
    Extension::Fetch(static_cast<TechnoClass *>(LinkedTo))->IsMagnetLifted = true;
}


/**
 *  The vehicle lies still and can be used again.
 */
void MagnetLocomotionClass::Finish()
{
    UnitClass *unit = static_cast<UnitClass *>(LinkedTo);

    State = STATE_LANDED;
    Extension::Fetch(static_cast<TechnoClass *>(LinkedTo))->IsMagnetLifted = false;

    /**
     *  Destroyed while it bounced.
     */
    if (LinkedTo->Strength <= 0 || unit->DeathCounter >= 0) {
        return;
    }

    /**
     *  Harvesters go back to work, computer units fight on.
     */
    if (unit->Class->IsToHarvest || unit->Class->IsToVeinHarvest) {
        LinkedTo->Assign_Mission(MISSION_HARVEST);
    } else if (!LinkedTo->House->Is_Human_Player() && !LinkedTo->House->Class->IsMultiplayPassive && LinkedTo->Is_Weapon_Equipped()) {
        LinkedTo->Assign_Mission(MISSION_HUNT);
    }

    LinkedTo->Per_Cell_Process(PCP_END);
    if (LinkedTo->IsActive && !LinkedTo->IsInLimbo) {
        LinkedTo->Look();
    }
}


/**
 *  The vehicle is destroyed by the impact and damages its surroundings.
 */
void MagnetLocomotionClass::Crash()
{
    TechnoClass *source = Extension::Fetch(LinkedTo)->MagnetSource;
    const int strength = RuleExtension->IsCurrentStrengthDamage ? LinkedTo->Strength : LinkedTo->TClass->MaxStrength;
    const int impact = int(strength * RuleExtension->FallingDamageMultiplier);

    /**
     *  Stay just above the ground: the cell belongs to someone else.
     */
    Coord coord = LinkedTo->PositionCoord;
    coord.Z = Floor_Height(coord) + 1;
    Move(coord);

    int damage = LinkedTo->Strength;
    LinkedTo->Take_Damage(damage, 0, Rule->C4Warhead, source, true, true);
    if (LinkedTo->IsActive) {
        /**
         *  Iron Curtain or a death animation; neither can stay here.
         */
        if (LinkedTo->Strength > 0 && static_cast<UnitClass *>(LinkedTo)->DeathCounter < 0) {
            LinkedTo->Record_The_Kill(source);
        }
        LinkedTo->Delete_Me();
    }

    if (impact > 0) {
        Explosion_Damage(coord, impact, source, Rule->C4Warhead);
    }
}


/**
 *  FootClass::AI takes the new locomotor of the vehicle from here. The
 *  Locomotion pointer of the vehicle may already be empty at this point.
 */
IFACEMETHODIMP MagnetLocomotionClass::End_Piggyback(ILocomotion **pointer)
{
    if (pointer == nullptr) {
        return E_POINTER;
    }

    ILocomotionPtr locomotion;
    HRESULT hr = locomotion.CreateInstance(LinkedTo->TClass->Locomotor);
    if (FAILED(hr)) {
        DEBUG_ERROR("Magnet: No locomotor for \"{}\"!\n", LinkedTo->TClass->Name());
        return hr;
    }

    State = STATE_LANDED;
    Extension::Fetch(static_cast<TechnoClass *>(LinkedTo))->IsMagnetLifted = false;
    if (Extension::Fetch(LinkedTo)->Get_Last_Flight_Cell() != CELL_NONE) {
        AircraftTracker->Untrack(LinkedTo);
    }

    locomotion->Link_To_Object(LinkedTo);
    if (!LinkedTo->IsInLimbo) {
        locomotion->Unlimbo();
    }
    if (!IsPowered || (IonStorm_Is_Active() && locomotion->Is_Ion_Sensitive())) {
        locomotion->Power_Off();
    }

    *pointer = locomotion.Detach();
    return S_OK;
}


IFACEMETHODIMP MagnetLocomotionClass::Piggyback_CLSID(CLSID *classid)
{
    if (classid == nullptr) {
        return E_POINTER;
    }
    *classid = LinkedTo->TClass->Locomotor;
    return S_OK;
}


/**
 *  Is this vehicle digging or below the ground? On the surface a subterranean
 *  vehicle either stands or drives with a drive locomotor on top of its own.
 */
static bool Is_Burrowing(const UnitClass *unit)
{
    if (unit->HeightAGL < 0) {
        return true;
    }

    CLSID clsid;
    IPersistPtr persist(unit->Locomotion);
    if (persist == nullptr || FAILED(persist->GetClassID(&clsid))) {
        return true;
    }
    return clsid == __uuidof(TunnelLocomotionClass) && unit->Locomotion->Is_Moving_Now();
}


/**
 *  Can the weapon lift this target? The rules of Yuri's Revenge, plus the
 *  Tiberian Sun vehicles that cannot be taken off their way.
 */
bool MagnetLocomotionClass::Can_Lift(const TechnoClass *source, const AbstractClass *target, const WeaponTypeClass *weapon)
{
    if (target == nullptr || target->RTTI != RTTI_UNIT || target == source) {
        return false;
    }

    const UnitClass *unit = static_cast<const UnitClass *>(target);
    const UnitTypeClass *type = unit->Class;

    if (!unit->IsActive || unit->IsInLimbo || unit->Strength <= 0 || unit->DeathCounter >= 0 ||
        unit->IsSinking || unit->IsFalling || unit->IsOnCarryall || unit->IsTethered || unit->IsDumping ||
        unit->IsDeploying || unit->CurrentTube >= TUBE_FIRST) {
        return false;
    }

    if (type->IsTrain || unit->IsFollowing || unit->FollowingMe != nullptr ||
        type->IsSmallVisceroid || type->IsLargeVisceroid || type->IsJellyfish) {
        return false;
    }

    /**
     *  Ground vehicles only: no jumpjets or other flyers. Subterranean
     *  vehicles only while they are on the surface.
     */
    if (type->Locomotor != __uuidof(DriveLocomotionClass) && type->Locomotor != __uuidof(HoverLocomotionClass) &&
        type->Locomotor != __uuidof(WalkLocomotionClass) && type->Locomotor != __uuidof(MechLocomotionClass) &&
        type->Locomotor != __uuidof(TunnelLocomotionClass)) {
        return false;
    }
    if (type->Locomotor == __uuidof(TunnelLocomotionClass) && Is_Burrowing(unit)) {
        return false;
    }
    if (unit->In_Which_Layer() != LAYER_GROUND) {
        return false;
    }

    const TechnoClassExtension *extension = Extension::Fetch(static_cast<const TechnoClass *>(unit));
    if (extension->IsMagnetLifted || extension->IronCurtainTimer > 0) {
        return false;
    }

    /**
     *  Still inside of the war factory.
     */
    const BuildingClass *building = Map[unit->PositionCoord].Cell_Building();
    if (building != nullptr && building->Class->IsWeaponsFactory && !unit->IsOnBridge) {
        return false;
    }

    /**
     *  The damage of the weapon is the size limit.
     */
    return Extension::Fetch(static_cast<const TechnoTypeClass *>(type))->Size < weapon->Attack;
}


/**
 *  A projectile detonated. Returns true if its warhead lifts targets; it does
 *  no damage then.
 */
bool MagnetLocomotionClass::Bullet_Detonated(BulletClass *bullet)
{
    const WarheadTypeClassExtension *warhead_ext = Extension::Fetch(bullet->Warhead);
    if (!warhead_ext->IsLocomotor) {
        return false;
    }

    TechnoClass *source = bullet->Payback;
    if (source == nullptr || !source->IsActive || source->IsInLimbo || source->Strength <= 0 || bullet->TarCom == nullptr) {
        return true;
    }

    TechnoClassExtension *source_ext = Extension::Fetch(source);
    if (source_ext->IsMagnetLifted || source_ext->MagnetTarget == bullet->TarCom || source->TarCom != bullet->TarCom) {
        return true;
    }

    const WeaponTypeClass *weapon = source_ext->Magnet_Weapon();
    if (weapon != nullptr && Can_Lift(source, bullet->TarCom, weapon)) {
        Lift(source, static_cast<UnitClass *>(bullet->TarCom), bullet->Warhead);
    }
    return true;
}


/**
 *  Takes the vehicle off the ground.
 */
bool MagnetLocomotionClass::Lift(TechnoClass *source, FootClass *target, const WarheadTypeClass *warhead)
{
    ILocomotionPtr locomotion;
    if (FAILED(locomotion.CreateInstance(__uuidof(MagnetLocomotionClass)))) {
        DEBUG_ERROR("Magnet: Failed to create the locomotor!\n");
        return false;
    }

    TechnoClassExtension *source_ext = Extension::Fetch(source);
    TechnoClassExtension *target_ext = Extension::Fetch(static_cast<TechnoClass *>(target));

    source_ext->Magnet_Release(false);
    target_ext->Magnet_Release(true);

    /**
     *  Let go of everything it was doing.
     */
    target->Transmit_Message(RADIO_OVER_OUT);
    if (target->Team != nullptr) {
        target->Team->Remove(target);
    }
    target->Assign_Target(nullptr);
    target->Clear_Navigation_List();
    target->Assign_Destination(nullptr);
    target->Path[0] = FACING_NONE;
    target->Assign_Mission(MISSION_GUARD);
    target->Commence();
    target->Unselect();

    /**
     *  Free the cells it stands on and drives to.
     */
    const LayerType layer = target->In_Which_Layer();
    target->Locomotion->Mark_All_Occupation_Bits(MARK_UP);
    target->Mark(MARK_UP);
    Coord coord = target->PositionCoord;
    target->Clear_Occupy_Bit(coord);
    target->IsOnBridge = false;
    target->Set_Speed(0.0);

    locomotion->Link_To_Object(target);
    MagnetLocomotionClass *magnet = static_cast<MagnetLocomotionClass *>(static_cast<ILocomotion *>(locomotion));
    magnet->DestinationCoord = Landing_Spot(source, target);
    magnet->Warhead = WarheadType(Warheads.ID(const_cast<WarheadTypeClass *>(warhead)));

    target->Locomotion = locomotion;

    /**
     *  A bit above the ground, so that it no longer occupies the cell.
     */
    coord.Z += 1;
    target->PositionCoord = coord;
    target->Mark(MARK_DOWN);
    if (target->In_Which_Layer() != layer) {
        Map.Submit(target);
    }

    source_ext->MagnetTarget = target;
    target_ext->MagnetSource = source;
    target_ext->IsMagnetLifted = true;

    /**
     *  A vehicle that is about to cloak would slip away.
     */
    if (target_ext->Is_Magnet_Cloak_Blocked()) {
        target->Do_Uncloak();
    }

    if (Extension::Fetch(target)->Get_Last_Flight_Cell() == CELL_NONE) {
        AircraftTracker->Track(target);
    }

    DEV_DEBUG_INFO("Magnet: \"{}\" lifts \"{}\" at frame {}.\n", source->TClass->Name(), target->TClass->Name(), Frame);
    return true;
}


/**
 *  The vehicle left the map in the air (super weapon, transport, death): it
 *  gets its own locomotor back at once.
 */
void MagnetLocomotionClass::Abort(FootClass *foot)
{
    TechnoClassExtension *extension = Extension::Fetch(static_cast<TechnoClass *>(foot));
    if (extension->MagnetSource != nullptr) {
        TechnoClassExtension *source_ext = Extension::Fetch(extension->MagnetSource);
        if (source_ext->MagnetTarget == foot) {
            source_ext->MagnetTarget = nullptr;
        }
        extension->MagnetSource = nullptr;
    }

    IPiggybackPtr piggy(foot->Locomotion);
    if (piggy != nullptr) {
        ILocomotion *locomotion = nullptr;
        if (SUCCEEDED(piggy->End_Piggyback(&locomotion)) && locomotion != nullptr) {
            foot->Locomotion.Attach(locomotion);
        }
    }
    extension->IsMagnetLifted = false;
}
