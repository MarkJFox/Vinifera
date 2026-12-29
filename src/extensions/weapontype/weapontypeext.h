/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Extended WeaponTypeClass class.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#pragma once

#include "abstracttypeext.h"
#include "point.h"
#include "weapontype.h"


/**
 *  The shape of the ripples of a sonic or magnetic beam.
 */
enum BeamSurfacePatternType
{
    BEAM_SURFACE_CIRCLE,
    BEAM_SURFACE_ELLIPSE,
    BEAM_SURFACE_RHOMBUS,
    BEAM_SURFACE_SQUARE,

    BEAM_SURFACE_COUNT
};


/**
 *  The profile of the ripples of a sonic or magnetic beam.
 */
enum BeamSinePatternType
{
    BEAM_SINE_CIRCLE,
    BEAM_SINE_SQUARE,
    BEAM_SINE_SAWTOOTH,
    BEAM_SINE_TRIANGLE,

    BEAM_SINE_COUNT
};


class DECLSPEC_UUID(UUID_WEAPONTYPE_EXTENSION)
WeaponTypeClassExtension final : public AbstractTypeClassExtension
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
        WeaponTypeClassExtension(const WeaponTypeClass *this_ptr = nullptr);
        WeaponTypeClassExtension(const NoInitClass &noinit);
        virtual ~WeaponTypeClassExtension();

        virtual int Get_Object_Size() const override;
        virtual void Object_CRC(CRCEngine &crc) const override;

        virtual WeaponTypeClass *This() const override { return reinterpret_cast<WeaponTypeClass *>(AbstractTypeClassExtension::This()); }
        virtual const WeaponTypeClass *This_Const() const override { return reinterpret_cast<const WeaponTypeClass *>(AbstractTypeClassExtension::This_Const()); }
        virtual RTTIType Fetch_RTTI() const override { return RTTI_WEAPONTYPE; }

        virtual bool Read_INI(CCINIClass &ini) override;

    private:
        void Set_Beam_Defaults();

    public:
        /**
         *  Does the firing unit destroy itself when this weapon is fired?
         */
        bool IsSuicide;

        /**
         *  Does the firing unit get explictly deleted when this weapon is fired?
         */
        bool IsDeleteOnSuicide;

        /**
         *  Does the unit firing this weapon not have to perform a turn to face its target before firing?
         */
        bool IsOmniFire;

        /**
         *  Is this a electric bolt weapon (Uses custom drawing)?
         */
        bool IsElectricBolt;

        /**
         *  Electric bolts have 3 lines per section, these controls their colors.
         */
        RGBStruct ElectricBoltColor1;
        RGBStruct ElectricBoltColor2;
        RGBStruct ElectricBoltColor3;

        /**
         *  How many segment blocks should the electric bolt be made up from.
         */
        int ElectricBoltSegmentCount;

        /**
         *  The lifetime [in game frames] of the bolt graphic.
         */
        int ElectricBoltLifetime;

        /**
         *  How many draw iterations should the system perform?
         */
        int ElectricBoltIterationCount;

        /**
         *  The maximum deviation from a straight line the electric bolts can be.
         */
        double ElectricBoltDeviation;

        /**
         *  Does this weapon spawn aircraft when fired?
         */
        bool IsSpawner;

        /**
         *  Aftermath: Can this mind control weapon control more objects than
         *  its damage says? The owner is overloaded then and takes damage.
         */
        bool IsInfiniteMindControl;

        /**
         *  Should the firer of this weapon be revealed when firing?
         */
        bool IsRevealOnFire;

        /**
         *  The action type used for this weapon's attack cursor.
         */
        ActionType CursorAttack;

        /**
         *  The action type used for this weapon's attack cursor when hovering over shroud.
         */
        ActionType CursorStayAttack;

        /**
         *  Aftermath: Does this weapon draw the magnetic beam of Yuri's Revenge?
         */
        bool IsMagBeam;

        /**
         *  Look of the beam of a weapon with IsSonic=yes or IsMagBeam=yes.
         *  Without a color the beam keeps the tint of its kind, a clear beam
         *  only distorts the picture below it.
         */
        bool IsSonicBeamColored;
        bool SonicBeamIsClear;
        RGBStruct SonicBeamColor;
        double SonicBeamAlpha;

        /**
         *  The ripples of the beam: phase per pixel and frame, strength and offset.
         */
        double SonicBeamSineDuration;
        double SonicBeamSineAmplitude;
        double SonicBeamOffset;
        BeamSurfacePatternType SonicBeamSurfacePattern;
        BeamSinePatternType SonicBeamSinePattern;

        /**
         *  Corners of the beam in leptons, relative to its start and its end.
         *  X points along the beam, Y to its right.
         */
        TPoint3D<float> SonicBeamStartPinLeft;
        TPoint3D<float> SonicBeamStartPinRight;
        TPoint3D<float> SonicBeamEndPinLeft;
        TPoint3D<float> SonicBeamEndPinRight;

        /**
         *  Particle systems to display.
         */
        //ParticleSystemClass *ElectricBoltSourceBoltParticleSys;
        //ParticleSystemClass *ElectricBoltTargetBoltParticleSys;
};
