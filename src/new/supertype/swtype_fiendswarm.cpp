/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  New super weapon type "FiendSwarm": the ground around the target
 *          quakes, then Tiberium creatures dig themselves out of it and
 *          attack the nearest enemy.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "swtype_fiendswarm.h"

#include "anim.h"
#include "animtype.h"
#include "cell.h"
#include "debughandler.h"
#include "extension.h"
#include "foot.h"
#include "house.h"
#include "housetype.h"
#include "mouse.h"
#include "scenario.h"
#include "super.h"
#include "superext.h"
#include "supertype.h"
#include "supertypeext.h"
#include "techno.h"
#include "technotype.h"
#include "tibsun_globals.h"
#include "tibsun_inline.h"
#include "vinifera_globals.h"
#include "voc.h"

#include <algorithm>
#include <cmath>
#include <vector>


/**
 *  The radius in cells the creatures come out in.
 */
static double Range_Of(const SuperWeaponTypeClass *type)
{
    const SuperWeaponTypeClassExtension *type_ext = (type != nullptr) ? Extension::Fetch(type) : nullptr;
    return (type_ext != nullptr && type_ext->Range > 0.0) ? type_ext->Range : FiendSwarmSuperWeaponType::DEFAULT_RANGE;
}


/**
 *  Can a creature come out of the cell? Land it can stand on, no building,
 *  nothing in the way.
 */
static bool Is_Free_Cell(const Cell &cell)
{
    if (!Map.In_Radar(cell)) {
        return false;
    }

    CellClass &cellptr = Map[cell];
    if (cellptr.Cell_Building() != nullptr || cellptr.Cell_Occupier() != nullptr) {
        return false;
    }

    return cellptr.Is_Clear_To_Move(SPEED_FOOT, false, false, -1, MZONE_NORMAL);
}


/**
 *  Can a creature dig through the ground of the cell? Soil, sand, rough
 *  ground, weeds and Tiberium yes; pavement and roads (Land=Road), rock,
 *  walls, water, ice, rails and tunnels no.
 */
static bool Is_Diggable(const Cell &cell)
{
    switch (Map[cell].Land_Type()) {
        case LAND_CLEAR:
        case LAND_TIBERIUM:
        case LAND_BEACH:
        case LAND_ROUGH:
        case LAND_WEEDS:
            return true;
        default:
            return false;
    }
}


/**
 *  The cells the creatures of one strike come out of: free cells with
 *  diggable ground in SW.Range=. When there are fewer of them than creatures,
 *  the radius grows (up to Fiend.MaxRange=) until there are enough; when
 *  even that is not enough, fewer creatures come.
 */
static std::vector<Cell> Dig_Cells(const Cell &center, double range, int count, int max_range)
{
    struct Spot { double Distance; Cell Where; };
    std::vector<Spot> spots;

    const double limit = std::max(range, double(max_range));
    const int bound = int(limit);

    for (int y = -bound; y <= bound; ++y) {
        for (int x = -bound; x <= bound; ++x) {
            const double distance = std::sqrt(double(x * x + y * y));
            if (distance > limit) {
                continue;
            }
            const Cell candidate(center.X + x, center.Y + y);
            if (Is_Free_Cell(candidate) && Is_Diggable(candidate)) {
                spots.push_back({distance, candidate});
            }
        }
    }

    std::vector<Cell> cells;
    if (spots.empty() || count <= 0) {
        return cells;
    }

    std::sort(spots.begin(), spots.end(), [](const Spot &a, const Spot &b) { return a.Distance < b.Distance; });

    /**
     *  The radius needed: SW.Range=, or as far out as the count-th cell lies.
     */
    double radius = range;
    if (int(spots.size()) >= count) {
        radius = std::max(radius, std::ceil(spots[count - 1].Distance));
    } else {
        radius = limit;
    }

    for (const Spot &spot : spots) {
        if (spot.Distance <= radius) {
            cells.push_back(spot.Where);
        }
    }

    /**
     *  Random order, with the scenario random generator (same in multiplayer).
     */
    for (int index = int(cells.size()) - 1; index > 0; --index) {
        std::swap(cells[index], cells[Scen->RandomNumber(0, index)]);
    }

    if (int(cells.size()) > count) {
        cells.resize(count);
    }

    return cells;
}


/**
 *  The nearest diggable cell the creature can enter, at most "max_range"
 *  cells from the given one; CELL_NONE if there is none.
 */
static Cell Nearest_Dig_Cell(FootClass *creature, const Cell &center, int max_range)
{
    for (int radius = 0; radius <= max_range; ++radius) {
        for (int y = -radius; y <= radius; ++y) {
            for (int x = -radius; x <= radius; ++x) {
                if (std::max(std::abs(x), std::abs(y)) != radius) {
                    continue;
                }
                const Cell candidate(center.X + x, center.Y + y);
                if (!Map.In_Radar(candidate) || !Is_Diggable(candidate)) {
                    continue;
                }
                if (creature->Can_Enter_Cell(&Map[candidate]) == MOVE_OK) {
                    return candidate;
                }
            }
        }
    }
    return CELL_NONE;
}


/**
 *  The nearest enemy the creature can see a way to: alive, on the map, on
 *  the ground or in the air when close to it.
 */
static TechnoClass *Nearest_Enemy(const TechnoClass *creature)
{
    TechnoClass *best = nullptr;
    int best_distance = 0;

    for (int index = 0; index < Technos.Count(); ++index) {
        TechnoClass *techno = Technos[index];
        if (techno == nullptr || techno == creature || !techno->IsActive || !techno->IsDown || techno->IsInLimbo || techno->Strength <= 0) {
            continue;
        }
        if (techno->House == nullptr || creature->House->Is_Ally(techno->House)) {
            continue;
        }
        if (techno->In_Air()) {
            continue;
        }

        const int distance = creature->Distance(techno);
        if (best == nullptr || distance < best_distance) {
            best = techno;
            best_distance = distance;
        }
    }

    return best;
}


/**
 *  Removes the creature from the list of the super weapon.
 */
static void Remove_Fiend(SuperClassExtension *ext, int index)
{
    for (int next = index + 1; next < ext->FiendCount; ++next) {
        ext->Fiends[next - 1] = ext->Fiends[next];
    }
    --ext->FiendCount;
}


/**
 *  The creature digs itself out: it appears in its cell (or the nearest free
 *  one) and goes for the nearest enemy, then keeps hunting.
 */
static void Emerge(SuperClass *super, const SuperWeaponTypeClassExtension *type_ext, const SuperClassExtension::FiendStruct &fiend)
{
    if (fiend.Type < 0 || fiend.Type >= type_ext->FiendTypes.Count()) {
        return;
    }

    const TechnoTypeClass *type = type_ext->FiendTypes[fiend.Type];
    if (type == nullptr) {
        return;
    }

    HouseClass *house = super->House;

    ++ScenarioInit;
    ObjectClass *object = type->Create_One_Of(house);
    --ScenarioInit;

    if (object == nullptr) {
        return;
    }

    if (!object->Is_Foot()) {
        delete object;
        return;
    }

    FootClass *creature = static_cast<FootClass *>(object);

    /**
     *  Something has moved onto the hole since: the creature comes out in the
     *  nearest cell with diggable ground instead, never on pavement or rock.
     */
    const Cell place = Nearest_Dig_Cell(creature, Cell(fiend.X, fiend.Y), 3);
    if (place == CELL_NONE) {
        delete creature;
        return;
    }

    Coord coord = Map[place].Center_Coord();
    coord.Z = Map.Get_Height_GL(coord);

    if (!creature->Unlimbo(coord, Dir256(Scen->RandomNumber(0, 255)))) {
        delete creature;
        return;
    }

    creature->Look();

    creature->Assign_Mission(MISSION_HUNT);
    TechnoClass *enemy = Nearest_Enemy(creature);
    if (enemy != nullptr) {
        creature->Assign_Target(enemy);
    }
    creature->Commence();
}


/**
 *  The target must be a cell on the visible part of the map.
 *
 *  @author: Aftermath
 */
bool FiendSwarmSuperWeaponType::Can_Fire_At(const SuperWeaponTypeClass *type, const HouseClass *house, const Cell &cell, const ObjectClass *object) const
{
    return house != nullptr && cell != CELL_NONE && Map.In_Radar(cell);
}


/**
 *  Starts the quake and picks the creatures: their number, types and the
 *  free cells in SW.Range= they come out of.
 *
 *  @author: Aftermath
 */
bool FiendSwarmSuperWeaponType::Activate(SuperClass *super, const Cell &cell, bool player) const
{
    if (super == nullptr || super->House == nullptr || cell == CELL_NONE) {
        return false;
    }

    SuperClassExtension *ext = Extension::Fetch(super);
    const SuperWeaponTypeClassExtension *type_ext = Extension::Fetch(super->Class);
    if (ext == nullptr || type_ext == nullptr) {
        return false;
    }

    /**
     *  Only units that walk or drive: infantry and vehicles.
     */
    std::vector<short> types;
    for (int index = 0; index < type_ext->FiendTypes.Count(); ++index) {
        const TechnoTypeClass *type = type_ext->FiendTypes[index];
        if (type == nullptr) {
            continue;
        }
        const RTTIType rtti = type->Fetch_RTTI();
        if (rtti == RTTI_INFANTRYTYPE || rtti == RTTI_UNITTYPE) {
            types.push_back(short(index));
        } else {
            DEBUG_WARNING("SuperWeaponType \"{}\": Fiend.Types= entry \"{}\" is no infantry or vehicle and is skipped.\n", super->Class->Name(), type->Name());
        }
    }

    if (types.empty()) {
        DEBUG_WARNING("SuperWeaponType \"{}\": Type=FiendSwarm needs infantry or vehicles in Fiend.Types=.\n", super->Class->Name());
        return false;
    }

    const int count = Scen->RandomNumber(type_ext->FiendMinimum, type_ext->FiendMaximum);
    if (count <= 0) {
        return false;
    }

    /**
     *  Where they come out: diggable free ground in range, or further out.
     */
    const std::vector<Cell> cells = Dig_Cells(cell, Range_Of(super->Class), count, type_ext->FiendMaxRange);
    if (cells.empty()) {
        DEBUG_WARNING("SuperWeaponType \"{}\": no diggable ground within Fiend.MaxRange={} of ({},{}), no creatures come.\n",
            super->Class->Name(), type_ext->FiendMaxRange, int(cell.X), int(cell.Y));
        return false;
    }

    /**
     *  The quake, with its sound at the target.
     */
    ext->FiendQuakeEnd = Frame + type_ext->FiendQuakeDuration;
    if (type_ext->FiendQuakeSound != VOC_NONE) {
        Static_Sound(type_ext->FiendQuakeSound, Map[cell].Center_Coord());
    }

    for (int number = 0; number < int(cells.size()); ++number) {
        const Cell &spot = cells[number];

        if (ext->FiendCount >= ext->Fiends.Length()) {
            ext->Fiends.Resize(std::max(8, ext->Fiends.Length() * 2));
        }

        SuperClassExtension::FiendStruct &fiend = ext->Fiends[ext->FiendCount++];
        fiend.X = spot.X;
        fiend.Y = spot.Y;
        fiend.Type = types[Scen->RandomNumber(0, int(types.size()) - 1)];
        fiend.IsDigging = 0;
        fiend.DigFrame = ext->FiendQuakeEnd + number * type_ext->FiendDelay;
        fiend.EmergeFrame = fiend.DigFrame + type_ext->FiendEmergeDelay;
    }

    ext->IsEffectActive = true;

    DEV_DEBUG_INFO("FiendSwarm: house={} sw={} cell=({},{}) creatures={}\n",
        super->House->Class->Name(), super->Class->Name(), int(cell.X), int(cell.Y), ext->FiendCount);

    return true;
}


/**
 *  Shakes the ground while the quake lasts, then starts the digging and lets
 *  the creatures out when their time has come.
 *
 *  @author: Aftermath
 */
void FiendSwarmSuperWeaponType::Update(SuperClass *super) const
{
    SuperClassExtension *ext = Extension::Fetch(super);
    const SuperWeaponTypeClassExtension *type_ext = Extension::Fetch(super->Class);
    if (ext == nullptr || type_ext == nullptr) {
        return;
    }

    /**
     *  The screen offset the game shakes with (as at an ion blast); it settles
     *  by itself when the quake is over.
     */
    if (Frame < ext->FiendQuakeEnd && type_ext->FiendQuakeStrength > 0 && (Frame & 1) == 0) {
        Map.ScreenX = Sim_Random_Pick(-type_ext->FiendQuakeStrength, type_ext->FiendQuakeStrength);
        Map.ScreenY = Sim_Random_Pick(1, type_ext->FiendQuakeStrength);
    }

    int index = 0;
    while (index < ext->FiendCount) {
        SuperClassExtension::FiendStruct &fiend = ext->Fiends[index];

        if (!fiend.IsDigging && Frame >= fiend.DigFrame) {
            fiend.IsDigging = 1;
            if (type_ext->FiendDigAnim != nullptr) {
                Coord coord = Map[Cell(fiend.X, fiend.Y)].Center_Coord();
                coord.Z = Map.Get_Height_GL(coord);
                AnimClass *anim = new AnimClass(type_ext->FiendDigAnim, coord);
                if (anim != nullptr) {
                    anim->OwnerHouse = HousesType(super->House->ID);
                }
            }
        }

        if (fiend.IsDigging && Frame >= fiend.EmergeFrame) {
            const SuperClassExtension::FiendStruct done = fiend;
            Remove_Fiend(ext, index);
            Emerge(super, type_ext, done);
            continue;
        }

        ++index;
    }

    ext->IsEffectActive = (ext->FiendCount > 0) || (Frame < ext->FiendQuakeEnd);
}


/**
 *  The AI sends its creatures next to the base of its enemy.
 *
 *  @author: Aftermath
 */
bool FiendSwarmSuperWeaponType::AI_Choose_Target(SuperClass *super, Cell &cell) const
{
    if (super == nullptr || super->House == nullptr || super->House->Enemy == HOUSE_NONE) {
        return false;
    }

    const HouseClass *enemy = Houses[super->House->Enemy];
    if (enemy == nullptr || enemy->IsDefeated || enemy->Center == COORD_NONE) {
        return false;
    }

    const Cell target = Map.Nearby_Location(enemy->Center.As_Cell(), SPEED_FOOT, -1, MZONE_NORMAL);
    if (target == CELL_NONE || !Can_Fire_At(super->Class, super->House, target, nullptr)) {
        return false;
    }

    cell = target;
    return true;
}


/**
 *  The radius of the range circle shown while targeting.
 *
 *  @author: Aftermath
 */
double FiendSwarmSuperWeaponType::Indicator_Range(const SuperWeaponTypeClass *type) const
{
    return Range_Of(type);
}
