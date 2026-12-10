/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  New super weapon type "IronCurtain": makes the objects in an area
 *          around the target invulnerable for a while (Red Alert 2 Iron
 *          Curtain), using the Iron Curtain effect of the trigger action
 *          "Apply Iron Curtain".
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "swtype_ironcurtain.h"

#include "building.h"
#include "buildingtype.h"
#include "extension.h"
#include "house.h"
#include "mouse.h"
#include "rules.h"
#include "rulesext.h"
#include "super.h"
#include "supertype.h"
#include "supertypeext.h"
#include "techno.h"
#include "technoext.h"
#include "technotype.h"
#include "tibsun_globals.h"
#include "tibsun_inline.h"
#include "vinifera_globals.h"
#include "voc.h"

#include <vector>


/**
 *  The radius of the super weapon in cells.
 */
static double Range_Of(const SuperWeaponTypeClass *type)
{
    const SuperWeaponTypeClassExtension *type_ext = (type != nullptr) ? Extension::Fetch(type) : nullptr;
    return (type_ext != nullptr && type_ext->Range > 0.0) ? type_ext->Range : IronCurtainSuperWeaponType::DEFAULT_RANGE;
}


/**
 *  Is the cell within range (cells) of the target cell? Measured between the
 *  cell centers.
 */
static bool Cell_In_Range(const Cell &cell, const Cell &target, double range)
{
    const double dx = double(cell.X) - double(target.X);
    const double dy = double(cell.Y) - double(target.Y);
    return dx * dx + dy * dy <= range * range;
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
 *  Is the object in the area of the super weapon fired at the cell?
 *
 *  @author: Aftermath
 */
bool IronCurtainSuperWeaponType::Is_In_Area(const TechnoClass *techno, const Cell &cell, double range)
{
    if (techno == nullptr) {
        return false;
    }

    if (techno->Fetch_RTTI() == RTTI_BUILDING) {
        const BuildingClass *building = static_cast<const BuildingClass *>(techno);
        const Cell origin = building->Get_Cell();
        const Cell *mask = building->Class->Occupy_List(false);

        if (mask != nullptr) {
            for (int index = 0; index < 256 && mask[index] != REFRESH_EOL; ++index) {
                const Cell occupied(short(origin.X + mask[index].X), short(origin.Y + mask[index].Y));
                if (Cell_In_Range(occupied, cell, range)) {
                    return true;
                }
            }
            return false;
        }
    }

    return Cell_In_Range(techno->Get_Cell(), cell, range);
}


/**
 *  The target must be a cell on the visible part of the map.
 *
 *  @author: Aftermath
 */
bool IronCurtainSuperWeaponType::Can_Fire_At(const SuperWeaponTypeClass *type, const HouseClass *house, const Cell &cell, const ObjectClass *object) const
{
    return house != nullptr && cell != CELL_NONE && Map.In_Radar(cell);
}


/**
 *  Puts the Iron Curtain on the objects in the area.
 *
 *  @author: Aftermath
 */
bool IronCurtainSuperWeaponType::Activate(SuperClass *super, const Cell &cell, bool player) const
{
    if (super == nullptr || super->House == nullptr || cell == CELL_NONE) {
        return false;
    }

    HouseClass *house = super->House;
    const SuperWeaponTypeClassExtension *type_ext = Extension::Fetch(super->Class);

    const double range = Range_Of(super->Class);
    const int duration = (type_ext != nullptr && type_ext->IronCurtainDuration > 0) ? type_ext->IronCurtainDuration : RuleExtension->IronCurtainDuration;
    const AnimVisibilityType affects = (type_ext != nullptr) ? type_ext->AffectsHouse : ANIM_VISIBILITY_ALL;
    const bool kill_infantry = (type_ext != nullptr) && type_ext->IronCurtainKillInfantry;

    /**
     *  Collect first: killing infantry changes the list of objects.
     */
    std::vector<TechnoClass *> affected;
    for (int index = 0; index < Technos.Count(); ++index) {
        TechnoClass *techno = Technos[index];
        if (techno == nullptr || !techno->IsActive || !techno->IsDown || techno->IsInLimbo || techno->Strength <= 0) {
            continue;
        }
        if (!Affects_House(affects, house, techno->House)) {
            continue;
        }
        if (!Is_In_Area(techno, cell, range)) {
            continue;
        }
        affected.push_back(techno);
    }

    for (TechnoClass *techno : affected) {

        /**
         *  Red Alert 2: the Iron Curtain kills infantry.
         */
        if (kill_infantry && techno->Fetch_RTTI() == RTTI_INFANTRY) {
            int damage = techno->Strength;
            techno->Take_Damage(damage, 0, Rule->C4Warhead, nullptr, true);
            continue;
        }

        TechnoClassExtension *techno_ext = Extension::Fetch(techno);
        if (techno_ext != nullptr) {
            techno_ext->IronCurtainTimer = duration;
            techno_ext->IsForceShielded = false;
            techno_ext->Iron_Curtain_Drop_Attackers();
        }
    }

    Static_Sound(RuleExtension->IronCurtainSound, Map[cell].Center_Coord());

    return true;
}


/**
 *  The AI protects the largest group of its own units and buildings.
 *
 *  @author: Aftermath
 */
bool IronCurtainSuperWeaponType::AI_Choose_Target(SuperClass *super, Cell &cell) const
{
    if (super == nullptr || super->House == nullptr) {
        return false;
    }

    const HouseClass *house = super->House;
    const double range = Range_Of(super->Class);

    std::vector<TechnoClass *> own;
    for (int index = 0; index < Technos.Count(); ++index) {
        TechnoClass *techno = Technos[index];
        if (techno != nullptr && techno->House == house && techno->IsActive && techno->IsDown && !techno->IsInLimbo && techno->Strength > 0) {
            own.push_back(techno);
        }
    }

    /**
     *  Only look at so many candidates, the check is quadratic.
     */
    static constexpr size_t MAX_CANDIDATES = 150;

    int best_count = 0;
    Cell best_cell = CELL_NONE;
    for (size_t candidate = 0; candidate < own.size() && candidate < MAX_CANDIDATES; ++candidate) {
        const Cell center = own[candidate]->Get_Cell();
        if (!Map.In_Radar(center)) {
            continue;
        }

        int count = 0;
        for (TechnoClass *techno : own) {
            if (Is_In_Area(techno, center, range)) {
                ++count;
            }
        }

        if (count > best_count) {
            best_count = count;
            best_cell = center;
        }
    }

    /**
     *  Not worth it for a single object.
     */
    if (best_count < 2 || best_cell == CELL_NONE) {
        return false;
    }

    cell = best_cell;
    return true;
}


/**
 *  The radius of the range circle shown while targeting.
 *
 *  @author: Aftermath
 */
double IronCurtainSuperWeaponType::Indicator_Range(const SuperWeaponTypeClass *type) const
{
    return Range_Of(type);
}
