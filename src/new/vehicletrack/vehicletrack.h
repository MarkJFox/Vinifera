/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Aftermath: Fading track marks that vehicles leave on the ground.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/
#pragma once

#include "always.h"


class FootClass;


/**
 *  Track marks of vehicles ("TrackMarks=yes" in ART.INI).
 *
 *  While a vehicle drives, each of its two tracks leaves a chain of short
 *  pieces on the ground. The corners of a piece take the height of the ground
 *  below them, so the marks follow ramps.
 *
 *  The marks are purely visual. They are not game objects, never change the
 *  game state, use no game random numbers and are not saved, so they may
 *  differ between the players of a multiplayer game (fog, detail level).
 */
class VehicleTrackClass
{
public:
    /**
     *  Choice of the player ("VehicleTracks=" in SUN.INI). Not part of the
     *  options extension, as that is stored in saved games.
     */
    static bool IsEnabled;

    /**
     *  Call once per frame for a unit that moves with the Drive locomotor.
     */
    static void Update(const FootClass* foot);

    /**
     *  Call when a moving unit got its next walk frame. Walking units leave
     *  single footprints instead of tracks.
     */
    static void Update_Walk(const FootClass* foot);

    /**
     *  Draws all marks in view. Call after the ground and before the objects
     *  are drawn, while LogicalSurface is locked.
     */
    static void Draw_All();

    /**
     *  Removes all marks.
     */
    static void Clear_All();
};
