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
#include <algorithm>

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
#include "infantrytype.h"
#include "weapontype.h"
#include "warheadtype.h"
#include "findmake.h"
#include "swizzle.h"
#include "vinifera_saveload.h"
#include "vinifera_util.h"

#include <cmath>
#include <cstdio>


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
    ShowRange(true),
    RangeIndicator(0.0),
    IsRangeIndicatorColorSet(false),
    RangeIndicatorColor(255, 255, 255),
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
    IronCurtainKillInfantry(false),
    LightningDeferment(0),
    LightningDuration(180),
    LightningHitDelay(10),
    LightningScatterDelay(5),
    LightningSeparation(3),
    LightningDamage(250),
    LightningWarhead(nullptr),
    LightningStrikeDelay(20),
    LightningCloudHeight(0),
    LightningClouds(),
    LightningBolts(),
    LightningExplosions(),
    LightningSounds(),
    LightningDrawBolt(false),
    LightningBoltColor1(240, 240, 255),
    LightningBoltColor2(230, 230, 240),
    LightningBoltColor3(0, 0, 0),
    LightningBoltDuration(10),
    LightningBoltHeight(20800),
    LightningDarkness(0),
    LightningDarknessFadeIn(60),
    LightningDarknessFadeOut(60),
    LightningDarknessRange(0.0),
    LightningDarknessRed(0),
    LightningDarknessGreen(0),
    LightningDarknessBlue(0),
    LightningCloudDelay(0),
    LightningCloudCount(1),
    MutateInto(),
    MutateKeepOwner(false),
    MutateIgnore(),
    MutateIgnoreCyborg(false),
    MutateAnimation(nullptr),
    MutateDamage(0),
    ForceShieldDuration(300),
    ForceShieldPowerOutage(1000),
    ForceShieldAllies(false),
    ForceShieldUnits(false),
    ForceShieldAnimation(nullptr),
    ForceShieldSound(VOC_NONE),
    DominatorDelay(0),
    DominatorFirstAnim(nullptr),
    DominatorFirstAnimHeight(0),
    DominatorSecondAnim(nullptr),
    DominatorRipple(true),
    DominatorDamage(0),
    DominatorWarhead(nullptr),
    DominatorCapture(true),
    DominatorCaptureBuildings(false),
    ChronoKillInfantry(true),
    ChronoKillUnwarpable(true),
    ChronoWarpOutAnim(nullptr),
    ChronoWarpInAnim(nullptr),
    ChronoPlacementAnim(nullptr),
    ChronoBlastAnim(nullptr),
    ChronoBlastDestAnim(nullptr),
    ChronoSinkAnim(nullptr),
    MutateWarhead(nullptr),
    VeinGrowDelay(3),
    VeinDuration(900),
    VeinShrinkDelay(3),
    VeinOnBuildings(false),
    VeinDamage(-1),
    VeinWarhead(nullptr),
    VeinCoreAnim(nullptr),
    VeinCoreEndAnim(nullptr),
    VeinImpactAnim(nullptr),
    VeinLaunchAnim(nullptr),
    VeinLaunchDelay(0),
    VeinLaunchAngle(70),
    VeinMonster(false),
    VeinMonsterDuration(0),
    VeinField(true),
    VeinMonsterPrepare(false),
    VeinMonsterBuildings(true),
    PodTypes(),
    PodMinimum(3),
    PodMaximum(5),
    PodHeight(2000),
    PodAngle(60),
    PodDelay(5),
    PodVeterancy(2),
    PodImpactAnim(nullptr),
    PodMarkAnim(nullptr),
    PodEntryAnim(nullptr),
    IsPodEntryRule(true),
    FiendTypes(),
    FiendMinimum(4),
    FiendMaximum(6),
    FiendQuakeDuration(45),
    FiendQuakeStrength(4),
    FiendQuakeSound(VOC_NONE),
    FiendDigAnim(nullptr),
    FiendDelay(8),
    FiendEmergeDelay(20),
    FiendMaxRange(15)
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
    ParaDropNum(noinit),
    LightningClouds(noinit),
    LightningBolts(noinit),
    LightningExplosions(noinit),
    LightningSounds(noinit),
    MutateInto(noinit),
    MutateIgnore(noinit),
    PodTypes(noinit),
    FiendTypes(noinit),
    LightningBoltColor1(noinit),
    RangeIndicatorColor(noinit),
    LightningBoltColor2(noinit),
    LightningBoltColor3(noinit)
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
    LightningClouds.Clear();
    LightningBolts.Clear();
    LightningExplosions.Clear();
    LightningSounds.Clear();
    MutateInto.Clear();
    MutateIgnore.Clear();
    PodTypes.Clear();
    FiendTypes.Clear();

    HRESULT hr = AbstractTypeClassExtension::Load(pStm);
    if (FAILED(hr)) {
        return E_FAIL;
    }

    new (this) SuperWeaponTypeClassExtension(NoInitClass());

    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(Animation, "Animation");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(SpyPlaneType, "SpyPlaneType");

    ParaDropTypes.Load_Self(pStm);
    ParaDropNum.Load_Self(pStm);
    LightningClouds.Load_Self(pStm);
    LightningBolts.Load_Self(pStm);
    LightningExplosions.Load_Self(pStm);
    LightningSounds.Load_Self(pStm);
    MutateInto.Load_Self(pStm);
    MutateIgnore.Load_Self(pStm);
    PodTypes.Load_Self(pStm);
    FiendTypes.Load_Self(pStm);

    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(ParaDropAircraft, "ParaDropAircraft");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP_LIST(ParaDropTypes, "ParaDropTypes");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(ParaBombAircraft, "ParaBombAircraft");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(ParaBombWeapon, "ParaBombWeapon");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(LightningWarhead, "LightningWarhead");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP_LIST(LightningClouds, "LightningClouds");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP_LIST(LightningBolts, "LightningBolts");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP_LIST(LightningExplosions, "LightningExplosions");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP_LIST(MutateInto, "MutateInto");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP_LIST(MutateIgnore, "MutateIgnore");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(MutateAnimation, "MutateAnimation");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(MutateWarhead, "MutateWarhead");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(VeinWarhead, "VeinWarhead");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(VeinCoreAnim, "VeinCoreAnim");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(VeinCoreEndAnim, "VeinCoreEndAnim");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(VeinImpactAnim, "VeinImpactAnim");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(VeinLaunchAnim, "VeinLaunchAnim");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP_LIST(PodTypes, "PodTypes");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(PodImpactAnim, "PodImpactAnim");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(PodMarkAnim, "PodMarkAnim");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(PodEntryAnim, "PodEntryAnim");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP_LIST(FiendTypes, "FiendTypes");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(FiendDigAnim, "FiendDigAnim");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(ForceShieldAnimation, "ForceShieldAnimation");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(DominatorFirstAnim, "DominatorFirstAnim");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(DominatorSecondAnim, "DominatorSecondAnim");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(DominatorWarhead, "DominatorWarhead");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(ChronoWarpOutAnim, "ChronoWarpOutAnim");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(ChronoWarpInAnim, "ChronoWarpInAnim");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(ChronoPlacementAnim, "ChronoPlacementAnim");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(ChronoBlastAnim, "ChronoBlastAnim");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(ChronoBlastDestAnim, "ChronoBlastDestAnim");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(ChronoSinkAnim, "ChronoSinkAnim");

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
    LightningClouds.Save_Self(pStm);
    LightningBolts.Save_Self(pStm);
    LightningExplosions.Save_Self(pStm);
    LightningSounds.Save_Self(pStm);
    MutateInto.Save_Self(pStm);
    MutateIgnore.Save_Self(pStm);
    PodTypes.Save_Self(pStm);
    FiendTypes.Save_Self(pStm);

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
    crc(LightningDeferment);
    crc(LightningDuration);
    crc(LightningHitDelay);
    crc(LightningScatterDelay);
    crc(LightningSeparation);
    crc(LightningDamage);
    crc(LightningStrikeDelay);
    crc(LightningCloudHeight);
    crc(LightningClouds.Count());
    crc(LightningBolts.Count());
    crc(LightningExplosions.Count());
    crc(LightningSounds.Count());
    crc(LightningDrawBolt);
    crc(LightningBoltDuration);
    crc(LightningBoltHeight);
    crc(LightningDarkness);
    crc(LightningDarknessFadeIn);
    crc(LightningDarknessFadeOut);
    crc(LightningCloudDelay);
    crc(LightningCloudCount);
    crc(MutateKeepOwner);
    crc(MutateInto.Count());
    crc(MutateIgnore.Count());
    crc(MutateIgnoreCyborg);
    crc(MutateDamage);
    crc(ForceShieldDuration);
    crc(ForceShieldPowerOutage);
    crc(ForceShieldAllies);
    crc(ForceShieldUnits);
    crc(DominatorDelay);
    crc(DominatorDamage);
    crc(DominatorCapture);
    crc(DominatorCaptureBuildings);
    crc(ChronoKillInfantry);
    crc(ChronoKillUnwarpable);
    crc(VeinGrowDelay);
    crc(VeinDuration);
    crc(VeinShrinkDelay);
    crc(VeinOnBuildings);
    crc(VeinDamage);
    crc(VeinLaunchDelay);
    crc(VeinLaunchAngle);
    crc(VeinMonster);
    crc(VeinMonsterDuration);
    crc(VeinField);
    crc(VeinMonsterPrepare);
    crc(VeinMonsterBuildings);
    crc(PodTypes.Count());
    crc(PodMinimum);
    crc(PodMaximum);
    crc(PodHeight);
    crc(PodAngle);
    crc(PodDelay);
    crc(PodVeterancy);
    crc(IsPodEntryRule);
    crc(FiendTypes.Count());
    crc(FiendMinimum);
    crc(FiendMaximum);
    crc(FiendQuakeDuration);
    crc(FiendDelay);
    crc(FiendEmergeDelay);
    crc(FiendMaxRange);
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
    ShowRange = ini.Get_Bool(ini_name, "SW.ShowRange", ShowRange);
    RangeIndicator = ini.Get_Float(ini_name, "SW.RangeIndicator", RangeIndicator);
    if (ini.Is_Present(ini_name, "SW.RangeIndicatorColor")) {
        RangeIndicatorColor = ini.Get_RGBColor(ini_name, "SW.RangeIndicatorColor", RangeIndicatorColor);
        IsRangeIndicatorColorSet = true;
    }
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

    LightningDeferment = ini.Get_Int(ini_name, "Lightning.Deferment", LightningDeferment);
    LightningDuration = ini.Get_Int(ini_name, "Lightning.Duration", LightningDuration);
    LightningHitDelay = ini.Get_Int(ini_name, "Lightning.HitDelay", LightningHitDelay);
    LightningScatterDelay = ini.Get_Int(ini_name, "Lightning.ScatterDelay", LightningScatterDelay);
    LightningSeparation = ini.Get_Int(ini_name, "Lightning.Separation", LightningSeparation);
    LightningDamage = ini.Get_Int(ini_name, "Lightning.Damage", LightningDamage);
    LightningWarhead = TGet_Class(ini, ini_name, "Lightning.Warhead", const_cast<WarheadTypeClass *>(LightningWarhead));
    LightningStrikeDelay = ini.Get_Int(ini_name, "Lightning.StrikeDelay", LightningStrikeDelay);
    LightningCloudHeight = ini.Get_Int(ini_name, "Lightning.CloudHeight", LightningCloudHeight);
    LightningClouds = TGet_TypeList(ini, ini_name, "Lightning.Clouds", LightningClouds);
    LightningBolts = TGet_TypeList(ini, ini_name, "Lightning.Bolts", LightningBolts);
    LightningExplosions = TGet_TypeList(ini, ini_name, "Lightning.Explosions", LightningExplosions);
    LightningSounds = Get_VocTypes(ini, ini_name, "Lightning.Sounds", LightningSounds);
    LightningDrawBolt = ini.Get_Bool(ini_name, "Lightning.DrawBolt", LightningDrawBolt);
    LightningBoltColor1 = ini.Get_RGBColor(ini_name, "Lightning.BoltColor1", LightningBoltColor1);
    LightningBoltColor2 = ini.Get_RGBColor(ini_name, "Lightning.BoltColor2", LightningBoltColor2);
    LightningBoltColor3 = ini.Get_RGBColor(ini_name, "Lightning.BoltColor3", LightningBoltColor3);
    LightningBoltDuration = ini.Get_Int(ini_name, "Lightning.BoltDuration", LightningBoltDuration);
    LightningBoltHeight = ini.Get_Int(ini_name, "Lightning.BoltHeight", LightningBoltHeight);
    LightningDarkness = int(ini.Get_Float(ini_name, "Lightning.Darkness", LightningDarkness / 1000.0) * 1000.0 + 0.5);
    LightningDarknessFadeIn = ini.Get_Int(ini_name, "Lightning.DarknessFadeIn", LightningDarknessFadeIn);
    LightningDarknessFadeOut = ini.Get_Int(ini_name, "Lightning.DarknessFadeOut", LightningDarknessFadeOut);
    LightningDarknessRange = ini.Get_Float(ini_name, "Lightning.DarknessRange", LightningDarknessRange);

    char tint_buffer[64];
    if (ini.Get_String(ini_name, "Lightning.DarknessTint", "", tint_buffer, sizeof(tint_buffer)) > 0) {
        double red = 0.0;
        double green = 0.0;
        double blue = 0.0;
        if (std::sscanf(tint_buffer, "%lf,%lf,%lf", &red, &green, &blue) == 3) {
            LightningDarknessRed = int(std::lround(red * 1000.0));
            LightningDarknessGreen = int(std::lround(green * 1000.0));
            LightningDarknessBlue = int(std::lround(blue * 1000.0));
        } else {
            DEBUG_WARNING("SuperWeaponType \"{}\": Lightning.DarknessTint=\"{}\" is not \"red,green,blue\", the value is ignored.\n", ini_name, tint_buffer);
        }
    }

    LightningCloudDelay = ini.Get_Int(ini_name, "Lightning.CloudDelay", LightningCloudDelay);
    LightningCloudCount = ini.Get_Int(ini_name, "Lightning.CloudCount", LightningCloudCount);

    MutateInto = TGet_TypeList(ini, ini_name, "Mutate.Into", MutateInto);
    MutateKeepOwner = ini.Get_Bool(ini_name, "Mutate.KeepOwner", MutateKeepOwner);
    MutateIgnore = TGet_TypeList(ini, ini_name, "Mutate.Ignore", MutateIgnore);
    MutateIgnoreCyborg = ini.Get_Bool(ini_name, "Mutate.IgnoreCyborg", MutateIgnoreCyborg);
    MutateAnimation = TGet_Class(ini, ini_name, "Mutate.Animation", const_cast<AnimTypeClass *>(MutateAnimation));
    MutateDamage = ini.Get_Int(ini_name, "Mutate.Damage", MutateDamage);

    ForceShieldDuration = ini.Get_Int(ini_name, "ForceShield.Duration", ForceShieldDuration);
    ForceShieldPowerOutage = ini.Get_Int(ini_name, "ForceShield.PowerOutage", ForceShieldPowerOutage);
    ForceShieldAllies = ini.Get_Bool(ini_name, "ForceShield.Allies", ForceShieldAllies);
    ForceShieldUnits = ini.Get_Bool(ini_name, "ForceShield.Units", ForceShieldUnits);
    ForceShieldAnimation = TGet_Class(ini, ini_name, "ForceShield.Animation", const_cast<AnimTypeClass *>(ForceShieldAnimation));
    ForceShieldSound = ini.Get_VocType(ini_name, "ForceShield.Sound", ForceShieldSound);

    DominatorDelay = ini.Get_Int(ini_name, "Dominator.Delay", DominatorDelay);
    DominatorFirstAnim = TGet_Class(ini, ini_name, "Dominator.FirstAnim", const_cast<AnimTypeClass *>(DominatorFirstAnim));
    DominatorFirstAnimHeight = ini.Get_Int(ini_name, "Dominator.FirstAnimHeight", DominatorFirstAnimHeight);
    DominatorSecondAnim = TGet_Class(ini, ini_name, "Dominator.SecondAnim", const_cast<AnimTypeClass *>(DominatorSecondAnim));
    DominatorRipple = ini.Get_Bool(ini_name, "Dominator.Ripple", DominatorRipple);
    DominatorDamage = ini.Get_Int(ini_name, "Dominator.Damage", DominatorDamage);
    DominatorWarhead = TGet_Class(ini, ini_name, "Dominator.Warhead", const_cast<WarheadTypeClass *>(DominatorWarhead));
    DominatorCapture = ini.Get_Bool(ini_name, "Dominator.Capture", DominatorCapture);
    DominatorCaptureBuildings = ini.Get_Bool(ini_name, "Dominator.CaptureBuildings", DominatorCaptureBuildings);

    ChronoKillInfantry = ini.Get_Bool(ini_name, "Chrono.KillInfantry", ChronoKillInfantry);
    ChronoKillUnwarpable = ini.Get_Bool(ini_name, "Chrono.KillUnwarpable", ChronoKillUnwarpable);
    ChronoWarpOutAnim = TGet_Class(ini, ini_name, "Chrono.WarpOutAnim", const_cast<AnimTypeClass *>(ChronoWarpOutAnim));
    ChronoWarpInAnim = TGet_Class(ini, ini_name, "Chrono.WarpInAnim", const_cast<AnimTypeClass *>(ChronoWarpInAnim));
    ChronoPlacementAnim = TGet_Class(ini, ini_name, "Chrono.PlacementAnim", const_cast<AnimTypeClass *>(ChronoPlacementAnim));
    ChronoBlastAnim = TGet_Class(ini, ini_name, "Chrono.BlastAnim", const_cast<AnimTypeClass *>(ChronoBlastAnim));
    ChronoBlastDestAnim = TGet_Class(ini, ini_name, "Chrono.BlastDestAnim", const_cast<AnimTypeClass *>(ChronoBlastDestAnim));
    ChronoSinkAnim = TGet_Class(ini, ini_name, "Chrono.SinkAnim", const_cast<AnimTypeClass *>(ChronoSinkAnim));
    MutateWarhead = TGet_Class(ini, ini_name, "Mutate.Warhead", const_cast<WarheadTypeClass *>(MutateWarhead));

    VeinGrowDelay = std::max(0, ini.Get_Int(ini_name, "Veins.GrowDelay", VeinGrowDelay));
    VeinDuration = std::max(0, ini.Get_Int(ini_name, "Veins.Duration", VeinDuration));
    VeinShrinkDelay = std::max(0, ini.Get_Int(ini_name, "Veins.ShrinkDelay", VeinShrinkDelay));
    VeinOnBuildings = ini.Get_Bool(ini_name, "Veins.OnBuildings", VeinOnBuildings);
    VeinDamage = ini.Get_Int(ini_name, "Veins.Damage", VeinDamage);
    VeinWarhead = TGet_Class(ini, ini_name, "Veins.Warhead", const_cast<WarheadTypeClass *>(VeinWarhead));
    VeinCoreAnim = TGet_Class(ini, ini_name, "Veins.CoreAnim", const_cast<AnimTypeClass *>(VeinCoreAnim));
    VeinCoreEndAnim = TGet_Class(ini, ini_name, "Veins.CoreEndAnim", const_cast<AnimTypeClass *>(VeinCoreEndAnim));
    VeinImpactAnim = TGet_Class(ini, ini_name, "Veins.ImpactAnim", const_cast<AnimTypeClass *>(VeinImpactAnim));
    VeinLaunchAnim = TGet_Class(ini, ini_name, "Veins.LaunchAnim", const_cast<AnimTypeClass *>(VeinLaunchAnim));
    VeinLaunchDelay = std::max(0, ini.Get_Int(ini_name, "Veins.LaunchDelay", VeinLaunchDelay));
    VeinLaunchAngle = std::clamp(ini.Get_Int(ini_name, "Veins.LaunchAngle", VeinLaunchAngle), 20, 85);
    VeinMonster = ini.Get_Bool(ini_name, "Veins.Monster", VeinMonster);
    VeinMonsterDuration = std::max(0, ini.Get_Int(ini_name, "Veins.MonsterDuration", VeinMonsterDuration));
    VeinField = ini.Get_Bool(ini_name, "Veins.Field", VeinField);
    VeinMonsterPrepare = ini.Get_Bool(ini_name, "Veins.MonsterPrepare", VeinMonsterPrepare);
    VeinMonsterBuildings = ini.Get_Bool(ini_name, "Veins.MonsterBuildings", VeinMonsterBuildings);

    PodTypes = ParaDropSuperWeaponType::Read_Types(ini, ini_name, "Pod.Types", PodTypes);
    PodMinimum = std::max(0, ini.Get_Int(ini_name, "Pod.Minimum", PodMinimum));
    PodMaximum = std::max(PodMinimum, ini.Get_Int(ini_name, "Pod.Maximum", PodMaximum));
    PodHeight = std::max(int(CELL_LEPTON_W), ini.Get_Int(ini_name, "Pod.Height", PodHeight));
    PodAngle = std::clamp(ini.Get_Int(ini_name, "Pod.Angle", PodAngle), 20, 90);
    PodDelay = std::max(0, ini.Get_Int(ini_name, "Pod.Delay", PodDelay));
    PodImpactAnim = TGet_Class(ini, ini_name, "Pod.ImpactAnim", const_cast<AnimTypeClass *>(PodImpactAnim));
    PodMarkAnim = TGet_Class(ini, ini_name, "Pod.MarkAnim", const_cast<AnimTypeClass *>(PodMarkAnim));

    char entry_buffer[64];
    if (ini.Get_String(ini_name, "Pod.AtmosphereEntry", "", entry_buffer, sizeof(entry_buffer)) > 0) {
        IsPodEntryRule = false;
        PodEntryAnim = !strcasecmp(entry_buffer, "none") ? nullptr : AnimTypeClass::Find_Or_Make(entry_buffer);
    }

    char veterancy_buffer[32];
    if (ini.Get_String(ini_name, "Pod.Veterancy", "", veterancy_buffer, sizeof(veterancy_buffer)) > 0) {
        if (!strcasecmp(veterancy_buffer, "rookie")) {
            PodVeterancy = 0;
        } else if (!strcasecmp(veterancy_buffer, "veteran")) {
            PodVeterancy = 1;
        } else if (!strcasecmp(veterancy_buffer, "elite")) {
            PodVeterancy = 2;
        } else {
            DEBUG_WARNING("SuperWeaponType \"{}\": unknown Pod.Veterancy=\"{}\" (rookie, veteran or elite), the value is ignored.\n", ini_name, veterancy_buffer);
        }
    }

    FiendTypes = ParaDropSuperWeaponType::Read_Types(ini, ini_name, "Fiend.Types", FiendTypes);
    FiendMinimum = std::max(0, ini.Get_Int(ini_name, "Fiend.Minimum", FiendMinimum));
    FiendMaximum = std::max(FiendMinimum, ini.Get_Int(ini_name, "Fiend.Maximum", FiendMaximum));
    FiendQuakeDuration = std::max(0, ini.Get_Int(ini_name, "Fiend.QuakeDuration", FiendQuakeDuration));
    FiendQuakeStrength = std::clamp(ini.Get_Int(ini_name, "Fiend.QuakeStrength", FiendQuakeStrength), 0, 20);
    FiendQuakeSound = ini.Get_VocType(ini_name, "Fiend.QuakeSound", FiendQuakeSound);
    FiendDelay = std::max(0, ini.Get_Int(ini_name, "Fiend.Delay", FiendDelay));
    FiendEmergeDelay = std::max(0, ini.Get_Int(ini_name, "Fiend.EmergeDelay", FiendEmergeDelay));
    FiendMaxRange = std::clamp(ini.Get_Int(ini_name, "Fiend.MaxRange", FiendMaxRange), 0, 64);

    /**
     *  The dig animation defaults to DIG for this type; "none" for none.
     */
    char dig_buffer[64];
    if (ini.Get_String(ini_name, "Fiend.DigAnim", "", dig_buffer, sizeof(dig_buffer)) > 0) {
        FiendDigAnim = !strcasecmp(dig_buffer, "none") ? nullptr : AnimTypeClass::Find_Or_Make(dig_buffer);
    } else if (FiendDigAnim == nullptr) {
        const NewSuperWeaponType *new_type = NewSuperWeaponType::Get(NewType);
        if (new_type != nullptr && std::strcmp(new_type->Type_Name(), "FiendSwarm") == 0) {
            const AnimType dig = AnimTypeClass::From_Name("DIG");
            if (dig != ANIM_NONE) {
                FiendDigAnim = AnimTypes[dig];
            }
        }
    }

    IsInitialized = true;
    
    return true;
}


/**
 *  The radius in cells of the range circle drawn while targeting, 0 if none
 *  is drawn. Display only.
 *
 *  @author: Aftermath
 */
double SuperWeaponTypeClassExtension::Indicator_Range() const
{
    if (!ShowRange) {
        return 0.0;
    }

    if (RangeIndicator > 0.0) {
        return RangeIndicator;
    }

    /**
     *  New types know their effect range (including their default).
     */
    const NewSuperWeaponType *new_type = NewSuperWeaponType::Get(NewType);
    if (new_type != nullptr) {
        return new_type->Indicator_Range(This());
    }

    /**
     *  Original types never read SW.Range=, it only sets the circle.
     */
    return (Range > 0.0) ? Range : 0.0;
}
