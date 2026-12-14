/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  New super weapon type "ChronoSphere": the first click picks an
 *          area, the second the destination the units there are teleported
 *          to (Red Alert 2 Chronosphere).
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#pragma once

#include "newsupertype.h"


class TeamTypeClass;


class ChronoSphereSuperWeaponType final : public NewSuperWeaponType
{
    public:
        /**
         *  Radius in cells when SW.Range= is not set (3x3 cells).
         */
        static constexpr double DEFAULT_RANGE = 1.5;

    public:
        virtual const char *Type_Name() const override { return "ChronoSphere"; }

        virtual bool Can_Fire_At(const SuperWeaponTypeClass *type, const HouseClass *house, const Cell &cell, const ObjectClass *object) const override;
        virtual bool Activate(SuperClass *super, const Cell &cell, bool player) const override;
        virtual void Update(SuperClass *super) const override;
        virtual double Indicator_Range(const SuperWeaponTypeClass *type) const override;
        virtual SuperWeaponType Follow_Up_Targeting(SuperClass *super) const override;
        virtual bool Cancel_Targeting(SuperClass *super) const override;

        static double Range_Of(const SuperWeaponTypeClass *sphere);

        /**
         *  Teleports the area at once, without the two targeting steps (trigger
         *  action "ChronoSphere at Waypoint"). A destination the owner is
         *  picking at the same time stays pending.
         */
        static bool Teleport_Now(SuperClass *super, const Cell &source, const Cell &destination);

        /**
         *  Warps a new team in at the cell (trigger action "Chrono Team at
         *  Waypoint"): its infantry and vehicles appear around the cell with
         *  the warp-in animations of the first Type=ChronoSphere super weapon,
         *  form the team and follow its script.
         */
        static bool Warp_In_Team(const TeamTypeClass *teamtype, const Cell &cell);
};
