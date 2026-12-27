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
