/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Extended WeaponTypeClass class.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "always.h"

#include "weapontypeext.h"

#include "ccini.h"
#include "debughandler.h"
#include "ebolt.h"
#include "extension.h"
#include "weapontype.h"
#include "wwcrc.h"

#include <algorithm>


/**
 *  Reads one of the pattern names of a beam. Unknown names keep the default.
 */
template<typename T, int COUNT>
static T Get_Beam_Pattern(CCINIClass &ini, const char *section, const char *entry, const char *const (&names)[COUNT], T defvalue)
{
    char buffer[32];

    if (ini.Get_String(section, entry, "", buffer, sizeof(buffer)) > 0) {
        for (int i = 0; i < COUNT; ++i) {
            if (strcmpi(names[i], buffer) == 0) {
                return static_cast<T>(i);
            }
        }
        DEBUG_WARNING("[{}] {}={} is unknown.\n", section, entry, buffer);
    }

    return defvalue;
}


/**
 *  Class constructor.
 *
 *  @author: CCHyper
 */
WeaponTypeClassExtension::WeaponTypeClassExtension(const WeaponTypeClass *this_ptr) :
    AbstractTypeClassExtension(this_ptr),
    IsSuicide(false),
    IsDeleteOnSuicide(false),
    IsOmniFire(false),
    IsElectricBolt(false),
    ElectricBoltColor1(EBOLT_DEFAULT_COLOR_1),
    ElectricBoltColor2(EBOLT_DEFAULT_COLOR_2),
    ElectricBoltColor3(EBOLT_DEFAULT_COLOR_3),
    ElectricBoltSegmentCount(EBOLT_DEFAULT_LINE_SEGEMENTS),
    ElectricBoltLifetime(EBOLT_DEFAULT_LIFETIME),
    ElectricBoltIterationCount(EBOLT_DEFAULT_INTERATIONS),
    ElectricBoltDeviation(EBOLT_DEFAULT_DEVIATION),
    IsSpawner(false),
    IsInfiniteMindControl(false),
    IsRevealOnFire(false),
    CursorAttack(ACTION_ATTACK),
    CursorStayAttack(ACTION_ATTACK),
    IsMagBeam(false),
    IsSonicBeamColored(false),
    SonicBeamIsClear(false),
    SonicBeamColor{0,0,0},
    SonicBeamAlpha(0.5),
    SonicBeamSurfacePattern(BEAM_SURFACE_CIRCLE),
    SonicBeamSinePattern(BEAM_SINE_CIRCLE)
{
    Set_Beam_Defaults();

    WeaponTypeExtensions.Add(this);
}


/**
 *  Class no-init constructor.
 *  
 *  @author: CCHyper
 */
WeaponTypeClassExtension::WeaponTypeClassExtension(const NoInitClass &noinit) :
    AbstractTypeClassExtension(noinit)
{
}


/**
 *  Class destructor.
 *  
 *  @author: CCHyper
 */
WeaponTypeClassExtension::~WeaponTypeClassExtension()
{
    WeaponTypeExtensions.Delete(this);
}

/**
 *  Retrieves the class identifier (CLSID) of the object.
 *  
 *  @author: CCHyper
 */
HRESULT WeaponTypeClassExtension::GetClassID(CLSID *lpClassID)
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
HRESULT WeaponTypeClassExtension::Load(IStream *pStm)
{
    HRESULT hr = AbstractTypeClassExtension::Load(pStm);
    if (FAILED(hr)) {
        return E_FAIL;
    }

    new (this) WeaponTypeClassExtension(NoInitClass());
    
    return hr;
}


/**
 *  Saves an object to the specified stream.
 *  
 *  @author: CCHyper
 */
HRESULT WeaponTypeClassExtension::Save(IStream *pStm, BOOL fClearDirty)
{
    HRESULT hr = AbstractTypeClassExtension::Save(pStm, fClearDirty);
    if (FAILED(hr)) {
        return hr;
    }

    return hr;
}


/**
 *  Return the raw size of class data for save/load purposes.
 *  
 *  @author: CCHyper
 */
int WeaponTypeClassExtension::Get_Object_Size() const
{
    return sizeof(*this);
}




/**
 *  Compute a unique crc value for this instance.
 *  
 *  @author: CCHyper
 */
void WeaponTypeClassExtension::Object_CRC(CRCEngine &crc) const
{
    crc(IsOmniFire);
    crc(IsElectricBolt);
    crc(IsSpawner);
    crc(IsInfiniteMindControl);
    crc(IsRevealOnFire);
    crc(IsMagBeam);
}


/**
 *  Shape and ripples of the original sonic beam, or of the magnetic beam of
 *  Yuri's Revenge.
 *
 *  @author: Aftermath
 */
void WeaponTypeClassExtension::Set_Beam_Defaults()
{
    SonicBeamSineDuration = IsMagBeam ? 0.1 : 0.125;
    SonicBeamSineAmplitude = 12.0;
    SonicBeamOffset = 0.49;

    const float length = IsMagBeam ? 0.0f : 30.0f;
    const float width = IsMagBeam ? 50.0f : 100.0f;
    SonicBeamStartPinLeft = TPoint3D<float>(length, -width, 0.0f);
    SonicBeamStartPinRight = TPoint3D<float>(length, width, 0.0f);
    SonicBeamEndPinLeft = TPoint3D<float>(-length, -width, 0.0f);
    SonicBeamEndPinRight = TPoint3D<float>(-length, width, 0.0f);
}


/**
 *  Fetches the extension data from the INI database.  
 *  
 *  @author: CCHyper
 */
bool WeaponTypeClassExtension::Read_INI(CCINIClass &ini)
{
    if (!AbstractTypeClassExtension::Read_INI(ini)) {
        return false;
    }

    const char *ini_name = Name();
    
    IsSuicide = ini.Get_Bool(ini_name, "Suicide", IsSuicide);
    IsDeleteOnSuicide = ini.Get_Bool(ini_name, "DeleteOnSuicide", IsDeleteOnSuicide);
    IsOmniFire = ini.Get_Bool(ini_name, "OmniFire", IsOmniFire);

    IsElectricBolt = ini.Get_Bool(ini_name, "IsElectricBolt", IsElectricBolt);
    ElectricBoltColor1 = ini.Get_RGBColor(ini_name, "EBoltColor1", ElectricBoltColor1);
    ElectricBoltColor2 = ini.Get_RGBColor(ini_name, "EBoltColor2", ElectricBoltColor2);
    ElectricBoltColor3 = ini.Get_RGBColor(ini_name, "EBoltColor3", ElectricBoltColor3);
    ElectricBoltSegmentCount = ini.Get_Int(ini_name, "EBoltSegmentCount", ElectricBoltSegmentCount);
    ElectricBoltLifetime = ini.Get_Int(ini_name, "EBoltLifetime", ElectricBoltLifetime);
    ElectricBoltIterationCount = ini.Get_Int(ini_name, "EBoltIterations", ElectricBoltIterationCount);
    ElectricBoltDeviation = ini.Get_Float(ini_name, "EBoltDeviation", ElectricBoltDeviation);
    IsSpawner = ini.Get_Bool(ini_name, "Spawner", IsSpawner);
    IsInfiniteMindControl = ini.Get_Bool(ini_name, "InfiniteMindControl", IsInfiniteMindControl);
    IsRevealOnFire = ini.Get_Bool(ini_name, "RevealOnFire", IsRevealOnFire);
    CursorAttack = ini.Get_ActionType(ini_name, "CursorAttack", CursorAttack);
    CursorStayAttack = ini.Get_ActionType(ini_name, "CursorStayAttack", CursorStayAttack);

    const bool was_mag_beam = IsMagBeam;
    IsMagBeam = ini.Get_Bool(ini_name, "IsMagBeam", IsMagBeam);
    if (IsMagBeam != was_mag_beam) {
        Set_Beam_Defaults();
    }

    if (ini.Is_Present(ini_name, "SonicBeamColor")) {
        SonicBeamColor = ini.Get_RGBColor(ini_name, "SonicBeamColor", SonicBeamColor);
        IsSonicBeamColored = true;
    }
    SonicBeamIsClear = ini.Get_Bool(ini_name, "SonicBeamIsClear", SonicBeamIsClear);
    SonicBeamAlpha = std::clamp<double>(ini.Get_Float(ini_name, "SonicBeamAlpha", SonicBeamAlpha), 0.0, 1.0);
    SonicBeamSineDuration = std::clamp<double>(ini.Get_Float(ini_name, "SonicBeamSineDuration", SonicBeamSineDuration), 0.01, 3.0);
    SonicBeamSineAmplitude = ini.Get_Float(ini_name, "SonicBeamSineAmplitude", SonicBeamSineAmplitude);
    SonicBeamOffset = ini.Get_Float(ini_name, "SonicBeamOffset", SonicBeamOffset);
    SonicBeamStartPinLeft = ini.Get_Vector(ini_name, "SonicBeamStartPinLeft", SonicBeamStartPinLeft);
    SonicBeamStartPinRight = ini.Get_Vector(ini_name, "SonicBeamStartPinRight", SonicBeamStartPinRight);
    SonicBeamEndPinLeft = ini.Get_Vector(ini_name, "SonicBeamEndPinLeft", SonicBeamEndPinLeft);
    SonicBeamEndPinRight = ini.Get_Vector(ini_name, "SonicBeamEndPinRight", SonicBeamEndPinRight);

    static const char *const surface_patterns[BEAM_SURFACE_COUNT] = { "circle", "ellipse", "rhombus", "square" };
    static const char *const sine_patterns[BEAM_SINE_COUNT] = { "circle", "square", "sawtooth", "triangle" };
    SonicBeamSurfacePattern = Get_Beam_Pattern(ini, ini_name, "SonicBeamSurfacePattern", surface_patterns, SonicBeamSurfacePattern);
    SonicBeamSinePattern = Get_Beam_Pattern(ini, ini_name, "SonicBeamSinePattern", sine_patterns, SonicBeamSinePattern);

    //ElectricBoltSourceBoltParticleSys = ini.Get_ParticleSys(ini_name, "EBoltSourceParticleSys", ElectricBoltSourceBoltParticleSys);
    //ElectricBoltTargetBoltParticleSys = ini.Get_ParticleSys(ini_name, "EBoltTargetBoltParticleSys", ElectricBoltTargetBoltParticleSys);

    IsInitialized = true;

    return true;
}
