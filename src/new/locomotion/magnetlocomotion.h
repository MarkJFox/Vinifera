/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Locomotion of a vehicle that is lifted and pulled by a Magnetron.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#pragma once

#include "ipiggyback.h"
#include "locomotion.h"
#include "vinifera_defines.h"

class BulletClass;
class TechnoClass;
class WarheadTypeClass;
class WarheadTypeClassExtension;
class WeaponTypeClass;


/**
 *  Aftermath: A warhead with IsLocomotor=yes gives its target this locomotor,
 *  as in Yuri's Revenge. The vehicle rises, floats to the firer and is dropped
 *  there, or earlier when the firer lets go of it.
 *
 *  Yuri's Revenge keeps the old locomotor "piggybacked" below. Here the vehicle
 *  gets a new locomotor of its type after the landing, so nothing of its old
 *  move is left. FootClass::AI swaps it in through the IPiggyback interface.
 */
class DECLSPEC_UUID(CLSID_MAGNET_LOCOMOTOR)
MagnetLocomotionClass : public LocomotionClass, public IPiggyback
{
    public:
        /**
         *  IUnknown
         */
        IFACEMETHOD(QueryInterface)(REFIID riid, LPVOID *ppvObj) override;
        IFACEMETHOD_(ULONG, AddRef)() override { return LocomotionClass::AddRef(); }
        IFACEMETHOD_(ULONG, Release)() override { return LocomotionClass::Release(); }

        /**
         *  IPersist, IPersistStream
         */
        IFACEMETHOD(GetClassID)(CLSID *pClassID) override;
        IFACEMETHOD(Load)(IStream *pStm) override;

        /**
         *  ILocomotion
         */
        IFACEMETHOD_(bool, Is_Moving)() override { return State != STATE_LANDED; }
        IFACEMETHOD_(bool, Is_Moving_Now)() override { return false; }
        IFACEMETHOD_(Coord, Destination)() override;
        IFACEMETHOD_(Coord, Head_To_Coord)() override;
        IFACEMETHOD_(bool, Process)() override;
        IFACEMETHOD_(LayerType, In_Which_Layer)() override;
        IFACEMETHOD_(Matrix3D, Draw_Matrix)(int *key) override;
        IFACEMETHOD_(void, Mark_All_Occupation_Bits)(MarkType mark) override;

        /**
         *  IPiggyback
         */
        IFACEMETHOD(Begin_Piggyback)(ILocomotion *pointer) override { return E_FAIL; }
        IFACEMETHOD(End_Piggyback)(ILocomotion **pointer) override;
        IFACEMETHOD_(bool, Is_Ok_To_End)() override { return State == STATE_LANDED; }
        IFACEMETHOD(Piggyback_CLSID)(CLSID *classid) override;
        IFACEMETHOD_(bool, Is_Piggybacking)() override { return true; }

        virtual int Get_Object_Size(bool firestorm = false) const override { return sizeof(*this); }

        MagnetLocomotionClass();
        MagnetLocomotionClass(const NoInitClass &noinit) : LocomotionClass(noinit) {}
        virtual ~MagnetLocomotionClass() override = default;

        static bool Bullet_Detonated(BulletClass *bullet);
        static bool Can_Lift(const TechnoClass *source, const AbstractClass *target, const WeaponTypeClass *weapon);
        static void Abort(FootClass *foot);
        static int Lifted_Height(const FootClass *foot);
        static bool Is_Bouncing(const FootClass *foot);

    private:
        static Coord Landing_Spot(const TechnoClass *source, const FootClass *target);
        static bool Lift(TechnoClass *source, FootClass *target, const WarheadTypeClass *warhead);

        static int Floor_Height(const Coord &coord);
        TechnoClass *Holder() const;
        bool Is_Spot_Taken() const;
        void Move(const Coord &coord);
        bool Slide_To(Coord &coord, const Coord &to, double speed) const;
        void Process_Held();
        void Process_Falling();
        void Process_Bouncing();
        void Land();
        void Impact(const WarheadTypeClassExtension *warhead, double share);
        void Finish();
        void Crash();

    private:
        typedef enum MagnetStateType {
            STATE_HELD,         // Rises and floats to the firer.
            STATE_FALLING,      // Let go: centers on its cell, then drops.
            STATE_BOUNCING,     // Hit the ground: bounces and rocks.
            STATE_LANDED        // Done, FootClass::AI swaps the locomotor.
        } MagnetStateType;

        MagnetStateType State;

        /**
         *  Where the vehicle floats to, then where it falls.
         */
        Coord DestinationCoord;

        /**
         *  Current horizontal and falling speed in leptons per frame.
         */
        double CurrentSpeed;
        int FallSpeed;

        /**
         *  Upward speed at the start of the current bounce, 0 on the ground.
         */
        int BounceSpeed;

        /**
         *  Height above the ground where the fall began.
         */
        int FallHeight;

        /**
         *  The warhead that lifted the vehicle. Its settings decide about the
         *  impact. An index, so that it needs no remap after loading.
         */
        WarheadType Warhead;
};
