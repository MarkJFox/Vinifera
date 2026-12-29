/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Aftermath: Mind control, as in Yuri's Revenge.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/
#pragma once

#include "always.h"
#include "tibsun_defines.h"


class AbstractClass;
class BulletClass;
class HouseClass;
class TechnoClass;
class WeaponTypeClass;


/**
 *  Mind control: a warhead with "MindControl=yes" makes its target change
 *  sides instead of damaging it. The target returns to its original owner
 *  once the controller is gone.
 *
 *  Yuri's Revenge keeps a list of the controlled objects at the controller
 *  (CaptureManagerClass). Here every controlled object knows its controller
 *  instead (TechnoClassExtension::MindController), so there is nothing extra
 *  to save. Update_All checks once per frame if a control still holds; this
 *  covers every way a controller or its victim can disappear or change sides.
 */
class MindControlClass
{
public:
    static const WeaponTypeClass *Weapon_Of(const TechnoClass *techno, WeaponSlotType *slot = nullptr);
    static int Max_Count(const TechnoClass *controller);
    static int Count(const TechnoClass *controller);
    static bool Is_Full(const TechnoClass *controller);
    static bool Is_Overloading(const TechnoClass *controller, bool &flash);
    static bool Can_Capture(const TechnoClass *controller, const AbstractClass *target);
    static bool Is_Loadable(const TechnoClass *passenger);

    static bool Bullet_Detonated(BulletClass *bullet);
    static bool Capture(TechnoClass *controller, TechnoClass *victim);
    static void Release(TechnoClass *victim);
    static void Release_All_Of(HouseClass *house);
    static void Transfer(TechnoClass *from, TechnoClass *to);
    static void Update_All();
    static void Draw_Links();

private:
    static void Unlink(TechnoClass *victim);
    static void Update_Ring(TechnoClass *victim);
    static void Remove_Ring(TechnoClass *victim);
    static void Update_Overload(TechnoClass *controller);
    static void Decide_Fate(TechnoClass *victim, TechnoClass *controller);
};
