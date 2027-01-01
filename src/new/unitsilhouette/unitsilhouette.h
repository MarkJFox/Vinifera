/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Aftermath: Shows the hidden parts of units in their house color.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/
#pragma once

#include "always.h"
#include "point.h"
#include "rect.h"
#include "tibsun_defines.h"


class ShapeSet;
class Surface;


/**
 *  Silhouettes of vehicles and infantry behind buildings, cliffs and the like.
 *
 *  While a unit is drawn, each blit of its body is repeated with a blitter that
 *  paints nothing, but collects its pixels and whether they fail the depth test.
 *  Animations, turrets and doors of buildings have no depth, so for them the pixels
 *  are collected where they paint over units. The hidden pixels are tinted and
 *  outlined after all objects are drawn.
 *
 *  This is purely visual. It never changes the game state and is not saved, so
 *  it may differ between the players of a multiplayer game.
 */
class UnitSilhouetteClass
{
public:
    /**
     *  Choice of the player ("UnitSilhouettes=" in SUN.INI). Not part of the
     *  options extension, as that is stored in saved games.
     */
    static bool IsEnabled;

    /**
     *  Call before the objects are drawn.
     */
    static void Begin_Frame();

    /**
     *  Call after a shape of a techno was drawn, with the same arguments.
     */
    static void Add_Shape(Surface& surface, const ShapeSet* shapefile, int shapenum, const Point2D& point, const Rect& window,
        ShapeFlags_Type flags, int height_offset, ZGradientType zgrad);

    /**
     *  Call after an animation of a building was drawn, with the same arguments.
     */
    static void Add_Building_Anim(Surface& surface, const ShapeSet* shapefile, int shapenum, const Point2D& point, const Rect& window,
        ShapeFlags_Type flags, int height_offset, ZGradientType zgrad);

    /**
     *  Draws the silhouettes. Call after all objects are drawn, while
     *  LogicalSurface is still the surface they were drawn to.
     */
    static void Draw_All();
};


void UnitSilhouette_Hooks();
