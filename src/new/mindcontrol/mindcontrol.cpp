/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Aftermath: Mind control, as in Yuri's Revenge.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "always.h"

#include "mindcontrol.h"

#include "anim.h"
#include "building.h"
#include "buildingtype.h"
#include "bullet.h"
#include "extension.h"
#include "foot.h"
#include "house.h"
#include "housetype.h"
#include "infantry.h"
#include "mouse.h"
#include "particlesys.h"
#include "rules.h"
#include "rulesext.h"
#include "slavemanager.h"
#include "surface.h"
#include "tactical.h"
#include "tag.h"
#include "team.h"
#include "techno.h"
#include "technoext.h"
#include "technotype.h"
#include "technotypeext.h"
#include "tibsun_globals.h"
#include "tibsun_inline.h"
#include "unit.h"
#include "voc.h"
#include "warheadtype.h"
#include "warheadtypeext.h"
#include "weapontype.h"
#include "weapontypeext.h"

#include <algorithm>
#include <cmath>
#include <vector>


/**
 *  The passive house that gets the units of a defeated player.
 */
static HouseClass *Find_Neutral_House()
{
    for (int index = 0; index < Houses.Count(); ++index) {
        if (Houses[index]->Class->IsMultiplayPassive && !Houses[index]->IsDefeated) {
            return Houses[index];
        }
    }
    return nullptr;
}


/**
 *  Gives an object to another house.
 */
static bool Change_Owner(TechnoClass *techno, HouseClass *house)
{
    if (techno->IsSelected && techno->House == PlayerPtr) {
        techno->Unselect();
    }

    /**
     *  A unit in a dock (refinery, repair bay) leaves it. A new unit still in
     *  its factory keeps the contact it needs to get out.
     */
    if (techno->Is_Foot() && techno->In_Radio_Contact()) {
        TechnoClass *contact = techno->Contact_With_Whom();
        if (contact->RTTI != RTTI_BUILDING || !static_cast<BuildingClass *>(contact)->Class->IsWeaponsFactory) {
            techno->Transmit_Message(RADIO_OVER_OUT);
        }
    }

    return techno->Captured(house);
}


/**
 *  The weapon of this object that takes control of others, or nullptr.
 */
const WeaponTypeClass *MindControlClass::Weapon_Of(const TechnoClass *techno, WeaponSlotType *slot)
{
    for (WeaponSlotType which : { WEAPON_SLOT_PRIMARY, WEAPON_SLOT_SECONDARY }) {
        const WeaponInfoStruct *info = techno->Get_Weapon(which);
        const WeaponTypeClass *weapon = info != nullptr ? info->Weapon : nullptr;
        if (weapon != nullptr && weapon->WarheadPtr != nullptr && Extension::Fetch(weapon->WarheadPtr)->IsMindControl) {
            if (slot != nullptr) {
                *slot = which;
            }
            return weapon;
        }
    }
    return nullptr;
}


/**
 *  How many objects can this one control? The damage of the weapon, as in
 *  Yuri's Revenge.
 */
int MindControlClass::Max_Count(const TechnoClass *controller)
{
    const WeaponTypeClass *weapon = Weapon_Of(controller);
    return weapon != nullptr ? std::max(weapon->Attack, 1) : 0;
}


/**
 *  How many objects does this one control?
 */
int MindControlClass::Count(const TechnoClass *controller)
{
    int count = 0;
    for (int index = 0; index < Technos.Count(); ++index) {
        const TechnoClassExtension *ext = Extension::Fetch(Technos[index]);
        if (ext->IsMindControlled && ext->MindController == controller) {
            ++count;
        }
    }
    return count;
}


/**
 *  Has this controller no room for another object? Always no with
 *  InfiniteMindControl=yes.
 */
bool MindControlClass::Is_Full(const TechnoClass *controller)
{
    const WeaponTypeClass *weapon = Weapon_Of(controller);
    if (weapon == nullptr || Extension::Fetch(weapon)->IsInfiniteMindControl) {
        return false;
    }
    return Count(controller) >= std::max(weapon->Attack, 1);
}


/**
 *  Does this controller hold more objects than it can bear? "flash" is set
 *  shortly after it took damage from that.
 */
bool MindControlClass::Is_Overloading(const TechnoClass *controller, bool &flash)
{
    const WeaponTypeClass *weapon = Weapon_Of(controller);
    if (weapon == nullptr || !Extension::Fetch(weapon)->IsInfiniteMindControl || Count(controller) <= std::max(weapon->Attack, 1)) {
        return false;
    }
    flash = Frame < Extension::Fetch(controller)->MindOverloadPipFrame;
    return true;
}


/**
 *  Can the controller take over this target?
 */
bool MindControlClass::Can_Capture(const TechnoClass *controller, const AbstractClass *target)
{
    const WeaponTypeClass *weapon = Weapon_Of(controller);
    if (weapon == nullptr || target == nullptr || !Is_Target_Techno(const_cast<AbstractClass *>(target))) {
        return false;
    }

    const TechnoClass *techno = static_cast<const TechnoClass *>(target);
    if (techno == controller || !techno->IsActive || techno->IsInLimbo || techno->Strength <= 0 || techno->IsFalling || techno->IsSinking) {
        return false;
    }
    if (techno->House == nullptr || techno->House == controller->House) {
        return false;
    }
    if (Extension::Fetch(techno->TClass)->IsImmuneToMindControl) {
        return false;
    }
    if (techno->RTTI == RTTI_UNIT && static_cast<const UnitClass *>(techno)->DeathCounter >= 0) {
        return false;
    }

    const TechnoClassExtension *ext = Extension::Fetch(techno);
    if (ext->IsMindControlled || ext->IsMagnetLifted || ext->IronCurtainTimer > 0 || ext->SpawnOwner != nullptr) {
        return false;
    }
    if (techno->CurrentMission == MISSION_CONSTRUCTION || techno->CurrentMission == MISSION_DECONSTRUCTION) {
        return false;
    }

    /**
     *  Slaves and spawned aircraft belong to their manager.
     */
    if (techno->RTTI == RTTI_INFANTRY && SlaveManagerClass::Is_Slave(static_cast<const InfantryClass *>(techno))) {
        return false;
    }

    /**
     *  A controller with a single slot swaps its victim for the new one.
     */
    return Extension::Fetch(weapon)->IsInfiniteMindControl || weapon->Attack <= 1 || Count(controller) < weapon->Attack;
}


/**
 *  Can this object enter a transport? Not while it is controlled or controls
 *  others, as in Yuri's Revenge.
 */
bool MindControlClass::Is_Loadable(const TechnoClass *passenger)
{
    if (Extension::Fetch(passenger)->IsMindControlled) {
        return false;
    }
    return Weapon_Of(passenger) == nullptr || Count(passenger) == 0;
}


/**
 *  A projectile hit something. Returns true if it is a mind control
 *  projectile, which does no damage.
 */
bool MindControlClass::Bullet_Detonated(BulletClass *bullet)
{
    if (!Extension::Fetch(bullet->Warhead)->IsMindControl) {
        return false;
    }

    TechnoClass *source = bullet->Payback;
    if (source == nullptr || !source->IsActive || source->IsInLimbo || source->Strength <= 0 ||
        bullet->TarCom == nullptr || !Is_Target_Techno(bullet->TarCom)) {
        return true;
    }

    TechnoClass *victim = static_cast<TechnoClass *>(bullet->TarCom);
    if (!Can_Capture(source, victim)) {
        return true;
    }

    /**
     *  This counts as an attack for the triggers of the target.
     */
    if (victim->Tag != nullptr) {
        victim->Tag->Spring(TEVENT_ATTACKED, victim, CELL_NONE, false, source);
        if (!Can_Capture(source, victim)) {
            return true;
        }
    }

    const bool audible = source->House->Is_Player_Control() || victim->House->Is_Player_Control();
    if (Capture(source, victim) && audible && RuleExtension->YuriMindControlSound != VOC_NONE) {
        Static_Sound(RuleExtension->YuriMindControlSound, victim->Center_Coord());
    }
    return true;
}


/**
 *  The controller takes over the victim.
 */
bool MindControlClass::Capture(TechnoClass *controller, TechnoClass *victim)
{
    if (!Can_Capture(controller, victim)) {
        return false;
    }

    /**
     *  With a single slot, the previous victim is set free.
     */
    const WeaponTypeClass *weapon = Weapon_Of(controller);
    if (!Extension::Fetch(weapon)->IsInfiniteMindControl && weapon->Attack <= 1) {
        for (int index = Technos.Count() - 1; index >= 0; --index) {
            const TechnoClassExtension *ext = Extension::Fetch(Technos[index]);
            if (ext->IsMindControlled && ext->MindController == controller) {
                Release(Technos[index]);
            }
        }
    }

    HouseClass *original = victim->House;
    if (!Change_Owner(victim, controller->House)) {
        return false;
    }

    TechnoClassExtension *ext = Extension::Fetch(victim);
    ext->IsMindControlled = true;
    ext->MindController = controller;
    ext->MindControlHouse = controller->House;
    ext->MindControlOriginalHouse = original;
    ext->MindControlLinkFrame = Frame + RuleExtension->MindControlAttackLineFrames;

    if (controller->TarCom == victim) {
        controller->Assign_Target(nullptr);
    }

    Decide_Fate(victim, controller);
    Update_Ring(victim);
    return true;
}


/**
 *  Forgets the control without changing the owner.
 */
void MindControlClass::Unlink(TechnoClass *victim)
{
    Remove_Ring(victim);

    TechnoClassExtension *ext = Extension::Fetch(victim);
    ext->IsMindControlled = false;
    ext->MindController = nullptr;
    ext->MindControlHouse = nullptr;
    ext->MindControlOriginalHouse = nullptr;
    ext->MindControlLinkFrame = 0;
}


/**
 *  The victim returns to its original owner, or to a neutral house if that
 *  one is defeated.
 */
void MindControlClass::Release(TechnoClass *victim)
{
    TechnoClassExtension *ext = Extension::Fetch(victim);
    if (!ext->IsMindControlled) {
        return;
    }

    HouseClass *owner = ext->MindControlOriginalHouse;
    if (owner == nullptr || owner->IsDefeated) {
        HouseClass *neutral = Find_Neutral_House();
        if (neutral != nullptr) {
            owner = neutral;
        }
    }

    Unlink(victim);

    if (owner == nullptr || !victim->IsActive || victim->Strength <= 0) {
        return;
    }

    VocType sound = Extension::Fetch(victim->TClass)->MindClearedSound;
    if (sound == VOC_NONE) {
        sound = RuleExtension->MindClearedSound;
    }
    if (sound != VOC_NONE && !victim->IsInLimbo) {
        Static_Sound(sound, victim->Center_Coord());
    }

    if (Change_Owner(victim, owner)) {
        Decide_Fate(victim, nullptr);
    }
}


/**
 *  Everything the house controls goes back; it is about to be destroyed.
 */
void MindControlClass::Release_All_Of(HouseClass *house)
{
    for (int index = Technos.Count() - 1; index >= 0; --index) {
        const TechnoClassExtension *ext = Extension::Fetch(Technos[index]);
        if (ext->IsMindControlled && ext->MindControlHouse == house && Technos[index]->House == house) {
            Release(Technos[index]);
        }
    }
}


/**
 *  A controlled vehicle deploys into a building or back: the new object is
 *  controlled as well.
 */
void MindControlClass::Transfer(TechnoClass *from, TechnoClass *to)
{
    if (from == nullptr || to == nullptr) {
        return;
    }

    TechnoClassExtension *from_ext = Extension::Fetch(from);
    if (!from_ext->IsMindControlled) {
        return;
    }

    TechnoClassExtension *to_ext = Extension::Fetch(to);
    to_ext->IsMindControlled = true;
    to_ext->MindController = from_ext->MindController;
    to_ext->MindControlHouse = from_ext->MindControlHouse;
    to_ext->MindControlOriginalHouse = from_ext->MindControlOriginalHouse;
    to_ext->MindControlLinkFrame = 0;

    Unlink(from);
}


/**
 *  Removes the animation above a controlled object.
 */
void MindControlClass::Remove_Ring(TechnoClass *victim)
{
    TechnoClassExtension *ext = Extension::Fetch(victim);
    AnimClass *ring = ext->MindControlRing;
    ext->MindControlRing = nullptr;

    /**
     *  With IsToDelete the game already removes it.
     */
    if (ring != nullptr && !ring->IsToDelete) {
        ring->IsToDelete = true;
    }
}


/**
 *  Shows the animation above a controlled object while the object is visible.
 */
void MindControlClass::Update_Ring(TechnoClass *victim)
{
    TechnoClassExtension *ext = Extension::Fetch(victim);

    if (ext->MindControlRing != nullptr && ext->MindControlRing->IsToDelete) {
        ext->MindControlRing = nullptr;
    }

    if (victim->IsInLimbo || !victim->IsDown || victim->Cloak != UNCLOAKED || victim->HeightAGL < -20) {
        Remove_Ring(victim);
        return;
    }

    const AnimTypeClass *type = RuleExtension->ControlledAnimationType;
    if (type == nullptr || ext->MindControlRing != nullptr) {
        return;
    }

    Coord coord = victim->Center_Coord();
    int zadjust = 0;
    if (victim->RTTI == RTTI_BUILDING) {
        coord.Z += static_cast<BuildingClass *>(victim)->Class->ZHeight * LEVEL_LEPTON_H;
        zadjust = -1024;
    } else {
        coord.Z += Extension::Fetch(victim->TClass)->MindControlRingOffset;
    }

    AnimClass *ring = new AnimClass(type, coord, 0, 1, 0x600, zadjust);
    ring->Attach_To(victim);
    ext->MindControlRing = ring;
}


/**
 *  A controller with InfiniteMindControl=yes takes damage if it controls too
 *  many objects.
 */
void MindControlClass::Update_Overload(TechnoClass *controller)
{
    const WeaponTypeClass *weapon = Weapon_Of(controller);
    if (weapon == nullptr || !Extension::Fetch(weapon)->IsInfiniteMindControl) {
        return;
    }

    TechnoClassExtension *ext = Extension::Fetch(controller);
    if (Frame < ext->MindOverloadFrame) {
        return;
    }

    const int stages = std::min({ RuleExtension->OverloadCount.Count(), RuleExtension->OverloadDamage.Count(), RuleExtension->OverloadFrames.Count() });
    if (stages <= 0) {
        return;
    }

    const int count = Count(controller);
    int stage = 0;
    while (stage < stages - 1 && count > RuleExtension->OverloadCount[stage]) {
        ++stage;
    }

    ext->MindOverloadFrame = Frame + std::max(RuleExtension->OverloadFrames[stage], 1);

    int damage = RuleExtension->OverloadDamage[stage];
    if (damage <= 0) {
        ext->IsMindOverloadSoundPlayed = false;
        return;
    }

    ext->MindOverloadPipFrame = Frame + 10;

    const Coord coord = controller->Center_Coord();
    if (!ext->IsMindOverloadSoundPlayed) {
        ext->IsMindOverloadSoundPlayed = true;
        if (RuleExtension->MasterMindOverloadDeathSound != VOC_NONE) {
            Static_Sound(RuleExtension->MasterMindOverloadDeathSound, coord);
        }
    }

    if (Rule->DefaultSparkSystem != nullptr) {
        for (int i = 0; i < 5; ++i) {
            const int x = Sim_Random_Pick(-200, 200);
            const int y = Sim_Random_Pick(-200, 200);
            new ParticleSystemClass(Rule->DefaultSparkSystem, coord + Coord(x, y, 100));
        }
    }

    /**
     *  Last, because this may remove the controller.
     */
    controller->Take_Damage(damage, 0, Rule->C4Warhead, nullptr, false);
}


/**
 *  What a computer player does with a unit it got: its team keeps it if there
 *  is room, otherwise it attacks. "controller" is nullptr when the unit
 *  returned to its owner.
 */
void MindControlClass::Decide_Fate(TechnoClass *victim, TechnoClass *controller)
{
    if (!victim->Is_Foot()) {
        return;
    }

    FootClass *foot = static_cast<FootClass *>(victim);
    if (foot->Team != nullptr) {
        foot->Team->Remove(foot);
    }

    if (victim->House->Is_Human_Player() || victim->House->Class->IsMultiplayPassive) {
        return;
    }

    /**
     *  Percentages, as in Yuri's Revenge: join the team, grinder, bio reactor,
     *  hunt, do nothing. There is no grinder and no bio reactor here; those
     *  two hunt.
     */
    enum { DECISION_TEAM = 0, DECISION_NOTHING = 4 };

    int decision = DECISION_TEAM;
    if (controller != nullptr) {
        const TypeList<int> &list = RuleExtension->AICaptureNormal;
        const int roll = Sim_Random_Pick(1, 100);
        int sum = 0;
        for (decision = 0; decision < DECISION_NOTHING; ++decision) {
            sum += decision < list.Count() ? list[decision] : 0;
            if (roll <= sum) {
                break;
            }
        }
    }

    if (decision == DECISION_NOTHING) {
        return;
    }

    if (decision == DECISION_TEAM && controller != nullptr && controller->Is_Foot()) {
        TeamClass *team = static_cast<FootClass *>(controller)->Team;
        if (team != nullptr && team->Add(foot)) {
            return;
        }
    }

    /**
     *  Harvesters and other unarmed units go on with their own work.
     */
    if (victim->Is_Weapon_Equipped()) {
        victim->Assign_Mission(MISSION_HUNT);
    }
}


/**
 *  Once per frame: ends every control that no longer holds.
 */
void MindControlClass::Update_All()
{
    std::vector<TechnoClass *> controllers;

    for (int index = Technos.Count() - 1; index >= 0; --index) {
        TechnoClass *victim = Technos[index];
        TechnoClassExtension *ext = Extension::Fetch(victim);
        if (!ext->IsMindControlled) {
            continue;
        }

        if (!victim->IsActive || victim->Strength <= 0) {
            Unlink(victim);
            continue;
        }

        /**
         *  Somebody else took it over (engineer, trigger, Psychic Dominator):
         *  it stays with the new owner.
         */
        if (victim->House != ext->MindControlHouse) {
            Unlink(victim);
            continue;
        }

        /**
         *  Objects in a transport or held by a Magnetron wait until they are
         *  back on the ground.
         */
        if (victim->IsInLimbo || ext->IsMagnetLifted || victim->IsFalling) {
            Remove_Ring(victim);
            continue;
        }

        TechnoClass *controller = ext->MindController;
        if (controller == nullptr || !controller->IsActive || controller->IsInLimbo || controller->Strength <= 0 ||
            controller->House != ext->MindControlHouse) {
            Release(victim);
            continue;
        }

        Update_Ring(victim);

        if (std::find(controllers.begin(), controllers.end(), controller) == controllers.end()) {
            controllers.push_back(controller);
        }
    }

    /**
     *  The explosion of one controller may destroy another.
     */
    for (TechnoClass *controller : controllers) {
        if (Technos.Is_Present(controller) && controller->IsActive && controller->Strength > 0) {
            Update_Overload(controller);
        }
    }
}


/**
 *  Draws a curved line between two points on the map; a brighter part runs
 *  from the start to the end.
 */
static void Draw_Link(const Coord &start, const Coord &end, const RGBClass &color)
{
    static constexpr int SEGMENTS = 16;

    const double dx = end.X - start.X;
    const double dy = end.Y - start.Y;
    const double arc = std::min(std::sqrt(dx * dx + dy * dy) / 5.0, 512.0);
    const int bright = (Frame / 2) % SEGMENTS;

    Point2D previous;
    for (int i = 0; i <= SEGMENTS; ++i) {
        const double t = double(i) / SEGMENTS;
        const Coord coord(start.X + int(dx * t), start.Y + int(dy * t),
            start.Z + int((end.Z - start.Z) * t + 4.0 * arc * t * (1.0 - t)));

        Point2D pixel;
        TacticalMap->Coord_To_Pixel(coord, pixel);

        if (i > 0) {
            const int behind = (bright - (i - 1) + SEGMENTS) % SEGMENTS;
            const float alpha = behind == 0 ? 1.0f : (behind == 1 ? 0.8f : 0.5f);
            LogicalSurface->Draw_Line_entry_3C(TacticalRect, previous, pixel, color, -500, -500, false, false, true, false, alpha);
        }
        previous = pixel;
    }
}


/**
 *  Draws the lines between the controllers and their victims: while one of
 *  the two is selected, and shortly after the capture.
 */
void MindControlClass::Draw_Links()
{
    if (PlayerPtr == nullptr) {
        return;
    }

    for (int index = 0; index < Technos.Count(); ++index) {
        TechnoClass *victim = Technos[index];
        const TechnoClassExtension *ext = Extension::Fetch(victim);
        TechnoClass *controller = ext->MindController;
        if (!ext->IsMindControlled || controller == nullptr || victim->IsInLimbo || controller->IsInLimbo) {
            continue;
        }

        if (!controller->IsSelected && !victim->IsSelected && Frame >= ext->MindControlLinkFrame) {
            continue;
        }

        /**
         *  Do not give away what the player can't see.
         */
        if (!controller->House->Is_Player_Control()) {
            if (controller->Visual_Character(false, PlayerPtr) == VISUAL_HIDDEN || Map.Is_Shrouded(controller->Center_Coord()) ||
                Map.Is_Shrouded(victim->Center_Coord())) {
                continue;
            }
        }

        WeaponSlotType slot = WEAPON_SLOT_PRIMARY;
        Weapon_Of(controller, &slot);

        Coord end = victim->Center_Coord();
        end.Z += Extension::Fetch(victim->TClass)->LeptonMindControlOffset;
        Draw_Link(controller->Fire_Coord(slot), end, controller->House->RemapColorRGB);
    }
}
