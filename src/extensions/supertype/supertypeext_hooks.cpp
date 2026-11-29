/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Contains the hooks for the extended SuperWeaponTypeClass.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "always.h"

#include "supertypeext_hooks.h"

#include "asserthandler.h"
#include "building.h"
#include "buildingtype.h"
#include "cell.h"
#include "debughandler.h"
#include "extension.h"
#include "hooker.h"
#include "mouse.h"
#include "newsupertype.h"
#include "object.h"
#include "supertype.h"
#include "supertypeext.h"
#include "supertypeext_init.h"
#include "weapontype.h"


/**
 *  A fake class for implementing new member functions which allow
 *  access to the "this" pointer of the intended class.
 *
 *  @note: This must not contain a constructor or destructor!
 *  @note: All functions must be prefixed with "_" to prevent accidental virtualization.
 */
static DECLARE_EXTENDING_CLASS_AND_PAIR(SuperWeaponTypeClass)
{
public:
    ActionType _What_Action(const Cell& cell, ObjectClass* target) const;
};


/**
 *  Returns the action used by this Super Weapon.
 *
 *  @author: ZivDero
 */
ActionType SuperWeaponTypeClassExt::_What_Action(const Cell& cell, ObjectClass* object) const
{
    /**
     *  Aftermath: New super weapon types decide the targeting cursor themselves.
     *  This is the local player's cursor only; SuperClass::Place checks the
     *  target again for the owner.
     */
    const NewSuperWeaponType *new_type = NewSuperWeaponType::For(this);
    if (new_type != nullptr) {
        const Cell target_cell = object ? object->Get_Cell() : cell;
        if (new_type->Can_Fire_At(this, PlayerPtr, target_cell, object)) {
            return Action;
        }
        return Extension::Fetch(this)->ActionOutOfRange;
    }

    if (Type == SUPER_EM_PULSE)
    {
        const auto swtype_ext = Extension::Fetch(this);

        AbstractClass * target_ptr;
        Cell target_cell;

        if (object)
        {
            target_ptr = object;
            target_cell = object->Get_Cell();
        }
        else
        {
            target_ptr = &Map[cell];
            target_cell = cell;
        }

        unsigned min_distance = INT_MAX;
        BuildingClass* closest_cannon = nullptr;

        for (int i = 0; i < Buildings.Count(); i++)
        {
            BuildingClass* building = Buildings[i];
            if (building->Class->IsEMPulseCannon)
            {
                if (building->House == PlayerPtr && building->Is_Powered_On() && building->Distance(target_ptr) < min_distance)
                {
                    min_distance = building->Distance(target_ptr);
                    closest_cannon = building;
                }
            }
        }

        if (!closest_cannon)
            return swtype_ext->ActionOutOfRange;

        int range = closest_cannon->Get_Weapon()->Weapon->Range / 256;
        Cell cannon_cell = closest_cannon->Get_Cell();

        return target_cell.Relative_Distance_To(cannon_cell) > range * range ? swtype_ext->ActionOutOfRange : Action;
    }

    return Action;
}


/**
 *  Aftermath: Replacement of SuperWeaponTypeClass::From_Action.
 *
 *  A click on the map in targeting mode sends EVENT_SPECIAL_PLACE for the super
 *  weapon From_Action() returns for the cursor's action. The original returns
 *  the first super weapon with that Action=, so two super weapons sharing an
 *  action (e.g. a new type using Action=IonCannon) would fire the wrong one.
 *  The super weapon the player is currently targeting with takes precedence;
 *  otherwise the original search applies.
 *
 *  @author: Aftermath
 */
static const SuperWeaponTypeClass * __fastcall SuperWeaponTypeClass_From_Action(ActionType action)
{
    const SuperWeaponType targetting = Map.TargettingType;
    if (targetting >= SUPER_FIRST && targetting < SuperWeaponTypes.Count()) {
        const SuperWeaponTypeClass *current = SuperWeaponTypes[targetting];
        if (current != nullptr && current->Action == action) {
            return current;
        }
    }

    for (int index = 0; index < SuperWeaponTypes.Count(); ++index) {
        if (SuperWeaponTypes[index]->Action == action) {
            return SuperWeaponTypes[index];
        }
    }

    return nullptr;
}


/**
 *  Main function for patching the hooks.
 */
void SuperWeaponTypeClassExtension_Hooks()
{
    /**
     *  Initialises the extended class.
     */
    SuperWeaponTypeClassExtension_Init();

    Patch_Jump(0x0060D6C0, &SuperWeaponTypeClassExt::_What_Action);
    Patch_Jump(0x0060D5F0, &SuperWeaponTypeClass_From_Action);
}
