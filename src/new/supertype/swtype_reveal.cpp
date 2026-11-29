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
int PsychicRevealSuperWeaponType::Radius(const SuperWeaponTypeClass *type)
{
    const SuperWeaponTypeClassExtension *type_ext = Extension::Fetch(type);

    int radius = DEFAULT_RADIUS;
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
 *  Reveals the cells around the target for the owner (and, with
 *  AllyReveal=yes, for the owner's allies; see MapClass::Sight_From).
 *
 *  @author: Aftermath
 */
bool PsychicRevealSuperWeaponType::Activate(SuperClass *super, const Cell &cell, bool player) const
{
    if (super == nullptr || super->House == nullptr) {
        return false;
    }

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
    Map.Sight_From(coord, Radius(super->Class), super->House, false, false, false, false);

    DEV_DEBUG_INFO("PsychicReveal: house={} sw={} cell=({},{}) radius={}\n",
        super->House->Class->Name(), super->Class->Name(), int(cell.X), int(cell.Y), Radius(super->Class));

    return true;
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
