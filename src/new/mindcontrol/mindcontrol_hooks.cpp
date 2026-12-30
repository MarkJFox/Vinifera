/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Aftermath: Mind control, as in Yuri's Revenge.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "always.h"

#include "hooker.h"
#include "house.h"
#include "mindcontrol.h"
#include "parasite.h"
#include "rules.h"
#include "syringe.h"
#include "techno.h"
#include "technotype.h"
#include "unit.h"


/**
 *  Aftermath: Before a defeated house is blown up, everything it controls
 *  returns to its original owner.
 *
 *  0x004BF910: PUSH ECX / MOV EAX,[007B3468h] (6 bytes, replayed on 0).
 *
 *  @author: Aftermath
 */
DEFINE_HOOK(0x004BF910, _HouseClass_Blowup_All_Mind_Control_Patch, 6)
{
    GET(HouseClass*, this_ptr, ECX);

    MindControlClass::Release_All_Of(this_ptr);

    return 0;
}


/**
 *  Aftermath: Controlled objects, controllers with a victim and objects with
 *  a parasite cannot enter a transport. Repair kills the parasite.
 *  UnitClass::Receive_Message(from, message, param).
 *
 *  0x0064F440: SUB ESP,10h / PUSH EBX / MOV EBX,[ESP+1Ch] (8 bytes, replayed on 0).
 *  0x0064F4A8: RETN 0Ch of the same function; at entry it returns to the caller.
 *
 *  @author: Aftermath
 */
DEFINE_HOOK(0x0064F440, _UnitClass_Receive_Message_Mind_Control_Patch, 8)
{
    GET_STACK(RadioClass*, from, 0x4);
    GET_STACK(RadioMessageType, message, 0x8);

    if (message == RADIO_CAN_LOAD && from != nullptr && from->Is_Techno() &&
        (!MindControlClass::Is_Loadable(static_cast<TechnoClass*>(from)) || ParasiteClass::Is_Infected(static_cast<TechnoClass*>(from)))) {
        R->EAX(int(RADIO_NEGATIVE));
        return 0x0064F4A8;
    }

    /**
     *  The conditions of TechnoClass::Receive_Message for one repair step.
     */
    if (message == RADIO_REPAIR) {
        GET(UnitClass*, this_ptr, ECX);
        if (ParasiteClass::Is_Infected(this_ptr) && this_ptr->HealthRatio < Rule->ConditionGreen &&
            this_ptr->House->Available_Money() >= this_ptr->TClass->Repair_Cost()) {
            ParasiteClass::Expel(this_ptr, ParasiteClass::EXPEL_KILL);
        }
    }

    return 0;
}
