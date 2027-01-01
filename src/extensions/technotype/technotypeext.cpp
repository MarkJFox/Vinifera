/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Extended TechnoTypeClass class.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "always.h"

#include "technotypeext.h"

#include "aircrafttype.h"
#include "infantrytype.h"
#include "animtype.h"
#include "bsurface.h"
#include "ccini.h"
#include "filepng.h"
#include "sessionext.h"
#include "swizzle.h"
#include "bsurface.h"
#include "tibsun_globals.h"
#include "vinifera_util.h"
#include "spritecollection.h"
#include "vinifera_saveload.h"
#include "vinifera_globals.h"
#include "asserthandler.h"
#include "animtype.h"
#include "debughandler.h"
#include "findmake.h"
#include "rules.h"
#include "jumpjetlocomotion.h"
#include "wwcrc.h"
#include "spawner.h"
#include "technotype.h"
#include "tibsun_globals.h"
#include "unittype.h"
#include "unittypeext.h"
#include "weapontype.h"
#include "vinifera_saveload.h"
#include "vinifera_util.h"

#include <algorithm>
#include <cstdio>
#include <iterator>
#include <string>


/**
 *  Class constructor.
 *
 *  @author: CCHyper
 */
TechnoTypeClassExtension::TechnoTypeClassExtension(const TechnoTypeClass *this_ptr) :
    ObjectTypeClassExtension(this_ptr),
    CloakSound(VOC_NONE),
    UncloakSound(VOC_NONE),
    IsShakeScreen(false),
    IsImmuneToEMP(false),
    IsImmuneToPsionics(false),
    IsImmuneToRadiation(false),
    IsCanPassiveAcquire(true),
    IsCanRetaliate(true),
    IsLegalTargetComputer(true),
    ShakePixelYHi(0),
    ShakePixelYLo(0),
    ShakePixelXHi(0),
    ShakePixelXLo(0),
    UnloadingClass(nullptr),
    SoylentValue(-1),
    EnterTransportSound(VOC_NONE),
    LeaveTransportSound(VOC_NONE),
    VoiceCapture(),
    VoiceEnter(),
    VoiceDeploy(),
    VoiceHarvest(),
    SpecialPipIndex(-1),
    PipWrap(0),
    IdleRate(0),
    CameoImageSurface(nullptr),
    IsSortCameoAsBaseDefense(false),
    Description(""),
    IsFilterFromBandBoxSelection(false),
    CrewCount(1),
    IsMissileSpawn(false),
    Spawns(nullptr),
    SpawnReloadRate(0),
    SpawnRegenRate(0),
    SpawnSpawnRate(20),
    SpawnLogicRate(10),
    SpawnsNumber(0),
    SecondSpawnOffset(0, 0, 0),
    MaxRandomSpawnOffset(0),
    IsDontScore(false),
    IsSpawned(false),
    RequiredHouses(-1),
    ForbiddenHouses(-1),
    TargetZoneScan(TZST_SAME),
    IsDecloakToFire(true),
    _JumpjetTurnRate(std::numeric_limits<int>::min()),
    _JumpjetSpeed(std::numeric_limits<int>::min()),
    _JumpjetClimb(-std::numeric_limits<double>::max()),
    _JumpjetCruiseHeight(std::numeric_limits<int>::min()),
    _JumpjetAcceleration(-std::numeric_limits<double>::max()),
    _JumpjetWobblesPerSecond(-std::numeric_limits<double>::max()),
    _JumpjetWobbleDeviation(std::numeric_limits<int>::min()),
    _JumpjetCloakDetectionRadius(std::numeric_limits<int>::min()),
    JumpjetNoWobbles(false),
    IsBalloonHover(false),
    IsNaval(false),
    BuiltAt(),
    BuildTimeMultiplier(1.0f),
    IsOpportunityFire(false),
    WakeAnim(nullptr),
    WakeAnimRate(10),                   // Default DriveLocomotion value.
    IdleWakeAnim(nullptr),
    IsHideWakeWhenCloaked(false),
    IsTrackMarks(false),
    IsTrackMarkTreads(true),
    IsTrackMarkOnRoads(false),
    TrackMarkOffset(50),
    TrackMarkWidth(28),
    TrackMarkStepFrames(-1, -1),
    TrackMarkLength(100),
    TrackMarkStepAhead(0),
    TrackMarkPixelShift(0),
    TrackMarkColor(90, 70, 50),
    TrackMarkOpacity(50),
    TrackMarkDuration(450),
    TurretShadow(-1),
    IsUseTurretShadow(false),
    SelfHealingCap(-1),
    SelfHealingRate(-1),
    SelfHealingStep(-1),
    IsDetectDisguise(false),
    IronCurtainPriorityTarget(false),
    EscortRange(-1),
    AbandonTargetEscortRange(-1),
    ScrapExplosion(),
    VeteranSightRange(-1),
    EliteSightRange(-1),
    IsSlaveMiner(false),
    SlaveMinerHarvestRadius(-1),
    SlaveMinerShortScan(-1),
    SlaveMinerLongScan(-1),
    SlaveMinerScanCorrection(-1),
    SlaveMinerKickFrameDelay(-1),
    IsSlaveMinerRepairable(true),
    SlaveMinerSlave(nullptr),
    SlaveMinerSlaveCount(5),
    SlaveMinerRegenRate(500),
    SlaveMinerReloadRate(25),
    SlaveMinerSlaveScan(-1),
    SlaveMinerHarvestRate(-1),
    PaletteName(),
    CameoPaletteName(),
    GapRadiusInCells(0),
    DeathWeapon(nullptr),
    IsGattling(false),
    WeaponStages(1),
    RateUp(0),
    RateDown(0),
    GattlingStage(),
    GattlingEliteStage(),
    GattlingWeapons(),
    GattlingEliteWeapons(),
    Size(1.0),
    IsParasiteable(true),
    SuppressionThreshold(0),
    ChargeSpeedMultiplier(1.0),
    IsImmuneToMindControl(false),
    IsMindControlPips(false),
    LeptonMindControlOffset(70),
    MindControlRingOffset(140),
    MindClearedSound(VOC_NONE)
{
    std::fill(std::begin(TrackMarkLegs), std::end(TrackMarkLegs), TPoint3D<int>(-1, 0, 0));
}


/**
 *  Class no-init constructor.
 *  
 *  @author: CCHyper
 */
TechnoTypeClassExtension::TechnoTypeClassExtension(const NoInitClass &noinit) :
    ObjectTypeClassExtension(noinit),
    VoiceCapture(noinit),
    VoiceEnter(noinit),
    VoiceDeploy(noinit),
    VoiceHarvest(noinit),
    BuiltAt(noinit),
    ScrapExplosion(noinit),
    PaletteName(noinit),
    CameoPaletteName(noinit)
{
}


/**
 *  Class destructor.
 *  
 *  @author: CCHyper
 */
TechnoTypeClassExtension::~TechnoTypeClassExtension()
{
    delete CameoImageSurface;
    CameoImageSurface = nullptr;
}


/**
 *  Initializes an object from the stream where it was saved previously.
 *  
 *  @author: CCHyper
 */
HRESULT TechnoTypeClassExtension::Load(IStream *pStm)
{
    VoiceCapture.Clear();
    VoiceEnter.Clear();
    VoiceDeploy.Clear();
    VoiceHarvest.Clear();
    BuiltAt.Clear();
    ScrapExplosion.Clear();

    HRESULT hr = ObjectTypeClassExtension::Load(pStm);
    if (FAILED(hr)) {
        return E_FAIL;
    }

    VoiceCapture.Load_Self(pStm);
    VoiceEnter.Load_Self(pStm);
    VoiceDeploy.Load_Self(pStm);
    VoiceHarvest.Load_Self(pStm);
    BuiltAt.Load_Self(pStm);
    ScrapExplosion.Load_Self(pStm);

    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(UnloadingClass, "UnloadingClass");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(Spawns, "Spawns");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(SlaveMinerSlave, "SlaveMinerSlave");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(WakeAnim, "WakeAnim");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(IdleWakeAnim, "IdleWakeAnim");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(DeathWeapon, "DeathWeapon");

    for (int i = 0; i < GATTLING_STAGES_MAX * 2; ++i) {
        VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(GattlingWeapons[i].Weapon, "GattlingWeapons");
        VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(GattlingEliteWeapons[i].Weapon, "GattlingEliteWeapons");
    }

    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP_LIST(BuiltAt, "BuiltAt");
    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP_LIST(ScrapExplosion, "ScrapExplosion");

    /**
     *  The cameo image surface pointer read from the stream belongs to the
     *  session that wrote the save, so clear it. TechnoTypeClass::Get_Cameo_Data
     *  re-fetches both the cameo shape and this surface on demand.
     */
    CameoImageSurface = nullptr;

    return hr;
}


/**
 *  Saves an object to the specified stream.
 *  
 *  @author: CCHyper
 */
HRESULT TechnoTypeClassExtension::Save(IStream *pStm, BOOL fClearDirty)
{
    HRESULT hr = ObjectTypeClassExtension::Save(pStm, fClearDirty);
    if (FAILED(hr)) {
        return hr;
    }

    VoiceCapture.Save_Self(pStm);
    VoiceEnter.Save_Self(pStm);
    VoiceDeploy.Save_Self(pStm);
    VoiceHarvest.Save_Self(pStm);
    BuiltAt.Save_Self(pStm);
    ScrapExplosion.Save_Self(pStm);

    return hr;
}


/**
 *  Retrieves the size of the stream needed to save the object.
 * 
 *  @author: CCHyper, tomsons26
 */
LONG TechnoTypeClassExtension::GetSizeMax(ULARGE_INTEGER *pcbSize)
{
    if (!pcbSize) {
        return E_POINTER;
    }

    pcbSize->LowPart += VoiceCapture.Count() * sizeof(uint32_t);
    pcbSize->LowPart += VoiceEnter.Count() * sizeof(uint32_t);
    pcbSize->LowPart += VoiceDeploy.Count() * sizeof(uint32_t);
    pcbSize->LowPart += VoiceHarvest.Count() * sizeof(uint32_t);

    return S_OK;
}




/**
 *  Compute a unique crc value for this instance.
 *  
 *  @author: CCHyper
 */
void TechnoTypeClassExtension::Object_CRC(CRCEngine &crc) const
{
    crc(IsShakeScreen);
    crc(IsImmuneToEMP);
    crc(IsImmuneToPsionics);
    crc(IsImmuneToRadiation);
    crc(ShakePixelYHi);
    crc(ShakePixelYLo);
    crc(ShakePixelXHi);
    crc(ShakePixelXLo);
    crc(SoylentValue);
    crc(IsLegalTargetComputer);
    crc(Spawns->Fetch_Heap_ID());
    crc(SpawnRegenRate);
    crc(SpawnReloadRate);
    crc(SpawnsNumber);
    crc(TargetZoneScan);
    crc(IsDecloakToFire);
    crc(_JumpjetTurnRate);
    crc(_JumpjetSpeed);
    crc(_JumpjetClimb);
    crc(_JumpjetCruiseHeight);
    crc(_JumpjetAcceleration);
    crc(_JumpjetWobblesPerSecond);
    crc(_JumpjetWobbleDeviation);
    crc(_JumpjetCloakDetectionRadius);
    crc(JumpjetNoWobbles);
    crc(IsNaval);
    crc(BuiltAt.Count());
    crc(IsOpportunityFire);
    crc(WakeAnimRate);
    crc(IsHideWakeWhenCloaked);
    crc(SelfHealingCap);
    crc(SelfHealingRate);
    crc(SelfHealingStep);
    crc(IsDetectDisguise);
    crc(IronCurtainPriorityTarget);
    crc(EscortRange);
    crc(AbandonTargetEscortRange);
    crc(VeteranSightRange);
    crc(EliteSightRange);
    crc(IsSlaveMiner);
    crc(SlaveMinerHarvestRadius);
    crc(SlaveMinerShortScan);
    crc(SlaveMinerLongScan);
    crc(SlaveMinerScanCorrection);
    crc(SlaveMinerKickFrameDelay);
    crc(IsSlaveMinerRepairable);
    crc(SlaveMinerSlaveCount);
    crc(SlaveMinerRegenRate);
    crc(SlaveMinerReloadRate);
    crc(SlaveMinerSlaveScan);
    crc(SlaveMinerHarvestRate);
    crc(GapRadiusInCells);
    crc(DeathWeapon ? DeathWeapon->Fetch_Heap_ID() : -1);
    crc(Size);
    crc(IsImmuneToMindControl);
    crc(IsParasiteable);
    crc(SuppressionThreshold);
    crc(ChargeSpeedMultiplier);
    crc(IsGattling);
    if (IsGattling) {
        crc(WeaponStages);
        crc(RateUp);
        crc(RateDown);
        for (int i = 0; i < WeaponStages; ++i) {
            crc(GattlingStage[i]);
            crc(GattlingEliteStage[i]);
        }
        for (int i = 0; i < WeaponStages * 2; ++i) {
            crc(GattlingWeapons[i].Weapon ? GattlingWeapons[i].Weapon->Fetch_Heap_ID() : -1);
            crc(GattlingEliteWeapons[i].Weapon ? GattlingEliteWeapons[i].Weapon->Fetch_Heap_ID() : -1);
        }
    }
}


/**
 *  #issue-1161
 *
 *  Fetches the target zone scan type from the INI database.
 *
 *  @author: Rampastring
 */
TargetZoneScanType _Get_TargetZoneScanType(CCINIClass& ini, const char* section, const char* entry, const TargetZoneScanType defvalue)
{
    char buffer[1024];

    if (ini.Get_String(section, entry, nullptr, buffer, sizeof(buffer)) > 0) {
        if (std::strncmp("Same", buffer, sizeof("Same")) == 0) {
            return TZST_SAME;
        }

        if (std::strncmp("Any", buffer, sizeof("Any")) == 0) {
            return TZST_ANY;
        }

        if (std::strncmp("InRange", buffer, sizeof("InRange")) == 0) {
            return TZST_INRANGE;
        }
    }

    return defvalue;
}


/**
 *  Fetches the extension data from the INI database.  
 *  
 *  @author: CCHyper
 */
bool TechnoTypeClassExtension::Read_INI(CCINIClass &ini)
{
    if (!ObjectTypeClassExtension::Read_INI(ini)) {
        return false;
    }

    const char *ini_name = Name();
    const char *graphic_name = Graphic_Name();

    //if (!ArtINI.Is_Present(graphic_name)) {
    //    return false;
    //}

    /**
     *  #issue-407
     * 
     *  Allow WalkRate to be optionally loaded from ART.INI image entries. This
     *  will also override any value set on the RULES.INI section.
     * 
     *  @author: CCHyper
     */
    This()->WalkRate = ArtINI.Get_Int(graphic_name, "WalkRate", This()->WalkRate);

    /**
     *  Custom palette for the SHP graphics of this type. Read from the image
     *  section like in Yuri's Revenge; the theater suffix and ".PAL" are added
     *  when the palette is loaded (see CustomPalette).
     */
    char palette_buffer[32];
    if (ArtINI.Get_String(graphic_name, "Palette", PaletteName.c_str(), palette_buffer, sizeof(palette_buffer)) > 0) {
        PaletteName = palette_buffer;
    } else {
        PaletteName.clear();
    }

    char cameo_palette_buffer[32];
    if (ArtINI.Get_String(graphic_name, "CameoPalette", CameoPaletteName.c_str(), cameo_palette_buffer, sizeof(cameo_palette_buffer)) > 0) {
        CameoPaletteName = cameo_palette_buffer;
    } else {
        CameoPaletteName.clear();
    }

    CloakSound = ini.Get_VocType(ini_name, "CloakSound", CloakSound);
    UncloakSound = ini.Get_VocType(ini_name, "UncloakSound", UncloakSound);
    IsShakeScreen = ini.Get_Bool(ini_name, "CanShakeScreen", IsShakeScreen);
    IsImmuneToEMP = ini.Get_Bool(ini_name, "ImmuneToEMP", IsImmuneToEMP);
    IsImmuneToPsionics = ini.Get_Bool(ini_name, "ImmuneToPsionics", IsImmuneToPsionics);
    IsImmuneToRadiation = ini.Get_Bool(ini_name, "ImmuneToRadiation", IsImmuneToRadiation);
    IsCanPassiveAcquire = ini.Get_Bool(ini_name, "CanPassiveAcquire", IsCanPassiveAcquire);
    IsCanRetaliate = ini.Get_Bool(ini_name, "CanRetaliate", IsCanRetaliate);
    IsLegalTargetComputer = ini.Get_Bool(ini_name, "AILegalTarget", IsLegalTargetComputer);
    ShakePixelYHi = ini.Get_Int(ini_name, "ShakeYhi", ShakePixelYHi);
    ShakePixelYLo = ini.Get_Int(ini_name, "ShakeYlo", ShakePixelYLo);
    ShakePixelXHi = ini.Get_Int(ini_name, "ShakeXhi", ShakePixelXHi);
    ShakePixelXLo = ini.Get_Int(ini_name, "ShakeXlo", ShakePixelXLo);
    UnloadingClass = TGet_Class(ini, ini_name, "UnloadingClass", UnloadingClass);
    SoylentValue = ini.Get_Int(ini_name, "Soylent", SoylentValue);
    EnterTransportSound = ini.Get_VocType(ini_name, "EnterTransportSound", EnterTransportSound);
    LeaveTransportSound = ini.Get_VocType(ini_name, "LeaveTransportSound", LeaveTransportSound);
    VoiceCapture = Get_VocTypes(ini, ini_name, "VoiceCapture", VoiceCapture);
    VoiceEnter = Get_VocTypes(ini, ini_name, "VoiceEnter", VoiceEnter);
    VoiceDeploy = Get_VocTypes(ini, ini_name, "VoiceDeploy", VoiceDeploy);
    VoiceHarvest = Get_VocTypes(ini, ini_name, "VoiceHarvest", VoiceHarvest);
    SpecialPipIndex = ini.Get_Int(ini_name, "SpecialPipIndex", SpecialPipIndex);
    PipWrap = ini.Get_Int(ini_name, "PipWrap", PipWrap);
    
    ini.Get_String(ini_name, "Description", Description, Description, std::size(Description));

    IdleRate = ini.Get_Int(ini_name, "IdleRate", IdleRate);
    IdleRate = ArtINI.Get_Int(graphic_name, "IdleRate", IdleRate);

    BuildTimeMultiplier = ini.Get_Float(ini_name, "BuildTimeMultiplier", BuildTimeMultiplier);

    IsSortCameoAsBaseDefense = ini.Get_Bool(ini_name, "SortCameoAsBaseDefense", IsSortCameoAsBaseDefense);
    IsFilterFromBandBoxSelection = ini.Get_Bool(ini_name, "FilterFromBandBoxSelection", IsFilterFromBandBoxSelection);
    CrewCount = ini.Get_Int(ini_name, "CrewCount", CrewCount);

    IsMissileSpawn = ini.Get_Bool(ini_name, "MissileSpawn", IsMissileSpawn);
    Spawns = TGet_Class(ini, ini_name, "Spawns", Spawns);
    SpawnReloadRate = ini.Get_Int(ini_name, "SpawnReloadRate", SpawnReloadRate);
    SpawnRegenRate = ini.Get_Int(ini_name, "SpawnRegenRate", SpawnRegenRate);
    SpawnSpawnRate = ini.Get_Int(ini_name, "SpawnSpawnRate", SpawnSpawnRate);
    SpawnLogicRate = ini.Get_Int(ini_name, "SpawnLogicRate", SpawnLogicRate);
    SpawnsNumber = ini.Get_Int(ini_name, "SpawnsNumber", SpawnsNumber);
    SecondSpawnOffset = ArtINI.Get_Point(graphic_name, "SecondSpawnOffset", SecondSpawnOffset);
    MaxRandomSpawnOffset = ini.Get_Int(ini_name, "MaxRandomSpawnOffset", MaxRandomSpawnOffset);

    IsDontScore = ini.Get_Bool(ini_name, "DontScore", IsDontScore);
    IsSpawned = ini.Get_Bool(ini_name, "Spawned", IsSpawned);

    IsSlaveMiner = ini.Get_Bool(ini_name, "SlaveMiner", IsSlaveMiner);
    SlaveMinerHarvestRadius = ini.Get_Lepton(ini_name, "SlaveMiner.HarvestRadius", SlaveMinerHarvestRadius);
    SlaveMinerShortScan = ini.Get_Lepton(ini_name, "SlaveMiner.ShortScan", SlaveMinerShortScan);
    SlaveMinerLongScan = ini.Get_Lepton(ini_name, "SlaveMiner.LongScan", SlaveMinerLongScan);
    SlaveMinerScanCorrection = ini.Get_Lepton(ini_name, "SlaveMiner.ScanCorrection", SlaveMinerScanCorrection);
    SlaveMinerKickFrameDelay = ini.Get_Int(ini_name, "SlaveMiner.KickFrameDelay", SlaveMinerKickFrameDelay);
    IsSlaveMinerRepairable = ini.Get_Bool(ini_name, "SlaveMiner.Repairable", IsSlaveMinerRepairable);
    SlaveMinerSlave = TGet_Class(ini, ini_name, "SlaveMiner.Slave", SlaveMinerSlave);
    SlaveMinerSlaveCount = ini.Get_Int(ini_name, "SlaveMiner.SlaveCount", SlaveMinerSlaveCount);
    SlaveMinerRegenRate = ini.Get_Int(ini_name, "SlaveMiner.RegenRate", SlaveMinerRegenRate);
    SlaveMinerReloadRate = ini.Get_Int(ini_name, "SlaveMiner.ReloadRate", SlaveMinerReloadRate);
    SlaveMinerSlaveScan = ini.Get_Lepton(ini_name, "SlaveMiner.SlaveScan", SlaveMinerSlaveScan);
    SlaveMinerHarvestRate = ini.Get_Int(ini_name, "SlaveMiner.HarvestRate", SlaveMinerHarvestRate);

    RequiredHouses = ini.Get_Owners(ini_name, "RequiredHouses", RequiredHouses);
    ForbiddenHouses = ini.Get_Owners(ini_name, "ForbiddenHouses", ForbiddenHouses);

    TargetZoneScan = _Get_TargetZoneScanType(ini, ini_name, "TargetZoneScan", TargetZoneScan);
    IsDecloakToFire = ini.Get_Bool(ini_name, "DecloakToFire", IsDecloakToFire);

    _JumpjetTurnRate = ini.Get_Int(ini_name, "JumpjetTurnRate", _JumpjetTurnRate);
    _JumpjetSpeed = ini.Get_Int(ini_name, "JumpjetSpeed", _JumpjetSpeed);
    _JumpjetClimb = ini.Get_Float(ini_name, "JumpjetClimb", _JumpjetClimb);
    _JumpjetCruiseHeight = ini.Get_Int(ini_name, "JumpjetCruiseHeight", _JumpjetCruiseHeight);
    _JumpjetAcceleration = ini.Get_Float(ini_name, "JumpjetAcceleration", _JumpjetAcceleration);
    _JumpjetWobblesPerSecond = ini.Get_Float(ini_name, "JumpjetWobblesPerSecond", _JumpjetWobblesPerSecond);
    _JumpjetWobbleDeviation = ini.Get_Int(ini_name, "JumpjetWobbleDeviation", _JumpjetWobbleDeviation);
    _JumpjetCloakDetectionRadius = ini.Get_Int(ini_name, "JumpjetCloakDetectionRadius", _JumpjetCloakDetectionRadius);
    JumpjetNoWobbles = ini.Get_Bool(ini_name, "JumpjetNoWobbles", JumpjetNoWobbles);
    IsBalloonHover = ini.Get_Bool(ini_name, "BalloonHover", IsBalloonHover);
    if (IsBalloonHover && Vinifera_DeveloperMode) {
        if (Supports_Balloon_Hover()) {
            DEBUG_INFO("[BALLOON] type={} configuration enabled\n", ini_name);
        } else {
            DEBUG_WARNING("[BALLOON] type={} ignored: requires a UnitType with the Jumpjet locomotor\n", ini_name);
        }
    }

    IsNaval = ini.Get_Bool(ini_name, "Naval", IsNaval);

    BuiltAt = TGet_TypeList(ini, ini_name, "BuiltAt", BuiltAt);
    IsOpportunityFire = ini.Get_Bool(ini_name, "OpportunityFire", IsOpportunityFire);

    WakeAnim = TGet_Class(ArtINI, graphic_name, "WakeAnim", WakeAnim);
    WakeAnimRate = ArtINI.Get_Int(graphic_name, "WakeAnimRate", WakeAnimRate);
    IdleWakeAnim = TGet_Class(ArtINI, graphic_name, "IdleWakeAnim", IdleWakeAnim);
    IsHideWakeWhenCloaked = ArtINI.Get_Bool(graphic_name, "HideWakeWhenCloaked", IsHideWakeWhenCloaked);

    /**
     *  Aftermath: Track marks. They are only visual, so they are not part of
     *  the CRC.
     */
    IsTrackMarks = ArtINI.Get_Bool(graphic_name, "TrackMarks", IsTrackMarks);
    IsTrackMarkTreads = ArtINI.Get_Bool(graphic_name, "TrackMarkTreads", This()->Speed != SPEED_WHEEL);
    IsTrackMarkOnRoads = ArtINI.Get_Bool(graphic_name, "TrackMarkOnRoads", IsTrackMarkOnRoads);
    TrackMarkOffset = std::clamp(ArtINI.Get_Int(graphic_name, "TrackMarkOffset", TrackMarkOffset), 0, 256);
    TrackMarkWidth = std::clamp(ArtINI.Get_Int(graphic_name, "TrackMarkWidth", TrackMarkWidth), 1, 128);
    TrackMarkStepFrames = ArtINI.Get_Point(graphic_name, "TrackMarkStepFrames", TrackMarkStepFrames);
    TrackMarkLength = std::clamp(ArtINI.Get_Int(graphic_name, "TrackMarkLength", TrackMarkLength), 1, 256);
    TrackMarkStepAhead = std::clamp(ArtINI.Get_Int(graphic_name, "TrackMarkStepAhead", TrackMarkStepAhead), -256, 256);
    TrackMarkPixelShift = std::clamp(ArtINI.Get_Int(graphic_name, "TrackMarkPixelShift", TrackMarkPixelShift), -24, 24);
    for (int i = 0; i < MAX_TRACK_MARK_LEGS; ++i) {
        /**
         *  CCINIClass::Get_Offset crashes if a value is missing.
         */
        const std::string entry = "TrackMarkLeg" + std::to_string(i + 1);
        char buffer[64];
        int frame, side, ahead;
        if (ArtINI.Get_String(graphic_name, entry.c_str(), nullptr, buffer, sizeof(buffer)) > 0
            && std::sscanf(buffer, "%d , %d , %d", &frame, &side, &ahead) == 3) {
            TrackMarkLegs[i] = TPoint3D<int>(frame, std::clamp(side, -512, 512), std::clamp(ahead, -512, 512));
        }
    }
    TrackMarkColor = ArtINI.Get_RGBColor(graphic_name, "TrackMarkColor", TrackMarkColor);
    TrackMarkOpacity = std::clamp(ArtINI.Get_Int(graphic_name, "TrackMarkOpacity", TrackMarkOpacity), 0, 100);
    TrackMarkDuration = std::clamp(ArtINI.Get_Int(graphic_name, "TrackMarkDuration", TrackMarkDuration), 1, 9000);

    if (ArtINI.Is_Present(graphic_name, "TurretShadow")) {
        TurretShadow = ArtINI.Get_Bool(graphic_name, "TurretShadow", TurretShadow == 1);
    }
    IsUseTurretShadow = ArtINI.Get_Bool(graphic_name, "UseTurretShadow", IsUseTurretShadow);

    SelfHealingCap = ini.Get_Float(ini_name, "SelfHealingCap", SelfHealingCap);
    SelfHealingRate = ini.Get_Float(ini_name, "SelfHealingRate", SelfHealingRate);
    SelfHealingStep = ini.Get_Int(ini_name, "SelfHealingStep", SelfHealingStep);

    IsDetectDisguise = ini.Get_Bool(ini_name, "DetectDisguise", IsDetectDisguise);

    IronCurtainPriorityTarget = ini.Get_Bool(ini_name, "IronCurtainPriorityTarget", IronCurtainPriorityTarget);

    EscortRange = ini.Get_Lepton(ini_name, "EscortRange", EscortRange);
    AbandonTargetEscortRange = ini.Get_Lepton(ini_name, "AbandonTargetEscortRange", AbandonTargetEscortRange);

    DeathWeapon = TGet_Class(ini, ini_name, "DeathWeapon", DeathWeapon);

    ScrapExplosion = TGet_TypeList(ini, ini_name, "ScrapExplosion", ScrapExplosion);

    /**
     *  If the spawner requested scrap explosions, replace the game's explosion vector with ours.
     */
    if (SessionExtension->ExtOptions.IsScrapMetal) {
        This()->Explosion = ScrapExplosion;
    }

    VeteranSightRange = ini.Get_Int(ini_name, "VeteranSight", VeteranSightRange);
    EliteSightRange = ini.Get_Int(ini_name, "EliteSight", EliteSightRange);
    GapRadiusInCells = std::clamp(ini.Get_Int(ini_name, "GapRadiusInCells", GapRadiusInCells), 0, MAP_CELL_W + MAP_CELL_H);

    /**
     *  Aftermath: Size of the object for the Magnetron.
     */
    Size = ini.Get_Float(ini_name, "Size", Size);

    /**
     *  Aftermath: Parasites, as in Yuri's Revenge.
     */
    IsParasiteable = ini.Get_Bool(ini_name, "Parasiteable", IsParasiteable);
    SuppressionThreshold = ini.Get_Int(ini_name, "SuppressionThreshold", SuppressionThreshold);

    /**
     *  Aftermath: Runs faster towards its target.
     */
    ChargeSpeedMultiplier = std::max(double(ini.Get_Float(ini_name, "ChargeSpeedMultiplier", ChargeSpeedMultiplier)), 0.0);

    /**
     *  Aftermath: Mind control, as in Yuri's Revenge.
     */
    IsImmuneToMindControl = ini.Get_Bool(ini_name, "ImmuneToPsionics", IsImmuneToMindControl);
    LeptonMindControlOffset = ini.Get_Int(ini_name, "LeptonMindControlOffset", LeptonMindControlOffset);
    MindControlRingOffset = ini.Get_Int(ini_name, "MindControlRingOffset", MindControlRingOffset);
    MindClearedSound = ini.Get_VocType(ini_name, "MindClearedSound", MindClearedSound);

    char pip_scale[32];
    if (ini.Get_String(ini_name, "PipScale", "", pip_scale, sizeof(pip_scale)) > 0) {
        IsMindControlPips = stricmp(pip_scale, "MindControl") == 0;
    }

    /**
     *  Aftermath: Gattling weapons, as in Yuri's Revenge.
     */
    IsGattling = ini.Get_Bool(ini_name, "IsGattling", IsGattling);
    WeaponStages = std::clamp(ini.Get_Int(ini_name, "WeaponStages", WeaponStages), 1, GATTLING_STAGES_MAX);
    RateUp = ini.Get_Int(ini_name, "RateUp", RateUp);
    RateDown = ini.Get_Int(ini_name, "RateDown", RateDown);

    if (IsGattling) {
        char key[32];

        for (int i = 0; i < WeaponStages; ++i) {
            std::snprintf(key, sizeof(key), "Stage%d", i + 1);
            GattlingStage[i] = ini.Get_Int(ini_name, key, GattlingStage[i]);
            std::snprintf(key, sizeof(key), "EliteStage%d", i + 1);
            GattlingEliteStage[i] = ini.Get_Int(ini_name, key, GattlingStage[i]);
        }

        for (int i = 0; i < WeaponStages * 2; ++i) {

            /**
             *  Ground weapons (odd numbers) default to the FLH of the primary,
             *  air weapons (even numbers) to the FLH of the secondary weapon.
             */
            const WeaponInfoStruct &base = This()->Weapons[(i & 1) ? WEAPON_SLOT_SECONDARY : WEAPON_SLOT_PRIMARY];

            GattlingWeaponData &weapon = GattlingWeapons[i];
            std::snprintf(key, sizeof(key), "Weapon%d", i + 1);
            weapon.Weapon = TGet_Class<WeaponTypeClass>(ini, ini_name, key, const_cast<WeaponTypeClass *>(weapon.Weapon));
            std::snprintf(key, sizeof(key), "Weapon%dFLH", i + 1);
            TPoint3D<int> flh = ArtINI.Get_Point(graphic_name, key, TPoint3D<int>(base.FireFLH.X, base.FireFLH.Y, base.FireFLH.Z));
            weapon.FireFLH[0] = flh.X;
            weapon.FireFLH[1] = flh.Y;
            weapon.FireFLH[2] = flh.Z;
            weapon.BarrelLength = base.BarrelLength;
            weapon.BarrelThickness = base.BarrelThickness;

            GattlingWeaponData &elite = GattlingEliteWeapons[i];
            std::snprintf(key, sizeof(key), "EliteWeapon%d", i + 1);
            elite.Weapon = TGet_Class<WeaponTypeClass>(ini, ini_name, key, const_cast<WeaponTypeClass *>(weapon.Weapon));
            std::snprintf(key, sizeof(key), "EliteWeapon%dFLH", i + 1);
            flh = ArtINI.Get_Point(graphic_name, key, flh);
            elite.FireFLH[0] = flh.X;
            elite.FireFLH[1] = flh.Y;
            elite.FireFLH[2] = flh.Z;
            elite.BarrelLength = weapon.BarrelLength;
            elite.BarrelThickness = weapon.BarrelThickness;
        }

        /**
         *  Range, threat and target checks of the type look at its own
         *  weapon slots; give them the first stage unless set.
         */
        if (This()->Weapons[WEAPON_SLOT_PRIMARY].Weapon == nullptr) {
            This()->Weapons[WEAPON_SLOT_PRIMARY].Weapon = GattlingWeapons[0].Weapon;
        }
        if (This()->Weapons[WEAPON_SLOT_SECONDARY].Weapon == nullptr) {
            This()->Weapons[WEAPON_SLOT_SECONDARY].Weapon = GattlingWeapons[1].Weapon;
        }

        if (GattlingWeapons[0].Weapon == nullptr) {
            DEBUG_WARNING("Rules: \"{}\" has IsGattling=yes but no Weapon1!\n", ini_name);
        }
    }

    if (!IsInitialized) {
        if (This()->RTTI == RTTI_INFANTRYTYPE) {
            This()->CollateralDamageCoefficient = 0.66f;
        } else {
            This()->CollateralDamageCoefficient = 1.0f;
        }
    }

    This()->CollateralDamageCoefficient = ini.Get_Float(ini_name, "CollateralDamageCoefficient", This()->CollateralDamageCoefficient);

    return true;
}


/**
 *  Gets the production flags for this object type.
 *
 *  @author: ZivDero
 */
ProductionFlags TechnoTypeClassExtension::Get_Production_Flags(RTTIType type, int id)
{
    const TechnoTypeClass* ttype = Fetch_Techno_Type(type, id);
    if (ttype != nullptr) {
        return Get_Production_Flags(ttype);
    }
    return PRODFLAG_NONE;
}


/**
 *  Gets the production flags for this object type.
 *
 *  @author: ZivDero
 */
ProductionFlags TechnoTypeClassExtension::Get_Production_Flags(const TechnoTypeClassExtension* ttype_ext)
{
    ProductionFlags flags = PRODFLAG_NONE;

    if (ttype_ext->IsNaval) {
        flags = static_cast<ProductionFlags>(flags | PRODFLAG_NAVAL);
    }

    return flags;
}


int TechnoTypeClassExtension::Get_Jumpjet_Turn_Rate() const
{
    if (_JumpjetTurnRate != std::numeric_limits<int>::min()) {
        return _JumpjetTurnRate;
    }
    return Rule->JumpjetTurnRate;
}


int TechnoTypeClassExtension::Get_Jumpjet_Speed() const
{
    if (_JumpjetSpeed != std::numeric_limits<int>::min()) {
        return _JumpjetSpeed;
    }
    return Rule->JumpjetSpeed;
}


double TechnoTypeClassExtension::Get_Jumpjet_Climb() const
{
    if (_JumpjetClimb != -std::numeric_limits<double>::max()) {
        return _JumpjetClimb;
    }
    return Rule->JumpjetClimb;
}


int TechnoTypeClassExtension::Get_Jumpjet_Cruise_Height() const
{
    if (_JumpjetCruiseHeight != std::numeric_limits<int>::min()) {
        return _JumpjetCruiseHeight;
    }
    return Rule->JumpjetCruiseHeight;
}


double TechnoTypeClassExtension::Get_Jumpjet_Acceleration() const
{
    if (_JumpjetAcceleration != -std::numeric_limits<double>::max()) {
        return _JumpjetAcceleration;
    }
    return Rule->JumpjetAcceleration;
}


double TechnoTypeClassExtension::Get_Jumpjet_Wobbles_Per_Second() const
{
    if (_JumpjetWobblesPerSecond != -std::numeric_limits<double>::max()) {
        return _JumpjetWobblesPerSecond;
    }
    return Rule->JumpjetWobblesPerSecond;
}


int TechnoTypeClassExtension::Get_Jumpjet_Wobble_Deviation() const
{
    if (_JumpjetWobbleDeviation != std::numeric_limits<int>::min()) {
        return _JumpjetWobbleDeviation;
    }
    return Rule->JumpjetWobbleDeviation;
}


int TechnoTypeClassExtension::Get_Jumpjet_Cloak_Detection_Radius() const {
    if (_JumpjetCloakDetectionRadius != std::numeric_limits<int>::min()) {
        return _JumpjetCloakDetectionRadius;
    }
    return Rule->JumpjetCloakDetectionRadius;
}


bool TechnoTypeClassExtension::Supports_Balloon_Hover() const
{
    const auto type = This_Const();
    return IsBalloonHover && type && type->RTTI == RTTI_UNITTYPE &&
        type->Locomotor == __uuidof(JumpjetLocomotionClass);
}


unsigned TechnoTypeClassExtension::Balloon_Hover_Sync_CRC(unsigned native_crc)
{
    // FRAMESYNC is infrequent; derive from current types after INI/load without a cache.
    CRCEngine config;
    bool present = false;
    for (int i = 0; i < UnitTypes.Count(); ++i) {
        const auto type = UnitTypes[i];
        const auto ext = Extension::Fetch(type);
        if (ext && ext->Supports_Balloon_Hover()) {
            present = true;
            config(static_cast<int>(type->HeapID));
            config(static_cast<unsigned>(CRCEngine::CRC_String(type->IniName.c_str(), 0)));
            config(ext->IsBalloonHover);
        }
    }
    if (!present) return native_crc;

    CRCEngine combined;
    combined(native_crc);
    combined(static_cast<unsigned>(0x41463741)); // AF7A domain.
    combined(static_cast<unsigned>(config()));
    return static_cast<unsigned>(combined());
}
