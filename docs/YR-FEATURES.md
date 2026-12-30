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

## Gatling

Stand: 2026-12-27, Branch `feature/gatling`. Im Spiel mit einem Fahrzeug getestet (Hoch-/Herunterdrehen, alle drei Stufen, Luftziele, Speichern/Laden).

Eine Gatling-Waffe dreht beim Feuern hoch und wechselt dabei in stärkere Stufen. Ohne Ziel (oder wenn sie nicht feuern kann) dreht sie wieder herunter und fällt in die Stufen zurück. Funktioniert für Einheiten, Infanterie, Flugzeuge und Gebäude.

Jeder Frame, in dem das Objekt sein Ziel bekämpft (feuert, nachlädt, sich zum Ziel dreht), erhöht einen Drehwert um `RateUp`. Jeder andere Frame senkt ihn um `RateDown`. Erreicht der Wert `StageN=`, wechselt die Waffe von Stufe N in Stufe N+1. Fällt er unter die Schwelle der vorigen Stufe, geht sie eine Stufe zurück. Der letzte Schwellwert ist zugleich der höchste Drehwert.

### Technotyp

| Schlüssel | Standard | Bedeutung |
|---|---|---|
| `IsGattling=` | no | `yes`: Gatling-Waffe. |
| `WeaponStages=` | 1 | Anzahl der Stufen (1–8). |
| `RateUp=` | 0 | Drehwert pro Frame beim Feuern. |
| `RateDown=` | 0 | Drehwert pro Frame ohne Feuern. 0 = sofort auf Stufe 1 zurück (wie YR). |
| `Stage1=` … `StageN=` | 0 | Drehwert, ab dem die nächste Stufe beginnt; `StageN=` (die letzte) ist der Höchstwert. |
| `EliteStage1=` … | = `StageN=` | Dasselbe für Elite-Objekte. |
| `Weapon1=` … `Weapon(2N)=` | – | Stufe s feuert `Weapon(2s-1)` auf Bodenziele und `Weapon(2s)` auf Luftziele: `Weapon1`/`Weapon2` = Stufe 1, `Weapon3`/`Weapon4` = Stufe 2 usw. |
| `EliteWeapon1=` … | = `WeaponN=` | Waffen für Elite-Objekte. |

- Die Luftwaffe einer Stufe wird nur gegen fliegende Ziele genommen und nur, wenn ihr Projektil `AA=yes` hat; sonst die Bodenwaffe (wie YR). Eine Stufe ohne Luftwaffe kann leer bleiben.
- **Jede Stufe braucht ihre Bodenwaffe** (`Weapon1=`, `Weapon3=`, `Weapon5=` …). Fehlt sie, hört das Objekt in dieser Stufe auf zu schießen. Häufiger Fehler: `Weapon1=`, `Weapon2=`, `Weapon3=` für drei Stufen eintragen; `Weapon2=` ist aber die Luftwaffe von Stufe 1.
- Eine einzige Waffe pro Stufe für Boden und Luft: nur die ungeraden Nummern setzen und ein Projektil mit `AA=yes` und `AG=yes` verwenden. In YR muss dagegen `Weapon2=` gesetzt sein, sonst feuert dort immer `Weapon1=`.
- Ohne `Primary=`/`Secondary=` werden diese auf `Weapon1`/`Weapon2` gesetzt. Damit sehen KI-Bewertung und alle Stellen, die nur den Typ kennen, die Waffen der ersten Stufe.
- ART.INI: `WeaponNFLH=` und `EliteWeaponNFLH=` (wie YR). Ohne Angabe gilt `PrimaryFireFLH=` für Bodenwaffen und `SecondaryFireFLH=` für Luftwaffen.

### Technisches

- `TechnoClass::Get_Weapon` (0x0040F2A0) und `BuildingClass::Get_Weapon` (0x00436C10) sind ersetzt; ohne `IsGattling` unverändertes Original-Verhalten (inklusive Gebäude-Upgrades und Elite-Waffe). Damit nutzen Feuern, Reichweite, Feuerposition und Reichweitenanzeige die Waffe der aktuellen Stufe.
- Hoch-/Herunterdrehen läuft einmal pro Frame in `TechnoClass::AI` (zusammen mit Spawner, Slave Miner, Gap Generator). Ob gekämpft wird, entscheidet `Can_Fire` auf das aktuelle Ziel.
- Stufe und Drehwert werden gespeichert → Spielstände älterer DLLs sind nicht mehr ladbar.
- Noch nicht eingebaut: der Dauerton der Waffe (`Sound=` in YR), die drehende Turret-Animation, eigene Sprachausgabe pro Stufe.

Test:
```ini
[GATTANK]            ; eine bestehende Einheit nehmen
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
Die sechs Waffen in `[Weapons]` eintragen und deutlich unterschiedlich machen (z. B. `ROF=` 30 / 15 / 5, Luftwaffen mit `AA=yes`-Projektil).

1. Auf ein Ziel feuern → nach ca. 50 Frames schneller (Stufe 2), nach 100 Frames Stufe 3.
2. Feuer einstellen → nach ca. 25 Frames zurück auf Stufe 2, nach 50 auf Stufe 1.
3. Ein Flugzeug angreifen → feuert die Luftwaffe der Stufe.
4. Elite-Einheit mit `EliteStageN=`/`EliteWeaponN=` → andere Schwellen/Waffen.
5. Gebäude mit `IsGattling=yes` → gleiches Verhalten.
6. Speichern/Laden in Stufe 3 → bleibt in Stufe 3.

## Magnetron

Stand: 2026-12-28, Branch `feature/magnetron`. Im Spiel getestet. Den sichtbaren Strahl schaltet `IsMagBeam=yes` an der Waffe ein, siehe [Magnetstrahl](#magnetstrahl-und-schallstrahl).

Eine Waffe, deren Sprengkopf `IsLocomotor=yes` hat, macht keinen Schaden. Sie hebt ein Fahrzeug an und zieht es schwebend auf eine freie Zelle neben dem Schützen. Dort lässt sie es fallen. Einen Zeitablauf gibt es nicht (wie YR). Früher fällt das Fahrzeug, wenn der Schütze sich bewegt, ein anderes Ziel bekommt, durch EMP oder Strommangel ausfällt oder stirbt.

### Sprengkopf

| Schlüssel | Standard | Bedeutung |
|---|---|---|
| `IsLocomotor=` | no | `yes`: hebt Fahrzeuge an, statt Schaden zu machen (wie YR). |
| `FallDamage=` | 0 | Sturzschaden in Prozent der **maximalen** Stärke, z. B. `25%`. Voll nur aus voller Schwebehöhe, sonst anteilig. Panzerung zählt nicht, der Schaden kann töten. 0 = kein Sturzschaden (wie YR). |
| `CloakWhileLifted=` | yes | `yes`: Ein tarnfähiges Fahrzeug darf sich tarnen, während es gehalten wird. Das Magnetron verliert es dann und es fällt. `no`: Es kann sich bis zur Landung nicht tarnen (wie YR). |
| `FallBounce=` | yes | Das Fahrzeug federt nach dem Aufprall ein- bis zweimal nach. |
| `FallRocking=` | 1.0 | Stärke des Wippens beim Aufprall, 0 = aus. Nur Voxel-Fahrzeuge. |
| `FallAnim=` | – | Animation am Boden beim Aufprall, z. B. Staub. Sie muss von selbst enden (keine Endlosschleife). |
| `FallSound=` | – | Ton beim Aufprall. |

`Locomotor=` am Sprengkopf (YR) wird nicht gelesen, die Schwebe-Fortbewegung ist fest.

### Technotyp

| Schlüssel | Standard | Bedeutung |
|---|---|---|
| `Size=` | 1 | Größe des Fahrzeugs. Die Waffe hebt nur Fahrzeuge an, deren `Size=` **kleiner** ist als ihr `Damage=` (wie YR). |

TS kennt `Size=` nicht. Der Schlüssel ist neu und wirkt nur hier, nicht auf Transporter.

### Rules

| Abschnitt | Schlüssel | Standard | Bedeutung |
|---|---|---|---|
| `[CombatDamage]` | `FallingDamageMultiplier=` | 1.0 | Zerschellt das Fahrzeug, bekommt die Umgebung Stärke × diesen Wert als Schaden (`C4Warhead`). 0 = keiner. |
| `[CombatDamage]` | `CurrentStrengthDamage=` | yes | `yes`: aktuelle Stärke, `no`: maximale Stärke. |
| `[JumpjetControls]` | `CruiseHeight=`, `Climb=`, `Speed=`, `Acceleration=` | – | Schwebehöhe, Steig- und Zuggeschwindigkeit, gemeinsam mit den Jumpjets. |

### Landung

| Untergrund | Ergebnis |
|---|---|
| freie Zelle | überlebt, nimmt `FallDamage=` |
| Infanterie | wird zerquetscht (auch eigene), das Fahrzeug überlebt |
| Fahrzeug, Gebäude, Mauer, unpassierbar | Fahrzeug wird zerstört, Schaden an der Umgebung |
| Wasser | sinkt, wenn es dort nicht fahren kann |

Den Abschuss bekommt das Magnetron.

### Schatten angehobener Fahrzeuge

Stand: 2026-12-29, Branch `feature/magnetron-impact`. Im Spiel getestet.

Der Schatten bleibt am Boden (oder auf der Brücke), während das Fahrzeug steigt. Bei Voxel-Fahrzeugen macht das Spiel das selbst. SHP-Fahrzeuge bekommen in der Luft denselben Schatten wie Jumpjet-Infanterie: ihr abgedunkeltes Bild auf dem Boden. Der Schatten aus der SHP wird nur am Boden und beim Nachfedern gezeichnet. Bei SHP-Fahrzeugen mit Turm zeigt der Schatten nur den Rumpf. Einen Schlüssel gibt es dafür nicht.

### Aufprall

Stand: 2026-12-29, Branch `feature/magnetron-impact`. Im Spiel getestet. YR hat diesen Effekt nicht.

Überlebt das Fahrzeug den Sturz, federt es nach und kippt in eine zufällige Richtung, bis es sich eingependelt hat. Je geringer die Fallhöhe, desto schwächer. `FallAnim=`, `FallSound=`, Sturzschaden und zerquetschte Infanterie gibt es nur beim ersten Aufschlag. Bis es ruhig steht (gut eine Sekunde), nimmt das Fahrzeug keine Befehle an, feuert nicht und kann nicht erneut angehoben werden. Seine Zelle bleibt so lange reserviert. Zerschellt oder sinkt es, bleibt alles ohne diese Effekte.

### Gültige Ziele

Bodenfahrzeuge mit Drive-, Hover-, Walk- oder Mech-Locomotor, auch eigene mit erzwungenem Angriff. Tunnelfahrzeuge nur an der Oberfläche (stehend oder fahrend), nicht beim Graben oder unter der Erde. **Nicht:** Infanterie, Gebäude, Flugzeuge, Jumpjets, Züge, Visceroide, Fahrzeuge unter Iron Curtain, in der Waffenfabrik, beim Abladen, am Carryall oder bereits angehobene. Gegen Infanterie und Gebäude nimmt die Einheit automatisch die Zweitwaffe, falls diese dort wirkt.

Gegen Fahrzeuge nimmt sie **immer** die Magnetwaffe, nie die Zweitwaffe (wie YR). Fahrzeuge, die sich nicht anheben lassen, greift sie also nicht an.

**Mehrere Magnetrons auf ein Fahrzeug** (wie YR): Nur eines kann es halten. Die anderen können es währenddessen nicht angreifen. Nach der Landung kann es erneut angehoben werden, auch von einem anderen Magnetron.

**Abweichung von YR:** Gelandete Flugzeuge lassen sich nicht anheben.

Ein gehaltenes Fahrzeug kann nicht ausgewählt werden, nicht feuern und keine Befehle ausführen. Es verlässt sein Team. Es gilt als fliegend, andere Einheiten brauchen also eine Waffe mit `AA=yes`. Nach der Landung ernten Sammler weiter und Kampffahrzeuge der KI gehen auf Jagd.

### Technisches

- `MagnetLocomotionClass` (`src/new/locomotion/magnetlocomotion.*`) ersetzt den Locomotor beim Treffer. Nach der Landung bekommt das Fahrzeug über `IPiggyback` einen **neuen** Locomotor seines Typs; YR hebt dagegen den alten auf. Von der alten Fahrt bleibt dadurch nichts übrig.
- Treffer: `BulletClass::Detonate` (Hook 0x00446652), `Explosion_Damage` wird mit 0x004468E6 übersprungen.
- Auswahlsperre: `TechnoClass::Select` (0x0062F900).
- Schatten: Hooks 0x00635276 (`TechnoClass::Techno_Draw_Object`) und 0x00653236 (`UnitClass::Unit_Draw_Shape`), dazu die `Draw_Shape`-Aufrufe 0x006352ED, 0x0063538D, 0x006354A8 und 0x00653282.
- Aufprall: Zustand `STATE_BOUNCING`. Das Wippen rechnet `TechnoClass::Rocking_AI` des Spiels.
- Verbindung (`MagnetTarget`, `MagnetSource`) und Schwebezustand werden gespeichert → Spielstände älterer DLLs sind nicht mehr ladbar.

Test:
```ini
[Weapons]
; MagnetBeam und MagnetShake eintragen

[MAGTANK]
Primary=MagnetBeam
Secondary=MagnetShake   ; für Gebäude und Infanterie, nie gegen Fahrzeuge

[MagnetBeam]
Damage=50               ; hebt Size bis 49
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

1. Feindliches Fahrzeug angreifen → steigt auf, schwebt heran, fällt neben dem Magnetron, verliert 25 % der maximalen Stärke.
2. Magnetron während des Ziehens wegbewegen → das Fahrzeug fällt sofort.
3. Magnetron während des Ziehens zerstören → das Fahrzeug fällt.
4. Über Infanterie, einem Fahrzeug, einem Gebäude und Wasser fallen lassen → siehe Tabelle „Landung“.
5. Nach der Landung fahren, auch auf Rampe und Brücke → normale Fahrt, Zelle danach wieder frei.
6. Zwei Magnetrons nebeneinander mit je einem Ziel → beide Fahrzeuge landen auf verschiedenen Zellen.
7. Infanterie und Gebäude angreifen → Zweitwaffe.
8. Während des Ziehens und während des Falls speichern und laden → läuft weiter.
9. Sammler anheben → erntet nach der Landung weiter.
10. KI mit Magnetron → greift nur Ziele an, gegen die eine ihrer Waffen wirkt.
11. Mehrere Magnetrons auf dasselbe Fahrzeug → nur eines hält es, keines feuert die Zweitwaffe darauf, auch nicht beim Abheben oder kurz vor dem Aufprall.
12. Tunnelfahrzeug an der Oberfläche anheben → fällt normal, kann danach fahren und wieder graben. Beim Graben und unter der Erde kein Angriff.
13. Tarnfähiges Fahrzeug anheben → mit `CloakWhileLifted=yes` tarnt es sich und fällt, mit `no` bleibt es sichtbar und wird bis zum Magnetron gezogen.
14. Fahrzeug aus voller Höhe und kurz nach dem Abheben fallen lassen → federt und wippt stark bzw. kaum, danach normal steuerbar.
15. Während des Nachfederns eine andere Einheit auf die Zelle schicken → sie weicht aus. Fahrzeug dabei zerstören → die Zelle ist danach frei.
16. Während des Nachfederns speichern und laden → läuft weiter.
17. SHP-Fahrzeug anheben, auch über Rampe und Brücke → Silhouette am Boden, kein mitschwebender Schatten. Ab dem ersten Aufschlag der Schatten aus der SHP, ohne Flackern beim Nachfedern.

## Magnetstrahl und Schallstrahl

Stand: 2026-12-29, Branch `feature/magnetron`. Im Spiel getestet.

Der Magnetstrahl aus YR ist eine zweite Art der Schallwelle (`IsSonic=`): dieselbe Verzerrung des Bildes, aber schmaler und violett. Unterschiede:

| | `IsSonic=yes` | `IsMagBeam=yes` |
|---|---|---|
| Breite | 200 Lepton | 100 Lepton |
| Farbe | grün-blau | violett |
| Dauer | höchstens 80 Frames, Reichweite rund 8,5 Zellen | solange das Fahrzeug gehalten wird, sonst solange das Ziel angegriffen wird und in Reichweite ist |
| Schaden unterwegs | ja (`AmbientDamage=`) | nein |
| Richtung | Schütze → Ziel | bei Fahrzeugen Ziel → Schütze, sonst Schütze → Ziel |

Näher als 240 Lepton (knapp eine Zelle) entsteht kein Strahl (wie YR). `IsMagBeam=` ist nur die Optik und funktioniert an jeder Waffe. Angehoben wird allein durch `IsLocomotor=` am Sprengkopf. Ohne `IsMagBeam=yes` ist ein Magnetron **ohne sichtbaren Strahl**. Hat eine Waffe beides, gilt `IsSonic=`.

### Waffe

Alle Schlüssel `SonicBeam…` gelten für beide Strahlen. Vorlage: Vinifera [PR 548](https://github.com/Vinifera-Developers/Vinifera/pull/548).

| Schlüssel | Standard | Bedeutung |
|---|---|---|
| `IsMagBeam=` | no | `yes`: Magnetstrahl. |
| `SonicBeamColor=` | – | Farbe `R,G,B`. Ohne den Schlüssel bleibt die Tönung der Strahlart. |
| `SonicBeamAlpha=` | 0.5 | Deckkraft von `SonicBeamColor=`, 0.0 bis 1.0. |
| `SonicBeamIsClear=` | no | `yes`: keine Farbe, nur Verzerrung. |
| `SonicBeamSineDuration=` | 0.125 (Magnet: 0.1) | Dichte und Tempo der Wellen. Größer = enger. 0.01 bis 3.0. |
| `SonicBeamSineAmplitude=` | 12.0 | Stärke der Wellen. Werte über 9 werden gekappt. |
| `SonicBeamOffset=` | 0.49 | Wird zur Welle addiert. |
| `SonicBeamSurfacePattern=` | circle | Form der Wellen: `circle`, `ellipse`, `rhombus`, `square`. |
| `SonicBeamSinePattern=` | circle | Verlauf der Wellen: `circle` (Sinus), `square`, `sawtooth`, `triangle`. |
| `SonicBeamStartPinLeft=`, `SonicBeamStartPinRight=` | 30,-100,0 und 30,100,0 (Magnet: 0,-50,0 und 0,50,0) | Ecken am Anfang des Strahls in Lepton. X längs, Y quer. |
| `SonicBeamEndPinLeft=`, `SonicBeamEndPinRight=` | -30,-100,0 und -30,100,0 (Magnet: 0,-50,0 und 0,50,0) | Ecken am Ende des Strahls. Z wird ignoriert. |

**Abweichungen von PR 548:**

- `SonicBeamAlpha=` ist eine echte Deckkraft. Im PR änderte der Wert nur die Helligkeit.
- Die Standardwerte der Pins haben andere Vorzeichen, damit ein Strahl ohne diese Schlüssel aussieht wie im Original.
- Die Muster `ellipse`, `rhombus`, `square`, `sawtooth` und `triangle` sind neu berechnet, die Formeln im PR ergaben fast keine Wellen.

**Bildrand:** Der Strahl übernimmt keine Pixel mehr von außerhalb des Bildes. Das Original tut das und kann dabei abstürzen, wenn ein Disruptor am Bildrand feuert. Das gilt für jeden Schallstrahl, auch ohne neue Schlüssel.

**Abweichung von YR:** Die Wellen laufen ohne Sprung durch (YR setzt den Zähler ungenau zurück). Der Strahl endet auch, wenn das Ziel außer Reichweite gerät.

### Technisches

- Der Magnetstrahl ist für das Spiel eine `WAVE_SONIC`; `WaveClassExtension` merkt sich Waffe und Art. Eigene Logik über die Hooks 0x00671B00 (`AI`) und 0x00672AA0 (`Wave_Shape_AI`).
- Zeichnen: `Set_Sonic_Pixel` (0x00670370) ist ersetzt, vorbereitet in 0x00670F34. Größe: 0x00672171. Abschuss: `TechnoClass::Fire_At`, 0x00631193.
- Neue gespeicherte Daten → Spielstände älterer DLLs sind nicht mehr ladbar.

Test:
```ini
[MagnetBeam]
IsMagBeam=yes

[MagnetShake]
IsMagBeam=yes

[SonicZap]                  ; Waffe des Disruptors, IsSonic=yes
SonicBeamColor=255,80,0
SonicBeamAlpha=0.6
```

1. Fahrzeug anheben → violetter Strahl wächst vom Fahrzeug zum Magnetron, folgt ihm und verblasst beim Fallenlassen.
2. Gebäude angreifen → Strahl vom Magnetron zum Gebäude, bleibt zwischen den Schüssen stehen, verschwindet bei Stopp oder Zerstörung.
3. Einheiten zwischen Magnetron und Ziel → nehmen keinen Schaden durch den Strahl.
4. Magnetron während des Ziehens zerstören oder bewegen → Strahl verblasst.
5. Beim Ziehen speichern und laden → Strahl ist noch da.
6. Disruptor ohne neue Schlüssel → sieht aus wie bisher, macht Schaden.
7. Disruptor und Magnetron an allen vier Bildrändern feuern lassen → kein Absturz, keine Bildfehler.
8. `SonicBeamColor`, `SonicBeamIsClear`, Pins und Muster einzeln ausprobieren.

## Mind Control

Stand: 2026-12-29, Branch `feature/mind-control`. Im Spiel getestet.

Eine Waffe, deren Sprengkopf `MindControl=yes` hat, macht keinen Schaden, sondern übernimmt ihr Ziel. Es gehört dann dem Haus des Kontrolleurs und lässt sich normal steuern. Stirbt der Kontrolleur, verschwindet er von der Karte oder wechselt er selbst die Seite, kehrt die Einheit zu ihrem ursprünglichen Besitzer zurück. Ist der inzwischen besiegt, geht sie an ein neutrales Haus.

`Damage=` der Waffe ist wie in YR die **Anzahl der Ziele**, die gleichzeitig kontrolliert werden können:

- `Damage=1` (Yuri): Ein neues Ziel ersetzt das alte, das alte wird frei.
- `Damage=3` (Yuri Prime): Sind alle Plätze belegt, geht kein weiteres Ziel.
- `InfiniteMindControl=yes` (Superhirn): Unbegrenzt viele Ziele, aber bei zu vielen nimmt der Kontrolleur Schaden (Überlastung).

Ein Kontrolleur ohne freien Platz sucht sich von selbst kein neues Ziel und wehrt sich nicht. Angriffsbefehle gehen weiterhin.

### Schlüssel

| Abschnitt | Schlüssel | Standard | Bedeutung |
|---|---|---|---|
| Sprengkopf | `MindControl=` | no | Übernimmt das Ziel, statt Schaden zu machen. |
| Waffe | `InfiniteMindControl=` | no | Mehr Ziele als `Damage=`, dafür Überlastung. |
| Technotyp | `ImmuneToPsionics=` | no, Gebäude yes | `yes`: kann nicht kontrolliert werden. Gebäude nur mit `ImmuneToPsionics=no`. |
| Technotyp | `PipScale=MindControl` | – | Zeigt belegte Plätze als Pips (höchstens 10), bei Überlastung einen zusätzlichen. |
| Technotyp | `MindControlRingOffset=` | 140 | Höhe der Animation über der Einheit in Lepton. Bei Gebäuden zählt die Gebäudehöhe. |
| Technotyp | `LeptonMindControlOffset=` | 70 | Höhe, in der die Verbindungslinie endet, in Lepton. |
| Technotyp | `MindClearedSound=` | – | Ton beim Freiwerden, überschreibt den aus `[AudioVisual]`. |
| `[CombatDamage]` | `ControlledAnimationType=` | – | Animation über kontrollierten Einheiten. |
| `[CombatDamage]` | `MindControlAttackLineFrames=` | 15 | So lange ist die Linie nach der Übernahme immer zu sehen. |
| `[CombatDamage]` | `OverloadCount=` | 3,5,8,12 | Stufen der Überlastung: Stufe 1 gilt bis 3 Ziele, Stufe 2 bis 5 usw. |
| `[CombatDamage]` | `OverloadDamage=` | 0,10,20,40 | Schaden pro Treffer je Stufe (`C4Warhead`). |
| `[CombatDamage]` | `OverloadFrames=` | 30,30,30,30 | Frames zwischen zwei Treffern je Stufe. |
| `[AudioVisual]` | `YuriMindControlSound=` | – | Ton bei der Übernahme (hören nur die beiden beteiligten Spieler). |
| `[AudioVisual]` | `MindClearedSound=` | – | Ton beim Freiwerden. |
| `[AudioVisual]` | `MasterMindOverloadDeathSound=` | – | Ton, wenn der Überlastungsschaden beginnt. |
| `[General]` | `AICaptureNormal=` | 100 | Was die KI mit übernommenen Einheiten macht, in Prozent: Team, Grinder, Bioreaktor, Jagen, Nichts. |

`ImmuneToPsionics=` gilt auch für den Psychic Dominator. Dort bleibt für Gebäude `Dominator.CaptureBuildings=` maßgeblich.

### Regeln

- Nicht übernehmbar: eigene und bereits kontrollierte Einheiten, Einheiten unter Iron Curtain oder Force Shield, vom Magnetron gehaltene, Sklaven des Slave Miners, gestartete Flugzeuge und Raketen eines Trägers, Gebäude während Auf- und Abbau.
- Kontrollierte Einheiten und Kontrolleure mit mindestens einem Ziel können nicht in Transporter einsteigen (wie YR).
- Übernimmt jemand anderes die Einheit (Trigger, Psychic Dominator, Fahrzeugdieb), gehört sie ihm endgültig.
- Ein kontrolliertes MBF bleibt auch als Bauhof kontrolliert, und umgekehrt.
- Die Linie zum Kontrolleur ist zu sehen, solange einer von beiden ausgewählt ist, und kurz nach der Übernahme.
- Hat die Einheit eine zweite Waffe, nimmt sie diese gegen Ziele, die sie nicht übernehmen kann.
- KI: Hat das Team des Kontrolleurs Platz für den Einheitentyp, tritt die Einheit bei. Sonst greift sie an. Unbewaffnete Einheiten wie Sammler gehen ihrer normalen Arbeit nach.

### Abweichungen von YR

- Kein Grinder und kein Bioreaktor: Diese Anteile in `AICaptureNormal=` zählen als Jagen. `AICaptureWounded=`, `AICaptureLowPower=`, `AICaptureLowMoney=` und `MindControlDecision=` am Teamtyp gibt es daher nicht.
- `MindControl=yes` funktioniert auch an der Sekundärwaffe, YR prüft nur die Primärwaffe.
- Alle Linien beginnen am Feuerpunkt der Waffe, nicht an `AlternateFLH0` bis `4`.
- Bei Überlastung sprühen Funken, das Fahrzeug schaukelt aber nicht.
- Kontrollierte Infanterie kann ins Lazarett und in die Waffenkammer.
- Die Standardwerte der `Overload…`-Schlüssel sind eigene Werte.

### Technisches

- `src/new/mindcontrol/`. YR führt am Kontrolleur eine Liste (`CaptureManagerClass`). Hier merkt sich jede kontrollierte Einheit ihren Kontrolleur, und einmal pro Frame wird geprüft, ob die Kontrolle noch gilt.
- Hooks: 0x004BF910 (`HouseClass::Blowup_All`, gibt vor der Niederlage alles frei), 0x0064F440 (`UnitClass::Receive_Message`, Transporter).
- Neue gespeicherte Daten → Spielstände älterer DLLs sind nicht mehr ladbar.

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

`N` ist die nächste freie Nummer der Liste. `MINDANIM` steht für eine eigene Animation, ohne den Schlüssel gibt es nur die Linie. Gibt es `ControlledAnimationType`, läuft sie, solange die Kontrolle besteht.

1. Feindliches Fahrzeug angreifen → wechselt die Seite, Linie und Animation erscheinen, es ist steuerbar.
2. Zweites Ziel angreifen (`Damage=1`) → das erste kehrt zurück. Mit `Damage=3` drei Ziele halten, das vierte geht nicht.
3. Kontrolleur töten → alle Einheiten kehren zurück.
4. Kontrollierte Einheit in einen Transporter schicken → geht nicht.
5. Gegnerisches MBF übernehmen und aufbauen, dann den Kontrolleur töten → der Bauhof kehrt zurück.
6. Sammler beim Entladen übernehmen → fährt weg und arbeitet für das neue Haus.
7. `InfiniteMindControl=yes` mit mehr als drei Zielen → Funken und Schaden.
8. Während der Kontrolle speichern und laden → alles bleibt erhalten, danach Kontrolleur töten.
9. KI-Gegner mit Kontrolleur → übernimmt Einheiten und greift mit ihnen an.
10. Psychic Dominator auf kontrollierte Einheiten → sie bleiben beim neuen Besitzer.

## Terror Drone (Parasit)

Stand: 2026-12-30, Branch `feature/terror-drone`. Befall und Sprung im Spiel getestet, schnelleres Laufen nach der Korrektur und Auswurf mit `Sonic=` noch nicht.

Eine Einheit, deren Waffe einen Sprengkopf mit `Parasite=yes` hat, springt in ihr Ziel, statt darauf zu schießen. Sie fliegt in einem Bogen hin, verschwindet dann von der Karte und beschädigt das Opfer von innen, einmal pro `ROF=` mit dem `Damage=` der Waffe. Infanterie stirbt sofort. Ist das Opfer zerstört, kommt die Drohne an seiner Stelle wieder heraus.

### Schlüssel

| Abschnitt | Schlüssel | Standard | Bedeutung |
|---|---|---|---|
| Sprengkopf | `Parasite=` | no | Der Schütze springt in das Ziel. |
| Sprengkopf | `Paralyzes=` | 0 | Jeder Biss hält ein Fahrzeug so viele Frames an, wie ein EMP. |
| Sprengkopf | `Sonic=` | no | Ein Treffer wirft die Drohne aus dem Opfer. Der Schütze lässt danach von dem Opfer ab. Nicht verwechseln mit `IsSonic=` an der Waffe, das nur die Schallwelle erzeugt. |
| Technotyp | `Parasiteable=` | yes | `no`: Drohnen können nicht hineinspringen. |
| Technotyp | `SuppressionThreshold=` | 0 | An der Drohne: Treffer auf ihr Opfer über diesem Schaden unterdrücken sie. |
| Technotyp | `ChargeSpeedMultiplier=` | 1.0 | Faktor für die Laufgeschwindigkeit am Boden, solange die Einheit angreift. Gilt für alle Einheiten, nicht nur für Drohnen. |

`Damage=`, `ROF=`, `Range=` und `Verses=` der Waffe gelten wie gewohnt. `Verses` 0% gegen eine Panzerung heißt: Solche Ziele greift die Drohne nicht an. `Anim=` der Waffe spielt bei jedem Biss am Opfer, bei acht oder mehr Einträgen nach dessen Richtung. Funken kommen aus `DefaultSparkSystem=`.

### Schaden einstellen

`Damage=` der Waffe ist der Schaden pro Biss, `ROF=` der Abstand zwischen zwei Bissen in Frames. Der erste Biss kommt sofort bei der Landung.

| Ziel (Ausgangswert `Damage=45`, `ROF=30`) | Einstellung |
|---|---|
| Gleicher Schaden, gleichmäßiger verteilt | `Damage=15`, `ROF=10` |
| Doppelt so schnell | `ROF=15` oder `Damage=90` |
| Halb so schnell | `ROF=60` |

- `ROF=` ist auch die Wartezeit nach einem Sprung, bevor die Drohne wieder springen kann. Wird sie aus einem lebenden Opfer geworfen, ist sie dreimal so lang.
- Funken und Schaukeln kommen bei jedem Biss.
- `Verses=` des Sprengkopfs bestimmt den Schaden je Panzerung. Infanterie stirbt immer sofort.
- `ROF` als Veteranenfähigkeit beschleunigt die Bisse nicht.

### Drohne aus dem Opfer werfen

`Sonic=yes` gehört an den **Sprengkopf**, `IsSonic=` an der Waffe hat damit nichts zu tun. Beispiel Disruptor:

```ini
[SonicWarhead]
Sonic=yes
```

- Funktioniert mit jeder Waffe, auch ohne Schallwelle. Ein eigenes befallenes Fahrzeug lässt sich mit erzwungenem Angriff befreien, den Schaden der Waffe nimmt es trotzdem.
- Der Treffer selbst unterdrückt die Drohne nicht. Haben sie kurz vorher andere Treffer unterdrückt, stirbt sie.

### Sprung

- Die Drohne springt aus der Reichweite der Waffe (`Range=`) los. Mehr Reichweite heißt also weiterer Sprung. Er folgt dem Opfer, wenn es weiterfährt.
- Bei SHP-Fahrzeugen laufen im Sprung die Angriffsbilder ab (`FiringFrames=` in der `ART.INI`), verteilt über die ganze Flugzeit. Ohne sie steht das Laufbild still.
- Der erste Schaden kommt bei der Landung.
- Im Sprung nimmt die Drohne keine Befehle an, kann aber abgeschossen werden.
- Stirbt das Opfer vorher, verlässt es die Karte oder wird es geschützt, landet die Drohne dort, wo sie gerade ist.

### Schnelleres Laufen

`ChargeSpeedMultiplier=1.5` lässt die Einheit mit 1,5-facher Geschwindigkeit laufen, solange sie ein Ziel hat und angreift, jagt oder aus der Bewachung heraus verfolgt. Bei einem Bewegungsbefehl zählt der Faktor nicht. Er wirkt mit `FASTER` und anderen Boni zusammen, aber nicht bei Flugzeugen und Jumpjets.

Dabei behoben: Infanterie und Läufer liefen über 31 Lepton pro Frame (etwa `Speed=12`, mit allen Boni) an manchen Zellen über ihren Zielpunkt hinaus und drehten sich auf der Stelle. Der Fehler steckt im Originalspiel und trat meist auf diagonalen Wegen auf.

**Kampfhund:** Mit `Parasite=yes` springt auch Infanterie. Das Opfer stirbt sofort, der Hund steht danach an seiner Stelle. Mit `Verses=100%,0%,0%,0%,0%` greift er nur Ziele mit `Armor=none` an.

### Regeln

- Mögliche Opfer: Fahrzeuge und Infanterie am Boden. Nicht möglich: Gebäude, Flugzeuge, fliegende oder unterirdische Einheiten, bereits befallene, vom Magnetron gehaltene und solche unter Iron Curtain oder Force Shield.
- **Unterdrückung:** Trifft jemand anderes das Opfer mit mehr als `SuppressionThreshold=`, ist die Drohne `Schaden × 2 − Schwelle` Frames lang unterdrückt. Stirbt das Opfer in dieser Zeit, stirbt sie mit.
- **Die Drohne stirbt**, wenn das Opfer repariert wird (Reparaturbucht mit genug Geld, Waffe mit negativem Schaden), wenn es unter Iron Curtain oder Force Shield kommt, wenn ihr Haus besiegt wird oder wenn beim Aussteigen kein Platz ist.
- **Die Drohne kommt lebend heraus**, wenn das Opfer stirbt, mit der Chronosphäre versetzt wird, von `Sonic=yes` getroffen wird oder die Karte verlässt (MBF baut auf, Carryall). Ist sie gerade unterdrückt, stirbt sie stattdessen. Lebt das Opfer noch und ist auf der Karte, kann sie erst nach `ROF × 3` Frames wieder springen.
- Befallene Einheiten können nicht in Transporter einsteigen.
- War die Drohne ausgewählt, ist sie es nach dem Aussteigen wieder.
- Hat die Einheit eine zweite Waffe, nimmt sie diese gegen Ziele, in die sie nicht springen kann.

### Abweichungen von YR

- `Parasite=yes` funktioniert auch an der Sekundärwaffe, YR prüft nur die Primärwaffe.
- In YR verschwindet die Drohne beim Schuss (`LimboLaunch=`), und an ihrer Stelle fliegt das Projektil. Hier fliegt die Einheit selbst, daher gibt es `LimboLaunch=` nicht, und das Projektil sollte `Invisible` sein.
- `ChargeSpeedMultiplier=` gibt es in YR nicht. Vorbild ist der Hund aus Red Alert 1, der beim Angriff doppelt so schnell läuft.
- Gelandete Flugzeuge werden nicht befallen.
- Kein Riesenkrake: Der Sonderfall für Schiffe fehlt.
- Die Drohne tritt nach dem Aussteigen nicht wieder ihrem Team bei. Im Gefecht geht eine KI-Drohne auf Jagd, in Missionen wartet sie.
- Das Schaukeln sieht man nur bei Voxel-Fahrzeugen.

### Technisches

- `src/new/parasite/`. YR hat dafür ein eigenes Objekt (`ParasiteClass`). Hier kennen sich Drohne und Opfer über ihre Erweiterungen, und alles läuft einmal pro Frame in `ParasiteClass::Update_All`.
- Im Sprung hat die Drohne einen eigenen Locomotor (`src/new/locomotion/leaplocomotion.*`), nach dem Aussteigen wieder einen neuen ihres Typs.
- Hooks: 0x004A2DE0 (`FootClass::Take_Damage`), 0x004A5E38 (`FootClass::Current_Speed`), 0x005575A2 und 0x0066DF02 (Schrittweite von `MechLocomotionClass` und `WalkLocomotionClass`), 0x0064F440 (`UnitClass::Receive_Message`, Transporter und Reparatur, gemeinsam mit Mind Control).
- Neue gespeicherte Daten → Spielstände älterer DLLs sind nicht mehr ladbar.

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
; dazu Cost, TechLevel, Owner, Prerequisite, Locomotor wie bei anderen Fahrzeugen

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

`N` ist die nächste freie Nummer der Liste. Die Einheit braucht eine eigene Grafik oder `Image=`.

1. Feindliches Fahrzeug angreifen → Drohne verschwindet, das Fahrzeug nimmt regelmäßig Schaden, sprüht Funken und schaukelt.
2. Warten, bis es zerstört ist → die Drohne steht an der Stelle und ist wieder ausgewählt.
3. Infanterie angreifen → stirbt sofort, die Drohne kommt heraus.
4. Befallenes Fahrzeug in die Reparaturbucht → die Drohne stirbt.
5. Befallenes Fahrzeug mit starken Waffen zerstören → die Drohne stirbt mit.
6. Befallenes Fahrzeug in einen Transporter schicken → geht nicht.
7. Befallenes MBF aufbauen → die Drohne steht daneben.
8. Iron Curtain auf das Opfer → die Drohne stirbt. Chronosphäre → sie kommt am Zielort heraus.
9. Opfer auf einer Brücke → die Drohne kommt auf der Brücke heraus.
10. Zwei Drohnen auf dasselbe Ziel → nur eine springt hinein.
11. `Paralyzes=30` → das Fahrzeug bleibt nach jedem Biss kurz stehen.
12. Während des Befalls speichern und laden → alles läuft weiter.
13. KI-Gegner mit Drohnen → greift nur Ziele an, in die sie springen können.
14. Angriff aus der Ferne → die Drohne läuft schneller als bei einem Bewegungsbefehl und springt sichtbar ins Ziel.
15. Fahrendes Ziel → der Sprung folgt ihm.
16. Opfer während des Sprungs zerstören → die Drohne landet und ist normal steuerbar.
17. Während des Sprungs speichern und laden.
18. Weit entferntes Ziel in allen acht Richtungen angreifen, auch eine eigene Einheit mit erzwungenem Angriff → die Drohne läuft durch, ohne sich zu drehen.
19. Befallenes Fahrzeug mit einem `Sonic=yes`-Sprengkopf treffen → die Drohne kommt lebend heraus, der Schütze hört auf.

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
