/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  New super weapon type "PsychicReveal": reveals the map around the
 *          target cell for the owner (Yuri's Revenge Psychic Reveal).
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "swtype_reveal.h"

#include "cell.h"
#include "debughandler.h"
#include "extension.h"
#include "house.h"
#include "housetype.h"
#include "mouse.h"
#include "super.h"
#include "superext.h"
#include "supertype.h"
#include "supertypeext.h"
#include "tibsun_globals.h"

#include <algorithm>
#include <cmath>


/**
 *  Returns the reveal radius in cells for this super weapon.
 *
 *  @author: Aftermath
 */
int PsychicRevealSuperWeaponType::Radius(const SuperWeaponTypeClass *type, int default_radius)
{
    const SuperWeaponTypeClassExtension *type_ext = Extension::Fetch(type);

    int radius = default_radius;
    if (type_ext != nullptr && type_ext->Range > 0.0) {
        radius = int(std::lround(type_ext->Range));
    }

    return std::clamp(radius, 1, MAX_RADIUS);
}


/**
 *  The target must be a cell on the visible part of the map.
 *
 *  @author: Aftermath
 */
bool PsychicRevealSuperWeaponType::Can_Fire_At(const SuperWeaponTypeClass *type, const HouseClass *house, const Cell &cell, const ObjectClass *object) const
{
    return house != nullptr && cell != CELL_NONE && Map.In_Radar(cell);
}


/**
 *  Reveals a circle of the given radius around the cell for the house (and,
 *  with AllyReveal=yes, for its allies; see MapClass::Sight_From).
 *
 *  @author: Aftermath
 */
void PsychicRevealSuperWeaponType::Reveal(HouseClass *house, const Cell &cell, int radius)
{
    /**
     *  Sight from the ground (or the bridge) of the target cell, the same
     *  way the "Reveal around waypoint" trigger action does it.
     */
    const CellClass &cellptr = Map[cell];
    int height = cellptr.Height;
    if (cellptr.IsUnderBridge || cellptr.WasUnderBridge) {
        height += BRIDGE_CELL_HEIGHT;
    }

    const Coord coord = Coord(cell - Cell(height / 2, height / 2)) + Coord(0, 0, height * LEVEL_LEPTON_H);

    /**
     *  Reveal the whole circle, regardless of height: with byheight set (the
     *  default of Sight_From), RevealByHeight=yes would hide cells on higher
     *  ground, which is not wanted for a super weapon.
     */
    Map.Sight_From(coord, radius, house, false, false, false, false);
}


/**
 *  Reveals the circle around the target, either at once or, with
 *  Reveal.Delay=, growing by one cell every Reveal.Delay frames.
 *
 *  @author: Aftermath
 */
bool PsychicRevealSuperWeaponType::Activate(SuperClass *super, const Cell &cell, bool player) const
{
    if (super == nullptr || super->House == nullptr) {
        return false;
    }

    SuperClassExtension *super_ext = Extension::Fetch(super);
    const SuperWeaponTypeClassExtension *type_ext = Extension::Fetch(super->Class);
    const int radius = Radius(super->Class);
    const int delay = (type_ext != nullptr) ? type_ext->RevealDelay : 0;

    /**
     *  A circle that is still growing from an earlier shot is completed at
     *  once, so firing again never loses revealed area.
     */
    if (super_ext != nullptr && super_ext->IsEffectActive) {
        Reveal(super->House, super_ext->EffectCell, super_ext->EffectSteps);
        super_ext->IsEffectActive = false;
    }

    if (delay <= 0 || radius <= 1 || super_ext == nullptr) {
        Reveal(super->House, cell, radius);

    } else {
        Reveal(super->House, cell, 1);

        super_ext->IsEffectActive = true;
        super_ext->EffectCell = cell;
        super_ext->EffectStep = 1;
        super_ext->EffectSteps = radius;
        super_ext->EffectNextFrame = Frame + delay;
    }

    DEV_DEBUG_INFO("PsychicReveal: house={} sw={} cell=({},{}) radius={} delay={}\n",
        super->House->Class->Name(), super->Class->Name(), int(cell.X), int(cell.Y), radius, delay);

    return true;
}


/**
 *  Grows the circle by one cell every Reveal.Delay frames.
 *
 *  @author: Aftermath
 */
void PsychicRevealSuperWeaponType::Update(SuperClass *super) const
{
    SuperClassExtension *super_ext = Extension::Fetch(super);
    if (super_ext == nullptr || !super_ext->IsEffectActive) {
        return;
    }

    if (Frame < super_ext->EffectNextFrame) {
        return;
    }

    const SuperWeaponTypeClassExtension *type_ext = Extension::Fetch(super->Class);
    const int delay = (type_ext != nullptr) ? std::max(type_ext->RevealDelay, 1) : 1;

    ++super_ext->EffectStep;
    Reveal(super->House, super_ext->EffectCell, super_ext->EffectStep);

    if (super_ext->EffectStep >= super_ext->EffectSteps) {
        super_ext->IsEffectActive = false;
    } else {
        super_ext->EffectNextFrame = Frame + delay;
    }
}


/**
 *  The AI reveals the base of its current enemy.
 *
 *  @author: Aftermath
 */
bool PsychicRevealSuperWeaponType::AI_Choose_Target(SuperClass *super, Cell &cell) const
{
    if (super == nullptr || super->House == nullptr) {
        return false;
    }

    const HouseClass *house = super->House;
    if (house->Enemy == HOUSE_NONE) {
        return false;
    }

    const HouseClass *enemy = Houses[house->Enemy];
    if (enemy == nullptr || enemy->IsDefeated || enemy->Center == COORD_NONE) {
        return false;
    }

    const Cell target = enemy->Center.As_Cell();
    if (!Can_Fire_At(super->Class, house, target, nullptr)) {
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
double PsychicRevealSuperWeaponType::Indicator_Range(const SuperWeaponTypeClass *type) const
{
    return double(Radius(type));
}
