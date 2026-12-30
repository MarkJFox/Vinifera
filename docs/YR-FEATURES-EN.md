# Yuri's Revenge Mechanics

Deutsche Version: `YR-FEATURES.md`.

Mechanics from Red Alert 2 / Yuri's Revenge, rebuilt after the YR decompilation (`references/ra2-decomp-main`, gamemd 1.001).

## Radiation

Status: 2026-12-14, branch `feature/radiation`. Tested in game (damage, fading, light, death animation with `InfDeath=`).

A warhead with `RadLevel=` leaves a radiation site where it detonates. The radiation falls off linearly from the center cell to the edge and fades linearly over time. Ground units (infantry, vehicles, landed aircraft) on radiated cells take damage at regular intervals. Buildings, flying units and units inside transports do not. The site glows in `RadColor`; the light fades with the radiation.

If a second warhead hits the same center cell, the current level and the new level are summed and the site starts over (as in YR).

### Warhead

| Key | Default | Meaning |
|---|---|---|
| `RadLevel=` | 0 | Radiation level at the center cell. 0 = no radiation. |
| `RadSpread=` | -1 | Radius in cells. -1 = the warhead's `CellSpread=` (rounded down), 1 without `CellSpread=`. |

**Difference from YR:** In YR, `RadLevel=` is on the **weapon**. A TS projectile does not know its weapon, only its warhead. So here `RadLevel=` is on the warhead. For a Desolator, create a warhead of its own.

### Techno type

| Key | Default | Meaning |
|---|---|---|
| `ImmuneToRadiation=` | no | `yes`: takes no radiation damage. |

### Rules `[Radiation]`

As in YR; the defaults are those of the YR `rulesmd.ini`.

| Key | Default | Meaning |
|---|---|---|
| `RadDurationMultiple=` | 1 | Lifetime of a site in frames = level × this value. |
| `RadApplicationDelay=` | 16 | Frames between two damage ticks. |
| `RadLevelMax=` | 500 | Highest level of one cell (sum of all sites). |
| `RadLevelDelay=` | 90 | Read for completeness only; the level falls every frame here (YR: in steps every `RadLevelDelay` frames). |
| `RadLightDelay=` | 90 | Frames between two fades of the light. |
| `RadLevelFactor=` | 0.2 | Damage per tick = cell level × this value. |
| `RadLightFactor=` | 0.1 | Light intensity = level × this value (at most 2000). |
| `RadTintFactor=` | 1.0 | Light color = `RadColor` × this value. |
| `RadColor=` | 0,255,0 | Color of the light (R,G,B). |
| `RadSiteWarhead=` | RadSite | Warhead of the radiation damage. Without the key, `[RadSite]` is used if it exists. **Without a warhead, radiation does no damage** (warning in the log). |

### Technical notes

- Created in `BulletClass::Detonate` (hook 0x00446652, merged with the ShakeScreen hook), before the explosion damage.
- Fading, light and damage run once per logic frame (hook 0x00507000, together with the kamikaze tracker), not in `FootClass::AI`.
- Unlike YR, cells store no level. The level of a cell is the sum of all nearby sites, computed on demand. Only the sites are saved.
- New saved data → saves of older DLLs can no longer be loaded.
- Not yet built: Desolator behavior (deployed, fire the weapon again when the level drops below a third), radiation types per weapon (Phobos), radiation from triggers or super weapons.

Test:
```ini
[Warheads]
; append to the existing list, NN = next free number
NN=RadSite
NN=RadBomb

[RadSite]
Verses=100%,0%,80%,40%,0%
Wall=no
InfDeath=1 ; without InfDeath= (default 0), killed infantry vanishes without an animation

[RadBomb]
Verses=100%,100%,100%,100%,100%
CellSpread=3
RadLevel=300

[Radiation]
RadSiteWarhead=RadSite
```
Then give an existing weapon (e.g. artillery) `Warhead=RadBomb`.

1. Fire at open ground → green light; units driving through take damage every 16 frames, more in the middle than at the edge.
2. Wait: light and damage weaken; after about 300 frames (≈ 20 s) everything is gone.
3. Hit the same spot several times → stronger and longer.
4. Unit with `ImmuneToRadiation=yes` → no damage. Jumpjet in the air → no damage.
5. Save/load while radiation is active → radiation and light remain and fade normally.

## Gatling

Status: 2026-12-27, branch `feature/gatling`. Tested in game with a vehicle (spinning up/down, all three stages, air targets, save/load).

A Gatling weapon spins up while firing and switches to stronger stages. Without a target (or when it cannot fire) it spins down again and falls back through the stages. Works for units, infantry, aircraft and buildings.

Every frame in which the object fights its target (fires, reloads, turns to the target) raises a spin value by `RateUp`. Every other frame lowers it by `RateDown`. When the value reaches `StageN=`, the weapon goes from stage N to stage N+1. When it falls below the threshold of the previous stage, it goes back one stage. The last threshold is also the highest spin value.

### Techno type

| Key | Default | Meaning |
|---|---|---|
| `IsGattling=` | no | `yes`: Gatling weapon. |
| `WeaponStages=` | 1 | Number of stages (1–8). |
| `RateUp=` | 0 | Spin value per frame while firing. |
| `RateDown=` | 0 | Spin value per frame while not firing. 0 = back to stage 1 at once (as in YR). |
| `Stage1=` … `StageN=` | 0 | Spin value at which the next stage begins; `StageN=` (the last) is the maximum. |
| `EliteStage1=` … | = `StageN=` | The same for elite objects. |
| `Weapon1=` … `Weapon(2N)=` | – | Stage s fires `Weapon(2s-1)` at ground targets and `Weapon(2s)` at air targets: `Weapon1`/`Weapon2` = stage 1, `Weapon3`/`Weapon4` = stage 2, and so on. |
| `EliteWeapon1=` … | = `WeaponN=` | Weapons for elite objects. |

- A stage's air weapon is used only against flying targets and only if its projectile has `AA=yes`; otherwise the ground weapon (as in YR). A stage without an air weapon may leave it empty.
- **Every stage needs its ground weapon** (`Weapon1=`, `Weapon3=`, `Weapon5=` …). Without it, the object stops firing in that stage. Common mistake: setting `Weapon1=`, `Weapon2=`, `Weapon3=` for three stages; `Weapon2=` is the air weapon of stage 1.
- A single weapon per stage for ground and air: set only the odd numbers and use a projectile with `AA=yes` and `AG=yes`. In YR, `Weapon2=` must be set, or `Weapon1=` is always fired.
- Without `Primary=`/`Secondary=`, these are set to `Weapon1`/`Weapon2`. This way the AI evaluation and all code that only knows the type sees the first stage's weapons.
- ART.INI: `WeaponNFLH=` and `EliteWeaponNFLH=` (as in YR). Without them, `PrimaryFireFLH=` applies to ground weapons and `SecondaryFireFLH=` to air weapons.

### Technical notes

- `TechnoClass::Get_Weapon` (0x0040F2A0) and `BuildingClass::Get_Weapon` (0x00436C10) are replaced; without `IsGattling` the original behavior is unchanged (including building upgrades and the elite weapon). So firing, range, fire position and range indicators use the current stage's weapon.
- Spinning up/down runs once per frame in `TechnoClass::AI` (together with spawner, slave miner, gap generator). `Can_Fire` against the current target decides whether the object is fighting.
- Stage and spin value are saved → saves of older DLLs can no longer be loaded.
- Not yet built: the looping weapon sound (`Sound=` in YR), the spinning turret animation, voice lines per stage.

Test:
```ini
[GATTANK]            ; take an existing unit
IsGattling=yes
WeaponStages=3
RateUp=1
RateDown=2
Stage1=50
Stage2=100
Stage3=150
Weapon1=GatStage1
Weapon2=GatStage1AA
Weapon3=GatStage2
Weapon4=GatStage2AA
Weapon5=GatStage3
Weapon6=GatStage3AA
```
Add the six weapons to `[Weapons]` and make them clearly different (e.g. `ROF=` 30 / 15 / 5, air weapons with an `AA=yes` projectile).

1. Fire at a target → faster after about 50 frames (stage 2), stage 3 after 100 frames.
2. Stop firing → back to stage 2 after about 25 frames, stage 1 after 50.
3. Attack an aircraft → fires the stage's air weapon.
4. Elite unit with `EliteStageN=`/`EliteWeaponN=` → other thresholds/weapons.
5. Building with `IsGattling=yes` → same behavior.
6. Save/load in stage 3 → stays in stage 3.

## Magnetron

Status: 2026-12-28, branch `feature/magnetron`. Tested in game. `IsMagBeam=yes` on the weapon turns on the visible beam, see [magnetic beam](#magnetic-beam-and-sonic-beam).

A weapon whose warhead has `IsLocomotor=yes` does no damage. It lifts a vehicle and pulls it through the air to a free cell beside the firer, where it is dropped. There is no timer (as in YR). The vehicle falls earlier if the firer moves, gets another target, is disabled by EMP or low power, or dies.

### Warhead

| Key | Default | Meaning |
|---|---|---|
| `IsLocomotor=` | no | `yes`: lifts vehicles instead of doing damage (as in YR). |
| `FallDamage=` | 0 | Fall damage in percent of the **maximum** strength, e.g. `25%`. In full only from full hover height, otherwise proportionally less. Ignores armor and can kill. 0 = no fall damage (as in YR). |
| `CloakWhileLifted=` | yes | `yes`: a vehicle that can cloak may do so while it is held. The Magnetron then loses it and it falls. `no`: it cannot cloak until it has landed (as in YR). |
| `FallBounce=` | yes | The vehicle bounces once or twice after the impact. |
| `FallRocking=` | 1.0 | Strength of the rocking after the impact, 0 = off. Voxel vehicles only. |
| `FallAnim=` | – | Animation on the ground at the impact, e.g. dust. It has to end by itself (no endless loop). |
| `FallSound=` | – | Sound of the impact. |

`Locomotor=` on the warhead (YR) is not read; the hover locomotor is fixed.

### Techno type

| Key | Default | Meaning |
|---|---|---|
| `Size=` | 1 | Size of the vehicle. The weapon only lifts vehicles whose `Size=` is **below** its `Damage=` (as in YR). |

TS has no `Size=`. The key is new and only used here, not for transports.

### Rules

| Section | Key | Default | Meaning |
|---|---|---|---|
| `[CombatDamage]` | `FallingDamageMultiplier=` | 1.0 | If the vehicle is destroyed by the impact, its surroundings take strength × this value as damage (`C4Warhead`). 0 = none. |
| `[CombatDamage]` | `CurrentStrengthDamage=` | yes | `yes`: current strength, `no`: maximum strength. |
| `[JumpjetControls]` | `CruiseHeight=`, `Climb=`, `Speed=`, `Acceleration=` | – | Hover height, climb and pull speed, shared with the jumpjets. |

### Landing

| Ground | Result |
|---|---|
| free cell | survives, takes `FallDamage=` |
| infantry | is crushed (own infantry too), the vehicle survives |
| vehicle, building, wall, impassable | the vehicle is destroyed and damages its surroundings |
| water | sinks if it cannot drive there |

The Magnetron gets the credit for the kill.

### Shadow of lifted vehicles

Status: 2026-12-29, branch `feature/magnetron-impact`. Tested in game.

The shadow stays on the ground (or on the bridge) while the vehicle rises. For voxel vehicles the game does so itself. Shape (SHP) vehicles in the air get the same shadow as jumpjet infantry: their darkened picture on the ground. The shadow from the shape file is only drawn on the ground and while the vehicle bounces. For shape vehicles with a turret the shadow only shows the body. There is no key for this.

### Impact

Status: 2026-12-29, branch `feature/magnetron-impact`. Tested in game. YR does not have this effect.

If the vehicle survives the fall, it bounces and tilts to a random side until it has settled. The lower the fall, the weaker the effect. `FallAnim=`, `FallSound=`, fall damage and crushed infantry only happen at the first impact. Until it lies still (a good second), the vehicle takes no orders, does not fire and cannot be lifted again. Its cell stays reserved meanwhile. A vehicle that is destroyed or sinks shows none of these effects.

### Valid targets

Ground vehicles with the Drive, Hover, Walk or Mech locomotor, including your own with a forced attack. Subterranean vehicles only on the surface (standing or driving), not while digging or below the ground. **Not:** infantry, buildings, aircraft, jumpjets, trains, visceroids, and vehicles that are under the Iron Curtain, in the war factory, unloading, carried by a carryall or already lifted. Against infantry and buildings the unit uses its secondary weapon, if that one works there.

Against vehicles it **always** uses the magnetic weapon, never the secondary one (as in YR). It therefore does not attack vehicles that cannot be lifted.

**Several Magnetrons on one vehicle** (as in YR): only one can hold it. The others cannot attack it meanwhile. After the landing it can be lifted again, also by another Magnetron.

**Difference from YR:** landed aircraft cannot be lifted.

A held vehicle cannot be selected, fire or follow orders, and leaves its team. It counts as flying, so other units need a weapon with `AA=yes` against it. After the landing, harvesters go back to work and combat vehicles of the computer go hunting.

### Technical notes

- `MagnetLocomotionClass` (`src/new/locomotion/magnetlocomotion.*`) replaces the locomotor on a hit. After the landing the vehicle gets a **new** locomotor of its type through `IPiggyback`, while YR keeps the old one. Nothing of the old move is left that way.
- Hit: `BulletClass::Detonate` (hook 0x00446652); `Explosion_Damage` is skipped by returning to 0x004468E6.
- Selection lock: `TechnoClass::Select` (0x0062F900).
- Shadow: hooks 0x00635276 (`TechnoClass::Techno_Draw_Object`) and 0x00653236 (`UnitClass::Unit_Draw_Shape`), plus the `Draw_Shape` calls 0x006352ED, 0x0063538D, 0x006354A8 and 0x00653282.
- Impact: state `STATE_BOUNCING`. The rocking is calculated by `TechnoClass::Rocking_AI` of the game.
- The link (`MagnetTarget`, `MagnetSource`) and the hover state are saved → saves of older DLLs can no longer be loaded.

Test:
```ini
[Weapons]
; add MagnetBeam and MagnetShake

[MAGTANK]
Primary=MagnetBeam
Secondary=MagnetShake   ; for buildings and infantry, never against vehicles

[MagnetBeam]
Damage=50               ; lifts Size up to 49
ROF=120
Range=10
Projectile=Invisible
Speed=100
Warhead=MagnetWH
IsMagBeam=yes

[MagnetWH]
IsLocomotor=yes
FallDamage=25%
Verses=100%,100%,100%,100%,100%

[MagnetShake]
Damage=40
ROF=60
Range=10
Projectile=Invisible
Speed=100
Warhead=AP
IsMagBeam=yes
```

1. Attack an enemy vehicle → it rises, floats over, falls beside the Magnetron and loses 25% of its maximum strength.
2. Move the Magnetron while it pulls → the vehicle falls at once.
3. Destroy the Magnetron while it pulls → the vehicle falls.
4. Drop it over infantry, a vehicle, a building and water → see the "Landing" table.
5. Drive after the landing, also on a ramp and a bridge → normal movement, the cell is free afterwards.
6. Two Magnetrons side by side with one target each → both vehicles land on different cells.
7. Attack infantry and buildings → secondary weapon.
8. Save and load while pulling and while falling → goes on.
9. Lift a harvester → it goes on harvesting after the landing.
10. Computer player with a Magnetron → only attacks targets that one of its weapons works on.
11. Several Magnetrons on the same vehicle → only one holds it, none fires its secondary weapon at it, not even during the takeoff or right before the impact.
12. Lift a subterranean vehicle on the surface → it falls normally, can drive and dig again afterwards. No attack while it digs or is below the ground.
13. Lift a vehicle that can cloak → with `CloakWhileLifted=yes` it cloaks and falls, with `no` it stays visible and is pulled all the way to the Magnetron.
14. Drop a vehicle from full height and shortly after the lift → bounces and rocks strongly or hardly at all, takes orders afterwards.
15. Send another unit to the cell while it bounces → it goes around. Destroy the vehicle meanwhile → the cell is free afterwards.
16. Save and load while it bounces → it goes on.
17. Lift a shape vehicle, also above a slope and a bridge → silhouette on the ground, no shadow floating along. From the first impact on the shadow from the shape file, without flickering while it bounces.

## Magnetic beam and sonic beam

Status: 2026-12-29, branch `feature/magnetron`. Tested in game.

The magnetic beam of YR is a second kind of the sonic wave (`IsSonic=`): the same distortion of the picture, but narrower and purple. Differences:

| | `IsSonic=yes` | `IsMagBeam=yes` |
|---|---|---|
| Width | 200 leptons | 100 leptons |
| Color | green-blue | purple |
| Duration | at most 80 frames, range about 8.5 cells | as long as the vehicle is held, otherwise as long as the target is attacked and in range |
| Damage on its way | yes (`AmbientDamage=`) | no |
| Direction | firer → target | target → firer for vehicles, otherwise firer → target |

There is no beam closer than 240 leptons (just under a cell, as in YR). `IsMagBeam=` is only the look and works on any weapon. Lifting depends on `IsLocomotor=` on the warhead alone. Without `IsMagBeam=yes` a Magnetron has **no visible beam**. If a weapon has both, `IsSonic=` applies.

### Weapon

All `SonicBeam…` keys apply to both beams. Based on Vinifera [PR 548](https://github.com/Vinifera-Developers/Vinifera/pull/548).

| Key | Default | Meaning |
|---|---|---|
| `IsMagBeam=` | no | `yes`: magnetic beam. |
| `SonicBeamColor=` | – | Color `R,G,B`. Without the key the beam keeps the tint of its kind. |
| `SonicBeamAlpha=` | 0.5 | Opacity of `SonicBeamColor=`, 0.0 to 1.0. |
| `SonicBeamIsClear=` | no | `yes`: no color, distortion only. |
| `SonicBeamSineDuration=` | 0.125 (magnetic: 0.1) | Density and speed of the ripples. Higher = closer together. 0.01 to 3.0. |
| `SonicBeamSineAmplitude=` | 12.0 | Strength of the ripples. Values above 9 are capped. |
| `SonicBeamOffset=` | 0.49 | Added to the ripple. |
| `SonicBeamSurfacePattern=` | circle | Shape of the ripples: `circle`, `ellipse`, `rhombus`, `square`. |
| `SonicBeamSinePattern=` | circle | Profile of the ripples: `circle` (sine), `square`, `sawtooth`, `triangle`. |
| `SonicBeamStartPinLeft=`, `SonicBeamStartPinRight=` | 30,-100,0 and 30,100,0 (magnetic: 0,-50,0 and 0,50,0) | Corners at the start of the beam in leptons. X along the beam, Y across it. |
| `SonicBeamEndPinLeft=`, `SonicBeamEndPinRight=` | -30,-100,0 and -30,100,0 (magnetic: 0,-50,0 and 0,50,0) | Corners at the end of the beam. Z is ignored. |

**Differences from PR 548:**

- `SonicBeamAlpha=` is a real opacity. In the PR it only changed the brightness.
- The default pins have other signs, so a beam without these keys looks like the original one.
- The patterns `ellipse`, `rhombus`, `square`, `sawtooth` and `triangle` are calculated differently; the formulas of the PR gave almost no ripples.

**Edge of the screen:** the beam no longer takes pixels from outside the picture. The original game does, and can crash when a Disruptor fires at the edge of the screen. This applies to every sonic beam, also without new keys.

**Difference from YR:** the ripples run without a jump (YR resets its counter imprecisely). The beam also ends when the target gets out of range.

### Technical notes

- For the game the magnetic beam is a `WAVE_SONIC`; `WaveClassExtension` stores its weapon and kind. It has its own logic through the hooks 0x00671B00 (`AI`) and 0x00672AA0 (`Wave_Shape_AI`).
- Drawing: `Set_Sonic_Pixel` (0x00670370) is replaced, set up in 0x00670F34. Size: 0x00672171. Firing: `TechnoClass::Fire_At`, 0x00631193.
- New saved data → saves of older DLLs can no longer be loaded.

Test:
```ini
[MagnetBeam]
IsMagBeam=yes

[MagnetShake]
IsMagBeam=yes

[SonicZap]                  ; weapon of the Disruptor, IsSonic=yes
SonicBeamColor=255,80,0
SonicBeamAlpha=0.6
```

1. Lift a vehicle → a purple beam grows from the vehicle to the Magnetron, follows it and fades when the vehicle is dropped.
2. Attack a building → beam from the Magnetron to the building, stays between the shots, disappears on a stop order or when the building is destroyed.
3. Units between the Magnetron and its target → take no damage from the beam.
4. Destroy or move the Magnetron while it pulls → the beam fades.
5. Save and load while pulling → the beam is still there.
6. Disruptor without new keys → looks as before and does damage.
7. Fire Disruptor and Magnetron at all four edges of the screen → no crash, no artifacts.
8. Try `SonicBeamColor`, `SonicBeamIsClear`, the pins and the patterns one by one.

## Mind control

Status: 2026-12-29, branch `feature/mind-control`. Tested in game.

A weapon whose warhead has `MindControl=yes` does no damage, it takes over its target. The target then belongs to the house of the controller and takes orders as usual. When the controller dies, leaves the map or changes sides itself, the unit returns to its original owner, or to a neutral house if that owner has been defeated.

As in YR, `Damage=` of the weapon is the **number of targets** that can be controlled at the same time:

- `Damage=1` (Yuri): a new target replaces the old one, which is set free.
- `Damage=3` (Yuri Prime): no further target once all slots are taken.
- `InfiniteMindControl=yes` (Master Mind): any number of targets, but the controller takes damage if there are too many (overload).

A controller without a free slot does not look for a target on its own and does not retaliate. Attack orders still work.

### Keys

| Section | Key | Default | Meaning |
|---|---|---|---|
| Warhead | `MindControl=` | no | Takes over the target instead of damaging it. |
| Weapon | `InfiniteMindControl=` | no | More targets than `Damage=`, at the price of overload. |
| Techno type | `ImmuneToPsionics=` | no, buildings yes | `yes`: cannot be controlled. Buildings only with `ImmuneToPsionics=no`. |
| Techno type | `PipScale=MindControl` | – | Shows the used slots as pips (at most 10), and one more during overload. |
| Techno type | `MindControlRingOffset=` | 140 | Height of the animation above the unit in leptons. Buildings use their own height. |
| Techno type | `LeptonMindControlOffset=` | 70 | Height at which the link line ends, in leptons. |
| Techno type | `MindClearedSound=` | – | Sound when set free, overrides the one from `[AudioVisual]`. |
| `[CombatDamage]` | `ControlledAnimationType=` | – | Animation above controlled units. |
| `[CombatDamage]` | `MindControlAttackLineFrames=` | 15 | How long the line is always visible after a capture. |
| `[CombatDamage]` | `OverloadCount=` | 3,5,8,12 | Overload stages: stage 1 lasts up to 3 targets, stage 2 up to 5, and so on. |
| `[CombatDamage]` | `OverloadDamage=` | 0,10,20,40 | Damage per hit for each stage (`C4Warhead`). |
| `[CombatDamage]` | `OverloadFrames=` | 30,30,30,30 | Frames between two hits for each stage. |
| `[AudioVisual]` | `YuriMindControlSound=` | – | Sound of a capture (only for the two players involved). |
| `[AudioVisual]` | `MindClearedSound=` | – | Sound when a unit is set free. |
| `[AudioVisual]` | `MasterMindOverloadDeathSound=` | – | Sound when the overload damage starts. |
| `[General]` | `AICaptureNormal=` | 100 | What the AI does with captured units, in percent: team, grinder, bio reactor, hunt, nothing. |

`ImmuneToPsionics=` also applies to the Psychic Dominator. For buildings, `Dominator.CaptureBuildings=` remains decisive there.

### Rules

- Cannot be taken over: own and already controlled units, units under the Iron Curtain or Force Shield, units held by a Magnetron, slaves of a Slave Miner, launched aircraft and missiles of a carrier, buildings while they are built up or torn down.
- Controlled units, and controllers with at least one target, cannot enter transports (as in YR).
- If somebody else takes over the unit (trigger, Psychic Dominator, vehicle thief), it is theirs for good.
- A controlled MCV stays controlled as a construction yard, and vice versa.
- The line to the controller is visible while one of the two is selected, and shortly after the capture.
- If the unit has a second weapon, it uses that one against targets it cannot take over.
- AI: if the team of the controller has room for the unit type, the unit joins it. Otherwise it attacks. Unarmed units such as harvesters go on with their normal work.

### Differences from YR

- No grinder and no bio reactor: those shares of `AICaptureNormal=` count as hunt. `AICaptureWounded=`, `AICaptureLowPower=`, `AICaptureLowMoney=` and `MindControlDecision=` on team types therefore do not exist.
- `MindControl=yes` also works on the secondary weapon, YR only checks the primary.
- All lines start at the firing position of the weapon, not at `AlternateFLH0` to `4`.
- Overload shows sparks, but the vehicle does not rock.
- Controlled infantry can enter hospitals and armories.
- The default values of the `Overload…` keys are our own.

### Technical notes

- `src/new/mindcontrol/`. YR keeps a list at the controller (`CaptureManagerClass`). Here every controlled unit knows its controller, and once per frame it is checked whether the control still holds.
- Hooks: 0x004BF910 (`HouseClass::Blowup_All`, sets everything free before a defeat), 0x0064F440 (`UnitClass::Receive_Message`, transports).
- New saved data → saves of older DLLs can no longer be loaded.

Test:
```ini
; RULES.INI
[InfantryTypes]
N=YURI

[YURI]
Primary=MindControlGun
PipScale=MindControl
ImmuneToPsionics=yes

[MindControlGun]
Damage=1
ROF=200
Range=7
Projectile=Invisible
Speed=100
Warhead=Controller

[Warheads]
N=Controller

[Controller]
MindControl=yes
Verses=100%,100%,100%,100%,100%

[CombatDamage]
ControlledAnimationType=MINDANIM
```

`N` is the next free number of the list. `MINDANIM` stands for an animation of your own; without the key there is only the line. The animation runs as long as the control lasts.

1. Attack an enemy vehicle → it changes sides, line and animation appear, it takes orders.
2. Attack a second target (`Damage=1`) → the first one returns. With `Damage=3`, hold three targets; a fourth is refused.
3. Kill the controller → all units return.
4. Send a controlled unit into a transport → refused.
5. Take over an enemy MCV and deploy it, then kill the controller → the construction yard returns.
6. Take over a harvester while it unloads → it leaves and works for the new house.
7. `InfiniteMindControl=yes` with more than three targets → sparks and damage.
8. Save and load during control → everything is kept; then kill the controller.
9. AI opponent with a controller → it takes over units and attacks with them.
10. Psychic Dominator on controlled units → they stay with the new owner.

## Terror Drone (parasite)

Status: 2026-12-30, branch `feature/terror-drone`. Infection and jump tested in game, faster running since the fix and throwing it out with `Sonic=` not yet.

A unit whose weapon has a warhead with `Parasite=yes` jumps into its target instead of shooting at it. It flies there in an arc, then disappears from the map and damages the victim from inside, once per `ROF=` with the `Damage=` of the weapon. Infantry dies at once. When the victim is destroyed, the drone comes out in its place.

### Keys

| Section | Key | Default | Meaning |
|---|---|---|---|
| Warhead | `Parasite=` | no | The firer jumps into the target. |
| Warhead | `Paralyzes=` | 0 | Every bite stops a vehicle for this many frames, like an EMP. |
| Warhead | `Sonic=` | no | A hit throws the drone out of its victim. The firer then stops attacking the victim. Not the same as `IsSonic=` on the weapon, which only creates the sonic wave. |
| Techno type | `Parasiteable=` | yes | `no`: drones cannot jump into it. |
| Techno type | `SuppressionThreshold=` | 0 | On the drone: hits on its victim above this damage suppress it. |
| Techno type | `ChargeSpeedMultiplier=` | 1.0 | Factor for the speed on the ground while the unit attacks. Works for all units, not only for drones. |

`Damage=`, `ROF=`, `Range=` and `Verses=` of the weapon work as usual. `Verses` 0% against an armor means that the drone does not attack such targets. `Anim=` of the weapon plays at the victim with every bite, by its facing if there are eight or more entries. The sparks come from `DefaultSparkSystem=`.

### Setting the damage

`Damage=` of the weapon is the damage per bite, `ROF=` the time between two bites in frames. The first bite comes with the landing.

| Goal (starting from `Damage=45`, `ROF=30`) | Setting |
|---|---|
| Same damage, spread more evenly | `Damage=15`, `ROF=10` |
| Twice as fast | `ROF=15` or `Damage=90` |
| Half as fast | `ROF=60` |

- `ROF=` is also the time after a jump before the drone can jump again. It is three times as long if the drone is thrown out of a living victim.
- Sparks and rocking come with every bite.
- `Verses=` of the warhead sets the damage per armor. Infantry always dies at once.
- `ROF` as a veteran ability does not speed up the bites.

### Throwing the drone out

`Sonic=yes` belongs on the **warhead**, `IsSonic=` on the weapon has nothing to do with it. Example for the Disruptor:

```ini
[SonicWarhead]
Sonic=yes
```

- Works with any weapon, also without a sonic wave. An infected vehicle of your own can be freed with a forced attack, but it still takes the damage of the weapon.
- The hit itself does not suppress the drone. If other hits suppressed it shortly before, it dies.

### Jump

- The drone takes off from the range of the weapon (`Range=`), so more range means a longer jump. The jump follows the victim if it drives on.
- Shape vehicles show their attack frames during the jump (`FiringFrames=` in `ART.INI`), spread over the whole flight. Without them the walk frame stands still.
- The first damage comes with the landing.
- During the jump the drone takes no orders, but it can be shot down.
- If the victim dies first, leaves the map or gets protected, the drone lands where it is at that moment.

### Faster running

`ChargeSpeedMultiplier=1.5` lets the unit run at 1.5 times its speed while it has a target and attacks, hunts or chases it from guard. It does not count for a move order. It adds up with `FASTER` and other bonuses, but has no effect on aircraft and jumpjets.

Fixed along with it: above 31 leptons per frame (about `Speed=12`, with all bonuses) infantry and walkers stepped over their target point at some cells and turned on the spot. The bug is in the original game and mostly showed on diagonal paths.

**Attack dog:** with `Parasite=yes` infantry jumps as well. The victim dies at once and the dog then stands in its place. With `Verses=100%,0%,0%,0%,0%` it only attacks targets with `Armor=none`.

### Rules

- Possible victims: vehicles and infantry on the ground. Not possible: buildings, aircraft, flying or underground units, units that already have a parasite, units held by a Magnetron and units under the Iron Curtain or Force Shield.
- **Suppression:** if somebody else hits the victim with more than `SuppressionThreshold=`, the drone is suppressed for `damage × 2 − threshold` frames. If the victim dies during that time, the drone dies too.
- **The drone dies** when the victim is repaired (repair bay with enough money, weapon with negative damage), when it gets under the Iron Curtain or Force Shield, when the house of the drone is defeated, or when there is no room to come out.
- **The drone comes out alive** when the victim dies, is moved by the Chronosphere, is hit by `Sonic=yes` or leaves the map (an MCV deploys, a Carryall). If it is suppressed at that moment, it dies instead. If the victim is still alive and on the map, the drone can only jump again after `ROF × 3` frames.
- Infected units cannot enter transports.
- If the drone was selected, it is selected again after it comes out.
- A unit with a second weapon uses it against targets it cannot jump into.

### Differences from YR

- `Parasite=yes` also works on the secondary weapon, YR only checks the primary.
- In YR the drone disappears at the shot (`LimboLaunch=`) and the projectile flies in its place. Here the unit itself flies, so there is no `LimboLaunch=`, and the projectile should be `Invisible`.
- YR has no `ChargeSpeedMultiplier=`. The model is the dog of Red Alert 1, which runs twice as fast when it attacks.
- Landed aircraft cannot be infected.
- No giant squid: the special case for ships is missing.
- The drone does not rejoin its team after it comes out. In skirmish a computer drone goes hunting, in missions it waits.
- Only voxel vehicles visibly rock.

### Technical notes

- `src/new/parasite/`. YR has a separate object for this (`ParasiteClass`). Here drone and victim know each other through their extensions, and everything runs once per frame in `ParasiteClass::Update_All`.
- During the jump the drone has its own locomotor (`src/new/locomotion/leaplocomotion.*`), after it comes out again a new one of its type.
- Hooks: 0x004A2DE0 (`FootClass::Take_Damage`), 0x004A5E38 (`FootClass::Current_Speed`), 0x005575A2 and 0x0066DF02 (step length of `MechLocomotionClass` and `WalkLocomotionClass`), 0x0064F440 (`UnitClass::Receive_Message`, transports and repair, shared with mind control).
- New saved data → saved games of older DLLs can no longer be loaded.

Test:
```ini
; RULES.INI
[VehicleTypes]
N=DRON

[DRON]
Name=Terror Drone
Primary=DroneJump
Strength=100
Armor=light
Speed=10
Sight=4
ROT=10
Parasiteable=no
SuppressionThreshold=10
ChargeSpeedMultiplier=1.5
; plus Cost, TechLevel, Owner, Prerequisite, Locomotor as for other vehicles

[DroneJump]
Damage=50
ROF=60
Range=1.8
Projectile=Invisible
Speed=100
Warhead=DroneWH

[Warheads]
N=DroneWH

[DroneWH]
Parasite=yes
Verses=100%,100%,100%,100%,100%
```

`N` is the next free number of the list. The unit needs its own artwork or `Image=`.

1. Attack an enemy vehicle → the drone disappears, the vehicle takes damage regularly, throws sparks and rocks.
2. Wait until it is destroyed → the drone stands in its place and is selected again.
3. Attack infantry → dies at once, the drone comes out.
4. Send the infected vehicle to a repair bay → the drone dies.
5. Destroy the infected vehicle with strong weapons → the drone dies too.
6. Send the infected vehicle into a transport → not possible.
7. Deploy an infected MCV → the drone stands next to it.
8. Iron Curtain on the victim → the drone dies. Chronosphere → it comes out at the destination.
9. Victim on a bridge → the drone comes out on the bridge.
10. Two drones on the same target → only one jumps in.
11. `Paralyzes=30` → the vehicle stops briefly after every bite.
12. Save and load while a unit is infected → everything continues.
13. Computer player with drones → only attacks targets they can jump into.
14. Attack from far away → the drone runs faster than on a move order and visibly jumps into the target.
15. Moving target → the jump follows it.
16. Destroy the victim during the jump → the drone lands and takes orders as usual.
17. Save and load during the jump.
18. Attack a target far away in all eight directions, also a unit of your own with a forced attack → the drone runs through without turning around.
19. Hit an infected vehicle with a `Sonic=yes` warhead → the drone comes out alive, the firer stops.

## Shadows for turrets and animations

Status: 2026-12-27, branch `feature/shadows`. Tested in game.

### Animations (already part of Vinifera)

Shadows for SHP animations already exist and work as in YR. This includes building animations and SHP turrets of buildings (`TurretAnimIsVoxel=no`). In `ART.INI`:

| Key | Default | Meaning |
|---|---|---|
| `Shadow=` | no | The second half of the SHP holds the shadow frames (frame n → shadow n + frame count/2). |

The SHP **must** contain the shadow frames, so it needs twice as many frames. An SHP turret with 32 facings needs 64 frames. Without them, a wrong image appears as the shadow.

### Voxel turrets and barrels (new)

TS only draws the shadow of the hull for vehicles, and no turret shadow at all for buildings with a voxel turret.

| File | Key | Default | Meaning |
|---|---|---|---|
| `RULES.INI` `[AudioVisual]` | `DrawTurretShadow=` | no | Shadows for all voxel turrets and barrels (named as in Phobos). |
| `ART.INI` vehicle/building | `TurretShadow=` | – | Overrides `DrawTurretShadow=` for this type. |
| `ART.INI` vehicle/building | `UseTurretShadow=` | no | As in YR: the turret casts the shadow **instead of** the hull. For buildings the same as `TurretShadow=yes`. |

`TurretShadow=` takes precedence over `UseTurretShadow=`, which takes precedence over `DrawTurretShadow=`. The original YR only has either the hull or the turret shadow for vehicles, and none for building turrets. Both together match Phobos.

### Technical notes

- Vehicles: hull, turret and barrel are merged into **one** silhouette (`Patch_Call` 0x0065260D), so overlapping parts are not darkened twice.
- Only the rest position (turret forward, barrel level, no recoil) goes to the voxel cache. Anything else is drawn anew each time, like the turret itself.
- Buildings: hooks 0x0042816E (turret and barrel), 0x004285B6 (barrel only), 0x004286C3 (`BarrelAnimIsVoxel=yes`). The shadow lies at the base of the turret (`TurretAnimX/Y`) and uses its `TurretAnimZAdjust=`.
- TS casts voxel shadows almost straight down. Mostly the parts that reach beyond the hull are visible, usually the barrel.
- Turrets of SHP vehicles do not get a shadow of their own.
- New type data → saves of older DLLs can no longer be loaded.

Test:
```ini
; RULES.INI
[AudioVisual]
DrawTurretShadow=yes
```
1. Tank with a voxel turret: let the turret turn → the barrel shadow turns with it, also on slopes.
2. Voxel gun turret (e.g. `GATUR`) → shadow below the turret, turns with it.
3. `TurretShadow=no` on a type → only the hull shadow there.
4. Cloaked unit → no shadow.
