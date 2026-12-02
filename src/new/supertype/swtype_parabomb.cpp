/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  New super weapon type "ParaBomb": aircraft fly from the map edge
 *          over the target and drop a line of bombs on parachutes (Red Alert
 *          parabombs).
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "swtype_parabomb.h"

#include "aircrafttype.h"
#include "bullettype.h"
#include "debughandler.h"
#include "extension.h"
#include "house.h"
#include "housetype.h"
#include "mouse.h"
#include "side.h"
#include "sideext.h"
#include "super.h"
#include "supertype.h"
#include "supertypeext.h"
#include "swaircraft.h"
#include "tibsun_globals.h"
#include "weapontype.h"

#include <cstring>


/**
 *  Can the weapon be dropped as a parachute bomb?
 *
 *  @author: Aftermath
 */
bool ParaBombSuperWeaponType::Is_Valid_Weapon(const WeaponTypeClass *weapon)
{
    return weapon != nullptr && weapon->Bullet != nullptr && weapon->WarheadPtr != nullptr && weapon->Bullet->IsDropping;
}


/**
 *  The target must be a cell on the visible part of the map.
 *
 *  @author: Aftermath
 */
bool ParaBombSuperWeaponType::Can_Fire_At(const SuperWeaponTypeClass *type, const HouseClass *house, const Cell &cell, const ObjectClass *object) const
{
    return house != nullptr && cell != CELL_NONE && Map.In_Radar(cell);
}


/**
 *  Sends the bombers.
 *
 *  @author: Aftermath
 */
bool ParaBombSuperWeaponType::Activate(SuperClass *super, const Cell &cell, bool player) const
{
    if (super == nullptr || super->House == nullptr) {
        return false;
    }

    return Send_Bombers(super->Class, super->House, cell, SuperWeaponAircraft::DIRECTION_AUTO, false);
}


/**
 *  The first super weapon type with Type=ParaBomb.
 *
 *  @author: Aftermath
 */
const SuperWeaponTypeClass *ParaBombSuperWeaponType::First_Type()
{
    for (int index = 0; index < SuperWeaponTypes.Count(); ++index) {
        const NewSuperWeaponType *new_type = NewSuperWeaponType::For(SuperWeaponTypes[index]);
        if (new_type != nullptr && std::strcmp(new_type->Type_Name(), "ParaBomb") == 0) {
            return SuperWeaponTypes[index];
        }
    }
    return nullptr;
}


/**
 *  Sends the bombers of the super weapon type.
 *
 *  @author: Aftermath
 */
bool ParaBombSuperWeaponType::Send_Bombers(const SuperWeaponTypeClass *swtype, HouseClass *house, const Cell &cell, int direction, bool side_first)
{
    if (house == nullptr || house->Class == nullptr || cell == CELL_NONE) {
        return false;
    }

    const SuperWeaponTypeClassExtension *sw_ext = (swtype != nullptr) ? Extension::Fetch(swtype) : nullptr;

    const SideType side = house->Class->Side;
    const SideClassExtension *side_ext = (side >= 0 && side < Sides.Count()) ? Extension::Fetch(Sides[side]) : nullptr;

    /**
     *  Each value from the first source that sets it.
     */
    const AircraftTypeClass *sw_aircraft = (sw_ext != nullptr) ? sw_ext->ParaBombAircraft : nullptr;
    const AircraftTypeClass *side_aircraft = (side_ext != nullptr) ? side_ext->ParaBombAircraft : nullptr;
    const WeaponTypeClass *sw_weapon = (sw_ext != nullptr) ? sw_ext->ParaBombWeapon : nullptr;
    const WeaponTypeClass *side_weapon = (side_ext != nullptr) ? side_ext->ParaBombWeapon : nullptr;
    const int sw_count = (sw_ext != nullptr) ? sw_ext->ParaBombCount : 0;
    const int side_count = (side_ext != nullptr) ? side_ext->ParaBombCount : 0;
    const int sw_bombs = (sw_ext != nullptr) ? sw_ext->ParaBombBombs : 0;
    const int side_bombs = (side_ext != nullptr) ? side_ext->ParaBombBombs : 0;
    const int sw_delay = (sw_ext != nullptr) ? sw_ext->ParaBombDelay : 0;
    const int side_delay = (side_ext != nullptr) ? side_ext->ParaBombDelay : 0;

    auto pick_ptr = [side_first](auto first_sw, auto first_side) { return side_first ? (first_side != nullptr ? first_side : first_sw) : (first_sw != nullptr ? first_sw : first_side); };
    auto pick_int = [side_first](int value_sw, int value_side) { return side_first ? (value_side > 0 ? value_side : value_sw) : (value_sw > 0 ? value_sw : value_side); };

    const AircraftTypeClass *aircraft = pick_ptr(sw_aircraft, side_aircraft);
    const WeaponTypeClass *weapon = pick_ptr(sw_weapon, side_weapon);
    int count = pick_int(sw_count, side_count);
    int bombs = pick_int(sw_bombs, side_bombs);
    const int delay = pick_int(sw_delay, side_delay);

    const char *source = (swtype != nullptr) ? swtype->Name() : "<none>";

    if (aircraft == nullptr) {
        DEBUG_WARNING("Parabombs (super weapon \"{}\", house \"{}\"): no ParaBomb.Aircraft= on the super weapon or the side.\n", source, house->Class->Name());
        return false;
    }

    if (!Is_Valid_Weapon(weapon)) {
        DEBUG_WARNING("Parabombs (super weapon \"{}\", house \"{}\"): ParaBomb.Weapon= is missing or its Projectile has no Dropping=yes.\n", source, house->Class->Name());
        return false;
    }

    if (count <= 0) {
        count = 1;
    }
    if (bombs <= 0) {
        bombs = DEFAULT_BOMBS;
    }

    return SuperWeaponAircraft::Launch(house, swtype, aircraft, count, cell, nullptr, direction, weapon, bombs, delay) > 0;
}


/**
 *  The AI bombs the base of its current enemy.
 *
 *  @author: Aftermath
 */
bool ParaBombSuperWeaponType::AI_Choose_Target(SuperClass *super, Cell &cell) const
{
    if (super == nullptr || super->House == nullptr || super->House->Enemy == HOUSE_NONE) {
        return false;
    }

    const HouseClass *enemy = Houses[super->House->Enemy];
    if (enemy == nullptr || enemy->IsDefeated || enemy->Center == COORD_NONE) {
        return false;
    }

    const Cell target = enemy->Center.As_Cell();
    if (!Can_Fire_At(super->Class, super->House, target, nullptr)) {
        return false;
    }

    cell = target;
    return true;
}
