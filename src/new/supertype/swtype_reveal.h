/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  New super weapon type "PsychicReveal": reveals the map around the
 *          target cell for the owner (Yuri's Revenge Psychic Reveal).
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#pragma once

#include "newsupertype.h"


class PsychicRevealSuperWeaponType : public NewSuperWeaponType
{
    public:
        /**
         *  Radius in cells when SW.Range= is not set.
         */
        static constexpr int DEFAULT_RADIUS = 3;

        /**
         *  Map::Sight_From limits every sighting to this radius.
         */
        static constexpr int MAX_RADIUS = 10;

    public:
        virtual const char *Type_Name() const override { return "PsychicReveal"; }

        virtual bool Can_Fire_At(const SuperWeaponTypeClass *type, const HouseClass *house, const Cell &cell, const ObjectClass *object) const override;
        virtual bool Activate(SuperClass *super, const Cell &cell, bool player) const override;
        virtual double Indicator_Range(const SuperWeaponTypeClass *type) const override;
        virtual bool AI_Choose_Target(SuperClass *super, Cell &cell) const override;
        virtual void Update(SuperClass *super) const override;

        static int Radius(const SuperWeaponTypeClass *type, int default_radius = DEFAULT_RADIUS);
        static void Reveal(HouseClass *house, const Cell &cell, int radius);
};
