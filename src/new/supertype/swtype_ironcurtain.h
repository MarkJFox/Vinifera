/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  New super weapon type "IronCurtain": makes the objects in an area
 *          around the target invulnerable for a while (Red Alert 2 Iron
 *          Curtain), using the Iron Curtain effect of the trigger action
 *          "Apply Iron Curtain".
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#pragma once

#include "newsupertype.h"


class TechnoClass;


class IronCurtainSuperWeaponType final : public NewSuperWeaponType
{
    public:
        /**
         *  Radius in cells when SW.Range= is not set: 1.5 covers the 3x3
         *  cells of the Red Alert 2 Iron Curtain.
         */
        static constexpr double DEFAULT_RANGE = 1.5;

    public:
        virtual const char *Type_Name() const override { return "IronCurtain"; }

        virtual bool Can_Fire_At(const SuperWeaponTypeClass *type, const HouseClass *house, const Cell &cell, const ObjectClass *object) const override;
        virtual bool Activate(SuperClass *super, const Cell &cell, bool player) const override;
        virtual double Indicator_Range(const SuperWeaponTypeClass *type) const override;
        virtual bool AI_Choose_Target(SuperClass *super, Cell &cell) const override;

        /**
         *  Is the object in the area of the super weapon fired at the cell?
         *  A building counts when any of its cells is in it.
         */
        static bool Is_In_Area(const TechnoClass *techno, const Cell &cell, double range);
};
