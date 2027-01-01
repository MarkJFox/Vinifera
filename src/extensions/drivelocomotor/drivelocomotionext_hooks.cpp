/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Contains the hooks for the extended DriveLocomotorClass.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "always.h"

#include "drivelocomotionext_hooks.h"

#include "anim.h"
#include "buildingext.h"
#include "cell.h"
#include "drivelocomotion.h"
#include "extension.h"
#include "foot.h"
#include "footext.h"
#include "hooker.h"
#include "rules.h"
#include "syringe.h"
#include "technotype.h"
#include "technotypeext.h"
#include "vehicletrack.h"

// D4b: native Drive::Process is __stdcall and ESI is its ILocomotion
// subobject; TSpp's base-to-derived cast adjusts -4 to the real Drive object.
// Original 8B 08 / 8B 50 04 (5), EAX=returned Coord*. Replay ->47E1BC.
DEFINE_HOOK(0x0047E1B7, _Drive_Process_Custom_Repair_Target, 5)
{
    GET(ILocomotion*, locomotion, ESI);
    const auto drive = static_cast<DriveLocomotionClass*>(locomotion);
    Coord point;
    if (BuildingClassExtension::Custom_Unit_Repair_Nav_Coord(drive->LinkedTo, point)) {
        GET(Coord*, result, EAX);
        *result = point;
    }
    return 0;
}

// Internal While_Moving is __thiscall: EBP=real Drive*, EAX=target Coord*.
// Original 8B C8 / 8B 01 / 99 (5). Replay (including CDQ) ->47F85C.
// Do not intercept the owner's own entry_50/Z call at 47F8A7.
DEFINE_HOOK(0x0047F857, _Drive_While_Moving_Custom_Repair_Target, 5)
{
    GET(DriveLocomotionClass*, drive, EBP);
    Coord point;
    if (BuildingClassExtension::Custom_Unit_Repair_Nav_Coord(drive->LinkedTo, point)) {
        GET(Coord*, result, EAX);
        *result = point;
    }
    return 0;
}


/**
 *  Re-implements the section of code that spawns the wake animation as a
 *  unit moves across water.
 *
 *  @author: CCHyper
 */
static void DriveLocomotionClass_Process_Create_WakeAnim(DriveLocomotionClass *this_ptr)
{
    FootClass *linked_foot = this_ptr->LinkedTo;
    FootClassExtension *linked_footext = Extension::Fetch(linked_foot);
    TechnoTypeClassExtension *technotype_ext = Extension::Fetch(linked_foot->TClass);

    /**
     *  Wakes are only created if the unit is on water and not on a bridge.
     */
    if (linked_foot->IsOnBridge || linked_foot->Get_Cell_Ptr()->Land_Type() != LAND_WATER) {
        return;
    }

    /**
     *  If this unit shouldn't show wakes when cloaked, hide the idle wake and return.
     */
    if (technotype_ext->IsHideWakeWhenCloaked && linked_foot->Cloak == CLOAKED) {
        if (linked_footext->IdleWakeAnim) {
            linked_footext->IdleWakeAnim->Make_Invisible();
        }
        return;
    }

    if (technotype_ext->IdleWakeAnim) {

        /**
         *  If the idle wake animation already exists, toggle its visibility
         */
        if (linked_footext->IdleWakeAnim) {

            if (this_ptr->Is_Moving()) {
                linked_footext->IdleWakeAnim->Make_Invisible();
            } else {
                linked_footext->IdleWakeAnim->Make_Visible();
            }

        } else {

            /**
             *  Otherwise, create the wake animation at the current object's coordinate and attach it to follow the object.
             */
            linked_footext->IdleWakeAnim = new AnimClass(technotype_ext->IdleWakeAnim, linked_foot->PositionCoord);
            linked_footext->IdleWakeAnim->Attach_To(linked_foot);

            if (this_ptr->Is_Moving()) {
                linked_footext->IdleWakeAnim->Make_Invisible();
            }
        }
    }

    /**
     *  If the unit is moving, spawn the wake animation.
     */
    if (this_ptr->Is_Moving()) {

        /**
         *  #issue-944
         * 
         *  Only spawn the wake animation every 'X' frames, as set by the objects properties.
         */
        if (!(Frame % technotype_ext->WakeAnimRate)) {

            /**
             *  #issue-944
             *
             *  Fetch the wake animation from the object attached to this
             *  locomotor, and fall-back to the Rules wake animation if
             *  one is not defined.
             */
            const AnimTypeClass *wake_anim = technotype_ext->WakeAnim != nullptr ? technotype_ext->WakeAnim : Rule->Wake;

            /**
             *  Create the wake animation at the current object's coordinate.
             */
            if (wake_anim) {
                new AnimClass(wake_anim, linked_foot->PositionCoord);
            }
        }
    }
}


/**
 *  #issue-944
 *
 *  Implement support for custom wake animations as a unit moves across water..
 *
 *  @author: CCHyper
 */
DEFINE_HOOK(0x0047DFDB, _DriveLocomotionClass_Process_WakeAnim_Patch, 0)
{
    GET(ILocomotion *, this_ptr, ESI);

    DriveLocomotionClass_Process_Create_WakeAnim(static_cast<DriveLocomotionClass*>(this_ptr));

    /**
     *  Aftermath: Track marks on the ground.
     */
    VehicleTrackClass::Update(static_cast<DriveLocomotionClass*>(this_ptr)->LinkedTo);

    return 0x0047E05D;
}


/**
 *  Main function for patching the hooks.
 */
void DriveLocomotionClassExtension_Hooks()
{

}
