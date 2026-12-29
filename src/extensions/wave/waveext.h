/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Extended WaveClass class.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#pragma once

#include "objectext.h"
#include "wave.h"

class WeaponTypeClass;


class DECLSPEC_UUID(UUID_WAVE_EXTENSION)
WaveClassExtension final : public ObjectClassExtension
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
        WaveClassExtension(const WaveClass *this_ptr = nullptr);
        WaveClassExtension(const NoInitClass &noinit);
        virtual ~WaveClassExtension();

        virtual int Get_Object_Size() const override;
        virtual void Object_CRC(CRCEngine &crc) const override;

        virtual WaveClass *This() const override { return reinterpret_cast<WaveClass *>(ObjectClassExtension::This()); }
        virtual const WaveClass *This_Const() const override { return reinterpret_cast<const WaveClass *>(ObjectClassExtension::This_Const()); }
        virtual RTTIType Fetch_RTTI() const override { return RTTI_WAVE; }

        static WaveClass *Create_Magnetic_Beam(TechnoClass *source, AbstractClass *target, const WeaponTypeClass *weapon, WeaponSlotType slot);

        void Magnetic_AI();
        void Magnetic_Shape_AI();

    private:
        bool Is_Magnetic_Beam_Linked();

    public:
        /**
         *  Aftermath: The weapon that fired a sonic or magnetic beam, and its slot.
         */
        const WeaponTypeClass *Weapon;
        WeaponSlotType WeaponSlot;

        /**
         *  Aftermath: Is this the magnetic beam of Yuri's Revenge? It is a sonic
         *  wave for the game, but does no damage and stays until it is let go.
         */
        bool IsMagneticBeam;

        /**
         *  Aftermath: Has this beam held a lifted vehicle? It ends with the hold.
         */
        bool IsHolding;

        /**
         *  Aftermath: The weapon of the wave that is about to be created.
         */
        static const WeaponTypeClass *PendingWeapon;
        static WeaponSlotType PendingSlot;
        static bool IsPendingMagnetic;
};
