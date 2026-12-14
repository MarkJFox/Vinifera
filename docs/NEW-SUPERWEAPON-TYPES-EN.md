# New Super Weapon Types (Framework)

English version of `NEW-SUPERWEAPON-TYPES.md`.

Status: 2026-11-30, branch `feature/new-superweapon-types`. The framework and the first type, `PsychicReveal`, were tested in game (human and AI, reveal without height occlusion, growing circle with `Reveal.Delay=`, `SW.Animation=` in house color). Save/load was tested, also while the circle is still growing. **Multiplayer has not been checked yet.**

## Purpose

Tiberian Sun knows exactly seven values for `Type=` (`MultiMissile`, `EMPulse`, `Firestorm`, `IonCannon`, `HunterSeeker`, `ChemMissile`, `DropPod`). They are hard coded in the `switch` of `SuperClass::Place` and in the AI. The framework allows additional types without touching these seven. It is the basis for the RA2/YR super weapons (Iron Curtain, Lightning Storm, Paradrop, Chronosphere, …).

**The seven original types stay unchanged.** In particular, `DropPod` is not replaced (unlike in DTA, where `Patch_Jump(0x0060C880, …)` overwrites the drop pod logic with a paradrop). Paradrop is a type of its own here.

## Usage (INI)

```ini
[SuperWeaponTypes]
8=SomeNewSpecial

[SomeNewSpecial]
Type=<name of a new type>      ; e.g. Type=PsychicReveal
Action=...                     ; as before; without Action the super weapon fires straight from the sidebar
ActionOutOfRange=...           ; cursor when the target is invalid (default: EMPulseRange)
; all other keys (RechargeTime, IsPowered, SidebarImage, ShowTimer, Description, ...) as usual
```

- `SW.Range=` – range of the effect in cells (floating point, as in Ares). Affects new types only; without a value the type's default applies. On original super weapons (Ion Cannon, Nuke, …) the key does not change the effect, it only sets the range circle there (see below).
- **Range circle** (as in RA2/YR): while the player targets with the super weapon, an ellipse around the cell under the mouse shows which cells the effect reaches. Same look as the weapon range circle of the defenses. Local display only, no influence on the effect or multiplayer sync.
  - New types show it automatically with their actual range (`SW.Range=` or their default): IronCurtain, GeneticMutator and ChronoSphere 1.5, LightningStorm 10, ForceShield 4, PsychicDominator 3, PsychicReveal 3, SpyPlane 5, VeinBloom 3, EggDrop 2, FiendSwarm 3. ParaDrop and ParaBomb have no area of effect and show no circle.
  - Original super weapons show a circle only if `SW.Range=` or `SW.RangeIndicator=` is set. Their effect stays unchanged (Ion Cannon/Nuke: through their warheads, e.g. `CellSpread=`), so pick a value that matches the real effect.
  - `SW.RangeIndicator=` – radius of the circle in cells, display only (overrides the automatic value; e.g. a Lightning Storm with `Lightning.DarknessRange=`).
  - `SW.ShowRange=no` – show no circle (default `yes`).
  - `SW.RangeIndicatorColor=R,G,B` – color (default: the player's house color).
- `SW.Animation=` – animation (entry from `[Animations]`) played on the target cell when the super weapon fires (as in Ares). It stands on the ground or bridge of the cell; whether it plays once or loops is up to the animation itself (`LoopCount=` etc.). Enemies only see it on revealed terrain. With `AltPalette=yes` it appears in the owner's house color. Applies to all new types and only plays when the super weapon actually fires.
- `SW.AnimationHeight=` – height of the animation above the ground in leptons (default 0; 104 is roughly one height level).
- `SW.AnimationVisibility=` – who sees and hears the animation (as in Ares): `all` (default), `owner` (only the player firing the super weapon), `allies` (that player and their allies), `enemies` (only the enemies). Observers always see it. The animation still exists on every computer; only drawing and sounds (`Report=`, `StopSound=`, `ExpireSound=`) are suppressed, so there is no desync. Follow-up animations (`Next=`, `StartAnims=` etc.) do not inherit the restriction.
- Unknown `Type=` names are ignored as in the original game; the debug log shows a warning.
- Buildings grant the super weapon as before through `SuperWeapon=` / `SuperWeapon2=`.

## Available Types

### `Type=PsychicReveal`

Reveals the map around the target cell for the owner (like Psychic Reveal in Yuri's Revenge). With `AllyReveal=yes` in the rules, allies see the revealed area as well (behavior of `MapClass::Sight_From`).

- `SW.Range=` – radius in cells, default 3, rounded, limited to 1–10 (TS cannot reveal more than 10 cells at once).
- Target: any cell in the visible part of the map. Outside of it the cursor shows `ActionOutOfRange`.
- The whole circle is revealed regardless of terrain. Even with `RevealByHeight=yes`, higher cells are not left hidden (as with the trigger action "Reveal around waypoint" with P4 ≠ 0).
- `Reveal.Delay=` – lets the circle grow from the inside out: it starts with radius 1 and grows by one cell every `Reveal.Delay` frames until `SW.Range` is reached. Default 0 = everything at once. Time until the full circle: (radius − 1) × `Reveal.Delay` frames (game frames; the real time depends on the game speed).
- Firing again while a circle is still growing reveals the old one completely at once and starts the new one.
- The circle keeps growing even if the super weapon's building is destroyed in the meantime.
- AI: reveals the base center of its current enemy as soon as the super weapon is ready.

### Testing

```ini
[SuperWeaponTypes]
8=RevealSpecial                ; next free number

[RevealSpecial]
Name=Psychic Reveal
Type=PsychicReveal
Action=IonCannon               ; existing target cursor
ActionOutOfRange=NoMove
SW.Range=5
Reveal.Delay=5                 ; one cell larger every 5 frames, 0 = instantly
SW.Animation=IONBLAST          ; any existing animation
SW.AnimationVisibility=owner   ; only the firing player sees the animation
IsPowered=true
RechargeTime=1
SidebarImage=PulsIcon          ; existing cameo for testing
ShowTimer=yes

[GARADR]                       ; attach to the GDI radar for testing
SuperWeapon=RevealSpecial
```

Checks:
1. Build a radar → the button appears in the sidebar and charges for one minute.
2. Click it → target cursor. Click on black terrain → the circle visibly grows ring by ring to radius 5, the charge restarts.
3. **Same cursor as the Ion Cannon:** with the Ion Cannon ready at the same time, Reveal must still fire (fix of `From_Action`, see below) and vice versa.
4. The animation from `SW.Animation=` appears on the target cell, also on hills and bridges at the right height. With `SW.AnimationVisibility=owner` only the firing player sees and hears it (check in multiplayer or by observing the AI).
5. AI with a radar: the debug log (developer mode) shows `PsychicReveal: house=...`.
6. Save and load with the super weapon charged and while the circle is still growing (with a large `Reveal.Delay`, e.g. 60).
7. In multiplayer: fire on both sides without a desync.

### `Type=SpyPlane`

Aircraft take off at the map edge, fly to the target, reveal it and leave the map on the other side (like the Spy Plane in Red Alert 2). They can be shot down on the way; then nothing is revealed.

- `SpyPlane.Type=` – aircraft type from `[AircraftTypes]` (required; without it nothing flies, with a warning in the debug log).
- `SpyPlane.Count=` – number of aircraft, default 1. Several fly side by side; each one reveals when it reaches the target.
- `SW.Range=` – radius at the target, default 5, limited to 1–10. Along the route the aircraft reveals with its own `Sight=`.
- Target and AI as with `PsychicReveal` (AI: the enemy's base center).
- They enter from the map edge on the line target → own base, i.e. "from home" (without a base, or with a target inside the own base: from the house's starting edge), and leave on the extension of that line beyond the target.
- The aircraft keep their course even if the player selects them and gives orders. Best set `Selectable=no` on the aircraft.
- Super weapon aircraft always fly with the normal TS flight control, not with the Aftermath FixedWing control (which would make them crash without an airfield).

Test:
```ini
[SuperWeaponTypes]
9=SpyPlaneSpecial

[SpyPlaneSpecial]
Name=Spy Plane
Type=SpyPlane
Action=IonCannon
ActionOutOfRange=NoMove
SpyPlane.Type=ORCA             ; an existing aircraft for testing
SpyPlane.Count=1
SW.Range=5
IsPowered=true
RechargeTime=1
SidebarImage=PulsIcon
ShowTimer=yes

[GAHPAD]                       ; attach to the GDI helipad for testing
SuperWeapon=SpyPlaneSpecial
```

Checks:
1. Fire → the aircraft appears at the map edge near the own base and flies to the target.
2. Over the target the circle is revealed, the aircraft flies on and disappears at the opposite map edge.
3. Select the aircraft and send it away → it returns to its course.
4. Shoot it down on the way (put flak in its path) → no game crash, nothing is revealed.
5. Save/load during the flight → it keeps flying and reveals.
6. AI: the debug log shows `SuperWeaponAircraft: ...` and `SpyPlane: ...`.

### `Type=ParaDrop`

An aircraft flies from the map edge to the target and drops units by parachute there (like Paradrop in Red Alert 2). The flight is the same as for the Spy Plane: in "from home", out on the other side. If the aircraft is shot down before, the units are lost.

On the super weapon (applies to everyone who fires it):
- `ParaDrop.Aircraft=` – transport aircraft.
- `ParaDrop.Types=` – comma separated list of units (infantry and vehicles).
- `ParaDrop.Num=` – number per entry in `ParaDrop.Types` (missing values = 1).

On the side (`[GDI]`, `[Nod]`, … – the default when the super weapon sets nothing; this way each side gets its own troops with the same super weapon):
```ini
[GDI]
ParaDrop.Aircraft=ORCATRAN
ParaDrop.Types=E1,E2
ParaDrop.Num=6,2
```

- Dropping starts at the target: one parachute every `ParaDrop.Delay` frames, alternating half a cell left and right of the flight path (as in Red Alert 2). `ParaDrop.Delay=` is set on the **aircraft type** (e.g. `[ORCATRAN] ParaDrop.Delay=8`), default 5 as in RA2; it applies to the super weapon and the trigger action. If the drop cell is not free, the drop is retried further along the flight; the troops then spread out along the flight path. Whatever has not jumped by the map edge disappears with the aircraft.
- Parachute: `Parachute=` from `[General]` (house color with `AltPalette=yes`).
- AI: drops over the base center of its enemy.

Test:
```ini
[SuperWeaponTypes]
10=ParaDropSpecial

[ParaDropSpecial]
Name=Paradrop
Type=ParaDrop
Action=IonCannon
ActionOutOfRange=NoMove
ParaDrop.Aircraft=ORCATRAN
ParaDrop.Types=E1,E2
ParaDrop.Num=5,2
IsPowered=true
RechargeTime=1
SidebarImage=PulsIcon
ShowTimer=yes

[GAHPAD]
SuperWeapon2=ParaDropSpecial
```

Checks:
1. Fire → aircraft from the edge; over the target 7 soldiers jump one after another and land.
2. Target with buildings/water → the soldiers jump over free cells further along the flight.
3. Shoot the aircraft down before the target → no troops, no game crash.
4. Without `ParaDrop.*` on the super weapon → the values of the player's side.
5. Save/load during the flight and during the drop.

### Trigger action "Paradrop Team at Waypoint" (140)

For missions: drops a team at the waypoint, with the same sequence as the super weapon.

- PARAM1 (NeedCode Team = 1): the TeamType. Its TaskForce determines what is dropped (any of the house's units). The first **aircraft type** in the TaskForce is the transport; its quantity is the number of aircraft (the troops are split among them). Without an aircraft in the TaskForce: `ParaDrop.Aircraft=` of the team house's side.
- PARAM2: direction the aircraft come from (relative to the screen): 0 = automatic, from the direction of the team house's base, 1 = North, 2 = North-East, 3 = East, 4 = South-East, 5 = South, 6 = South-West, 7 = West, 8 = North-West. They leave on the opposite side.
- PARAM6: waypoint of the drop.
- The dropped units **form the team and run its script** (e.g. attack, move to waypoint). The TeamType's `VeteranLevel` is applied.
- The house is the TeamType's house.

Map entry (format see `docs/Mapping.md`):
```ini
[Actions]
; trigger ID = count, 140, 1, TeamType, direction, 0, 0, 0, waypoint
01000010=1,140,1,01000005-G,7,0,0,0,A          ; comes from the west
```

Checks:
1. Team with TaskForce `ORCATRAN` ×1 + `E1` ×6, script "Attack Waypoint" → drop at the waypoint, then the soldiers attack.
2. TaskForce without an aircraft → the side's aircraft.
3. Two transports in the TaskForce → two aircraft, troops split.

### `Type=ParaBomb`

Bombers fly from the map edge over the target and drop a line of bombs on parachutes (Parabombs from Red Alert). The flight is the same as for the Spy Plane. The line of bombs is **centered on the target**: dropping starts before the target and continues past it.

All `ParaBomb.*` values can also be set on the **side** (`[GDI]`, `[Nod]`, …). The super weapon uses its own values and, for missing ones, those of the player's side; the trigger action does it the other way round (side first).
```ini
[Nod]
ParaBomb.Aircraft=ORCAB
ParaBomb.Weapon=ParaBombWeapon
ParaBomb.Count=2
```

- `ParaBomb.Aircraft=` – bomber (required, here or on the side).
- `ParaBomb.Count=` – number of bombers, default 1. Several aircraft (applies to all types and the trigger actions) start offset side by side and one after another, all fly over **the same target point** and continue on their own line. Adjustable on the **aircraft type**: `Formation.Spacing=` (cells across the flight direction, default 8) and `Formation.Delay=` (frames between two take-offs, default 30). Waiting aircraft stay in limbo until they start (saved with the game).
- `ParaBomb.Weapon=` – WeaponType of the bomb (required, here or on the side): `Damage`, `Warhead`, `Projectile` and `Bright` are used. The **Projectile must have `Dropping=yes`**, otherwise the bomb would never explode – in that case the super weapon does not fire, with a warning in the debug log.
- `ParaBomb.Bombs=` – bombs per bomber, default 6.
- `ParaBomb.Delay=` – frames between two bombs; 0/empty = `ParaDrop.Delay=` of the aircraft type (default 5).
- Parachute: `BombParachute=` from `[General]` (`PARABOMB` in Aftermath). Palette as for any animation in art.ini: without a value `ANIM.PAL`; `Palette=` for a palette of its own; `AltPalette=yes` colors it in the dropping house's color (with `Palette=unittem.pal` as for `[PARACH]`).
- If the bomber is shot down, its remaining bombs are lost. Whatever has not been dropped by the map edge is lost.
- AI: bombs the base center of its enemy.

Test (Aftermath's rules.ini has no projectile with `Dropping=yes` yet):
```ini
[SuperWeaponTypes]
11=ParaBombSpecial

[ParaBombSpecial]
Name=Parabombs
Type=ParaBomb
Action=IonCannon
ActionOutOfRange=NoMove
ParaBomb.Aircraft=ORCAB
ParaBomb.Count=2
ParaBomb.Weapon=ParaBombWeapon
ParaBomb.Bombs=6
IsPowered=true
RechargeTime=1
SidebarImage=PulsIcon
ShowTimer=yes

[ParaBombWeapon]
Damage=160
Range=1
ROF=1
Projectile=ParaBombP
Speed=0
Warhead=ORCAHE

[ParaBombP]
Dropping=yes
Image=<bomb SHP>   ; graphic of the bomb on the parachute

[GAHPAD]
SuperWeapon2=ParaBombSpecial
```

Checks:
1. Fire → two bombers from the edge; 6 bombs each on parachutes, the line centered over the target; explosion on landing with the warhead's damage.
2. Projectile without `Dropping=yes` → no flight, warning in the debug log.
3. Shoot the bomber down before the target → no bombs, no crash.
4. Save/load while bombs are being dropped.

### Trigger action "Parabombs at Waypoint" (141)

For missions: bombers of the trigger's house drop parachute bombs on the waypoint, with the same sequence as the super weapon.

- Values: first the `ParaBomb.*` values of the trigger house's **side**, missing values from the first super weapon with `Type=ParaBomb`. If the bomber or the weapon is still missing after that, nothing happens (warning in the debug log).
- PARAM1: direction as for action 140 (0 = automatic, from the direction of the base, 1 = North, 2 = North-East, 3 = East, 4 = South-East, 5 = South, 6 = South-West, 7 = West, 8 = North-West).
- PARAM6: target waypoint.

```ini
[Actions]
; trigger ID = count, 141, 0, direction, 0, 0, 0, 0, waypoint
01000011=1,141,0,3,0,0,0,0,B          ; comes from the east
```

### `Type=IronCurtain`

Makes all objects in the area around the target invulnerable for a while (Iron Curtain from Red Alert 2). Uses the same effect as trigger action 136 "Apply Iron Curtain": no damage, pulsing glow (`IronCurtainFlashRate=`, `IronCurtainPulseTable=` etc. in `[AudioVisual]`).

- `SW.Range=` – radius in cells, default 1.5 (= the 3×3 cells from RA2). Buildings count if any of their cells is in the area.
- `IronCurtain.Duration=` – duration in frames; 0/empty = `[General] IronCurtainDuration=` (default 675).
- `SW.AffectsHouse=` – whose objects: `all` (default, as in RA2 – enemies in the area are protected as well), `owner`, `allies` (including the own house), `enemies`.
- `IronCurtain.KillInfantry=` – `yes`: infantry in the area dies instead of being protected (as in RA2). Default `no`.
- Only objects on the ground; aircraft in flight are not affected.
- Sound: `[AudioVisual] IronCurtainSound=` once at the target. For visuals, additionally `SW.Animation=`.
- Tint: `[AudioVisual] IronCurtainTint=red,green,blue` in percent (0–200, default `100,100,100` = no tint), e.g. `IronCurtainTint=160,60,60` for red as in RA2. Applies to all Iron Curtain effects (including trigger action 136), to SHP and voxel objects, also with their own `Palette=`; the pulsing runs on top. During an ion storm both tints are combined. Not tinted: buildings with `TerrainPalette=yes` and building animations.
- AI: puts the Iron Curtain on the largest group of its own units/buildings (at least 2 objects in the area).
- Targeting (as in YR, applies to all Iron Curtain effects): enemies under the Iron Curtain are never picked as a target on their own (`TechnoClass::Evaluate_Object`), not even by units of human players. Computer controlled enemies that are already attacking an object give up as soon as it is protected and look for a new target. Explicit attack orders from a player still work.
- Independent of the existing AI Iron Curtain (`IronCurtains=`, `IronCurtainPriorityTarget=`) – its charge is not used up.

Test:
```ini
[SuperWeaponTypes]
12=IronCurtainSpecial

[IronCurtainSpecial]
Name=Iron Curtain
Type=IronCurtain
Action=IonCannon
ActionOutOfRange=NoMove
SW.Range=1.5
IronCurtain.Duration=675
SW.AffectsHouse=all
IronCurtain.KillInfantry=no
IsPowered=true
RechargeTime=1
SidebarImage=PulsIcon
ShowTimer=yes

[GAHPAD]
SuperWeapon2=IronCurtainSpecial
```

Checks:
1. On own tanks → they glow and pulse and take no damage until the time runs out. With `IronCurtainTint=` they are tinted as well – also voxel vehicles with a turret.
2. Large building at the edge of the area → protected as well.
3. `SW.AffectsHouse=owner` → enemy units in the area stay vulnerable.
4. `IronCurtain.KillInfantry=yes` → infantry in the area dies.
5. AI units attack a tank, then Iron Curtain on it → they stop and look for other targets; own units on guard do not fire at protected enemies.
6. Save/load while the effect is running (the timer is stored on the unit and saved).

### `Type=LightningStorm`

Weather storm from RA2: after `Lightning.Deferment=` frames a storm rises over the target for `Lightning.Duration=` frames. Every `Lightning.HitDelay=` frames a bolt strikes the target exactly, every `Lightning.ScatterDelay=` frames one strikes a random cell within `SW.Range=`. Each strike starts with a cloud; after `Lightning.StrikeDelay=` frames the bolt, explosion, sound and damage follow.

| Key | Default | Meaning |
|---|---|---|
| `SW.Range=` | 10 | Radius of the random strikes in cells (RA2 `LightningCellSpread=`). |
| `Lightning.Deferment=` | 0 | Frames until the storm starts (RA2: 250). |
| `Lightning.Duration=` | 180 | Duration of the storm in frames. |
| `Lightning.HitDelay=` | 10 | Frames between two strikes exactly on the target; 0 = none. |
| `Lightning.ScatterDelay=` | 5 | Frames between two random strikes; 0 = none. |
| `Lightning.Separation=` | 3 | Minimum distance in cells between a random strike and the clouds currently up. |
| `Lightning.Damage=` | 250 | Damage per strike. |
| `Lightning.Warhead=` | `[CombatDamage] IonCannonWarhead=` | Warhead per strike (area damage through the warhead's `CellSpread=`). |
| `Lightning.StrikeDelay=` | 20 | Frames from the cloud to the bolt. |
| `Lightning.CloudHeight=` | 0 | Height of the cloud animation above the ground in leptons. |
| `Lightning.Clouds=` | – | Cloud animations (list, one at random). |
| `Lightning.Bolts=` | – | Bolt animations (list, one at random). |
| `Lightning.Explosions=` | – | Explosion animations (list); empty = the warhead's explosion (`AnimList=`). |
| `Lightning.Sounds=` | – | Sounds per strike (list, one at random). |
| `Lightning.DrawBolt=` | no | `yes`: draw the bolt as a jagged laser line like the TS ion storm (no graphic file needed). In addition to or instead of `Lightning.Bolts=`. |
| `Lightning.BoltColor1=` | 240,240,255 | Inner color of the drawn bolt (R,G,B). |
| `Lightning.BoltColor2=` | 230,230,240 | Outer color. |
| `Lightning.BoltColor3=` | 0,0,0 | Color of the outer glow (0,0,0 = none). |
| `Lightning.BoltDuration=` | 10 | Frames the drawn bolt stays visible (it flickers). |
| `Lightning.BoltHeight=` | 20800 | Height in leptons above the ground the bolt reaches up to (TS: 200 height levels). |
| `Lightning.Darkness=` | 0 | Darkening of the storm area as a light value (like `LightIntensity=`, e.g. `0.4`); 0 = off. Done with a negative light source of the TS lighting. |
| `Lightning.DarknessFadeIn=` | 60 | Frames over which it gets dark after firing (runs during `Lightning.Deferment=`). |
| `Lightning.DarknessFadeOut=` | 60 | Frames over which it gets light again after the storm. |
| `Lightning.DarknessRange=` | 0 | Radius of the darkening in cells; 0 = `SW.Range=` + 2. |
| `Lightning.DarknessTint=` | 0,0,0 | Color shift in the darkened area (R,G,B like `LightRedTint=` etc., negative values take color away), e.g. `-0.1,-0.1,0.05` for a bluish storm. 0,0,0 = only darker. Fades in and out with the darkening. |
| `Lightning.CloudDelay=` | 0 | Extra clouds without a strike: every this many frames from firing until the storm ends; 0 = none. |
| `Lightning.CloudCount=` | 1 | This many extra clouds each time, at random cells within `SW.Range=` (max. 32). |

- Animations get the firing house as their owner (`AltPalette=yes` → house color).
- At most one storm runs per super weapon at a time; the target must be in the visible part of the map.
- Randomness comes from the synchronized game random number generator → identical on all clients in multiplayer. The drawn bolt (`Lightning.DrawBolt=`) is visual only and uses the non-synchronized random numbers.
- AI: aims at the enemy building with the most enemy objects within 4 cells.
- The storm continues if the Weather Control Device is destroyed.

Test:
```ini
[SuperWeaponTypes]
13=LightningStormSpecial

[LightningStormSpecial]
Name=Lightning Storm
Type=LightningStorm
Action=IonCannon
ActionOutOfRange=NoMove
SW.Range=6
Lightning.Deferment=0
Lightning.Duration=180
Lightning.HitDelay=10
Lightning.ScatterDelay=5
Lightning.Damage=150
Lightning.StrikeDelay=15
Lightning.CloudHeight=0
Lightning.DrawBolt=yes         ; bolts like the ion storm
Lightning.Darkness=0.4
Lightning.DarknessFadeIn=60
Lightning.DarknessFadeOut=60
Lightning.CloudDelay=10
Lightning.CloudCount=2
;Lightning.Bolts=              ; or, additionally, bolt graphics of your own
;Lightning.Clouds=
;Lightning.Explosions=
;Lightning.Sounds=
IsPowered=true
RechargeTime=1
SidebarImage=IonIcon
ShowTimer=yes

[GAHPAD]
SuperWeapon2=LightningStormSpecial
```

Checks:
1. On an enemy base → 12 seconds of strikes on the target and spread around it, damage to units and buildings.
2. `Lightning.Deferment=100` → the storm only starts after about 7 seconds.
3. Enter cloud/bolt graphics, adjust `Lightning.CloudHeight=` and `Lightning.StrikeDelay=` until the cloud sits above the strike and the bolt follows it.
4. Save/load in the middle of the storm → the storm continues.
5. `Lightning.DrawBolt=yes` without `Lightning.Bolts=` → jagged, flickering bolts like the ion storm; change `Lightning.BoltColor1/2=` → different color.
6. `Lightning.Darkness=0.4` → the area slowly gets dark when firing and slowly light again after the storm, without flashing bright first; save/load in the middle of the storm → the darkening is back afterwards.
7. `Lightning.CloudDelay=10`, `Lightning.CloudCount=2` → clearly more clouds over the area, already while it gets dark.

### `Type=GeneticMutator`

Turns the infantry in an area around the target into another infantry type (Genetic Mutator from Yuri's Revenge). The old infantry disappears without dying (no death animation, no kill credit), and the new infantry stands at the same spot with the same facing.

| Key | Default | Meaning |
|---|---|---|
| `SW.Range=` | 1.5 | Radius in cells (= 3×3 cells as in YR). |
| `Mutate.Into=` | – | Infantry type(s) that are created (required; if missing, nothing happens and a warning is written to the log). A list is possible, e.g. `MUTANT,MWMN,MUTANT3`: each infantry turns into one of them at random (synchronous random numbers, the same on all computers in multiplayer). Listing a type several times = higher chance. |
| `Mutate.KeepOwner=` | no | `no`: the new infantry belongs to the firing house (as in YR). `yes`: it keeps the victim's house. |
| `SW.AffectsHouse=` | all | Whose infantry: `all`, `owner`, `allies` (including the own house), `enemies`. |
| `Mutate.IgnoreCyborg=` | no | `yes`: cyborgs (`Cyborg=yes`) are not changed. |
| `Mutate.Ignore=` | – | List of infantry types that are not mutated. |
| `Mutate.Animation=` | – | Animation played on each mutated infantry (owner = new house). |
| `Mutate.Damage=` | 0 | Damage to everything except infantry in the area (vehicles, buildings); 0 = none (as YR with `MutateExplosion=no`). `SW.AffectsHouse=` applies too. |
| `Mutate.Warhead=` | `[CombatDamage] C4Warhead=` | Warhead for `Mutate.Damage=` (armor values `Verses=` apply). |

- Several soldiers in one cell are all mutated: all victims are taken off the map first, then the new infantry is placed. If infantry of another house stays in the cell (e.g. through `Mutate.Ignore=`), the new infantry is first placed for the victim's house and then handed over.
- Only infantry on the ground; infantry inside buildings or transports is not affected. Infantry that already is one of the `Mutate.Into=` types stays unchanged.
- Sound/effect at the target via `SW.Animation=` (as for the other types).
- AI: targets the largest group of enemy infantry it can mutate (at least 3 in the area).

Test (replace `MUTANT` with an existing infantry type if needed):
```ini
[SuperWeaponTypes]
14=GeneticMutatorSpecial

[GeneticMutatorSpecial]
Name=Genetic Mutator
Type=GeneticMutator
Action=IonCannon
ActionOutOfRange=NoMove
SW.Range=1.5
Mutate.Into=MUTANT
Mutate.KeepOwner=no
SW.AffectsHouse=all
Mutate.IgnoreCyborg=yes
;Mutate.Ignore=E1,E2
;Mutate.Animation=
Mutate.Damage=0               ; e.g. 100 to damage vehicles
;Mutate.Warhead=
IsPowered=true
RechargeTime=1
SidebarImage=IonIcon
ShowTimer=yes

[GAHPAD]
SuperWeapon2=GeneticMutatorSpecial
```

Check points:
1. Fire at a group of enemy infantry → it becomes `MUTANT` and belongs to you; units outside the 3×3 area stay as they are.
   With `Mutate.Into=MUTANT,MWMN` → mixed, each infantry turns into one of the two at random.
2. `Mutate.KeepOwner=yes` → the mutants stay with the enemy.
3. `Mutate.IgnoreCyborg=yes` → cyborgs in the area stay unchanged; `Mutate.Ignore=E1` → E1 stays.
4. `SW.AffectsHouse=enemies` → your own infantry in the area stays.
5. Save/load afterwards → the mutants are normal units and remain.
6. Several soldiers in one cell → all are mutated (log: `GeneticMutator: x of y infantry mutated.`).
7. `Mutate.Damage=100` → vehicles and buildings in the area take damage, infantry is only mutated.

### `Type=ForceShield`

Protects the own buildings in the area around the target from all damage for a short time (Force Shield from Yuri's Revenge). Afterwards the owner suffers a power outage for a while. Uses the Iron Curtain protection (no damage, pulsing, enemies do not pick protected objects as targets), but with its own tint.

| Key | Default | Meaning |
|---|---|---|
| `SW.Range=` | 4 | Radius in cells. Buildings count if one of their cells is in the area. |
| `ForceShield.Duration=` | 300 | Protection time in frames (YR `ForceShieldDuration=`). |
| `ForceShield.PowerOutage=` | 1000 | Power outage of the owner in frames, starts right away (YR `ForceShieldBlackoutDuration=`); 0 = none. |
| `ForceShield.Units=` | no | `yes`: protect units in the area too (YR: buildings only). |
| `ForceShield.Allies=` | no | `yes`: protect allied buildings too (and with `ForceShield.Units=yes` allied units). |
| `ForceShield.Animation=` | – | Animation on each protected object (YR `ForceShieldInvokeAnim=`). A single main animation at the target cell comes from the general `SW.Animation=` (with `SW.AnimationHeight=`, `SW.AnimationVisibility=`). |
| `ForceShield.Sound=` | – | Sound at the target. |

- Tint: `[AudioVisual] ForceShieldTint=red,green,blue` in percent (0–200) like `IronCurtainTint=`, e.g. `ForceShieldTint=60,60,170` for blue. Without it, `IronCurtainTint=` applies.
- Power outage: while it runs, all power plants of the house produce 0 power, including newly built ones. Afterwards the power is recalculated. Another Force Shield extends the outage but never shortens it. The outage continues if the super weapon building is destroyed.
- A longer running Iron Curtain is not cut short by the Force Shield.
- AI: protects the area with the most own buildings currently under attack (at least 2, or a single one at half health or less). It fires no further Force Shield during its power outage.

Test:
```ini
[SuperWeaponTypes]
15=ForceShieldSpecial

[ForceShieldSpecial]
Name=Force Shield
Type=ForceShield
Action=IonCannon
ActionOutOfRange=NoMove
SW.Range=4
ForceShield.Duration=300
ForceShield.PowerOutage=1000
ForceShield.Units=no
ForceShield.Allies=no
;ForceShield.Animation=
;ForceShield.Sound=
IsPowered=false
RechargeTime=1
SidebarImage=PulsIcon
ShowTimer=yes

[GAHPAD]
SuperWeapon2=ForceShieldSpecial

[AudioVisual]
ForceShieldTint=60,60,170
```

`IsPowered=false` so that the super weapon keeps charging despite the owner's own power outage.

Check points:
1. Fire at your own base → the buildings in the circle turn blue, pulse and take no damage for about 20 seconds; units in the area stay vulnerable.
2. At the same time the power goes out (power bar 0, radar and powered defenses off) and comes back after about 67 seconds.
3. Build a power plant during the outage → it only produces power after the outage.
4. `ForceShield.Units=yes` → units are protected too; `ForceShield.Allies=yes` → allied buildings too.
5. Save/load during protection and outage → both continue and end correctly.
6. Attack an AI opponent that has the super weapon → it protects the attacked buildings.

### `Type=PsychicDominator`

Takes over all units in the area around the target for good (Psychic Dominator from Yuri's Revenge). Optionally everything in the area takes damage first; whatever dies is not taken over. Captured units keep their health and veterancy.

| Key | Default | Meaning |
|---|---|---|
| `SW.Range=` | 3 | Radius in cells. Buildings count if one of their cells is in the area. |
| `SW.AffectsHouse=` | all | Whom damage and capture affect: `all`, `owner`, `allies`, `enemies`. Own objects are never "captured", but with `all` they take damage. |
| `Dominator.Delay=` | 0 | Frames from firing to the effect (time for `Dominator.FirstAnim=`). |
| `Dominator.FirstAnim=` | – | Animation above the target when fired. |
| `Dominator.FirstAnimHeight=` | 0 | Height of that animation in leptons above the ground. |
| `Dominator.SecondAnim=` | – | Animation at the target when the effect happens. |
| `Dominator.Ripple=` | yes | Ion Cannon ripple at the target when the effect happens – the ripple only, without the Ion Cannon blast and damage. As with the Ion Cannon, vehicles in the ripple wobble and units may briefly scatter. |
| `Dominator.Damage=` | 0 | Damage to everything in the area; 0 = none. |
| `Dominator.Warhead=` | `[CombatDamage] C4Warhead=` | Warhead for `Dominator.Damage=`. |
| `Dominator.Capture=` | yes | `no`: damage only, no capture. |
| `Dominator.CaptureBuildings=` | no | `yes`: capture buildings too (YR: only units and infantry). |

- New key on techno types: `ImmuneToPsionics=yes` – not captured by the Psychic Dominator (as in YR); it still takes damage.
- Flying aircraft are not affected.
- Captured objects change owner through `TechnoClass::Captured`, as with the trigger action "Change House".
- AI: targets the largest group of enemy objects it can capture (at least 3 in the area).

Test:
```ini
[SuperWeaponTypes]
16=PsychicDominatorSpecial

[PsychicDominatorSpecial]
Name=Psychic Dominator
Type=PsychicDominator
Action=IonCannon
ActionOutOfRange=NoMove
SW.Range=3
Dominator.Delay=30
;Dominator.FirstAnim=
;Dominator.FirstAnimHeight=0
;Dominator.SecondAnim=
Dominator.Ripple=yes
Dominator.Damage=50
Dominator.Capture=yes
Dominator.CaptureBuildings=no
IsPowered=true
RechargeTime=1
SidebarImage=IonIcon
ShowTimer=yes

[GAHPAD]
SuperWeapon2=PsychicDominatorSpecial
```

Check points:
1. Fire at a group of enemy units → after 2 seconds a ripple, all take damage and then belong to you (house color changes, they can be controlled).
2. Buildings in the area take damage but stay with the enemy; with `Dominator.CaptureBuildings=yes` they are captured too.
3. Put a unit type with `ImmuneToPsionics=yes` in the area → it stays with the enemy.
4. `Dominator.Capture=no` → damage only.
5. Save/load while `Dominator.Delay=` runs → the effect happens after loading.

### `Type=ChronoSphere`

Chronosphere from Red Alert 2 with two clicks of the same super weapon: the first click picks the area whose units are teleported; right afterwards the player is in targeting mode and picks the destination with the second click. Only this second click uses up the charge. If the player cancels after the first click (right click, another command, clicking the sidebar icon again), the picked area is forgotten, the charge stays and the Chronosphere can be used again at once. There is no second sidebar icon.

| Key | Default | Meaning |
|---|---|---|
| `SW.Range=` | 1.5 | Radius of the area in cells (= 3×3 cells as in RA2). The circle shows for both clicks. |
| `SW.AffectsHouse=` | all | whose units travel along: `all` (as in RA2, enemies too), `owner`, `allies`, `enemies`. |
| `Chrono.KillInfantry=` | yes | `yes`: infantry in the area dies (as in RA2). `no`: it travels along. |
| `Chrono.KillUnwarpable=` | yes | `yes`: units whose destination cell cannot carry them are moved there anyway, as in RA2: vehicles in water sink, everything else (infantry in water, ships on land, cliffs) is destroyed. `no`: they stay where they were. |
| `Chrono.PlacementAnim=` | – | runs at the picked area while the destination is chosen (RA2: `CHRONOAR`). Should loop (`LoopStart=`, `LoopEnd=`, `LoopCount=-1`); if it ends anyway, it restarts. Goes away when fired or cancelled. |
| `Chrono.BlastAnim=` | – | plays at the area when fired (RA2: `CHRONOFD`), the fade-out animation. |
| `Chrono.BlastDestAnim=` | – | plays at the destination when fired (RA2: `CHRONOTG`). |
| `Chrono.WarpOutAnim=` | – | per unit, where it disappears (RA2: `WARPOUT`). |
| `Chrono.WarpInAnim=` | – | per unit, where it arrives (RA2: `WARPIN`). |
| `Chrono.SinkAnim=` | last entry of `SplashList=` | splash where a vehicle arrives in water and sinks. |

- Travellers are vehicles (and with `Chrono.KillInfantry=no` infantry) on the ground; not buildings and not flying aircraft.
- Each unit lands at the same offset from the destination cell as it had from the source cell. If that cell is only occupied, the nearest free cell (up to 2 cells) is used. If a building stands there or the cell is off the map, the unit stays at its origin and dies with `Chrono.KillUnwarpable=yes`.
- As in RA2 the units are not limboed but lifted off the map, moved and put down again (`Mark`). `Unlimbo` would refuse cells the unit cannot enter. Afterwards the code checks the destination cell like RA2's `TeleportLocomotionClass::Check_Landing`.
- Sinking uses TS's own breaking-ice mechanic: the vehicle sinks and disappears. `[AudioVisual] SinkingSpeed=` sets how fast (a factor, default 1.0 = original, about 3 seconds; 0.5 = half as fast, so twice as long; 0.33 ≈ 9 seconds). The forward tilt (up to 45°, after about 1.7 seconds in the original) is slowed down by the same factor, so the rear does not hover above the water. It applies to all sinking vehicles, breaking ice included.
- Teleported units keep health, veterancy, cargo and facing, lose their target and go on guard.
- `SW.Animation=` plays at the clicked cell on each of the two clicks; for the RA2 look use the `Chrono.*Anim=` keys instead.
- The AI does not use the Chronosphere.
- Multiplayer: the picked area is game state. Only the player's computer notices the cancel; it sends it to everyone as an event (`EVENT_SPECIAL_PLACE` without a cell).

Test (animations from RA2/YR if available – otherwise comment the lines out):
```ini
[SuperWeaponTypes]
17=ChronoSphereSpecial

[ChronoSphereSpecial]
Name=Chronosphere
Type=ChronoSphere
Action=IonCannon
ActionOutOfRange=NoMove
SW.Range=1.5
SW.AffectsHouse=all
Chrono.KillInfantry=yes
Chrono.KillUnwarpable=yes
Chrono.PlacementAnim=CHRONOAR
Chrono.BlastAnim=CHRONOFD
Chrono.BlastDestAnim=CHRONOTG
Chrono.WarpOutAnim=WARPOUT
Chrono.WarpInAnim=WARPIN
;Chrono.SinkAnim=
IsPowered=true
RechargeTime=1
SidebarImage=PulsIcon
ShowTimer=yes

[GAHPAD]
SuperWeapon2=ChronoSphereSpecial
```

`art.ini` for the placement animation (as in YR):
```ini
[CHRONOAR]
Rate=300
LoopStart=11
LoopEnd=17
LoopCount=-1
StartSound=ChronosphereSelect
```

Check points:
1. First click on your own tanks → `Chrono.PlacementAnim=` runs there, the Chronosphere does **not** recharge, targeting mode is active. Click the destination → the placement animation goes, `Chrono.BlastAnim=`/`Chrono.BlastDestAnim=` play, the tanks appear at the destination in the same formation, the Chronosphere recharges.
2. Right click after the first click → the placement animation disappears, the Chronosphere is still ready and can be used again at once.
3. Teleport tanks onto water → they appear on the water (splash) and sink. With `Chrono.KillUnwarpable=no` they stay put.
4. Teleport ships onto land → they appear there and explode.
5. Take enemy tanks along (`SW.AffectsHouse=all`), e.g. into your own defenses.
6. Destination overlaps the source area (short jump) → all units arrive.
7. Destroy/sell the Chronosphere building while the destination is chosen → the placement animation disappears, targeting mode ends.
8. Save/load between the two clicks → after loading the targeting mode is gone, the area is dropped and the Chronosphere is still ready.

### `Type=VeinBloom`

Grows a field of Tiberian Sun veins around the target, ring by ring from the centre to `SW.Range=`. The field stays for `Veins.Duration=` frames and then withers from the outside in. There is no veinhole monster: the veins attack with the game's own vein logic (animation `[General] VeinAttack=`, damage every second frame to everything standing in a solid vein cell).

| Key | Default | Meaning |
|---|---|---|
| `SW.Range=` | 3 | Radius of the field in cells. |
| `Veins.GrowDelay=` | 3 | Frames per ring while growing; 0 = the whole field at once. |
| `Veins.Duration=` | 900 | Frames the finished field stays (900 = about 1 minute at normal game speed). |
| `Veins.ShrinkDelay=` | 3 | Frames per ring while withering from the outside in; 0 = all at once. |
| `Veins.OnBuildings=` | no | `yes`: veins also grow under buildings and attack them. `no`: cells with buildings stay clear. |
| `Veins.Damage=` | -1 | Damage per hit in this field; -1 = `[General] VeinDamage=`. |
| `Veins.Warhead=` | `[CombatDamage] VeinholeWarhead=` | Warhead of the hits in this field. |
| `SW.AffectsHouse=` | all | who the field attacks: `all`, `owner`, `allies` (including the owner), `enemies`. Spared units show the attack animation but take no damage. |
| `Veins.ImpactAnim=` | – | plays at the centre when the field starts, e.g. an eruption. With a missile only on impact. |
| `Veins.CoreAnim=` | – | vein core at the centre while the field exists. Should loop (`LoopStart=`, `LoopEnd=`, `LoopCount=-1`); if it ends anyway, it restarts. |
| `Veins.CoreEndAnim=` | – | plays at the centre when the field is completely gone (the core dies). |
| `WeaponType=` | – | Original super weapon key. Set → the field comes by missile from the launcher: the owner's building that grants the super weapon (`SuperWeapon=`/`SuperWeapon2=`). Projectile, warhead and impact damage come from the weapon. Without a launcher the field starts at the target directly. |
| `Veins.LaunchAnim=` | – | plays at the launcher when firing (smoke, hatch). |
| `Veins.LaunchDelay=` | 0 | Frames between `Veins.LaunchAnim=` and the missile launch. |
| `Veins.LaunchAngle=` | 70 | Launch angle of the missile in degrees (20–85). Steeper = higher arc and longer flight. |
| `Veins.Monster=` | no | `yes`: when the field starts, a veinhole monster erupts at the centre if the game allows one there (see below). Otherwise only the normal field grows. |
| `Veins.MonsterDuration=` | 0 | frames from the eruption after which the monster dies, whatever the ring field is doing. Its veins then wither as with a destroyed monster. 0 = it stays until destroyed; it then also keeps alive the field it feeds with its veins. |
| `Veins.Field=` | yes | `no`: if the monster appeared, no ring field of its own grows, only the monster's veins. If no monster could appear, the field grows anyway. |
| `Veins.MonsterPrepare=` | no | `yes`: the ground is adapted for the monster. Tiberium, veins and weeds on the 3×3 area are removed, and road/pavement and rough ground are accepted. Slopes and uneven ground are levelled with the game's crater deformation (ramps to the surroundings). On the lowest level the area is raised, so the pit gets a rim. Not possible on water, rock, beach, ice, rails, tunnels or cliffs, or with buildings, bridges or overlays right next to it. If it fails, removed overlays come back; ground that was already levelled stays levelled. |
| `Veins.MonsterBuildings=` | yes | `yes`: buildings on the 3×3 area hit by `SW.AffectsHouse=` are destroyed by the eruption like units (entirely, even if only part of them stands on the area). A spared building keeps the monster away. `no`: any building keeps the monster away. With `Veins.MonsterPrepare=yes` the rest of the area is brought to the building's height: the game's deformation does not touch cells with a building, and the building still stands while the ground is levelled. If the area cannot be levelled that way (e.g. a building on the lowest level, where the area must be raised), the buildings are destroyed at once and the monster waits: as soon as they have left the area, it is levelled again and the monster erupts (at most 450 frames of waiting). Meanwhile the normal field grows, even with `Veins.Field=no`; `Veins.MonsterDuration=` only counts from the eruption. |

- **Origin:** Without `WeaponType=` the ground breaks open at the target (`Veins.ImpactAnim=`) and the veins grow out of the core (`Veins.CoreAnim=`). With `WeaponType=` the missile flies a computed ballistic arc from the launcher exactly onto the target (launch angle `Veins.LaunchAngle=`). The projectile must be ballistic: `ROT=0` (or not set) and `Arcing=yes`. A projectile with `ROT=` (e.g. `ChemMissile`) steers on its own, disappears after a short time and does not land reliably. Without `Arcing=yes` the missile only rises straight up and falls back onto the launcher. In both cases the log shows a warning. The field starts where the missile explodes. If the launcher is destroyed during `Veins.LaunchDelay=` or the missile is lost, no field starts; the charge is used up.
- `SW.Animation=` plays at the target as soon as the super weapon is fired, as with all types; with a missile better leave it empty and use `Veins.ImpactAnim=`.
- `Veins.Damage=`, `Veins.Warhead=` and `SW.AffectsHouse=` apply only to veins of this field. Veins of the map and of the veinhole monster keep `VeinDamage=` and `VeinholeWarhead=`.
- The game decides where veins may grow, as for the veinhole monster: not on water, rock, ice or beach, not next to such terrain, not on or next to other overlays (Tiberium, walls, bridges) and not on steep slopes. The field is therefore often ragged. Gentle slopes get slope veins without damage.
- Cells that already had solid veins (map, veinhole monster, another field) do not belong to the field and stay when it withers.
- Veins are terrain `Weeds` (`[Weeds]` in rules.ini): slower to cross, impassable for ships, not buildable.
- A weed eater can harvest the field; harvested cells are skipped when it withers.
- If the super weapon recharges faster than a field stays, several fields run at the same time.
- Kills by the veins are credited to no one (as with normal veins).
- Sound/effect at the target through `SW.Animation=` (as with the other types).
- AI: like the Multi Missile and Chemical Missile, it targets the enemy building with the highest threat (cloaked buildings rated at random).
- **Sound:** the weapon's `Report=` plays at the launcher when the missile starts. All other sounds belong to the animations: `Report=` in art.ini, `StartSound=`/`ExpireSound=` in rules.ini.
- **Veinhole monster (`Veins.Monster=yes`):** the monster is created as when a map is loaded, with the game's own check (`VeinholeMonsterClass::Can_Monster_Go_Here`). It needs a 3×3 area around the impact cell that
  - consists entirely of `Clear` terrain: **no pavement/road, no water, no beach, no rock, no Tiberium, no veins, no rough ground** (with `Veins.MonsterPrepare=yes` also road, rough ground, Tiberium, veins and weeds),
  - is flat (no ramps, all cells at the same height) and is **not on the lowest height level** (with `Veins.MonsterPrepare=yes` both are made so if the ground allows it),
  - is at least 3 cells away from any other monster,
  - lies entirely on the map together with its 5×5 surroundings,
  - contains no trees, walls or other overlays (buildings: see `Veins.MonsterBuildings=`) (with `Veins.MonsterPrepare=yes` Tiberium, veins and weeds may lie there).

  Vehicles, infantry and (with `Veins.MonsterBuildings=yes`) buildings hit by `SW.AffectsHouse=` in the 3×3 are destroyed by the eruption, with full damage regardless of armour. If something spared stands there, no monster appears. If any condition fails, the ground is left unchanged: only the normal field grows (even with `Veins.Field=no`), and the log shows `VeinBloom: ... no veinhole monster can go to X,Y (height H): <reason>`.
- When the monster appears, the game sinks the 3×3 area by one height level into a pit, as the original does outside the scenario start. It stays that way after the monster dies. Growth and withering of the monster use the global `VeinholeGrowthRate=`, `VeinholeShrinkRate=` and `MaxVeinholeGrowth=`, its strength `[VEINTREE] Strength=`. The monster belongs to no house; its veins and gas clouds hit everyone. The monster's veins are not part of the field; `Veins.Damage=`/`Veins.Warhead=`/`SW.AffectsHouse=` do not apply to them.
- With a monster, `Veins.CoreAnim=` stays until both the field and the monster are gone; if the monster is destroyed earlier, the core ends then.

Test:
```ini
[SuperWeaponTypes]
18=VeinBloomSpecial

[VeinBloomSpecial]
Name=Vein Bloom
Type=VeinBloom
Action=IonCannon
ActionOutOfRange=NoMove
SW.Range=3
Veins.GrowDelay=3
Veins.Duration=900
Veins.ShrinkDelay=3
Veins.OnBuildings=no
Veins.Damage=-1                ; e.g. 10 for more damage than normal veins
;Veins.Warhead=
SW.AffectsHouse=enemies
;Veins.ImpactAnim=            ; e.g. an eruption
;Veins.CoreAnim=              ; looping vein core
;Veins.CoreEndAnim=
;Veins.Monster=yes            ; veinhole monster in the centre (if the ground allows it)
;Veins.MonsterDuration=900    ; 0 = stays until destroyed
;Veins.Field=no               ; only the monster, no ring field
;Veins.MonsterPrepare=yes    ; clear Tiberium/pavement/rough ground for the monster
;Veins.MonsterBuildings=no   ; buildings keep the monster away instead of being destroyed
WeaponType=VeinLauncher       ; leave out = no missile, the field starts at the target
;Veins.LaunchAnim=
Veins.LaunchDelay=15
IsPowered=true
RechargeTime=1
SidebarImage=IonIcon
ShowTimer=yes

[GAHPAD]
SuperWeapon2=VeinBloomSpecial ; the launcher (GAHPAD in this test)

[Weapons]
; ... existing entries, append VeinLauncher

[VeinLauncher]
Damage=20
ROF=1
Range=30
Projectile=VeinMissile
Speed=30
Warhead=HE
Report=ICBM1

[VeinMissile]
Arcing=yes
High=yes
Image=MISLCHEM       ; or your own pod graphic
```

Checkpoints:
1. On open ground → the veins visibly grow ring by ring, stay for about a minute and then wither from the outside in; in the end the thin edge pieces are gone too.
2. On enemy vehicles and infantry → they are attacked at once; so is anyone driving into the field.
3. `SW.AffectsHouse=enemies` → own units in the field take no damage.
4. `Veins.Damage=10` → units in the field die faster than on normal map veins; normal veins do the same damage as before.
5. Next to a base → cells with buildings stay clear. With `Veins.OnBuildings=yes` veins grow under the buildings and damage them.
6. Field over existing map veins → after withering the map veins are still there.
7. Near water, cliffs or Tiberium → gaps remain there.
8. Save/load while the field grows or stays → it carries on normally afterwards and disappears.
9. `Veins.GrowDelay=0`, `Veins.ShrinkDelay=0` → the field appears and disappears all at once.
10. With `WeaponType=VeinLauncher` → `Veins.LaunchAnim=` at the launcher, after `Veins.LaunchDelay=` the missile visibly flies in an arc to the target and explodes there; only then do the veins grow. `Veins.LaunchAngle=85` → almost vertical launch, high arc.
11. Destroy the launcher before the missile starts → no field.
12. Save/load while the missile flies → after loading the field starts on impact.
13. `Veins.CoreAnim=`/`Veins.CoreEndAnim=` → the core runs until the field is gone, then the end animation plays.
14. `Report=` of the VeinLauncher weapon → the sound is heard at the launcher when the missile starts.
15. `Veins.Monster=yes` on flat, free ground (not the lowest level) → the area sinks into a pit, the monster appears, grows and attacks. Enemy units on the 3×3 area are destroyed.
16. `Veins.Monster=yes` on pavement, water, a slope, the lowest level or next to another monster → no monster, no pit, only the normal field; note in the log.
16a. `Veins.MonsterPrepare=yes` on pavement, into a Tiberium field, on a slope or on the lowest level → the Tiberium disappears, the area is levelled (or raised), the pit forms, the monster appears. If it fails, the log gives the reason.
17. `Veins.MonsterDuration=900` → about a minute after the eruption the monster dies (log: `veinhole monster at X,Y killed`), its veins wither and the ring field shrinks to the end. With `Veins.Field=no` only the monster grows.
18. Destroy the monster earlier → its veins wither, the core ends.
19. Save/load with a living monster → it keeps growing and dies at the planned time.
20. `[AudioVisual] VeinholeDeathAnim=` set → a killed monster (map monsters too) plays the animation where it disappears.

#### Veinhole monster death animation

Applies to every veinhole monster, including those placed on the map. In `rules.ini`:

```ini
[AudioVisual]
VeinholeDeathAnim=VHDIE   ; none (default) = vanishes without an animation as in the original

[Animations]
; ... existing entries, append VHDIE

[VHDIE]                   ; in art.ini
Theater=yes               ; like VEINHOLE: one graphic per theater (VHDIE.TEM, VHDIE.SNO, ...)
AltPalette=yes            ; unit palette, which the monster is drawn with as well
YDrawOffset=-49           ; the monster is drawn 49 pixels above its cell
Layer=ground
Rate=60
```

The animation starts at the moment the game takes the monster off the map (after its own dying frames), on its cell at ground height. At the same time the game places the veins around the pit; the animation is drawn on top.


### `Type=EggDrop`

Drops infantry in pods ("eggs") around the target, like the drop pods of Tiberian Sun but with its own units, egg graphic and effects per super weapon. The egg is the projectile of the super weapon's weapon: it appears high above its cell, falls at an angle from the top of the screen and bursts on impact; the infantry stands there afterwards. The original drop pod (`Type=DropPod`) is unchanged.

| Key | Default | Meaning |
|---|---|---|
| `Pod.Types=` | – | possible infantry, comma separated. Each egg picks an entry at random; a type listed several times is picked that much more often. Infantry only; other types are skipped with a warning. |
| `Pod.Minimum=` | 3 | smallest number of eggs per strike. |
| `Pod.Maximum=` | 5 | largest number of eggs per strike; the number is picked at random in between for each strike. |
| `SW.Range=` | 2 | radius in cells the eggs land in. The first egg lands exactly on the target, the others on random cells in the radius, different ones where possible. |
| `WeaponType=` | – | required. The weapon's `Projectile=` is the egg (graphic via `Image=`), `Speed=` sets the falling speed, `Damage=` and `Warhead=` the impact damage in the landing cell (`Damage=0` = no damage). `Report=` plays where an egg appears in the sky. |
| `SW.AffectsHouse=` | all | who the impact damage hits: `all`, `owner`, `allies` (including the owner), `enemies`. |
| `Pod.Height=` | 2000 | start height above the ground in leptons (256 = one cell width). |
| `Pod.Angle=` | 60 | falling angle in degrees (20–90); 90 = straight down. If the slanted start lies off the map, the egg falls straight down. |
| `Pod.Delay=` | 5 | frames between two eggs; 0 = all at once. |
| `Pod.AtmosphereEntry=` | `[AudioVisual] AtmosphereEntry=` | plays where an egg appears in the sky (atmosphere entry). Not set = the animation of the drop pods; `none` = none. |
| `Pod.ImpactAnim=` | – | plays on impact (the egg bursts). |
| `Pod.MarkAnim=` | – | stays at the landing point, e.g. shell remains. |
| `Pod.Veterancy=` | elite | rank of the infantry: `rookie`, `veteran`, `elite`. |

- The projectile must be ballistic: `Arcing=yes` and no `ROT=`; otherwise the log shows a warning and the egg does not land properly.
- The projectile itself does no damage, but the weapon's warhead still shows its explosion animation (`AnimList=`). To see only `Pod.ImpactAnim=`, use a warhead without `AnimList=`.
- If the landing cell is occupied or impassable, the infantry gets out in the nearest free cell. If there is none, the egg is lost (as with the drop pod).
- The player's infantry waits for orders after landing; the AI's infantry goes hunting (`Hunt`).
- AI: drops onto a free cell near the centre of the enemy base.

Test:
```ini
[SuperWeaponTypes]
19=EggDropSpecial

[EggDropSpecial]
Name=Egg Drop
Type=EggDrop
Action=DropPod
SW.Range=2
WeaponType=EggDropper
Pod.Types=E1,E1,E2,MEDIC       ; E1 twice = picked twice as often
Pod.Minimum=3
Pod.Maximum=5
Pod.Height=2000
Pod.Angle=60
Pod.Delay=5
;Pod.AtmosphereEntry=         ; default: [AudioVisual] AtmosphereEntry=, none = none
;Pod.ImpactAnim=              ; the egg bursts
;Pod.MarkAnim=                ; shell remains, e.g. DROPPOD
Pod.Veterancy=elite
SW.AffectsHouse=enemies
IsPowered=true
RechargeTime=1
SidebarImage=PODSICON
ShowTimer=yes

[GAHPAD]
SuperWeapon2=EggDropSpecial   ; GAHPAD for the test

[Weapons]
; ... existing entries, append EggDropper

[EggDropper]
Damage=50
ROF=1
Range=30
Projectile=EggPod
Speed=75
Warhead=HE

[EggPod]
Arcing=yes
High=yes
Image=MISLCHEM       ; egg graphic (SHP or voxel)
```

Checkpoints:
1. Target open ground → 3 to 5 eggs fall one after another at an angle from above, burst on impact, and an (elite) infantryman stands on each landing cell.
2. `Pod.Types=` with different entries → over several strikes all types appear, double entries more often.
3. Target into enemy infantry with `SW.AffectsHouse=enemies` → enemies in the landing cell take damage, own units do not.
4. Target a building or water → the infantry gets out in the nearest free cell.
5. `Pod.Angle=90` → the eggs fall straight down. `Pod.Delay=0` → all at once.
6. Save/load while eggs fall → after loading they land and the infantry appears.
7. The normal drop pod (`Type=DropPod`) works as before.
8. Without `Pod.AtmosphereEntry=` → the drop pods' entry animation plays where each egg starts. With an own animation → that one; with `none` → none.

### `Type=FiendSwarm`

Tiberium creatures dig themselves out of the ground around the target. First the ground quakes (the screen shakes, optionally with a sound), then the DIG animation plays at each exit cell in turn and the creatures come out. Each creature attacks the nearest enemy at once and keeps hunting afterwards (`Hunt`), for the human player too.

| Key | Default | Meaning |
|---|---|---|
| `Fiend.Types=` | – | Required. Possible creatures, comma separated, e.g. `DOGGIE,VISC_SML,VISC_LRG`. Each creature picks an entry at random; a type listed several times is picked that much more often. Infantry and vehicles; other types are skipped with a warning. |
| `Fiend.Minimum=` | 4 | smallest number of creatures per strike. |
| `Fiend.Maximum=` | 6 | largest number of creatures per strike; the number is picked at random in between for each strike. |
| `SW.Range=` | 3 | radius in cells the creatures come out in. Each gets a random free cell in the radius (no building, no unit, passable) with diggable ground. |
| `Fiend.QuakeDuration=` | 45 | length of the quake in frames (15 ≈ 1 second); 0 = no quake, the creatures dig at once. |
| `Fiend.QuakeStrength=` | 4 | strength of the quake in pixels (0–20); 0 = the screen does not shake, the wait remains. |
| `Fiend.QuakeSound=` | – | sound (from `sound.ini`) at the target when the quake starts. |
| `Fiend.DigAnim=` | `DIG` | animation at the exit cell; `none` = none. |
| `Fiend.Delay=` | 8 | frames between two creatures; 0 = all at once. |
| `Fiend.EmergeDelay=` | 20 | frames from the start of the dig animation until the creature appears. Match it to the length of the animation. |
| `Fiend.MaxRange=` | 15 | if `SW.Range=` holds fewer diggable cells than creatures, the radius grows up to this value (0–64) until enough cells are found. If even that is not enough, fewer creatures come; if there are none at all, the super weapon does not fire. |

- The creatures belong to the house that fires the super weapon.
- Diggable ground: soil (`Clear`), Tiberium, beach, rough ground (`Rough`) and weeds (`Weeds`). Not diggable: pavement and roads (`Land=Road`), rock, walls, water, ice, rails and tunnels. Creatures never come out there.
- If the exit cell is taken when the creature appears, it comes out in the nearest free cell with diggable ground (up to 3 cells). If there is none, it stays away.
- The quake shakes every player's screen, even when the target is not in view (as with the ion cannon).
- AI: sends the creatures to a free cell near the centre of the enemy base.

Test:
```ini
[SuperWeaponTypes]
20=FiendSwarmSpecial

[FiendSwarmSpecial]
Name=Fiend Swarm
Type=FiendSwarm
Action=DropPod
SW.Range=3
Fiend.Types=DOGGIE,DOGGIE,VISC_SML     ; DOGGIE twice = twice as often
Fiend.Minimum=4
Fiend.Maximum=6
Fiend.QuakeDuration=45
Fiend.QuakeStrength=4
;Fiend.QuakeSound=              ; e.g. a rumble from sound.ini
;Fiend.DigAnim=DIG
Fiend.Delay=8
Fiend.EmergeDelay=20
IsPowered=true
RechargeTime=1
SidebarImage=PODSICON
ShowTimer=yes

[GAHPAD]
SuperWeapon2=FiendSwarmSpecial ; GAHPAD for the test
```

Test points:
1. Target next to enemy units → the screen shakes for about 3 seconds, then the DIG animation plays at 4 to 6 cells in turn, the creatures appear and attack the nearest enemy.
2. `Fiend.Types=` with infantry and vehicles → both kinds appear, entries listed twice more often.
3. Target in a base or at the water → creatures come out only on free, passable cells with diggable ground.
4. `Fiend.QuakeDuration=0` → no quake, dig animations at once. `Fiend.Delay=0` → all at once.
5. Save/load during the quake or digging → after loading the creatures come out.
6. Trigger action 152 on a waypoint → the same sequence for the trigger's house.
7. Target in the middle of a large pavement area → no creature on the pavement; the radius grows and they come out at the nearest soil.

### Trigger actions for the remaining super weapons (142–153)

For missions: every new super weapon without its own action (140/141) has an action "… at Waypoint". It fires the super weapon for the **trigger's house** at the waypoint, with the same values and the same sequence (including `SW.Animation=`). The house neither needs to own the super weapon nor to have it charged; its charge stays as it is.

| ID | Action | Super weapon |
|---|---|---|
| 142 | Psychic Reveal at Waypoint | `Type=PsychicReveal` |
| 143 | Spy Plane at Waypoint | `Type=SpyPlane` |
| 144 | Iron Curtain at Waypoint | `Type=IronCurtain` |
| 145 | Lightning Storm at Waypoint | `Type=LightningStorm` |
| 146 | Genetic Mutator at Waypoint | `Type=GeneticMutator` |
| 147 | Force Shield at Waypoint | `Type=ForceShield` |
| 148 | Psychic Dominator at Waypoint | `Type=PsychicDominator` |
| 149 | ChronoSphere at Waypoint | `Type=ChronoSphere` |
| 150 | Vein Bloom at Waypoint | `Type=VeinBloom` |
| 151 | Egg Drop at Waypoint | `Type=EggDrop` |
| 152 | Fiend Swarm at Waypoint | `Type=FiendSwarm` |
| 153 | Chrono Team at Waypoint | `Type=ChronoSphere` (animations only) |

- No super weapon is picked: the values always come from the first super weapon with the matching `Type=` in `[SuperWeaponTypes]`. If there is none, nothing happens (warning in the debug log).
- PARAM6: target waypoint.
- ChronoSphere (149) only: PARAM1 = **number** of the destination waypoint (A = 0, B = 1, …). The units around PARAM6 are teleported there at once, without the two targeting steps. Both waypoints must be on the visible part of the map.
- Super weapons with a running effect (Lightning Storm, Psychic Dominator) do not fire a second time while the first one runs. Vein Bloom launches the missile if the house owns the launcher, otherwise the field grows right at the target.
- Chrono Team (153): like "Paradrop Team" (140), but by ChronoSphere. PARAM1 = TeamType. The task force's infantry and vehicles appear one per cell as close to the waypoint as possible (up to 8 cells), each with `Chrono.WarpInAnim=`; `Chrono.BlastDestAnim=` and `SW.Animation=` play at the waypoint. The units form the team and follow its script (the team's veteran level applies). Aircraft and buildings in the task force are skipped. Without a ChronoSphere super weapon the team still arrives, only without animations.
- Action "Apply Iron Curtain" (136) remains: it affects the trigger's objects, 144 the area at the waypoint.

```ini
[Actions]
; trigger ID = count, action, kind, PARAM1, 0, 0, 0, 0, waypoint
01000012=1,145,0,0,0,0,0,0,C          ; Lightning Storm at waypoint C
01000013=1,149,0,4,0,0,0,0,D          ; ChronoSphere: units at D to waypoint E (4)
01000014=1,153,1,01000005,0,0,0,0,F   ; team 01000005 (ID from [TeamTypes]) by ChronoSphere at waypoint F
```

Test points:
1. Each action 142–152 on a waypoint → the same effect as firing the super weapon, for the trigger's house, even without the matching building.
2. In WAE, 142–152 no longer have a super weapon field; 149 only asks for the destination waypoint.
3. 149 → units at waypoint PARAM6 appear at the destination waypoint.
4. Player super weapon charged, trigger fires → the player's charge is kept.
5. 153 with a team of infantry and vehicles → all appear with the chrono animation around the waypoint and run the team script.

## How It Works

| Place | Address | Behavior |
|---|---|---|
| `SuperWeaponTypeClassExtension::Read_INI` | – | reads `Type=`. A new name → `NewType` = index, the original `Type` is set to `SUPER_NONE`. This way all original checks (`== SUPER_FIRESTORM`, `== SUPER_CHEM_MISSILE`, the AI `switch`, …) fall through without effect. |
| `SuperClass::Place` | hook `0x0060BF80` (before the `switch` on `Class->Type`) | original type → continue in the original. New type → `Can_Fire_At` (for the owner) and `Activate`, reset the targeting mode, `IsRecalcNeeded`, return through the epilogue `0x0060C6D5`. |
| `SuperWeaponTypeClass::What_Action` | existing replacement `0x0060D6C0` | new type → `Can_Fire_At` (for `PlayerPtr`) decides between `Action` and `ActionOutOfRange`. |
| `HouseClass::AI_Super_Weapons` | hook `0x004C9EF8` (before the `switch`) | new type → `AI_Choose_Target`; on `true`, `Discharged` is called with the target. Default: the AI does not fire the type. |
| `HouseClass::Super_Weapon_Handler` | hook `0x004BD2E7` (after the prologue, EDI = house) | runs every frame for every house: calls `Update()` for each of the house's super weapons with an active effect (`SuperClassExtension::IsEffectActive`), regardless of whether the super weapon is still present. |
| `UnitClass::AI` | hooks `0x0064E23D`, `0x0064E299` (sinking step) | remember the position before the sinking step and scale its movement with `SinkingSpeed=`; the remainder per axis stays in `UnitClassExtension::SinkRemainder` for the next frame. |
| `TechnoClass` rocking AI (`0x00638790`) | hook `0x006387EB` | tilts sinking objects forwards by 0.03 rad × `SinkingSpeed=` per frame instead of 0.03 rad (up to 45°). |
| `BulletClass::Bullet_Explodes` | hook `0x004463EA` (in the prologue, ESI = projectile) | missile of a VeinBloom field explodes → the field starts at the impact (`VeinBloomSuperWeaponType::Bullet_Exploded`). Egg of an EggDrop lands → effects, damage and infantry at the landing cell (`EggDropSuperWeaponType::Bullet_Exploded`). |
| `AnimClass::AI` | existing replacement `0x00414E80` | vein attack animation in a cell of a VeinBloom field → `VeinBloomSuperWeaponType::Vein_Attack_AI` with the field's `Veins.Damage=`, `Veins.Warhead=` and `SW.AffectsHouse=`; otherwise the original `AnimClass::Vein_Attack_AI` (`0x004166C0`). The field itself uses the game's `CellClass::Place_Veins` (`0x0045B760`) and `CellClass::Redraw_Veins` (`0x0045B200`). |
| Veinhole monster (`Veins.Monster=yes`) | calls `0x00661C10` (`Can_Monster_Go_Here`, fastcall), `0x00660C00` (constructor, 0xA4 bytes from the game's `operator new`), `0x006626F0` (`Build_Growth_Queue`), `0x005F9C60` (`Deform_Cell`, fastcall, for `Veins.MonsterPrepare=`) | created as when a map is loaded: check, constructor (pit, monster list, unlimbo), overlays `VEINHOLE`/border, vein ring in the 5×5, then `Recalc_Attributes`, `Init_Drawer`, zones, radar and growth queue. Death via `Take_Damage` with `[CombatDamage] C4Warhead=`, then the game's normal withering. |
| Death animation (`VeinholeDeathAnim=`) | call of `Destroy_Monster` `0x00662DE0` in `VeinholeMonsterClass::AI` at `0x006617E0` redirected | creates the animation on the monster's cell, then the original. |
| `SuperClass::Discharged` | hook `0x0060BAC3` (after the call to `Place`) | if the click was only a targeting step (`SuperClassExtension::IsChronoKeepCharge`, e.g. the ChronoSphere's first click or its cancel), it jumps to the epilogue `0x0060BAFA`: `IsReady` stays, no recharge. |
| Super weapon aircraft (`SuperWeaponAircraft`) | in hook `0x004BD2E7` | `Launch` creates the aircraft at the map edge, optionally loads cargo (paradrop) and spreads it over the aircraft; from the target on, one passenger jumps every `ParaDrop.Delay` frames (aircraft type, default 5), alternating left/right of the flight path (`ObjectClass::Paradrop`). `Launch` (loaners, state in `AircraftClassExtension`: super weapon, stage, target, exit cell). `Update` steers them every frame: keep the course, call `NewSuperWeaponType::Aircraft_Arrived` at the target, then fly to the exit cell and `Delete_Me` there. Basis for Spy Plane, Paradrop and Parabombs. |
| `BulletClass::AI` | hook `0x00444707` (after `ObjectClass::AI`) | projectile on a parachute (`IsFalling`, e.g. a parabomb) → skip the rest of the bullet logic so it only sinks on the parachute instead of falling with its own ballistics. After landing, a `Dropping=yes` projectile explodes. |
| `UnitClass::Unit_Blit_Voxel` | hook `0x00651F5E` | vehicles made of several voxels (turret/barrel) are drawn through an intermediate image with the raw cell brightness; the brightness now goes through `TechnoClass::Apparent_Brightness` (Iron Curtain darkening, flashing). |
| `HouseClass::Recalc_Power` / `Adjust_Power` | hooks `0x004C94FC`, `0x004C373E` | Force Shield power outage (`HouseClassExtension::PowerBlackoutTimer`): while it runs the power output stays 0, also for new power plants. Start and end set `RecalcPower`. |
| Iron Curtain tint | existing palette hooks `0x00634F40`, `0x00635D4E`, `0x00636037`, `0x00652108` | object with a running Iron Curtain and `IronCurtainTint=` ≠ 100,100,100 → tinted color converter (`CustomPalette::Iron_Curtain_Converter`, built once per color scheme or custom palette). |
| `SuperWeaponTypeClass::From_Action` | replacement `0x0060D5F0` | applies to **all** super weapons: first returns the super weapon the player is currently targeting with, if its `Action=` matches. The original always returns the first super weapon with that `Action=`, so two super weapons with the same cursor triggered each other. |

Sidebar, network event (`EVENT_SPECIAL_PLACE` → `Place_Special_Blast` → `Discharged` → `Place`), charging, power and granting through buildings are generic and need no change.

## Adding a New Type (Code)

1. Derive a class from `NewSuperWeaponType` (`src/new/supertype/newsupertype.h`):
   - `Type_Name()` – the `Type=` name (must not match an original name, otherwise a fatal assert).
   - `Activate(super, cell, player)` – the effect.
   - optionally `Can_Fire_At(...)` – target check; optionally `AI_Choose_Target(...)` – AI target.
   - optionally `Update(super)` – timed effect: in `Activate`, set `IsEffectActive` and the state in `SuperClassExtension` (`EffectCell`, `EffectStep`, `EffectSteps`, `EffectNextFrame`); `Update` is then called every frame and clears `IsEffectActive` when the effect has finished.
2. Register it in `NewSuperWeaponType::Registry()` (`newsupertype.cpp`) **at the end** (index 0 = `PsychicReveal`). The order is part of save games and must not change.
3. Options per super weapon section belong in `SuperWeaponTypeClassExtension`, not in the handler (one handler serves all sections of its type).

**Network:** `Activate`, `Can_Fire_At` (in the `Place` path), `AI_Choose_Target` and `Update` run on all clients and must be deterministic. Never read `PlayerPtr` there; use `super->House` instead.

## Save Games

`NewType`, `Range` and `RevealDelay` live in `SuperWeaponTypeClassExtension`, the effect state in `SuperClassExtension`. Both are saved with the binary block of their extension and included in the CRC; a growing circle continues after loading. The save version was raised (`0x210003`), old save games are rejected. The fields and cells of `Type=VeinBloom` (`VeinFields`, `VeinCells`), the eggs of `Type=EggDrop` (`EggPods`) and the creatures of `Type=FiendSwarm` (`Fiends`) are saved as separate lists after the binary block.

## Open Points

- **A failure costs the charge:** `Discharged` always resets the super weapon after `Place`. If `Can_Fire_At` rejects in the `Place` path (e.g. the target has become invalid in the meantime), the charge is used up. For normal clicks the cursor prevents this. If needed, solve it later through a hook in `Discharged` (`0x0060B8E0`).
- **Timed effects:** one effect per super weapon is possible (`Update`). For effects with several parallel sequences (e.g. several Lightning Storms of the same super weapon) this state is not enough; then add a list like `SWStateMachine` in Ares.
- **More helpers** for types (range, inhibitors/designators, affected houses) come with the first types that need them.
- **VeinBloom by aircraft (option B):** prepared. A drop through `SuperWeaponAircraft` (pod with `Dropping=yes` on a parachute as with ParaBomb) only needs a new start in `Activate`: field in `VEIN_PHASE_FLIGHT` with the dropped projectile; the impact starts the field through `Bullet_Exploded`.
