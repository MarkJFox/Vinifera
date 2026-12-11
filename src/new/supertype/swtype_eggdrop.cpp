/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  New super weapon type "EggDrop": infantry falls in pods ("eggs")
 *          around the target, like the drop pods of Tiberian Sun but with
 *          its own units, egg graphic and effects per super weapon. The egg
 *          is a ballistic projectile; where it lands, the infantry appears.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "swtype_eggdrop.h"

#include "anim.h"
#include "animtype.h"
#include "bullet.h"
#include "bullettype.h"
#include "cell.h"
#include "debughandler.h"
#include "extension.h"
#include "extension_globals.h"
#include "foot.h"
#include "house.h"
#include "infantry.h"
#include "mouse.h"
#include "rules.h"
#include "scenario.h"
#include "super.h"
#include "superext.h"
#include "supertype.h"
#include "supertypeext.h"
#include "techno.h"
#include "technotype.h"
#include "tibsun_globals.h"
#include "tibsun_inline.h"
#include "vinifera_globals.h"
#include "weapontype.h"
#include "voc.h"

#include <algorithm>
#include <cmath>
#include <vector>


/**
 *  The radius in cells the eggs land in.
 */
static double Range_Of(const SuperWeaponTypeClass *type)
{
    const SuperWeaponTypeClassExtension *type_ext = (type != nullptr) ? Extension::Fetch(type) : nullptr;
    return (type_ext != nullptr && type_ext->Range > 0.0) ? type_ext->Range : EggDropSuperWeaponType::DEFAULT_RANGE;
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


static void Pod_Anim(const AnimTypeClass *type, const Coord &coord, const HouseClass *house)
{
    if (type == nullptr) {
        return;
    }
    AnimClass *anim = new AnimClass(type, coord);
    if (anim != nullptr && house != nullptr) {
        anim->OwnerHouse = HousesType(house->ID);
    }
}


/**
 *  Removes the egg from the list of the super weapon.
 */
static void Remove_Egg(SuperClassExtension *ext, int index)
{
    for (int next = index + 1; next < ext->EggPodCount; ++next) {
        ext->EggPods[next - 1] = ext->EggPods[next];
    }
    --ext->EggPodCount;
}


/**
 *  Drops the egg: its projectile starts Pod.Height= above the target and
 *  comes down at Pod.Angle= degrees from the top of the screen.
 *
 *  The flight is a ballistic arc (projectile with Arcing=yes, no ROT=) that
 *  is computed here so that the egg lands exactly on its cell.
 */
static BulletClass *Drop_Egg(SuperClass *super, const SuperWeaponTypeClassExtension *type_ext, const Cell &target)
{
    const WeaponTypeClass *weapon = super->Class->Weapon;
    if (weapon == nullptr || weapon->Bullet == nullptr) {
        return nullptr;
    }

    /**
     *  No damage from the projectile itself: the landing damage is dealt by
     *  Bullet_Exploded, only to SW.AffectsHouse=.
     */
    BulletClass *bullet = BulletClass::Create_Bullet(
        const_cast<BulletTypeClass *>(weapon->Bullet),
        &Map[target],
        nullptr,
        0,
        const_cast<WarheadTypeClass *>(weapon->WarheadPtr),
        int(weapon->MaxSpeed),
        weapon->ProjectileRange,
        true);

    if (bullet == nullptr) {
        return nullptr;
    }

    bullet->Limbo();

    const Coord impact = Map[target].Center_Coord();
    const double height = double(type_ext->PodHeight);
    const double angle = double(type_ext->PodAngle) * 3.14159265358979 / 180.0;

    /**
     *  From the top of the screen (north is -X/-Y); straight down when that
     *  start would be off the map.
     */
    double horizontal = (type_ext->PodAngle < 90) ? height / std::tan(angle) : 0.0;
    double dx = -horizontal * 0.70710678;
    double dy = -horizontal * 0.70710678;

    Coord start = impact;
    start.X += int(dx);
    start.Y += int(dy);
    if (!Map.In_Radar(start.As_Cell())) {
        horizontal = 0.0;
        dx = 0.0;
        dy = 0.0;
        start = impact;
    }
    start.Z = impact.Z + int(height);

    /**
     *  Flight time from the weapon's Speed=, at most so long that the egg
     *  never rises (velocity.Z <= 0 at the start). The game's flight step is
     *  velocity.Z -= gravity, position += velocity.
     */
    const double gravity = (Rule->Gravity > 0) ? double(Rule->Gravity) : 3.0;
    const double path = std::sqrt(horizontal * horizontal + height * height);
    const int max_frames = std::max(4, int((std::sqrt(1.0 + 8.0 * height / gravity) - 1.0) / 2.0));
    const int frames = std::clamp(int(path / std::max(1.0, double(weapon->MaxSpeed)) + 0.5), 4, max_frames);

    TVelocity3D velocity;
    velocity.field_88 = -dx / frames;
    velocity.field_90 = -dy / frames;
    velocity.field_98 = (-height + gravity * frames * (frames + 1) / 2.0) / frames;

    if (!bullet->Unlimbo(start, velocity)) {
        delete bullet;
        return nullptr;
    }

    /**
     *  The atmosphere entry flash where the egg appears, as at the drop pods.
     */
    const AnimTypeClass *entry = type_ext->IsPodEntryRule ? Rule->AtmosphereEntry : type_ext->PodEntryAnim;
    Pod_Anim(entry, start, super->House);

    /**
     *  The weapon's Report= where the egg appears.
     */
    if (weapon->Sound.Count() > 0) {
        const VocType voc = weapon->Sound[Scen->RandomNumber(0, weapon->Sound.Count() - 1)];
        if (voc != VOC_NONE) {
            Static_Sound(voc, start);
        }
    }

    return bullet;
}


/**
 *  The egg landed at the cell: effects, landing damage and the infantry.
 */
static void Hatch(SuperClass *super, const SuperWeaponTypeClassExtension *type_ext, const SuperClassExtension::EggPodStruct &egg, const Cell &cell)
{
    HouseClass *house = super->House;
    Coord coord = Map[cell].Center_Coord();

    Pod_Anim(type_ext->PodImpactAnim, coord, house);
    Pod_Anim(type_ext->PodMarkAnim, coord, house);

    /**
     *  Landing damage to whoever stands in the cell.
     */
    const WeaponTypeClass *weapon = super->Class->Weapon;
    if (weapon != nullptr && weapon->Attack > 0 && weapon->WarheadPtr != nullptr) {
        ObjectClass *occupier = Map[cell].Cell_Occupier();
        while (occupier != nullptr) {
            ObjectClass *next = occupier->Next;
            if (occupier->Is_Techno()) {
                TechnoClass *techno = static_cast<TechnoClass *>(occupier);
                if (techno->Strength > 0 && techno->IsActive && techno->HeightAGL <= 5 && Affects_House(type_ext->AffectsHouse, house, techno->House)) {
                    int amount = weapon->Attack;
                    techno->Take_Damage(amount, 0, weapon->WarheadPtr, nullptr);
                }
            }
            occupier = next;
        }
    }

    if (egg.Type < 0 || egg.Type >= type_ext->PodTypes.Count()) {
        return;
    }

    const TechnoTypeClass *type = type_ext->PodTypes[egg.Type];
    if (type == nullptr || type->Fetch_RTTI() != RTTI_INFANTRYTYPE) {
        return;
    }

    ++ScenarioInit;
    ObjectClass *object = type->Create_One_Of(house);
    --ScenarioInit;

    if (object == nullptr) {
        return;
    }

    InfantryClass *infantry = static_cast<InfantryClass *>(object);

    switch (type_ext->PodVeterancy) {
        case 1: infantry->Crew.Set_Veteran(true); break;
        case 2: infantry->Crew.Set_Elite(true); break;
        default: break;
    }

    /**
     *  No room in the cell: the nearest free cell, like the drop pods.
     */
    Cell place = cell;
    if (infantry->Can_Enter_Cell(&Map[place]) != MOVE_OK) {
        place = Map.Nearby_Location(cell, SPEED_FOOT, -1, MZONE_INFANTRY);
    }

    if (place == CELL_NONE || !Map.In_Radar(place)) {
        delete infantry;
        return;
    }

    coord = Map[place].Center_Coord();
    coord.Z = Map.Get_Height_GL(coord);

    if (!infantry->Unlimbo(coord, DIR_S)) {
        delete infantry;
        return;
    }

    infantry->Look();

    /**
     *  The computer's infantry goes hunting; the player's waits for orders.
     */
    if (house->Is_Human_Player()) {
        infantry->Enter_Idle_Mode();
    } else {
        infantry->Assign_Mission(MISSION_HUNT);
    }
    infantry->Commence();
}


/**
 *  The target must be a cell on the visible part of the map.
 *
 *  @author: Aftermath
 */
bool EggDropSuperWeaponType::Can_Fire_At(const SuperWeaponTypeClass *type, const HouseClass *house, const Cell &cell, const ObjectClass *object) const
{
    return house != nullptr && cell != CELL_NONE && Map.In_Radar(cell);
}


/**
 *  Picks the eggs: their number, cells around the target and infantry.
 *
 *  @author: Aftermath
 */
bool EggDropSuperWeaponType::Activate(SuperClass *super, const Cell &cell, bool player) const
{
    if (super == nullptr || super->House == nullptr || cell == CELL_NONE) {
        return false;
    }

    SuperClassExtension *ext = Extension::Fetch(super);
    const SuperWeaponTypeClassExtension *type_ext = Extension::Fetch(super->Class);
    if (ext == nullptr || type_ext == nullptr) {
        return false;
    }

    const WeaponTypeClass *weapon = super->Class->Weapon;
    if (weapon == nullptr || weapon->Bullet == nullptr) {
        DEBUG_WARNING("SuperWeaponType \"{}\": Type=EggDrop needs WeaponType= with a Projectile= (the egg).\n", super->Class->Name());
        return false;
    }

    if (weapon->Bullet->ROT > 0 || !weapon->Bullet->IsArcing) {
        DEBUG_WARNING("EggDrop: Projectile \"{}\" of \"{}\" is not ballistic; it needs Arcing=yes and no ROT=.\n", weapon->Bullet->Name(), super->Class->Name());
    }

    /**
     *  Only infantry can hatch.
     */
    std::vector<short> types;
    for (int index = 0; index < type_ext->PodTypes.Count(); ++index) {
        const TechnoTypeClass *type = type_ext->PodTypes[index];
        if (type != nullptr && type->Fetch_RTTI() == RTTI_INFANTRYTYPE) {
            types.push_back(short(index));
        } else if (type != nullptr) {
            DEBUG_WARNING("SuperWeaponType \"{}\": Pod.Types= entry \"{}\" is no infantry and is skipped.\n", super->Class->Name(), type->Name());
        }
    }

    if (types.empty()) {
        DEBUG_WARNING("SuperWeaponType \"{}\": Type=EggDrop needs infantry in Pod.Types=.\n", super->Class->Name());
        return false;
    }

    const int count = Scen->RandomNumber(type_ext->PodMinimum, type_ext->PodMaximum);
    if (count <= 0) {
        return false;
    }

    const double range = Range_Of(super->Class);
    const int bound = int(range);

    std::vector<Cell> used;

    for (int number = 0; number < count; ++number) {

        /**
         *  A random cell in range that no other egg of this strike aims at;
         *  the target itself when none is found.
         */
        Cell aim = cell;
        if (number > 0 && bound > 0) {
            for (int attempt = 0; attempt < 12; ++attempt) {
                const int x = Scen->RandomNumber(-bound, bound);
                const int y = Scen->RandomNumber(-bound, bound);
                if (std::sqrt(double(x * x + y * y)) > range) {
                    continue;
                }
                const Cell candidate(cell.X + x, cell.Y + y);
                if (!Map.In_Radar(candidate) || std::find(used.begin(), used.end(), candidate) != used.end()) {
                    continue;
                }
                aim = candidate;
                break;
            }
        }
        used.push_back(aim);

        if (ext->EggPodCount >= ext->EggPods.Length()) {
            ext->EggPods.Resize(std::max(8, ext->EggPods.Length() * 2));
        }

        SuperClassExtension::EggPodStruct &egg = ext->EggPods[ext->EggPodCount++];
        egg.Bullet = nullptr;
        egg.X = aim.X;
        egg.Y = aim.Y;
        egg.Type = types[Scen->RandomNumber(0, int(types.size()) - 1)];
        egg.ID = ext->EggNextID++;
        egg.DropFrame = Frame + number * type_ext->PodDelay;
    }

    ext->IsEffectActive = true;

    /**
     *  The first egg right away.
     */
    Update(super);

    return true;
}


/**
 *  Drops the eggs when their time has come and forgets those that are lost.
 *
 *  @author: Aftermath
 */
void EggDropSuperWeaponType::Update(SuperClass *super) const
{
    SuperClassExtension *ext = Extension::Fetch(super);
    const SuperWeaponTypeClassExtension *type_ext = Extension::Fetch(super->Class);
    if (ext == nullptr || type_ext == nullptr) {
        return;
    }

    int index = 0;
    while (index < ext->EggPodCount) {
        SuperClassExtension::EggPodStruct &egg = ext->EggPods[index];
        bool lost = false;

        if (egg.Bullet != nullptr) {

            /**
             *  Gone without landing (Bullet_Exploded removes landed eggs).
             */
            lost = !Bullets.Is_Present(egg.Bullet);

        } else if (Frame >= egg.DropFrame) {
            egg.Bullet = Drop_Egg(super, type_ext, Cell(egg.X, egg.Y));
            lost = (egg.Bullet == nullptr);
        }

        if (lost) {
            Remove_Egg(ext, index);
        } else {
            ++index;
        }
    }

    /**
     *  VeinBloom shares the flag, but a super weapon has only one type.
     */
    ext->IsEffectActive = (ext->EggPodCount > 0);
}


/**
 *  The AI drops its eggs onto free cells next to the base of its enemy.
 *
 *  @author: Aftermath
 */
bool EggDropSuperWeaponType::AI_Choose_Target(SuperClass *super, Cell &cell) const
{
    if (super == nullptr || super->House == nullptr || super->House->Enemy == HOUSE_NONE) {
        return false;
    }

    const HouseClass *enemy = Houses[super->House->Enemy];
    if (enemy == nullptr || enemy->IsDefeated || enemy->Center == COORD_NONE) {
        return false;
    }

    const Cell target = Map.Nearby_Location(enemy->Center.As_Cell(), SPEED_FOOT, -1, MZONE_INFANTRY);
    if (target == CELL_NONE || !Can_Fire_At(super->Class, super->House, target, nullptr)) {
        return false;
    }

    cell = target;
    return true;
}


/**
 *  The radius of the range circle shown while targeting.
 *
 *  @author: Aftermath
 */
double EggDropSuperWeaponType::Indicator_Range(const SuperWeaponTypeClass *type) const
{
    return Range_Of(type);
}


/**
 *  An egg landed: its infantry appears there.
 *
 *  @author: Aftermath
 */
void EggDropSuperWeaponType::Bullet_Exploded(BulletClass *bullet)
{
    if (bullet == nullptr) {
        return;
    }

    for (int index = 0; index < SuperExtensions.Count(); ++index) {
        SuperClassExtension *ext = SuperExtensions[index];
        if (ext == nullptr || ext->EggPodCount <= 0) {
            continue;
        }

        for (int egg_index = 0; egg_index < ext->EggPodCount; ++egg_index) {
            if (ext->EggPods[egg_index].Bullet != bullet) {
                continue;
            }

            const SuperClassExtension::EggPodStruct egg = ext->EggPods[egg_index];
            Remove_Egg(ext, egg_index);

            SuperClass *super = ext->This();
            const SuperWeaponTypeClassExtension *type_ext = (super != nullptr) ? Extension::Fetch(super->Class) : nullptr;
            if (type_ext == nullptr || super->House == nullptr) {
                return;
            }

            Cell cell = bullet->Get_Coord().As_Cell();
            if (!Map.In_Radar(cell)) {
                cell = Cell(egg.X, egg.Y);
            }

            Hatch(const_cast<SuperClass *>(super), type_ext, egg, cell);
            return;
        }
    }
}
