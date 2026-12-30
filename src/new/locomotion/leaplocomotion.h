/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Locomotion of a parasite that jumps at its target.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#pragma once

#include "locomotion.h"
#include "vinifera_defines.h"


/**
 *  Aftermath: A parasite has this locomotor during its jump. It does nothing
 *  on its own, ParasiteClass moves the object and replaces the locomotor when
 *  the parasite comes back to the map.
 */
class DECLSPEC_UUID(CLSID_LEAP_LOCOMOTOR)
LeapLocomotionClass : public LocomotionClass
{
    public:
        /**
         *  IPersist, IPersistStream
         */
        IFACEMETHOD(GetClassID)(CLSID *pClassID) override;
        IFACEMETHOD(Load)(IStream *pStm) override;

        /**
         *  ILocomotion
         */
        IFACEMETHOD_(bool, Is_Moving)() override;
        IFACEMETHOD_(bool, Is_Moving_Now)() override { return false; }
        IFACEMETHOD_(Coord, Destination)() override;
        IFACEMETHOD_(Coord, Head_To_Coord)() override;
        IFACEMETHOD_(bool, Process)() override { return false; }
        IFACEMETHOD_(LayerType, In_Which_Layer)() override;

        virtual int Get_Object_Size(bool firestorm = false) const override { return sizeof(*this); }

        LeapLocomotionClass() : LocomotionClass() {}
        LeapLocomotionClass(const NoInitClass &noinit) : LocomotionClass(noinit) {}
        virtual ~LeapLocomotionClass() override = default;
};
