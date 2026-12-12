/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  New super weapon type "VeinBloom": grows a field of Tiberian Sun
 *          veins around the target ring by ring, keeps it for a while and
 *          lets it wither from the outside in. No veinhole monster is
 *          involved; the veins attack with the game's own vein logic. The
 *          field starts at the target or comes by missile from a launcher.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "swtype_veinbloom.h"

#include "anim.h"
#include "animtype.h"
#include "bullet.h"
#include "bullettype.h"
#include "buildingtype.h"
#include "weapontype.h"
#include "building.h"
#include "cell.h"
#include "debughandler.h"
#include "extension.h"
#include "extension_globals.h"
#include "house.h"
#include "mouse.h"
#include "rules.h"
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
#include "veinholemonster.h"
#include "terraintype.h"
#include "overlaytype.h"
#include "voc.h"

#include <algorithm>
#include <climits>
#include <cmath>
#include <vector>
#include <cstdio>


/**
 *  OverlayData of the first fully grown ("solid") vein. Lower values are the
 *  thin pieces that join a field to its surroundings; solid veins attack.
 */
static constexpr unsigned char FIRST_SOLID_VEIN = 48;


/**
 *  CellClass::Place_Veins - puts a solid vein on the cell (if veins may grow
 *  there), joins the neighbours and sets the vein on whoever stands there.
 */
static void Place_Veins(CellClass *cell)
{
    reinterpret_cast<void (__thiscall *)(CellClass *)>(0x0045B760)(cell);
}


/**
 *  CellClass::Redraw_Veins - recomputes the vein piece from the neighbours:
 *  a solid vein becomes a thin piece, or vanishes without a solid neighbour
 *  (always on a ramp). The thin neighbours follow.
 */
static void Redraw_Veins(CellClass *cell)
{
    reinterpret_cast<void (__thiscall *)(CellClass *)>(0x0045B200)(cell);
}


/**
 *  The game's allocator (operator new of Tiberian Sun).
 */
extern void * __cdecl operator_new(unsigned int size);


/**
 *  VeinholeMonsterClass::Can_Monster_Go_Here - a flat 3x3 of clear ground,
 *  not at the lowest level, without ramps and away from other monsters.
 */
static bool Can_Monster_Go_Here(const Cell &cell)
{
    return reinterpret_cast<bool (__fastcall *)(const Cell *)>(0x00661C10)(&cell);
}


/**
 *  VeinholeMonsterClass::VeinholeMonsterClass(Cell const &) - sinks the 3x3
 *  into a pit (outside the scenario start), joins the monster list and
 *  unlimbos the monster.
 */
static VeinholeMonsterClass *Construct_Monster(const Cell &cell)
{
    void *memory = operator_new(0xA4);
    if (memory == nullptr) {
        return nullptr;
    }
    reinterpret_cast<void (__thiscall *)(void *, const Cell *)>(0x00660C00)(memory, &cell);
    return static_cast<VeinholeMonsterClass *>(memory);
}


/**
 *  VeinholeMonsterClass::Build_Growth_Queue - claims the veins connected to
 *  the monster and queues where it grows next.
 */
static void Build_Growth_Queue(VeinholeMonsterClass *monster)
{
    reinterpret_cast<void (__thiscall *)(VeinholeMonsterClass *)>(0x006626F0)(monster);
}


/**
 *  Plays the weapon's Report= at the coordinate.
 */
static void Play_Report(const WeaponTypeClass *weapon, const Coord &coord)
{
    if (weapon == nullptr || weapon->Sound.Count() <= 0) {
        return;
    }
    const VocType voc = weapon->Sound[Scen->RandomNumber(0, weapon->Sound.Count() - 1)];
    if (voc != VOC_NONE) {
        Static_Sound(voc, coord);
    }
}


static bool Is_Solid_Vein(const CellClass &cell)
{
    return cell.Overlay == OVERLAY_VEINS && cell.OverlayData >= FIRST_SOLID_VEIN;
}


/**
 *  The radius of the super weapon in cells.
 */
static double Range_Of(const SuperWeaponTypeClass *type)
{
    const SuperWeaponTypeClassExtension *type_ext = (type != nullptr) ? Extension::Fetch(type) : nullptr;
    return (type_ext != nullptr && type_ext->Range > 0.0) ? type_ext->Range : VeinBloomSuperWeaponType::DEFAULT_RANGE;
}


/**
 *  Does the super weapon of the house affect objects of the other house?
 */
static bool Affects_House(AnimVisibilityType affects, const HouseClass *house, const HouseClass *other)
{
    if (house == nullptr || other == nullptr) {
        return false;
    }

    const bool is_owner = (house == other);
    const bool is_ally = is_owner || house->Is_Ally(other);

    switch (affects) {
        case ANIM_VISIBILITY_OWNER:
            return is_owner;
        case ANIM_VISIBILITY_ALLIES:
            return is_ally;
        case ANIM_VISIBILITY_ENEMIES:
            return !is_ally;
        default:
            return true;
    }
}


/**
 *  Can the overlay be cleared away for a monster (Veins.MonsterPrepare=)?
 *  Tiberium, veins and weeds; never a wall or a veinhole.
 */
static bool Is_Removable_Overlay(OverlayType overlay)
{
    if (overlay == OVERLAY_NONE || overlay == OVERLAY_VEINHOLE || overlay == OVERLAY_VEINHOLEBORDER) {
        return false;
    }
    const OverlayTypeClass *type = OverlayTypes[overlay];
    if (type == nullptr || type->IsWall || type->IsVeinholeMonster) {
        return false;
    }
    return type->IsTiberium || type->IsVeins || type->Land == LAND_WEEDS;
}


/**
 *  Ground the pit may replace when Veins.MonsterPrepare= is set.
 */
static bool Is_Preparable_Land(LandType land)
{
    switch (land) {
        case LAND_CLEAR:
        case LAND_ROAD:
        case LAND_ROUGH:
        case LAND_TIBERIUM:
        case LAND_WEEDS:
            return true;
        default:
            return false;
    }
}


/**
 *  Why the last Spawn_Monster refused (for the log).
 */
static const char *SpawnRefusal = "";


/**
 *  Is another veinhole monster closer than 3 cells (the game's limit)?
 */
static bool Near_Other_Monster(const Cell &center)
{
    for (int index = 0; index < VeinholeMonsters.Count(); ++index) {
        const VeinholeMonsterClass *monster = VeinholeMonsters[index];
        if (monster != nullptr && std::abs(center.X - monster->MonsterCell.X) < 3 && std::abs(center.Y - monster->MonsterCell.Y) < 3) {
            return true;
        }
    }
    return false;
}


/**
 *  Deform_Cell (0x005F9C60) - raises (+1) or lowers (-1) the corners of the
 *  cell in the mask (1 = north, 2 = east, 4 = south, 8 = west corner) by one
 *  level and smooths the ground around it with ramps, as a crater does.
 *  Without "forced" nothing changes if cliffs, buildings, bridges,
 *  overlays or the map edge are in the way.
 */
static bool Deform_Cell(const Cell &cell, int direction, bool forced, int mask)
{
    return reinterpret_cast<bool (__fastcall *)(int, bool, Cell, int)>(0x005F9C60)(direction, forced, cell, mask);
}


/**
 *  Height in levels of the north corner of the cell (the corner it shares
 *  with its north, north-west and west neighbours).
 */
static int North_Corner_Height(const Cell &cell)
{
    /**
     *  Rise of the north corner per ramp type (RAMP_NONE .. RAMP_DOUBLE_*).
     */
    static const int north_corner[21] = { 0, 0, 0, 1, 1, 0, 0, 1, 0, 0, 1, 1, 1, 0, 1, 2, 1, 0, 1, 0, 1 };

    const CellClass &cellptr = Map[cell];
    const int ramp = int(cellptr.Ramp);
    return int(cellptr.Height) + ((ramp >= 0 && ramp < 21) ? north_corner[ramp] : 0);
}


/**
 *  Levels the 3x3 around the centre for a monster pit: all 16 corners to
 *  one height (at least level 1, so the pit fits), with ramps to the
 *  surroundings. A building in the 3x3 cannot move, so its ground height
 *  ("fixed_height", -1 = none) is the target then. Fails if cliffs, buildings, bridges or overlays are in the
 *  way; the corners levelled so far stay levelled then.
 */
static bool Level_Ground(const Cell &center, int fixed_height)
{
    int sum = 0;
    for (int y = -1; y <= 2; ++y) {
        for (int x = -1; x <= 2; ++x) {
            sum += North_Corner_Height(Cell(center.X + x, center.Y + y));
        }
    }
    const int target = std::max(1, (fixed_height >= 0) ? fixed_height : (sum + 8) / 16);

    for (int pass = 0; pass < 32; ++pass) {
        bool changed = false;
        for (int y = -1; y <= 2; ++y) {
            for (int x = -1; x <= 2; ++x) {
                const Cell cell(center.X + x, center.Y + y);
                const int corner = North_Corner_Height(cell);
                if (corner == target) {
                    continue;
                }
                if (!Deform_Cell(cell, (corner < target) ? 1 : -1, false, 1)) {
                    return false;
                }
                changed = true;
            }
        }
        if (!changed) {
            break;
        }
    }

    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            const CellClass &cellptr = Map[Cell(center.X + x, center.Y + y)];
            if (cellptr.Ramp != 0 || cellptr.Height != target) {
                return false;
            }
        }
    }
    return true;
}


/**
 *  Which rule of the game's monster check failed.
 */
static const char *Game_Refusal(const Cell &center)
{
    if (Near_Other_Monster(center)) {
        return "another veinhole monster is closer than 3 cells";
    }
    if (Map[center].Height < 1) {
        return "lowest height level";
    }
    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            const CellClass &cellptr = Map[Cell(center.X + x, center.Y + y)];
            if (cellptr.Land != LAND_CLEAR) {
                static char buffer[96];
                std::snprintf(buffer, sizeof(buffer), "ground is not clear (land type %d at %d,%d)", int(cellptr.Land), center.X + x, center.Y + y);
                return buffer;
            }
        }
    }
    return "refused by the game";
}


/**
 *  Lets a veinhole monster erupt at the cell, as the map loader places one:
 *  the game's checks, the pit, the monster, its overlays and a ring of veins
 *  it grows from. Vehicles and infantry of SW.AffectsHouse= in the 3x3 are
 *  destroyed; anything else there (buildings, trees, walls, objects that are
 *  spared) keeps the monster away. With Veins.MonsterPrepare= tiberium,
 *  veins and weeds in the 3x3 are cleared and road and rough ground are
 *  accepted (the pit replaces the ground there anyway), and the 3x3 is
 *  levelled (raised from the lowest level).
 *
 *  @return false if no monster can go there; nothing was changed then
 *          (except ground that was already levelled).
 */
static bool Spawn_Monster(const SuperClass *super, const SuperWeaponTypeClassExtension *type_ext, const Cell &center, bool *deferred = nullptr)
{
    if (deferred != nullptr) {
        *deferred = false;
    }

    for (int y = -2; y <= 2; ++y) {
        for (int x = -2; x <= 2; ++x) {
            if (!Map.In_Radar(Cell(center.X + x, center.Y + y))) {
                SpawnRefusal = "outside the map"; return false;
            }
        }
    }

    const bool prepare = type_ext->VeinMonsterPrepare;
    const int height = Map[center].Height;

    if (Near_Other_Monster(center)) {
        SpawnRefusal = "another veinhole monster is closer than 3 cells"; return false;
    }

    std::vector<TechnoClass *> victims;
    int building_height = -1;

    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            CellClass &cellptr = Map[Cell(center.X + x, center.Y + y)];
            if (!prepare && (cellptr.Ramp != 0 || cellptr.Height != height)) {
                SpawnRefusal = "slope or uneven ground"; return false;
            }
            if (cellptr.Cell_Terrain() != nullptr) {
                SpawnRefusal = "tree or other terrain object"; return false;
            }
            if (cellptr.Cell_Building() != nullptr) {
                if (!type_ext->VeinMonsterBuildings) {
                    SpawnRefusal = "building (Veins.MonsterBuildings=no)"; return false;
                }
                building_height = int(cellptr.Height);
            }
            if (cellptr.Overlay != OVERLAY_NONE && !(prepare && Is_Removable_Overlay(cellptr.Overlay))) {
                SpawnRefusal = "overlay (wall, tiberium, veins, ...)"; return false;
            }
            for (ObjectClass *object = cellptr.Cell_Occupier(); object != nullptr; object = object->Next) {
                if (!object->Is_Techno()) {
                    SpawnRefusal = "non-unit object"; return false;
                }
                TechnoClass *techno = static_cast<TechnoClass *>(object);
                if (techno->Strength <= 0) {
                    continue;
                }
                if (!Affects_House(type_ext->AffectsHouse, super->House, techno->House)) {
                    SpawnRefusal = (techno->What_Am_I() == RTTI_BUILDING) ? "spared building" : "spared unit"; return false;
                }
                if (std::find(victims.begin(), victims.end(), techno) == victims.end()) {
                    victims.push_back(techno);
                }
            }
        }
    }

    /**
     *  Prepared ground: clear the overlays, level the 3x3 and take the
     *  ground as clear for the game's check (the pit lays new ground).
     *  The overlays come back if it fails; levelled ground stays levelled.
     */
    struct SavedCell {
        OverlayType Overlay;
        unsigned char OverlayData;
    } saved[3][3];

    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            CellClass &cellptr = Map[Cell(center.X + x, center.Y + y)];
            saved[y + 1][x + 1] = { cellptr.Overlay, cellptr.OverlayData };
        }
    }

    const char *refusal = nullptr;

    if (prepare) {
        for (int y = -1; y <= 1 && refusal == nullptr; ++y) {
            for (int x = -1; x <= 1; ++x) {
                CellClass &cellptr = Map[Cell(center.X + x, center.Y + y)];
                if (cellptr.Overlay != OVERLAY_NONE) {
                    cellptr.Overlay = OVERLAY_NONE;
                    cellptr.OverlayData = 0;
                    cellptr.Recalc_Attributes();
                }
                if (!Is_Preparable_Land(cellptr.Land)) {
                    refusal = "ground cannot be prepared (water, rock, beach, ice, rails, tunnel)";
                    break;
                }
            }
        }

        if (refusal == nullptr && !Level_Ground(center, building_height)) {
            refusal = "ground cannot be levelled (cliff, building, bridge or overlay nearby)";

            /**
             *  The buildings on the area pin the ground (e.g. at the lowest
             *  level, where the area must be raised). They are doomed
             *  anyway: destroy them now and try again once they are gone.
             */
            if (deferred != nullptr && building_height >= 0) {
                *deferred = true;
                refusal = "waiting for the destroyed buildings to leave the area";
            }
        }

        if (refusal == nullptr) {
            for (int y = -1; y <= 1; ++y) {
                for (int x = -1; x <= 1; ++x) {
                    Map[Cell(center.X + x, center.Y + y)].Land = LAND_CLEAR;
                }
            }
        }
    }

    /**
     *  Pavement, water, rock, slopes, the lowest level and the surroundings
     *  of another monster are refused here.
     */
    if (refusal == nullptr && !Can_Monster_Go_Here(center)) {
        refusal = Game_Refusal(center);
    }

    if (refusal != nullptr) {
        if (prepare) {
            for (int y = -1; y <= 1; ++y) {
                for (int x = -1; x <= 1; ++x) {
                    CellClass &cellptr = Map[Cell(center.X + x, center.Y + y)];
                    const SavedCell &old = saved[y + 1][x + 1];
                    cellptr.Overlay = old.Overlay;
                    cellptr.OverlayData = old.OverlayData;
                    cellptr.Recalc_Attributes();
                }
            }
        }
        SpawnRefusal = refusal;

        if (deferred != nullptr && *deferred) {
            for (TechnoClass *techno : victims) {
                if (techno->What_Am_I() == RTTI_BUILDING && techno->IsActive && techno->Strength > 0) {
                    int damage = techno->Strength;
                    techno->Take_Damage(damage, 0, Rule->C4Warhead, nullptr, true);
                }
            }
        }
        return false;
    }

    /**
     *  The victims die only after the monster stands: their explosions may
     *  deform the ground (Deform= of the warhead), and the constructor would
     *  then refuse the cell and leave a half-built monster that crashes the
     *  growth queue.
     */
    /**
     *  The pit lowers the ground under the victims. As the game's own terrain
     *  deformation does, they are lifted off their cells first and put down
     *  again on the new ground: an aircraft left standing above the pit
     *  counts as flying, leaves its cell without being taken off the cell's
     *  object list and is added a second time when it lands - the list then
     *  loops forever and the game hangs.
     */
    std::vector<TechnoClass *> lifted;
    for (TechnoClass *techno : victims) {
        if (techno->What_Am_I() != RTTI_BUILDING && techno->IsActive && techno->Mark(MARK_UP)) {
            lifted.push_back(techno);
        }
    }

    VeinholeMonsterClass *monster = Construct_Monster(center);

    for (TechnoClass *techno : lifted) {
        techno->Mark(MARK_DOWN);
        techno->HeightAGL = 0;
    }

    if (monster == nullptr) {
        SpawnRefusal = "construction failed"; return false;
    }
    bool listed = false;
    for (int index = 0; index < VeinholeMonsters.Count(); ++index) {
        if (VeinholeMonsters[index] == monster) {
            listed = true;
            break;
        }
    }
    if (!listed) {

        /**
         *  Refused by the constructor; the half-built object cannot be
         *  deleted safely and is left alone.
         */
        SpawnRefusal = "refused by the monster constructor"; return false;
    }

    /**
     *  As the map loader: the monster in the centre, its border around it.
     */
    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            CellClass &cellptr = Map[Cell(center.X + x, center.Y + y)];
            cellptr.Overlay = (x == 0 && y == 0) ? OVERLAY_VEINHOLE : OVERLAY_VEINHOLEBORDER;
            cellptr.OverlayData = 0;
        }
    }

    /**
     *  The eruption destroys whoever stands on it, buildings included
     *  (Veins.MonsterBuildings=). The veinhole overlays keep their
     *  explosions from deforming the pit.
     */
    for (TechnoClass *techno : victims) {
        if (techno->IsActive && techno->Strength > 0) {
            int damage = techno->Strength;
            techno->Take_Damage(damage, 0, Rule->C4Warhead, nullptr, true);
        }
    }

    /**
     *  As the map generator: a ring of veins to grow from.
     */
    for (int y = -2; y <= 2; ++y) {
        for (int x = -2; x <= 2; ++x) {
            CellClass &cellptr = Map[Cell(center.X + x, center.Y + y)];
            if (std::abs(x) == 2 || std::abs(y) == 2) {
                Place_Veins(&cellptr);
            }
        }
    }

    /**
     *  The pit changed the ground: land, lighting, paths and the radar.
     */
    const int refresh = prepare ? 6 : 2;
    for (int y = -refresh; y <= refresh; ++y) {
        for (int x = -refresh; x <= refresh; ++x) {
            const Cell cell(center.X + x, center.Y + y);
            if (!Map.In_Radar(cell)) {
                continue;
            }
            CellClass &cellptr = Map[cell];
            cellptr.Recalc_Attributes();
            cellptr.Init_Drawer();
            Map.Update_Cell_Zone(cell);
            Map.Update_Cell_Subzones(cell);
            Map.Radar_Background(cell);
        }
    }

    Build_Growth_Queue(monster);

    Map.Flag_To_Redraw(GS_REDRAW_ALL);

    return true;
}


/**
 *  Does a building still stand on the 3x3 around the cell?
 */
static bool Has_Building(const Cell &center)
{
    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            if (Map[Cell(center.X + x, center.Y + y)].Cell_Building() != nullptr) {
                return true;
            }
        }
    }
    return false;
}


/**
 *  How long a monster waits for destroyed buildings to leave its area.
 */
static constexpr long MONSTER_WAIT_FRAMES = 450;


/**
 *  The monster of the field has appeared: its lifetime starts.
 */
static void Monster_Appeared(const SuperWeaponTypeClassExtension *type_ext, SuperClassExtension::VeinFieldStruct &field)
{
    field.IsMonster = true;
    field.IsMonsterPending = false;
    field.MonsterEnd = (type_ext->VeinMonsterDuration > 0) ? Frame + type_ext->VeinMonsterDuration : 0;
}


/**
 *  The veinhole monster at the cell dies (its veins then wither).
 */
static void Kill_Monster(const Cell &cell)
{
    VeinholeMonsterClass *monster = VeinholeMonsterClass::Fetch_At(cell);
    if (monster != nullptr && monster->Strength > 0) {
        int damage = monster->Strength;
        const ResultType result = monster->Take_Damage(damage, 0, Rule->C4Warhead, nullptr, true);
        DEBUG_INFO("VeinBloom: veinhole monster at {},{} killed (result {}, strength {}).\n", cell.X, cell.Y, int(result), monster->Strength);
    }
}


/**
 *  Is the monster of the field still alive?
 */
static bool Is_Monster_Alive(const Cell &cell)
{
    VeinholeMonsterClass *monster = VeinholeMonsterClass::Fetch_At(cell);
    return monster != nullptr && monster->Strength > 0;
}


/**
 *  The index of the cell in the vein cells of the super weapon, or -1.
 */
static int Find_Vein_Cell(const SuperClassExtension *ext, const Cell &cell)
{
    for (int index = 0; index < ext->VeinCellCount; ++index) {
        const SuperClassExtension::VeinCellStruct &entry = ext->VeinCells[index];
        if (entry.X == cell.X && entry.Y == cell.Y) {
            return index;
        }
    }
    return -1;
}


/**
 *  The VeinBloom super weapon whose field the cell belongs to, or nullptr.
 */
static SuperClassExtension *Find_Vein_Owner(const Cell &cell)
{
    for (int index = 0; index < SuperExtensions.Count(); ++index) {
        SuperClassExtension *ext = SuperExtensions[index];
        if (ext != nullptr && ext->VeinCellCount > 0 && Find_Vein_Cell(ext, cell) != -1) {
            return ext;
        }
    }
    return nullptr;
}


static void Add_Vein_Cell(SuperClassExtension *ext, const Cell &cell, int ring, short field)
{
    if (ext->VeinCellCount >= ext->VeinCells.Length()) {
        ext->VeinCells.Resize(std::max(64, ext->VeinCells.Length() * 2));
    }

    SuperClassExtension::VeinCellStruct &entry = ext->VeinCells[ext->VeinCellCount++];
    entry.X = cell.X;
    entry.Y = cell.Y;
    entry.Ring = short(ring);
    entry.Field = field;
}


/**
 *  Grows the veins of the field's current ring.
 */
static void Grow_Ring(SuperClass *super, SuperClassExtension *ext, const SuperWeaponTypeClassExtension *type_ext, const SuperClassExtension::VeinFieldStruct &field)
{
    static const Cell adjacent_offset[4] = { Cell(0, -1), Cell(1, 0), Cell(0, 1), Cell(-1, 0) };

    const double range = Range_Of(super->Class);
    const int bound = int(std::ceil(range));
    const Cell center(field.X, field.Y);

    for (int y = -bound; y <= bound; ++y) {
        for (int x = -bound; x <= bound; ++x) {

            const double distance = std::sqrt(double(x * x + y * y));
            if (distance > range || int(distance + 0.5) != field.Ring) {
                continue;
            }

            const Cell cell(center.X + x, center.Y + y);
            if (!Map.In_Radar(cell)) {
                continue;
            }

            CellClass &cellptr = Map[cell];

            /**
             *  Solid veins already there (map, veinhole monster or another
             *  field) stay theirs.
             */
            if (Is_Solid_Vein(cellptr)) {
                continue;
            }

            if (!type_ext->VeinOnBuildings && cellptr.Cell_Building() != nullptr) {
                continue;
            }

            /**
             *  Placing a vein next to a ramp puts a ramp vein there too.
             */
            bool was_solid[4];
            for (int dir = 0; dir < 4; ++dir) {
                was_solid[dir] = Is_Solid_Vein(Map[cell + adjacent_offset[dir]]);
            }

            Place_Veins(&cellptr);

            if (!Is_Solid_Vein(cellptr)) {
                continue;
            }

            Add_Vein_Cell(ext, cell, field.Ring, field.ID);

            for (int dir = 0; dir < 4; ++dir) {
                const Cell adjacent = cell + adjacent_offset[dir];
                CellClass &adjptr = Map[adjacent];
                if (!was_solid[dir] && adjptr.Ramp != 0 && Is_Solid_Vein(adjptr) && Find_Vein_Owner(adjacent) == nullptr) {
                    Add_Vein_Cell(ext, adjacent, field.Ring, field.ID);
                }
            }
        }
    }
}


/**
 *  Withers the veins of the field's current ring and forgets them.
 */
static void Wither_Ring(SuperClassExtension *ext, const SuperClassExtension::VeinFieldStruct &field, bool all)
{
    int keep = 0;
    for (int index = 0; index < ext->VeinCellCount; ++index) {
        const SuperClassExtension::VeinCellStruct entry = ext->VeinCells[index];

        if (entry.Field != field.ID || (!all && entry.Ring != field.Ring)) {
            ext->VeinCells[keep++] = entry;
            continue;
        }

        /**
         *  A weed eater may have harvested it already.
         */
        CellClass &cellptr = Map[Cell(entry.X, entry.Y)];
        if (Is_Solid_Vein(cellptr)) {
            Redraw_Veins(&cellptr);
        }
    }
    ext->VeinCellCount = keep;
}


static AnimClass *Field_Anim(const AnimTypeClass *type, const Coord &coord, const HouseClass *house)
{
    if (type == nullptr) {
        return nullptr;
    }
    AnimClass *anim = new AnimClass(type, coord);
    if (anim != nullptr && house != nullptr) {
        anim->OwnerHouse = HousesType(house->ID);
    }
    return anim;
}


/**
 *  The core animation of the field, or nullptr.
 */
static AnimClass *Find_Core_Anim(const SuperClass *super, const SuperWeaponTypeClassExtension *type_ext, const Cell &center)
{
    if (type_ext->VeinCoreAnim == nullptr) {
        return nullptr;
    }

    for (int index = 0; index < Anims.Count(); ++index) {
        AnimClass *anim = Anims[index];
        if (anim == nullptr || anim->IsToDelete || anim->Class != type_ext->VeinCoreAnim) {
            continue;
        }
        if (anim->OwnerHouse != HousesType(super->House->ID)) {
            continue;
        }
        if (anim->Center_Coord().As_Cell() == center) {
            return anim;
        }
    }
    return nullptr;
}


/**
 *  The building of the house that grants the super weapon (the launcher of
 *  its missile), or nullptr.
 */
static BuildingClass *Find_Launcher(const SuperClass *super)
{
    const SuperWeaponType type = super->Class->HeapID;

    for (int index = 0; index < Buildings.Count(); ++index) {
        BuildingClass *building = Buildings[index];
        if (building == nullptr || building->House != super->House || building->IsInLimbo || !building->IsActive || building->Strength <= 0) {
            continue;
        }
        if (building->Class->SuperWeapon == type || building->Class->SuperWeapon2 == type) {
            return building;
        }
    }
    return nullptr;
}


/**
 *  Fires the missile of the field from the launcher at the field's target.
 *
 *  The missile flies a ballistic arc (projectile without ROT=, e.g.
 *  Arcing=yes) that is computed here so that it lands exactly on the
 *  target: up at Veins.LaunchAngle= and down onto the field. The game's
 *  homing flight (ROT=) steers its own way and is not used.
 */
static BulletClass *Launch_Missile(SuperClass *super, const SuperWeaponTypeClassExtension *type_ext, BuildingClass *launcher, const Cell &target)
{
    const WeaponTypeClass *weapon = super->Class->Weapon;
    if (weapon == nullptr || weapon->Bullet == nullptr) {
        return nullptr;
    }

    if (weapon->Bullet->ROT > 0 || !weapon->Bullet->IsArcing) {
        DEBUG_WARNING("VeinBloom: Projectile \"{}\" of \"{}\" is not ballistic; it needs Arcing=yes and no ROT=.\n", weapon->Bullet->Name(), super->Class->Name());
    }

    BulletClass *bullet = BulletClass::Create_Bullet(
        const_cast<BulletTypeClass *>(weapon->Bullet),
        &Map[target],
        launcher,
        weapon->Attack,
        const_cast<WarheadTypeClass *>(weapon->WarheadPtr),
        int(weapon->MaxSpeed),
        weapon->ProjectileRange,
        true);

    if (bullet == nullptr) {
        return nullptr;
    }

    bullet->Limbo();

    /**
     *  As the silo: 5/8 of a cell north of the centre.
     */
    Coord launch = launcher->Center_Coord();
    launch.Y -= 5 * CELL_LEPTON_H / 8;

    const Coord impact = Map[target].Center_Coord();
    const double dx = double(impact.X - launch.X);
    const double dy = double(impact.Y - launch.Y);
    const double dh = double(impact.Z - launch.Z);
    const double distance = std::sqrt(dx * dx + dy * dy);
    const double gravity = (Rule->Gravity > 0) ? double(Rule->Gravity) : 3.0;
    const double angle = double(type_ext->VeinLaunchAngle) * 3.14159265358979 / 180.0;

    /**
     *  Flight time from the launch angle, then the exact start velocity for
     *  the game's flight step (velocity.Z -= gravity, position += velocity):
     *  after "frames" steps the missile is at the target.
     */
    const double climb = std::max(distance * std::tan(angle) - dh, double(CELL_LEPTON_W));
    const int frames = std::max(8, int(std::sqrt(2.0 * climb / gravity) + 0.5));

    TVelocity3D velocity;
    velocity.field_88 = dx / frames;
    velocity.field_90 = dy / frames;
    velocity.field_98 = (dh + gravity * frames * (frames + 1) / 2.0) / frames;

    {
        char vb_log[512];
        std::snprintf(vb_log, sizeof(vb_log), "VeinBloom: Launch \"%s\" (ROT=%d, Arcing=%d) from %d,%d,%d to %d,%d,%d: distance %d, %d frames, gravity %d, velocity %.1f,%.1f,%.1f.\n",
        weapon->Bullet->Name(), int(weapon->Bullet->ROT), int(weapon->Bullet->IsArcing),
        launch.X, launch.Y, launch.Z, impact.X, impact.Y, impact.Z,
        int(distance), frames, int(gravity), velocity.field_88, velocity.field_90, velocity.field_98);
        DEBUG_INFO("{}", vb_log);
    }

    if (!bullet->Unlimbo(launch, velocity)) {
        delete bullet;
        return nullptr;
    }

    Play_Report(weapon, launch);

    return bullet;
}


/**
 *  The field starts to grow at the cell.
 */
static void Start_Growth(SuperClass *super, const SuperWeaponTypeClassExtension *type_ext, SuperClassExtension::VeinFieldStruct &field, const Cell &cell)
{
    field.X = cell.X;
    field.Y = cell.Y;
    field.Phase = SuperClassExtension::VEIN_PHASE_GROW;
    field.Ring = 0;
    field.NextFrame = Frame;
    field.Bullet = nullptr;

    field.IsMonster = false;
    field.IsMonsterPending = false;
    field.MonsterEnd = 0;

    const Coord center = Map[cell].Center_Coord();
    Field_Anim(type_ext->VeinImpactAnim, center, super->House);

    if (type_ext->VeinMonster) {
        bool deferred = false;
        if (Spawn_Monster(super, type_ext, cell, &deferred)) {
            Monster_Appeared(type_ext, field);
            if (!type_ext->VeinField) {
                field.Phase = SuperClassExtension::VEIN_PHASE_MONSTER;
                field.NextFrame = LONG_MAX;
            }
        } else if (deferred) {

            /**
             *  The field grows meanwhile; the monster follows when the
             *  buildings are gone.
             */
            field.IsMonsterPending = true;
            field.MonsterEnd = Frame + MONSTER_WAIT_FRAMES;
            DEBUG_INFO("VeinBloom: \"{}\" - veinhole monster at {},{} waits for the destroyed buildings.\n", super->Class->Name(), cell.X, cell.Y);
        } else {
            DEBUG_INFO("VeinBloom: \"{}\" - no veinhole monster can go to {},{} (height {}): {}; only the vein field grows.\n", super->Class->Name(), cell.X, cell.Y, int(Map[cell].Height), SpawnRefusal);
        }
    }

    Field_Anim(type_ext->VeinCoreAnim, center, super->House);
}


/**
 *  The target must be a cell on the visible part of the map.
 *
 *  @author: Aftermath
 */
bool VeinBloomSuperWeaponType::Can_Fire_At(const SuperWeaponTypeClass *type, const HouseClass *house, const Cell &cell, const ObjectClass *object) const
{
    return house != nullptr && cell != CELL_NONE && Map.In_Radar(cell);
}


/**
 *  Starts a new vein field at the target cell.
 *
 *  @author: Aftermath
 */
bool VeinBloomSuperWeaponType::Activate(SuperClass *super, const Cell &cell, bool player) const
{
    if (super == nullptr || super->House == nullptr || cell == CELL_NONE) {
        return false;
    }

    SuperClassExtension *ext = Extension::Fetch(super);
    const SuperWeaponTypeClassExtension *type_ext = Extension::Fetch(super->Class);
    if (ext == nullptr || type_ext == nullptr) {
        return false;
    }

    if (ext->VeinFieldCount >= ext->VeinFields.Length()) {
        ext->VeinFields.Resize(std::max(4, ext->VeinFields.Length() * 2));
    }

    SuperClassExtension::VeinFieldStruct &field = ext->VeinFields[ext->VeinFieldCount++];
    field.X = cell.X;
    field.Y = cell.Y;
    field.ID = ext->VeinNextFieldID++;
    field.Pad = 0;
    field.IsMonster = false;
    field.IsMonsterPending = false;
    field.MonsterEnd = 0;
    field.Pad2[0] = field.Pad2[1] = 0;
    field.Ring = 0;
    field.MaxRing = int(Range_Of(super->Class) + 0.5);
    field.NextFrame = Frame;
    field.Bullet = nullptr;

    ext->IsEffectActive = true;

    /**
     *  With WeaponType= the field comes by missile from the launcher;
     *  without a launcher (or weapon) it starts at the target.
     */
    BuildingClass *launcher = (super->Class->Weapon != nullptr) ? Find_Launcher(super) : nullptr;
    if (launcher != nullptr) {
        field.Phase = SuperClassExtension::VEIN_PHASE_LAUNCH;
        field.NextFrame = Frame + type_ext->VeinLaunchDelay;
        Field_Anim(type_ext->VeinLaunchAnim, launcher->Center_Coord(), super->House);
    } else {
        Start_Growth(super, type_ext, field, cell);
    }

    /**
     *  The first ring (or the launch) right away.
     */
    Update(super);

    return true;
}


/**
 *  Grows, keeps and withers the fields of the super weapon.
 *
 *  @author: Aftermath
 */
void VeinBloomSuperWeaponType::Update(SuperClass *super) const
{
    SuperClassExtension *ext = Extension::Fetch(super);
    const SuperWeaponTypeClassExtension *type_ext = Extension::Fetch(super->Class);
    if (ext == nullptr || type_ext == nullptr) {
        return;
    }

    int index = 0;
    while (index < ext->VeinFieldCount) {
        SuperClassExtension::VeinFieldStruct &field = ext->VeinFields[index];
        bool done = false;
        bool grown = false;

        if (field.Phase == SuperClassExtension::VEIN_PHASE_FLIGHT) {

            /**
             *  The missile is gone without exploding: no field.
             */
            if (field.Bullet == nullptr || !Bullets.Is_Present(field.Bullet)) {
                done = true;
            }

        } else {

            /**
             *  A pending monster erupts once the destroyed buildings are gone.
             */
            if (field.IsMonsterPending) {
                const Cell center(field.X, field.Y);
                if (!Has_Building(center)) {
                    if (Spawn_Monster(super, type_ext, center)) {
                        Monster_Appeared(type_ext, field);
                    } else {
                        field.IsMonsterPending = false;
                        field.MonsterEnd = 0;
                        DEBUG_INFO("VeinBloom: \"{}\" - no veinhole monster can go to {},{} (height {}): {}.\n", super->Class->Name(), center.X, center.Y, int(Map[center].Height), SpawnRefusal);
                    }
                } else if (Frame >= field.MonsterEnd) {
                    field.IsMonsterPending = false;
                    field.MonsterEnd = 0;
                    DEBUG_INFO("VeinBloom: \"{}\" - gave up waiting for the buildings at {},{}.\n", super->Class->Name(), center.X, center.Y);
                }
            }

            /**
             *  Veins.MonsterDuration= counts from the eruption, whatever the
             *  field does meanwhile.
             */
            if (field.IsMonster && field.MonsterEnd > 0 && Frame >= field.MonsterEnd) {
                Kill_Monster(Cell(field.X, field.Y));
                field.IsMonster = false;
            }

            /**
             *  A monster destroyed by others is no longer waited for.
             */
            if (field.IsMonster && !Is_Monster_Alive(Cell(field.X, field.Y))) {
                field.IsMonster = false;
            }
            if (field.Phase == SuperClassExtension::VEIN_PHASE_MONSTER && !field.IsMonster && !field.IsMonsterPending) {
                done = true;
                grown = true;
            }

            /**
             *  A delay of 0 handles several rings in one frame.
             */
            while (!done && field.Phase != SuperClassExtension::VEIN_PHASE_FLIGHT && Frame >= field.NextFrame) {
                switch (field.Phase) {

                    case SuperClassExtension::VEIN_PHASE_LAUNCH:
                    {
                        /**
                         *  The launcher may be lost during the launch delay.
                         */
                        BuildingClass *launcher = Find_Launcher(super);
                        BulletClass *bullet = (launcher != nullptr) ? Launch_Missile(super, type_ext, launcher, Cell(field.X, field.Y)) : nullptr;
                        if (bullet == nullptr) {
                            done = true;
                        } else {
                            field.Phase = SuperClassExtension::VEIN_PHASE_FLIGHT;
                            field.Bullet = bullet;
                        }
                        break;
                    }

                    case SuperClassExtension::VEIN_PHASE_GROW:
                        Grow_Ring(super, ext, type_ext, field);
                        ++field.Ring;
                        if (field.Ring > field.MaxRing) {
                            field.Phase = SuperClassExtension::VEIN_PHASE_HOLD;
                            field.NextFrame = Frame + type_ext->VeinDuration;
                        } else {
                            field.NextFrame = Frame + type_ext->VeinGrowDelay;
                        }
                        break;

                    case SuperClassExtension::VEIN_PHASE_HOLD:
                        field.Phase = SuperClassExtension::VEIN_PHASE_SHRINK;
                        field.Ring = field.MaxRing;
                        field.NextFrame = Frame;
                        break;

                    case SuperClassExtension::VEIN_PHASE_MONSTER:
                        field.NextFrame = LONG_MAX;
                        break;

                    default:
                        Wither_Ring(ext, field, false);
                        --field.Ring;
                        if (field.Ring < 0 && (field.IsMonster || field.IsMonsterPending)) {

                            /**
                             *  The monster outlives the field.
                             */
                            field.Phase = SuperClassExtension::VEIN_PHASE_MONSTER;
                            field.NextFrame = LONG_MAX;
                        } else if (field.Ring < 0) {
                            done = true;
                            grown = true;
                        } else {
                            field.NextFrame = Frame + type_ext->VeinShrinkDelay;
                        }
                        break;
                }
            }

            /**
             *  The core stays while the field is there; restart it if its
             *  animation ended.
             */
            const bool has_core = (field.Phase <= SuperClassExtension::VEIN_PHASE_SHRINK || field.Phase == SuperClassExtension::VEIN_PHASE_MONSTER);
            if (!done && has_core && type_ext->VeinCoreAnim != nullptr) {
                const Cell center(field.X, field.Y);
                if (Find_Core_Anim(super, type_ext, center) == nullptr) {
                    Field_Anim(type_ext->VeinCoreAnim, Map[center].Center_Coord(), super->House);
                }
            }
        }

        if (!done) {
            ++index;
            continue;
        }

        if (grown) {
            const Cell center(field.X, field.Y);
            AnimClass *core = Find_Core_Anim(super, type_ext, center);
            if (core != nullptr) {
                core->Delete_Me();
            }
            Field_Anim(type_ext->VeinCoreEndAnim, Map[center].Center_Coord(), super->House);
        }

        Wither_Ring(ext, field, true);

        for (int next = index + 1; next < ext->VeinFieldCount; ++next) {
            ext->VeinFields[next - 1] = ext->VeinFields[next];
        }
        --ext->VeinFieldCount;
    }

    ext->IsEffectActive = (ext->VeinFieldCount > 0);
}


/**
 *  The AI fires like at the multi missile and chemical missile: at the
 *  building of its enemy with the highest threat (cloaked buildings are
 *  rated at random).
 *
 *  @author: Aftermath
 */
bool VeinBloomSuperWeaponType::AI_Choose_Target(SuperClass *super, Cell &cell) const
{
    if (super == nullptr || super->House == nullptr || super->House->Enemy == HOUSE_NONE) {
        return false;
    }

    HouseClass *house = super->House;
    HouseClass *enemy = Houses[house->Enemy];

    BuildingClass *best_building = nullptr;
    int best = -1;

    for (int index = Buildings.Count() - 1; index >= 0; --index) {
        BuildingClass *building = Buildings[index];
        if (building == nullptr || building->House != enemy || building->IsInLimbo || !building->IsActive) {
            continue;
        }

        Cell center = building->Center_Coord().As_Cell();
        int value = Map.Cell_Threat(center, house);
        if (building->TranslucencyLevel == 15) {
            value = Scen->RandomNumber(0, 100);
        }

        if (value > best) {
            best = value;
            best_building = building;
        }
    }

    if (best_building == nullptr) {
        return false;
    }

    cell = best_building->Center_Coord().As_Cell();
    return true;
}


/**
 *  The radius of the range circle shown while targeting.
 *
 *  @author: Aftermath
 */
double VeinBloomSuperWeaponType::Indicator_Range(const SuperWeaponTypeClass *type) const
{
    return Range_Of(type);
}


/**
 *  The vein attack (AnimClass::Vein_Attack_AI, 0x004166C0) with the values of
 *  the field the cell belongs to.
 *
 *  @author: Aftermath
 */
bool VeinBloomSuperWeaponType::Vein_Attack_AI(AnimClass *anim)
{
    const Cell cell = anim->Get_Coord().As_Cell();

    SuperClassExtension *ext = Find_Vein_Owner(cell);
    if (ext == nullptr) {
        return false;
    }

    SuperClass *super = ext->This();
    const SuperWeaponTypeClassExtension *type_ext = (super != nullptr) ? Extension::Fetch(super->Class) : nullptr;
    if (type_ext == nullptr) {
        return false;
    }

    CellClass &cellptr = Map[cell];
    ObjectClass *occupier = cellptr.Cell_Occupier();

    if (occupier == nullptr || occupier->HeightAGL > 0 || !Is_Solid_Vein(cellptr) || cellptr.Ramp != 0) {
        anim->IsToDelete = true;
    }

    if ((Frame & 1) != 0) {
        return true;
    }

    const int damage = (type_ext->VeinDamage >= 0) ? type_ext->VeinDamage : Rule->VeinDamage;
    const WarheadTypeClass *warhead = (type_ext->VeinWarhead != nullptr) ? type_ext->VeinWarhead : Rule->VeinholeWarhead;
    if (damage <= 0 || warhead == nullptr) {
        return true;
    }

    while (occupier != nullptr) {
        ObjectClass *next = occupier->Next;

        if (occupier->Is_Techno()) {
            TechnoClass *techno = static_cast<TechnoClass *>(occupier);
            if (!techno->TClass->IsImmuneToVeins
                && !techno->Has_Ability(ABILITY_VEIN_PROOF)
                && techno->Strength > 0
                && techno->IsActive
                && techno->HeightAGL <= 5
                && Affects_House(type_ext->AffectsHouse, super->House, techno->House)) {

                int amount = damage;
                techno->Take_Damage(amount, 0, warhead, nullptr);
            }
        }

        occupier = next;
    }

    return true;
}


/**
 *  A missile of a VeinBloom field exploded: the field starts there.
 *
 *  @author: Aftermath
 */
void VeinBloomSuperWeaponType::Bullet_Exploded(BulletClass *bullet)
{
    if (bullet == nullptr) {
        return;
    }

    for (int index = 0; index < SuperExtensions.Count(); ++index) {
        SuperClassExtension *ext = SuperExtensions[index];
        if (ext == nullptr || ext->VeinFieldCount <= 0) {
            continue;
        }

        for (int field_index = 0; field_index < ext->VeinFieldCount; ++field_index) {
            SuperClassExtension::VeinFieldStruct &field = ext->VeinFields[field_index];
            if (field.Phase != SuperClassExtension::VEIN_PHASE_FLIGHT || field.Bullet != bullet) {
                continue;
            }

            SuperClass *super = ext->This();
            const SuperWeaponTypeClassExtension *type_ext = (super != nullptr) ? Extension::Fetch(super->Class) : nullptr;
            if (type_ext == nullptr) {
                field.Bullet = nullptr;
                return;
            }

            const Coord where = bullet->Get_Coord();
            {
        char vb_log[512];
        std::snprintf(vb_log, sizeof(vb_log), "VeinBloom: Missile exploded at %d,%d,%d (target cell %d,%d).\n", where.X, where.Y, where.Z, field.X, field.Y);
        DEBUG_INFO("{}", vb_log);
    }

            Cell cell = where.As_Cell();
            if (!Map.In_Radar(cell)) {
                cell = Cell(field.X, field.Y);
            }

            Start_Growth(super, type_ext, field, cell);
            return;
        }
    }
}
