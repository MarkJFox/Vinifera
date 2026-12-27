# Yuri's-Revenge-Mechaniken

English version: `YR-FEATURES-EN.md`.

Mechaniken aus Red Alert 2 / Yuri's Revenge, nachgebaut nach der YR-Dekompilierung (`references/ra2-decomp-main`, gamemd 1.001).

## Radiation

Stand: 2026-12-14, Branch `feature/radiation`. Im Spiel getestet (Schaden, Abklingen, Licht, Todesanimation mit `InfDeath=`).

Ein Sprengkopf mit `RadLevel=` hinterlässt dort, wo er einschlägt, eine Strahlungsquelle. Die Strahlung fällt von der Mittelzelle zum Rand linear ab und klingt über die Zeit linear ab. Bodeneinheiten (Infanterie, Fahrzeuge, gelandete Flugzeuge) auf verstrahlten Zellen nehmen regelmäßig Schaden. Gebäude, fliegende Einheiten und Einheiten in Transportern nicht. Die Quelle leuchtet in `RadColor`, das Licht wird mit der Strahlung schwächer.

Trifft ein zweiter Sprengkopf dieselbe Mittelzelle, werden der aktuelle Pegel und der neue addiert und die Quelle beginnt von vorn (wie in YR).

### Sprengkopf

| Schlüssel | Standard | Bedeutung |
|---|---|---|
| `RadLevel=` | 0 | Strahlungspegel an der Mittelzelle. 0 = keine Strahlung. |
| `RadSpread=` | -1 | Radius in Zellen. -1 = `CellSpread=` des Sprengkopfs (abgerundet), ohne `CellSpread=` 1. |

**Abweichung von YR:** In YR steht `RadLevel=` an der **Waffe**. Ein TS-Geschoss kennt seine Waffe nicht, nur den Sprengkopf. Daher steht `RadLevel=` hier am Sprengkopf. Für den Desolator also einen eigenen Sprengkopf anlegen.

### Technotyp

| Schlüssel | Standard | Bedeutung |
|---|---|---|
| `ImmuneToRadiation=` | no | `yes`: nimmt keinen Strahlungsschaden. |

### Rules `[Radiation]`

Wie in YR, die Standardwerte sind die der YR-`rulesmd.ini`.

| Schlüssel | Standard | Bedeutung |
|---|---|---|
| `RadDurationMultiple=` | 1 | Lebensdauer einer Quelle in Frames = Pegel × dieser Wert. |
| `RadApplicationDelay=` | 16 | Frames zwischen zwei Schadens-Ticks. |
| `RadLevelMax=` | 500 | Höchster Pegel einer Zelle (Summe aller Quellen). |
| `RadLevelDelay=` | 90 | Nur der Vollständigkeit halber gelesen; der Pegel sinkt hier jeden Frame (YR: in Stufen alle `RadLevelDelay` Frames). |
| `RadLightDelay=` | 90 | Frames zwischen zwei Abschwächungen des Lichts. |
| `RadLevelFactor=` | 0.2 | Schaden pro Tick = Zellpegel × dieser Wert. |
| `RadLightFactor=` | 0.1 | Lichtstärke = Pegel × dieser Wert (höchstens 2000). |
| `RadTintFactor=` | 1.0 | Lichtfarbe = `RadColor` × dieser Wert. |
| `RadColor=` | 0,255,0 | Farbe des Lichts (R,G,B). |
| `RadSiteWarhead=` | RadSite | Sprengkopf des Strahlungsschadens. Ohne den Schlüssel wird `[RadSite]` genommen, wenn es ihn gibt. **Ohne Sprengkopf macht die Strahlung keinen Schaden** (Warnung im Log). |

### Technisches

- Entsteht in `BulletClass::Detonate` (Hook 0x00446652, zusammengelegt mit dem ShakeScreen-Hook), vor dem Explosionsschaden.
- Abbau, Licht und Schaden laufen einmal pro Logik-Frame (Hook 0x00507000, zusammen mit dem Kamikaze-Tracker), nicht in `FootClass::AI`.
- Anders als YR speichern die Zellen keinen Pegel. Der Pegel einer Zelle ist die Summe aller Quellen in der Nähe und wird bei Bedarf berechnet. Gespeichert werden nur die Quellen.
- Neue gespeicherte Daten → Spielstände älterer DLLs sind nicht mehr ladbar.
- Noch nicht eingebaut: Desolator-Verhalten (aufgebaut die Waffe erneut feuern, wenn der Pegel unter ein Drittel fällt), Strahlungstypen pro Waffe (Phobos), Strahlung durch Trigger oder Superwaffe.

Test:
```ini
[Warheads]
; an die bestehende Liste anhängen, NN = nächste freie Nummer
NN=RadSite
NN=RadBomb

[RadSite]
Verses=100%,0%,80%,40%,0%
Wall=no
InfDeath=1 ; ohne InfDeath= (Standard 0) verschwindet getötete Infanterie ohne Animation

[RadBomb]
Verses=100%,100%,100%,100%,100%
CellSpread=3
RadLevel=300

[Radiation]
RadSiteWarhead=RadSite
```
Dann einer bestehenden Waffe (z. B. Artillerie) `Warhead=RadBomb` geben.

1. Auf freies Gelände feuern → grünes Licht, Einheiten, die durchfahren, nehmen alle 16 Frames Schaden, in der Mitte mehr als am Rand.
2. Warten: Licht und Schaden werden schwächer, nach ca. 300 Frames (≈ 20 s) ist alles weg.
3. Mehrmals dieselbe Stelle beschießen → stärker und länger.
4. Einheit mit `ImmuneToRadiation=yes` → kein Schaden. Jumpjet in der Luft → kein Schaden.
5. Speichern/Laden während die Strahlung aktiv ist → Strahlung und Licht bleiben, klingen normal ab.

## Schatten für Türme und Animationen

Stand: 2026-12-27, Branch `feature/shadows`. Im Spiel getestet.

### Animationen (bereits in Vinifera enthalten)

Schatten für SHP-Animationen gibt es schon, sie arbeiten wie in YR. Das gilt auch für Gebäudeanimationen und SHP-Türme von Gebäuden (`TurretAnimIsVoxel=no`). In `ART.INI`:

| Schlüssel | Standard | Bedeutung |
|---|---|---|
| `Shadow=` | no | Die zweite Hälfte der SHP enthält die Schattenframes (Frame n → Schatten n + Frameanzahl/2). |

Die SHP **muss** die Schattenframes enthalten, also doppelt so viele Frames haben. Ein SHP-Turm mit 32 Richtungen braucht 64 Frames. Ohne sie erscheint ein falsches Bild als Schatten.

### Voxel-Türme und -Rohre (neu)

TS zeichnet bei Fahrzeugen nur den Schatten der Wanne, bei Gebäuden mit Voxel-Turm gar keinen Turmschatten.

| Datei | Schlüssel | Standard | Bedeutung |
|---|---|---|---|
| `RULES.INI` `[AudioVisual]` | `DrawTurretShadow=` | no | Schatten für alle Voxel-Türme und -Rohre (Name wie in Phobos). |
| `ART.INI` Fahrzeug/Gebäude | `TurretShadow=` | – | Überschreibt `DrawTurretShadow=` für diesen Typ. |
| `ART.INI` Fahrzeug/Gebäude | `UseTurretShadow=` | no | Wie in YR: der Turm wirft den Schatten **anstelle** der Wanne. Bei Gebäuden gleichbedeutend mit `TurretShadow=yes`. |

`TurretShadow=` hat Vorrang vor `UseTurretShadow=`, dieses vor `DrawTurretShadow=`. Das YR-Original kennt für Fahrzeuge nur Wannen- oder Turmschatten, für Gebäudetürme gar keinen. Beides zusammen entspricht Phobos.

### Technisches

- Fahrzeuge: Wanne, Turm und Rohr werden zu **einer** Silhouette zusammengefasst (`Patch_Call` 0x0065260D). Überlappungen werden dadurch nicht doppelt abgedunkelt.
- Nur die Ruhestellung (Turm nach vorn, Rohr waagerecht, kein Rückstoß) kommt in den Voxel-Cache. Alles andere wird wie der Turm selbst jedes Mal neu gezeichnet.
- Gebäude: Hooks 0x0042816E (Turm und Rohr), 0x004285B6 (nur Rohr), 0x004286C3 (`BarrelAnimIsVoxel=yes`). Der Schatten liegt am Fußpunkt des Turms (`TurretAnimX/Y`) und nutzt dessen `TurretAnimZAdjust=`.
- TS wirft Voxel-Schatten fast senkrecht nach unten. Sichtbar ist vor allem, was über die Wanne hinausragt, also meist das Rohr.
- Türme von SHP-Fahrzeugen bekommen keinen eigenen Schatten.
- Neue Typdaten → Spielstände älterer DLLs sind nicht mehr ladbar.

Test:
```ini
; RULES.INI
[AudioVisual]
DrawTurretShadow=yes
```
1. Panzer mit Voxel-Turm: Turm drehen lassen → der Rohrschatten dreht mit, auch an Hängen.
2. Voxel-Geschützturm (z. B. `GATUR`) → Schatten unter dem Turm, dreht mit.
3. `TurretShadow=no` bei einem Typ → dort nur der Wannenschatten.
4. Getarnte Einheit → kein Schatten.
