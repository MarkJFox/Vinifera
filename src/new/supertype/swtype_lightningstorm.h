/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  New super weapon type "LightningStorm": a storm over the target
 *          area that strikes the target cell and random cells around it for
 *          a while (Red Alert 2 Weather Control Device).
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#pragma once

#include "newsupertype.h"


class LightningStormSuperWeaponType final : public NewSuperWeaponType
{
    public:
        /**
         *  Radius in cells of the random strikes when SW.Range= is not set
         *  (Red Alert 2 LightningCellSpread=).
         */
        static constexpr double DEFAULT_RANGE = 10.0;

        /**
         *  Tries to find a cell for a random strike before giving up for
         *  this time.
         */
        static constexpr int SCATTER_TRIES = 10;

    public:
        virtual const char *Type_Name() const override { return "LightningStorm"; }

        virtual bool Can_Fire_At(const SuperWeaponTypeClass *type, const HouseClass *house, const Cell &cell, const ObjectClass *object) const override;
        virtual bool Activate(SuperClass *super, const Cell &cell, bool player) const override;
        virtual double Indicator_Range(const SuperWeaponTypeClass *type) const override;
        virtual bool AI_Choose_Target(SuperClass *super, Cell &cell) const override;
        virtual void Update(SuperClass *super) const override;
};
