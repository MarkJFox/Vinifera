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
