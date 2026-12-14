/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Extended SuperClass class.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#pragma once

#include "abstracttypeext.h"
#include "super.h"
#include "supertype.h"


class BulletClass;


class HouseClass;
class LightSourceClass;


class DECLSPEC_UUID(UUID_SUPERWEAPON_EXTENSION)
SuperClassExtension final : public AbstractClassExtension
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
        SuperClassExtension(const SuperClass *this_ptr = nullptr);
        SuperClassExtension(const NoInitClass &noinit);
        virtual ~SuperClassExtension();

        virtual int Get_Object_Size() const override;
        virtual void Object_CRC(CRCEngine &crc) const override;

        virtual const char *Name() const override { return reinterpret_cast<const SuperClass *>(This())->Class->Name(); }
        virtual const char *Full_Name() const override { return reinterpret_cast<const SuperClass *>(This())->Class->Full_Name(); }

        virtual SuperClass *This() const override { return reinterpret_cast<SuperClass *>(AbstractClassExtension::This()); }
        virtual const SuperClass *This_Const() const override { return reinterpret_cast<const SuperClass *>(AbstractClassExtension::This_Const()); }
        virtual RTTIType Fetch_RTTI() const override { return RTTI_SUPERWEAPON; }

    public:
        /**
         *  The time at which the flash mode should return to normal.
         */
        unsigned long FlashTimeEnd;

        /**
         *  The current flash state of the timer printed on the tactical view.
         */
        bool TimerFlashState;

        /**
         *  Aftermath: State of a timed effect of a new super weapon type (see
         *  NewSuperWeaponType::Update). While IsEffectActive is set, the
         *  type's Update() is called once per game frame.
         */
        bool IsEffectActive;
        Cell EffectCell;
        int EffectStep;
        int EffectSteps;
        long EffectNextFrame;

        /**
         *  Aftermath: State of a Type=LightningStorm storm: start and end
         *  frame, the frames of the next strike at the target cell and the
         *  next random strike, and the strikes whose cloud is already up
         *  (cell and frame of the bolt).
         */
        static constexpr int LIGHTNING_PENDING_MAX = 32;

        long LightningStart;
        long LightningEnd;
        long LightningNextHit;
        long LightningNextScatter;
        int LightningPendingCount;
        Cell LightningPendingCell[LIGHTNING_PENDING_MAX];
        long LightningPendingFrame[LIGHTNING_PENDING_MAX];

        /**
         *  Aftermath: Darkening of a Type=LightningStorm storm: the frame it
         *  was fired, and the negative light source with its current
         *  intensity. Light sources are not part of save games, so the light
         *  is runtime only and rebuilt after loading.
         */
        long LightningActivated;
        LightSourceClass *LightningLight;
        int LightningLightIntensity;

        /**
         *  Aftermath: Frame of the next extra cloud of a Type=LightningStorm
         *  storm (Lightning.CloudDelay=).
         */
        long LightningNextCloud;

        /**
         *  Aftermath: Type=ChronoSphere - the area picked with the first
         *  click while the destination is chosen (IsChronoPending). The
         *  super weapon stays charged until the second click.
         *  IsChronoKeepCharge tells SuperClass::Discharged not to use up the
         *  charge for the click just handled. IsChronoCancelSent is local to
         *  the owning client: the cancel event is on its way.
         */
        Cell ChronoSource;
        bool IsChronoPending;
        bool IsChronoKeepCharge;
        bool IsChronoCancelSent;

        /**
         *  Aftermath: Type=VeinBloom - the vein fields of this super weapon
         *  (several when it recharges faster than a field withers) and the
         *  vein cells they placed. Only cells that were not solid veins
         *  before belong to a field, so veins of the map or of a veinhole
         *  monster are never removed. Saved after the raw data; the
         *  vectors are used up to the counts. X/Y of a field is the target
         *  until the missile explodes, then the impact cell.
         */
        enum VeinPhaseType : char {
            VEIN_PHASE_GROW,
            VEIN_PHASE_HOLD,
            VEIN_PHASE_SHRINK,
            VEIN_PHASE_LAUNCH,      // waits for the launch at the launcher
            VEIN_PHASE_FLIGHT,      // the missile (Bullet) is on its way
            VEIN_PHASE_MONSTER,     // only the veinhole monster is left, until MonsterEnd
        };

        struct VeinFieldStruct {
            short X;
            short Y;
            short ID;
            VeinPhaseType Phase;
            char Pad;
            int Ring;
            int MaxRing;
            long NextFrame;
            BulletClass *Bullet;
            long MonsterEnd;        // frame the veinhole monster dies, 0 = it stays (while pending: frame the wait ends)
            bool IsMonster;         // a veinhole monster sits at X/Y
            bool IsMonsterPending;  // the monster waits for destroyed buildings to leave the 3x3
            char Pad2[2];

            bool operator==(const VeinFieldStruct &that) const { return ID == that.ID; }
            bool operator!=(const VeinFieldStruct &that) const { return ID != that.ID; }
        };

        struct VeinCellStruct {
            short X;
            short Y;
            short Ring;
            short Field;

            bool operator==(const VeinCellStruct &that) const { return X == that.X && Y == that.Y && Field == that.Field; }
            bool operator!=(const VeinCellStruct &that) const { return !(*this == that); }
        };

        int VeinFieldCount;
        int VeinCellCount;
        short VeinNextFieldID;
        VectorClass<VeinFieldStruct> VeinFields;
        VectorClass<VeinCellStruct> VeinCells;

        /**
         *  Aftermath: Type=EggDrop - the eggs of this super weapon that wait
         *  for their drop (Bullet is nullptr until DropFrame) or fall. X/Y is
         *  the cell the egg aims at, Type the index into Pod.Types=. Saved
         *  after the raw data; the vector is used up to the count.
         */
        struct EggPodStruct {
            BulletClass *Bullet;
            short X;
            short Y;
            short Type;
            short ID;
            long DropFrame;

            bool operator==(const EggPodStruct &that) const { return ID == that.ID; }
            bool operator!=(const EggPodStruct &that) const { return ID != that.ID; }
        };

        int EggPodCount;
        short EggNextID;
        VectorClass<EggPodStruct> EggPods;

        /**
         *  Aftermath: Type=FiendSwarm - the creatures of this super weapon
         *  that are still underground. X/Y is the cell they come out of, Type
         *  the index into Fiend.Types=; the dig animation starts at DigFrame,
         *  the creature appears at EmergeFrame. The ground quakes until
         *  FiendQuakeEnd. Saved after the raw data; the vector is used up to
         *  the count.
         */
        struct FiendStruct {
            short X;
            short Y;
            short Type;
            short IsDigging;
            long DigFrame;
            long EmergeFrame;

            bool operator==(const FiendStruct &that) const { return X == that.X && Y == that.Y && DigFrame == that.DigFrame; }
            bool operator!=(const FiendStruct &that) const { return !(*this == that); }
        };

        int FiendCount;
        long FiendQuakeEnd;
        VectorClass<FiendStruct> Fiends;
};
