/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Aftermath: Radiation sites, as in Yuri's Revenge.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/
#include "radsite.h"

#include "bullet.h"
#include "cell.h"
#include "debughandler.h"
#include "extension.h"
#include "extension_globals.h"
#include "foot.h"
#include "lightsource.h"
#include "mouse.h"
#include "noinit.h"
#include "rulesext.h"
#include "technotype.h"
#include "technotypeext.h"
#include "tibsun_globals.h"
#include "tibsun_inline.h"
#include "vinifera_saveload.h"
#include "warheadtype.h"
#include "warheadtypeext.h"

#include <algorithm>
#include <vector>


DynamicVectorClass<RadSiteClass *> RadSiteClass::Sites;


/**
 *  Creates a radiation site and starts its radiation and light.
 *
 *  @author: Aftermath
 */
RadSiteClass::RadSiteClass(const Cell &cell, int spread, int level) :
    BaseCell(cell),
    Spread(spread),
    SpreadInLeptons(spread * CELL_LEPTON_W + CELL_LEPTON_W / 2),
    RadLevel(level),
    RadDuration(0),
    RadTimeLeft(0),
    LightSource(nullptr),
    Intensity(0),
    IntensityDecrement(0),
    TintRed(0),
    TintGreen(0),
    TintBlue(0)
{
    Sites.Add(this);
    Activate();
}


/**
 *  Removes the site and its light.
 *
 *  @author: Aftermath
 */
RadSiteClass::~RadSiteClass()
{
    Remove_Light();
    Sites.Delete(this);
}


/**
 *  Switches the light off, unless the game already deleted its light
 *  sources (scenario clear).
 *
 *  @author: Aftermath
 */
void RadSiteClass::Remove_Light()
{
    if (LightSource != nullptr && LightSources.Is_Present(LightSource)) {
        LightSource->Disable();
        delete LightSource;
    }
    LightSource = nullptr;
}


/**
 *  (Re)starts the lifetime and the light of the site from its RadLevel.
 *  As RadSiteClass::Activate in Yuri's Revenge.
 *
 *  @author: Aftermath
 */
void RadSiteClass::Activate()
{
    RadDuration = std::max(RuleExtension->RadDurationMultiple * RadLevel, 1);
    RadTimeLeft = RadDuration;

    const double tint = RuleExtension->RadTintFactor;
    TintRed = int(std::min(RuleExtension->RadColor.Get_Red() * 1000 / 255 * tint, 2000.0));
    TintGreen = int(std::min(RuleExtension->RadColor.Get_Green() * 1000 / 255 * tint, 2000.0));
    TintBlue = int(std::min(RuleExtension->RadColor.Get_Blue() * 1000 / 255 * tint, 2000.0));
    Intensity = int(std::min(RadLevel * RuleExtension->RadLightFactor, 2000.0));

    const int steps = RadDuration / RuleExtension->RadLightDelay;
    IntensityDecrement = (steps > 0) ? Intensity / steps : Intensity;

    if (Intensity == 0 && TintRed == 0 && TintGreen == 0 && TintBlue == 0) {
        Remove_Light();
        return;
    }

    if (LightSource == nullptr) {
        LightSource = new LightSourceClass(Map[BaseCell].Center_Coord(), SpreadInLeptons, Intensity, TintRed, TintGreen, TintBlue);
        if (LightSource != nullptr) {
            LightSource->Enable();
        }
        return;
    }

    LightSource->Disable();
    LightSource->Intensity = Intensity;
    LightSource->RedTint = TintRed;
    LightSource->GreenTint = TintGreen;
    LightSource->BlueTint = TintBlue;
    LightSource->Enable();
}


/**
 *  Adds radiation to the site. The current level and the new level are
 *  summed and the site starts over, as in Yuri's Revenge.
 *
 *  @author: Aftermath
 */
void RadSiteClass::Add(int level)
{
    RadLevel = Current_Level() + level;
    Activate();
}


/**
 *  The radiation level at the center of the site, now.
 *
 *  @author: Aftermath
 */
int RadSiteClass::Current_Level() const
{
    if (RadDuration <= 0) {
        return 0;
    }
    return int((long long)RadTimeLeft * RadLevel / RadDuration);
}


/**
 *  The radiation level this site gives a cell, now: linear falloff from
 *  the center cell to the edge of the spread.
 *
 *  @author: Aftermath
 */
double RadSiteClass::Level_At(const Cell &cell) const
{
    if (std::abs(cell.X - BaseCell.X) > Spread || std::abs(cell.Y - BaseCell.Y) > Spread) {
        return 0.0;
    }

    const int distance = Distance(Map[BaseCell].Center_Coord(), Map[cell].Center_Coord());
    if (distance > SpreadInLeptons) {
        return 0.0;
    }

    return double(SpreadInLeptons - distance) / SpreadInLeptons * Current_Level();
}


/**
 *  Counts down the site and fades its light. Returns false when it is used up.
 *
 *  @author: Aftermath
 */
bool RadSiteClass::AI()
{
    --RadTimeLeft;
    if (RadTimeLeft <= 0) {
        return false;
    }

    if ((RadDuration - RadTimeLeft) % RuleExtension->RadLightDelay == 0) {
        Update_Light();
    }

    return true;
}


/**
 *  Fades the light of the site, as RadSiteClass::DecreaseLight in Yuri's Revenge.
 *
 *  @author: Aftermath
 */
void RadSiteClass::Update_Light()
{
    if (LightSource == nullptr || !LightSources.Is_Present(LightSource)) {
        LightSource = nullptr;
        return;
    }

    LightSource->Disable();
    LightSource->Intensity = std::max(LightSource->Intensity - IntensityDecrement, 0);
    LightSource->RedTint = int((long long)TintRed * RadTimeLeft / RadDuration);
    LightSource->GreenTint = int((long long)TintGreen * RadTimeLeft / RadDuration);
    LightSource->BlueTint = int((long long)TintBlue * RadTimeLeft / RadDuration);
    LightSource->Enable();
}


/**
 *  Leaves radiation where a projectile detonates, if its warhead has "RadLevel=".
 *
 *  @author: Aftermath
 */
void RadSiteClass::Bullet_Detonated(BulletClass *bullet, const Coord &coord)
{
    if (bullet == nullptr || bullet->Warhead == nullptr) {
        return;
    }

    const WarheadTypeClassExtension *warhead_ext = Extension::Fetch(bullet->Warhead);
    if (warhead_ext->RadLevel <= 0) {
        return;
    }

    int spread = warhead_ext->RadSpread;
    if (spread < 0) {
        spread = (warhead_ext->CellSpread >= 0.0f) ? int(warhead_ext->CellSpread) : 1;
    }

    Radiate(coord.As_Cell(), spread, warhead_ext->RadLevel);
}


/**
 *  Adds radiation at a cell: to the site there, or as a new site.
 *  As BulletClass::ApplyRadiationToCell in Yuri's Revenge.
 *
 *  @author: Aftermath
 */
void RadSiteClass::Radiate(const Cell &cell, int spread, int level)
{
    if (level <= 0 || !Map.In_Radar(cell)) {
        return;
    }

    for (int i = 0; i < Sites.Count(); ++i) {
        if (Sites[i]->BaseCell == cell) {
            Sites[i]->Add(level);
            DEV_DEBUG_INFO("Radiation: Added {} at {},{} (level now {}).\n", level, cell.X, cell.Y, Sites[i]->RadLevel);
            return;
        }
    }

    new RadSiteClass(cell, std::max(spread, 0), level);
    DEV_DEBUG_INFO("Radiation: New site at {},{} (level {}, spread {}).\n", cell.X, cell.Y, level, spread);
}


/**
 *  The radiation level of a cell, now: the sum of all sites around it,
 *  at most RadLevelMax.
 *
 *  @author: Aftermath
 */
int RadSiteClass::Radiation_At(const Cell &cell)
{
    double level = 0.0;
    for (int i = 0; i < Sites.Count(); ++i) {
        level += Sites[i]->Level_At(cell);
    }
    return int(std::min(level, double(RuleExtension->RadLevelMax)));
}


/**
 *  Called once per logic frame: counts the sites down and hurts the ground
 *  units in radiation every RadApplicationDelay frames.
 *
 *  @author: Aftermath
 */
void RadSiteClass::Update_All()
{
    for (int i = Sites.Count() - 1; i >= 0; --i) {
        RadSiteClass *site = Sites[i];
        if (!site->AI()) {
            delete site;
        }
    }

    if (Sites.Count() == 0 || Frame % RuleExtension->RadApplicationDelay != 0) {
        return;
    }

    const WarheadTypeClass *warhead = RuleExtension->RadSiteWarhead;
    if (warhead == nullptr) {
        static bool warned = false;
        if (!warned) {
            DEBUG_WARNING("Radiation: No RadSiteWarhead, radiation does no damage!\n");
            warned = true;
        }
        return;
    }

    /**
     *  Find the victims first; damage can kill and remove other units.
     */
    struct Victim { FootClass *Foot; int Damage; };
    std::vector<Victim> victims;

    for (int i = 0; i < Foots.Count(); ++i) {
        FootClass *foot = Foots[i];
        if (foot == nullptr || !foot->IsActive || foot->IsInLimbo || foot->Strength <= 0 || foot->In_Air()) {
            continue;
        }

        if (Extension::Fetch(foot->Techno_Type_Class())->IsImmuneToRadiation) {
            continue;
        }

        const int level = Radiation_At(foot->Center_Coord().As_Cell());
        if (level <= 0) {
            continue;
        }

        const int damage = int(level * RuleExtension->RadLevelFactor);
        if (damage > 0) {
            victims.push_back({ foot, damage });
        }
    }

    for (const Victim &victim : victims) {
        FootClass *foot = victim.Foot;
        if (!Foots.Is_Present(foot) || !foot->IsActive || foot->IsInLimbo || foot->Strength <= 0) {
            continue;
        }
        int damage = victim.Damage;
        foot->Take_Damage(damage, 0, warhead, nullptr, false, false);
    }
}


/**
 *  Removes all sites (scenario clear, before a load).
 *
 *  @author: Aftermath
 */
void RadSiteClass::Clear_All()
{
    while (Sites.Count() > 0) {
        delete Sites[Sites.Count() - 1];
    }
}


/**
 *  Saves all sites.
 *
 *  @author: Aftermath
 */
HRESULT RadSiteClass::Save_All(IStream *pStm)
{
    if (pStm == nullptr) {
        return E_POINTER;
    }

    const int count = Sites.Count();
    HRESULT hr = pStm->Write(&count, sizeof(count), nullptr);
    if (FAILED(hr)) {
        return hr;
    }

    for (int i = 0; i < count; ++i) {
        hr = pStm->Write(Sites[i], sizeof(RadSiteClass), nullptr);
        if (FAILED(hr)) {
            return hr;
        }
    }

    return hr;
}


/**
 *  Loads all sites. The light sources are loaded by the game; their
 *  pointers are remapped.
 *
 *  @author: Aftermath
 */
HRESULT RadSiteClass::Load_All(IStream *pStm)
{
    if (pStm == nullptr) {
        return E_POINTER;
    }

    Clear_All();

    int count = 0;
    HRESULT hr = pStm->Read(&count, sizeof(count), nullptr);
    if (FAILED(hr)) {
        return hr;
    }

    for (int i = 0; i < count; ++i) {
        RadSiteClass *site = new RadSiteClass(NoInitClass());
        hr = pStm->Read(site, sizeof(RadSiteClass), nullptr);
        if (FAILED(hr)) {
            site->LightSource = nullptr;
            delete site;
            return hr;
        }
        Sites.Add(site);

        if (site->LightSource != nullptr) {
            VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(site->LightSource, "LightSource");
        }
    }

    return hr;
}
