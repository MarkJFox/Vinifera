/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Framework for new super weapon types (Type= values beyond the
 *          seven types hard coded in Tiberian Sun).
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "newsupertype.h"
#include "anim.h"
#include "animext.h"
#include "cell.h"
#include "house.h"
#include "housetype.h"
#include "mouse.h"
#include "super.h"

#include "asserthandler.h"
#include "debughandler.h"
#include "tibsun_globals.h"
#include "extension.h"
#include "supertype.h"
#include "supertypeext.h"
#include "swtype_reveal.h"
#include "swtype_spyplane.h"
#include "swtype_paradrop.h"
#include "swtype_parabomb.h"
#include "swtype_ironcurtain.h"
#include "swtype_lightningstorm.h"
#include "swtype_mutator.h"
#include "swtype_forceshield.h"
#include "swtype_dominator.h"
#include "swtype_chrono.h"
#include "swtype_veinbloom.h"
#include "swtype_eggdrop.h"
#include "swtype_fiendswarm.h"

#include <cstring>


/**
 *  The registry of all new super weapon types.
 *
 *  The registry is built on first use. New types are appended to the end of
 *  the list below; existing entries must keep their position because the
 *  index is stored in save games.
 *
 *  @author: Aftermath
 */
std::vector<std::unique_ptr<NewSuperWeaponType>> &NewSuperWeaponType::Registry()
{
    static std::vector<std::unique_ptr<NewSuperWeaponType>> registry = []() {
        std::vector<std::unique_ptr<NewSuperWeaponType>> types;

        /**
         *  Register new super weapon types here. Append only, never reorder:
         *  the index is part of save games.
         */
        types.emplace_back(std::make_unique<PsychicRevealSuperWeaponType>());   // 0
        types.emplace_back(std::make_unique<SpyPlaneSuperWeaponType>());        // 1
        types.emplace_back(std::make_unique<ParaDropSuperWeaponType>());        // 2
        types.emplace_back(std::make_unique<ParaBombSuperWeaponType>());        // 3
        types.emplace_back(std::make_unique<IronCurtainSuperWeaponType>());     // 4
        types.emplace_back(std::make_unique<LightningStormSuperWeaponType>());  // 5
        types.emplace_back(std::make_unique<GeneticMutatorSuperWeaponType>());  // 6
        types.emplace_back(std::make_unique<ForceShieldSuperWeaponType>());     // 7
        types.emplace_back(std::make_unique<PsychicDominatorSuperWeaponType>()); // 8
        types.emplace_back(std::make_unique<ChronoSphereSuperWeaponType>());     // 9
        types.emplace_back(std::make_unique<VeinBloomSuperWeaponType>());        // 10
        types.emplace_back(std::make_unique<EggDropSuperWeaponType>());          // 11
        types.emplace_back(std::make_unique<FiendSwarmSuperWeaponType>());       // 12

        for (const auto &type : types) {
            ASSERT_FATAL_PRINT(!Is_Original_Type_Name(type->Type_Name()), "New super weapon type \"{}\" collides with an original type!", type->Type_Name());
        }

        return types;
    }();

    return registry;
}


/**
 *  Is the name one of the seven original Type= values?
 *
 *  @author: Aftermath
 */
bool NewSuperWeaponType::Is_Original_Type_Name(const char *name)
{
    /**
     *  Same table and order as the original Special_From_Name().
     */
    static const char * const _names[SUPER_COUNT] = {
        "MultiMissile",
        "EMPulse",
        "Firestorm",
        "IonCannon",
        "HunterSeeker",
        "ChemMissile",
        "DropPod"
    };

    if (name == nullptr) {
        return false;
    }

    for (const char *original : _names) {
        if (!strcasecmp(original, name)) {
            return true;
        }
    }

    return false;
}


/**
 *  Returns the index of the new super weapon type with this Type= name.
 *
 *  @author: Aftermath
 */
NewSuperWeaponTypeIndex NewSuperWeaponType::From_Name(const char *name)
{
    if (name == nullptr || *name == '\0') {
        return NEW_SUPER_NONE;
    }

    const auto &registry = Registry();
    for (int index = 0; index < int(registry.size()); ++index) {
        if (!strcasecmp(registry[index]->Type_Name(), name)) {
            return index;
        }
    }

    return NEW_SUPER_NONE;
}


/**
 *  Returns the new super weapon type for the index, or nullptr.
 *
 *  @author: Aftermath
 */
const NewSuperWeaponType *NewSuperWeaponType::Get(NewSuperWeaponTypeIndex index)
{
    const auto &registry = Registry();
    if (index < 0 || index >= int(registry.size())) {
        return nullptr;
    }

    return registry[index].get();
}


/**
 *  Returns the new super weapon type a SuperWeaponType uses, or nullptr if it
 *  uses one of the original types.
 *
 *  @author: Aftermath
 */
const NewSuperWeaponType *NewSuperWeaponType::For(const SuperWeaponTypeClass *type)
{
    if (type == nullptr) {
        return nullptr;
    }

    const SuperWeaponTypeClassExtension *type_ext = Extension::Fetch(type);
    if (type_ext == nullptr) {
        return nullptr;
    }

    return Get(type_ext->NewType);
}


/**
 *  Returns the number of registered new super weapon types.
 *
 *  @author: Aftermath
 */
int NewSuperWeaponType::Count()
{
    return int(Registry().size());
}


/**
 *  SW.Animation= plays at the target cell, on the ground (or bridge) plus
 *  SW.AnimationHeight=.
 *
 *  @author: Aftermath
 */
void NewSuperWeaponType::Play_Animation(const SuperClass *super, const Cell &cell)
{
    if (super == nullptr || super->House == nullptr || cell == CELL_NONE) {
        return;
    }

    const SuperWeaponTypeClassExtension *type_ext = Extension::Fetch(super->Class);
    if (type_ext == nullptr || type_ext->Animation == nullptr) {
        return;
    }

    const Coord coord = Map[cell].Center_Coord() + Coord(0, 0, type_ext->AnimationHeight);
    AnimClass *anim = new AnimClass(type_ext->Animation, coord);

    /**
     *  The owner gives AltPalette=yes its house color.
     */
    if (anim != nullptr) {
        anim->OwnerHouse = HousesType(super->House->ID);

        /**
         *  SW.AnimationVisibility= hides it from some players. It still
         *  exists on every client, see AnimClassExtension::Is_Visible_To_Player.
         */
        AnimClassExtension *anim_ext = Extension::Fetch(anim);
        if (anim_ext != nullptr) {
            anim_ext->Visibility = type_ext->AnimationVisibility;
            anim_ext->VisibilityHouse = HousesType(super->House->ID);
        }
    }
}


/**
 *  The SuperClass of the house that a trigger action fires.
 *
 *  @author: Aftermath
 */
SuperClass *NewSuperWeaponType::Find_For_House(HouseClass *house, const char *type_name)
{
    if (house == nullptr || type_name == nullptr) {
        return nullptr;
    }

    const SuperWeaponTypeClass *swtype = nullptr;

    for (int i = 0; swtype == nullptr && i < SuperWeaponTypes.Count(); ++i) {
        const NewSuperWeaponType *new_type = For(SuperWeaponTypes[i]);
        if (new_type != nullptr && std::strcmp(new_type->Type_Name(), type_name) == 0) {
            swtype = SuperWeaponTypes[i];
        }
    }

    if (swtype == nullptr) {
        DEBUG_WARNING("Trigger action: there is no super weapon with Type={}.\n", type_name);
        return nullptr;
    }

    if (swtype->HeapID < 0 || swtype->HeapID >= house->SuperWeapon.Count()) {
        return nullptr;
    }

    return house->SuperWeapon[swtype->HeapID];
}
