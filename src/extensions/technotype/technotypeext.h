/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Extended TechnoTypeClass class.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#pragma once

#include "extension.h"
#include "objecttypeext.h"
#include "techno.h"
#include "technotype.h"
#include "tibsun_defines.h"
#include "tibsun_functions.h"
#include "typelist.h"

#include <cstddef>


/**
 *  Aftermath: Weapon data of one Gattling stage. Laid out as WeaponInfoStruct
 *  (which TechnoClass::Get_Weapon returns), but plain data, so the no-init
 *  constructor of the extension does not clear it after loading.
 */
struct GattlingWeaponData
{
    const WeaponTypeClass *Weapon;
    int FireFLH[3];
    int BarrelLength;
    int BarrelThickness;

    WeaponInfoStruct *As_Weapon_Info() const { return reinterpret_cast<WeaponInfoStruct *>(const_cast<GattlingWeaponData *>(this)); }
};
static_assert(sizeof(GattlingWeaponData) == sizeof(WeaponInfoStruct), "GattlingWeaponData must match WeaponInfoStruct.");
static_assert(offsetof(GattlingWeaponData, BarrelLength) == offsetof(WeaponInfoStruct, BarrelLength), "GattlingWeaponData must match WeaponInfoStruct.");


class AircraftTypeClass;
class BSurface;
class InfantryTypeClass;


class TechnoTypeClassExtension : public ObjectTypeClassExtension
{
public:
    /**
     *  IPersistStream
     */
    IFACEMETHOD(Load)(IStream *pStm);
    IFACEMETHOD(Save)(IStream *pStm, BOOL fClearDirty);
    IFACEMETHOD_(LONG, GetSizeMax)(ULARGE_INTEGER *pcbSize);

public:
    TechnoTypeClassExtension(const TechnoTypeClass *this_ptr);
    TechnoTypeClassExtension(const NoInitClass &noinit);
    virtual ~TechnoTypeClassExtension();

    virtual void Object_CRC(CRCEngine &crc) const override;

    virtual TechnoTypeClass *This() const override { return reinterpret_cast<TechnoTypeClass *>(ObjectTypeClassExtension::This()); }
    virtual const TechnoTypeClass *This_Const() const override { return reinterpret_cast<const TechnoTypeClass *>(ObjectTypeClassExtension::This_Const()); }

    virtual bool Read_INI(CCINIClass &ini) override;

    static ProductionFlags Get_Production_Flags(RTTIType type, int id);
    static ProductionFlags Get_Production_Flags(const TechnoClass* techno) { return Get_Production_Flags(techno->TClass); }
    static ProductionFlags Get_Production_Flags(const TechnoTypeClass* ttype) { return Get_Production_Flags(Extension::Fetch(ttype)); }
    static ProductionFlags Get_Production_Flags(const TechnoTypeClassExtension* ttype_ext);

    bool Supports_Balloon_Hover() const;
    static unsigned Balloon_Hover_Sync_CRC(unsigned native_crc);

    /**
     *  AF-0009U: Advanced AI combat value model (ported from DTA).
     *  These are derived from the rules data and add no saved state.
     */
    int AntiNoneArmorValue() const;
    int AntiLightArmorValue() const;
    int AntiHeavyArmorValue() const;
    int AntiNoneArmorValueAA() const;
    int AntiLightArmorValueAA() const;
    int AntiHeavyArmorValueAA() const;
    int AntiAirValue(ArmorType armor) const;
    int ArtilleryValue() const;
    int DefensiveValue() const;
    bool CategorizedAsLightlyArmored() const;
    int Scale_Value_By_Properties(int value, double speedmultiplier = 1.0, double strengthmultiplier = 1.0,
        double cloakmultiplier = 1.0, double costweightmultiplier = 1.0) const;

public:
    /**
     *  This is the sound effect to play when the unit is cloaking.
     */
    VocType CloakSound;

    /**
     *  This is the sound effect to play when the unit is decloaking.
     */
    VocType UncloakSound;

    /**
     *  Can this object shake the screen when it is destroyed?
     *  (Must meet the rules as specified by Rule->ShakeScreen.
     */
    bool IsShakeScreen;

    /**
     *  Is this object immune to EMP (electromagnetic pulse) effects?
     *  Powered buildings, vehicles and cyborgs are typically disabled
     *  by EMP, unless this is set for them.
     */
    bool IsImmuneToEMP;

    /**
     *  Aftermath: Is this object immune to psionic effects (Type=PsychicDominator
     *  super weapon captures it not)? As "ImmuneToPsionics=" in Yuri's Revenge.
     */
    bool IsImmuneToPsionics;

    /**
     *  Aftermath: Does radiation not hurt this object ("ImmuneToRadiation=")?
     */
    bool IsImmuneToRadiation;

    /**
     *  Can this object acquire targets that are within its weapons range
     *  and attack them automatically?
     */
    bool IsCanPassiveAcquire;

    /**
     *  Can this object retaliate when hit by enemy fire?
     */
    bool IsCanRetaliate;

    /**
     *  Can this object be the target of an attack or move command by the computer?
     *  Typically, only objects that take damage or can be destroyed are allow to be
     *  a target. This flag is also subject to "IsLegalTarget" being "true".
     */
    bool IsLegalTargetComputer;

    /**
     *  These values are used to shake the screen when the object is destroyed.
     */
    unsigned ShakePixelYHi;
    unsigned ShakePixelYLo;
    unsigned ShakePixelXHi;
    unsigned ShakePixelXLo;

    /**
     *  The graphic class to switch to when this unit is unloading (e.g., at a refinery).
     */
    const UnitTypeClass *UnloadingClass;

    /**
     *  The refund value for the unit when it is sold at a Service Depot.
     */
    int SoylentValue;

    /**
     *  This is the sound effect to play when a passenger enters this unit.
     */
    VocType EnterTransportSound;

    /**
     *  This is the sound effect to play when a passenger leaves this unit.
     */
    VocType LeaveTransportSound;

    /**
     *  List of voices to use when giving this object a capture order.
     */
    TypeList<VocType> VoiceCapture;

    /**
     *  List of voices to use when giving this object an enter order (ie, transport, infiltrate building).
     */
    TypeList<VocType> VoiceEnter;

    /**
     *  List of voices to use when giving this object a unload order.
     */
    TypeList<VocType> VoiceDeploy;

    /**
     *  List of voices to use when giving this object a harvest order.
     */
    TypeList<VocType> VoiceHarvest;

    /**
     *  Custom index of a pip to be drawn (like the medic pip).
     */
    int SpecialPipIndex;

    /**
     *  If set to a value greater than 0, this many ammo pips will be drawn, wrapping around incrementing the frame index each time.
     */
    int PipWrap;

    /**
     *  The rate at which this unit animates when it is standing idle (not moving).
     */
    unsigned IdleRate;

    /**
     *  Pointer to the cameo image surface.
     */
    BSurface *CameoImageSurface;

    /**
     *  Should this be considered a base defense when sorting cameos on the sidebar?
     */
    bool IsSortCameoAsBaseDefense;

    /**
     *  Bitfield of houses that can build this type.
     *  If `RequiredHouses != -1`, only these houses can build it.
     */
    long RequiredHouses;

    /**
     *  Bitfield of houses that cannot build this type.
     *  If `ForbiddenHouses != -1`, these houses cannot build it under any circumstances.
     */
    long ForbiddenHouses;

    /**
     *  Description for the extended sidebar tooltip.
     */
    char Description[200];

    /**
     *  If this property is set to true, this object will not be selected when band box selecting
     *  if any objects in the selection have it set to false (e. g., harvesters and MCVs won't be selected with tanks).
     */
    bool IsFilterFromBandBoxSelection;

    /**
     *  How many crew members should exit this object when it is destroyed?
     */
    int CrewCount;

    /**
     *  If this is a spawned unit, is it a missile?
     */
    bool IsMissileSpawn;

    /**
     *  If this is a spawner (rocket launcher or aircraft carrier), this is the type of object it spawns.
     */
    const AircraftTypeClass* Spawns;

    /**
     *  The rate at which this spawner's spawned object reload (how much time it takes before they can attack again).
     */
    int SpawnReloadRate;

    /**
     *  The rate at which the spawner replenishes its destroyed spawned objects.
     */
    int SpawnRegenRate;

    /**
     *  The rate at which the spawner spawns objects.
     */
    int SpawnSpawnRate;

    /**
     *  The rate at which the spawner processes its logic.
     */
    int SpawnLogicRate;

    /**
     *  How many objects can this spawner spawn?
     */
    int SpawnsNumber;

    /**
     *  If it can spawn two missiles at once (like the Boomer submarine), this is an extra offset of the second spawn relative to the first.
     */
    TPoint3D<int> SecondSpawnOffset;

    /**
     *  If the spawn location is to be randomized, by how much?
     */
    int MaxRandomSpawnOffset;

    /**
     *  Should this unit not be scored, and its loss be counted in trackers?
     */
    bool IsDontScore;

    /**
     *  Is this meant to be spawned by something else (a spawner, or perhaps, off-map like a paradrop plane)?
     */
    bool IsSpawned;

    /**
     *  Is this object a Slave Miner (YR-style mobile refinery)? Set this on both the
     *  vehicle and the building it deploys into. A building whose UndeploysInto is a
     *  Slave Miner is treated as one as well.
     */
    bool IsSlaveMiner;

    /**
     *  Working radius around the deployed Slave Miner, in leptons (cells in
     *  the INI). A harvest order for a field within it does not relocate the
     *  miner. -1 uses the short scan radius.
     */
    int SlaveMinerHarvestRadius;

    /**
     *  Per-type overrides of the [General] SlaveMiner* scan values, in leptons
     *  (cells in the INI). -1 uses the global value.
     */
    int SlaveMinerShortScan;
    int SlaveMinerLongScan;
    int SlaveMinerScanCorrection;

    /**
     *  Per-type override of [General] SlaveMinerKickFrameDelay. -1 uses the global value.
     */
    int SlaveMinerKickFrameDelay;

    /**
     *  Slaves of a Slave Miner: the infantry type, how many, the frames until
     *  a dead slave is replaced, the frames a slave stays inside after
     *  unloading (it is healed meanwhile) and the radius in which a slave
     *  looks for Tiberium (leptons, cells in the INI; -1 uses the global value).
     */
    /**
     *  Can the deployed Slave Miner be repaired like a normal building? TS
     *  blocks repairs for buildings that undeploy into a vehicle.
     */
    bool IsSlaveMinerRepairable;

    const InfantryTypeClass *SlaveMinerSlave;
    int SlaveMinerSlaveCount;
    int SlaveMinerRegenRate;
    int SlaveMinerReloadRate;
    int SlaveMinerSlaveScan;

    /**
     *  On the slave's infantry type: frames per harvested bail. -1 uses the
     *  global value.
     */
    int SlaveMinerHarvestRate;

    /**
     *  Defines how the techno treats targets outside of its zone when scanning for targets.
     */
    TargetZoneScanType TargetZoneScan;

    /**
     *  Defines the health cap (in precentages) that this techno can self-heal up to
     */
    float SelfHealingCap;

    /**
     *  Defines the rate (in minutes) that this techno will self-heal
     */
    float SelfHealingRate;

    /**
     *  Define the amount of strength regenerated whenever this techno self-heals
     */
    int SelfHealingStep;

    /**
     *  Does this object need to decloak before firing?
     */
    bool IsDecloakToFire;

    /**
     *  Determines how far away, in leptons, an Area Guarding unit wait to its guard target before moving towards it again.
     */
    int EscortRange;

    /**
     *  Determines how far away, in leptons, an Area Guarding unit will keep engaging its target unit before abandoning it
     *  and going back to escort its guard target.
     */
    int AbandonTargetEscortRange;

private:

    /**
     *  These are backing fields for properties below.
     */
    int _JumpjetTurnRate;
    int _JumpjetSpeed;
    double _JumpjetClimb;
    int _JumpjetCruiseHeight;
    double _JumpjetAcceleration;
    double _JumpjetWobblesPerSecond;
    int _JumpjetWobbleDeviation;
    int _JumpjetCloakDetectionRadius;

public:

    /**
     *  Maximum turning rate of the jumpjet unit.
     */
    int Get_Jumpjet_Turn_Rate() const;
    __declspec(property(get = Get_Jumpjet_Turn_Rate)) int JumpjetTurnRate;

    /**
     *  Forward speed of the jumpjet unit.
     */
    int Get_Jumpjet_Speed() const;
    __declspec(property(get = Get_Jumpjet_Speed)) int JumpjetSpeed;

    /**
     *  Vertical climb rate of the jumpjet unit.
     */
    double Get_Jumpjet_Climb() const;
    __declspec(property(get = Get_Jumpjet_Climb)) double JumpjetClimb;

    /**
     *  Desired cruising height of the jumpjet unit.
     */
    int Get_Jumpjet_Cruise_Height() const;
    __declspec(property(get = Get_Jumpjet_Cruise_Height)) int JumpjetCruiseHeight;

    /**
     *  Acceleration of the jumpjet unit when gaining speed.
     */
    double Get_Jumpjet_Acceleration() const;
    __declspec(property(get = Get_Jumpjet_Acceleration)) double JumpjetAcceleration;

    /**
     *  Frequency of wobble oscillation per second for jumpjets.
     */
    double Get_Jumpjet_Wobbles_Per_Second() const;
    __declspec(property(get = Get_Jumpjet_Wobbles_Per_Second)) double JumpjetWobblesPerSecond;

    /**
     *  Maximum wobble deviation (in leptons) for jumpjet movement.
     */
    int Get_Jumpjet_Wobble_Deviation() const;
    __declspec(property(get = Get_Jumpjet_Wobble_Deviation)) int JumpjetWobbleDeviation;

    /**
     *  Radius at which the jumpjet unit can detect cloaked objects.
     */
    int Get_Jumpjet_Cloak_Detection_Radius() const;
    __declspec(property(get = Get_Jumpjet_Cloak_Detection_Radius)) int JumpjetCloakDetectionRadius;

    /**
     *  Whether the jumpjet unit doesn't wobble.
     */
    bool JumpjetNoWobbles;

    // AF-0007A applies only to UnitTypes using the registered Jumpjet locomotor.
    bool IsBalloonHover;

    /**
     *  If this techno "naval"? For buildings, this usually means this is a naval yard,
     *  and for units - that this is a ship.
     */
    bool IsNaval;

    /**
     *  A list of factories that can produce this unit.
     */
    TypeList<BuildingTypeClass*> BuiltAt;
    
    /**
     *  This is an individual control of the build time for this object.
     */
    float BuildTimeMultiplier;

    /**
     *  Can this object pick up targets within its range automatically (opportunity fire)?
     */
    bool IsOpportunityFire;

    /**
     *  The wake graphic to show as the object moves across water.
     */
    const AnimTypeClass* WakeAnim;

    /**
     *  The rate at which this object creates the wake animation while moving.
     */
    int WakeAnimRate;

    /**
     *  The wake graphic to show when the object is staying still on water.
     */
    const AnimTypeClass* IdleWakeAnim;

    /**
     *  Should this unit not spawn wakes when it's cloaked? Usually useful for submarines.
     */
    bool IsHideWakeWhenCloaked;

    /**
     *  Aftermath: Does this vehicle leave fading track marks on the ground
     *  (ART.INI "TrackMarks=")? See VehicleTrackClass.
     */
    bool IsTrackMarks;

    /**
     *  Aftermath: Do the track marks show the bars of a caterpillar track, and
     *  do they also appear on roads?
     */
    bool IsTrackMarkTreads;
    bool IsTrackMarkOnRoads;

    /**
     *  Aftermath: Distance in leptons from the middle of the vehicle to the
     *  middle of each track, and the width of one track.
     */
    int TrackMarkOffset;
    int TrackMarkWidth;

    /**
     *  Aftermath: Footprints of walking units. The walk frames in which the
     *  left (X) and the right (Y) foot come down (-1 = default), the length of
     *  a print and how far ahead of the unit it is in leptons, and how many
     *  pixels further down the screen the unit stands.
     */
    Point2D TrackMarkStepFrames;
    int TrackMarkLength;
    int TrackMarkStepAhead;
    int TrackMarkPixelShift;

    /**
     *  Aftermath: Footprints of units with more than two legs. Each entry is a
     *  foot that comes down: the walk frame (-1 = unused), and where the print
     *  is in leptons, to the right (Y) and ahead (Z) of the unit. Replaces the
     *  two feet above.
     */
    static constexpr int MAX_TRACK_MARK_LEGS = 8;
    TPoint3D<int> TrackMarkLegs[MAX_TRACK_MARK_LEGS];

    /**
     *  Aftermath: Tint of the ground, its strength in percent and the time in
     *  frames until the marks are gone.
     */
    RGBClass TrackMarkColor;
    int TrackMarkOpacity;
    int TrackMarkDuration;

    /**
     *  Aftermath: Do the voxel turret and barrel cast a shadow (ART.INI
     *  "TurretShadow=")? -1 uses [AudioVisual] DrawTurretShadow=.
     */
    int TurretShadow;

    /**
     *  Aftermath: Does the voxel turret cast the shadow of this unit instead of
     *  the hull (ART.INI "UseTurretShadow=", as in Yuri's Revenge)?
     */
    bool IsUseTurretShadow;

    /**
     *  Specifies whether this unit can see through the disguise of disguised enemy units.
     */
    bool IsDetectDisguise;

    /**
     *  Specifies whether the AI should use the Iron Curtain to protect this object.
     */
    bool IronCurtainPriorityTarget;

    /**
     *  List of animations to be used as the explosion when scrap explosions are turned on.
     */
    TypeList<AnimTypeClass*> ScrapExplosion;

    /*
     *  Specifies the sight range that should be used when the techno is veteran.
     *  Falls back to vanilla SightRange when not provided.
     *  Used as a fall back if EliteSightRange is not provided.
     */
    int VeteranSightRange;

    /*
     *  Specifies the sight range that should be used when the techno is elite.
     *  Falls back to VeteranSightRange when not provided.
     */
    int EliteSightRange;

    /**
     *  Custom palette for SHP graphics, read from the ART.INI image section
     *  ("Palette="). The theater suffix and ".PAL" are appended when the
     *  palette is loaded, as in Yuri's Revenge. Empty means the theater's UNIT
     *  palette is used. See CustomPalette for how it is drawn.
     */
    FixedString<32> PaletteName;

    /**
     *  Aftermath: Palette for the cameo SHP in place of CAMEO.PAL (ART.INI
     *  "CameoPalette=" in the image section, as in Ares). Empty when not set.
     */
    FixedString<32> CameoPaletteName;

    /**
     *  Radius in cells to reshroud for enemies. Zero disables gap generation.
     */
    int GapRadiusInCells;

    /**
     *  Weapon to detonate when damage destroys this object.
     */
    const WeaponTypeClass* DeathWeapon;

    /**
     *  Aftermath: Gattling weapons, as in Yuri's Revenge. The weapon spins up
     *  while firing (RateUp per frame) and down otherwise (RateDown per frame);
     *  each StageN= threshold switches to the next stage. Stage s fires
     *  Weapon(2s+1) at ground and Weapon(2s+2) at air targets.
     */
    static constexpr int GATTLING_STAGES_MAX = 8;

    bool IsGattling;
    int WeaponStages;
    int RateUp;
    int RateDown;
    int GattlingStage[GATTLING_STAGES_MAX];
    int GattlingEliteStage[GATTLING_STAGES_MAX];
    GattlingWeaponData GattlingWeapons[GATTLING_STAGES_MAX * 2];
    GattlingWeaponData GattlingEliteWeapons[GATTLING_STAGES_MAX * 2];

    /**
     *  Aftermath: Size of this object. A Magnetron only lifts vehicles whose
     *  size is below the damage of its weapon, as in Yuri's Revenge.
     */
    double Size;

    /**
     *  Aftermath: Parasites (Terror Drone). Can one jump into this object?
     *  And at the parasite: hits on its victim above this damage suppress it.
     */
    bool IsParasiteable;
    int SuppressionThreshold;

    /**
     *  Aftermath: Speed factor on the ground while it attacks or chases a target.
     */
    double ChargeSpeedMultiplier;

    /**
     *  Aftermath: Mind control. ImmuneToPsionics= protects from it; buildings
     *  are immune unless the key says no, as in Yuri's Revenge. The offsets
     *  are the height of the line and of the animation in leptons.
     */
    bool IsImmuneToMindControl;
    bool IsMindControlPips;
    int LeptonMindControlOffset;
    int MindControlRingOffset;
    VocType MindClearedSound;
};
