/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Aftermath: Parasites (Terror Drone), as in Yuri's Revenge.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "always.h"

#include "foot.h"
#include "hooker.h"
#include "parasite.h"
#include "syringe.h"


/**
 *  Aftermath: Damage and repair of an infected object also affect the parasite.
 *  FootClass::Take_Damage(damage, distance, warhead, source, forced, no_crew).
 *
 *  0x004A2DE0: MOV EAX,[ESP+18h] / MOV EDX,[ESP+0Ch] (8 bytes, replayed on 0).
 *
 *  @author: Aftermath
 */
DEFINE_HOOK(0x004A2DE0, _FootClass_Take_Damage_Parasite_Patch, 8)
{
    GET(FootClass*, this_ptr, ECX);
    GET_STACK(const int*, damage, 0x4);
    GET_STACK(const WarheadTypeClass*, warhead, 0xC);
    GET_STACK(TechnoClass*, source, 0x10);

    ParasiteClass::Victim_Damaged(this_ptr, *damage, warhead, source);

    return 0;
}
