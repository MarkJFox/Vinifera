/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  New super weapon type "SpyPlane": aircraft fly from the map edge
 *          to the target, reveal it and leave the map (Red Alert 2 spy plane).
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#pragma once

#include "swtype_reveal.h"


/**
 *  Target rules, the reveal itself and the AI target come from
 *  PsychicRevealSuperWeaponType; only the delivery differs.
 */
class SpyPlaneSuperWeaponType final : public PsychicRevealSuperWeaponType
{
    public:
        /**
         *  Radius in cells revealed at the target when SW.Range= is not set.
         */
        static constexpr int DEFAULT_SPYPLANE_RADIUS = 5;

    public:
        virtual const char *Type_Name() const override { return "SpyPlane"; }

        virtual bool Activate(SuperClass *super, const Cell &cell, bool player) const override;
        virtual double Indicator_Range(const SuperWeaponTypeClass *type) const override;
        virtual void Update(SuperClass *super) const override {}
        virtual void Aircraft_Arrived(AircraftClass *aircraft, const SuperWeaponTypeClass *type, const Cell &target) const override;
};
