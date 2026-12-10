/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Contains the hooks for the extended SuperClass.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "always.h"

#include "anim.h"
#include "animext.h"
#include "cell.h"
#include "supertypeext.h"

#include "superext_hooks.h"

#include "building.h"
#include "extension.h"
#include "hooker.h"
#include "house.h"
#include "housetype.h"
#include "mouse.h"
#include "newsupertype.h"
#include "swaircraft.h"
#include "sideext.h"
#include "supertype.h"
#include "tibsun_globals.h"
#include "superext.h"
#include "superext_init.h"
#include "syringe.h"
#include "unit.h"


/**
 *  Helper function that creates a hunter-seeker for the house's side.
 *
 *  @author: ZivDero
 */
static UnitClass* Make_HunterSeeker(HouseClass* house)
{
    const auto side_ext = Extension::Fetch(Sides[house->Class->Side]);

    if (side_ext->HunterSeeker) {
        return new UnitClass(const_cast<UnitTypeClass*>(side_ext->HunterSeeker), house);
    }

    return nullptr;
}


/**
 *  Patch to use the hunter-seeker for the house's side.
 *
 *  @author: ZivDero
 */
DEFINE_HOOK(0x0060C5DE, _SuperClass_Place_HunterSeeker_Type_Patch, 0)
{
    GET(SuperClass*, this_ptr, ESI);

    /**
     *  Fetch the hunter-seeker for this house's side.
     */
    UnitClass*  hunter_seeker = Make_HunterSeeker(this_ptr->House);
    R->ESI(hunter_seeker);

    /**
     *  If we've successfully created a hunter-seeker, proceed to launching it.
     */
    if (hunter_seeker) {
        return 0x0060C642;
    }

    /**
     *  Otherwise, abort (return).
     */
    else {
        return 0x0060C68F;
    }
}


/**
 *  Patch to use the actual SW HeapID when launching a missile,
 *  instead of the Type= number.
 *
 *  @author: ZivDero
 */
DEFINE_HOOK(0x0060C49E, _SuperClass_Place_NukeType, 0)
{
    GET(SuperClass*, this_ptr, EAX);
    GET(BuildingClass*, launchsite, ESI);

    launchsite->field_298 = this_ptr->Class->HeapID;

    return 0x0060C4AA;
}


/**
 *  Aftermath: Dispatches SuperClass::Place to a new super weapon type.
 *
 *  The hook sits right before the original switch over Class->Type. Super
 *  weapons with an original type continue into that switch unchanged; new
 *  types (whose Type is SUPER_NONE) are handled here and leave through the
 *  common function epilogue.
 *
 *  Stack at the hook: 0x80 locals, ebx/ebp/esi/edi and the return address,
 *  so the arguments are at ESP+0x94 (Cell*) and ESP+0x98 (bool player).
 *
 *  @author: Aftermath
 */
DEFINE_HOOK(0x0060BF80, _SuperClass_Place_NewSuperWeaponType_Patch, 6)
{
    GET(SuperClass *, this_ptr, ESI);
    GET_STACK(Cell *, cell, 0x94);
    GET_STACK(bool, player, 0x98);

    const NewSuperWeaponType *new_type = NewSuperWeaponType::For(this_ptr->Class);

    /**
     *  An original type, continue with the original switch.
     */
    if (new_type == nullptr) {
        return 0;
    }

    const Cell target = (cell != nullptr) ? *cell : CELL_NONE;
    SuperWeaponType follow_up = SUPER_NONE;

    SuperClassExtension *super_ext = Extension::Fetch(this_ptr);
    if (super_ext != nullptr) {
        super_ext->IsChronoKeepCharge = false;
    }

    /**
     *  No target cell: the owner cancels a targeting step that is part of
     *  the game state. The player's targeting mode is left as it is.
     */
    if (target == CELL_NONE && new_type->Cancel_Targeting(this_ptr)) {
        this_ptr->House->IsRecalcNeeded = true;
        return 0x0060C6D5;
    }

    /**
     *  Same readiness rule as the original targeted types.
     */
    if (this_ptr->IsReady || this_ptr->Class->IsUseChargeDrain) {

        /**
         *  The cursor already checked the target for the local player; check
         *  again for the owner, since the event may come from another client.
         */
        if (new_type->Can_Fire_At(this_ptr->Class, this_ptr->House, target, nullptr)) {
            if (new_type->Activate(this_ptr, target, player)) {

                if (player) {
                    follow_up = new_type->Follow_Up_Targeting(this_ptr);
                }

                /**
                 *  SW.Animation= plays at the target cell, on the ground
                 *  (or bridge) plus SW.AnimationHeight=.
                 */
                const SuperWeaponTypeClassExtension *type_ext = Extension::Fetch(this_ptr->Class);
                if (type_ext != nullptr && type_ext->Animation != nullptr) {
                    const Coord coord = Map[target].Center_Coord() + Coord(0, 0, type_ext->AnimationHeight);
                    AnimClass *anim = new AnimClass(type_ext->Animation, coord);

                    /**
                     *  The owner gives AltPalette=yes its house color.
                     */
                    if (anim != nullptr) {
                        anim->OwnerHouse = HousesType(this_ptr->House->ID);

                        /**
                         *  SW.AnimationVisibility= hides it from some players.
                         *  It still exists on every client, see
                         *  AnimClassExtension::Is_Visible_To_Player.
                         */
                        AnimClassExtension *anim_ext = Extension::Fetch(anim);
                        if (anim_ext != nullptr) {
                            anim_ext->Visibility = type_ext->AnimationVisibility;
                            anim_ext->VisibilityHouse = HousesType(this_ptr->House->ID);
                        }
                    }
                }
            }
        }
    }

    if (player) {
        Map.TargettingType = follow_up;
    }

    this_ptr->House->IsRecalcNeeded = true;

    return 0x0060C6D5;
}


/**
 *  Aftermath: Keeps the charge of a super weapon whose click was only a step
 *  of its targeting (the ChronoSphere's area, or its cancel).
 *
 *  SuperClass::Discharged has just called Place; next it would clear
 *  IsReady and recharge or remove the super weapon. 0x0060BAFA is its
 *  "return true" epilogue.
 *
 *  @author: Aftermath
 */
DEFINE_HOOK(0x0060BAC3, _SuperClass_Discharged_KeepCharge_Patch, 7)
{
    GET(SuperClass *, this_ptr, ESI);

    SuperClassExtension *super_ext = Extension::Fetch(this_ptr);
    if (super_ext != nullptr && super_ext->IsChronoKeepCharge) {
        super_ext->IsChronoKeepCharge = false;
        return 0x0060BAFA;
    }

    return 0;
}


/**
 *  Aftermath: Lets the AI fire super weapons of a new type.
 *
 *  HouseClass::AI_Super_Weapons only knows the original types. The hook sits
 *  in front of its switch over Class->Type, after the human player and
 *  readiness checks. EAX holds the super weapon, ESI the house.
 *
 *  @author: Aftermath
 */
DEFINE_HOOK(0x004C9EF8, _HouseClass_AI_Super_Weapons_NewSuperWeaponType_Patch, 6)
{
    GET(SuperClass *, super, EAX);

    const NewSuperWeaponType *new_type = NewSuperWeaponType::For(super->Class);

    /**
     *  An original type, continue with the original switch.
     */
    if (new_type == nullptr) {
        return 0;
    }

    Cell target = CELL_NONE;
    if (new_type->AI_Choose_Target(super, target)) {
        super->Discharged(super->House == PlayerPtr, target);
    }

    /**
     *  Continue with the next super weapon.
     */
    return 0x004C9F74;
}


/**
 *  Aftermath: Advances the timed effects of new super weapon types.
 *
 *  HouseClass::Super_Weapon_Handler runs once per game frame for every house
 *  and on every client in the same order. The hook sits after the prologue
 *  (EDI = house) and runs before the original loop; it does not touch any
 *  register, so the original code continues unchanged. Effects keep running
 *  when the granting building is lost, since the loop below does not depend
 *  on SuperClass::IsPresent.
 *
 *  @author: Aftermath
 */
DEFINE_HOOK(0x004BD2E7, _HouseClass_Super_Weapon_Handler_NewSuperWeaponType_Update_Patch, 6)
{
    GET(HouseClass *, this_ptr, EDI);

    for (int index = 0; index < this_ptr->SuperWeapon.Count(); ++index) {
        SuperClass *super = this_ptr->SuperWeapon[index];
        if (super == nullptr) {
            continue;
        }

        SuperClassExtension *super_ext = Extension::Fetch(super);
        if (super_ext == nullptr || !super_ext->IsEffectActive) {
            continue;
        }

        const NewSuperWeaponType *new_type = NewSuperWeaponType::For(super->Class);
        if (new_type == nullptr) {
            super_ext->IsEffectActive = false;
            continue;
        }

        new_type->Update(super);
    }

    /**
     *  Steer the house's spy planes, paradrop and parabomb aircraft.
     */
    SuperWeaponAircraft::Update(this_ptr);

    return 0;
}


/**
 *  Main function for patching the hooks.
 */
void SuperClassExtension_Hooks()
{
    /**
     *  Initialises the extended class.
     */
    SuperClassExtension_Init();
}
