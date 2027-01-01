/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Extended RulesClass class.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#pragma once

#include "extension.h"
#include "point.h"
#include "rules.h"
#include "tibsun_defines.h"
#include "typelist.h"
#include "rgb.h"


class CCINIClass;
class WarheadTypeClass;


class RulesClassExtension final : public GlobalExtensionClass<RulesClass>
{
public:
    IFACEMETHOD(Load)(IStream* pStm);
    IFACEMETHOD(Save)(IStream* pStm, BOOL fClearDirty);

public:
    RulesClassExtension(const RulesClass* this_ptr);
    RulesClassExtension(const NoInitClass& noinit);
    virtual ~RulesClassExtension();

    virtual int Get_Object_Size() const override;
    virtual void Object_CRC(CRCEngine& crc) const override;

    virtual const char* Name() const override { return "Rule"; }
    virtual const char* Full_Name() const override { return "Rule"; }

    void Process(CCINIClass& ini);
    void Initialize(CCINIClass& ini);

    bool Objects(CCINIClass& ini);

    bool General(CCINIClass& ini);
    bool MPlayer(CCINIClass& ini);
    bool AudioVisual(CCINIClass& ini);
    bool CombatDamage(CCINIClass& ini);
    bool AI(CCINIClass& ini);
    bool Weapons(CCINIClass& ini);
    bool Armors(CCINIClass& ini);
    bool Rockets(CCINIClass& ini);
    bool Tiberiums(CCINIClass& ini);
    bool PrerequisiteGroups(CCINIClass& ini);
    bool Difficulty(CCINIClass& ini);
    bool Radiation(CCINIClass& ini);

    static bool Set_Voxel_Light_Angle(float azimuth, float elevation, float offset);

private:
    void Fixups(CCINIClass& ini);
    void Check();

public:
    /**
     *  Should the MCV unit auto deploy on game start?
     */
    bool IsMPAutoDeployMCV;

    /**
     *  Are construction yards pre-placed on the map rather than a MCV given to the player?
     */
    bool IsMPPrePlacedConYards;

    /**
     *  Can players build their own structures adjacent to structures owned by their allies?
     */
    bool IsBuildOffAlly;

    /**
     *  Should active super weapons show their recharge timer display
     *  on the tactical view?
     */
    bool IsShowSuperWeaponTimers;

    /**
     *  Show additional range indicators on selection and during building placement?
     */
    bool IsShowRangeIndicators;

    /**
     *  Aftermath: Do voxel turrets and barrels cast shadows by default?
     */
    bool IsDrawTurretShadow;

    /**
     *  Aftermath: Do hidden units of enemies show a silhouette as well?
     */
    bool IsEnemySilhouettes;

    /**
     *  Defines the strength of ice. Higher values make ice less likely
     *  to break from a shot.
     */
    int IceStrength;

    /**
     *  Storage pip used for weeds.
     */
    int WeedPipIndex;

    /**
     *  Customizable maximum counts for drawing different pips.
     */
    TypeList<int> MaxPips;

    /**
     *  When looking for refineries, harvesters will prefer a distant free
     *  refinery over a closer occupied refinery if the refineries' distance
     *  difference in cells is less than this.
     */
    int MaxFreeRefineryDistanceBias;

    /**
     *  Should prerequisites be rechecked when buildings are lost, making the player lose access to units/buildings?
     */
    bool IsRecheckPrerequisites;

    /**
     *  Should the game assume there is more than one MCV (that factions don't share their MCV?)
     */
    bool IsMultiMCV;

    /**
     *  The distance in cells the computer player can place their Naval Yard from their Construction Yard.
     */
    int AINavalYardAdjacency;

    /**
     *  Should the AI automatically repair buildings built as Base Nodes?
     */
    bool IsAIRepairBaseNodes;

    /**
     *  The "double penalty" or "half penalty". Multiply this by the power
     *  units you are short of to get the actual penalty to the build speed.
     */
    float LowPowerPenaltyModifier;

    /**
     *  The maximum number of factories that can be considered when calculating
     *  the multiple factory bonus on an object's build time.
     */
    int MultipleFactoryCap;

    /**
     *  Horizontal direction of the light source.
     */
    float VoxelLightAzimuth;

    /**
     *  Vertical angle of the light source.
     */
    float VoxelLightElevation;

    /**
     *  How much the shadow is offset from the unit.
     */
    float VoxelShadowOffset;

    /**
     *  Determines whether the Tiberium storage logic is enabled.
     */
    bool IsTiberiumStorage;

    /**
     *  Sounds played when a unit is promoted.
     */
    VocType UpgradeVeteranSound;
    VocType UpgradeEliteSound;

    /**
     *  EVA announcement when a unit is promoted.
     */
    VoxType VoxUnitPromoted;

    /**
     *  The number of frames that a newly elite unit will flash for.
     */
    int EliteFlashTimer;

    /**
     *  Controls for beacons.
     */
    bool IsBeaconsEnabled;
    bool IsSPBeacons;
    int MaxBeacons;
    VocType PlaceBeaconSound;
    VoxType PlaceBeaconVoice;
    VoxType DetectBeaconVoice;

    /**
     *  Defines the game-wide cap (in percentages) that technos can self-heal.
     *  This is the default used by technos that don't have this key explicitly specified for them.
     */
    double SelfHealingCap;

    /**
     *  Defines the game-wide rate (in minutes) that technos will self-heal.
     *  This is the default used by technos that don't have this key explicitly specified for them.
     */
    double SelfHealingRate;

    /**
     *  The amount of strength this techno should regenerate whenever it self-heals.
     */
    int SelfHealingStep;

    /**
     *  Is LandType Beach considered as "requires crushing" for passability purposes, as opposed to water?
     */
    bool IsBeachIsCrush;

    /**
     *  Defines for how many frames buildings do not get flames spawned on them on
     *  damage state change after once catching fire.
     */
    int BuildingFlameSpawnBlockFrames;

    /**
     *  Delay in frames between gap generator pulses.
     */
    int GapRegenInterval;

    /**
     *  List of buildings that enable the AI to use the Iron Curtain.
     */
    TypeList<BuildingTypeClass*> IronCurtains;

    /**
     *  Duration of the Iron Curtain effect in frames.
     */
    int IronCurtainDuration;

    /**
     *  Recharge time of a house's Iron Curtain in frames.
     */
    int IronCurtainRechargeTime;

    /**
     *  Flash rate of the Iron Curtain pulse effect.
     */
    int IronCurtainFlashRate;

    /**
     *  Intensity multiplier of the Iron Curtain pulse effect.
     */
    int IronCurtainFlashIntensityMultiplier;

    /**
     *  Brightness modifier table for the Iron Curtain pulse effect.
     */
    TypeList<int> IronCurtainPulseTable;

    VocType IronCurtainSound;

    /**
     *  Aftermath: Color tint of objects under the Iron Curtain, red, green
     *  and blue in percent, 0-200 ("IronCurtainTint=" in [AudioVisual]). 100,100,100
     *  leaves the colors as they are.
     */
    int IronCurtainTintRed;
    int IronCurtainTintGreen;
    int IronCurtainTintBlue;

    /**
     *  Aftermath: Color tint of objects under a Force Shield (Type=ForceShield
     *  super weapon), as IronCurtainTint= ("ForceShieldTint=" in
     *  [AudioVisual]). -1 = not set, IronCurtainTint= applies.
     */
    int ForceShieldTintRed;
    int ForceShieldTintGreen;
    int ForceShieldTintBlue;

    /**
     *  Aftermath: Speed at which sinking vehicles go down (broken ice,
     *  ChronoSphere into water), in percent of the original speed
     *  ("SinkingSpeed=" in [AudioVisual], a factor: 1.0 = original,
     *  0.5 = half as fast, so sinking takes twice as long).
     */
    int SinkingSpeedPercent;

    /**
     *  Aftermath: Animation played where a veinhole monster disappears after
     *  it was killed ("VeinholeDeathAnim=" in [AudioVisual]). none = no
     *  animation, the monster vanishes as in the original game.
     */
    const AnimTypeClass *VeinholeDeathAnim;

    /**
     *  Distance to consider "close enough" for TEVENT_NEAR_WAYPOINT.
     */
    int ComesNearWaypointDistance;

    /**
     *  Do AI-controlled units ignore disguise and automatically target disguised enemy units?
     */
    bool IsAIDetectDisguise;

    /**
     *  Determines how many harvesters the AI builds for each refinery on different difficulty levels.
     */
    TypeList<int> AIHarvestersPerRefinery;

    /**
     *  Determines whether the AI is limited to one harvester in singleplayer scenarios, like in original Tiberian Sun.
     */
    bool IsAIOneHarvesterInSingleplayer;

    /**
     *  Determines the wrench shape frame that should be used while repairs are paused.
     */
    int PausedRepairsFrame;
    
    /**
     *  Determines the distance, in leptons, that an escorting unit (Area Guarding unit assigned to another unit) can be separated from its guard target
     *  before it moves again to its guard target's position.
     */
    int EscortRange;

    /**
     *  Determines the distance, in leptons, that an escorting unit (Area Guarding unit assigned to another unit) will keep engaging its current target
     *  before abandoning it and going back to escort its guard target.
     */
    int AbandonTargetEscortRange;

    /**
	 *  Determines whether Free Radar would still apply even during Low Power
	 */
	bool IsFreeRadarOnLowPower;

    /**
     *  Determines whether bridges should use the Bridge Health Tracking feature. 
     *  When disabled, uses the vanilla bridge destruction logic (by random chance).
     */
    bool IsUseBridgeHealth;

    /**
     * The armor type used by bridges for damage calculation. Only used when Bridge Health mechanism is enabled.
     */
    ArmorType BridgeArmor;

    /**
     *  Determines whether the cloaked technos can trigger cell tags when used with Entered By trigger event.
     */
    bool IsCellTagsIgnoreStealth;

    /**
     *  When EVA has told the player "harvester under attack", prevent EVA from saying that line again for this many frames.
     */
    int HarvesterUnderAttackThrottleTime;

    /**
     *  List of units to consider "home".
     */
    TypeList<UnitTypeClass *> BaseUnit;

    /*
    **	This array controls the difficulty effects on the game. There is one
    **	difficulty class object for each difficulty level.
    */
    DifficultyClass Diff[EXT_DIFF_COUNT];

    /*
    **  Controls the difficulty effects of the "Normal" difficulty on human players.
    **  Allows splitting the Normal difficulty effects for human players and AI players.
    */
    DifficultyClass PlayerNormal;

    /*
    **	Is the "PlayerNormal" difficulty level available?
    */
    bool IsHasPlayerNormal;

    /**
     *  Whether AI units that deploy should persist their tags, if any, on the building that the unit deployed into
     */
    bool PersistTagsOnAIDeploy;

    /**
     *  Slave Miner scan radii, in leptons (cells in the INI). A value of -1 for the
     *  short/long scan falls back to TiberiumShortScan/TiberiumLongScan.
     *  ScanCorrection: a deployed miner only relocates when the new site is closer
     *  to the Tiberium by more than this distance.
     */
    int SlaveMinerShortScan;
    int SlaveMinerLongScan;
    int SlaveMinerScanCorrection;

    /**
     *  Frames an idle, human-owned Slave Miner waits before it starts harvesting
     *  on its own. Negative values (default) disable the automatic start for
     *  human players; they send the miner with the harvest cursor instead.
     */
    int SlaveMinerKickFrameDelay;

    /**
     *  Radius in which a slave looks for Tiberium (leptons, cells in the INI;
     *  -1 uses 14 cells like YR) and the frames a slave needs per harvested bail.
     */
    int SlaveMinerSlaveScan;
    int SlaveMinerHarvestRate;

    /**
     *  Opt-in AF-0009 planning for computer-controlled houses.
     */
    bool IsUseAdvancedAI;

    /**
     *  AF-0009U: DTA-style tactic based unit production. Only effective when
     *  IsUseAdvancedAI is enabled and outside of campaign missions.
     */
    bool IsAdvancedAIUnitProduction;
    double AdvancedAISameUnitAntiBias;
    double AdvancedAIOverweightedArmorTypeAntiBias;
    int AdvancedAIOffensiveWeaponValueMultiplier;
    int AdvancedAISkipInfantryProductionValueThreshold;
    int AdvancedAIConditionalSkipInfantryProductionValueThreshold;
    int AdvancedAIVulnerableBuildingMaxThreat;
    int AdvancedAILightlyDefendedBuildingMaxThreat;
    int AdvancedAIMaxTeamSize;
    int AdvancedAITeamInfantryCostPunishmentThreshold;
    int AdvancedAICheapInfantryCostThreshold;
    int AdvancedAITeamCheapInfantryMax;
    int AdvancedAITacticSelectionDelay[DIFF_COUNT];
    bool IsAdvancedAISelfDefense;
    bool IsAdvancedAIEngineerCapture;

    /**
     *  AF-0009U: Keep the built-in default tactics after custom ones of the
     *  same category (otherwise a custom list replaces them).
     */
    bool IsAdvancedAIKeepDefaultTactics;

    /**
     *  AF-0009U: Spread defenses placed without a threat over the important
     *  buildings of the base instead of grouping them at the construction yard.
     */
    bool IsAdvancedAIDefenseSpread;

    /**
     *  AF-0009U: Credits above this amount count as surplus: teams may grow past
     *  their MaxCost and the defense goals rise (0 = off).
     */
    int AdvancedAIRichFunds;
    int AdvancedAIHarvestersPerRefinery;

    /**
     *  AF-0011: Mobile war factories (vehicles that deploy into a building with
     *  IsMobileWar=yes). The Advanced AI builds one, drives it towards the
     *  enemy and deploys it there as a forward factory.
     */
    bool IsAdvancedAIMobileWarFactory;
    int AdvancedAIMobileWarFactoryDelay;            // Frames before the first one.
    int AdvancedAIMobileWarFactoryRebuildDelay;     // Frames after a loss.
    int AdvancedAIMobileWarFactoryReserve;          // Credits left over after paying for it.
    int AdvancedAIMobileWarFactoryFrontRatio;       // Percent of the way from the own to the enemy base.
    int AdvancedAIMobileWarFactorySafeDistance;     // Cells to enemy buildings.
    int AdvancedAIMobileWarFactoryRelocateDistance; // Cells off the wanted site before it moves (0 = never).
    int AdvancedAIMobileWarFactoryRelocateDelay;    // Frames deployed before it may move.

    /**
     *  AF-0012: Slave Miners. The Advanced AI builds them for rich Tiberium
     *  fields far from its refineries and sends each to such a field.
     */
    bool IsAdvancedAISlaveMiner;
    int AdvancedAISlaveMinerDelay;                  // Frames before the first one.
    int AdvancedAISlaveMinerRebuildDelay;           // Frames after a loss.
    int AdvancedAISlaveMinerMax;                    // Per house, vehicles and buildings.
    int AdvancedAISlaveMinerReserve;                // Credits left over after paying for one.
    int AdvancedAISlaveMinerFieldValue;             // Minimum reachable value of a field.
    int AdvancedAISlaveMinerRefineryDistance;       // Cells from the nearest own refinery.
    int AdvancedAISlaveMinerEnemyDistance;          // Cells from the nearest enemy base.
    int AdvancedAISlaveMinerMaxTravel;              // Cells an existing miner may drive to a new field, 0 = any.
    int AdvancedAIMobileRefineryHarvesters;         // Harvesters kept at a mobile refinery (-1 = AdvancedAIHarvestersPerRefinery).

    /**
     *  Aftermath: Extra path cost per harmful vein cell for computer units
     *  without ImmuneToVeins. 0 disables the vein avoidance.
     */
    double AIVeinPathCost;

    /**
     *  Aftermath: Radiation ([Radiation] section, as in Yuri's Revenge).
     */
    int RadDurationMultiple;                        // Frames a site lasts per point of radiation level.
    int RadApplicationDelay;                        // Frames between two radiation damage ticks.
    int RadLevelMax;                                // Highest radiation level of one cell.
    int RadLevelDelay;                              // Frames between two radiation level drops (informational, the level falls each frame).
    int RadLightDelay;                              // Frames between two updates of the radiation light.
    double RadLevelFactor;                          // Damage per tick = cell level * RadLevelFactor.
    double RadLightFactor;                          // Light intensity = level * RadLightFactor.
    double RadTintFactor;                           // Tint of the radiation light = RadColor * RadTintFactor.
    RGBClass RadColor;                              // Color of the radiation light.
    const WarheadTypeClass *RadSiteWarhead;         // Warhead of the radiation damage.

    /**
     *  Aftermath: A vehicle dropped by a Magnetron that is destroyed by the
     *  impact damages its surroundings: strength * FallingDamageMultiplier,
     *  with its current or its maximum strength.
     */
    double FallingDamageMultiplier;
    bool IsCurrentStrengthDamage;

    /**
     *  Aftermath: Mind control, as in Yuri's Revenge.
     */
    const AnimTypeClass *ControlledAnimationType;   // Animation above a controlled object.
    int MindControlAttackLineFrames;                // How long the line is always drawn after a capture.
    TypeList<int> OverloadCount;                    // InfiniteMindControl=: stages by number of victims,
    TypeList<int> OverloadDamage;                   // damage per stage,
    TypeList<int> OverloadFrames;                   // frames between two hits per stage.
    TypeList<int> AICaptureNormal;                  // Percentages: team, grinder, bio reactor, hunt, nothing.
    VocType YuriMindControlSound;
    VocType MindClearedSound;
    VocType MasterMindOverloadDeathSound;

private:
    void AdvancedAITactics(CCINIClass& ini);
};
