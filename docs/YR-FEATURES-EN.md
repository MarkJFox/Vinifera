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
