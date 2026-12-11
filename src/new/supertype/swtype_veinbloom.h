/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  New super weapon type "VeinBloom": grows a field of Tiberian Sun
 *          veins around the target ring by ring, keeps it for a while and
 *          lets it wither from the outside in. No veinhole monster is
 *          involved; the veins attack with the game's own vein logic. The
 *          field starts at the target or comes by missile from a launcher.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#pragma once

#include "newsupertype.h"


class AnimClass;
class BulletClass;


class VeinBloomSuperWeaponType final : public NewSuperWeaponType
{
    public:
        /**
         *  Radius in cells when SW.Range= is not set.
         */
        static constexpr double DEFAULT_RANGE = 3.0;

    public:
        virtual const char *Type_Name() const override { return "VeinBloom"; }

        virtual bool Can_Fire_At(const SuperWeaponTypeClass *type, const HouseClass *house, const Cell &cell, const ObjectClass *object) const override;
        virtual bool Activate(SuperClass *super, const Cell &cell, bool player) const override;
        virtual bool AI_Choose_Target(SuperClass *super, Cell &cell) const override;
        virtual void Update(SuperClass *super) const override;
        virtual double Indicator_Range(const SuperWeaponTypeClass *type) const override;

        /**
         *  Replaces AnimClass::Vein_Attack_AI for a vein attack in a cell of a
         *  VeinBloom field (Veins.Damage=, Veins.Warhead=, SW.AffectsHouse=).
         *
         *  @return false if the cell belongs to no field; the original vein
         *          attack then runs.
         */
        static bool Vein_Attack_AI(AnimClass *anim);

        /**
         *  Called from BulletClass::Bullet_Explodes: a missile of a VeinBloom
         *  field starts the field where it explodes.
         */
        static void Bullet_Exploded(BulletClass *bullet);
};
