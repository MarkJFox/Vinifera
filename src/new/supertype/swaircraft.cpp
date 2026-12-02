/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Aircraft sent by super weapons of a new type: they enter at the
 *          map edge, fly to the target, act there and leave the map on the
 *          far side (spy plane, paradrop, parabombs).
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "swaircraft.h"

#include "aircraft.h"
#include "aircraftext.h"
#include "aircrafttype.h"
#include "aircrafttypeext.h"
#include "bullet.h"
#include "bullettype.h"
#include "supertypeext.h"
#include "weapontype.h"
#include "coord.h"
#include "rules.h"
#include "voc.h"
#include "cell.h"
#include "debughandler.h"
#include "foot.h"
#include "extension.h"
#include "house.h"
#include "housetype.h"
#include "mouse.h"
#include "newsupertype.h"
#include "supertype.h"
#include "tibsun_globals.h"
#include "tibsun_inline.h"

#include <algorithm>
#include <cmath>


/**
 *  The target counts as reached within this distance (leptons, ground plane).
 *  Large enough that the aircraft never gets to land or hover at the target.
 */
static constexpr int ARRIVAL_DISTANCE = CELL_LEPTON_W * 3 / 2;

/**
 *  The aircraft is removed this close to its exit cell.
 */
static constexpr int EXIT_DISTANCE = CELL_LEPTON_W * 2;

/**
 *  Paratroopers land this far beside the flight line, alternating left and
 *  right (as in Red Alert 2), so the parachutes do not stack up.
 */
static constexpr unsigned DROP_SIDE_OFFSET = CELL_LEPTON_W / 2;

/**
 *  Several aircraft of one flight enter Formation.Spacing= cells apart,
 *  across the flight line, and Formation.Delay= frames after each other
 *  (aircraft type). All fly over the same target, so the delay keeps them
 *  from meeting there.
 */


/**
 *  Puts a waiting aircraft onto the map at its entry cell and sends it to
 *  its target.
 */
static bool Enter_Map(AircraftClass *aircraft, AircraftClassExtension *aircraft_ext)
{
    const Cell &entry = aircraft_ext->SWEntry;
    const Coord coord = Map[entry].Center_Coord();

    ++ScenarioInit;
    const bool placed = aircraft->Unlimbo(coord, Direction256(entry, aircraft_ext->SWTarget));
    --ScenarioInit;

    if (!placed) {
        return false;
    }

    aircraft_ext->SWStage = SuperWeaponAircraft::STAGE_APPROACH;
    aircraft->Assign_Mission(MISSION_MOVE);
    aircraft->Assign_Destination(&Map[aircraft_ext->SWTarget]);
    aircraft->Commence();
    return true;
}


/**
 *  Drops one bomb of the weapon by parachute under the aircraft. The
 *  projectile has Dropping=yes, so it explodes when it lands.
 */
static void Drop_Bomb(AircraftClass *aircraft, const WeaponTypeClass *weapon)
{
    Coord drop = aircraft->Center_Coord();
    CellClass *cell = &Map[drop.As_Cell()];

    BulletClass *bomb = BulletClass::Create_Bullet(
        const_cast<BulletTypeClass *>(weapon->Bullet),
        cell,
        aircraft,
        weapon->Attack,
        const_cast<WarheadTypeClass *>(weapon->WarheadPtr),
        int(weapon->MaxSpeed),
        weapon->ProjectileRange,
        weapon->IsBright);

    if (bomb == nullptr) {
        return;
    }

    /**
     *  Create_Bullet leaves the flight velocity as it is; a bomb on a
     *  parachute has none. BulletClass::AI uses a zero velocity to tell it
     *  apart from a bomb in free fall and makes it explode when it lands.
     */
    bomb->Fly.field_88 = 0.0;
    bomb->Fly.field_90 = 0.0;
    bomb->Fly.field_98 = 0.0;

    if (!bomb->Paradrop(drop)) {
        delete bomb;
    }
}


/**
 *  Drops one passenger by parachute beside the aircraft. A passenger that
 *  finds no free spot stays on board and is tried again later.
 */
static void Drop_Passenger(AircraftClass *aircraft, AircraftClassExtension *aircraft_ext)
{
    FootClass *passenger = aircraft->Cargo.Detach_Object();
    if (passenger == nullptr) {
        return;
    }

    DirType side = aircraft->PrimaryFacing.Current();
    if (aircraft_ext->SWDropCount & 1) {
        side += (unsigned short)0x4000;
    } else {
        side -= (unsigned short)0x4000;
    }

    Coord drop = Coord_Move(aircraft->Center_Coord(), side, DROP_SIDE_OFFSET);

    if (passenger->Paradrop(drop)) {
        Static_Sound(Rule->ChuteSound, aircraft->PositionCoord);
        ++aircraft_ext->SWDropCount;
        return;
    }

    aircraft->Cargo.Attach(passenger);
    passenger->Hidden();
}


/**
 *  Distance between two coordinates on the ground plane, ignoring height.
 */
static int Ground_Distance(const Coord &a, const Coord &b)
{
    const double dx = double(a.X) - double(b.X);
    const double dy = double(a.Y) - double(b.Y);
    return int(std::sqrt(dx * dx + dy * dy));
}


/**
 *  Walks from the origin cell in the given direction (cells, any length) to
 *  the last cell that is still on the map.
 */
static Cell Edge_Cell(const Cell &origin, double dx, double dy)
{
    const double length = std::sqrt(dx * dx + dy * dy);
    if (length < 0.001) {
        dx = 1.0;
        dy = 0.0;
    } else {
        dx /= length;
        dy /= length;
    }

    Cell last = origin;
    for (int step = 1; step < 1024; ++step) {
        const Cell cell(short(origin.X + std::lround(dx * step)), short(origin.Y + std::lround(dy * step)));
        if (!Map.In_Radar(cell)) {
            break;
        }
        last = cell;
    }

    return last;
}


/**
 *  Continues the line from the entry cell through the target to the last
 *  cell that is still on the map.
 */
static Cell Exit_Cell(const Cell &entry, const Cell &target)
{
    return Edge_Cell(target, double(target.X) - double(entry.X), double(target.Y) - double(entry.Y));
}


/**
 *  The map edge the flight enters from: from the target towards the owner's
 *  base and on to the map edge behind it, so the aircraft come from home. A
 *  house without a base (or a target on the base) uses its starting edge.
 *
 *  Cell X/Y run diagonally on the screen: north is (-1,-1), east (1,-1),
 *  south (1,1) and west (-1,1).
 */
static Cell Entry_Cell(HouseClass *house, const Cell &target, int direction)
{
    double dx = 0.0;
    double dy = 0.0;

    /**
     *  A fixed screen direction. Cell X grows towards the screen's south
     *  east, cell Y towards its south west.
     */
    static const int _deltas[SuperWeaponAircraft::DIRECTION_COUNT][2] = {
        {  0,  0 },     // Auto
        { -1, -1 },     // North
        {  0, -1 },     // North east
        {  1, -1 },     // East
        {  1,  0 },     // South east
        {  1,  1 },     // South
        {  0,  1 },     // South west
        { -1,  1 },     // West
        { -1,  0 },     // North west
    };

    if (direction > SuperWeaponAircraft::DIRECTION_AUTO && direction < SuperWeaponAircraft::DIRECTION_COUNT) {
        return Edge_Cell(target, _deltas[direction][0], _deltas[direction][1]);
    }

    if (house->Center != COORD_NONE) {
        const Cell base = house->Center.As_Cell();
        dx = double(base.X) - double(target.X);
        dy = double(base.Y) - double(target.Y);
    }

    if (std::abs(dx) + std::abs(dy) < 4.0) {
        switch (house->Get_Starting_Edge()) {
            default:
            case SOURCE_NORTH: dx = -1.0; dy = -1.0; break;
            case SOURCE_EAST:  dx =  1.0; dy = -1.0; break;
            case SOURCE_SOUTH: dx =  1.0; dy =  1.0; break;
            case SOURCE_WEST:  dx = -1.0; dy =  1.0; break;
        }
    }

    return Edge_Cell(target, dx, dy);
}


/**
 *  Sends count aircraft of the type for the super weapon to the target.
 *
 *  @author: Aftermath
 */
int SuperWeaponAircraft::Launch(HouseClass *house, const SuperWeaponTypeClass *swtype, const AircraftTypeClass *type, int count, const Cell &target, const std::vector<FootClass *> *cargo, int direction, const WeaponTypeClass *bomb_weapon, int bombs, int bomb_delay)
{
    std::vector<AircraftClass *> placed_aircraft;

    if (house == nullptr || type == nullptr || count <= 0 || target == CELL_NONE) {
        if (cargo != nullptr) {
            for (FootClass *object : *cargo) {
                delete object;
            }
        }
        return 0;
    }

    const Cell entry = Entry_Cell(house, target, direction);
    const Cell exit = Exit_Cell(entry, target);

    /**
     *  Several aircraft fly side by side: offset them across the flight line.
     */
    double nx = -(double(target.Y) - double(entry.Y));
    double ny = double(target.X) - double(entry.X);
    const double length = std::sqrt(nx * nx + ny * ny);
    if (length >= 1.0) {
        nx /= length;
        ny /= length;
    } else {
        nx = 1.0;
        ny = 0.0;
    }

    const AircraftTypeClassExtension *formation_ext = Extension::Fetch(type);
    const int formation_spacing = (formation_ext != nullptr) ? std::max(formation_ext->FormationSpacing, 0) : 8;
    const int formation_delay = (formation_ext != nullptr) ? std::max(formation_ext->FormationDelay, 0) : 30;

    int launched = 0;
    for (int index = 0; index < count; ++index) {

        /**
         *  Each aircraft enters beside the first (0, +1, -1, +2, ... times
         *  the spacing) and later than it, flies over the same target and
         *  leaves on its own line.
         */
        const int side = (index + 1) / 2 * ((index % 2) ? 1 : -1) * formation_spacing;
        const int shift_x = int(std::lround(nx * side));
        const int shift_y = int(std::lround(ny * side));

        const Cell plane_target = target;

        /**
         *  An entry shifted off the map moves along the flight line onto it.
         */
        Cell cell(short(entry.X + shift_x), short(entry.Y + shift_y));
        for (int step = 0; step < 32 && !Map.In_Radar(cell); ++step) {
            const int dx = int(plane_target.X) - int(cell.X);
            const int dy = int(plane_target.Y) - int(cell.Y);
            cell.X = short(cell.X + ((dx > 0) - (dx < 0)));
            cell.Y = short(cell.Y + ((dy > 0) - (dy < 0)));
        }
        if (!Map.In_Radar(cell)) {
            cell = entry;
        }

        const Cell plane_exit = Exit_Cell(cell, plane_target);

        AircraftClass *aircraft = new AircraftClass(const_cast<AircraftTypeClass *>(type), house);
        if (aircraft == nullptr) {
            break;
        }

        /**
         *  Mark the flight before it enters the map, so that the FixedWing
         *  control and the loaner rules apply from the start: a loaner enters
         *  at flight level.
         */
        AircraftClassExtension *aircraft_ext = Extension::Fetch(aircraft);
        aircraft_ext->SWTypeIndex = (swtype != nullptr) ? swtype->HeapID : -1;
        aircraft_ext->SWNextDrop = 0;
        aircraft_ext->SWDropCount = 0;
        aircraft_ext->SWBombs = (bomb_weapon != nullptr) ? std::max(bombs, 0) : 0;
        aircraft_ext->SWBombWeapon = bomb_weapon;
        aircraft_ext->SWBombDelay = std::max(bomb_delay, 0);
        aircraft_ext->SWStage = STAGE_APPROACH;
        aircraft_ext->SWTarget = plane_target;
        aircraft_ext->SWExit = plane_exit;
        aircraft_ext->SWEntry = cell;
        aircraft_ext->SWStartFrame = Frame + long(index) * formation_delay;
        aircraft->IsALoaner = true;

        /**
         *  The first aircraft enters now, the others wait off the map
         *  (in limbo) until their turn in Update.
         */
        if (index == 0) {
            if (!Enter_Map(aircraft, aircraft_ext)) {
                delete aircraft;
                continue;
            }
        } else {
            aircraft_ext->SWStage = STAGE_WAITING;
        }

        placed_aircraft.push_back(aircraft);
        ++launched;
    }

    /**
     *  Load the cargo, shared out evenly. Without an aircraft it is lost.
     */
    if (cargo != nullptr) {
        for (size_t index = 0; index < cargo->size(); ++index) {
            FootClass *object = (*cargo)[index];
            if (object == nullptr) {
                continue;
            }
            if (placed_aircraft.empty()) {
                delete object;
                continue;
            }
            AircraftClass *aircraft = placed_aircraft[index % placed_aircraft.size()];
            aircraft->Cargo.Attach(object);
            aircraft->Passenger = true;
        }
    }

    if (launched == 0) {
        return 0;
    }

    DEV_DEBUG_INFO("SuperWeaponAircraft: house={} sw={} type={} launched={}/{} entry=({},{}) target=({},{}) exit=({},{})\n",
        house->Class->Name(), (swtype != nullptr) ? swtype->Name() : "<trigger>", type->Name(), launched, count,
        int(entry.X), int(entry.Y), int(target.X), int(target.Y), int(exit.X), int(exit.Y));

    return launched;
}


/**
 *  Steers the house's super weapon aircraft.
 *
 *  The flight is kept on its course even if it gets other orders. Aircraft
 *  that are shot down simply disappear from the list; the state lives on the
 *  aircraft, so nothing refers to it afterwards.
 *
 *  @author: Aftermath
 */
void SuperWeaponAircraft::Update(HouseClass *house)
{
    for (int index = 0; index < Aircrafts.Count(); ++index) {
        AircraftClass *aircraft = Aircrafts[index];
        if (aircraft == nullptr || aircraft->House != house || !aircraft->IsActive) {
            continue;
        }

        AircraftClassExtension *aircraft_ext = Extension::Fetch(aircraft);
        if (aircraft_ext == nullptr || aircraft_ext->SWStage == STAGE_NONE) {
            continue;
        }

        /**
         *  A later aircraft of the flight enters the map when its turn comes.
         *  If it cannot, it is lost with its cargo.
         */
        if (aircraft_ext->SWStage == STAGE_WAITING) {
            if (aircraft->IsInLimbo && Frame >= aircraft_ext->SWStartFrame && !Enter_Map(aircraft, aircraft_ext)) {
                while (aircraft->Cargo.Is_Something_Attached()) {
                    FootClass *object = aircraft->Cargo.Detach_Object();
                    if (object == nullptr) {
                        break;
                    }
                    delete object;
                }
                aircraft_ext->SWStage = STAGE_NONE;
                delete aircraft;
                --index;
            }
            continue;
        }

        if (aircraft->IsInLimbo || aircraft->Strength <= 0) {
            continue;
        }

        const SuperWeaponTypeClass *swtype = (aircraft_ext->SWTypeIndex >= 0 && aircraft_ext->SWTypeIndex < SuperWeaponTypes.Count()) ? SuperWeaponTypes[aircraft_ext->SWTypeIndex] : nullptr;
        const NewSuperWeaponType *new_type = (swtype != nullptr) ? NewSuperWeaponType::For(swtype) : nullptr;

        const Cell goal = (aircraft_ext->SWStage == STAGE_APPROACH) ? aircraft_ext->SWTarget : aircraft_ext->SWExit;
        CellClass *goal_cell = &Map[goal];
        const int distance = Ground_Distance(aircraft->PositionCoord, goal_cell->Center_Coord());

        if (aircraft_ext->SWStage == STAGE_APPROACH) {

            if (distance <= ARRIVAL_DISTANCE) {

                if (new_type != nullptr) {
                    new_type->Aircraft_Arrived(aircraft, swtype, aircraft_ext->SWTarget);
                }

                /**
                 *  The callback may have destroyed the aircraft.
                 */
                if (!aircraft->IsActive || aircraft->IsInLimbo) {
                    continue;
                }

                aircraft_ext->SWStage = STAGE_LEAVE;
                aircraft->Assign_Mission(MISSION_MOVE);
                aircraft->Assign_Destination(&Map[aircraft_ext->SWExit]);
                continue;
            }

        } else if (distance <= EXIT_DISTANCE) {

            /**
             *  Left the battlefield. Cargo that could not be dropped (no free
             *  cell on the way) leaves with it.
             */
            while (aircraft->Cargo.Is_Something_Attached()) {
                FootClass *object = aircraft->Cargo.Detach_Object();
                if (object == nullptr) {
                    break;
                }
                object->Delete_Me();
            }

            aircraft_ext->SWStage = STAGE_NONE;
            aircraft->Delete_Me();
            continue;

        } else if (aircraft->Cargo.Is_Something_Attached() && Frame >= aircraft_ext->SWNextDrop) {

            /**
             *  Past the target: drop one passenger by parachute. A passenger
             *  that finds no free cell stays on board and is tried again
             *  further along the flight.
             */
            Drop_Passenger(aircraft, aircraft_ext);

            const AircraftTypeClassExtension *type_ext = Extension::Fetch(aircraft->Class);
            const int delay = (type_ext != nullptr) ? std::max(type_ext->ParaDropDelay, 1) : 5;
            aircraft_ext->SWNextDrop = Frame + delay;
        }

        /**
         *  Parachute bombs: the line of bombs starts before the target, so
         *  that it is centred on it, and goes on until all are dropped.
         */
        if (aircraft_ext->SWBombs > 0 && Frame >= aircraft_ext->SWNextDrop) {

            const WeaponTypeClass *weapon = aircraft_ext->SWBombWeapon;

            const AircraftTypeClassExtension *type_ext = Extension::Fetch(aircraft->Class);
            int delay = (aircraft_ext->SWBombDelay > 0) ? aircraft_ext->SWBombDelay
                      : (type_ext != nullptr) ? type_ext->ParaDropDelay : 5;
            delay = std::max(delay, 1);

            if (weapon == nullptr) {
                aircraft_ext->SWBombs = 0;

            } else {
                int lead = 0;
                if (aircraft_ext->SWStage == STAGE_APPROACH && aircraft->Locomotion != nullptr) {
                    const int speed = std::max(aircraft->Locomotion->Apparent_Speed(), 1);
                    lead = (aircraft_ext->SWBombs - 1) * delay * speed / 2;
                }

                if (aircraft_ext->SWStage == STAGE_LEAVE || distance <= lead) {
                    Drop_Bomb(aircraft, weapon);
                    --aircraft_ext->SWBombs;
                    aircraft_ext->SWNextDrop = Frame + delay;
                }
            }
        }

        /**
         *  Keep the course.
         */
        if (aircraft->NavCom != goal_cell) {
            aircraft->Assign_Destination(goal_cell);
        }
        if (aircraft->CurrentMission != MISSION_MOVE && aircraft->MissionQueue != MISSION_MOVE) {
            aircraft->Assign_Mission(MISSION_MOVE);
        }
    }
}
