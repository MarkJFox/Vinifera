/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Aftermath: Radiation sites, as in Yuri's Revenge.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/
#pragma once

#include "always.h"
#include "tibsun_defines.h"
#include "vector.h"


class BulletClass;
class LightSourceClass;
class NoInitClass;
struct IStream;


/**
 *  A radiation site: radiation around one cell that fades over time.
 *
 *  A warhead with "RadLevel=" leaves one behind where it detonates. The
 *  radiation falls off linearly from the center cell to the edge of
 *  "RadSpread=" (or "CellSpread=") and fades linearly over
 *  RadDurationMultiple * level frames. Ground units on a radiated cell take
 *  damage of the RadSiteWarhead every RadApplicationDelay frames.
 *
 *  Unlike Yuri's Revenge, the cells do not store a radiation level; the
 *  level of a cell is the sum of the sites around it, computed on demand.
 *  Only the sites are saved.
 */
class RadSiteClass
{
public:
    RadSiteClass(const Cell &cell, int spread, int level);
    RadSiteClass(const NoInitClass &noinit) {}
    ~RadSiteClass();

    void Add(int level);
    int Current_Level() const;
    double Level_At(const Cell &cell) const;

    static void Bullet_Detonated(BulletClass *bullet, const Coord &coord);
    static void Radiate(const Cell &cell, int spread, int level);
    static int Radiation_At(const Cell &cell);
    static void Update_All();
    static void Clear_All();
    static HRESULT Save_All(IStream *pStm);
    static HRESULT Load_All(IStream *pStm);

    RadSiteClass(const RadSiteClass &) = delete;
    RadSiteClass &operator=(const RadSiteClass &) = delete;

private:
    void Activate();
    bool AI();
    void Update_Light();
    void Remove_Light();

public:
    /**
     *  All active radiation sites.
     */
    static DynamicVectorClass<RadSiteClass *> Sites;

    /**
     *  The center cell of the radiation.
     */
    Cell BaseCell;

    /**
     *  The radius in cells, and in leptons (spread * 256 + 128).
     */
    int Spread;
    int SpreadInLeptons;

    /**
     *  The radiation level at the center when the site was (re)activated.
     */
    int RadLevel;

    /**
     *  The lifetime of the site in frames, and the frames left of it.
     */
    int RadDuration;
    int RadTimeLeft;

    /**
     *  The light of the site, its starting values and how much it fades
     *  per RadLightDelay.
     */
    LightSourceClass *LightSource;
    int Intensity;
    int IntensityDecrement;
    int TintRed;
    int TintGreen;
    int TintBlue;
};
