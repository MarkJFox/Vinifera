/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Contains the hooks for the extended OverlayTypeClass.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "always.h"

#include "overlaytypeext_hooks.h"

#include "hooker.h"
#include "overlaytype.h"
#include "overlaytypeext_init.h"
#include "syringe.h"


/**
 *  Load already cleared Image. Demand-loaded images are allocated on first use,
 *  so do not borrow one from the MIX cache here: OverlayTypeClass::Init would
 *  try to free it at the next theater change, which crashes the game.
 */
static void __fastcall _OverlayTypeClass_Load_Fetch_Normal_Image_Intercept(OverlayTypeClass* type, void*)
{
    if (!type->IsDemandLoad) {
        type->ObjectTypeClass::Fetch_Normal_Image();
    }
}


/**
 *  Main function for patching the hooks.
 */
void OverlayTypeClassExtension_Hooks()
{
    /**
     *  Initialises the extended class.
     */
    OverlayTypeClassExtension_Init();

    Patch_Call(0x0058D837, &_OverlayTypeClass_Load_Fetch_Normal_Image_Intercept);
}
