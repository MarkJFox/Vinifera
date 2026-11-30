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


class AircraftClass;
class AircraftTypeClass;
class HouseClass;
class SuperWeaponTypeClass;


namespace SuperWeaponAircraft
{
    /**
     *  Flight stages, stored in AircraftClassExtension::SWStage.
     */
    enum StageType : unsigned char
    {
        STAGE_NONE,
        STAGE_APPROACH,     // Flying to the target.
        STAGE_LEAVE,        // Acted at the target, flying off the map.
    };

    /**
     *  Sends count aircraft of the type for the super weapon to the target.
     *  Returns the number of aircraft that entered the map.
     */
    int Launch(HouseClass *house, const SuperWeaponTypeClass *swtype, const AircraftTypeClass *type, int count, const Cell &target);

    /**
     *  Steers the house's super weapon aircraft; called once per frame for
     *  every house.
     */
    void Update(HouseClass *house);
};
