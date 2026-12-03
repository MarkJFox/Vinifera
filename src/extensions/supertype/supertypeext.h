/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Extended SuperWeaponTypeClass class.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#pragma once

#include "abstracttypeext.h"
#include "animext.h"
#include "newsupertype.h"
#include "supertype.h"
#include "typelist.h"


class BSurface;
class AnimTypeClass;
class AircraftTypeClass;
class TechnoTypeClass;
class WeaponTypeClass;


class DECLSPEC_UUID(UUID_SUPERWEAPONTYPE_EXTENSION)
SuperWeaponTypeClassExtension final : public AbstractTypeClassExtension
{
    public:
        /**
         *  IPersist
         */
        IFACEMETHOD(GetClassID)(CLSID *pClassID);

        /**
         *  IPersistStream
         */
        IFACEMETHOD(Load)(IStream *pStm);
        IFACEMETHOD(Save)(IStream *pStm, BOOL fClearDirty);

    public:
        SuperWeaponTypeClassExtension(const SuperWeaponTypeClass *this_ptr = nullptr);
        SuperWeaponTypeClassExtension(const NoInitClass &noinit);
        virtual ~SuperWeaponTypeClassExtension();

        virtual int Get_Object_Size() const override;
        virtual void Object_CRC(CRCEngine &crc) const override;

        virtual bool Read_INI(CCINIClass &ini) override;

        virtual SuperWeaponTypeClass *This() const override { return reinterpret_cast<SuperWeaponTypeClass *>(AbstractTypeClassExtension::This()); }
        virtual const SuperWeaponTypeClass *This_Const() const override { return reinterpret_cast<const SuperWeaponTypeClass *>(AbstractTypeClassExtension::This_Const()); }
        virtual RTTIType Fetch_RTTI() const override { return RTTI_SUPERWEAPONTYPE; }

    protected:
        /**
         *  These are only to be accessed for save and load operations!
         */
        FixedString<24> SidebarImage;

    public:
        /**
         *  When this super weapon is active, does its recharge timer display
         *  on the tactical view?
         */
        bool IsShowTimer;

        /**
         *  Pointer to the cameo image surface.
         */
        BSurface *CameoImageSurface;

        /**
         *  Action type used for the cursor when the SW is out of range to fire.
         */
        ActionType ActionOutOfRange;

        /**
         *  Vox to speak when a missile SW is launched.
         */
        VoxType VoxMissileLaunched;

        /**
         *  Description for the extended sidebar tooltip.
         */
        char Description[200];

        /**
         *  Aftermath: Palette for the sidebar cameo SHP in place of CAMEO.PAL
         *  ("SidebarPalette=", as in Ares). Empty when not set.
         */
        FixedString<32> SidebarPaletteName;

        /**
         *  Aftermath: Index of the new super weapon type selected with Type=
         *  (see NewSuperWeaponType), or NEW_SUPER_NONE when this super weapon
         *  uses one of the seven original types. While set, the original
         *  SuperWeaponTypeClass::Type is kept at SUPER_NONE.
         */
        NewSuperWeaponTypeIndex NewType;

        /**
         *  Aftermath: Range of the effect in cells ("SW.Range=", as in Ares).
         *  Used by new super weapon types; zero or less means the type's own
         *  default.
         */
        double Range;

        /**
         *  Aftermath: Type=PsychicReveal - game frames between two rings when
         *  the circle grows outwards ("Reveal.Delay="). Zero or less reveals the
         *  whole circle at once.
         */
        int RevealDelay;

        /**
         *  Aftermath: Animation played at the target cell when a super weapon
         *  of a new type fires ("SW.Animation=", as in Ares), and its height
         *  above the ground in leptons ("SW.AnimationHeight=").
         */
        const AnimTypeClass *Animation;
        int AnimationHeight;

        /**
         *  Aftermath: Who sees and hears SW.Animation= ("SW.AnimationVisibility=",
         *  as in Ares): all, owner, allies or enemies.
         */
        AnimVisibilityType AnimationVisibility;

        /**
         *  Aftermath: Type=SpyPlane - the aircraft type and how many of them
         *  fly ("SpyPlane.Type=", "SpyPlane.Count=", as in Ares).
         */
        const AircraftTypeClass *SpyPlaneType;
        int SpyPlaneCount;

        /**
         *  Aftermath: Type=ParaDrop - aircraft and units; when not set, those
         *  of the firing house's side are used ("ParaDrop.Aircraft=",
         *  "ParaDrop.Types=", "ParaDrop.Num=", as in Ares).
         */
        const AircraftTypeClass *ParaDropAircraft;
        TypeList<TechnoTypeClass *> ParaDropTypes;
        TypeList<int> ParaDropNum;

        /**
         *  Aftermath: Type=ParaBomb - the bomber, how many fly, the weapon
         *  whose projectile (Dropping=yes) is dropped, bombs per aircraft and
         *  frames between two bombs ("ParaBomb.Aircraft=", "ParaBomb.Count=",
         *  "ParaBomb.Weapon=", "ParaBomb.Bombs=", "ParaBomb.Delay="; a delay
         *  of 0 uses the aircraft's ParaDrop.Delay=).
         */
        const AircraftTypeClass *ParaBombAircraft;
        int ParaBombCount;
        const WeaponTypeClass *ParaBombWeapon;
        int ParaBombBombs;
        int ParaBombDelay;

        /**
         *  Aftermath: Whose objects the super weapon affects
         *  ("SW.AffectsHouse=", as in Ares): all, owner, allies (with the
         *  owner) or enemies.
         */
        AnimVisibilityType AffectsHouse;

        /**
         *  Aftermath: Type=IronCurtain - frames the objects stay invulnerable
         *  (0 = [General] IronCurtainDuration=) and whether infantry in the
         *  area is killed instead, as in Red Alert 2 ("IronCurtain.Duration=",
         *  "IronCurtain.KillInfantry=").
         */
        int IronCurtainDuration;
        bool IronCurtainKillInfantry;
};
