/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  New super weapon type "VeinBloom": grows a field of Tiberian Sun
 *          veins around the target ring by ring, keeps it for a while and
 *          lets it wither from the outside in. No veinhole monster is
 *          involved; the veins attack with the game's own vein logic.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "swtype_veinbloom.h"

#include "anim.h"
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

#include <algorithm>
#include <cmath>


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
    if (ext == nullptr) {
        return false;
    }

    if (ext->VeinFieldCount >= ext->VeinFields.Length()) {
        ext->VeinFields.Resize(std::max(4, ext->VeinFields.Length() * 2));
    }

    SuperClassExtension::VeinFieldStruct &field = ext->VeinFields[ext->VeinFieldCount++];
    field.X = cell.X;
    field.Y = cell.Y;
    field.ID = ext->VeinNextFieldID++;
    field.Phase = SuperClassExtension::VEIN_PHASE_GROW;
    field.Pad = 0;
    field.Ring = 0;
    field.MaxRing = int(Range_Of(super->Class) + 0.5);
    field.NextFrame = Frame;

    ext->IsEffectActive = true;

    /**
     *  The first ring right away.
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

        /**
         *  A delay of 0 handles several rings in one frame.
         */
        while (!done && Frame >= field.NextFrame) {
            switch (field.Phase) {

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

                default:
                    Wither_Ring(ext, field, false);
                    --field.Ring;
                    if (field.Ring < 0) {
                        done = true;
                    } else {
                        field.NextFrame = Frame + type_ext->VeinShrinkDelay;
                    }
                    break;
            }
        }

        if (!done) {
            ++index;
            continue;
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
