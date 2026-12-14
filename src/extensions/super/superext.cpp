/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Extended SuperClass class.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "always.h"

#include "superext.h"

#include "extension.h"
#include "super.h"
#include "lightsource.h"
#include "tibsun_globals.h"
#include "wwcrc.h"
#include "vinifera_saveload.h"


/**
 *  Class constructor.
 *
 *  @author: CCHyper
 */
SuperClassExtension::SuperClassExtension(const SuperClass *this_ptr) :
    AbstractClassExtension(this_ptr),
    FlashTimeEnd(0),
    TimerFlashState(false),
    IsEffectActive(false),
    EffectCell(0, 0),
    EffectStep(0),
    EffectSteps(0),
    EffectNextFrame(0),
    LightningStart(0),
    LightningEnd(0),
    LightningNextHit(0),
    LightningNextScatter(0),
    LightningPendingCount(0),
    LightningPendingCell(),
    LightningPendingFrame(),
    LightningActivated(0),
    LightningLight(nullptr),
    LightningLightIntensity(0),
    LightningNextCloud(0),
    ChronoSource(0, 0),
    IsChronoPending(false),
    IsChronoKeepCharge(false),
    IsChronoCancelSent(false),
    VeinFieldCount(0),
    VeinCellCount(0),
    VeinNextFieldID(0),
    VeinFields(),
    VeinCells(),
    EggPodCount(0),
    EggNextID(0),
    EggPods(),
    FiendCount(0),
    FiendQuakeEnd(0),
    Fiends()
{
    SuperExtensions.Add(this);
}


/**
 *  Class no-init constructor.
 *  
 *  @author: CCHyper
 */
SuperClassExtension::SuperClassExtension(const NoInitClass &noinit) :
    AbstractClassExtension(noinit)
{
}


/**
 *  Class destructor.
 *  
 *  @author: CCHyper
 */
SuperClassExtension::~SuperClassExtension()
{
    /**
     *  Remove the darkening of a storm, unless the game already deleted
     *  its light sources (scenario clear).
     */
    if (LightningLight != nullptr && LightSources.Is_Present(LightningLight)) {
        LightningLight->Disable();
        delete LightningLight;
    }
    LightningLight = nullptr;

    SuperExtensions.Delete(this);
}


/**
 *  Retrieves the class identifier (CLSID) of the object.
 *  
 *  @author: CCHyper
 */
HRESULT SuperClassExtension::GetClassID(CLSID *lpClassID)
{
    if (lpClassID == nullptr) {
        return E_POINTER;
    }

    *lpClassID = __uuidof(this);

    return S_OK;
}


/**
 *  Initializes an object from the stream where it was saved previously.
 *  
 *  @author: CCHyper
 */
HRESULT SuperClassExtension::Load(IStream *pStm)
{
    HRESULT hr = AbstractClassExtension::Internal_Load(pStm);
    if (FAILED(hr)) {
        return E_FAIL;
    }

    new (this) SuperClassExtension(NoInitClass());

    /**
     *  The light source of a storm is not saved; Update() rebuilds it.
     */
    LightningLight = nullptr;
    LightningLightIntensity = 0;

    /**
     *  The cancel event of a ChronoSphere belongs to the session that sent it.
     */
    IsChronoCancelSent = false;

    Load_Primitive_Vector(pStm, VeinFields);
    Load_Primitive_Vector(pStm, VeinCells);

    for (int index = 0; index < VeinFieldCount; ++index) {
        if (VeinFields[index].Bullet != nullptr) {
            VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(VeinFields[index].Bullet, "VeinFields.Bullet");
        }
    }

    Load_Primitive_Vector(pStm, EggPods);

    for (int index = 0; index < EggPodCount; ++index) {
        if (EggPods[index].Bullet != nullptr) {
            VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(EggPods[index].Bullet, "EggPods.Bullet");
        }
    }

    Load_Primitive_Vector(pStm, Fiends);

    return hr;
}


/**
 *  Saves an object to the specified stream.
 *  
 *  @author: CCHyper
 */
HRESULT SuperClassExtension::Save(IStream *pStm, BOOL fClearDirty)
{
    HRESULT hr = AbstractClassExtension::Internal_Save(pStm, fClearDirty);
    if (FAILED(hr)) {
        return hr;
    }

    Save_Primitive_Vector(pStm, VeinFields);
    Save_Primitive_Vector(pStm, VeinCells);
    Save_Primitive_Vector(pStm, EggPods);
    Save_Primitive_Vector(pStm, Fiends);

    return hr;
}


/**
 *  Return the raw size of class data for save/load purposes.
 *  
 *  @author: CCHyper
 */
int SuperClassExtension::Get_Object_Size() const
{
    return sizeof(*this);
}




/**
 *  Compute a unique crc value for this instance.
 *  
 *  @author: CCHyper
 */
void SuperClassExtension::Object_CRC(CRCEngine &crc) const
{
    crc(IsEffectActive);
    crc(EffectStep);
    crc(EffectSteps);
    crc(EffectNextFrame);
    crc(LightningStart);
    crc(LightningEnd);
    crc(LightningPendingCount);
    crc(IsChronoPending);
    crc(VeinFieldCount);
    crc(VeinCellCount);
    crc(EggPodCount);
    crc(FiendCount);
    crc(FiendQuakeEnd);
}
