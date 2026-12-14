/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Extended SuperWeaponTypeClass class.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#pragma once

#include "abstracttypeext.h"
#include "animext.h"
#include "newsupertype.h"
#include "supertype.h"
#include "typelist.h"
#include "rgb.h"


class BSurface;
class AnimTypeClass;
class AircraftTypeClass;
class TechnoTypeClass;
class InfantryTypeClass;
class WeaponTypeClass;
class WarheadTypeClass;


class DECLSPEC_UUID(UUID_SUPERWEAPONTYPE_EXTENSION)
SuperWeaponTypeClassExtension final : public AbstractTypeClassExtension
{
    public:
        /**
         *  IPersist
         */
        IFACEMETHOD(GetClassID)(CLSID *pClassID);

        /**
         *  IPersistStream
         */
        IFACEMETHOD(Load)(IStream *pStm);
        IFACEMETHOD(Save)(IStream *pStm, BOOL fClearDirty);

    public:
        SuperWeaponTypeClassExtension(const SuperWeaponTypeClass *this_ptr = nullptr);
        SuperWeaponTypeClassExtension(const NoInitClass &noinit);
        virtual ~SuperWeaponTypeClassExtension();

        virtual int Get_Object_Size() const override;
        virtual void Object_CRC(CRCEngine &crc) const override;

        virtual bool Read_INI(CCINIClass &ini) override;

        virtual SuperWeaponTypeClass *This() const override { return reinterpret_cast<SuperWeaponTypeClass *>(AbstractTypeClassExtension::This()); }
        virtual const SuperWeaponTypeClass *This_Const() const override { return reinterpret_cast<const SuperWeaponTypeClass *>(AbstractTypeClassExtension::This_Const()); }
        virtual RTTIType Fetch_RTTI() const override { return RTTI_SUPERWEAPONTYPE; }

    protected:
        /**
         *  These are only to be accessed for save and load operations!
         */
        FixedString<24> SidebarImage;

    public:
        /**
         *  When this super weapon is active, does its recharge timer display
         *  on the tactical view?
         */
        bool IsShowTimer;

        /**
         *  Pointer to the cameo image surface.
         */
        BSurface *CameoImageSurface;

        /**
         *  Action type used for the cursor when the SW is out of range to fire.
         */
        ActionType ActionOutOfRange;

        /**
         *  Vox to speak when a missile SW is launched.
         */
        VoxType VoxMissileLaunched;

        /**
         *  Description for the extended sidebar tooltip.
         */
        char Description[200];

        /**
         *  Aftermath: Palette for the sidebar cameo SHP in place of CAMEO.PAL
         *  ("SidebarPalette=", as in Ares). Empty when not set.
         */
        FixedString<32> SidebarPaletteName;

        /**
         *  Aftermath: Index of the new super weapon type selected with Type=
         *  (see NewSuperWeaponType), or NEW_SUPER_NONE when this super weapon
         *  uses one of the seven original types. While set, the original
         *  SuperWeaponTypeClass::Type is kept at SUPER_NONE.
         */
        NewSuperWeaponTypeIndex NewType;

        /**
         *  Aftermath: Range of the effect in cells ("SW.Range=", as in Ares).
         *  Used by new super weapon types; zero or less means the type's own
         *  default.
         */
        double Range;

        /**
         *  Aftermath: Range circle drawn around the cursor while the local
         *  player targets with this super weapon. Display only, it never
         *  changes the effect. "SW.ShowRange=" switches it off,
         *  "SW.RangeIndicator=" sets the drawn radius in cells (0 = the
         *  effect range of a new type, or SW.Range= for original types),
         *  "SW.RangeIndicatorColor=" the color (default: house color).
         */
        bool ShowRange;
        double RangeIndicator;
        bool IsRangeIndicatorColorSet;
        RGBClass RangeIndicatorColor;

        /**
         *  The radius in cells of the range circle, 0 if none is drawn.
         */
        double Indicator_Range() const;

        /**
         *  Aftermath: Type=PsychicReveal - game frames between two rings when
         *  the circle grows outwards ("Reveal.Delay="). Zero or less reveals the
         *  whole circle at once.
         */
        int RevealDelay;

        /**
         *  Aftermath: Animation played at the target cell when a super weapon
         *  of a new type fires ("SW.Animation=", as in Ares), and its height
         *  above the ground in leptons ("SW.AnimationHeight=").
         */
        const AnimTypeClass *Animation;
        int AnimationHeight;

        /**
         *  Aftermath: Who sees and hears SW.Animation= ("SW.AnimationVisibility=",
         *  as in Ares): all, owner, allies or enemies.
         */
        AnimVisibilityType AnimationVisibility;

        /**
         *  Aftermath: Type=SpyPlane - the aircraft type and how many of them
         *  fly ("SpyPlane.Type=", "SpyPlane.Count=", as in Ares).
         */
        const AircraftTypeClass *SpyPlaneType;
        int SpyPlaneCount;

        /**
         *  Aftermath: Type=ParaDrop - aircraft and units; when not set, those
         *  of the firing house's side are used ("ParaDrop.Aircraft=",
         *  "ParaDrop.Types=", "ParaDrop.Num=", as in Ares).
         */
        const AircraftTypeClass *ParaDropAircraft;
        TypeList<TechnoTypeClass *> ParaDropTypes;
        TypeList<int> ParaDropNum;

        /**
         *  Aftermath: Type=ParaBomb - the bomber, how many fly, the weapon
         *  whose projectile (Dropping=yes) is dropped, bombs per aircraft and
         *  frames between two bombs ("ParaBomb.Aircraft=", "ParaBomb.Count=",
         *  "ParaBomb.Weapon=", "ParaBomb.Bombs=", "ParaBomb.Delay="; a delay
         *  of 0 uses the aircraft's ParaDrop.Delay=).
         */
        const AircraftTypeClass *ParaBombAircraft;
        int ParaBombCount;
        const WeaponTypeClass *ParaBombWeapon;
        int ParaBombBombs;
        int ParaBombDelay;

        /**
         *  Aftermath: Whose objects the super weapon affects
         *  ("SW.AffectsHouse=", as in Ares): all, owner, allies (with the
         *  owner) or enemies.
         */
        AnimVisibilityType AffectsHouse;

        /**
         *  Aftermath: Type=IronCurtain - frames the objects stay invulnerable
         *  (0 = [General] IronCurtainDuration=) and whether infantry in the
         *  area is killed instead, as in Red Alert 2 ("IronCurtain.Duration=",
         *  "IronCurtain.KillInfantry=").
         */
        int IronCurtainDuration;
        bool IronCurtainKillInfantry;

        /**
         *  Aftermath: Type=LightningStorm (Red Alert 2 weather storm). Frames
         *  until the storm starts and how long it lasts, frames between two
         *  strikes at the target cell and two random strikes in SW.Range=,
         *  minimum cells between random strikes, damage and warhead of a
         *  strike, the animations (cloud first, after Lightning.StrikeDelay=
         *  frames the bolt and explosion with the damage), the cloud height in
         *  leptons and the strike sounds ("Lightning.*", as in Ares).
         */
        int LightningDeferment;
        int LightningDuration;
        int LightningHitDelay;
        int LightningScatterDelay;
        int LightningSeparation;
        int LightningDamage;
        const WarheadTypeClass *LightningWarhead;
        int LightningStrikeDelay;
        int LightningCloudHeight;
        TypeList<AnimTypeClass *> LightningClouds;
        TypeList<AnimTypeClass *> LightningBolts;
        TypeList<AnimTypeClass *> LightningExplosions;
        TypeList<VocType> LightningSounds;

        /**
         *  Aftermath: Type=LightningStorm - draw each bolt as a jagged laser
         *  line like the bolts of the Tiberian Sun ion storm, in addition to
         *  or instead of Lightning.Bolts= ("Lightning.DrawBolt="). Inner,
         *  outer and outer spread color, how long each segment stays (frames)
         *  and the height the bolt starts at (leptons above the ground).
         */
        bool LightningDrawBolt;
        RGBClass LightningBoltColor1;
        RGBClass LightningBoltColor2;
        RGBClass LightningBoltColor3;
        int LightningBoltDuration;
        int LightningBoltHeight;

        /**
         *  Aftermath: Type=LightningStorm - darkens the storm area while the
         *  storm lasts: how much (light level, 1.0 = 1000 here), fading in
         *  from the moment it is fired and out after the storm (frames), and
         *  the radius in cells (0 = SW.Range= + 2) ("Lightning.Darkness=",
         *  "Lightning.DarknessFadeIn=", "Lightning.DarknessFadeOut=",
         *  "Lightning.DarknessRange=").
         */
        int LightningDarkness;
        int LightningDarknessFadeIn;
        int LightningDarknessFadeOut;
        double LightningDarknessRange;

        /**
         *  Aftermath: Type=LightningStorm - color shift of the darkened area,
         *  added to the light like LightRedTint= etc. of a light source
         *  (1.0 = 1000 here; negative values take color away). 0,0,0 only
         *  darkens ("Lightning.DarknessTint=").
         */
        int LightningDarknessRed;
        int LightningDarknessGreen;
        int LightningDarknessBlue;

        /**
         *  Aftermath: Type=LightningStorm - extra clouds without a strike:
         *  every Lightning.CloudDelay= frames (0 = none) from firing until the
         *  storm ends, Lightning.CloudCount= clouds at random cells in
         *  SW.Range= ("Lightning.CloudDelay=", "Lightning.CloudCount=").
         */
        int LightningCloudDelay;
        int LightningCloudCount;

        /**
         *  Aftermath: Type=GeneticMutator (Yuri's Revenge) - the infantry types
         *  the infantry in the area turns into (one picked at random each), whether the new infantry keeps
         *  the victim's house instead of joining the firing house, infantry
         *  types and cyborgs that are not affected, and an animation played
         *  on each mutated infantry ("Mutate.Into=", "Mutate.KeepOwner=",
         *  "Mutate.Ignore=", "Mutate.IgnoreCyborg=", "Mutate.Animation=").
         */
        TypeList<InfantryTypeClass *> MutateInto;
        bool MutateKeepOwner;
        TypeList<InfantryTypeClass *> MutateIgnore;
        bool MutateIgnoreCyborg;
        const AnimTypeClass *MutateAnimation;

        /**
         *  Aftermath: Type=GeneticMutator - damage dealt to everything except
         *  infantry in the area, and its warhead ("Mutate.Damage=",
         *  "Mutate.Warhead=", default [CombatDamage] C4Warhead=).
         */
        int MutateDamage;

        /**
         *  Aftermath: Type=ForceShield (Yuri's Revenge) - protection time in
         *  frames, power outage of the owner afterwards in frames (0 = none),
         *  whether allied buildings and units are protected too, an animation
         *  on each protected object and a sound at the target
         *  ("ForceShield.Duration=", "ForceShield.PowerOutage=",
         *  "ForceShield.Allies=", "ForceShield.Units=",
         *  "ForceShield.Animation=", "ForceShield.Sound=").
         */
        int ForceShieldDuration;
        int ForceShieldPowerOutage;
        bool ForceShieldAllies;
        bool ForceShieldUnits;
        const AnimTypeClass *ForceShieldAnimation;
        VocType ForceShieldSound;

        /**
         *  Aftermath: Type=PsychicDominator (Yuri's Revenge) - frames from
         *  firing to the effect, animation shown when fired (at a height in
         *  leptons) and at the effect, the Ion Cannon ripple at the effect,
         *  damage and warhead for everything in the area, whether units are
         *  captured, whether buildings are captured too
         *  ("Dominator.Delay=", "Dominator.FirstAnim=",
         *  "Dominator.FirstAnimHeight=", "Dominator.SecondAnim=",
         *  "Dominator.Ripple=", "Dominator.Damage=", "Dominator.Warhead=",
         *  "Dominator.Capture=", "Dominator.CaptureBuildings=").
         */
        int DominatorDelay;
        const AnimTypeClass *DominatorFirstAnim;
        int DominatorFirstAnimHeight;
        const AnimTypeClass *DominatorSecondAnim;
        bool DominatorRipple;
        int DominatorDamage;
        const WarheadTypeClass *DominatorWarhead;
        bool DominatorCapture;
        bool DominatorCaptureBuildings;

        /**
         *  Aftermath: Type=ChronoSphere (Red Alert 2) - the first click picks
         *  the area, the second the destination. Infantry dies, units that
         *  cannot stand at the destination are put there anyway (in water
         *  they sink, elsewhere they are destroyed) or stay
         *  ("Chrono.KillInfantry=", "Chrono.KillUnwarpable="). Animations: per
         *  unit on leaving and arriving ("Chrono.WarpOutAnim=",
         *  "Chrono.WarpInAnim="), at the picked area while the destination
         *  is chosen ("Chrono.PlacementAnim=", runs until fired or
         *  cancelled), at area and destination when fired
         *  ("Chrono.BlastAnim=", "Chrono.BlastDestAnim=") and where a unit
         *  sinks ("Chrono.SinkAnim=").
         */
        bool ChronoKillInfantry;
        bool ChronoKillUnwarpable;
        const AnimTypeClass *ChronoWarpOutAnim;
        const AnimTypeClass *ChronoWarpInAnim;
        const AnimTypeClass *ChronoPlacementAnim;
        const AnimTypeClass *ChronoBlastAnim;
        const AnimTypeClass *ChronoBlastDestAnim;
        const AnimTypeClass *ChronoSinkAnim;
        const WarheadTypeClass *MutateWarhead;

        /**
         *  Aftermath: Type=VeinBloom - frames per ring while the veins grow
         *  ("Veins.GrowDelay=", 0 = all at once), frames the grown field
         *  stays ("Veins.Duration="), frames per ring while it withers from
         *  the outside in ("Veins.ShrinkDelay=", 0 = all at once), may veins
         *  grow under buildings ("Veins.OnBuildings="), damage and warhead
         *  of the field's vein attacks ("Veins.Damage=", -1 = [General]
         *  VeinDamage=; "Veins.Warhead=", default [CombatDamage]
         *  VeinholeWarhead=). SW.AffectsHouse= picks who the field attacks.
         */
        int VeinGrowDelay;
        int VeinDuration;
        int VeinShrinkDelay;
        bool VeinOnBuildings;
        int VeinDamage;
        const WarheadTypeClass *VeinWarhead;

        /**
         *  Aftermath: Type=VeinBloom - where the veins come from. A core
         *  animation stays at the centre while the field exists
         *  ("Veins.CoreAnim=", looped), "Veins.CoreEndAnim=" plays when the
         *  field is gone and "Veins.ImpactAnim=" when it starts. With the
         *  super weapon's WeaponType= the field comes by missile from the
         *  building that grants the super weapon: "Veins.LaunchAnim=" plays
         *  there, the missile starts "Veins.LaunchDelay=" frames later and
         *  the field starts where it explodes. The missile flies a computed
         *  ballistic arc, launched at "Veins.LaunchAngle=" degrees.
         */
        const AnimTypeClass *VeinCoreAnim;
        const AnimTypeClass *VeinCoreEndAnim;
        const AnimTypeClass *VeinImpactAnim;
        const AnimTypeClass *VeinLaunchAnim;
        int VeinLaunchDelay;
        int VeinLaunchAngle;

        /**
         *  Aftermath: Type=VeinBloom - a veinhole monster appears at the
         *  centre when the field starts ("Veins.Monster="), if the game lets
         *  one go there. It dies after "Veins.MonsterDuration=" frames (0 =
         *  it stays until destroyed). "Veins.Field=no" leaves out the ring
         *  field when the monster appeared.
         */
        bool VeinMonster;
        int VeinMonsterDuration;
        bool VeinField;

        /**
         *  Clears the ground for the monster: tiberium, veins and weeds are
         *  removed and road, rough ground and tiberium ground are accepted.
         */
        bool VeinMonsterPrepare;

        /**
         *  Buildings in the 3x3 of the monster are destroyed like units
         *  ("Veins.MonsterBuildings="); with "no" they keep it away.
         */
        bool VeinMonsterBuildings;

        /**
         *  Aftermath: Type=EggDrop - infantry falls in pods ("eggs") around
         *  the target. Each egg carries one infantry picked at random from
         *  "Pod.Types=" (an entry listed twice is picked twice as often);
         *  "Pod.Minimum=" to "Pod.Maximum=" eggs per strike. The egg is the
         *  projectile of the super weapon's WeaponType=; it starts
         *  "Pod.Height=" leptons above the ground and comes down at
         *  "Pod.Angle=" degrees, one egg every "Pod.Delay=" frames.
         *  "Pod.ImpactAnim=" and "Pod.MarkAnim=" play where an egg lands;
         *  the weapon's Damage= and Warhead= hit SW.AffectsHouse= there.
         *  "Pod.Veterancy=" (0 rookie, 1 veteran, 2 elite) for the infantry.
         *  "Pod.AtmosphereEntry=" plays where an egg starts; not set, the
         *  [AudioVisual] AtmosphereEntry= of the drop pods (IsPodEntryRule),
         *  "none" for no animation.
         */
        TypeList<TechnoTypeClass *> PodTypes;
        int PodMinimum;
        int PodMaximum;
        int PodHeight;
        int PodAngle;
        int PodDelay;
        int PodVeterancy;
        const AnimTypeClass *PodImpactAnim;
        const AnimTypeClass *PodMarkAnim;
        const AnimTypeClass *PodEntryAnim;
        bool IsPodEntryRule;

        /**
         *  Aftermath: Type=FiendSwarm - Tiberium creatures dig themselves out
         *  of the ground within SW.Range= of the target. Each creature is
         *  picked at random from "Fiend.Types=" (infantry or vehicles; an entry
         *  listed twice is picked twice as often); "Fiend.Minimum=" to
         *  "Fiend.Maximum=" creatures per strike. First the ground quakes for
         *  "Fiend.QuakeDuration=" frames, "Fiend.QuakeStrength=" pixels, with
         *  "Fiend.QuakeSound=" at the target. Then "Fiend.DigAnim=" (default
         *  DIG) plays at the first cell, at the next one "Fiend.Delay=" frames
         *  later, and so on; each creature appears "Fiend.EmergeDelay=" frames
         *  after its dig animation started and attacks the nearest enemy.
         */
        TypeList<TechnoTypeClass *> FiendTypes;
        int FiendMinimum;
        int FiendMaximum;
        int FiendQuakeDuration;
        int FiendQuakeStrength;
        VocType FiendQuakeSound;
        const AnimTypeClass *FiendDigAnim;
        int FiendDelay;
        int FiendEmergeDelay;

        /**
         *  When SW.Range= holds too few cells the creatures can dig out of
         *  (pavement, rock, water, ...), the search grows up to this radius.
         */
        int FiendMaxRange;
};
