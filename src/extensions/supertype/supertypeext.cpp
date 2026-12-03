/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Extended SuperWeaponTypeClass class.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "always.h"

#include "supertypeext.h"

#include "bsurface.h"
#include "ccini.h"
#include "extension.h"
#include "supertype.h"
#include "debughandler.h"
#include "newsupertype.h"
#include "animtype.h"
#include "aircrafttype.h"
#include "swtype_paradrop.h"
#include "technotype.h"
#include "weapontype.h"
#include "findmake.h"
#include "swizzle.h"
#include "vinifera_saveload.h"
#include "vinifera_util.h"


/**
 *  Class constructor.
 *
 *  @author: CCHyper
 */
SuperWeaponTypeClassExtension::SuperWeaponTypeClassExtension(const SuperWeaponTypeClass *this_ptr) :
    AbstractTypeClassExtension(this_ptr),
    SidebarImage(),
    IsShowTimer(false),
    CameoImageSurface(nullptr),
    ActionOutOfRange(ACTION_EMPULSE_RANGE),
    VoxMissileLaunched(VOX_MISSILE_LAUNCHED),
    Description(""),
    SidebarPaletteName(),
    NewType(NEW_SUPER_NONE),
    Range(0.0),
    RevealDelay(0),
    Animation(nullptr),
    AnimationHeight(0),
    AnimationVisibility(ANIM_VISIBILITY_ALL),
    SpyPlaneType(nullptr),
    SpyPlaneCount(1),
    ParaDropAircraft(nullptr),
    ParaDropTypes(),
    ParaDropNum(),
    ParaBombAircraft(nullptr),
    ParaBombCount(0),
    ParaBombWeapon(nullptr),
    ParaBombBombs(0),
    ParaBombDelay(0),
    AffectsHouse(ANIM_VISIBILITY_ALL),
    IronCurtainDuration(0),
    IronCurtainKillInfantry(false)
{
    SuperWeaponTypeExtensions.Add(this);
}


/**
 *  Class no-init constructor.
 *  
 *  @author: CCHyper
 */
SuperWeaponTypeClassExtension::SuperWeaponTypeClassExtension(const NoInitClass &noinit) :
    AbstractTypeClassExtension(noinit),
    SidebarImage(noinit),
    SidebarPaletteName(noinit),
    ParaDropTypes(noinit),
    ParaDropNum(noinit)
{
}


/**
 *  Class destructor.
 *  
 *  @author: CCHyper
 */
SuperWeaponTypeClassExtension::~SuperWeaponTypeClassExtension()
{
    delete CameoImageSurface;
    CameoImageSurface = nullptr;

    SuperWeaponTypeExtensions.Delete(this);
}


/**
 *  Retrieves the class identifier (CLSID) of the object.
 *  
 *  @author: CCHyper
 */
HRESULT SuperWeaponTypeClassExtension::GetClassID(CLSID *lpClassID)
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
HRESULT SuperWeaponTypeClassExtension::Load(IStream *pStm)
{
    ParaDropTypes.Clear();
    ParaDropNum.Clear();

    HRESULT hr = AbstractTypeClassExtension::Load(pStm);
    if (FAILED(hr)) {
        return E_FAIL;
    }

    new (this) SuperWeaponTypeClassExtension(NoInitClass());

    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(Animation, "Animation");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(SpyPlaneType, "SpyPlaneType");

    ParaDropTypes.Load_Self(pStm);
    ParaDropNum.Load_Self(pStm);

    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(ParaDropAircraft, "ParaDropAircraft");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP_LIST(ParaDropTypes, "ParaDropTypes");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(ParaBombAircraft, "ParaBombAircraft");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(ParaBombWeapon, "ParaBombWeapon");

    /**
     *  Fetch the cameo image surface if it exists.
     */
    BSurface *imagesurface = Vinifera_Get_Image_Surface(SidebarImage.c_str());
    if (imagesurface) {
        CameoImageSurface = imagesurface;
    }
    
    return hr;
}


/**
 *  Saves an object to the specified stream.
 *  
 *  @author: CCHyper
 */
HRESULT SuperWeaponTypeClassExtension::Save(IStream *pStm, BOOL fClearDirty)
{
    /**
     *  Store the graphic name strings as raw data, these are used by the load operation.
     */
    SidebarImage = This()->SidebarImage;

    HRESULT hr = AbstractTypeClassExtension::Save(pStm, fClearDirty);
    if (FAILED(hr)) {
        return hr;
    }

    ParaDropTypes.Save_Self(pStm);
    ParaDropNum.Save_Self(pStm);

    return hr;
}


/**
 *  Return the raw size of class data for save/load purposes.
 *  
 *  @author: CCHyper
 */
int SuperWeaponTypeClassExtension::Get_Object_Size() const
{
    return sizeof(*this);
}




/**
 *  Compute a unique crc value for this instance.
 *  
 *  @author: CCHyper
 */
void SuperWeaponTypeClassExtension::Object_CRC(CRCEngine &crc) const
{
    crc(NewType);
    crc(Range);
    crc(RevealDelay);
    crc(AnimationHeight);
    crc(AnimationVisibility);
    crc(SpyPlaneCount);
    crc(ParaDropTypes.Count());
    crc(ParaDropNum.Count());
    crc(ParaBombCount);
    crc(ParaBombBombs);
    crc(ParaBombDelay);
    crc(AffectsHouse);
    crc(IronCurtainDuration);
    crc(IronCurtainKillInfantry);
}


/**
 *  Fetches the extension data from the INI database.  
 *  
 *  @author: CCHyper
 */
bool SuperWeaponTypeClassExtension::Read_INI(CCINIClass &ini)
{
    if (!AbstractTypeClassExtension::Read_INI(ini)) {
        return false;
    }

    const char *ini_name = Name();

    IsShowTimer = ini.Get_Bool(ini_name, "ShowTimer", IsShowTimer);

    /**
     *  Aftermath: Palette for the sidebar cameo.
     */
    char palette_buffer[32];
    if (ini.Get_String(ini_name, "SidebarPalette", SidebarPaletteName.c_str(), palette_buffer, sizeof(palette_buffer)) > 0) {
        SidebarPaletteName = palette_buffer;
    } else {
        SidebarPaletteName.clear();
    }

    /**
     *  Fetch the cameo image surface if it exists.
     */
    BSurface *imagesurface = Vinifera_Get_Image_Surface(This()->SidebarImage.c_str());
    if (imagesurface) {
        CameoImageSurface = imagesurface;
    }

    ActionOutOfRange = ini.Get_ActionType(ini_name, "ActionOutOfRange", ActionOutOfRange);
    VoxMissileLaunched = ini.Get_VoxType(ini_name, "MissileLaunchedVoice", VoxMissileLaunched);

    ini.Get_String(ini_name, "Description", Description, Description, std::size(Description));

    /**
     *  Aftermath: Type= may name a new super weapon type. The original
     *  Read_INI ignores names it does not know, so the original Type stays
     *  untouched for those; it is forced to SUPER_NONE here so that none of the
     *  original type specific code runs for a new type.
     */
    char type_buffer[40];
    if (ini.Get_String(ini_name, "Type", "", type_buffer, sizeof(type_buffer)) > 0) {
        const NewSuperWeaponTypeIndex new_type = NewSuperWeaponType::From_Name(type_buffer);
        if (new_type != NEW_SUPER_NONE) {
            NewType = new_type;
            This()->Type = SUPER_NONE;
        } else if (NewSuperWeaponType::Is_Original_Type_Name(type_buffer)) {
            NewType = NEW_SUPER_NONE;
        } else {
            DEBUG_WARNING("SuperWeaponType \"{}\": unknown Type=\"{}\", the value is ignored.\n", ini_name, type_buffer);
        }
    }

    Range = ini.Get_Float(ini_name, "SW.Range", Range);
    RevealDelay = ini.Get_Int(ini_name, "Reveal.Delay", RevealDelay);

    Animation = TGet_Class(ini, ini_name, "SW.Animation", const_cast<AnimTypeClass *>(Animation));
    AnimationHeight = ini.Get_Int(ini_name, "SW.AnimationHeight", AnimationHeight);

    SpyPlaneType = TGet_Class(ini, ini_name, "SpyPlane.Type", const_cast<AircraftTypeClass *>(SpyPlaneType));
    SpyPlaneCount = ini.Get_Int(ini_name, "SpyPlane.Count", SpyPlaneCount);

    ParaDropAircraft = TGet_Class(ini, ini_name, "ParaDrop.Aircraft", const_cast<AircraftTypeClass *>(ParaDropAircraft));
    ParaDropTypes = ParaDropSuperWeaponType::Read_Types(ini, ini_name, "ParaDrop.Types", ParaDropTypes);
    ParaDropNum = ini.Get_IntList(ini_name, "ParaDrop.Num", ParaDropNum);

    ParaBombAircraft = TGet_Class(ini, ini_name, "ParaBomb.Aircraft", const_cast<AircraftTypeClass *>(ParaBombAircraft));
    ParaBombCount = ini.Get_Int(ini_name, "ParaBomb.Count", ParaBombCount);
    ParaBombWeapon = TGet_Class(ini, ini_name, "ParaBomb.Weapon", const_cast<WeaponTypeClass *>(ParaBombWeapon));
    ParaBombBombs = ini.Get_Int(ini_name, "ParaBomb.Bombs", ParaBombBombs);
    ParaBombDelay = ini.Get_Int(ini_name, "ParaBomb.Delay", ParaBombDelay);

    char visibility_buffer[16];
    if (ini.Get_String(ini_name, "SW.AnimationVisibility", AnimClassExtension::Visibility_Name(AnimationVisibility), visibility_buffer, sizeof(visibility_buffer)) > 0) {
        const AnimVisibilityType visibility = AnimClassExtension::Visibility_From_Name(visibility_buffer);
        if (visibility != ANIM_VISIBILITY_COUNT) {
            AnimationVisibility = visibility;
        } else {
            DEBUG_WARNING("SuperWeaponType \"{}\": unknown SW.AnimationVisibility=\"{}\", the value is ignored.\n", ini_name, visibility_buffer);
        }
    }

    char affects_buffer[16];
    if (ini.Get_String(ini_name, "SW.AffectsHouse", AnimClassExtension::Visibility_Name(AffectsHouse), affects_buffer, sizeof(affects_buffer)) > 0) {
        const AnimVisibilityType affects = AnimClassExtension::Visibility_From_Name(affects_buffer);
        if (affects != ANIM_VISIBILITY_COUNT) {
            AffectsHouse = affects;
        } else {
            DEBUG_WARNING("SuperWeaponType \"{}\": unknown SW.AffectsHouse=\"{}\", the value is ignored.\n", ini_name, affects_buffer);
        }
    }

    IronCurtainDuration = ini.Get_Int(ini_name, "IronCurtain.Duration", IronCurtainDuration);
    IronCurtainKillInfantry = ini.Get_Bool(ini_name, "IronCurtain.KillInfantry", IronCurtainKillInfantry);

    IsInitialized = true;
    
    return true;
}
