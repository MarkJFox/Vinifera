/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Aftermath: Parasites (Terror Drone), as in Yuri's Revenge.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "always.h"

#include "parasite.h"

#include "anim.h"
#include "bullet.h"
#include "cell.h"
#include "debughandler.h"
#include "extension.h"
#include "foot.h"
#include "footext.h"
#include "house.h"
#include "housetype.h"
#include "infantry.h"
#include "leaplocomotion.h"
#include "locomotion.h"
#include "mouse.h"
#include "particlesys.h"
#include "rules.h"
#include "session.h"
#include "tag.h"
#include "target.h"
#include "team.h"
#include "technotype.h"
#include "technotypeext.h"
#include "tibsun_globals.h"
#include "tibsun_inline.h"
#include "unit.h"
#include "unittype.h"
#include "verses.h"
#include "vinifera_globals.h"
#include "warheadtype.h"
#include "warheadtypeext.h"
#include "weapontype.h"

#include <algorithm>
#include <cmath>


/**
 *  Set while a parasite damages its own victim.
 */
static bool IsBiting = false;


/**
 *  The jump: leptons per frame, height above the ground at the end, and the
 *  distance at which the victim got away.
 */
static constexpr double LEAP_SPEED = 35.0;
static constexpr int LEAP_END_HEIGHT = 30;
static constexpr double LEAP_MAX_DISTANCE = 12 * 256.0;


static TechnoClassExtension *Ext(const TechnoClass *techno)
{
    return Extension::Fetch(const_cast<TechnoClass *>(techno));
}


/**
 *  Is there anything left to sit in? Infantry and some vehicles stay on the
 *  map for their death animation.
 */
static bool Is_Alive(const TechnoClass *victim)
{
    return victim != nullptr && victim->IsActive && !victim->IsInLimbo && victim->Strength > 0 && !victim->IsSinking &&
        (victim->RTTI != RTTI_UNIT || static_cast<const UnitClass *>(victim)->DeathCounter < 0);
}


/**
 *  Can the jump still end in the victim? Not if it took off, dug in, was lifted
 *  or teleported away, or if it is protected now.
 */
static bool Can_Reach(const FootClass *parasite, const TechnoClass *victim)
{
    if (!Is_Alive(victim) || victim->IsFalling || victim->In_Which_Layer() != LAYER_GROUND) {
        return false;
    }
    const TechnoClassExtension *ext = Ext(victim);
    if (ext->IsMagnetLifted || ext->IronCurtainTimer > 0) {
        return false;
    }
    const Coord from = Ext(parasite)->IsParasiteLeaping ? Ext(parasite)->ParasiteLeapStart : parasite->PositionCoord;
    const Coord to = victim->PositionCoord;
    return std::hypot(double(to.X - from.X), double(to.Y - from.Y)) <= LEAP_MAX_DISTANCE;
}


/**
 *  The weapon of this object that infects others, or nullptr.
 */
const WeaponTypeClass *ParasiteClass::Weapon_Of(const TechnoClass *techno, WeaponSlotType *slot)
{
    if (!techno->Is_Foot()) {
        return nullptr;
    }
    for (WeaponSlotType which : { WEAPON_SLOT_PRIMARY, WEAPON_SLOT_SECONDARY }) {
        const WeaponInfoStruct *info = techno->Get_Weapon(which);
        const WeaponTypeClass *weapon = info != nullptr ? info->Weapon : nullptr;
        if (weapon != nullptr && weapon->WarheadPtr != nullptr && Extension::Fetch(weapon->WarheadPtr)->IsParasite) {
            if (slot != nullptr) {
                *slot = which;
            }
            return weapon;
        }
    }
    return nullptr;
}


/**
 *  Can the parasite jump into this target?
 */
bool ParasiteClass::Can_Infect(const TechnoClass *parasite, const AbstractClass *target)
{
    const WeaponTypeClass *weapon = Weapon_Of(parasite);
    if (weapon == nullptr || target == nullptr || target == parasite) {
        return false;
    }
    if (target->RTTI != RTTI_UNIT && target->RTTI != RTTI_INFANTRY) {
        return false;
    }

    const FootClass *victim = static_cast<const FootClass *>(target);
    if (!Is_Alive(victim) || victim->IsFalling || victim->In_Which_Layer() != LAYER_GROUND) {
        return false;
    }
    if (!Extension::Fetch(victim->TClass)->IsParasiteable) {
        return false;
    }

    const TechnoClassExtension *ext = Ext(victim);
    if (ext->Parasite != nullptr || ext->IsParasiting || ext->IsMagnetLifted || ext->IronCurtainTimer > 0) {
        return false;
    }
    if (Verses::Get_Modifier(victim->TClass->Armor, weapon->WarheadPtr) == 0.0) {
        return false;
    }

    /**
     *  Not from a bridge down to the ground, or the other way round.
     */
    return parasite->IsOnBridge == victim->IsOnBridge ||
        std::abs(parasite->PositionCoord.Z - victim->PositionCoord.Z) <= 2 * LEVEL_LEPTON_H;
}


/**
 *  Does a parasite sit in this object?
 */
bool ParasiteClass::Is_Infected(const TechnoClass *techno)
{
    return Ext(techno)->Parasite != nullptr;
}


/**
 *  A projectile hit something. Returns true if it was the jump of a parasite,
 *  which does no damage. The parasite takes off in Update_All.
 */
bool ParasiteClass::Bullet_Detonated(BulletClass *bullet)
{
    if (!Extension::Fetch(bullet->Warhead)->IsParasite) {
        return false;
    }

    TechnoClass *source = bullet->Payback;
    if (source == nullptr || !source->IsActive || source->IsInLimbo || source->Strength <= 0 || Ext(source)->IsParasiting ||
        !Can_Infect(source, bullet->TarCom)) {
        return true;
    }

    /**
     *  This counts as an attack for the triggers of the target.
     */
    TechnoClass *victim = static_cast<TechnoClass *>(bullet->TarCom);
    if (victim->Tag != nullptr) {
        victim->Tag->Spring(TEVENT_ATTACKED, victim, CELL_NONE, false, source);
        if (bullet->TarCom != victim || !Can_Infect(source, victim)) {
            return true;
        }
    }

    TechnoClassExtension *ext = Ext(source);
    ext->IsParasiting = true;
    ext->ParasiteVictim = victim;
    ext->ParasiteCoord = victim->PositionCoord;
    ext->ParasiteSuppressFrame = 0;
    ext->ParasiteExpel = EXPEL_NONE;
    Ext(victim)->Parasite = source;
    return true;
}


/**
 *  An infected object takes damage from elsewhere. Strong hits suppress the
 *  parasite for a while: if the victim dies now, it dies too. Repair kills it.
 */
void ParasiteClass::Victim_Damaged(FootClass *victim, int damage, const WarheadTypeClass *warhead, TechnoClass *source)
{
    TechnoClass *parasite = Ext(victim)->Parasite;
    if (parasite == nullptr || IsBiting) {
        return;
    }

    /**
     *  The hit that drives the parasite out does not suppress it, or it would
     *  always die from it.
     */
    if (warhead != nullptr && Extension::Fetch(warhead)->IsSonic) {
        Expel(victim, EXPEL_OUT);
        if (source != nullptr && source->TarCom == victim) {
            source->Assign_Target(nullptr);
        }
        return;
    }

    const int threshold = Extension::Fetch(parasite->TClass)->SuppressionThreshold;
    if (damage > threshold && parasite->IsInLimbo) {
        Ext(parasite)->ParasiteSuppressFrame = Frame + std::max(damage * 2 - threshold, 0);
    } else if (damage < 0) {
        Expel(victim, EXPEL_KILL);
    }
}


/**
 *  The parasite has to leave this object. Happens in Update_All.
 */
void ParasiteClass::Expel(TechnoClass *victim, ExpelType how)
{
    TechnoClass *parasite = Ext(victim)->Parasite;
    if (parasite != nullptr) {
        TechnoClassExtension *ext = Ext(parasite);
        ext->ParasiteExpel = std::max(ext->ParasiteExpel, int(how));
    }
}


/**
 *  The parasite takes off. It lets go of everything it was doing and frees its
 *  cell.
 */
bool ParasiteClass::Start_Leap(FootClass *parasite)
{
    ILocomotionPtr locomotion;
    if (FAILED(locomotion.CreateInstance(__uuidof(LeapLocomotionClass)))) {
        DEBUG_ERROR("Parasite: Failed to create the leap locomotor!\n");
        return false;
    }

    if (parasite->In_Radio_Contact()) {
        parasite->Transmit_Message(RADIO_OVER_OUT);
    }
    if (parasite->Team != nullptr) {
        parasite->Team->Remove(parasite);
    }
    parasite->Assign_Target(nullptr);
    parasite->Clear_Navigation_List();
    parasite->Assign_Destination(nullptr);
    parasite->Path[0] = FACING_NONE;
    parasite->Assign_Mission(MISSION_GUARD);
    parasite->Commence();

    parasite->Stop_Driver();
    parasite->Locomotion->Mark_All_Occupation_Bits(MARK_UP);
    parasite->Mark(MARK_UP);
    Coord coord = parasite->PositionCoord;
    parasite->Clear_Occupy_Bit(coord);
    parasite->IsOnBridge = false;
    parasite->Set_Speed(0.0);

    locomotion->Link_To_Object(parasite);
    parasite->Locomotion = locomotion;

    TechnoClassExtension *ext = Ext(parasite);
    const Coord target = ext->ParasiteVictim->PositionCoord;
    const double distance = std::hypot(double(target.X - coord.X), double(target.Y - coord.Y));
    ext->IsParasiteLeaping = true;
    ext->ParasiteLeapStart = coord;
    ext->ParasiteLeapFrame = Frame;
    ext->ParasiteLeapLength = std::clamp(int(distance / LEAP_SPEED), 6, 20);

    /**
     *  A bit above the ground, so that it no longer occupies the cell.
     */
    coord.Z += 1;
    parasite->PositionCoord = coord;
    parasite->Mark(MARK_DOWN);
    Map.Submit(parasite);
    return true;
}


/**
 *  One frame of the jump, in an arc that follows the victim. Returns true once
 *  the parasite is there.
 */
bool ParasiteClass::Leap(FootClass *parasite)
{
    const TechnoClassExtension *ext = Ext(parasite);
    const Coord from = ext->ParasiteLeapStart;
    const Coord to = ext->ParasiteVictim->PositionCoord;
    const double share = std::min(double(Frame - ext->ParasiteLeapFrame) / ext->ParasiteLeapLength, 1.0);
    const double distance = std::hypot(double(to.X - from.X), double(to.Y - from.Y));
    const double height = std::clamp(distance / 3.0, 80.0, 200.0);

    /**
     *  It ends in the body of the victim, not on the ground: the cell belongs
     *  to the victim.
     */
    Coord coord;
    coord.X = from.X + int(std::lround((to.X - from.X) * share));
    coord.Y = from.Y + int(std::lround((to.Y - from.Y) * share));
    coord.Z = from.Z + int(std::lround((to.Z + LEAP_END_HEIGHT - from.Z) * share + 4.0 * height * share * (1.0 - share)));

    /**
     *  Not into a slope.
     */
    coord.Z = std::max(coord.Z, Map.Get_Height_GL(coord) + 1);

    const LayerType layer = parasite->In_Which_Layer();
    parasite->Mark(MARK_UP);
    parasite->PositionCoord = coord;
    parasite->Mark(MARK_DOWN);
    if (parasite->In_Which_Layer() != layer) {
        Map.Submit(parasite);
    }

    /**
     *  The attack frames last for the whole jump. The game counts this value
     *  down once more before it draws the vehicle.
     */
    if (parasite->RTTI == RTTI_UNIT) {
        UnitClass *unit = static_cast<UnitClass *>(parasite);
        const int last = 2 * unit->Class->FiringFrames - 1;
        if (last > 0) {
            unit->FiringSyncDelay = std::clamp(1 + int(std::lround((1.0 - share) * last)), 1, last);
        }
    }
    return share >= 1.0;
}


static void End_Leap(FootClass *parasite)
{
    Ext(parasite)->IsParasiteLeaping = false;
    if (parasite->RTTI == RTTI_UNIT) {
        static_cast<UnitClass *>(parasite)->FiringSyncDelay = -1;
    }
}


/**
 *  The victim got away during the jump. The parasite lands where it is.
 */
void ParasiteClass::Stop_Leap(FootClass *parasite)
{
    TechnoClassExtension *ext = Ext(parasite);
    if (ext->ParasiteVictim != nullptr) {
        Ext(ext->ParasiteVictim)->Parasite = nullptr;
        ext->ParasiteVictim = nullptr;
    }
    ext->ParasiteCoord = parasite->PositionCoord;
    ext->IsParasiteReselected = parasite->IsSelected;
    parasite->Limbo();
    End_Leap(parasite);
    Leave(parasite, false);
}


/**
 *  The parasite reached its victim and leaves the map.
 */
void ParasiteClass::Enter(FootClass *parasite)
{
    TechnoClassExtension *ext = Ext(parasite);
    TechnoClass *victim = ext->ParasiteVictim;

    ext->IsParasiteReselected = parasite->IsSelected;
    ext->ParasiteBiteFrame = Frame;
    parasite->Assign_Target(nullptr);
    parasite->Limbo();
    End_Leap(parasite);

    /**
     *  The game just removed all pointers to it.
     */
    ext->ParasiteVictim = victim;
    Ext(victim)->Parasite = parasite;

    DEV_DEBUG_INFO("Parasite: \"{}\" enters \"{}\" at frame {}.\n", parasite->TClass->Name(), victim->TClass->Name(), Frame);
}


/**
 *  Damages the victim from inside.
 */
void ParasiteClass::Bite(FootClass *parasite, FootClass *victim)
{
    const WeaponTypeClass *weapon = Weapon_Of(parasite);
    if (weapon == nullptr) {
        return;
    }

    TechnoClassExtension *ext = Ext(parasite);
    ext->ParasiteBiteFrame = Frame + std::max(weapon->ROF, 1);

    const Coord coord = victim->PositionCoord;
    IsBiting = true;

    if (victim->RTTI == RTTI_INFANTRY) {

        /**
         *  Infantry dies at once.
         */
        int damage = victim->Strength;
        victim->Take_Damage(damage, 0, weapon->WarheadPtr, parasite, true, true);

    } else {

        if (Rule->DefaultSparkSystem != nullptr) {
            new ParticleSystemClass(Rule->DefaultSparkSystem, coord);
        }

        const double facing = victim->PrimaryFacing.Current().Get_Radian<32>();
        const int count = weapon->Anim.Count();
        if (count > 0) {
            const int index = count >= FACING_COUNT ? int(Dir_Facing(victim->PrimaryFacing.Current().Get_Dir())) : 0;
            const AnimTypeClass *type = weapon->Anim[index];
            if (type != nullptr) {
                new AnimClass(type, coord);
            }
        }

        /**
         *  A push from the left or from the right.
         */
        const double side = facing + 3.14159265358979 / 2.0;
        const double push = Random_Pick(0, 1) ? 2.0 : -2.0;
        victim->Rock(Coord(int(std::lround(coord.X + std::cos(side) * push)), int(std::lround(coord.Y - std::sin(side) * push)), coord.Z), 1.5f);

        /**
         *  The parasite is only named as the source if this may destroy the
         *  victim, so that it gets the kill. Otherwise the victim, its team or
         *  its base would try to fight something that is not on the map.
         */
        int damage = weapon->Attack;
        const double modifier = std::max(Verses::Get_Modifier(victim->TClass->Armor, weapon->WarheadPtr), 1.0);
        const bool lethal = victim->Strength <= int(damage * modifier * 2.0);
        victim->Take_Damage(damage, 0, weapon->WarheadPtr, lethal ? parasite : nullptr, false, true);

        /**
         *  It survived after all. Whoever aims at the parasite now has to
         *  forget it, but not the two of them.
         */
        if (lethal && ext->ParasiteVictim == victim && Is_Alive(victim)) {
            parasite->Detach_All(true);
            ext->ParasiteVictim = victim;
            Ext(victim)->Parasite = parasite;
        }

        /**
         *  Stop the victim, like an EM pulse, but not in the air, where it
         *  would crash. The game counts the frames down and then turns the
         *  locomotor on again.
         */
        const int paralyzes = Extension::Fetch(weapon->WarheadPtr)->Paralyzes;
        if (paralyzes > 0 && ext->ParasiteVictim == victim && Is_Alive(victim) && victim->EMPFramesRemaining < paralyzes &&
            !victim->IsFalling && !Ext(victim)->IsMagnetLifted && victim->In_Which_Layer() == LAYER_GROUND) {
            victim->Locomotion->Power_Off();
            if (victim->Locomotion->Is_Moving()) {
                victim->Locomotion->Stop_Moving();
            }
            victim->EMPFramesRemaining = paralyzes;
        }
    }

    IsBiting = false;
}


/**
 *  Puts the parasite where its victim was, or nearby.
 */
bool ParasiteClass::Put_On_Map(FootClass *parasite)
{
    /**
     *  A fresh locomotor. The old one may still remember the way to the victim.
     */
    ILocomotionPtr locomotion;
    if (FAILED(locomotion.CreateInstance(parasite->TClass->Locomotor))) {
        DEBUG_ERROR("Parasite: No locomotor for \"{}\"!\n", parasite->TClass->Name());
        return false;
    }
    locomotion->Link_To_Object(parasite);
    parasite->Locomotion = locomotion;

    const Coord from = Ext(parasite)->ParasiteCoord;
    Cell cell = from.As_Cell();
    bool bridge = Map[cell].IsUnderBridge && from.Z >= Map.Get_Height_GL(from) + BRIDGE_LEPTON_HEIGHT;

    parasite->IsOnBridge = bridge;
    CellClass *cellptr = &Map[cell];
    const int level = bridge ? cellptr->Height + BRIDGE_CELL_HEIGHT : cellptr->Height;
    if ((!bridge && cellptr->Cell_Building() != nullptr) ||
        parasite->Can_Enter_Cell(cellptr, FACING_NONE, level, nullptr, false) != MOVE_OK) {
        cell = Map.Nearby_Location(cell, parasite->TClass->Speed, -1, parasite->TClass->MZone, bridge);
        if (cell == CELL_NONE) {
            return false;
        }
        bridge = bridge && Map[cell].IsUnderBridge;
        parasite->IsOnBridge = bridge;
    }

    Coord coord = Map[cell].Center_Coord();
    coord.Z = Map.Get_Height_GL(coord) + (bridge ? BRIDGE_LEPTON_HEIGHT : 0);

    ScenarioInit++;
    const bool placed = parasite->Unlimbo(coord, Dir256(Random_Pick(0, 255)));
    ScenarioInit--;
    return placed;
}


/**
 *  The parasite comes out. "forced" if the victim still lives: it then needs
 *  some time before it can jump again.
 */
void ParasiteClass::Leave(FootClass *parasite, bool forced)
{
    TechnoClassExtension *ext = Ext(parasite);
    const WeaponTypeClass *weapon = Weapon_Of(parasite);

    if (!Put_On_Map(parasite)) {
        Destroy(parasite);
        return;
    }

    ext->IsParasiting = false;
    if (forced && weapon != nullptr) {
        parasite->Arm = weapon->ROF * 3;
    }

    parasite->Assign_Target(nullptr);
    parasite->Assign_Destination(nullptr);
    if (Session.Type != GAME_NORMAL && !parasite->House->Is_Human_Player() && !parasite->House->Class->IsMultiplayPassive) {
        parasite->Assign_Mission(MISSION_HUNT);
    } else {
        parasite->Enter_Idle_Mode();
    }
    parasite->Look();

    if (ext->IsParasiteReselected && parasite->House->Is_Player_Control()) {
        parasite->Select();
    }
    ext->IsParasiteReselected = false;
}


/**
 *  The parasite dies inside of its victim.
 */
void ParasiteClass::Destroy(FootClass *parasite)
{
    TechnoClassExtension *ext = Ext(parasite);
    ext->IsParasiting = false;
    ext->ParasiteVictim = nullptr;

    parasite->PositionCoord = ext->ParasiteCoord;
    parasite->Death_Announcement(nullptr);
    parasite->Strength = 0;
    parasite->Delete_Me();
}


/**
 *  Once per frame: parasites jump in, bite and come out.
 */
void ParasiteClass::Update_All()
{
    for (int index = Technos.Count() - 1; index >= 0; --index) {
        if (index >= Technos.Count()) {
            continue;
        }
        TechnoClass *techno = Technos[index];
        if (techno == nullptr || !techno->IsActive || !techno->Is_Foot()) {
            continue;
        }

        TechnoClassExtension *ext = Ext(techno);

        /**
         *  A victim that left the map, for example on a Carryall, loses its
         *  parasite.
         */
        if (ext->Parasite != nullptr && Ext(ext->Parasite)->ParasiteVictim != techno) {
            ext->Parasite = nullptr;
        }

        if (!ext->IsParasiting) {
            continue;
        }
        FootClass *parasite = static_cast<FootClass *>(techno);
        TechnoClass *victim = ext->ParasiteVictim;

        /**
         *  It hit its target and is on its way.
         */
        if (!parasite->IsInLimbo) {
            const bool dying = parasite->Strength <= 0;
            if (dying || (!ext->IsParasiteLeaping && (!Can_Reach(parasite, victim) || !Start_Leap(parasite)))) {
                if (victim != nullptr) {
                    Ext(victim)->Parasite = nullptr;
                }
                ext->ParasiteVictim = nullptr;
                ext->IsParasiting = false;
                continue;
            }
            if (!Can_Reach(parasite, victim) || ext->ParasiteExpel != EXPEL_NONE) {
                Stop_Leap(parasite);
                continue;
            }
            if (!Leap(parasite)) {
                continue;
            }
            Enter(parasite);
        }

        if (parasite->House->IsDefeated) {
            ext->ParasiteExpel = EXPEL_KILL;
        }

        bool forced = false;
        if (Is_Alive(victim)) {
            ext->ParasiteCoord = victim->PositionCoord;

            if (Ext(victim)->IronCurtainTimer > 0) {
                ext->ParasiteExpel = EXPEL_KILL;
            }

            if (ext->ParasiteExpel == EXPEL_NONE) {
                if (Frame < ext->ParasiteBiteFrame) {
                    continue;
                }
                Bite(parasite, static_cast<FootClass *>(victim));

                /**
                 *  The pointer is empty now if the victim is gone.
                 */
                victim = ext->ParasiteVictim;
                if (Is_Alive(victim)) {
                    continue;
                }
            } else {
                forced = true;
            }
        }

        /**
         *  The victim is gone, or the parasite has to leave.
         */
        const bool dies = ext->ParasiteExpel == EXPEL_KILL || Frame < ext->ParasiteSuppressFrame;
        if (victim != nullptr) {
            const WeaponTypeClass *weapon = Weapon_Of(parasite);
            const int paralyzes = weapon != nullptr ? Extension::Fetch(weapon->WarheadPtr)->Paralyzes : 0;
            if (victim->EMPFramesRemaining > 1 && victim->EMPFramesRemaining <= paralyzes) {
                victim->EMPFramesRemaining = 1;
            }
            Ext(victim)->Parasite = nullptr;
        }
        ext->ParasiteVictim = nullptr;

        DEV_DEBUG_INFO("Parasite: \"{}\" {} at frame {}.\n", parasite->TClass->Name(), dies ? "is destroyed" : "comes out", Frame);

        if (dies) {
            Destroy(parasite);
        } else {
            Leave(parasite, forced);
        }
    }
}
