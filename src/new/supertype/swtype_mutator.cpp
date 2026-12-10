/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  New super weapon type "GeneticMutator": turns the infantry in an
 *          area around the target into another infantry type (Yuri's Revenge
 *          Genetic Mutator).
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "swtype_mutator.h"

#include "anim.h"
#include "animtype.h"
#include "extension.h"
#include "house.h"
#include "infantry.h"
#include "infantrytype.h"
#include "mouse.h"
#include "super.h"
#include "supertype.h"
#include "supertypeext.h"
#include "tibsun_globals.h"
#include "tibsun_inline.h"
#include "vinifera_globals.h"
#include "debughandler.h"
#include "rules.h"
#include "scenario.h"
#include "techno.h"
#include "warheadtype.h"
#include "swtype_ironcurtain.h"

#include <vector>


/**
 *  The radius of the super weapon in cells.
 */
static double Range_Of(const SuperWeaponTypeClass *type)
{
    const SuperWeaponTypeClassExtension *type_ext = (type != nullptr) ? Extension::Fetch(type) : nullptr;
    return (type_ext != nullptr && type_ext->Range > 0.0) ? type_ext->Range : GeneticMutatorSuperWeaponType::DEFAULT_RANGE;
}


/**
 *  Is the cell within range (cells) of the target cell?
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
 *  Can the super weapon of the house mutate this infantry?
 */
static bool Can_Mutate(const InfantryClass *infantry, const HouseClass *house, const SuperWeaponTypeClassExtension *type_ext)
{
    if (infantry == nullptr || infantry->Class == nullptr || type_ext == nullptr || type_ext->MutateInto.Count() == 0) {
        return false;
    }
    if (!infantry->IsActive || !infantry->IsDown || infantry->IsInLimbo || infantry->Strength <= 0) {
        return false;
    }
    /**
     *  Already one of the mutants.
     */
    for (int index = 0; index < type_ext->MutateInto.Count(); ++index) {
        if (type_ext->MutateInto[index] == infantry->Class) {
            return false;
        }
    }
    if (type_ext->MutateIgnoreCyborg && infantry->Class->IsCyborg) {
        return false;
    }
    for (int index = 0; index < type_ext->MutateIgnore.Count(); ++index) {
        if (type_ext->MutateIgnore[index] == infantry->Class) {
            return false;
        }
    }
    return Affects_House(type_ext->AffectsHouse, house, infantry->House);
}


/**
 *  The target must be a cell on the visible part of the map.
 *
 *  @author: Aftermath
 */
bool GeneticMutatorSuperWeaponType::Can_Fire_At(const SuperWeaponTypeClass *type, const HouseClass *house, const Cell &cell, const ObjectClass *object) const
{
    return house != nullptr && cell != CELL_NONE && Map.In_Radar(cell);
}


/**
 *  Turns the infantry in the area into the infantry type of Mutate.Into=.
 *
 *  @author: Aftermath
 */
bool GeneticMutatorSuperWeaponType::Activate(SuperClass *super, const Cell &cell, bool player) const
{
    if (super == nullptr || super->House == nullptr || cell == CELL_NONE) {
        return false;
    }

    HouseClass *house = super->House;
    const SuperWeaponTypeClassExtension *type_ext = Extension::Fetch(super->Class);
    if (type_ext == nullptr || type_ext->MutateInto.Count() == 0) {
        DEBUG_WARNING("GeneticMutator: Super weapon \"%s\" has no Mutate.Into= set!\n", super->Class->Name());
        return false;
    }

    const double range = Range_Of(super->Class);

    /**
     *  Collect first: mutating changes the list of infantry.
     */
    std::vector<InfantryClass *> affected;
    for (int index = 0; index < Infantry.Count(); ++index) {
        InfantryClass *infantry = Infantry[index];
        if (!Can_Mutate(infantry, house, type_ext)) {
            continue;
        }
        if (!Cell_In_Range(infantry->Get_Cell(), cell, range)) {
            continue;
        }
        affected.push_back(infantry);
    }

    /**
     *  Take all victims off the map first. Infantry of different houses may
     *  not share a cell, so a mutant of the firing house would not fit into
     *  a cell where other victims still stand.
     */
    struct Victim {
        InfantryClass *Infantry;
        Coord Position;
        DirType Facing;
    };

    std::vector<Victim> victims;
    for (InfantryClass *infantry : affected) {
        Victim victim;
        victim.Infantry = infantry;
        victim.Position = infantry->Center_Coord();
        victim.Facing = infantry->PrimaryFacing.Current();
        infantry->Limbo();
        victims.push_back(victim);
    }

    int mutated = 0;
    for (const Victim &victim : victims) {

        HouseClass *owner = type_ext->MutateKeepOwner ? victim.Infantry->House : house;

        /**
         *  One of the Mutate.Into= types at random (synchronous random
         *  number generator, same on all clients).
         */
        const int pick = (type_ext->MutateInto.Count() > 1) ? Scen->RandomNumber(0, type_ext->MutateInto.Count() - 1) : 0;
        InfantryTypeClass *into = type_ext->MutateInto[pick];

        InfantryClass *mutant = new InfantryClass(into, owner);
        bool placed = mutant->Unlimbo(victim.Position, DIR_N);

        /**
         *  The cell still holds infantry of the victim's house (e.g. ignored
         *  types): place the mutant as the victim's house, then hand it over.
         */
        if (!placed && owner != victim.Infantry->House) {
            delete mutant;
            mutant = new InfantryClass(into, victim.Infantry->House);
            placed = mutant->Unlimbo(victim.Position, DIR_N);
            if (placed) {
                mutant->Captured(owner);
            }
        }

        if (!placed) {
            DEBUG_WARNING("GeneticMutator: Could not place \"%s\", \"%s\" stays.\n", into->Name(), victim.Infantry->Class->Name());
            delete mutant;
            victim.Infantry->Unlimbo(victim.Position, DIR_N);
            victim.Infantry->PrimaryFacing.Set(victim.Facing);
            continue;
        }

        mutant->PrimaryFacing.Set(victim.Facing);

        if (type_ext->MutateAnimation != nullptr) {
            AnimClass *anim = new AnimClass(type_ext->MutateAnimation, victim.Position);
            anim->OwnerHouse = HousesType(owner->ID);
        }

        victim.Infantry->Delete_Me();
        ++mutated;
    }

    DEBUG_INFO("GeneticMutator: %d of %d infantry mutated.\n", mutated, int(victims.size()));

    /**
     *  Optional: damage everything else in the area (vehicles, aircraft on
     *  the ground, buildings).
     */
    if (type_ext->MutateDamage > 0) {
        WarheadTypeClass *warhead = type_ext->MutateWarhead != nullptr ? const_cast<WarheadTypeClass *>(type_ext->MutateWarhead) : Rule->C4Warhead;

        std::vector<TechnoClass *> damaged;
        for (int index = 0; index < Technos.Count(); ++index) {
            TechnoClass *techno = Technos[index];
            if (techno == nullptr || techno->Fetch_RTTI() == RTTI_INFANTRY) {
                continue;
            }
            if (!techno->IsActive || !techno->IsDown || techno->IsInLimbo || techno->Strength <= 0) {
                continue;
            }
            if (!Affects_House(type_ext->AffectsHouse, house, techno->House)) {
                continue;
            }
            if (!IronCurtainSuperWeaponType::Is_In_Area(techno, cell, range)) {
                continue;
            }
            damaged.push_back(techno);
        }

        for (TechnoClass *techno : damaged) {
            int damage = type_ext->MutateDamage;
            techno->Take_Damage(damage, 0, warhead, nullptr, true);
        }
    }

    return true;
}


/**
 *  The AI fires at the largest group of enemy infantry it can mutate.
 *
 *  @author: Aftermath
 */
bool GeneticMutatorSuperWeaponType::AI_Choose_Target(SuperClass *super, Cell &cell) const
{
    if (super == nullptr || super->House == nullptr) {
        return false;
    }

    const HouseClass *house = super->House;
    const SuperWeaponTypeClassExtension *type_ext = Extension::Fetch(super->Class);
    if (type_ext == nullptr || type_ext->MutateInto.Count() == 0) {
        return false;
    }

    const double range = Range_Of(super->Class);

    std::vector<InfantryClass *> targets;
    for (int index = 0; index < Infantry.Count(); ++index) {
        InfantryClass *infantry = Infantry[index];
        if (infantry == nullptr || infantry->House == nullptr || infantry->House == house || house->Is_Ally(infantry->House)) {
            continue;
        }
        if (Can_Mutate(infantry, house, type_ext)) {
            targets.push_back(infantry);
        }
    }

    /**
     *  Only look at so many candidates, the check is quadratic.
     */
    static constexpr size_t MAX_CANDIDATES = 150;

    int best_count = 0;
    Cell best_cell = CELL_NONE;
    for (size_t candidate = 0; candidate < targets.size() && candidate < MAX_CANDIDATES; ++candidate) {
        const Cell center = targets[candidate]->Get_Cell();
        if (!Map.In_Radar(center)) {
            continue;
        }

        int count = 0;
        for (InfantryClass *infantry : targets) {
            if (Cell_In_Range(infantry->Get_Cell(), center, range)) {
                ++count;
            }
        }

        if (count > best_count) {
            best_count = count;
            best_cell = center;
        }
    }

    /**
     *  Not worth it for a few soldiers.
     */
    if (best_count < 3 || best_cell == CELL_NONE) {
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
double GeneticMutatorSuperWeaponType::Indicator_Range(const SuperWeaponTypeClass *type) const
{
    return Range_Of(type);
}
