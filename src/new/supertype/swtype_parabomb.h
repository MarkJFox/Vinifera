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

#pragma once

#include "newsupertype.h"


class AircraftTypeClass;
class WeaponTypeClass;
class SuperWeaponTypeClass;
class HouseClass;


class ParaBombSuperWeaponType final : public NewSuperWeaponType
{
    public:
        /**
         *  Bombs per aircraft when ParaBomb.Bombs= is not set.
         */
        static constexpr int DEFAULT_BOMBS = 6;

    public:
        virtual const char *Type_Name() const override { return "ParaBomb"; }

        virtual bool Can_Fire_At(const SuperWeaponTypeClass *type, const HouseClass *house, const Cell &cell, const ObjectClass *object) const override;
        virtual bool Activate(SuperClass *super, const Cell &cell, bool player) const override;
        virtual bool AI_Choose_Target(SuperClass *super, Cell &cell) const override;

        /**
         *  Can the weapon be dropped as a parachute bomb? Its projectile needs
         *  Dropping=yes, otherwise the bomb would never explode.
         */
        static bool Is_Valid_Weapon(const WeaponTypeClass *weapon);

        /**
         *  Sends bombers for the house to the cell, from the screen direction
         *  (see SuperWeaponAircraft::DirectionType). Each ParaBomb.* value
         *  comes from the super weapon type or the house's side, whichever
         *  sets it; side_first gives the side the priority (trigger action
         *  "Parabombs at Waypoint"), otherwise the super weapon wins.
         *  swtype may be nullptr.
         */
        static bool Send_Bombers(const SuperWeaponTypeClass *swtype, HouseClass *house, const Cell &cell, int direction = 0, bool side_first = false);

        /**
         *  The first super weapon type with Type=ParaBomb, or nullptr.
         */
        static const SuperWeaponTypeClass *First_Type();
};
