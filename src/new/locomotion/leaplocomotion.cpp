/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Locomotion of a parasite that jumps at its target.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "always.h"

#include "leaplocomotion.h"

#include "foot.h"
#include "magnetlocomotion.h"
#include "unit.h"
#include "unittype.h"

#include <new>


IFACEMETHODIMP LeapLocomotionClass::GetClassID(CLSID *pClassID)
{
    if (pClassID == nullptr) {
        return E_POINTER;
    }
    *pClassID = __uuidof(LeapLocomotionClass);
    return S_OK;
}


IFACEMETHODIMP LeapLocomotionClass::Load(IStream *pStm)
{
    HRESULT hr = LocomotionClass::Locomotion_Load(pStm);
    if (SUCCEEDED(hr)) {
        new (this) LeapLocomotionClass(NoInitClass());
    }
    return hr;
}


/**
 *  A shape vehicle only shows its attack frames while it is not moving.
 *  Without such frames it has to move: off the ground the game knows no
 *  standing frame.
 */
IFACEMETHODIMP_(bool) LeapLocomotionClass::Is_Moving()
{
    return LinkedTo->RTTI != RTTI_UNIT || static_cast<const UnitClass *>(LinkedTo)->Class->FiringFrames <= 0;
}


IFACEMETHODIMP_(Coord) LeapLocomotionClass::Destination()
{
    return LinkedTo->PositionCoord;
}


IFACEMETHODIMP_(Coord) LeapLocomotionClass::Head_To_Coord()
{
    return LinkedTo->PositionCoord;
}


/**
 *  Off the ground it does not occupy the cells it passes.
 */
IFACEMETHODIMP_(LayerType) LeapLocomotionClass::In_Which_Layer()
{
    return MagnetLocomotionClass::Lifted_Height(LinkedTo) > 0 ? LAYER_AIR : LAYER_GROUND;
}
