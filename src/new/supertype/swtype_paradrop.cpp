/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  New super weapon type "ParaDrop": an aircraft flies from the map
 *          edge to the target and drops units by parachute (Red Alert 2
 *          paradrop). Also used by the trigger action "Paradrop Team at
 *          Waypoint".
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "swtype_paradrop.h"

#include "aircrafttype.h"
#include "ccini.h"
#include "debughandler.h"
#include "extension.h"
#include "foot.h"
#include "house.h"
#include "housetype.h"
#include "mouse.h"
#include "side.h"
#include "sideext.h"
#include "super.h"
#include "supertype.h"
#include "supertypeext.h"
#include "swaircraft.h"
#include "taskforce.h"
#include "team.h"
#include "teamtype.h"
#include "technotype.h"
#include "tibsun_globals.h"

#include <cstring>
#include <vector>


/**
 *  Creates one object of the type for the house, off the map. Only infantry
 *  and vehicles can be dropped; anything else is deleted again.
 */
static FootClass *Create_Passenger(const TechnoTypeClass *type, HouseClass *house)
{
    if (type == nullptr || house == nullptr) {
        return nullptr;
    }

    const RTTIType rtti = type->Fetch_RTTI();
    if (rtti != RTTI_INFANTRYTYPE && rtti != RTTI_UNITTYPE) {
        DEBUG_WARNING("ParaDrop: \"{}\" is neither infantry nor a vehicle and cannot be dropped.\n", type->Name());
        return nullptr;
    }

    ++ScenarioInit;
    ObjectClass *object = type->Create_One_Of(house);
    --ScenarioInit;

    return static_cast<FootClass *>(object);
}


/**
 *  The default paradrop aircraft of the house's side.
 *
 *  @author: Aftermath
 */
const AircraftTypeClass *ParaDropSuperWeaponType::Side_Aircraft(const HouseClass *house)
{
    if (house == nullptr || house->Class == nullptr) {
        return nullptr;
    }

    const SideType side = house->Class->Side;
    if (side < 0 || side >= Sides.Count()) {
        return nullptr;
    }

    const SideClassExtension *side_ext = Extension::Fetch(Sides[side]);
    return (side_ext != nullptr) ? side_ext->ParaDropAircraft : nullptr;
}


/**
 *  Reads a comma separated list of infantry and vehicle types.
 *
 *  @author: Aftermath
 */
TypeList<TechnoTypeClass *> ParaDropSuperWeaponType::Read_Types(CCINIClass &ini, const char *section, const char *entry, const TypeList<TechnoTypeClass *> &defvalue)
{
    char buffer[1024];
    if (ini.Get_String(section, entry, "", buffer, sizeof(buffer)) <= 0) {
        return defvalue;
    }

    TypeList<TechnoTypeClass *> list;

    char *context = nullptr;
    for (char *token = strtok_s(buffer, ", \t", &context); token != nullptr; token = strtok_s(nullptr, ", \t", &context)) {
        const TechnoTypeClass *type = TechnoTypeClass::From_Name(token);
        if (type == nullptr) {
            DEBUG_WARNING("[{}] {}: unknown type \"{}\" is ignored.\n", section, entry, token);
            continue;
        }
        list.Add(const_cast<TechnoTypeClass *>(type));
    }

    return list;
}


/**
 *  The target must be a cell on the visible part of the map.
 *
 *  @author: Aftermath
 */
bool ParaDropSuperWeaponType::Can_Fire_At(const SuperWeaponTypeClass *type, const HouseClass *house, const Cell &cell, const ObjectClass *object) const
{
    return house != nullptr && cell != CELL_NONE && Map.In_Radar(cell);
}


/**
 *  Sends the paradrop aircraft with the units. The super weapon's own
 *  ParaDrop.Types=/Num=/Aircraft= win over those of the house's side.
 *
 *  @author: Aftermath
 */
bool ParaDropSuperWeaponType::Activate(SuperClass *super, const Cell &cell, bool player) const
{
    if (super == nullptr || super->House == nullptr) {
        return false;
    }

    HouseClass *house = super->House;
    const SuperWeaponTypeClassExtension *type_ext = Extension::Fetch(super->Class);

    const SideType side = house->Class->Side;
    const SideClassExtension *side_ext = (side >= 0 && side < Sides.Count()) ? Extension::Fetch(Sides[side]) : nullptr;

    const AircraftTypeClass *aircraft = (type_ext != nullptr) ? type_ext->ParaDropAircraft : nullptr;
    if (aircraft == nullptr) {
        aircraft = Side_Aircraft(house);
    }

    const TypeList<TechnoTypeClass *> *types = nullptr;
    const TypeList<int> *nums = nullptr;
    if (type_ext != nullptr && type_ext->ParaDropTypes.Count() > 0) {
        types = &type_ext->ParaDropTypes;
        nums = &type_ext->ParaDropNum;
    } else if (side_ext != nullptr && side_ext->ParaDropTypes.Count() > 0) {
        types = &side_ext->ParaDropTypes;
        nums = &side_ext->ParaDropNum;
    }

    if (aircraft == nullptr || types == nullptr) {
        DEBUG_WARNING("SuperWeaponType \"{}\": Type=ParaDrop needs ParaDrop.Aircraft= and ParaDrop.Types= (on the super weapon or the side of \"{}\").\n",
            super->Class->Name(), house->Class->Name());
        return false;
    }

    std::vector<FootClass *> cargo;
    for (int index = 0; index < types->Count(); ++index) {
        const int quantity = (index < nums->Count()) ? (*nums)[index] : 1;
        for (int count = 0; count < quantity; ++count) {
            FootClass *passenger = Create_Passenger((*types)[index], house);
            if (passenger != nullptr) {
                cargo.push_back(passenger);
            }
        }
    }

    if (cargo.empty()) {
        return false;
    }

    return SuperWeaponAircraft::Launch(house, super->Class, aircraft, 1, cell, &cargo) > 0;
}


/**
 *  The AI drops its troops onto the base of its current enemy.
 *
 *  @author: Aftermath
 */
bool ParaDropSuperWeaponType::AI_Choose_Target(SuperClass *super, Cell &cell) const
{
    if (super == nullptr || super->House == nullptr || super->House->Enemy == HOUSE_NONE) {
        return false;
    }

    const HouseClass *enemy = Houses[super->House->Enemy];
    if (enemy == nullptr || enemy->IsDefeated || enemy->Center == COORD_NONE) {
        return false;
    }

    const Cell target = enemy->Center.As_Cell();
    if (!Can_Fire_At(super->Class, super->House, target, nullptr)) {
        return false;
    }

    cell = target;
    return true;
}


/**
 *  Drops the members of a new team of the team type at the cell.
 *
 *  @author: Aftermath
 */
bool ParaDropSuperWeaponType::Drop_Team(const TeamTypeClass *teamtype, const Cell &cell, int direction)
{
    if (teamtype == nullptr || teamtype->House == nullptr || teamtype->TaskForce == nullptr || cell == CELL_NONE) {
        return false;
    }

    HouseClass *house = teamtype->House;
    const TaskForceClass *taskforce = teamtype->TaskForce;

    /**
     *  The first aircraft in the task force carries the team; its quantity
     *  is the number of aircraft.
     */
    const AircraftTypeClass *aircraft = nullptr;
    int aircraft_count = 1;
    for (int index = 0; index < taskforce->ClassCount; ++index) {
        const TechnoTypeClass *type = taskforce->Members[index].Class;
        if (type != nullptr && type->Fetch_RTTI() == RTTI_AIRCRAFTTYPE) {
            aircraft = static_cast<const AircraftTypeClass *>(type);
            aircraft_count = std::max(taskforce->Members[index].Quantity, 1);
            break;
        }
    }

    if (aircraft == nullptr) {
        aircraft = Side_Aircraft(house);
    }

    if (aircraft == nullptr) {
        DEBUG_WARNING("Paradrop Team at Waypoint: team \"{}\" has no aircraft in its task force and the side of \"{}\" has no ParaDrop.Aircraft=.\n",
            teamtype->Name(), house->Class->Name());
        return false;
    }

    TeamClass *team = new TeamClass(teamtype, house);
    if (team != nullptr) {
        team->Force_Active();
    }

    std::vector<FootClass *> cargo;
    for (int index = 0; index < taskforce->ClassCount; ++index) {
        const TechnoTypeClass *type = taskforce->Members[index].Class;
        if (type == nullptr || type->Fetch_RTTI() == RTTI_AIRCRAFTTYPE) {
            continue;
        }

        for (int count = 0; count < taskforce->Members[index].Quantity; ++count) {
            FootClass *passenger = Create_Passenger(type, house);
            if (passenger == nullptr) {
                continue;
            }

            switch (teamtype->VeteranLevel) {
                case 0: passenger->Crew.Set_Dumbass(true); break;
                case 2: passenger->Crew.Set_Veteran(true); break;
                case 3: passenger->Crew.Set_Elite(true); break;
                default: break;
            }

            if (team != nullptr) {
                ++ScenarioInit;
                team->Add(passenger);
                --ScenarioInit;
                passenger->IsInitiated = true;
            }

            cargo.push_back(passenger);
        }
    }

    if (cargo.empty()) {
        delete team;
        return false;
    }

    return SuperWeaponAircraft::Launch(house, nullptr, aircraft, aircraft_count, cell, &cargo, direction) > 0;
}
