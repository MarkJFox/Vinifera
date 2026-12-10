/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  New super weapon type "PsychicDominator": damages everything in an
 *          area around the target and takes over the units there for good
 *          (Yuri's Revenge Psychic Dominator).
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#pragma once

#include "newsupertype.h"


class PsychicDominatorSuperWeaponType final : public NewSuperWeaponType
{
    public:
        /**
         *  Radius in cells when SW.Range= is not set.
         */
        static constexpr double DEFAULT_RANGE = 3.0;

    public:
        virtual const char *Type_Name() const override { return "PsychicDominator"; }

        virtual bool Can_Fire_At(const SuperWeaponTypeClass *type, const HouseClass *house, const Cell &cell, const ObjectClass *object) const override;
        virtual bool Activate(SuperClass *super, const Cell &cell, bool player) const override;
        virtual double Indicator_Range(const SuperWeaponTypeClass *type) const override;
        virtual bool AI_Choose_Target(SuperClass *super, Cell &cell) const override;
        virtual void Update(SuperClass *super) const override;
};
