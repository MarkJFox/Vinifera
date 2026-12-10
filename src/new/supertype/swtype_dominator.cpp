/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  New super weapon type "PsychicDominator": damages everything in an
 *          area around the target and takes over the units there for good
 *          (Yuri's Revenge Psychic Dominator).
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "swtype_dominator.h"
#include "swtype_ironcurtain.h"

#include "anim.h"
#include "animtype.h"
#include "debughandler.h"
#include "extension.h"
#include "house.h"
#include "ionblast.h"
#include "mouse.h"
#include "rules.h"
#include "super.h"
#include "superext.h"
#include "supertype.h"
#include "supertypeext.h"
#include "techno.h"
#include "technotype.h"
#include "technotypeext.h"
#include "tibsun_globals.h"
#include "tibsun_inline.h"
#include "warheadtype.h"

#include <algorithm>
#include <vector>


/**
 *  The radius of the super weapon in cells.
 */
static double Range_Of(const SuperWeaponTypeClass *type)
{
    const SuperWeaponTypeClassExtension *type_ext = (type != nullptr) ? Extension::Fetch(type) : nullptr;
    return (type_ext != nullptr && type_ext->Range > 0.0) ? type_ext->Range : PsychicDominatorSuperWeaponType::DEFAULT_RANGE;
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
 *  Is the object a living object on the ground?
 */
static bool Is_Valid(const TechnoClass *techno)
{
    return techno != nullptr && techno->IsActive && techno->IsDown && !techno->IsInLimbo && techno->Strength > 0 && !techno->In_Air();
}


/**
 *  Can the Psychic Dominator of the house take over this object?
 */
static bool Can_Capture(const TechnoClass *techno, const HouseClass *house, const SuperWeaponTypeClassExtension *type_ext)
{
    if (!Is_Valid(techno) || techno->House == nullptr || techno->House == house || type_ext == nullptr || !type_ext->DominatorCapture) {
        return false;
    }
    if (techno->Fetch_RTTI() == RTTI_BUILDING && !type_ext->DominatorCaptureBuildings) {
        return false;
    }

    const TechnoTypeClass *type = techno->Techno_Type_Class();
    const TechnoTypeClassExtension *techno_type_ext = (type != nullptr) ? Extension::Fetch(type) : nullptr;
    if (techno_type_ext != nullptr && techno_type_ext->IsImmuneToPsionics) {
        return false;
    }

    return Affects_House(type_ext->AffectsHouse, house, techno->House);
}


/**
 *  Damage, ripple and capture at the target cell.
 */
static void Dominate(SuperClass *super, const Cell &cell)
{
    HouseClass *house = super->House;
    const SuperWeaponTypeClassExtension *type_ext = Extension::Fetch(super->Class);
    if (house == nullptr || type_ext == nullptr) {
        return;
    }

    const Coord coord = Map[cell].Center_Coord();
    const double range = Range_Of(super->Class);

    if (type_ext->DominatorSecondAnim != nullptr) {
        AnimClass *anim = new AnimClass(type_ext->DominatorSecondAnim, coord);
        anim->OwnerHouse = HousesType(house->ID);
    }

    /**
     *  The ripple of the Ion Cannon only: IonBlastClass::AI fires the whole
     *  Ion Cannon blast (explosion, damage, screen shake) on its first frame
     *  (Lifetime 0), the ripple follows on the later frames. Starting at
     *  Lifetime 1 skips the blast.
     */
    if (type_ext->DominatorRipple) {
        IonBlastClass *ripple = new IonBlastClass(coord);
        ripple->Lifetime = 1;
    }

    std::vector<TechnoClass *> affected;
    for (int index = 0; index < Technos.Count(); ++index) {
        TechnoClass *techno = Technos[index];
        if (!Is_Valid(techno)) {
            continue;
        }
        if (!IronCurtainSuperWeaponType::Is_In_Area(techno, cell, range)) {
            continue;
        }
        affected.push_back(techno);
    }

    /**
     *  Damage first: what dies is not taken over.
     */
    if (type_ext->DominatorDamage > 0) {
        WarheadTypeClass *warhead = (type_ext->DominatorWarhead != nullptr) ? const_cast<WarheadTypeClass *>(type_ext->DominatorWarhead) : Rule->C4Warhead;
        for (TechnoClass *techno : affected) {
            if (!Is_Valid(techno) || !Affects_House(type_ext->AffectsHouse, house, techno->House)) {
                continue;
            }
            int damage = type_ext->DominatorDamage;
            techno->Take_Damage(damage, 0, warhead, nullptr, true);
        }
    }

    int captured = 0;
    for (TechnoClass *techno : affected) {
        if (!Can_Capture(techno, house, type_ext)) {
            continue;
        }
        techno->Captured(house);
        ++captured;
    }

    DEBUG_INFO("PsychicDominator: \"%s\" captured %d objects at %d,%d.\n", super->Class->Name(), captured, int(cell.X), int(cell.Y));
}


/**
 *  The target must be a cell on the visible part of the map.
 *
 *  @author: Aftermath
 */
bool PsychicDominatorSuperWeaponType::Can_Fire_At(const SuperWeaponTypeClass *type, const HouseClass *house, const Cell &cell, const ObjectClass *object) const
{
    return house != nullptr && cell != CELL_NONE && Map.In_Radar(cell);
}


/**
 *  Shows the first animation and takes effect right away or after
 *  Dominator.Delay= frames.
 *
 *  @author: Aftermath
 */
bool PsychicDominatorSuperWeaponType::Activate(SuperClass *super, const Cell &cell, bool player) const
{
    if (super == nullptr || super->House == nullptr || cell == CELL_NONE) {
        return false;
    }

    SuperClassExtension *super_ext = Extension::Fetch(super);
    const SuperWeaponTypeClassExtension *type_ext = Extension::Fetch(super->Class);
    if (super_ext == nullptr || type_ext == nullptr) {
        return false;
    }

    /**
     *  One domination per super weapon at a time.
     */
    if (super_ext->IsEffectActive) {
        return false;
    }

    if (type_ext->DominatorFirstAnim != nullptr) {
        Coord coord = Map[cell].Center_Coord();
        coord.Z += type_ext->DominatorFirstAnimHeight;
        AnimClass *anim = new AnimClass(type_ext->DominatorFirstAnim, coord);
        anim->OwnerHouse = HousesType(super->House->ID);
    }

    if (type_ext->DominatorDelay <= 0) {
        Dominate(super, cell);
        return true;
    }

    super_ext->IsEffectActive = true;
    super_ext->EffectCell = cell;
    super_ext->EffectNextFrame = Frame + type_ext->DominatorDelay;

    return true;
}


/**
 *  Takes effect when the delay is over.
 *
 *  @author: Aftermath
 */
void PsychicDominatorSuperWeaponType::Update(SuperClass *super) const
{
    SuperClassExtension *super_ext = (super != nullptr) ? Extension::Fetch(super) : nullptr;
    if (super_ext == nullptr) {
        return;
    }

    if (Frame < super_ext->EffectNextFrame) {
        return;
    }

    super_ext->IsEffectActive = false;
    Dominate(super, super_ext->EffectCell);
}


/**
 *  The radius of the range circle shown while targeting.
 *
 *  @author: Aftermath
 */
double PsychicDominatorSuperWeaponType::Indicator_Range(const SuperWeaponTypeClass *type) const
{
    return Range_Of(type);
}


/**
 *  The AI fires at the largest group of enemy objects it can take over.
 *
 *  @author: Aftermath
 */
bool PsychicDominatorSuperWeaponType::AI_Choose_Target(SuperClass *super, Cell &cell) const
{
    if (super == nullptr || super->House == nullptr) {
        return false;
    }

    const HouseClass *house = super->House;
    const SuperWeaponTypeClassExtension *type_ext = Extension::Fetch(super->Class);
    if (type_ext == nullptr) {
        return false;
    }

    const double range = Range_Of(super->Class);

    std::vector<TechnoClass *> targets;
    for (int index = 0; index < Technos.Count(); ++index) {
        TechnoClass *techno = Technos[index];
        if (!Is_Valid(techno) || techno->House == nullptr || techno->House == house || house->Is_Ally(techno->House)) {
            continue;
        }
        if (type_ext->DominatorCapture) {
            if (Can_Capture(techno, house, type_ext)) {
                targets.push_back(techno);
            }
        } else if (techno->Fetch_RTTI() != RTTI_BUILDING) {
            targets.push_back(techno);
        }
    }

    static constexpr size_t MAX_CANDIDATES = 150;

    int best_count = 0;
    Cell best_cell = CELL_NONE;
    for (size_t candidate = 0; candidate < targets.size() && candidate < MAX_CANDIDATES; ++candidate) {
        const Cell center = targets[candidate]->Get_Cell();
        if (!Map.In_Radar(center)) {
            continue;
        }

        int count = 0;
        for (TechnoClass *techno : targets) {
            if (IronCurtainSuperWeaponType::Is_In_Area(techno, center, range)) {
                ++count;
            }
        }

        if (count > best_count) {
            best_count = count;
            best_cell = center;
        }
    }

    if (best_count < 3 || best_cell == CELL_NONE) {
        return false;
    }

    cell = best_cell;
    return true;
}
