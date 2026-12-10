/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  New super weapon type "LightningStorm": a storm over the target
 *          area that strikes the target cell and random cells around it for
 *          a while (Red Alert 2 Weather Control Device).
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "swtype_lightningstorm.h"

#include "anim.h"
#include "animtype.h"
#include "building.h"
#include "cell.h"
#include "combat.h"
#include "extension.h"
#include "house.h"
#include "laserdraw.h"
#include "lightsource.h"
#include "mouse.h"
#include "rules.h"
#include "scenario.h"
#include "super.h"
#include "superext.h"
#include "supertype.h"
#include "supertypeext.h"
#include "techno.h"
#include "tibsun_globals.h"
#include "tibsun_inline.h"
#include "voc.h"
#include "warheadtype.h"

#include <algorithm>
#include <cstdlib>
#include <vector>


/**
 *  The radius of the random strikes in cells.
 */
static double Range_Of(const SuperWeaponTypeClass *type)
{
    const SuperWeaponTypeClassExtension *type_ext = (type != nullptr) ? Extension::Fetch(type) : nullptr;
    return (type_ext != nullptr && type_ext->Range > 0.0) ? type_ext->Range : LightningStormSuperWeaponType::DEFAULT_RANGE;
}


/**
 *  Picks one entry of the list with the game's synchronized random numbers.
 */
template<typename T>
static T Random_Entry(const TypeList<T> &list, T none)
{
    if (list.Count() <= 0) {
        return none;
    }
    return list[Scen->RandomNumber(0, list.Count() - 1)];
}


/**
 *  Creates an animation of the storm owned by the house (AltPalette=yes
 *  takes its color).
 */
static void Storm_Anim(const AnimTypeClass *type, const Coord &coord, const HouseClass *house)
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
 *  Draws a bolt down to the coordinate like the Tiberian Sun ion storm does
 *  (IonStorm_Lightning_Strike_At): laser segments from the ground upwards,
 *  each step drifting up to half a cell sideways and rising up to three cell
 *  levels, until Lightning.BoltHeight= is reached. Visual only, so it uses
 *  the non-synchronized random numbers.
 */
static void Draw_Bolt(const SuperWeaponTypeClassExtension *type_ext, const Coord &coord)
{
    static constexpr int SIDE_STEP = CELL_LEPTON_W / 2;
    static constexpr int MAX_SEGMENTS = 512;

    const int top = coord.Z + std::max(type_ext->LightningBoltHeight, 0);
    const int duration = std::max(type_ext->LightningBoltDuration, 1);

    Coord from = coord;
    for (int segment = 0; segment < MAX_SEGMENTS && from.Z < top; ++segment) {
        Coord to = from;
        to.X += Sim_Random_Pick(-SIDE_STEP, SIDE_STEP);
        to.Y += Sim_Random_Pick(-SIDE_STEP, SIDE_STEP);
        to.Z += Sim_Random_Pick(0, LEVEL_LEPTON_H * 3);

        new LaserDrawClass(from, to, 0, true,
            type_ext->LightningBoltColor1, type_ext->LightningBoltColor2, type_ext->LightningBoltColor3,
            duration, true, false, 1.0f, 0.0f);

        from = to;
    }
}


/**
 *  The bolt hits the cell: bolt and explosion animations, sound, damage.
 */
static void Strike(const SuperClass *super, const SuperWeaponTypeClassExtension *type_ext, const Cell &cell)
{
    if (!Map.In_Radar(cell)) {
        return;
    }

    const Coord coord = Map[cell].Center_Coord();

    Storm_Anim(Random_Entry<AnimTypeClass *>(type_ext->LightningBolts, nullptr), coord, super->House);

    if (type_ext->LightningDrawBolt) {
        Draw_Bolt(type_ext, coord);
    }

    const WarheadTypeClass *warhead = (type_ext->LightningWarhead != nullptr) ? type_ext->LightningWarhead : Rule->IonCannonWarhead;
    const int damage = type_ext->LightningDamage;

    const AnimTypeClass *explosion = Random_Entry<AnimTypeClass *>(type_ext->LightningExplosions, nullptr);
    if (explosion == nullptr && warhead != nullptr && damage > 0) {
        explosion = Combat_Anim(damage, warhead, Map[cell].Land_Type(), &coord);
    }
    Storm_Anim(explosion, coord, super->House);

    const VocType sound = Random_Entry<VocType>(type_ext->LightningSounds, VOC_NONE);
    if (sound != VOC_NONE) {
        Static_Sound(sound, coord);
    }

    if (warhead != nullptr && damage > 0) {
        Explosion_Damage(coord, damage, nullptr, warhead, true);
    }
}


/**
 *  A cloud gathers over the cell; the bolt follows after Lightning.StrikeDelay=.
 */
static void Schedule_Strike(const SuperClass *super, SuperClassExtension *super_ext, const SuperWeaponTypeClassExtension *type_ext, const Cell &cell)
{
    if (super_ext->LightningPendingCount >= SuperClassExtension::LIGHTNING_PENDING_MAX) {
        return;
    }

    const Coord coord = Map[cell].Center_Coord() + Coord(0, 0, type_ext->LightningCloudHeight);
    Storm_Anim(Random_Entry<AnimTypeClass *>(type_ext->LightningClouds, nullptr), coord, super->House);

    const int index = super_ext->LightningPendingCount++;
    super_ext->LightningPendingCell[index] = cell;
    super_ext->LightningPendingFrame[index] = Frame + std::max(type_ext->LightningStrikeDelay, 0);
}


/**
 *  Finds a cell for a random strike within range of the target and at
 *  least Lightning.Separation= cells away from the clouds already up.
 */
static bool Scatter_Cell(const SuperClassExtension *super_ext, const SuperWeaponTypeClassExtension *type_ext, double range, Cell &cell)
{
    const int radius = int(range);
    const int separation = std::max(type_ext->LightningSeparation, 0);

    for (int attempt = 0; attempt < LightningStormSuperWeaponType::SCATTER_TRIES; ++attempt) {
        const int dx = Scen->RandomNumber(-radius, radius);
        const int dy = Scen->RandomNumber(-radius, radius);
        if (double(dx * dx + dy * dy) > range * range) {
            continue;
        }

        const Cell candidate(short(super_ext->EffectCell.X + dx), short(super_ext->EffectCell.Y + dy));
        if (!Map.In_Radar(candidate)) {
            continue;
        }

        bool too_close = false;
        for (int index = 0; index < super_ext->LightningPendingCount; ++index) {
            const int sx = candidate.X - super_ext->LightningPendingCell[index].X;
            const int sy = candidate.Y - super_ext->LightningPendingCell[index].Y;
            if (sx * sx + sy * sy < separation * separation) {
                too_close = true;
                break;
            }
        }
        if (too_close) {
            continue;
        }

        cell = candidate;
        return true;
    }

    return false;
}


/**
 *  How dark the storm area is at this frame (positive, 1000 = 1.0): fades in
 *  from firing, holds while the storm lasts, fades out after it.
 */
static int Darkness_At(const SuperClassExtension *super_ext, const SuperWeaponTypeClassExtension *type_ext)
{
    const int darkness = type_ext->LightningDarkness;
    if (darkness <= 0) {
        return 0;
    }

    const long fade_in = std::max(type_ext->LightningDarknessFadeIn, 0);
    const long fade_out = std::max(type_ext->LightningDarknessFadeOut, 0);
    const long since = Frame - super_ext->LightningActivated;

    if (Frame >= super_ext->LightningEnd) {
        const long left = super_ext->LightningEnd + fade_out - Frame;
        if (left <= 0 || fade_out == 0) {
            return 0;
        }
        return int(darkness * left / fade_out);
    }

    if (fade_in > 0 && since < fade_in) {
        return int(darkness * std::max(since, 0L) / fade_in);
    }

    return darkness;
}


/**
 *  Brings the storm's negative light source to the darkness of this frame.
 *  Relighting cells is not cheap, so the light only changes in steps.
 */
static void Update_Darkness(SuperClass *super, SuperClassExtension *super_ext, const SuperWeaponTypeClassExtension *type_ext)
{
    static constexpr int STEP = 20;

    const int intensity = -Darkness_At(super_ext, type_ext);
    const int current = (super_ext->LightningLight != nullptr) ? super_ext->LightningLightIntensity : 0;

    if (intensity == current) {
        return;
    }
    if (intensity != 0 && super_ext->LightningLight != nullptr && std::abs(intensity - current) < STEP) {
        return;
    }

    /**
     *  The tint of a light source is added to the cell's color on its own,
     *  independent of the intensity; it must fade with the darkness, or a
     *  weak dark light would brighten the area.
     */
    const int darkness = std::max(type_ext->LightningDarkness, 1);
    const int red = type_ext->LightningDarknessRed * -intensity / darkness;
    const int green = type_ext->LightningDarknessGreen * -intensity / darkness;
    const int blue = type_ext->LightningDarknessBlue * -intensity / darkness;

    if (super_ext->LightningLight != nullptr) {
        super_ext->LightningLight->Disable();
        if (intensity == 0) {
            delete super_ext->LightningLight;
            super_ext->LightningLight = nullptr;
            super_ext->LightningLightIntensity = 0;
            return;
        }
        super_ext->LightningLight->Intensity = intensity;
        super_ext->LightningLight->RedTint = red;
        super_ext->LightningLight->GreenTint = green;
        super_ext->LightningLight->BlueTint = blue;
        super_ext->LightningLight->Enable();
        super_ext->LightningLightIntensity = intensity;
        return;
    }

    const double range = (type_ext->LightningDarknessRange > 0.0) ? type_ext->LightningDarknessRange : Range_Of(super->Class) + 2.0;
    const int visibility = int(range * CELL_LEPTON_W);

    super_ext->LightningLight = new LightSourceClass(Map[super_ext->EffectCell].Center_Coord(), visibility, intensity, red, green, blue);
    if (super_ext->LightningLight != nullptr) {
        super_ext->LightningLight->Enable();
        super_ext->LightningLightIntensity = intensity;
    }
}


/**
 *  Extra clouds at random cells in range, without a strike.
 */
static void Spawn_Clouds(const SuperClass *super, const SuperClassExtension *super_ext, const SuperWeaponTypeClassExtension *type_ext, double range)
{
    if (type_ext->LightningClouds.Count() <= 0) {
        return;
    }

    const int radius = int(range);
    const int count = std::clamp(type_ext->LightningCloudCount, 0, 32);

    for (int index = 0; index < count; ++index) {
        const int dx = Scen->RandomNumber(-radius, radius);
        const int dy = Scen->RandomNumber(-radius, radius);
        if (double(dx * dx + dy * dy) > range * range) {
            continue;
        }

        const Cell cell(short(super_ext->EffectCell.X + dx), short(super_ext->EffectCell.Y + dy));
        if (!Map.In_Radar(cell)) {
            continue;
        }

        const Coord coord = Map[cell].Center_Coord() + Coord(0, 0, type_ext->LightningCloudHeight);
        Storm_Anim(Random_Entry<AnimTypeClass *>(type_ext->LightningClouds, nullptr), coord, super->House);
    }
}


/**
 *  The target must be a cell on the visible part of the map.
 *
 *  @author: Aftermath
 */
bool LightningStormSuperWeaponType::Can_Fire_At(const SuperWeaponTypeClass *type, const HouseClass *house, const Cell &cell, const ObjectClass *object) const
{
    return house != nullptr && cell != CELL_NONE && Map.In_Radar(cell);
}


/**
 *  Starts the storm over the cell after Lightning.Deferment= frames.
 *
 *  @author: Aftermath
 */
bool LightningStormSuperWeaponType::Activate(SuperClass *super, const Cell &cell, bool player) const
{
    if (super == nullptr || super->House == nullptr || cell == CELL_NONE) {
        return false;
    }

    SuperClassExtension *super_ext = Extension::Fetch(super);
    const SuperWeaponTypeClassExtension *type_ext = Extension::Fetch(super->Class);
    if (super_ext == nullptr || type_ext == nullptr) {
        return false;
    }

    /**
     *  One storm per super weapon at a time.
     */
    if (super_ext->IsEffectActive) {
        return false;
    }

    super_ext->IsEffectActive = true;
    super_ext->EffectCell = cell;
    super_ext->LightningStart = Frame + std::max(type_ext->LightningDeferment, 0);
    super_ext->LightningEnd = super_ext->LightningStart + std::max(type_ext->LightningDuration, 0);
    super_ext->LightningNextHit = super_ext->LightningStart;
    super_ext->LightningNextScatter = super_ext->LightningStart;
    super_ext->LightningNextCloud = Frame;
    super_ext->LightningPendingCount = 0;
    super_ext->LightningActivated = Frame;

    return true;
}


/**
 *  Advances the storm: bolts of the clouds that are due, then new clouds at
 *  the target cell and at random cells while the storm lasts.
 *
 *  @author: Aftermath
 */
void LightningStormSuperWeaponType::Update(SuperClass *super) const
{
    SuperClassExtension *super_ext = Extension::Fetch(super);
    const SuperWeaponTypeClassExtension *type_ext = Extension::Fetch(super->Class);
    if (super_ext == nullptr || type_ext == nullptr || !super_ext->IsEffectActive) {
        return;
    }

    /**
     *  Bolts that are due, in the order their clouds came up.
     */
    int kept = 0;
    for (int index = 0; index < super_ext->LightningPendingCount; ++index) {
        const Cell cell = super_ext->LightningPendingCell[index];
        const long frame = super_ext->LightningPendingFrame[index];
        if (Frame >= frame) {
            Strike(super, type_ext, cell);
        } else {
            super_ext->LightningPendingCell[kept] = cell;
            super_ext->LightningPendingFrame[kept] = frame;
            ++kept;
        }
    }
    super_ext->LightningPendingCount = kept;

    if (Frame >= super_ext->LightningStart && Frame < super_ext->LightningEnd) {

        if (type_ext->LightningHitDelay > 0 && Frame >= super_ext->LightningNextHit) {
            Schedule_Strike(super, super_ext, type_ext, super_ext->EffectCell);
            super_ext->LightningNextHit = Frame + type_ext->LightningHitDelay;
        }

        if (type_ext->LightningScatterDelay > 0 && Frame >= super_ext->LightningNextScatter) {
            Cell cell;
            if (Scatter_Cell(super_ext, type_ext, Range_Of(super->Class), cell)) {
                Schedule_Strike(super, super_ext, type_ext, cell);
            }
            super_ext->LightningNextScatter = Frame + type_ext->LightningScatterDelay;
        }
    }

    /**
     *  Extra clouds without a strike, from firing until the storm ends.
     */
    if (type_ext->LightningCloudDelay > 0 && Frame < super_ext->LightningEnd && Frame >= super_ext->LightningNextCloud) {
        Spawn_Clouds(super, super_ext, type_ext, Range_Of(super->Class));
        super_ext->LightningNextCloud = Frame + type_ext->LightningCloudDelay;
    }

    Update_Darkness(super, super_ext, type_ext);

    if (Frame >= super_ext->LightningEnd && super_ext->LightningPendingCount == 0 && super_ext->LightningLight == nullptr) {
        super_ext->IsEffectActive = false;
    }
}


/**
 *  The AI aims at the enemy building with the most enemy objects around it.
 *
 *  @author: Aftermath
 */
bool LightningStormSuperWeaponType::AI_Choose_Target(SuperClass *super, Cell &cell) const
{
    if (super == nullptr || super->House == nullptr) {
        return false;
    }

    const HouseClass *house = super->House;

    std::vector<TechnoClass *> enemies;
    for (int index = 0; index < Technos.Count(); ++index) {
        TechnoClass *techno = Technos[index];
        if (techno != nullptr && techno->House != nullptr && techno->IsActive && techno->IsDown && !techno->IsInLimbo
            && techno->Strength > 0 && !house->Is_Ally(techno->House)) {
            enemies.push_back(techno);
        }
    }

    /**
     *  Count the enemies close to the center, where the strikes are certain.
     */
    static constexpr int CLUSTER_RADIUS = 4;
    static constexpr size_t MAX_CANDIDATES = 150;

    int best_count = 0;
    Cell best_cell = CELL_NONE;
    size_t candidates = 0;
    for (TechnoClass *candidate : enemies) {
        if (candidate->Fetch_RTTI() != RTTI_BUILDING) {
            continue;
        }
        if (++candidates > MAX_CANDIDATES) {
            break;
        }

        const Cell center = candidate->Get_Cell();
        if (!Map.In_Radar(center)) {
            continue;
        }

        int count = 0;
        for (TechnoClass *techno : enemies) {
            const Cell other = techno->Get_Cell();
            const int dx = other.X - center.X;
            const int dy = other.Y - center.Y;
            if (dx * dx + dy * dy <= CLUSTER_RADIUS * CLUSTER_RADIUS) {
                ++count;
            }
        }

        if (count > best_count) {
            best_count = count;
            best_cell = center;
        }
    }

    if (best_cell == CELL_NONE) {
        return false;
    }

    cell = best_cell;
    return true;
}


/**
 *  The radius of the range circle shown while targeting.
 *
 *  @author: Aftermath
 */
double LightningStormSuperWeaponType::Indicator_Range(const SuperWeaponTypeClass *type) const
{
    return Range_Of(type);
}
