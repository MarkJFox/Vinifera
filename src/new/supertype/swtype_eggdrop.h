/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  New super weapon type "EggDrop": infantry falls in pods ("eggs")
 *          around the target, like the drop pods of Tiberian Sun but with
 *          its own units, egg graphic and effects per super weapon. The egg
 *          is a ballistic projectile; where it lands, the infantry appears.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#pragma once

#include "newsupertype.h"


class BulletClass;


class EggDropSuperWeaponType final : public NewSuperWeaponType
{
    public:
        /**
         *  Radius in cells the eggs land in when SW.Range= is not set.
         */
        static constexpr double DEFAULT_RANGE = 2.0;

    public:
        virtual const char *Type_Name() const override { return "EggDrop"; }

        virtual bool Can_Fire_At(const SuperWeaponTypeClass *type, const HouseClass *house, const Cell &cell, const ObjectClass *object) const override;
        virtual bool Activate(SuperClass *super, const Cell &cell, bool player) const override;
        virtual bool AI_Choose_Target(SuperClass *super, Cell &cell) const override;
        virtual void Update(SuperClass *super) const override;
        virtual double Indicator_Range(const SuperWeaponTypeClass *type) const override;

        /**
         *  Called from BulletClass::Bullet_Explodes: an egg landed, its
         *  infantry appears there.
         */
        static void Bullet_Exploded(BulletClass *bullet);
};
