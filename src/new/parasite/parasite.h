/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Aftermath: Parasites (Terror Drone), as in Yuri's Revenge.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/
#pragma once

#include "always.h"
#include "tibsun_defines.h"


class AbstractClass;
class BulletClass;
class FootClass;
class TechnoClass;
class WarheadTypeClass;
class WeaponTypeClass;


/**
 *  Parasites: an object that fires a warhead with "Parasite=yes" jumps into
 *  its target. It flies there in an arc, leaves the map, damages the victim from inside with every
 *  ROF of the weapon and comes out once the victim is destroyed. Repairing
 *  the victim kills it.
 *
 *  Yuri's Revenge has a ParasiteClass object for that. Here parasite and
 *  victim know each other through their extensions, and Update_All does all of
 *  the work once per frame. Nothing is put on or taken off the map in the
 *  middle of the code for firing, damage or repair.
 */
class ParasiteClass
{
public:
    /**
     *  How a parasite has to leave a living victim.
     */
    typedef enum ExpelType {
        EXPEL_NONE,
        EXPEL_OUT,      // Comes out, unless it is suppressed.
        EXPEL_KILL      // Is destroyed.
    } ExpelType;

    static const WeaponTypeClass *Weapon_Of(const TechnoClass *techno, WeaponSlotType *slot = nullptr);
    static bool Can_Infect(const TechnoClass *parasite, const AbstractClass *target);
    static bool Is_Infected(const TechnoClass *techno);

    static bool Bullet_Detonated(BulletClass *bullet);
    static void Victim_Damaged(FootClass *victim, int damage, const WarheadTypeClass *warhead, TechnoClass *source);
    static void Expel(TechnoClass *victim, ExpelType how);
    static void Update_All();

private:
    static bool Start_Leap(FootClass *parasite);
    static bool Leap(FootClass *parasite);
    static void Stop_Leap(FootClass *parasite);
    static void Enter(FootClass *parasite);
    static void Bite(FootClass *parasite, FootClass *victim);
    static void Leave(FootClass *parasite, bool forced);
    static void Destroy(FootClass *parasite);
    static bool Put_On_Map(FootClass *parasite);
};
