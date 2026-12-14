/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Framework for new super weapon types (Type= values beyond the
 *          seven types hard coded in Tiberian Sun).
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#pragma once

#include "always.h"
#include "tibsun_defines.h"

#include <memory>
#include <vector>


class AircraftClass;
class HouseClass;
class ObjectClass;
class SuperClass;
class SuperWeaponTypeClass;


/**
 *  Index of a registered new super weapon type. Stored in the
 *  SuperWeaponTypeClassExtension and therefore part of save games and
 *  the CRC, so the registration order below must never change.
 */
typedef int NewSuperWeaponTypeIndex;
static constexpr NewSuperWeaponTypeIndex NEW_SUPER_NONE = -1;


/**
 *  Aftermath: Base class for a new super weapon type.
 *
 *  A SuperWeaponType section selects a new type with "Type=<Type_Name()>".
 *  Such a super weapon keeps the original SuperWeaponTypeClass::Type at
 *  SUPER_NONE, so every original code path (Place, the AI switch, firestorm
 *  and chemical missile checks) falls through without effect. The hooks of
 *  the framework then dispatch to the handler registered here.
 *
 *  A handler holds no per-section state: one instance serves every
 *  SuperWeaponType that uses its Type= name. Per-section options belong in
 *  SuperWeaponTypeClassExtension.
 *
 *  Everything called from Activate() and AI_Choose_Target() runs on every
 *  client of a network game and must be deterministic: never read PlayerPtr
 *  or any other local-only state there, use super->House instead.
 */
class NewSuperWeaponType
{
    public:
        NewSuperWeaponType() = default;
        virtual ~NewSuperWeaponType() = default;

        NewSuperWeaponType(const NewSuperWeaponType &) = delete;
        NewSuperWeaponType &operator=(const NewSuperWeaponType &) = delete;

        /**
         *  The Type= name that selects this handler (case insensitive).
         */
        virtual const char *Type_Name() const = 0;

        /**
         *  Can the given house fire this super weapon at the cell? Used for the
         *  targeting cursor (with the local player) and again before Activate()
         *  (with the owner of the super weapon). Must be deterministic.
         */
        virtual bool Can_Fire_At(const SuperWeaponTypeClass *type, const HouseClass *house, const Cell &cell, const ObjectClass *object) const { return true; }

        /**
         *  Performs the effect of the super weapon. Called from SuperClass::Place
         *  after the targeting checks passed. "cell" is CELL_NONE for super
         *  weapons without an Action= (fired straight from the sidebar).
         *
         *  @return true if the effect was started.
         */
        virtual bool Activate(SuperClass *super, const Cell &cell, bool player) const = 0;

        /**
         *  Lets a computer controlled house pick a target for a ready super
         *  weapon. Return false to keep the weapon (default: the AI never fires
         *  this type).
         */
        virtual bool AI_Choose_Target(SuperClass *super, Cell &cell) const { return false; }

        /**
         *  Advances a timed effect. Called once per game frame (from the
         *  owner's HouseClass::Super_Weapon_Handler) while the super weapon's
         *  SuperClassExtension::IsEffectActive is set; the type clears the
         *  flag when the effect has finished. The effect state lives in
         *  SuperClassExtension (EffectCell, EffectStep, ...) so that it is part
         *  of save games. Must be deterministic.
         */
        virtual void Update(SuperClass *super) const {}

        /**
         *  The radius in cells of the area the effect covers, for the range
         *  circle shown while targeting (local display only). 0 = no circle.
         */
        virtual double Indicator_Range(const SuperWeaponTypeClass *type) const { return 0.0; }

        /**
         *  After the local player fired this super weapon: the super weapon
         *  type index to target with next (e.g. the ChronoSphere asks for its
         *  destination), SUPER_NONE to leave the targeting mode. Local UI only.
         */
        virtual SuperWeaponType Follow_Up_Targeting(SuperClass *super) const { return SUPER_NONE; }

        /**
         *  SuperClass::Place without a target cell (EVENT_SPECIAL_PLACE with
         *  CELL_NONE), sent by the owner to cancel a targeting step that is
         *  already part of the game state (the ChronoSphere's picked area).
         *  Called on every client in the same order.
         *
         *  @return true if handled; the super weapon then keeps its charge.
         */
        virtual bool Cancel_Targeting(SuperClass *super) const { return false; }

        /**
         *  An aircraft sent with SuperWeaponAircraft::Launch reached the
         *  target; afterwards it leaves the map. Called on every client in the
         *  same order.
         */
        virtual void Aircraft_Arrived(AircraftClass *aircraft, const SuperWeaponTypeClass *type, const Cell &target) const {}

    public:
        static NewSuperWeaponTypeIndex From_Name(const char *name);
        static const NewSuperWeaponType *Get(NewSuperWeaponTypeIndex index);
        static const NewSuperWeaponType *For(const SuperWeaponTypeClass *type);
        static int Count();

        /**
         *  Is the name one of the seven original Type= values?
         */
        static bool Is_Original_Type_Name(const char *name);

        /**
         *  Plays SW.Animation= of the super weapon at the target cell (after
         *  a successful Activate()).
         */
        static void Play_Animation(const SuperClass *super, const Cell &cell);

        /**
         *  For trigger actions: the SuperClass of the house for the first
         *  super weapon type that uses the Type= name. nullptr if there is
         *  none.
         */
        static SuperClass *Find_For_House(HouseClass *house, const char *type_name);

    private:
        static std::vector<std::unique_ptr<NewSuperWeaponType>> &Registry();
};
