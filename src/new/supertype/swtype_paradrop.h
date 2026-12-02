/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  New super weapon type "ParaDrop": an aircraft flies from the map
 *          edge to the target and drops units by parachute (Red Alert 2
 *          paradrop). Also used by the trigger action "Paradrop Team at
 *          Waypoint".
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#pragma once

#include "newsupertype.h"
#include "typelist.h"


class AircraftTypeClass;
class CCINIClass;
class FootClass;
class TeamTypeClass;
class TechnoTypeClass;


class ParaDropSuperWeaponType final : public NewSuperWeaponType
{
    public:
        virtual const char *Type_Name() const override { return "ParaDrop"; }

        virtual bool Can_Fire_At(const SuperWeaponTypeClass *type, const HouseClass *house, const Cell &cell, const ObjectClass *object) const override;
        virtual bool Activate(SuperClass *super, const Cell &cell, bool player) const override;
        virtual bool AI_Choose_Target(SuperClass *super, Cell &cell) const override;

        /**
         *  The default paradrop aircraft of the house's side
         *  ([Side] ParaDrop.Aircraft=), or nullptr.
         */
        static const AircraftTypeClass *Side_Aircraft(const HouseClass *house);

        /**
         *  Drops the members of a new team of the team type at the cell, for
         *  the trigger action. An aircraft in the task force carries them
         *  (its quantity is the number of aircraft), otherwise the side's
         *  ParaDrop.Aircraft=. The dropped units form the team and run its
         *  script. direction is a SuperWeaponAircraft::DirectionType.
         */
        static bool Drop_Team(const TeamTypeClass *teamtype, const Cell &cell, int direction = 0);

        /**
         *  Reads a comma separated list of infantry and vehicle types.
         */
        static TypeList<TechnoTypeClass *> Read_Types(CCINIClass &ini, const char *section, const char *entry, const TypeList<TechnoTypeClass *> &defvalue);
};
