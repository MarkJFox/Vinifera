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

#include "swtype_chrono.h"

#include "anim.h"
#include "animtype.h"
#include "cell.h"
#include "debughandler.h"
#include "event.h"
#include "extension.h"
#include "parasite.h"
#include "foot.h"
#include "house.h"
#include "mouse.h"
#include "queue.h"
#include "rules.h"
#include "super.h"
#include "superext.h"
#include "supertype.h"
#include "supertypeext.h"
#include "taskforce.h"
#include "team.h"
#include "teamtype.h"
#include "technotype.h"
#include "techno.h"
#include "tibsun_globals.h"
#include "tibsun_inline.h"
#include "vinifera_globals.h"

#include <algorithm>
#include <vector>


/**
 *  Is the cell within range (cells) of the center cell?
 */
static bool Cell_In_Range(const Cell &cell, const Cell &center, double range)
{
    const double dx = double(cell.X) - double(center.X);
    const double dy = double(cell.Y) - double(center.Y);
    return dx * dx + dy * dy <= range * range;
}


/**
 *  Does the super weapon of the house affect objects of the other house?
 */
static bool Affects_House(AnimVisibilityType affects, const HouseClass *house, const HouseClass *other)
{
    if (house == nullptr || other == nullptr) {
        return false;
    }

    const bool is_owner = (house == other);
    const bool is_ally = is_owner || house->Is_Ally(other);

    switch (affects) {
        case ANIM_VISIBILITY_OWNER:
            return is_owner;
        case ANIM_VISIBILITY_ALLIES:
            return is_ally;
        case ANIM_VISIBILITY_ENEMIES:
            return !is_ally;
        default:
            return true;
    }
}


/**
 *  Plays an animation owned by the house.
 */
static AnimClass *Chrono_Anim(const AnimTypeClass *type, const Coord &coord, const HouseClass *house)
{
    if (type == nullptr) {
        return nullptr;
    }
    AnimClass *anim = new AnimClass(type, coord);
    if (anim != nullptr && house != nullptr) {
        anim->OwnerHouse = HousesType(house->ID);
    }
    return anim;
}


/**
 *  The Chrono.PlacementAnim= running at the picked area, if any. Searched
 *  instead of kept as a pointer: the animation may end on its own, and the
 *  search works the same after loading a save game.
 */
static AnimClass *Find_Placement_Anim(const SuperClass *super, const SuperClassExtension *super_ext, const SuperWeaponTypeClassExtension *type_ext)
{
    if (type_ext == nullptr || type_ext->ChronoPlacementAnim == nullptr) {
        return nullptr;
    }

    for (int index = 0; index < Anims.Count(); ++index) {
        AnimClass *anim = Anims[index];
        if (anim == nullptr || anim->IsToDelete || anim->Class != type_ext->ChronoPlacementAnim) {
            continue;
        }
        if (anim->OwnerHouse != HousesType(super->House->ID)) {
            continue;
        }
        if (anim->Center_Coord().As_Cell() == super_ext->ChronoSource) {
            return anim;
        }
    }
    return nullptr;
}


/**
 *  Ends the waiting for the destination: the placement animation goes.
 */
static void End_Pending(SuperClass *super, SuperClassExtension *super_ext, const SuperWeaponTypeClassExtension *type_ext)
{
    AnimClass *anim = Find_Placement_Anim(super, super_ext, type_ext);
    if (anim != nullptr) {
        anim->Delete_Me();
    }

    super_ext->IsChronoPending = false;
    super_ext->IsChronoCancelSent = false;
    super_ext->IsEffectActive = false;
}


/**
 *  The radius of the ChronoSphere in cells.
 *
 *  @author: Aftermath
 */
double ChronoSphereSuperWeaponType::Range_Of(const SuperWeaponTypeClass *sphere)
{
    const SuperWeaponTypeClassExtension *type_ext = (sphere != nullptr) ? Extension::Fetch(sphere) : nullptr;
    return (type_ext != nullptr && type_ext->Range > 0.0) ? type_ext->Range : DEFAULT_RANGE;
}


/**
 *  Area and destination must be on the visible part of the map.
 *
 *  @author: Aftermath
 */
bool ChronoSphereSuperWeaponType::Can_Fire_At(const SuperWeaponTypeClass *type, const HouseClass *house, const Cell &cell, const ObjectClass *object) const
{
    return house != nullptr && cell != CELL_NONE && Map.In_Radar(cell);
}


/**
 *  The radius of the range circle shown while targeting.
 *
 *  @author: Aftermath
 */
double ChronoSphereSuperWeaponType::Indicator_Range(const SuperWeaponTypeClass *type) const
{
    return Range_Of(type);
}


/**
 *  After the area was picked, the local player picks the destination with
 *  the same super weapon.
 *
 *  @author: Aftermath
 */
SuperWeaponType ChronoSphereSuperWeaponType::Follow_Up_Targeting(SuperClass *super) const
{
    const SuperClassExtension *super_ext = (super != nullptr) ? Extension::Fetch(super) : nullptr;
    if (super_ext == nullptr || !super_ext->IsChronoPending) {
        return SUPER_NONE;
    }
    return super->Class->HeapID;
}


/**
 *  The owner left the destination targeting: forget the area. A place
 *  without a target never uses up the charge of a ChronoSphere.
 *
 *  @author: Aftermath
 */
bool ChronoSphereSuperWeaponType::Cancel_Targeting(SuperClass *super) const
{
    SuperClassExtension *super_ext = (super != nullptr) ? Extension::Fetch(super) : nullptr;
    if (super_ext == nullptr) {
        return false;
    }

    super_ext->IsChronoKeepCharge = true;

    if (super_ext->IsChronoPending) {
        End_Pending(super, super_ext, Extension::Fetch(super->Class));
        DEBUG_INFO("ChronoSphere: Destination targeting cancelled.\n");
    }

    return true;
}


/**
 *  While the destination is chosen: keeps the placement animation running,
 *  gives up when the super weapon is lost, and tells the other clients when
 *  the owner left the targeting mode.
 *
 *  @author: Aftermath
 */
void ChronoSphereSuperWeaponType::Update(SuperClass *super) const
{
    SuperClassExtension *super_ext = Extension::Fetch(super);
    const SuperWeaponTypeClassExtension *type_ext = Extension::Fetch(super->Class);

    if (!super_ext->IsChronoPending) {
        super_ext->IsEffectActive = false;
        return;
    }

    const SuperWeaponType index = super->Class->HeapID;
    const bool is_player = (super->House == PlayerPtr);

    /**
     *  Building lost or charge gone: the area is forgotten on every client.
     */
    if (!super->IsPresent || !super->IsReady) {
        End_Pending(super, super_ext, type_ext);
        if (is_player && Map.TargettingType == index) {
            Map.TargettingType = SUPER_NONE;
        }
        return;
    }

    /**
     *  Chrono.PlacementAnim= runs until the destination is picked.
     */
    if (type_ext != nullptr && type_ext->ChronoPlacementAnim != nullptr && Find_Placement_Anim(super, super_ext, type_ext) == nullptr) {
        Chrono_Anim(type_ext->ChronoPlacementAnim, Map[super_ext->ChronoSource].Center_Coord(), super->House);
    }

    /**
     *  The owner left the targeting mode (right click, other command): the
     *  area is part of the game state, so the cancel goes out as an event.
     *  A destination click that is still on its way arrives first and makes
     *  the cancel a no-op.
     */
    if (is_player && !super_ext->IsChronoCancelSent && Map.TargettingType != index) {
        OutList.Add(EventClass(PlayerPtr->Fetch_Heap_ID(), EVENT_SPECIAL_PLACE, int(index), CELL_NONE));
        super_ext->IsChronoCancelSent = true;
    }
}


/**
 *  Where a unit lands: the cell it was aimed at, or the nearest free cell
 *  within two cells if that one is occupied. The unit must be lifted off
 *  the map (Mark(MARK_UP)) so that it does not block itself.
 */
enum ChronoTargetResult {
    CHRONO_TARGET_OK,       // "dest" is a cell the unit can stand on.
    CHRONO_TARGET_HOSTILE,  // The unit cannot stand at "dest" (water, cliff...).
    CHRONO_TARGET_STAY,     // No place for the unit (map edge, building, crowd).
};

static ChronoTargetResult Find_Destination(FootClass *foot, const Cell &wanted, Cell &dest)
{
    dest = wanted;

    if (!Map.In_Radar(wanted)) {
        return CHRONO_TARGET_STAY;
    }

    const MoveType move = foot->Can_Enter_Cell(&Map[wanted]);
    if (move == MOVE_OK) {
        return CHRONO_TARGET_OK;
    }

    /**
     *  Terrain the unit cannot stand on: it is put there anyway and sinks or
     *  is destroyed (as in Red Alert 2). Not into buildings.
     */
    if (move == MOVE_NO) {
        return (Map[wanted].Cell_Building() == nullptr) ? CHRONO_TARGET_HOSTILE : CHRONO_TARGET_STAY;
    }

    /**
     *  Only occupied: the nearest free cell within two cells.
     */
    for (int radius = 1; radius <= 2; ++radius) {
        for (int dy = -radius; dy <= radius; ++dy) {
            for (int dx = -radius; dx <= radius; ++dx) {
                if (std::abs(dx) != radius && std::abs(dy) != radius) {
                    continue;
                }
                const Cell cell(short(wanted.X + dx), short(wanted.Y + dy));
                if (Map.In_Radar(cell) && foot->Can_Enter_Cell(&Map[cell]) == MOVE_OK) {
                    dest = cell;
                    return CHRONO_TARGET_OK;
                }
            }
        }
    }

    return CHRONO_TARGET_STAY;
}


/**
 *  Destroys a unit by the ChronoSphere (full strength, C4 warhead).
 */
static void Chrono_Kill(FootClass *foot)
{
    int damage = foot->Strength;
    foot->Take_Damage(damage, 0, Rule->C4Warhead, nullptr, true);
}


/**
 *  The unit arrived on terrain it cannot stand on (Red Alert 2
 *  TeleportLocomotionClass::Check_Landing): a vehicle in water sinks
 *  (TechnoClass::IsSinking, as on broken ice), everything else is destroyed.
 */
static void Check_Landing(FootClass *foot, const SuperWeaponTypeClassExtension *type_ext)
{
    CellClass &cellptr = Map[foot->Get_Cell()];

    if (cellptr.Land_Type() == LAND_WATER && foot->Fetch_RTTI() == RTTI_UNIT) {
        const AnimTypeClass *splash = type_ext->ChronoSinkAnim;
        if (splash == nullptr && Rule->SplashList.Count() > 0) {
            splash = Rule->SplashList[Rule->SplashList.Count() - 1];
        }
        Chrono_Anim(splash, foot->Center_Coord(), foot->House);

        foot->IsSinking = true;
        foot->Assign_Mission(MISSION_SLEEP);
        return;
    }

    Chrono_Kill(foot);
}


/**
 *  Teleports the units of the area to the destination. As in Red Alert 2
 *  they are not limboed but lifted off the map, moved and put down again:
 *  ObjectClass::Unlimbo refuses cells the unit cannot enter, but a unit sent
 *  into water must arrive there to sink.
 */
static void Teleport(SuperClass *super, const SuperWeaponTypeClassExtension *type_ext, const Cell &source, const Cell &cell)
{
    HouseClass *house = super->House;
    const double range = ChronoSphereSuperWeaponType::Range_Of(super->Class);

    /**
     *  Collect first: teleporting and killing change the lists.
     */
    std::vector<FootClass *> affected;
    for (int index = 0; index < Technos.Count(); ++index) {
        TechnoClass *techno = Technos[index];
        if (techno == nullptr || !techno->IsActive || !techno->IsDown || techno->IsInLimbo || techno->Strength <= 0
            || techno->In_Air() || techno->IsFalling || techno->IsSinking) {
            continue;
        }
        const RTTIType rtti = techno->Fetch_RTTI();
        if (rtti != RTTI_UNIT && rtti != RTTI_INFANTRY) {
            continue;
        }
        if (!Affects_House(type_ext->AffectsHouse, house, techno->House)) {
            continue;
        }
        if (!Cell_In_Range(techno->Get_Cell(), source, range)) {
            continue;
        }
        affected.push_back(static_cast<FootClass *>(techno));
    }

    struct Traveller {
        FootClass *Foot;
        Cell Offset;
        Coord Origin;
    };

    /**
     *  Lift all travellers off the map first, so that units of the area do
     *  not block each other at an overlapping destination.
     */
    std::vector<Traveller> travellers;
    for (FootClass *foot : affected) {

        if (foot->Fetch_RTTI() == RTTI_INFANTRY && type_ext->ChronoKillInfantry) {
            Chrono_Anim(type_ext->ChronoWarpOutAnim, foot->Center_Coord(), house);
            Chrono_Kill(foot);
            continue;
        }

        Traveller traveller;
        traveller.Foot = foot;
        const Cell at = foot->Get_Cell();
        traveller.Offset = Cell(short(at.X - source.X), short(at.Y - source.Y));
        traveller.Origin = foot->Center_Coord();

        if (foot->In_Radio_Contact()) {
            foot->Transmit_Message(RADIO_OVER_OUT);
        }
        foot->Assign_Target(nullptr);
        foot->Assign_Destination(nullptr);
        foot->Stop_Driver();

        /**
         *  Free the cells the locomotor reserved and forget its track, as
         *  Ares does before a chrono warp.
         */
        foot->Locomotion->Mark_All_Occupation_Bits(MARK_UP);
        foot->Locomotion->Force_Track(-1, COORD_NONE);
        foot->Mark(MARK_UP);

        travellers.push_back(traveller);
    }

    int moved = 0;
    int lost = 0;
    for (const Traveller &traveller : travellers) {
        FootClass *foot = traveller.Foot;
        const Cell wanted(short(cell.X + traveller.Offset.X), short(cell.Y + traveller.Offset.Y));
        Cell dest;
        const ChronoTargetResult result = Find_Destination(foot, wanted, dest);

        /**
         *  No place for it, or hostile terrain but unwarpable units are to
         *  be spared: it stays where it was.
         */
        if (result == CHRONO_TARGET_STAY || (result == CHRONO_TARGET_HOSTILE && !type_ext->ChronoKillUnwarpable)) {
            foot->Mark(MARK_DOWN);
            if (result == CHRONO_TARGET_STAY && type_ext->ChronoKillUnwarpable) {
                Chrono_Anim(type_ext->ChronoWarpOutAnim, traveller.Origin, house);
                Chrono_Kill(foot);
                ++lost;
            }
            continue;
        }

        foot->IsOnBridge = false;
        foot->PositionCoord = Map[dest].Center_Coord();
        foot->Mark(MARK_DOWN);

        /**
         *  As in Yuri's Revenge, a parasite does not stay in it.
         */
        ParasiteClass::Expel(foot, ParasiteClass::EXPEL_OUT);

        Chrono_Anim(type_ext->ChronoWarpOutAnim, traveller.Origin, house);
        Chrono_Anim(type_ext->ChronoWarpInAnim, foot->Center_Coord(), house);

        if (result == CHRONO_TARGET_HOSTILE) {
            Check_Landing(foot, type_ext);
            ++lost;
            continue;
        }

        foot->Assign_Mission(MISSION_GUARD);
        foot->Commence();
        ++moved;
    }

    DEBUG_INFO("ChronoSphere: {} of {} units moved, {} lost, from {},{} to {},{}.\n", moved, int(travellers.size()), lost,
        int(source.X), int(source.Y), int(cell.X), int(cell.Y));
}


/**
 *  First click: remembers the area, the super weapon stays charged. Second
 *  click: teleports the units there to the destination.
 *
 *  @author: Aftermath
 */
bool ChronoSphereSuperWeaponType::Activate(SuperClass *super, const Cell &cell, bool player) const
{
    if (super == nullptr || super->House == nullptr || cell == CELL_NONE) {
        return false;
    }

    SuperClassExtension *super_ext = Extension::Fetch(super);
    const SuperWeaponTypeClassExtension *type_ext = Extension::Fetch(super->Class);
    if (super_ext == nullptr || type_ext == nullptr) {
        return false;
    }

    if (!super_ext->IsChronoPending) {
        super_ext->ChronoSource = cell;
        super_ext->IsChronoPending = true;
        super_ext->IsChronoKeepCharge = true;
        super_ext->IsChronoCancelSent = false;
        super_ext->IsEffectActive = true;

        Chrono_Anim(type_ext->ChronoPlacementAnim, Map[cell].Center_Coord(), super->House);
        return true;
    }

    const Cell source = super_ext->ChronoSource;
    End_Pending(super, super_ext, type_ext);

    Chrono_Anim(type_ext->ChronoBlastAnim, Map[source].Center_Coord(), super->House);
    Chrono_Anim(type_ext->ChronoBlastDestAnim, Map[cell].Center_Coord(), super->House);

    Teleport(super, type_ext, source, cell);

    return true;
}


/**
 *  Teleport for the trigger action, see header.
 *
 *  @author: Aftermath
 */
bool ChronoSphereSuperWeaponType::Teleport_Now(SuperClass *super, const Cell &source, const Cell &destination)
{
    if (super == nullptr || super->House == nullptr || source == CELL_NONE || destination == CELL_NONE) {
        return false;
    }

    const SuperWeaponTypeClassExtension *type_ext = Extension::Fetch(super->Class);
    if (type_ext == nullptr) {
        return false;
    }

    Chrono_Anim(type_ext->ChronoBlastAnim, Map[source].Center_Coord(), super->House);
    Chrono_Anim(type_ext->ChronoBlastDestAnim, Map[destination].Center_Coord(), super->House);

    Teleport(super, type_ext, source, destination);

    return true;
}


/**
 *  Warps a team in, see header.
 *
 *  @author: Aftermath
 */
bool ChronoSphereSuperWeaponType::Warp_In_Team(const TeamTypeClass *teamtype, const Cell &cell)
{
    if (teamtype == nullptr || teamtype->House == nullptr || teamtype->TaskForce == nullptr || cell == CELL_NONE || !Map.In_Radar(cell)) {
        return false;
    }

    HouseClass *house = teamtype->House;
    const TaskForceClass *taskforce = teamtype->TaskForce;

    /**
     *  The animations come from the first ChronoSphere; without one the
     *  team still arrives, only without them.
     */
    SuperClass *super = Find_For_House(house, "ChronoSphere");
    const SuperWeaponTypeClassExtension *type_ext = (super != nullptr) ? Extension::Fetch(super->Class) : nullptr;

    TeamClass *team = new TeamClass(teamtype, house);
    if (team == nullptr) {
        return false;
    }
    team->Force_Active();

    std::vector<Cell> used;
    int arrived = 0;

    for (int index = 0; index < taskforce->ClassCount; ++index) {
        const TechnoTypeClass *type = taskforce->Members[index].Class;
        if (type == nullptr) {
            continue;
        }

        const RTTIType rtti = type->Fetch_RTTI();
        if (rtti != RTTI_INFANTRYTYPE && rtti != RTTI_UNITTYPE) {
            DEBUG_WARNING("Chrono Team at Waypoint: \"{}\" in team \"{}\" is neither infantry nor a vehicle and is skipped.\n", type->Name(), teamtype->Name());
            continue;
        }

        for (int count = 0; count < taskforce->Members[index].Quantity; ++count) {

            ++ScenarioInit;
            ObjectClass *object = type->Create_One_Of(house);
            --ScenarioInit;
            if (object == nullptr) {
                continue;
            }
            FootClass *foot = static_cast<FootClass *>(object);

            /**
             *  The nearest cell to the waypoint the unit can stand on and no
             *  other unit of the team arrives in.
             */
            Cell place = CELL_NONE;
            for (int radius = 0; radius <= 8 && place == CELL_NONE; ++radius) {
                for (int dy = -radius; dy <= radius && place == CELL_NONE; ++dy) {
                    for (int dx = -radius; dx <= radius; ++dx) {
                        if (std::abs(dx) != radius && std::abs(dy) != radius) {
                            continue;
                        }
                        const Cell candidate(short(cell.X + dx), short(cell.Y + dy));
                        if (!Map.In_Radar(candidate) || std::find(used.begin(), used.end(), candidate) != used.end()) {
                            continue;
                        }
                        if (foot->Can_Enter_Cell(&Map[candidate]) == MOVE_OK) {
                            place = candidate;
                            break;
                        }
                    }
                }
            }

            if (place == CELL_NONE) {
                delete foot;
                continue;
            }

            switch (teamtype->VeteranLevel) {
                case 0: foot->Crew.Set_Dumbass(true); break;
                case 2: foot->Crew.Set_Veteran(true); break;
                case 3: foot->Crew.Set_Elite(true); break;
                default: break;
            }

            Coord coord = Map[place].Center_Coord();
            coord.Z = Map.Get_Height_GL(coord);
            if (!foot->Unlimbo(coord, Dir256(Scen->RandomNumber(0, 255)))) {
                delete foot;
                continue;
            }
            used.push_back(place);

            if (type_ext != nullptr) {
                Chrono_Anim(type_ext->ChronoWarpInAnim, foot->Center_Coord(), house);
            }

            ++ScenarioInit;
            team->Add(foot);
            --ScenarioInit;
            foot->IsInitiated = true;

            ++arrived;
        }
    }

    if (arrived == 0) {
        DEBUG_WARNING("Chrono Team at Waypoint: no unit of team \"{}\" found a place at {},{}.\n", teamtype->Name(), int(cell.X), int(cell.Y));
        delete team;
        return false;
    }

    if (type_ext != nullptr) {
        Chrono_Anim(type_ext->ChronoBlastDestAnim, Map[cell].Center_Coord(), house);
    }
    if (super != nullptr) {
        Play_Animation(super, cell);
    }

    DEBUG_INFO("Chrono Team at Waypoint: {} units of team \"{}\" arrived at {},{}.\n", arrived, teamtype->Name(), int(cell.X), int(cell.Y));

    return true;
}
