/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Voxel turret and barrel shadows for units and buildings.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/
#pragma once

#include "always.h"

class TechnoClass;
struct VoxelObject;


namespace VoxelShadow
{
    /**
     *  Called from the hook in TechnoClass::Render_Voxel_Shadow (0x00635E96),
     *  after the voxel renderer was reset. Queues every part of the composite
     *  shadow being drawn; the native code then renders and blits them as one
     *  silhouette. Returns false if this shadow is not a composite one.
     */
    bool Prepare_Parts(const TechnoClass* techno, const VoxelObject* voxel);

    /**
     *  Should the uncached blit use the Z gradient of the object, as the
     *  cached one does?
     */
    bool Is_Object_Z_Gradient(const TechnoClass* techno, const VoxelObject* voxel);
}


void VoxelShadow_Hooks();
