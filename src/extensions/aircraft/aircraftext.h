/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Extended AircraftClass class.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#pragma once

#include "aircraft.h"
#include "footext.h"


class WeaponTypeClass;


class AircraftClass;
class HouseClass;

enum class FixedWingCAPMode { None, Static, Escort };
// Existing values/layout remain stable. NativeEnding records a native Idle
// decision until the mission has actually changed; it owns no movement itself.
enum class FixedWingAttackControl { Custom, NativePending, NativeTakeoff, Native, NativeEnding };

class DECLSPEC_UUID(UUID_AIRCRAFT_EXTENSION)
AircraftClassExtension final : public FootClassExtension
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
        AircraftClassExtension(const AircraftClass *this_ptr = nullptr);
        AircraftClassExtension(const NoInitClass &noinit);
        virtual ~AircraftClassExtension();

        virtual int Get_Object_Size() const override;
        virtual void Object_CRC(CRCEngine &crc) const override;
        using FootClassExtension::On_Detach;
        void On_Detach(TechnoClass *target, bool all) override;

        virtual AircraftClass *This() const override { return reinterpret_cast<AircraftClass *>(FootClassExtension::This()); }
        virtual const AircraftClass *This_Const() const override { return reinterpret_cast<const AircraftClass *>(FootClassExtension::This_Const()); }
        virtual RTTIType Fetch_RTTI() const override { return RTTI_AIRCRAFT; }

    public:
        // 0 = no emergency; positive = remaining simulation ticks (AF-0004G).
        int FixedWingNoDockTimer;

        // The parent Guard order must survive Attack, Enter and dock Sleep.
        FixedWingCAPMode CAPMode;
        MissionType CAPMission;
        Coord CAPAnchor;
        TechnoClass *CAPEscort;
        bool CAPRearming;
        int CAPOwner;

        FixedWingAttackControl AttackControl;

        /**
         *  Aftermath: Flight sent by a super weapon of a new type (see
         *  SuperWeaponAircraft). SWStage is non-zero for such a flight;
         *  SWTypeIndex is the index into SuperWeaponTypes, or -1 when a
         *  trigger action sent it.
         */
        int SWTypeIndex;
        unsigned char SWStage;
        Cell SWTarget;
        Cell SWExit;
        long SWNextDrop;
        unsigned char SWDropCount;
        int SWBombs;
        Cell SWEntry;
        long SWStartFrame;
        const WeaponTypeClass *SWBombWeapon;
        int SWBombDelay;
};
