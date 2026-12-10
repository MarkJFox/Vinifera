/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  New super weapon type "ForceShield": makes the own buildings in an
 *          area invulnerable for a short time, followed by a power outage of
 *          the owner (Yuri's Revenge Force Shield).
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "swtype_forceshield.h"
#include "swtype_ironcurtain.h"

#include "anim.h"
#include "animtype.h"
#include "extension.h"
#include "house.h"
#include "houseext.h"
#include "mouse.h"
#include "super.h"
#include "superext.h"
#include "supertype.h"
#include "supertypeext.h"
#include "target.h"
#include "techno.h"
#include "technoext.h"
#include "tibsun_globals.h"
#include "tibsun_inline.h"
#include "voc.h"

#include <algorithm>
#include <vector>


/**
 *  The radius of the super weapon in cells.
 */
static double Range_Of(const SuperWeaponTypeClass *type)
{
    const SuperWeaponTypeClassExtension *type_ext = (type != nullptr) ? Extension::Fetch(type) : nullptr;
    return (type_ext != nullptr && type_ext->Range > 0.0) ? type_ext->Range : ForceShieldSuperWeaponType::DEFAULT_RANGE;
}


/**
 *  Does the Force Shield of the house protect this object?
 */
static bool Is_Protected(const TechnoClass *techno, const HouseClass *house, const SuperWeaponTypeClassExtension *type_ext)
{
    if (techno == nullptr || techno->House == nullptr || house == nullptr || type_ext == nullptr) {
        return false;
    }
    if (!techno->IsActive || !techno->IsDown || techno->IsInLimbo || techno->Strength <= 0) {
        return false;
    }
    if (techno->Fetch_RTTI() != RTTI_BUILDING && !type_ext->ForceShieldUnits) {
        return false;
    }
    if (techno->House == house) {
        return true;
    }
    return type_ext->ForceShieldAllies && house->Is_Ally(techno->House);
}


/**
 *  The target must be a cell on the visible part of the map.
 *
 *  @author: Aftermath
 */
bool ForceShieldSuperWeaponType::Can_Fire_At(const SuperWeaponTypeClass *type, const HouseClass *house, const Cell &cell, const ObjectClass *object) const
{
    return house != nullptr && cell != CELL_NONE && Map.In_Radar(cell);
}


/**
 *  Shields the own buildings in the area and starts the power outage.
 *
 *  @author: Aftermath
 */
bool ForceShieldSuperWeaponType::Activate(SuperClass *super, const Cell &cell, bool player) const
{
    if (super == nullptr || super->House == nullptr || cell == CELL_NONE) {
        return false;
    }

    HouseClass *house = super->House;
    const SuperWeaponTypeClassExtension *type_ext = Extension::Fetch(super->Class);
    if (type_ext == nullptr) {
        return false;
    }

    const double range = Range_Of(super->Class);
    const int duration = std::max(type_ext->ForceShieldDuration, 1);

    std::vector<TechnoClass *> affected;
    for (int index = 0; index < Technos.Count(); ++index) {
        TechnoClass *techno = Technos[index];
        if (!Is_Protected(techno, house, type_ext)) {
            continue;
        }
        if (!IronCurtainSuperWeaponType::Is_In_Area(techno, cell, range)) {
            continue;
        }
        affected.push_back(techno);
    }

    for (TechnoClass *techno : affected) {
        TechnoClassExtension *techno_ext = Extension::Fetch(techno);
        if (techno_ext == nullptr) {
            continue;
        }

        /**
         *  A longer running Iron Curtain is not cut short.
         */
        if (techno_ext->IronCurtainTimer > duration) {
            continue;
        }

        techno_ext->IronCurtainTimer = duration;
        techno_ext->IsForceShielded = true;
        techno_ext->Iron_Curtain_Drop_Attackers();

        if (type_ext->ForceShieldAnimation != nullptr) {
            AnimClass *anim = new AnimClass(type_ext->ForceShieldAnimation, techno->Center_Coord());
            anim->OwnerHouse = HousesType(house->ID);
        }
    }

    if (type_ext->ForceShieldSound != VOC_NONE) {
        Static_Sound(type_ext->ForceShieldSound, Map[cell].Center_Coord());
    }

    /**
     *  Power outage of the owner. It starts right away (as in Yuri's Revenge)
     *  and is extended, never shortened, by another Force Shield.
     */
    if (type_ext->ForceShieldPowerOutage > 0) {
        HouseClassExtension *house_ext = Extension::Fetch(house);
        SuperClassExtension *super_ext = Extension::Fetch(super);
        if (house_ext != nullptr && super_ext != nullptr) {
            if (!(house_ext->PowerBlackoutTimer > type_ext->ForceShieldPowerOutage)) {
                house_ext->PowerBlackoutTimer = type_ext->ForceShieldPowerOutage;
            }
            house->RecalcPower = true;
            super_ext->IsEffectActive = true;
            super_ext->EffectCell = cell;
        }
    }

    return true;
}


/**
 *  Ends the power outage of the owner when its time is up.
 *
 *  @author: Aftermath
 */
void ForceShieldSuperWeaponType::Update(SuperClass *super) const
{
    SuperClassExtension *super_ext = (super != nullptr) ? Extension::Fetch(super) : nullptr;
    if (super_ext == nullptr) {
        return;
    }

    HouseClass *house = super->House;
    HouseClassExtension *house_ext = (house != nullptr) ? Extension::Fetch(house) : nullptr;
    if (house_ext != nullptr && house_ext->PowerBlackoutTimer > 0) {
        return;
    }

    /**
     *  Let the power plants count again.
     */
    if (house != nullptr) {
        house->RecalcPower = true;
    }
    super_ext->IsEffectActive = false;
}


/**
 *  The radius of the range circle shown while targeting.
 *
 *  @author: Aftermath
 */
double ForceShieldSuperWeaponType::Indicator_Range(const SuperWeaponTypeClass *type) const
{
    return Range_Of(type);
}


/**
 *  The AI shields the area where most of its buildings are under attack.
 *
 *  @author: Aftermath
 */
bool ForceShieldSuperWeaponType::AI_Choose_Target(SuperClass *super, Cell &cell) const
{
    if (super == nullptr || super->House == nullptr) {
        return false;
    }

    const HouseClass *house = super->House;
    const SuperWeaponTypeClassExtension *type_ext = Extension::Fetch(super->Class);
    if (type_ext == nullptr) {
        return false;
    }

    /**
     *  Do not stack outages: wait until the power is back.
     */
    const HouseClassExtension *house_ext = Extension::Fetch(house);
    if (house_ext != nullptr && house_ext->PowerBlackoutTimer > 0) {
        return false;
    }

    const double range = Range_Of(super->Class);

    /**
     *  Own objects an enemy is currently attacking.
     */
    std::vector<TechnoClass *> attacked;
    for (int index = 0; index < Technos.Count(); ++index) {
        const TechnoClass *enemy = Technos[index];
        if (enemy == nullptr || enemy->House == nullptr || enemy->House == house || enemy->House->Is_Ally(house)) {
            continue;
        }
        if (!enemy->IsActive || enemy->IsInLimbo || enemy->Strength <= 0 || enemy->TarCom == nullptr) {
            continue;
        }
        TechnoClass *target = Target_As_Techno(enemy->TarCom, false);
        if (target == nullptr || !Is_Protected(target, house, type_ext)) {
            continue;
        }
        if (target->House != house) {
            continue;
        }
        bool known = false;
        for (TechnoClass *other : attacked) {
            if (other == target) {
                known = true;
                break;
            }
        }
        if (!known) {
            attacked.push_back(target);
        }
    }

    static constexpr size_t MAX_CANDIDATES = 150;

    int best_count = 0;
    Cell best_cell = CELL_NONE;
    for (size_t candidate = 0; candidate < attacked.size() && candidate < MAX_CANDIDATES; ++candidate) {
        const Cell center = attacked[candidate]->Get_Cell();
        if (!Map.In_Radar(center)) {
            continue;
        }

        int count = 0;
        for (TechnoClass *techno : attacked) {
            if (IronCurtainSuperWeaponType::Is_In_Area(techno, center, range)) {
                ++count;
            }
        }

        if (count > best_count) {
            best_count = count;
            best_cell = center;
        }
    }

    /**
     *  Worth it for two attacked buildings, or a single one in danger.
     */
    if (best_cell == CELL_NONE) {
        return false;
    }
    if (best_count < 2) {
        const TechnoClass *single = nullptr;
        for (TechnoClass *techno : attacked) {
            if (techno->Get_Cell() == best_cell) {
                single = techno;
                break;
            }
        }
        if (single == nullptr || single->Get_Health_Ratio() > 0.5) {
            return false;
        }
    }

    cell = best_cell;
    return true;
}
