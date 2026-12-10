/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  New super weapon type "SpyPlane": aircraft fly from the map edge
 *          to the target, reveal it and leave the map (Red Alert 2 spy plane).
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "swtype_spyplane.h"

#include "aircraft.h"
#include "aircrafttype.h"
#include "debughandler.h"
#include "extension.h"
#include "house.h"
#include "super.h"
#include "supertype.h"
#include "supertypeext.h"
#include "swaircraft.h"


/**
 *  Sends the spy planes. Without SpyPlane.Type= nothing flies.
 *
 *  @author: Aftermath
 */
bool SpyPlaneSuperWeaponType::Activate(SuperClass *super, const Cell &cell, bool player) const
{
    if (super == nullptr || super->House == nullptr) {
        return false;
    }

    const SuperWeaponTypeClassExtension *type_ext = Extension::Fetch(super->Class);
    if (type_ext == nullptr || type_ext->SpyPlaneType == nullptr) {
        DEBUG_WARNING("SuperWeaponType \"{}\": Type=SpyPlane needs SpyPlane.Type=.\n", super->Class->Name());
        return false;
    }

    const int count = (type_ext->SpyPlaneCount > 0) ? type_ext->SpyPlaneCount : 1;

    return SuperWeaponAircraft::Launch(super->House, super->Class, type_ext->SpyPlaneType, count, cell) > 0;
}


/**
 *  The spy plane is over the target: reveal the circle. On the way the plane
 *  reveals with its own Sight=.
 *
 *  @author: Aftermath
 */
void SpyPlaneSuperWeaponType::Aircraft_Arrived(AircraftClass *aircraft, const SuperWeaponTypeClass *type, const Cell &target) const
{
    if (aircraft == nullptr || aircraft->House == nullptr || type == nullptr) {
        return;
    }

    Reveal(aircraft->House, target, Radius(type, DEFAULT_SPYPLANE_RADIUS));

    DEV_DEBUG_INFO("SpyPlane: sw={} target=({},{}) radius={}\n",
        type->Name(), int(target.X), int(target.Y), Radius(type, DEFAULT_SPYPLANE_RADIUS));
}


/**
 *  The radius of the range circle shown while targeting (the revealed area).
 *
 *  @author: Aftermath
 */
double SpyPlaneSuperWeaponType::Indicator_Range(const SuperWeaponTypeClass *type) const
{
    return double(Radius(type, DEFAULT_SPYPLANE_RADIUS));
}
