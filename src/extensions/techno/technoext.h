/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Extended TechnoClass class.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#pragma once

#include "detach_listener.h"
#include "radioext.h"
#include "techno.h"


class SpawnManagerClass;
class SlaveManagerClass;
class EBoltClass;
class TechnoTypeClass;
class TechnoTypeClassExtension;
class AnimClass;
class HouseClass;


class TechnoClassExtension : public RadioClassExtension,
                             public Vinifera::Detach::Listener<TechnoClass>,
                             public Vinifera::Detach::Listener<AnimClass>
{
    public:
        /**
         *  IPersistStream
         */
        IFACEMETHOD(Load)(IStream *pStm);
        IFACEMETHOD(Save)(IStream *pStm, BOOL fClearDirty);

    public:
        TechnoClassExtension(const TechnoClass *this_ptr);
        TechnoClassExtension(const NoInitClass &noinit);
        virtual ~TechnoClassExtension();

        virtual void Object_CRC(CRCEngine &crc) const override;

        void On_Detach(TechnoClass *target, bool all) override;
        void On_Detach(AnimClass *target, bool all) override;

        virtual TechnoClass *This() const override { return reinterpret_cast<TechnoClass *>(RadioClassExtension::This()); }
        virtual const TechnoClass *This_Const() const override { return reinterpret_cast<const TechnoClass *>(RadioClassExtension::This_Const()); }

        virtual EBoltClass *Electric_Zap(AbstractClass * target, int which, const WeaponTypeClass *weapontype, Coord &source_coord);
        virtual EBoltClass *Electric_Bolt(AbstractClass * target);
        virtual void Response_Capture();
        virtual void Response_Enter();
        virtual void Response_Deploy();
        virtual void Response_Harvest();
        virtual bool Can_Passive_Acquire() const;
        virtual Coord Fire_Coord(WeaponSlotType which, TPoint3D<int> offset = TPoint3D<int>(0, 0, 0)) const;

        void Put_Storage_Pointers();
        void Fire_Death_Weapon();

        int Time_To_Build() const;
        bool Can_Opportunity_Fire() const;
        bool Opportunity_Fire();

        bool Iron_Curtain_Me(bool forced);
        void Iron_Curtain_Drop_Attackers() const;
        int Get_Sight_Range() const;
        void Draw_Radial_Indicators(const Coord* placement_center = nullptr) const;
        void Gap_Generator_AI();
        void Gattling_AI();
        WeaponInfoStruct *Gattling_Weapon(WeaponSlotType slot) const;
        void Magnet_AI();
        void Magnet_Release(bool drop_target);
        void Magnetic_Beam(AbstractClass *target, const WeaponTypeClass *weapon, WeaponSlotType slot);
        const WeaponTypeClass *Magnet_Weapon(WeaponSlotType *slot = nullptr) const;
        bool Is_Magnet_Cloak_Blocked() const;

    private:
        const TechnoTypeClass *Techno_Type_Class() const;
        const TechnoTypeClassExtension *Techno_Type_Class_Ext() const;

    public:
        /**
         *  The current electric bolt instance fired by this object.
         */
        EBoltClass *ElectricBolt;

        /**
         *  Replacement Tiberium storage.
         */
        VectorClass<int> Storage;

        /**
         *  The spawn manager of this unit.
         */
        SpawnManagerClass* SpawnManager;

        /**
         *  The object that spawned this object.
         */
        TechnoClass* SpawnOwner;

        /**
         *  The Slave Miner logic of this object (vehicle or deployed building).
         */
        SlaveManagerClass* SlaveManager;

        /**
         *  Is this object's current target an opportunity fire target?
         */
        bool HasOpportunityFireTarget;

        /**
         *  When has this unit last received a target? (not comprehensive)
         */
        int LastTargetFrame;

        /**
         *  Should we reset burst once the countdown reaches 0?
         */
        bool IsToResetBurst;

        /**
         *  The countdown until burst gets reset if unit has lost the target.
         */
        CDTimerClass<FrameTimerClass> BurstResetTimer;

        /**
         *  The veternacy rank of this unit last time it performed its AI() function.
         *  Used to determine when a unit has ranked up.
         */
        VeterancyRankType LastVeterancy;

        /**
         *  The idle wake animation attached to this object.
         */
        AnimClass* IdleWakeAnim;

        /**
         *  The countdown until the object's Iron Curtain effect fades away.
         */
        CDTimerClass<FrameTimerClass> IronCurtainTimer;

        /**
         *  Aftermath: The running IronCurtainTimer comes from a Force Shield
         *  (Type=ForceShield super weapon): drawn with ForceShieldTint=.
         */
        bool IsForceShielded;

        /**
         *  Countdown until the next gap generator pulse.
         */
        CDTimerClass<FrameTimerClass> GapTimer;

        /**
         *  Prevent repeated death detonations during nested damage or death animations.
         */
        bool HasFiredDeathWeapon;

        /**
         *  Aftermath: Current stage and spin value of a Gattling weapon (IsGattling=yes).
         */
        int GattlingStage;
        int GattlingValue;

        /**
         *  Aftermath: The vehicle this object holds with a warhead that has
         *  IsLocomotor=yes (Magnetron).
         */
        TechnoClass *MagnetTarget;

        /**
         *  Aftermath: The Magnetron that lifted this vehicle. Stays set during
         *  the fall, it gets the credit for the kill.
         */
        TechnoClass *MagnetSource;

        /**
         *  Aftermath: Is this vehicle held in the air or falling?
         */
        bool IsMagnetLifted;

        /**
         *  Aftermath: Mind control (MindControlClass). At a controlled object:
         *  its controller, the house it was taken over for, and the owner it
         *  returns to. The controller is nullptr once it is gone.
         */
        bool IsMindControlled;
        TechnoClass *MindController;
        HouseClass *MindControlHouse;
        HouseClass *MindControlOriginalHouse;

        /**
         *  Aftermath: The animation above the controlled object, and the frame
         *  until which the line to the controller is always drawn.
         */
        AnimClass *MindControlRing;
        int MindControlLinkFrame;

        /**
         *  Aftermath: Overload of a controller with InfiniteMindControl=yes:
         *  frame of the next check, end of the flashing pip, sound played?
         */
        int MindOverloadFrame;
        int MindOverloadPipFrame;
        bool IsMindOverloadSoundPlayed;

        /**
         *  Aftermath: The parasite (ParasiteClass) that sits in this object.
         */
        TechnoClass *Parasite;

        /**
         *  Aftermath: At a parasite: its victim, where the victim was last,
         *  frame of the next damage, frame until which it dies along with the
         *  victim, how it has to leave (ExpelType), and was it selected?
         */
        bool IsParasiting;
        TechnoClass *ParasiteVictim;
        Coord ParasiteCoord;
        int ParasiteBiteFrame;
        int ParasiteSuppressFrame;
        int ParasiteExpel;
        bool IsParasiteReselected;

        /**
         *  Aftermath: The jump of a parasite to its victim: where and when it
         *  began, and how many frames it takes.
         */
        bool IsParasiteLeaping;
        Coord ParasiteLeapStart;
        int ParasiteLeapFrame;
        int ParasiteLeapLength;
};


/**
 *  Aftermath: Can any weapon of the techno hit the target at its current height
 *  (anti-aircraft for flying, anti-ground for grounded targets)?
 */
bool Techno_Can_Hit_Target_Height(const TechnoClass* techno, const AbstractClass* target);
