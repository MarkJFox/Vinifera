# Neue Superwaffen-Typen (Framework)

English version: `NEW-SUPERWEAPON-TYPES-EN.md`.

Stand: 2026-11-30, Branch `feature/new-superweapon-types`. Framework und erster Typ `PsychicReveal` im Spiel getestet (Mensch und KI, Aufdecken ohne Höhenverdeckung, wachsender Kreis mit `Reveal.Delay=`, `SW.Animation=` mit Hausfarbe). Speichern/Laden getestet, auch während der Kreis wächst. **Mehrspieler noch nicht geprüft.**

## Zweck

Tiberian Sun kennt genau sieben Werte für `Type=` (`MultiMissile`, `EMPulse`, `Firestorm`, `IonCannon`, `HunterSeeker`, `ChemMissile`, `DropPod`). Sie sind im `switch` von `SuperClass::Place` und in der KI fest verdrahtet. Das Framework erlaubt zusätzliche Typen, ohne diese sieben anzufassen. Grundlage für die RA2/YR-Superwaffen (Iron Curtain, Lightning Storm, Paradrop, Chronosphere, …).

**Die sieben Original-Typen bleiben unverändert.** Insbesondere wird `DropPod` nicht ersetzt (anders als in DTA, dort überschreibt `Patch_Jump(0x0060C880, …)` die Drop-Pod-Logik durch einen Paradrop). Paradrop wird hier ein eigener Typ.

## Verwendung (INI)

```ini
[SuperWeaponTypes]
8=SomeNewSpecial

[SomeNewSpecial]
Type=<Name eines neuen Typs>   ; z.B. Type=PsychicReveal
Action=...                     ; wie bisher; ohne Action feuert die Superwaffe sofort aus der Sidebar
ActionOutOfRange=...           ; Cursor, wenn das Ziel ungültig ist (Standard: EMPulseRange)
; alle übrigen Schlüssel (RechargeTime, IsPowered, SidebarImage, ShowTimer, Description, ...) wie gewohnt
```

- `SW.Range=` – Reichweite der Wirkung in Zellen (Gleitkommazahl, wie in Ares). Wirkt nur bei neuen Typen; ohne Angabe gilt der Standard des Typs. Bei Original-Superwaffen (Ion Cannon, Nuke, …) ändert der Schlüssel nichts an der Wirkung, er legt dort nur den Reichweitenkreis fest (siehe unten).
- **Reichweitenkreis** (wie RA2/YR): Solange der Spieler mit der Superwaffe zielt, zeigt eine Ellipse um die Zelle unter dem Mauszeiger, welche Zellen die Wirkung erreicht. Gleiche Darstellung wie der Waffenkreis der Verteidigungsgebäude. Nur lokale Anzeige, kein Einfluss auf Wirkung oder Mehrspieler-Sync.
  - Neue Typen zeigen ihn automatisch mit ihrer tatsächlichen Reichweite (`SW.Range=` oder ihr Standard): IronCurtain, GeneticMutator und ChronoSphere 1.5, LightningStorm 10, ForceShield 4, PsychicDominator 3, PsychicReveal 3, SpyPlane 5, VeinBloom 3, EggDrop 2, FiendSwarm 3. ParaDrop und ParaBomb haben keinen Wirkungsbereich und zeigen keinen Kreis.
  - Original-Superwaffen zeigen einen Kreis nur, wenn `SW.Range=` oder `SW.RangeIndicator=` gesetzt ist. Die Wirkung bleibt dabei unverändert (Ion Cannon/Nuke: über die Sprengköpfe, z.B. `CellSpread=`); den Wert also passend zur echten Wirkung wählen.
  - `SW.RangeIndicator=` – Radius des Kreises in Zellen, nur Anzeige (überschreibt den automatischen Wert; z.B. Lightning Storm mit `Lightning.DarknessRange=`).
  - `SW.ShowRange=no` – keinen Kreis zeigen (Standard `yes`).
  - `SW.RangeIndicatorColor=R,G,B` – Farbe (Standard: Hausfarbe des Spielers).
- `SW.Animation=` – Animation (Eintrag aus `[Animations]`), die beim Auslösen auf der Zielzelle abgespielt wird (wie in Ares). Sie steht auf dem Boden bzw. der Brücke der Zelle; ob sie einmal oder in Schleife läuft, regelt die Animation selbst (`LoopCount=` usw.). Gegner sehen sie nur auf aufgedecktem Gebiet. Mit `AltPalette=yes` erscheint sie in der Hausfarbe des Besitzers. Gilt für alle neuen Typen und wird nur gespielt, wenn die Superwaffe tatsächlich auslöst.
- `SW.AnimationHeight=` – Höhe der Animation über dem Boden in Leptons (Standard 0; 104 entspricht etwa einer Höhenstufe).
- `SW.AnimationVisibility=` – wer die Animation sieht und hört (wie in Ares): `all` (Standard), `owner` (nur der Spieler, der die Superwaffe einsetzt), `allies` (er und seine Verbündeten), `enemies` (nur die Gegner). Zuschauer sehen sie immer. Die Animation existiert trotzdem auf allen Rechnern, ausgeblendet werden nur Zeichnen und Sounds (`Report=`, `StopSound=`, `ExpireSound=`), daher kein Desync. Folge-Animationen (`Next=`, `StartAnims=` usw.) übernehmen die Einschränkung nicht.
- Unbekannte `Type=`-Namen werden wie im Original ignoriert, im Debug-Log steht eine Warnung.
- Gebäude vergeben die Superwaffe wie bisher über `SuperWeapon=` / `SuperWeapon2=`.

## Verfügbare Typen

### `Type=PsychicReveal`

Deckt die Karte um die Zielzelle für den Besitzer auf (wie Psychic Reveal in Yuri's Revenge). Mit `AllyReveal=yes` in den Rules sehen Verbündete das aufgedeckte Gebiet ebenfalls (Verhalten von `MapClass::Sight_From`).

- `SW.Range=` – Radius in Zellen, Standard 3, gerundet, begrenzt auf 1–10 (TS kann nicht weiter als 10 Zellen auf einmal aufdecken).
- Ziel: jede Zelle im sichtbaren Kartenbereich. Außerhalb zeigt der Cursor `ActionOutOfRange`.
- Der ganze Kreis wird aufgedeckt, unabhängig vom Gelände. Auch mit `RevealByHeight=yes` bleiben höher gelegene Zellen nicht verdeckt (wie bei der Trigger-Aktion „Reveal around waypoint“ mit P4 ≠ 0).
- `Reveal.Delay=` – lässt den Kreis von innen nach außen wachsen: Er startet mit Radius 1 und wird alle `Reveal.Delay` Frames um eine Zelle größer, bis `SW.Range` erreicht ist. Standard 0 = alles auf einmal. Dauer bis zum vollen Kreis: (Radius − 1) × `Reveal.Delay` Frames (Spiel-Frames, die echte Zeit hängt von der Spielgeschwindigkeit ab).
- Feuert man erneut, während ein Kreis noch wächst, wird der alte sofort vollständig aufgedeckt und der neue beginnt.
- Der Kreis wächst auch weiter, wenn das Gebäude der Superwaffe in der Zwischenzeit zerstört wird.
- KI: deckt das Basiszentrum ihres aktuellen Gegners auf, sobald die Superwaffe bereit ist.

### Testen

```ini
[SuperWeaponTypes]
8=RevealSpecial                ; nächste freie Nummer

[RevealSpecial]
Name=Psychic Reveal
Type=PsychicReveal
Action=IonCannon               ; vorhandener Zielcursor
ActionOutOfRange=NoMove
SW.Range=5
Reveal.Delay=5                 ; alle 5 Frames eine Zelle größer, 0 = sofort
SW.Animation=IONBLAST          ; beliebige vorhandene Animation
SW.AnimationVisibility=owner   ; nur der Schütze sieht die Animation
IsPowered=true
RechargeTime=1
SidebarImage=PulsIcon          ; vorhandenes Cameo zum Testen
ShowTimer=yes

[GARADR]                       ; zum Test an das GDI-Radar hängen
SuperWeapon=RevealSpecial
```

Prüfpunkte:
1. Radar bauen → Button erscheint in der Sidebar, lädt eine Minute.
2. Klicken → Zielcursor. Auf schwarzes Gebiet klicken → der Kreis wächst sichtbar Ring für Ring auf Radius 5, Ladung startet neu.
3. **Gleicher Cursor wie die Ionenkanone:** Bei gleichzeitig bereiter Ionenkanone muss trotzdem Reveal auslösen (Fix von `From_Action`, siehe unten) und umgekehrt.
4. Die Animation aus `SW.Animation=` erscheint auf der Zielzelle, auch auf Hügeln und Brücken in passender Höhe. Mit `SW.AnimationVisibility=owner` sieht und hört sie nur der Schütze (im Mehrspieler oder per Beobachten der KI prüfen).
5. KI mit Radar: Im Debug-Log (Developer-Modus) erscheint `PsychicReveal: house=...`.
6. Speichern und Laden mit geladener Superwaffe und während der Kreis noch wächst (mit großem `Reveal.Delay`, z.B. 60).
7. Im Mehrspieler: Auslösen auf beiden Seiten ohne Desync.

### `Type=SpyPlane`

Flugzeuge starten am Kartenrand, fliegen zum Ziel, decken es auf und verlassen die Karte auf der anderen Seite (wie das Spy Plane in Red Alert 2). Sie können unterwegs abgeschossen werden, dann wird nichts aufgedeckt.

- `SpyPlane.Type=` – Flugzeugtyp aus `[AircraftTypes]` (Pflicht, ohne Angabe fliegt nichts; Warnung im Debug-Log).
- `SpyPlane.Count=` – Anzahl, Standard 1. Mehrere fliegen nebeneinander, jedes deckt beim Erreichen des Ziels auf.
- `SW.Range=` – Radius am Ziel, Standard 5, begrenzt auf 1–10. Entlang der Route deckt das Flugzeug mit seinem eigenen `Sight=` auf.
- Ziel und KI wie bei `PsychicReveal` (KI: Basiszentrum des Gegners).
- Einflug vom Kartenrand auf der Linie Ziel → eigene Basis, also „von zu Hause“ (ohne Basis oder bei einem Ziel in der eigenen Basis: vom Startrand des Hauses); Ausflug auf der Verlängerung über das Ziel hinaus.
- Die Flugzeuge halten Kurs, auch wenn der Spieler sie anwählt und Befehle gibt. Für das Flugzeug am besten `Selectable=no` setzen.
- Superwaffen-Flugzeuge fliegen immer mit der normalen TS-Flugsteuerung, nicht mit der FixedWing-Steuerung von Aftermath (die sie ohne Flugfeld abstürzen lassen würde).

Test:
```ini
[SuperWeaponTypes]
9=SpyPlaneSpecial

[SpyPlaneSpecial]
Name=Spy Plane
Type=SpyPlane
Action=IonCannon
ActionOutOfRange=NoMove
SpyPlane.Type=ORCA             ; zum Testen ein vorhandenes Flugzeug
SpyPlane.Count=1
SW.Range=5
IsPowered=true
RechargeTime=1
SidebarImage=PulsIcon
ShowTimer=yes

[GAHPAD]                       ; zum Test an den GDI-Helipad hängen
SuperWeapon=SpyPlaneSpecial
```

Prüfpunkte:
1. Auslösen → das Flugzeug erscheint am Kartenrand nahe der eigenen Basis und fliegt zum Ziel.
2. Über dem Ziel wird der Kreis aufgedeckt, das Flugzeug fliegt weiter und verschwindet am gegenüberliegenden Kartenrand.
3. Flugzeug anwählen und wegschicken → es kehrt auf den Kurs zurück.
4. Abschuss unterwegs (Flak in den Weg stellen) → kein Absturz des Spiels, nichts wird aufgedeckt.
5. Speichern/Laden während des Fluges → es fliegt weiter und deckt auf.
6. KI: im Debug-Log `SuperWeaponAircraft: ...` und `SpyPlane: ...`.

### `Type=ParaDrop`

Ein Flugzeug fliegt vom Kartenrand zum Ziel und wirft dort Einheiten am Fallschirm ab (wie Paradrop in Red Alert 2). Flug wie beim Spy Plane: Einflug „von zu Hause“, Ausflug auf der anderen Seite. Wird das Flugzeug vorher abgeschossen, sind die Einheiten verloren.

Auf der Superwaffe (gilt für alle, die sie abfeuern):
- `ParaDrop.Aircraft=` – Transportflugzeug.
- `ParaDrop.Types=` – Liste der Einheiten (Infanterie und Fahrzeuge), kommagetrennt.
- `ParaDrop.Num=` – Anzahl je Eintrag in `ParaDrop.Types` (fehlende Werte = 1).

Auf der Seite (`[GDI]`, `[Nod]`, … – Standard, wenn die Superwaffe nichts angibt; so bekommt jede Seite eigene Truppen mit derselben Superwaffe):
```ini
[GDI]
ParaDrop.Aircraft=ORCATRAN
ParaDrop.Types=E1,E2
ParaDrop.Num=6,2
```

- Abwurf ab dem Ziel: alle `ParaDrop.Delay` Frames ein Fallschirm, abwechselnd eine halbe Zelle links und rechts der Flugbahn (wie in Red Alert 2). `ParaDrop.Delay=` steht beim **Flugzeugtyp** (z.B. `[ORCATRAN] ParaDrop.Delay=8`), Standard 5 wie in RA2; gilt für Superwaffe und Trigger-Aktion. Ist die Absprungstelle nicht frei, wird es auf dem weiteren Flug erneut versucht; die Truppe verteilt sich dadurch entlang der Flugbahn. Was bis zum Kartenrand nicht abgesprungen ist, verschwindet mit dem Flugzeug.
- Fallschirm: `Parachute=` aus `[General]` (Hausfarbe mit `AltPalette=yes`).
- KI: wirft über dem Basiszentrum ihres Gegners ab.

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

Prüfpunkte:
1. Auslösen → Flugzeug vom Rand, über dem Ziel springen 7 Soldaten nacheinander ab und landen.
2. Ziel mit Gebäuden/Wasser → die Soldaten springen auf dem weiteren Flug über freien Zellen ab.
3. Flugzeug vor dem Ziel abschießen → keine Truppen, kein Absturz des Spiels.
4. Ohne `ParaDrop.*` auf der Superwaffe → Werte der Seite des Spielers.
5. Speichern/Laden während des Fluges und während des Absprungs.

### Trigger-Aktion „Paradrop Team at Waypoint“ (140)

Für Missionen: wirft ein Team am Wegpunkt ab, mit demselben Ablauf wie die Superwaffe.

- PARAM1 (NeedCode Team = 1): der TeamType. Seine TaskForce bestimmt, was abgeworfen wird (beliebige eigene Einheiten). Der erste **Flugzeugtyp** in der TaskForce ist der Transporter, seine Anzahl die Zahl der Flugzeuge (die Truppe wird aufgeteilt). Ohne Flugzeug in der TaskForce: `ParaDrop.Aircraft=` der Seite des Team-Hauses.
- PARAM2: Richtung, aus der die Flugzeuge kommen (bezogen auf den Bildschirm): 0 = automatisch aus Richtung der Basis des Team-Hauses, 1 = Nord, 2 = Nordost, 3 = Ost, 4 = Südost, 5 = Süd, 6 = Südwest, 7 = West, 8 = Nordwest. Ausflug auf der gegenüberliegenden Seite.
- PARAM6: Wegpunkt des Abwurfs.
- Die abgesetzten Einheiten **bilden das Team und führen dessen Script aus** (z.B. angreifen, zu Wegpunkt gehen). `VeteranLevel` des TeamTypes wird übernommen.
- Das Haus ist das Haus des TeamTypes.

Eintrag in der Karte (Format siehe `docs/Mapping.md`):
```ini
[Actions]
; Trigger-ID = Anzahl, 140, 1, TeamType, Richtung, 0, 0, 0, Wegpunkt
01000010=1,140,1,01000005-G,7,0,0,0,A          ; kommt von Westen
```

Prüfpunkte:
1. Team mit TaskForce `ORCATRAN` ×1 + `E1` ×6, Script „Attack Waypoint“ → Abwurf am Wegpunkt, danach greifen die Soldaten an.
2. TaskForce ohne Flugzeug → Flugzeug der Seite.
3. Zwei Transporter in der TaskForce → zwei Flugzeuge, Truppe aufgeteilt.

### `Type=ParaBomb`

Bomber fliegen vom Kartenrand über das Ziel und werfen eine Reihe Bomben am Fallschirm ab (Parabombs aus Red Alert). Flug wie beim Spy Plane. Die Bombenreihe liegt **mittig auf dem Ziel**: der Abwurf beginnt vor dem Ziel und läuft danach weiter.

Alle `ParaBomb.*`-Werte können auch bei der **Seite** stehen (`[GDI]`, `[Nod]`, …). Die Superwaffe nimmt ihre eigenen Werte und für fehlende die der Seite des Spielers; die Trigger-Aktion umgekehrt (Seite zuerst).
```ini
[Nod]
ParaBomb.Aircraft=ORCAB
ParaBomb.Weapon=ParaBombWeapon
ParaBomb.Count=2
```

- `ParaBomb.Aircraft=` – Bomber (Pflicht, hier oder bei der Seite).
- `ParaBomb.Count=` – Anzahl der Bomber, Standard 1. Mehrere Flugzeuge (gilt für alle Typen und die Trigger-Aktionen) starten versetzt nebeneinander und nacheinander, überfliegen alle **denselben Zielpunkt** und fliegen auf ihrer eigenen Linie weiter. Einstellbar beim **Flugzeugtyp**: `Formation.Spacing=` (Zellen quer zur Flugrichtung, Standard 8) und `Formation.Delay=` (Frames zwischen zwei Starts, Standard 30). Die wartenden Flugzeuge liegen bis zu ihrem Start im Limbo (wird mitgespeichert).
- `ParaBomb.Weapon=` – WeaponType der Bombe (Pflicht, hier oder bei der Seite): `Damage`, `Warhead`, `Projectile`, `Bright` werden übernommen. Das **Projectile muss `Dropping=yes` haben**, sonst würde die Bombe nie explodieren – dann wird die Superwaffe mit einer Warnung im Debug-Log nicht ausgelöst.
- `ParaBomb.Bombs=` – Bomben je Bomber, Standard 6.
- `ParaBomb.Delay=` – Frames zwischen zwei Bomben; 0/leer = `ParaDrop.Delay=` des Flugzeugtyps (Standard 5).
- Fallschirm: `BombParachute=` aus `[General]` (in Aftermath `PARABOMB`). Palette wie bei jeder Animation in der art.ini: ohne Angabe `ANIM.PAL`; `Palette=` für eine eigene Palette; `AltPalette=yes` färbt ihn in der Hausfarbe des Abwerfenden (mit `Palette=unittem.pal` wie bei `[PARACH]`).
- Wird der Bomber abgeschossen, fallen die restlichen Bomben aus. Was bis zum Kartenrand nicht abgeworfen ist, verfällt.
- KI: bombardiert das Basiszentrum ihres Gegners.

Test (die rules.ini von Aftermath hat noch kein Projectile mit `Dropping=yes`):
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
Image=<Bomben-SHP>   ; Grafik der Bombe am Fallschirm

[GAHPAD]
SuperWeapon2=ParaBombSpecial
```

Prüfpunkte:
1. Auslösen → zwei Bomber vom Rand; je 6 Bomben am Fallschirm, Reihe mittig über dem Ziel; Explosion bei der Landung mit Schaden des Warheads.
2. Projectile ohne `Dropping=yes` → kein Flug, Warnung im Debug-Log.
3. Bomber vor dem Ziel abschießen → keine Bomben, kein Absturz.
4. Speichern/Laden während des Bombenabwurfs.

### Trigger-Aktion „Parabombs at Waypoint“ (141)

Für Missionen: Bomber des Trigger-Hauses werfen Fallschirmbomben auf den Wegpunkt, mit demselben Ablauf wie die Superwaffe.

- Werte: zuerst die `ParaBomb.*`-Werte der **Seite** des Trigger-Hauses, fehlende Werte aus der ersten Superwaffe mit `Type=ParaBomb`. Fehlt danach Bomber oder Waffe, passiert nichts (Warnung im Debug-Log).
- PARAM1: Richtung wie bei Aktion 140 (0 = automatisch aus Richtung der Basis, 1 = Nord, 2 = Nordost, 3 = Ost, 4 = Südost, 5 = Süd, 6 = Südwest, 7 = West, 8 = Nordwest).
- PARAM6: Wegpunkt des Ziels.

```ini
[Actions]
; Trigger-ID = Anzahl, 141, 0, Richtung, 0, 0, 0, 0, Wegpunkt
01000011=1,141,0,3,0,0,0,0,B          ; kommt von Osten
```

### `Type=IronCurtain`

Macht alle Objekte im Bereich um das Ziel für eine Zeit unverwundbar (Iron Curtain aus Red Alert 2). Nutzt denselben Effekt wie die Trigger-Aktion 136 „Apply Iron Curtain“: kein Schaden, pulsierendes Aufleuchten (`IronCurtainFlashRate=`, `IronCurtainPulseTable=` usw. in `[AudioVisual]`).

- `SW.Range=` – Radius in Zellen, Standard 1.5 (= die 3×3 Zellen aus RA2). Gebäude zählen, wenn eine ihrer Zellen im Bereich liegt.
- `IronCurtain.Duration=` – Dauer in Frames; 0/leer = `[General] IronCurtainDuration=` (Standard 675).
- `SW.AffectsHouse=` – wessen Objekte: `all` (Standard, wie RA2 – auch Gegner im Bereich werden geschützt), `owner`, `allies` (mit eigenem Haus), `enemies`.
- `IronCurtain.KillInfantry=` – `yes`: Infanterie im Bereich stirbt statt geschützt zu werden (wie in RA2). Standard `no`.
- Nur Objekte am Boden; fliegende Flugzeuge sind nicht betroffen.
- Ton: `[AudioVisual] IronCurtainSound=` einmal am Ziel. Optisch zusätzlich `SW.Animation=`.
- Einfärbung: `[AudioVisual] IronCurtainTint=Rot,Grün,Blau` in Prozent (0–200, Standard `100,100,100` = keine Einfärbung), z.B. `IronCurtainTint=160,60,60` für Rot wie in RA2. Gilt für alle Iron-Curtain-Effekte (auch Trigger-Aktion 136), für SHP- und Voxel-Objekte, auch mit eigener `Palette=`; das Pulsieren läuft zusätzlich. Während eines Ionensturms werden beide Tönungen kombiniert. Nicht eingefärbt werden Gebäude mit `TerrainPalette=yes` und Gebäude-Animationen.
- KI: legt den Iron Curtain auf die größte Gruppe eigener Einheiten/Gebäude (mindestens 2 Objekte im Bereich).
- Zielwahl (wie YR, gilt für alle Iron-Curtain-Effekte): Gegner unter dem Iron Curtain werden nie selbstständig als Ziel gewählt (`TechnoClass::Evaluate_Object`), auch nicht von Einheiten menschlicher Spieler. Computer-Gegner, die ein Objekt bereits angreifen, brechen den Angriff ab, sobald es geschützt wird, und suchen sich ein neues Ziel. Ausdrückliche Angriffsbefehle eines Spielers funktionieren weiter.
- Unabhängig vom bisherigen KI-Iron-Curtain (`IronCurtains=`, `IronCurtainPriorityTarget=`) – dessen Ladezeit wird nicht verbraucht.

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

Prüfpunkte:
1. Auf eigene Panzer → sie leuchten pulsierend und nehmen keinen Schaden, bis die Zeit abläuft. Mit `IronCurtainTint=` zusätzlich eingefärbt – auch Voxel-Fahrzeuge mit Turm.
2. Großes Gebäude am Rand des Bereichs → ebenfalls geschützt.
3. `SW.AffectsHouse=owner` → gegnerische Einheiten im Bereich bleiben verwundbar.
4. `IronCurtain.KillInfantry=yes` → Infanterie im Bereich stirbt.
5. KI-Einheiten greifen einen Panzer an, dann Iron Curtain darauf → sie lassen ab und suchen sich andere Ziele; eigene Einheiten auf Wache feuern nicht auf geschützte Gegner.
6. Speichern/Laden während der Effekt läuft (Timer liegt bei der Einheit und wird mitgespeichert).

### `Type=LightningStorm`

Wettersturm aus RA2: Nach `Lightning.Deferment=` Frames zieht über dem Ziel für `Lightning.Duration=` Frames ein Sturm auf. Alle `Lightning.HitDelay=` Frames schlägt ein Blitz genau ins Ziel, alle `Lightning.ScatterDelay=` Frames einer in eine zufällige Zelle im Umkreis `SW.Range=`. Jeder Einschlag beginnt mit einer Wolke; nach `Lightning.StrikeDelay=` Frames folgen Blitz, Explosion, Ton und Schaden.

| Schlüssel | Standard | Bedeutung |
|---|---|---|
| `SW.Range=` | 10 | Radius der zufälligen Einschläge in Zellen (RA2 `LightningCellSpread=`). |
| `Lightning.Deferment=` | 0 | Frames bis der Sturm beginnt (RA2: 250). |
| `Lightning.Duration=` | 180 | Dauer des Sturms in Frames. |
| `Lightning.HitDelay=` | 10 | Frames zwischen zwei Einschlägen genau im Ziel; 0 = keine. |
| `Lightning.ScatterDelay=` | 5 | Frames zwischen zwei zufälligen Einschlägen; 0 = keine. |
| `Lightning.Separation=` | 3 | Mindestabstand in Zellen eines zufälligen Einschlags zu den Wolken, die gerade stehen. |
| `Lightning.Damage=` | 250 | Schaden je Einschlag. |
| `Lightning.Warhead=` | `[CombatDamage] IonCannonWarhead=` | Sprengkopf je Einschlag (Flächenschaden über `CellSpread=` des Sprengkopfs). |
| `Lightning.StrikeDelay=` | 20 | Frames von der Wolke bis zum Blitz. |
| `Lightning.CloudHeight=` | 0 | Höhe der Wolken-Animation in Leptons über dem Boden. |
| `Lightning.Clouds=` | – | Wolken-Animationen (Liste, eine zufällig). |
| `Lightning.Bolts=` | – | Blitz-Animationen (Liste, eine zufällig). |
| `Lightning.Explosions=` | – | Explosions-Animationen (Liste); leer = Explosion des Sprengkopfs (`AnimList=`). |
| `Lightning.Sounds=` | – | Töne je Einschlag (Liste, einer zufällig). |
| `Lightning.DrawBolt=` | no | `yes`: Blitz als gezackte Laserlinie zeichnen wie beim TS-Ion-Storm (keine Grafikdatei nötig). Zusätzlich oder statt `Lightning.Bolts=`. |
| `Lightning.BoltColor1=` | 240,240,255 | Innenfarbe des gezeichneten Blitzes (R,G,B). |
| `Lightning.BoltColor2=` | 230,230,240 | Außenfarbe. |
| `Lightning.BoltColor3=` | 0,0,0 | Farbe des äußeren Schimmers (0,0,0 = keiner). |
| `Lightning.BoltDuration=` | 10 | Frames, die der gezeichnete Blitz sichtbar bleibt (flackert). |
| `Lightning.BoltHeight=` | 20800 | Höhe in Leptons über dem Boden, bis zu der der Blitz reicht (TS: 200 Höhenstufen). |
| `Lightning.Darkness=` | 0 | Abdunklung des Sturmgebiets als Lichtwert (wie `LightIntensity=`, z.B. `0.4`); 0 = aus. Über eine negative Lichtquelle der TS-Beleuchtung. |
| `Lightning.DarknessFadeIn=` | 60 | Frames, in denen es ab dem Abfeuern dunkel wird (läuft während `Lightning.Deferment=`). |
| `Lightning.DarknessFadeOut=` | 60 | Frames, in denen es nach dem Sturm wieder hell wird. |
| `Lightning.DarknessRange=` | 0 | Radius der Abdunklung in Zellen; 0 = `SW.Range=` + 2. |
| `Lightning.DarknessTint=` | 0,0,0 | Farbverschiebung im abgedunkelten Gebiet (R,G,B wie `LightRedTint=` usw., negativ nimmt Farbe weg), z.B. `-0.1,-0.1,0.05` für einen bläulichen Sturm. 0,0,0 = nur dunkler. Blendet mit der Abdunklung ein und aus. |
| `Lightning.CloudDelay=` | 0 | Zusätzliche Wolken ohne Einschlag: alle so viele Frames vom Abfeuern bis zum Sturmende; 0 = keine. |
| `Lightning.CloudCount=` | 1 | So viele zusätzliche Wolken je Mal an zufälligen Zellen in `SW.Range=` (max. 32). |

- Animationen bekommen das feuernde Haus als Besitzer (`AltPalette=yes` → Hausfarbe).
- Pro Superwaffe läuft höchstens ein Sturm gleichzeitig; das Ziel muss im sichtbaren Kartenbereich liegen.
- Zufall über den synchronen Spiel-Zufallsgenerator → im Mehrspieler auf allen Clients gleich.
- KI: zielt auf das gegnerische Gebäude mit den meisten gegnerischen Objekten im Umkreis von 4 Zellen.
- Der Sturm läuft weiter, wenn das Wetterkontrollgerät zerstört wird.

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
Lightning.DrawBolt=yes         ; Blitze wie beim Ion Storm
Lightning.Darkness=0.4
Lightning.DarknessFadeIn=60
Lightning.DarknessFadeOut=60
Lightning.CloudDelay=10
Lightning.CloudCount=2
;Lightning.Bolts=              ; oder/zusätzlich eigene Blitz-Grafiken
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

Prüfpunkte:
1. Auf eine gegnerische Basis → 12 Sekunden lang Einschläge im Ziel und verteilt im Umkreis, Schaden an Einheiten und Gebäuden.
2. `Lightning.Deferment=100` → der Sturm beginnt erst nach etwa 7 Sekunden.
3. Wolke/Blitz-Grafiken eintragen, `Lightning.CloudHeight=` und `Lightning.StrikeDelay=` anpassen, bis die Wolke über dem Einschlag steht und der Blitz nach ihr kommt.
4. Speichern/Laden mitten im Sturm → der Sturm läuft weiter.
5. `Lightning.DrawBolt=yes` ohne `Lightning.Bolts=` → gezackte, flackernde Blitze wie beim Ion Storm; `Lightning.BoltColor1/2=` ändern → andere Farbe.
6. `Lightning.Darkness=0.4` → das Gebiet wird beim Abfeuern langsam dunkel und nach dem Sturm langsam wieder hell, ohne vorher aufzuleuchten; Speichern/Laden mitten im Sturm → die Abdunklung ist danach wieder da.
7. `Lightning.CloudDelay=10`, `Lightning.CloudCount=2` → deutlich mehr Wolken über dem Gebiet, schon während der Abdunklung.

### `Type=GeneticMutator`

Verwandelt die Infanterie im Bereich um das Ziel in einen anderen Infanterietyp (Genetic Mutator aus Yuri's Revenge). Die alte Infanterie verschwindet ohne Tod (kein Todesanimation, kein Abschuss), die neue steht an derselben Stelle mit derselben Blickrichtung.

| Schlüssel | Standard | Bedeutung |
|---|---|---|
| `SW.Range=` | 1.5 | Radius in Zellen (= 3×3 Zellen wie in YR). |
| `Mutate.Into=` | – | Infanterietyp(en), die entstehen (Pflicht; fehlt er, passiert nichts und es gibt eine Warnung im Log). Liste möglich, z.B. `MUTANT,MWMN,MUTANT3`: jede Infanterie wird zufällig zu einem davon (synchroner Zufall, im Mehrspieler auf allen Rechnern gleich). Einen Typ mehrfach eintragen = höhere Wahrscheinlichkeit. |
| `Mutate.KeepOwner=` | no | `no`: die neue Infanterie gehört dem feuernden Haus (wie YR). `yes`: sie behält das Haus des Opfers. |
| `SW.AffectsHouse=` | all | wessen Infanterie: `all`, `owner`, `allies` (mit eigenem Haus), `enemies`. |
| `Mutate.IgnoreCyborg=` | no | `yes`: Cyborgs (`Cyborg=yes`) bleiben unverändert. |
| `Mutate.Ignore=` | – | Liste von Infanterietypen, die nicht verwandelt werden. |
| `Mutate.Animation=` | – | Animation an jeder verwandelten Infanterie (Besitzer = neues Haus). |
| `Mutate.Damage=` | 0 | Schaden an allem außer Infanterie im Bereich (Fahrzeuge, Gebäude); 0 = keiner (wie YR mit `MutateExplosion=no`). Gilt auch für `SW.AffectsHouse=`. |
| `Mutate.Warhead=` | `[CombatDamage] C4Warhead=` | Sprengkopf für `Mutate.Damage=` (Panzerungs-Werte `Verses=` zählen). |

- Mehrere Soldaten in einer Zelle werden alle verwandelt: Erst kommen alle Opfer vom Feld, dann werden die neuen gesetzt. Bleibt in der Zelle Infanterie eines anderen Hauses stehen (z.B. über `Mutate.Ignore=`), wird die neue Infanterie zunächst für das Haus des Opfers gesetzt und dann übergeben.
- Nur Infanterie am Boden; Infanterie in Gebäuden oder Transportern ist nicht betroffen. Infanterie, die schon einer der `Mutate.Into=`-Typen ist, bleibt unverändert.
- Ton/Effekt am Ziel über `SW.Animation=` (wie bei den anderen Typen).
- KI: zielt auf die größte Gruppe gegnerischer Infanterie, die sie verwandeln kann (mindestens 3 im Bereich).

Test (`MUTANT` durch einen vorhandenen Infanterietyp ersetzen, falls nötig):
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
Mutate.Damage=0               ; z.B. 100 für Schaden an Fahrzeugen
;Mutate.Warhead=
IsPowered=true
RechargeTime=1
SidebarImage=IonIcon
ShowTimer=yes

[GAHPAD]
SuperWeapon2=GeneticMutatorSpecial
```

Prüfpunkte:
1. Auf eine Gruppe gegnerischer Infanterie → sie wird zu `MUTANT` und gehört dir; Einheiten am Rand des 3×3-Bereichs bleiben, wie sie sind.
   Mit `Mutate.Into=MUTANT,MWMN` → gemischt, jede Infanterie zufällig zu einem der beiden.
2. `Mutate.KeepOwner=yes` → die Mutanten bleiben beim Gegner.
3. `Mutate.IgnoreCyborg=yes` → Cyborgs im Bereich bleiben unverändert; `Mutate.Ignore=E1` → E1 bleibt.
4. `SW.AffectsHouse=enemies` → eigene Infanterie im Bereich bleibt.
5. Speichern/Laden danach → die Mutanten sind normale Einheiten und bleiben erhalten.
6. Mehrere Soldaten in einer Zelle → alle werden verwandelt (im Log `GeneticMutator: x of y infantry mutated.`).
7. `Mutate.Damage=100` → Fahrzeuge und Gebäude im Bereich nehmen Schaden, Infanterie wird nur verwandelt.

### `Type=ForceShield`

Schützt die eigenen Gebäude im Bereich um das Ziel kurz vor jedem Schaden (Force Shield aus Yuri's Revenge). Danach fällt beim Besitzer für eine Zeit der Strom aus. Nutzt den Schutz des Iron Curtain (kein Schaden, Pulsieren, Gegner wählen geschützte Objekte nicht als Ziel), aber mit eigener Einfärbung.

| Schlüssel | Standard | Bedeutung |
|---|---|---|
| `SW.Range=` | 4 | Radius in Zellen. Gebäude zählen, wenn eine ihrer Zellen im Bereich liegt. |
| `ForceShield.Duration=` | 300 | Schutzdauer in Frames (YR `ForceShieldDuration=`). |
| `ForceShield.PowerOutage=` | 1000 | Stromausfall des Besitzers in Frames, beginnt sofort (YR `ForceShieldBlackoutDuration=`); 0 = keiner. |
| `ForceShield.Units=` | no | `yes`: auch Einheiten im Bereich schützen (YR: nur Gebäude). |
| `ForceShield.Allies=` | no | `yes`: auch Gebäude (und mit `ForceShield.Units=yes` Einheiten) von Verbündeten schützen. |
| `ForceShield.Animation=` | – | Animation an jedem geschützten Objekt (YR `ForceShieldInvokeAnim=`). Eine einzelne Hauptanimation an der Zielzelle über das allgemeine `SW.Animation=` (mit `SW.AnimationHeight=`, `SW.AnimationVisibility=`). |
| `ForceShield.Sound=` | – | Ton am Ziel. |

- Einfärbung: `[AudioVisual] ForceShieldTint=Rot,Grün,Blau` in Prozent (0–200) wie `IronCurtainTint=`, z.B. `ForceShieldTint=60,60,170` für Blau. Ohne Angabe gilt `IronCurtainTint=`.
- Stromausfall: Solange er läuft, liefern alle Kraftwerke des Hauses 0 Strom, auch neu gebaute. Danach wird der Strom neu berechnet. Ein weiterer Force Shield verlängert den Ausfall, verkürzt ihn aber nie. Der Ausfall läuft weiter, wenn das Gebäude der Superwaffe zerstört wird.
- Ein länger laufender Iron Curtain wird durch den Force Shield nicht verkürzt.
- KI: schützt den Bereich mit den meisten eigenen Gebäuden, die gerade angegriffen werden (mindestens 2, oder ein einzelnes mit höchstens halber Gesundheit). Während ihres Stromausfalls feuert sie keinen weiteren Force Shield.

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

`IsPowered=false`, damit die Superwaffe trotz des eigenen Stromausfalls weiter auflädt.

Prüfpunkte:
1. Auf die eigene Basis → die Gebäude im Kreis werden blau, pulsieren und nehmen etwa 20 Sekunden keinen Schaden; Einheiten im Bereich bleiben verwundbar.
2. Gleichzeitig fällt der Strom aus (Stromanzeige 0, Radar und strombetriebene Verteidigung aus) und kommt nach etwa 67 Sekunden zurück.
3. Während des Ausfalls ein Kraftwerk bauen → es liefert erst nach dem Ausfall Strom.
4. `ForceShield.Units=yes` → auch Einheiten werden geschützt; `ForceShield.Allies=yes` → auch Gebäude von Verbündeten.
5. Speichern/Laden während Schutz und Ausfall → beides läuft weiter und endet richtig.
6. KI-Gegner mit der Superwaffe angreifen → er schützt die angegriffenen Gebäude.

### `Type=PsychicDominator`

Übernimmt alle Einheiten im Bereich um das Ziel dauerhaft (Psychic Dominator aus Yuri's Revenge). Optional nimmt vorher alles im Bereich Schaden; was dabei stirbt, wird nicht übernommen. Übernommene Einheiten behalten Gesundheit und Veteranenstatus.

| Schlüssel | Standard | Bedeutung |
|---|---|---|
| `SW.Range=` | 3 | Radius in Zellen. Gebäude zählen, wenn eine ihrer Zellen im Bereich liegt. |
| `SW.AffectsHouse=` | all | wen Schaden und Übernahme treffen: `all`, `owner`, `allies`, `enemies`. Eigene Objekte werden nie „übernommen“, nehmen bei `all` aber Schaden. |
| `Dominator.Delay=` | 0 | Frames vom Abfeuern bis zur Wirkung (Zeit für `Dominator.FirstAnim=`). |
| `Dominator.FirstAnim=` | – | Animation beim Abfeuern über dem Ziel. |
| `Dominator.FirstAnimHeight=` | 0 | Höhe dieser Animation in Leptons über dem Boden. |
| `Dominator.SecondAnim=` | – | Animation am Ziel, wenn die Wirkung eintritt. |
| `Dominator.Ripple=` | yes | Wellen-Effekt der Ionenkanone am Ziel, wenn die Wirkung eintritt – nur die Welle, ohne Einschlag und Schaden der Ionenkanone. Wie bei der Ionenkanone wackeln Fahrzeuge in der Welle und Einheiten können kurz ausweichen. |
| `Dominator.Damage=` | 0 | Schaden an allem im Bereich; 0 = keiner. |
| `Dominator.Warhead=` | `[CombatDamage] C4Warhead=` | Sprengkopf für `Dominator.Damage=`. |
| `Dominator.Capture=` | yes | `no`: nur Schaden, keine Übernahme. |
| `Dominator.CaptureBuildings=` | no | `yes`: auch Gebäude übernehmen (YR: nur Einheiten und Infanterie). |

- Neuer Schlüssel am Technotyp: `ImmuneToPsionics=yes` – wird vom Psychic Dominator nicht übernommen (wie in YR); Schaden nimmt er trotzdem.
- Fliegende Flugzeuge sind nicht betroffen.
- Übernommene Objekte wechseln über `TechnoClass::Captured` den Besitzer, wie bei der Trigger-Aktion „Change House“.
- KI: zielt auf die größte Gruppe gegnerischer Objekte, die sie übernehmen kann (mindestens 3 im Bereich).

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

Prüfpunkte:
1. Auf eine Gruppe gegnerischer Einheiten → nach 2 Sekunden Welleneffekt, alle nehmen Schaden und gehören danach dir (Hausfarbe wechselt, sie lassen sich steuern).
2. Gebäude im Bereich nehmen Schaden, bleiben aber beim Gegner; mit `Dominator.CaptureBuildings=yes` werden auch sie übernommen.
3. Einen Einheitentyp mit `ImmuneToPsionics=yes` in den Bereich stellen → er bleibt beim Gegner.
4. `Dominator.Capture=no` → nur Schaden.
5. Speichern/Laden während `Dominator.Delay=` läuft → die Wirkung tritt nach dem Laden ein.

### `Type=ChronoSphere`

Chronosphäre aus Red Alert 2 mit zwei Klicks derselben Superwaffe: Der erste Klick wählt den Bereich, dessen Einheiten teleportiert werden; danach ist der Spieler sofort im Zielmodus und wählt mit dem zweiten Klick das Ziel. Erst dieser zweite Klick verbraucht die Ladung. Bricht der Spieler nach dem ersten Klick ab (Rechtsklick, anderer Befehl, Sidebar-Icon erneut anklicken), wird der gewählte Bereich vergessen, die Ladung bleibt und die Chronosphäre kann sofort neu eingesetzt werden. Es gibt kein zweites Sidebar-Icon.

| Schlüssel | Standard | Bedeutung |
|---|---|---|
| `SW.Range=` | 1.5 | Radius des Bereichs in Zellen (= 3×3 Zellen wie in RA2). Der Kreis erscheint bei beiden Klicks. |
| `SW.AffectsHouse=` | all | wessen Einheiten mitreisen: `all` (wie RA2, auch Gegner), `owner`, `allies`, `enemies`. |
| `Chrono.KillInfantry=` | yes | `yes`: Infanterie im Bereich stirbt (wie RA2). `no`: sie reist mit. |
| `Chrono.KillUnwarpable=` | yes | `yes`: Einheiten, deren Zielzelle sie nicht tragen kann, werden wie in RA2 trotzdem dorthin versetzt: Fahrzeuge im Wasser versinken, alles andere (Infanterie im Wasser, Schiffe an Land, Klippen) wird zerstört. `no`: sie bleiben, wo sie waren. |
| `Chrono.PlacementAnim=` | – | läuft am gewählten Bereich, solange das Ziel gewählt wird (RA2: `CHRONOAR`). Sollte eine Schleife haben (`LoopStart=`, `LoopEnd=`, `LoopCount=-1`); endet sie trotzdem, startet sie neu. Verschwindet beim Abfeuern und beim Abbruch. |
| `Chrono.BlastAnim=` | – | spielt beim Abfeuern am Bereich (RA2: `CHRONOFD`), die Ausblende-Animation. |
| `Chrono.BlastDestAnim=` | – | spielt beim Abfeuern am Ziel (RA2: `CHRONOTG`). |
| `Chrono.WarpOutAnim=` | – | Animation je Einheit, wo sie verschwindet (RA2: `WARPOUT`). |
| `Chrono.WarpInAnim=` | – | Animation je Einheit, wo sie ankommt (RA2: `WARPIN`). |
| `Chrono.SinkAnim=` | letzter Eintrag von `SplashList=` | Spritzer, wo ein Fahrzeug im Wasser ankommt und versinkt. |

- Mitreisende sind Fahrzeuge (und mit `Chrono.KillInfantry=no` Infanterie) am Boden; Gebäude und fliegende Flugzeuge nicht.
- Jede Einheit landet mit demselben Abstand zur Zielzelle wie vorher zur Quellzelle. Ist die Zelle nur besetzt, sucht sie die nächste freie Zelle (bis 2 Zellen). Steht dort ein Gebäude oder liegt sie außerhalb der Karte, bleibt die Einheit am Ursprung und stirbt bei `Chrono.KillUnwarpable=yes`.
- Die Einheiten werden wie in RA2 nicht in Limbo geschickt, sondern von der Karte gehoben, versetzt und wieder abgesetzt (`Mark`). `Unlimbo` würde Zellen verweigern, die die Einheit nicht befahren kann. Danach prüft der Code wie RA2s `TeleportLocomotionClass::Check_Landing` die Zielzelle.
- Versinken nutzt die TS-eigene Mechanik von brechendem Eis: das Fahrzeug sinkt ab und verschwindet. Wie schnell, regelt `[AudioVisual] SinkingSpeed=` (Faktor, Standard 1.0 = Original, ca. 3 Sekunden; 0.5 = halb so schnell, also doppelt so lange; 0.33 ≈ 9 Sekunden). Auch das Kippen nach vorne (bis 45°, im Original nach etwa 1,7 Sekunden) wird mit demselben Faktor verlangsamt, damit das Heck nicht über dem Wasser schwebt. Gilt für alle sinkenden Fahrzeuge, auch auf brechendem Eis.
- Teleportierte Einheiten behalten Gesundheit, Veteranenstatus, Fracht und Blickrichtung, verlieren ihr Ziel und gehen auf Wache.
- `SW.Animation=` spielt bei jedem der beiden Klicks an der angeklickten Zelle; für RA2-Optik besser die `Chrono.*Anim=`-Schlüssel nutzen.
- Die KI setzt die Chronosphäre nicht ein.
- Mehrspieler: Der gewählte Bereich ist Spielzustand. Den Abbruch erkennt nur der Rechner des Spielers; er schickt ihn als Ereignis (`EVENT_SPECIAL_PLACE` ohne Zelle) an alle.

Test (Animationen aus RA2/YR, falls vorhanden – sonst die Zeilen auskommentieren):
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

`art.ini` für die Platzierungs-Animation (wie YR):
```ini
[CHRONOAR]
Rate=300
LoopStart=11
LoopEnd=17
LoopCount=-1
StartSound=ChronosphereSelect
```

Prüfpunkte:
1. Ersten Klick auf eigene Panzer → `Chrono.PlacementAnim=` läuft dort, die Chronosphäre lädt **nicht** neu, Zielmodus ist aktiv. Ziel anklicken → Platzierungs-Animation weg, `Chrono.BlastAnim=`/`Chrono.BlastDestAnim=` spielen, die Panzer erscheinen in gleicher Anordnung am Ziel, die Chronosphäre lädt neu.
2. Nach dem ersten Klick Rechtsklick → Platzierungs-Animation verschwindet, die Chronosphäre ist weiter bereit und kann sofort neu eingesetzt werden.
3. Panzer auf Wasser teleportieren → sie erscheinen auf dem Wasser (Spritzer) und versinken. Mit `Chrono.KillUnwarpable=no` bleiben sie stehen.
4. Schiffe an Land teleportieren → sie erscheinen dort und explodieren.
5. Gegnerische Panzer mitnehmen (`SW.AffectsHouse=all`), z.B. ins eigene Abwehrfeuer.
6. Zielbereich überlappt den Quellbereich (kurzer Sprung) → alle Einheiten kommen an.
7. Bauhof der Chronosphäre zerstören/verkaufen, während das Ziel gewählt wird → Platzierungs-Animation verschwindet, Zielmodus endet.
8. Speichern/Laden zwischen den beiden Klicks → nach dem Laden ist der Zielmodus weg, der Bereich wird verworfen und die Chronosphäre ist weiter bereit.

### `Type=VeinBloom`

Lässt um das Ziel ein Feld aus Tiberian-Sun-Veins wachsen, Ring für Ring von der Mitte bis `SW.Range=`. Das Feld bleibt `Veins.Duration=` Frames liegen und zieht sich dann von außen nach innen zurück. Es gibt kein Veinhole-Monster: Die Veins greifen mit der Vein-Logik des Spiels an (Animation `[General] VeinAttack=`, jeden zweiten Frame Schaden an allem, was in einer massiven Vein-Zelle steht).

| Schlüssel | Standard | Bedeutung |
|---|---|---|
| `SW.Range=` | 3 | Radius des Felds in Zellen. |
| `Veins.GrowDelay=` | 3 | Frames pro Ring beim Wachsen; 0 = das ganze Feld sofort. |
| `Veins.Duration=` | 900 | Frames, die das fertige Feld liegen bleibt (900 = ca. 1 Minute bei normaler Spielgeschwindigkeit). |
| `Veins.ShrinkDelay=` | 3 | Frames pro Ring beim Zurückziehen von außen nach innen; 0 = alles auf einmal. |
| `Veins.OnBuildings=` | no | `yes`: Veins wachsen auch unter Gebäuden und greifen sie an. `no`: Zellen mit Gebäuden bleiben frei. |
| `Veins.Damage=` | -1 | Schaden pro Treffer in diesem Feld; -1 = `[General] VeinDamage=`. |
| `Veins.Warhead=` | `[CombatDamage] VeinholeWarhead=` | Sprengkopf der Treffer in diesem Feld. |
| `SW.AffectsHouse=` | all | wen das Feld angreift: `all`, `owner`, `allies` (mit eigenem Haus), `enemies`. Verschonte Einheiten sehen die Angriffs-Animation, nehmen aber keinen Schaden. |
| `Veins.ImpactAnim=` | – | spielt beim Start des Felds in der Mitte, z.B. ein Erdausbruch. Bei Raketen-Start erst beim Einschlag. |
| `Veins.CoreAnim=` | – | Vein-Kern in der Mitte, solange das Feld existiert. Sollte eine Schleife haben (`LoopStart=`, `LoopEnd=`, `LoopCount=-1`); endet sie trotzdem, startet sie neu. |
| `Veins.CoreEndAnim=` | – | spielt in der Mitte, wenn das Feld ganz verschwunden ist (der Kern stirbt). |
| `WeaponType=` | – | Original-Schlüssel der Superwaffe. Gesetzt → das Feld kommt per Rakete von der Rampe: das Gebäude des Besitzers, das die Superwaffe gewährt (`SuperWeapon=`/`SuperWeapon2=`). Projektil, Sprengkopf und Schaden des Einschlags kommen aus der Waffe. Ohne Rampe startet das Feld direkt am Ziel. |
| `Veins.LaunchAnim=` | – | spielt an der Rampe beim Abfeuern (Rauch, Klappe). |
| `Veins.LaunchDelay=` | 0 | Frames zwischen `Veins.LaunchAnim=` und dem Start der Rakete. |
| `Veins.LaunchAngle=` | 70 | Abschusswinkel der Rakete in Grad (20–85). Steiler = höherer Bogen und längerer Flug. |
| `Veins.Monster=` | no | `yes`: Beim Start des Felds bricht in der Mitte ein Veinhole-Monster aus dem Boden, wenn das Spiel dort eines zulässt (siehe unten). Sonst wächst nur das normale Feld. |
| `Veins.MonsterDuration=` | 0 | Frames ab dem Ausbruch, nach denen das Monster stirbt, unabhängig davon, was das Ring-Feld gerade tut. Danach ziehen sich seine Veins wie bei einem zerstörten Monster zurück. 0 = es bleibt, bis es zerstört wird; dann hält es auch das Feld am Leben, das es mit seinen Veins versorgt. |
| `Veins.Field=` | yes | `no`: Ist das Monster entstanden, wächst kein eigenes Ring-Feld, nur die Veins des Monsters. Konnte kein Monster entstehen, wächst das Feld trotzdem. |
| `Veins.MonsterPrepare=` | no | `yes`: Das Gelände wird für das Monster angepasst. Tiberium, Veins und Weeds auf der 3×3-Fläche werden entfernt, Straße/Pflaster und raues Gelände werden akzeptiert. Hänge und unebenes Gelände werden mit der Krater-Verformung des Spiels eingeebnet (Rampen zur Umgebung). Auf der untersten Ebene wird die Fläche angehoben, sodass die Grube einen Rand bekommt. Nicht möglich bei Wasser, Fels, Strand, Eis, Schienen, Tunnel, Klippen sowie Gebäuden, Brücken oder Overlays direkt daneben. Scheitert es, kommen entfernte Overlays zurück; bereits eingeebnetes Gelände bleibt eingeebnet. |
| `Veins.MonsterBuildings=` | yes | `yes`: Gebäude auf der 3×3-Fläche, die `SW.AffectsHouse=` trifft, werden beim Ausbruch zerstört wie Einheiten (ganz, auch wenn sie nur teilweise auf der Fläche stehen). Ein verschontes Gebäude verhindert das Monster. `no`: Jedes Gebäude verhindert das Monster. Mit `Veins.MonsterPrepare=yes` wird der Rest der Fläche auf die Höhe des Gebäudes gebracht: Die Verformung des Spiels lässt Zellen mit Gebäude nicht los, und das Gebäude steht beim Einebnen noch. Lässt sich die Fläche so nicht einebnen (z. B. Gebäude auf der untersten Ebene, wo angehoben werden muss), werden die Gebäude sofort zerstört und das Monster wartet: Sobald sie von der Fläche verschwunden sind, wird neu eingeebnet und das Monster bricht aus (höchstens 450 Frames Wartezeit). Währenddessen wächst das normale Feld, auch bei `Veins.Field=no`; `Veins.MonsterDuration=` zählt erst ab dem Ausbruch. |

- **Herkunft:** Ohne `WeaponType=` reißt der Boden am Ziel auf (`Veins.ImpactAnim=`) und die Veins wachsen aus dem Kern (`Veins.CoreAnim=`). Mit `WeaponType=` fliegt die Rakete in einem berechneten ballistischen Bogen von der Rampe genau ins Ziel (Abschusswinkel `Veins.LaunchAngle=`). Das Projektil muss ballistisch sein: `ROT=0` (bzw. nicht gesetzt) und `Arcing=yes`. Ein Projektil mit `ROT=` (z.B. `ChemMissile`) lenkt selbst, verschwindet dabei nach kurzer Zeit und landet nicht zuverlässig. Ohne `Arcing=yes` steigt die Rakete nur senkrecht auf und fällt auf die Rampe zurück. In beiden Fällen steht eine Warnung im Log. Das Feld entsteht dort, wo die Rakete explodiert. Wird die Rampe während `Veins.LaunchDelay=` zerstört oder geht die Rakete verloren, entsteht kein Feld; die Ladung ist verbraucht.
- `SW.Animation=` spielt wie bei allen Typen sofort beim Abfeuern am Ziel; mit Rakete daher besser leer lassen und `Veins.ImpactAnim=` nutzen.
- `Veins.Damage=`, `Veins.Warhead=` und `SW.AffectsHouse=` gelten nur für Veins dieses Felds. Veins der Karte und des Veinhole-Monsters behalten `VeinDamage=` und `VeinholeWarhead=`.
- Wo Veins wachsen, entscheidet das Spiel wie beim Veinhole-Monster: nicht auf Wasser, Fels, Eis und Strand, nicht neben solchem Gelände, nicht auf oder neben anderen Overlays (Tiberium, Mauern, Brücken) und nicht auf steilen Hängen. Das Feld ist deshalb oft unregelmäßig. Auf flachen Hängen entstehen Hang-Veins ohne Schaden.
- Zellen, die schon massive Veins hatten (Karte, Veinhole-Monster, ein anderes Feld), gehören nicht zum Feld und bleiben beim Zurückziehen liegen.
- Veins sind Gelände `Weeds` (`[Weeds]` in der rules.ini): langsamer befahrbar, für Schiffe gesperrt, nicht bebaubar.
- Ein Weed Eater kann das Feld abernten; abgeerntete Zellen werden beim Zurückziehen übersprungen.
- Lädt die Superwaffe schneller nach, als ein Feld liegen bleibt, laufen mehrere Felder gleichzeitig.
- Abschüsse durch die Veins zählen für niemanden (wie bei normalen Veins).
- Ton/Effekt am Ziel über `SW.Animation=` (wie bei den anderen Typen).
- KI: zielt wie bei Multi Missile und Chemical Missile auf das gegnerische Gebäude mit der höchsten Bedrohung (getarnte Gebäude zufällig bewertet).
- **Sound:** Der `Report=` der Waffe spielt beim Raketenstart an der Rampe. Alle weiteren Sounds hängen an den Animationen: `Report=` in der art.ini, `StartSound=`/`ExpireSound=` in der rules.ini.
- **Veinhole-Monster (`Veins.Monster=yes`):** Das Monster entsteht wie beim Laden einer Karte, mit der Prüfung des Spiels (`VeinholeMonsterClass::Can_Monster_Go_Here`). Es braucht eine 3×3-Fläche um die Einschlagzelle, die
  - ganz aus Gelände `Clear` besteht: **kein Pflaster/Straße, kein Wasser, kein Strand, kein Fels, kein Tiberium, keine Veins, kein raues Gelände** (mit `Veins.MonsterPrepare=yes` auch Straße, raues Gelände, Tiberium, Veins und Weeds),
  - flach ist (keine Rampen, alle Zellen auf gleicher Höhe) und **nicht auf der untersten Höhenstufe** liegt (mit `Veins.MonsterPrepare=yes` wird beides hergestellt, wenn das Gelände es zulässt),
  - weniger als 3 Zellen von keinem anderen Monster entfernt ist,
  - mit dem 5×5-Umfeld ganz auf der Karte liegt,
  - keine Bäume, Mauern oder andere Overlays enthält (Gebäude siehe `Veins.MonsterBuildings=`) (mit `Veins.MonsterPrepare=yes` dürfen Tiberium, Veins und Weeds dort liegen).

  Fahrzeuge, Infanterie und (mit `Veins.MonsterBuildings=yes`) Gebäude, die `SW.AffectsHouse=` trifft, werden im 3×3 vom Ausbruch zerstört, mit vollem Schaden ohne Rücksicht auf die Panzerung. Steht dort etwas, das verschont wird, entsteht kein Monster. Scheitert eine Bedingung, ändert sich nichts am Boden: Es wächst nur das normale Feld (auch bei `Veins.Field=no`), und im Log steht `VeinBloom: ... no veinhole monster can go to X,Y (height H): <Grund>`.
- Beim Entstehen senkt das Spiel die 3×3-Fläche um eine Höhenstufe zu einer Grube ab, wie das Original es außerhalb des Kartenstarts tut. Das bleibt auch nach dem Tod des Monsters so. Wachstum und Rückzug des Monsters laufen über die globalen Werte `VeinholeGrowthRate=`, `VeinholeShrinkRate=` und `MaxVeinholeGrowth=`, die Stärke über `[VEINTREE] Strength=`. Das Monster gehört keinem Haus; seine Veins und Gaswolken treffen alle. Veins des Monsters zählen nicht zum Feld, `Veins.Damage=`/`Veins.Warhead=`/`SW.AffectsHouse=` gelten für sie nicht.
- Mit Monster bleibt `Veins.CoreAnim=` stehen, bis Feld und Monster weg sind; wird das Monster vorher zerstört, endet der Kern dann.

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
Veins.Damage=-1                ; z.B. 10 für mehr Schaden als normale Veins
;Veins.Warhead=
SW.AffectsHouse=enemies
;Veins.ImpactAnim=            ; z.B. ein Erdausbruch
;Veins.CoreAnim=              ; Vein-Kern mit Schleife
;Veins.CoreEndAnim=
;Veins.Monster=yes            ; Veinhole-Monster in der Mitte (wenn das Gelände es zulässt)
;Veins.MonsterDuration=900    ; 0 = bleibt, bis es zerstört wird
;Veins.Field=no               ; nur das Monster, kein Ring-Feld
;Veins.MonsterPrepare=yes    ; Tiberium/Pflaster/raues Gelände für das Monster räumen
;Veins.MonsterBuildings=no   ; Gebäude verhindern das Monster, statt zerstört zu werden
WeaponType=VeinLauncher       ; weglassen = kein Raketenstart, das Feld startet am Ziel
;Veins.LaunchAnim=
Veins.LaunchDelay=15
IsPowered=true
RechargeTime=1
SidebarImage=IonIcon
ShowTimer=yes

[GAHPAD]
SuperWeapon2=VeinBloomSpecial ; die Rampe (beim Test GAHPAD)

[Weapons]
; ... vorhandene Einträge, VeinLauncher anhängen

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
Image=MISLCHEM       ; oder eine eigene Grafik der Kapsel
```

Prüfpunkte:
1. Auf freies Gelände → die Veins wachsen sichtbar Ring für Ring, bleiben etwa eine Minute und ziehen sich dann von außen nach innen zurück; am Ende sind auch die dünnen Randstücke weg.
2. Auf gegnerische Fahrzeuge und Infanterie → sie werden sofort angegriffen; wer ins Feld fährt, ebenfalls.
3. `SW.AffectsHouse=enemies` → eigene Einheiten im Feld nehmen keinen Schaden.
4. `Veins.Damage=10` → Einheiten im Feld sterben schneller als auf normalen Veins der Karte, die normalen Veins schaden wie bisher.
5. Neben eine Basis → Zellen mit Gebäuden bleiben frei. Mit `Veins.OnBuildings=yes` wachsen Veins unter die Gebäude und beschädigen sie.
6. Feld über vorhandene Veins der Karte → nach dem Zurückziehen sind die Veins der Karte noch da.
7. Nahe Wasser, Klippen oder Tiberium → dort bleiben Lücken.
8. Speichern/Laden, während das Feld wächst oder liegt → danach läuft es normal weiter und verschwindet.
9. `Veins.GrowDelay=0`, `Veins.ShrinkDelay=0` → das Feld erscheint und verschwindet jeweils auf einmal.
10. Mit `WeaponType=VeinLauncher` → `Veins.LaunchAnim=` an der Rampe, nach `Veins.LaunchDelay=` fliegt die Rakete sichtbar im Bogen zum Ziel und explodiert dort; erst dann wachsen die Veins. `Veins.LaunchAngle=85` → fast senkrechter Start, hoher Bogen.
11. Rampe zerstören, bevor die Rakete startet → kein Feld.
12. Speichern/Laden, während die Rakete fliegt → nach dem Laden entsteht das Feld beim Einschlag.
13. `Veins.CoreAnim=`/`Veins.CoreEndAnim=` → der Kern läuft, bis das Feld weg ist, dann spielt die End-Animation.
14. `Report=` der VeinLauncher-Waffe → beim Raketenstart ist der Sound an der Rampe zu hören.
15. `Veins.Monster=yes` auf flaches, freies Gelände (nicht die unterste Ebene) → die Fläche sinkt zur Grube ab, das Monster erscheint, wächst und greift an. Gegnerische Einheiten auf der 3×3-Fläche sind zerstört.
16. `Veins.Monster=yes` auf Pflaster, Wasser, einen Hang, die unterste Ebene oder neben ein anderes Monster → kein Monster, keine Grube, nur das normale Feld; Hinweis im Log.
16a. `Veins.MonsterPrepare=yes` auf Pflaster, in ein Tiberiumfeld, auf einen Hang oder die unterste Ebene → Tiberium verschwindet, die Fläche wird eingeebnet (bzw. angehoben), die Grube entsteht, das Monster erscheint. Scheitert es, nennt das Log den Grund.
17. `Veins.MonsterDuration=900` → etwa eine Minute nach dem Ausbruch stirbt das Monster (Log: `veinhole monster at X,Y killed`), seine Veins ziehen sich zurück und das Ring-Feld schrumpft zu Ende. Mit `Veins.Field=no` wächst nur das Monster.
18. Monster vorher zerstören → seine Veins ziehen sich zurück, der Kern endet.
19. Speichern/Laden mit lebendem Monster → es wächst weiter und stirbt zur geplanten Zeit.
20. `[AudioVisual] VeinholeDeathAnim=` gesetzt → ein getötetes Monster (auch eines der Karte) spielt die Animation, wo es verschwindet.

#### Todes-Animation des Veinhole-Monsters

Gilt für jedes Veinhole-Monster, auch für die der Karte. In der `rules.ini`:

```ini
[AudioVisual]
VeinholeDeathAnim=VHDIE   ; none (Standard) = verschwindet ohne Animation wie im Original

[Animations]
; ... vorhandene Einträge, VHDIE anhängen

[VHDIE]                   ; in der art.ini
Theater=yes               ; wie VEINHOLE: eigene Grafik je Theater (VHDIE.TEM, VHDIE.SNO, ...)
AltPalette=yes            ; Einheiten-Palette, mit der auch das Monster gezeichnet wird
YDrawOffset=-49           ; das Monster wird 49 Pixel über seiner Zelle gezeichnet
Layer=ground
Rate=60
```

Die Animation startet in dem Moment, in dem das Spiel das Monster vom Feld nimmt (nach seinen eigenen Sterbe-Frames), auf seiner Zelle in Bodenhöhe. Gleichzeitig setzt das Spiel die Veins um die Grube; die Animation liegt darüber.

### `Type=EggDrop`

Wirft Infanterie in Kapseln („Eiern“) rund um das Ziel ab, wie das DropPod von Tiberian Sun, aber mit eigenen Einheiten, eigener Ei-Grafik und eigenen Effekten je Superwaffe. Das Ei ist das Projektil der Superwaffen-Waffe: Es erscheint hoch über seiner Zelle, fällt schräg vom oberen Bildschirmrand herunter und platzt beim Aufschlag; dort steht dann die Infanterie. Das originale DropPod (`Type=DropPod`) bleibt unverändert.

| Schlüssel | Standard | Bedeutung |
|---|---|---|
| `Pod.Types=` | – | mögliche Infanterie, durch Kommas getrennt. Jedes Ei zieht zufällig einen Eintrag; ein mehrfach eingetragener Typ wird entsprechend öfter gezogen. Nur Infanterie; andere Typen werden mit Warnung übersprungen. |
| `Pod.Minimum=` | 3 | kleinste Anzahl Eier pro Einsatz. |
| `Pod.Maximum=` | 5 | größte Anzahl Eier pro Einsatz; die Anzahl wird pro Einsatz zufällig dazwischen gewählt. |
| `SW.Range=` | 2 | Radius in Zellen, in dem die Eier landen. Das erste Ei landet genau auf dem Ziel, die übrigen auf zufälligen, möglichst verschiedenen Zellen im Radius. |
| `WeaponType=` | – | Pflicht. `Projectile=` der Waffe ist das Ei (Grafik über `Image=`), `Speed=` bestimmt die Fallgeschwindigkeit, `Damage=` und `Warhead=` den Schaden beim Aufschlag in der Landezelle (`Damage=0` = kein Schaden). `Report=` spielt dort, wo ein Ei am Himmel erscheint. |
| `SW.AffectsHouse=` | all | wen der Aufschlag-Schaden trifft: `all`, `owner`, `allies` (mit eigenem Haus), `enemies`. |
| `Pod.Height=` | 2000 | Starthöhe über dem Boden in Leptonen (256 = eine Zellbreite). |
| `Pod.Angle=` | 60 | Fallwinkel in Grad (20–90); 90 = senkrecht. Liegt der schräge Startpunkt außerhalb der Karte, fällt das Ei senkrecht. |
| `Pod.Delay=` | 5 | Frames zwischen zwei Eiern; 0 = alle gleichzeitig. |
| `Pod.AtmosphereEntry=` | `[AudioVisual] AtmosphereEntry=` | spielt dort, wo ein Ei am Himmel erscheint (Eintritt in die Atmosphäre). Nicht gesetzt = die Animation der DropPods; `none` = keine. |
| `Pod.ImpactAnim=` | – | spielt beim Aufschlag (das Ei platzt). |
| `Pod.MarkAnim=` | – | bleibt am Landepunkt liegen, z.B. Schalenreste. |
| `Pod.Veterancy=` | elite | Rang der Infanterie: `rookie`, `veteran`, `elite`. |

- Das Projektil muss ballistisch sein: `Arcing=yes` und kein `ROT=`, sonst steht eine Warnung im Log und das Ei landet nicht richtig.
- Das Projektil selbst macht keinen Schaden; der Sprengkopf der Waffe zeigt aber seine Explosions-Animation (`AnimList=`). Wer nur `Pod.ImpactAnim=` sehen will, nimmt einen Sprengkopf ohne `AnimList=`.
- Ist die Landezelle belegt oder unpassierbar, steigt die Infanterie in der nächsten freien Zelle aus. Gibt es keine, ist das Ei verloren (wie beim DropPod).
- Eigene Infanterie wartet nach der Landung auf Befehle; die Infanterie der KI geht auf die Jagd (`Hunt`).
- KI: wirft auf eine freie Zelle nahe dem Zentrum der gegnerischen Basis.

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
Pod.Types=E1,E1,E2,MEDIC       ; E1 doppelt = doppelt so oft
Pod.Minimum=3
Pod.Maximum=5
Pod.Height=2000
Pod.Angle=60
Pod.Delay=5
;Pod.AtmosphereEntry=         ; Standard: [AudioVisual] AtmosphereEntry=, none = keine
;Pod.ImpactAnim=              ; das Ei platzt
;Pod.MarkAnim=                ; Schalenreste, z.B. DROPPOD
Pod.Veterancy=elite
SW.AffectsHouse=enemies
IsPowered=true
RechargeTime=1
SidebarImage=PODSICON
ShowTimer=yes

[GAHPAD]
SuperWeapon2=EggDropSpecial   ; beim Test GAHPAD

[Weapons]
; ... vorhandene Einträge, EggDropper anhängen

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
Image=MISLCHEM       ; Ei-Grafik (SHP oder Voxel)
```

Prüfpunkte:
1. Ziel auf freies Gelände → 3 bis 5 Eier fallen nacheinander schräg von oben, platzen beim Aufschlag, auf jeder Landezelle steht ein Infanterist (Elite).
2. `Pod.Types=` mit verschiedenen Einträgen → bei mehreren Einsätzen tauchen alle Typen auf, doppelte Einträge häufiger.
3. Ziel mitten in gegnerische Infanterie mit `SW.AffectsHouse=enemies` → Gegner in der Landezelle nehmen Schaden, eigene Einheiten nicht.
4. Ziel auf ein Gebäude oder Wasser → die Infanterie steigt in der nächsten freien Zelle aus.
5. `Pod.Angle=90` → die Eier fallen senkrecht. `Pod.Delay=0` → alle gleichzeitig.
6. Speichern/Laden, während Eier fallen → nach dem Laden landen sie und die Infanterie erscheint.
7. Das normale DropPod (`Type=DropPod`) funktioniert unverändert.
8. Ohne `Pod.AtmosphereEntry=` → am Startpunkt jedes Eis spielt die Eintritts-Animation der DropPods. Mit eigener Animation → diese; mit `none` → keine.

### `Type=FiendSwarm`

Tiberium-Kreaturen graben sich rund um das Ziel aus dem Boden. Zuerst bebt die Erde (Bildschirm wackelt, optional mit Sound), dann spielt an jeder Austrittszelle nacheinander die DIG-Animation, und die Kreaturen kommen heraus. Jede Kreatur greift sofort den nächstgelegenen Gegner an und jagt danach weiter (`Hunt`), auch beim menschlichen Spieler.

| Schlüssel | Standard | Bedeutung |
|---|---|---|
| `Fiend.Types=` | – | Pflicht. Mögliche Kreaturen, durch Kommas getrennt, z.B. `DOGGIE,VISC_SML,VISC_LRG`. Jede Kreatur zieht zufällig einen Eintrag; ein mehrfach eingetragener Typ wird entsprechend öfter gezogen. Infanterie und Fahrzeuge; andere Typen werden mit Warnung übersprungen. |
| `Fiend.Minimum=` | 4 | kleinste Anzahl Kreaturen pro Einsatz. |
| `Fiend.Maximum=` | 6 | größte Anzahl Kreaturen pro Einsatz; die Anzahl wird pro Einsatz zufällig dazwischen gewählt. |
| `SW.Range=` | 3 | Radius in Zellen, aus dem die Kreaturen kommen. Jede bekommt eine zufällige, freie Zelle im Radius (kein Gebäude, keine Einheit, begehbar) mit grabbarem Untergrund. |
| `Fiend.QuakeDuration=` | 45 | Dauer des Bebens in Frames (15 ≈ 1 Sekunde); 0 = kein Beben, die Kreaturen graben sofort. |
| `Fiend.QuakeStrength=` | 4 | Stärke des Bebens in Pixeln (0–20); 0 = der Bildschirm wackelt nicht, die Wartezeit bleibt. |
| `Fiend.QuakeSound=` | – | Sound (aus `sound.ini`) am Ziel, wenn das Beben beginnt. |
| `Fiend.DigAnim=` | `DIG` | Animation an der Austrittszelle; `none` = keine. |
| `Fiend.Delay=` | 8 | Frames zwischen zwei Kreaturen; 0 = alle gleichzeitig. |
| `Fiend.EmergeDelay=` | 20 | Frames vom Start der Grab-Animation bis die Kreatur erscheint. An die Länge der Animation anpassen. |
| `Fiend.MaxRange=` | 15 | Gibt es in `SW.Range=` weniger grabbare Zellen als Kreaturen, wächst der Radius bis höchstens zu diesem Wert (0–64), bis genug Zellen gefunden sind. Reicht auch das nicht, kommen weniger Kreaturen; gibt es gar keine, feuert die Superwaffe nicht. |

- Die Kreaturen gehören dem Haus, das die Superwaffe abfeuert.
- Grabbarer Untergrund: Erde (`Clear`), Tiberium, Strand, raues Gelände (`Rough`) und Unkraut (`Weeds`). Nicht grabbar: Pavement und Straßen (`Land=Road`), Fels, Mauern, Wasser, Eis, Schienen und Tunnel. Dort kommen nie Kreaturen heraus.
- Ist die Austrittszelle beim Erscheinen belegt, kommt die Kreatur in der nächsten freien Zelle mit grabbarem Untergrund heraus (bis 3 Zellen). Gibt es keine, bleibt sie aus.
- Das Beben wackelt den Bildschirm jedes Spielers, auch wenn das Ziel nicht im Bild ist (wie beim Ionenschlag).
- KI: schickt die Kreaturen auf eine freie Zelle nahe dem Zentrum der gegnerischen Basis.

Test:
```ini
[SuperWeaponTypes]
20=FiendSwarmSpecial

[FiendSwarmSpecial]
Name=Fiend Swarm
Type=FiendSwarm
Action=DropPod
SW.Range=3
Fiend.Types=DOGGIE,DOGGIE,VISC_SML     ; DOGGIE doppelt = doppelt so oft
Fiend.Minimum=4
Fiend.Maximum=6
Fiend.QuakeDuration=45
Fiend.QuakeStrength=4
;Fiend.QuakeSound=              ; z.B. ein Grollen aus sound.ini
;Fiend.DigAnim=DIG
Fiend.Delay=8
Fiend.EmergeDelay=20
IsPowered=true
RechargeTime=1
SidebarImage=PODSICON
ShowTimer=yes

[GAHPAD]
SuperWeapon2=FiendSwarmSpecial ; beim Test GAHPAD
```

Prüfpunkte:
1. Ziel neben gegnerische Einheiten → der Bildschirm bebt etwa 3 Sekunden, dann spielt nacheinander die DIG-Animation an 4 bis 6 Zellen, die Kreaturen erscheinen und greifen den nächsten Gegner an.
2. `Fiend.Types=` mit Infanterie und Fahrzeugen → beide Arten tauchen auf, doppelte Einträge häufiger.
3. Ziel in eine Basis oder ans Wasser → Kreaturen kommen nur auf freien, begehbaren Zellen mit grabbarem Untergrund heraus.
4. `Fiend.QuakeDuration=0` → kein Beben, sofort Grab-Animationen. `Fiend.Delay=0` → alle gleichzeitig.
5. Speichern/Laden während des Bebens oder Grabens → nach dem Laden kommen die Kreaturen heraus.
6. Trigger-Aktion 152 auf einen Wegpunkt → derselbe Ablauf für das Haus des Triggers.
7. Ziel mitten auf eine große Pavement-Fläche → keine Kreatur auf dem Pavement; der Radius wächst, und sie kommen am nächsten Erdboden heraus.

### Trigger-Aktionen für die übrigen Superwaffen (142–153)

Für Missionen: Jede neue Superwaffe ohne eigene Aktion (140/141) hat eine Aktion „… at Waypoint“. Sie löst die Superwaffe für das **Haus des Triggers** am Wegpunkt aus, mit denselben Werten und demselben Ablauf (inkl. `SW.Animation=`). Das Haus braucht die Superwaffe weder zu besitzen noch geladen zu haben; ihre Ladung bleibt unverändert.

| ID | Aktion | Superwaffe |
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
| 153 | Chrono Team at Waypoint | `Type=ChronoSphere` (nur Animationen) |

- Eine Superwaffe wird nicht ausgewählt: Die Werte kommen immer von der ersten Superwaffe mit dem passenden `Type=` in `[SuperWeaponTypes]`. Gibt es keine, passiert nichts (Warnung im Debug-Log).
- PARAM6: Wegpunkt des Ziels.
- Nur ChronoSphere (149): PARAM1 = **Nummer** des Ziel-Wegpunkts (A = 0, B = 1, …). Die Einheiten um PARAM6 werden sofort dorthin teleportiert, ohne die zwei Zielschritte. Beide Wegpunkte müssen im sichtbaren Kartenbereich liegen.
- Superwaffen mit laufendem Effekt (Lightning Storm, Psychic Dominator) lösen nicht ein zweites Mal aus, solange der erste läuft. Vein Bloom startet die Rakete, wenn das Haus die Rampe besitzt, sonst wächst das Feld direkt am Ziel.
- Chrono Team (153): wie „Paradrop Team“ (140), nur per ChronoSphere. PARAM1 = TeamType. Die Infanterie und Fahrzeuge der TaskForce erscheinen je eine pro Zelle so nah wie möglich am Wegpunkt (bis 8 Zellen), jede mit `Chrono.WarpInAnim=`; am Wegpunkt spielen `Chrono.BlastDestAnim=` und `SW.Animation=`. Die Einheiten bilden das Team und folgen seinem Skript (Veteranenstufe des Teams gilt). Flugzeuge und Gebäude in der TaskForce werden übersprungen. Ohne ChronoSphere-Superwaffe kommt das Team trotzdem, nur ohne Animationen.
- Die Aktion „Apply Iron Curtain“ (136) bleibt daneben bestehen: Sie wirkt auf die Objekte des Triggers, 144 auf die Fläche am Wegpunkt.

```ini
[Actions]
; Trigger-ID = Anzahl, Aktion, Art, PARAM1, 0, 0, 0, 0, Wegpunkt
01000012=1,145,0,0,0,0,0,0,C          ; Lightning Storm an Wegpunkt C
01000013=1,149,0,4,0,0,0,0,D          ; ChronoSphere: Einheiten bei D nach Wegpunkt E (4)
01000014=1,153,1,01000005,0,0,0,0,F   ; Team 01000005 (ID aus [TeamTypes]) per ChronoSphere an Wegpunkt F
```

Prüfpunkte:
1. Jede Aktion 142–152 auf einen Wegpunkt → derselbe Effekt wie beim Abfeuern der Superwaffe, ausgelöst für das Haus des Triggers, auch ohne passendes Gebäude.
2. Im WAE gibt es bei 142–152 kein Superwaffen-Feld mehr; 149 fragt nur nach dem Ziel-Wegpunkt.
3. 149 → Einheiten am Wegpunkt PARAM6 erscheinen am Ziel-Wegpunkt.
4. Spieler-Superwaffe geladen, Trigger feuert → die Ladung des Spielers bleibt erhalten.
5. 153 mit einem Team aus Infanterie und Fahrzeugen → alle erscheinen mit Chrono-Animation um den Wegpunkt und führen das Team-Skript aus.

## Funktionsweise

| Stelle | Adresse | Verhalten |
|---|---|---|
| `SuperWeaponTypeClassExtension::Read_INI` | – | liest `Type=`. Neuer Name → `NewType` = Index, Original-`Type` wird auf `SUPER_NONE` gesetzt. Damit fallen alle Original-Prüfungen (`== SUPER_FIRESTORM`, `== SUPER_CHEM_MISSILE`, KI-`switch`, …) ohne Wirkung durch. |
| `SuperClass::Place` | Hook `0x0060BF80` (vor dem `switch` über `Class->Type`) | Original-Typ → weiter im Original. Neuer Typ → `Can_Fire_At` (für den Besitzer) und `Activate`, Zielmodus zurücksetzen, `IsRecalcNeeded`, Rücksprung über den Epilog `0x0060C6D5`. |
| `SuperWeaponTypeClass::What_Action` | bestehender Ersatz `0x0060D6C0` | neuer Typ → `Can_Fire_At` (für `PlayerPtr`) entscheidet zwischen `Action` und `ActionOutOfRange`. |
| `HouseClass::AI_Super_Weapons` | Hook `0x004C9EF8` (vor dem `switch`) | neuer Typ → `AI_Choose_Target`; bei `true` wird `Discharged` mit dem Ziel aufgerufen. Standard: die KI feuert den Typ nicht. |
| `HouseClass::Super_Weapon_Handler` | Hook `0x004BD2E7` (nach dem Prolog, EDI = Haus) | läuft jeden Frame für jedes Haus: ruft `Update()` für jede Superwaffe des Hauses mit aktivem Effekt (`SuperClassExtension::IsEffectActive`). Unabhängig davon, ob die Superwaffe noch vorhanden ist. |
| `UnitClass::AI` | Hooks `0x0064E23D`, `0x0064E299` (Sink-Schritt) | merken die Position vor dem Sink-Schritt und skalieren dessen Bewegung mit `SinkingSpeed=`; der Rest pro Achse bleibt in `UnitClassExtension::SinkRemainder` für den nächsten Frame. |
| `TechnoClass` Schaukel-KI (`0x00638790`) | Hook `0x006387EB` | kippt sinkende Objekte um 0,03 rad × `SinkingSpeed=` pro Frame statt 0,03 rad nach vorne (bis 45°). |
| `BulletClass::Bullet_Explodes` | Hook `0x004463EA` (im Prolog, ESI = Projektil) | Rakete eines VeinBloom-Felds explodiert → das Feld startet am Einschlag (`VeinBloomSuperWeaponType::Bullet_Exploded`). Ei eines EggDrop landet → Effekte, Schaden und Infanterie an der Landezelle (`EggDropSuperWeaponType::Bullet_Exploded`). |
| `AnimClass::AI` | bestehender Ersatz `0x00414E80` | Vein-Angriffs-Animation in einer Zelle eines VeinBloom-Felds → `VeinBloomSuperWeaponType::Vein_Attack_AI` mit `Veins.Damage=`, `Veins.Warhead=` und `SW.AffectsHouse=` des Felds; sonst das Original `AnimClass::Vein_Attack_AI` (`0x004166C0`). Das Feld selbst nutzt `CellClass::Place_Veins` (`0x0045B760`) und `CellClass::Redraw_Veins` (`0x0045B200`) des Spiels. |
| Veinhole-Monster (`Veins.Monster=yes`) | Aufrufe `0x00661C10` (`Can_Monster_Go_Here`, fastcall), `0x00660C00` (Konstruktor, 0xA4 Bytes über `operator new` des Spiels), `0x006626F0` (`Build_Growth_Queue`), `0x005F9C60` (`Deform_Cell`, fastcall, für `Veins.MonsterPrepare=`) | entsteht wie beim Laden einer Karte: Prüfung, Konstruktor (Grube, Monsterliste, Unlimbo), Overlays `VEINHOLE`/Rand, Vein-Ring im 5×5, dann `Recalc_Attributes`, `Init_Drawer`, Zonen, Radar und Wachstums-Queue. Tod über `Take_Damage` mit `[CombatDamage] C4Warhead=`, danach der normale Rückzug des Spiels. |
| Todes-Animation (`VeinholeDeathAnim=`) | Aufruf von `Destroy_Monster` `0x00662DE0` in `VeinholeMonsterClass::AI` bei `0x006617E0` umgeleitet | erzeugt die Animation auf der Zelle des Monsters, dann das Original. |
| `SuperClass::Discharged` | Hook `0x0060BAC3` (nach dem Aufruf von `Place`) | war der Klick nur ein Zielschritt (`SuperClassExtension::IsChronoKeepCharge`, z.B. der erste Klick der ChronoSphere oder ihr Abbruch), springt er zum Epilog `0x0060BAFA`: `IsReady` bleibt, kein Nachladen. |
| Superwaffen-Flugzeuge (`SuperWeaponAircraft`) | im Hook `0x004BD2E7` | `Launch` erzeugt die Flugzeuge am Kartenrand, lädt optional Fracht (Paradrop) und verteilt sie auf die Flugzeuge; ab dem Ziel springt alle `ParaDrop.Delay` Frames (Flugzeugtyp, Standard 5) ein Passagier abwechselnd links/rechts der Flugbahn ab (`ObjectClass::Paradrop`). `Launch` (Loaner, Zustand in `AircraftClassExtension`: Superwaffe, Phase, Ziel, Ausflugzelle). `Update` steuert sie jeden Frame: Kurs halten, beim Ziel `NewSuperWeaponType::Aircraft_Arrived` aufrufen, dann zur Ausflugzelle, dort `Delete_Me`. Grundlage für Spy Plane, Paradrop und Parabombs. |
| `BulletClass::AI` | Hook `0x00444707` (nach `ObjectClass::AI`) | Projektil am Fallschirm (`IsFalling`, z.B. Parabombe) → Rest der Bullet-Logik überspringen, damit es nur am Fallschirm sinkt statt nach eigener Ballistik zu fallen. Nach der Landung explodiert ein `Dropping=yes`-Projektil. |
| `UnitClass::Unit_Blit_Voxel` | Hook `0x00651F5E` | mehrteilige Voxel-Fahrzeuge (Turm/Rohr) werden über ein Zwischenbild mit der rohen Zellhelligkeit gezeichnet; die Helligkeit läuft jetzt durch `TechnoClass::Apparent_Brightness` (Iron-Curtain-Abdunklung, Aufblinken). |
| `HouseClass::Recalc_Power` / `Adjust_Power` | Hooks `0x004C94FC`, `0x004C373E` | Stromausfall des Force Shield (`HouseClassExtension::PowerBlackoutTimer`): solange er läuft, bleibt die Stromleistung 0, auch bei neuen Kraftwerken. Beginn und Ende setzen `RecalcPower`. |
| Iron-Curtain-Einfärbung | bestehende Palette-Hooks `0x00634F40`, `0x00635D4E`, `0x00636037`, `0x00652108` | Objekt mit laufendem Iron Curtain und `IronCurtainTint=` ≠ 100,100,100 → eingefärbte Farbumrechnung (`CustomPalette::Iron_Curtain_Converter`, je Farbschema bzw. eigener Palette einmal gebaut). |
| `SuperWeaponTypeClass::From_Action` | Ersatz `0x0060D5F0` | gilt für **alle** Superwaffen: Liefert zuerst die Superwaffe, mit der der Spieler gerade zielt, wenn deren `Action=` passt. Das Original liefert immer die erste Superwaffe mit dieser `Action=`, sodass sich zwei Superwaffen mit gleichem Cursor gegenseitig auslösten. |

Sidebar, Netzwerk-Event (`EVENT_SPECIAL_PLACE` → `Place_Special_Blast` → `Discharged` → `Place`), Aufladen, Strom und Freischaltung über Gebäude sind generisch und brauchen keine Änderung.

## Einen neuen Typ hinzufügen (Code)

1. Klasse von `NewSuperWeaponType` ableiten (`src/new/supertype/newsupertype.h`):
   - `Type_Name()` – der `Type=`-Name (darf keinem Original-Namen entsprechen, sonst Fatal-Assert).
   - `Activate(super, cell, player)` – die Wirkung.
   - optional `Can_Fire_At(...)` – Zielprüfung, optional `AI_Choose_Target(...)` – KI-Ziel.
   - optional `Update(super)` – zeitlicher Effekt: In `Activate` `IsEffectActive` und den Zustand in `SuperClassExtension` (`EffectCell`, `EffectStep`, `EffectSteps`, `EffectNextFrame`) setzen; `Update` wird dann jeden Frame aufgerufen und setzt `IsEffectActive` zurück, wenn der Effekt fertig ist.
2. In `NewSuperWeaponType::Registry()` (`newsupertype.cpp`) **am Ende** eintragen (Index 0 = `PsychicReveal`). Die Reihenfolge ist Teil des Savegames und darf sich nicht ändern.
3. Optionen pro Superwaffen-Sektion gehören in `SuperWeaponTypeClassExtension`, nicht in den Handler (ein Handler bedient alle Sektionen seines Typs).

**Netzwerk:** `Activate`, `Can_Fire_At` (im `Place`-Pfad), `AI_Choose_Target` und `Update` laufen auf allen Clients und müssen deterministisch sein. Dort nie `PlayerPtr` lesen, sondern `super->House`.

## Savegame

`NewType`, `Range` und `RevealDelay` liegen in `SuperWeaponTypeClassExtension`, der Effekt-Zustand in `SuperClassExtension`. Beide werden mit dem Binärblock ihrer Extension gespeichert und in den CRC aufgenommen; ein wachsender Kreis läuft nach dem Laden weiter. Die Felder und Zellen von `Type=VeinBloom` (`VeinFields`, `VeinCells`) die Eier von `Type=EggDrop` (`EggPods`) und die Kreaturen von `Type=FiendSwarm` (`Fiends`) werden hinter dem Binärblock als eigene Listen gespeichert. Die Save-Version wurde erhöht (`0x210003`), alte Spielstände werden abgelehnt.

## Offene Punkte

- **Fehlschlag kostet die Ladung:** `Discharged` setzt die Superwaffe nach `Place` immer zurück. Lehnt `Can_Fire_At` im `Place`-Pfad ab (z.B. Ziel inzwischen ungültig), ist die Ladung verbraucht. Für normale Klicks verhindert der Cursor das. Falls nötig, später über einen Hook in `Discharged` (`0x0060B8E0`) lösen.
- **Zeitliche Effekte:** Ein Effekt pro Superwaffe ist möglich (`Update`). Für Effekte mit mehreren gleichzeitigen Abläufen (z.B. mehrere Lightning Storms derselben Superwaffe) reicht dieser Zustand nicht; dann eine Liste wie `SWStateMachine` in Ares nachrüsten.
- **Weitere Hilfen** für Typen (Reichweite, Inhibitoren/Designatoren, betroffene Häuser) kommen mit den ersten Typen, die sie brauchen.
- **VeinBloom per Flugzeug (Variante B):** vorbereitet. Ein Abwurf über `SuperWeaponAircraft` (Kapsel mit `Dropping=yes` am Fallschirm wie bei ParaBomb) braucht nur einen neuen Start in `Activate`: Feld in `VEIN_PHASE_FLIGHT` mit dem abgeworfenen Projektil, der Einschlag startet das Feld über `Bullet_Exploded`.
