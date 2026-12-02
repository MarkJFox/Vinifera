/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Aircraft sent by super weapons of a new type: they enter at the
 *          map edge, fly to the target, act there and leave the map on the
 *          far side (spy plane, paradrop, parabombs).
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#pragma once

#include "always.h"
#include "tibsun_defines.h"

#include <vector>


class WeaponTypeClass;
class AircraftClass;
class AircraftTypeClass;
class FootClass;
class HouseClass;
class SuperWeaponTypeClass;


namespace SuperWeaponAircraft
{
    /**
     *  Flight stages, stored in AircraftClassExtension::SWStage.
     */
    /**
     *  Screen direction the flight comes from (trigger action parameter).
     *  DIRECTION_AUTO comes from the owner's base.
     */
    enum DirectionType : int
    {
        DIRECTION_AUTO,
        DIRECTION_NORTH,
        DIRECTION_NORTHEAST,
        DIRECTION_EAST,
        DIRECTION_SOUTHEAST,
        DIRECTION_SOUTH,
        DIRECTION_SOUTHWEST,
        DIRECTION_WEST,
        DIRECTION_NORTHWEST,

        DIRECTION_COUNT
    };

    enum StageType : unsigned char
    {
        STAGE_NONE,
        STAGE_APPROACH,     // Flying to the target.
        STAGE_LEAVE,        // Acted at the target, flying off the map.
        STAGE_WAITING,      // Not on the map yet; enters at SWStartFrame.
    };

    /**
     *  Sends count aircraft of the type to the target. swtype is the super
     *  weapon whose Aircraft_Arrived runs at the target, or nullptr (trigger
     *  action). The cargo (new objects, not on the map) is shared out among
     *  the aircraft and dropped by parachute from the target onwards; cargo
     *  that finds no aircraft is deleted. bombs is the number of parachute
     *  bombs of bomb_weapon each aircraft drops, centred on the target,
     *  bomb_delay frames apart (0 = the aircraft's ParaDrop.Delay=). Returns the number of aircraft that entered the map.
     */
    int Launch(HouseClass *house, const SuperWeaponTypeClass *swtype, const AircraftTypeClass *type, int count, const Cell &target, const std::vector<FootClass *> *cargo = nullptr, int direction = DIRECTION_AUTO, const WeaponTypeClass *bomb_weapon = nullptr, int bombs = 0, int bomb_delay = 0);

    /**
     *  Steers the house's super weapon aircraft; called once per frame for
     *  every house.
     */
    void Update(HouseClass *house);
};
