# Aftermath-Neuerungen – Übersicht

Diese Seite sammelt **nur** die Neuerungen, die Aftermath auf Vinifera aufsetzt.
Pro Feature steht hier, wofür es da ist, welche INI-Keys es gibt (Datei, Sektion,
Standardwert), unter welchen Bedingungen es greift, was ausgeschlossen ist, wie
weit es getestet ist und was es für Spielstände bedeutet. Die Details stehen in
den verlinkten Dokumenten.

Die englische Kurzfassung derselben Einträge steht in
[New Features and Enhancements](New-Features-and-Enhancements.md), jeweils mit
dem Zusatz „(Aftermath)“ in der Überschrift.

**Status-Begriffe**

| Status | Bedeutung |
| --- | --- |
| **bestätigt** | Laut Detail-Dokument vom Nutzer im Spiel getestet und bestätigt (für die dort genannten Fälle). |
| **teilweise** | Kernfälle vom Nutzer bestätigt, andere Fälle (oft Save/Load, Multiplayer, Sonderfälle) offen. |
| **offen** | Implementiert, aber laut Doku noch nicht im Spiel bestätigt. |
| **Forschung** | Nur Analyse, kein Code. |
| **nicht belegt** | Die Doku sagt nichts dazu; bitte nicht als getestet annehmen. |

**Spielstände allgemein:** Fast jede Neuerung speichert neue Daten. Die Engine
lehnt dann alle Spielstände älterer Builds ab. Die aktuelle Save-Basis im Code ist
`0x210004` (`Extension::Get_Save_Version_Number`). Nach jedem Engine-Update also
**ein neues Spiel starten**. Die Basis-Werte bei den einzelnen Features zeigen,
mit welchem Schritt die Grenze eingeführt wurde.

## Inhalt

- [Gebäude](#gebäude)
  - [Custom Foundations (freie Gebäudeform)](#custom-foundations-freie-gebäudeform)
  - [Welche Gebäuderolle darf eine Custom Foundation haben?](#welche-gebäuderolle-darf-eine-custom-foundation-haben)
  - [Infanteriefabrik: CustomExitCell](#infanteriefabrik-customexitcell)
  - [Helipads und Flugplätze: CustomDockCell, MultiDock](#helipads-und-flugplätze-customdockcell-multidock)
  - [Reparaturhalle: UnitRepairCell](#reparaturhalle-unitrepaircell)
  - [Waffenfabrik: UnitFactoryExitCell](#waffenfabrik-unitfactoryexitcell)
  - [Optionaler WallTower und Mauer-Anschlüsse](#optionaler-walltower-und-mauer-anschlüsse)
  - [Gebäude ersetzen eigene Mauern](#gebäude-ersetzen-eigene-mauern)
- [Flugzeuge](#flugzeuge)
  - [FixedWing (Starrflügler)](#fixedwing-starrflügler)
  - [FixedWingLandingDir](#fixedwinglandingdir)
  - [Animierte HVA-Modelle für Flugzeuge](#animierte-hva-modelle-für-flugzeuge)
- [Fahrzeuge](#fahrzeuge)
  - [BalloonHover (Luftschiff)](#balloonhover-luftschiff)
  - [Slave Miner](#slave-miner)
  - [Sammler arbeiten nach Dockverlust weiter](#sammler-arbeiten-nach-dockverlust-weiter)
- [Infanterie](#infanterie)
  - [Heilende Ingenieure (AF-0003)](#heilende-ingenieure-af-0003)
- [Superwaffen](#superwaffen)
  - [Framework für neue Superwaffen-Typen](#framework-für-neue-superwaffen-typen)
  - [Die neuen Typen](#die-neuen-typen)
  - [Trigger-Aktionen 140–153](#trigger-aktionen-140153)
  - [Veinhole-Todesanimation und Sinkgeschwindigkeit](#veinhole-todesanimation-und-sinkgeschwindigkeit)
- [Waffen: Gatling](#waffen-gatling)
- [Waffen: Magnetron](#waffen-magnetron)
- [Waffen: Magnetstrahl und Schallstrahl](#waffen-magnetstrahl-und-schallstrahl)
- [Waffen: Mind Control](#waffen-mind-control)
- [Waffen: Terror Drone](#waffen-terror-drone)
- [Sprengköpfe: Strahlung](#sprengköpfe-strahlung)
- [Grafik](#grafik)
  - [Eigene Paletten](#eigene-paletten)
  - [Schatten für Voxel-Türme](#schatten-für-voxel-türme)
  - [Fahrzeugspuren](#fahrzeugspuren)
- [Künstliche Intelligenz](#künstliche-intelligenz)
  - [Advanced AI: Aktivierung und Basenbau (AF-0009)](#advanced-ai-aktivierung-und-basenbau-af-0009)
  - [Advanced AI: Einheitenproduktion und Taktiken (AF-0009U)](#advanced-ai-einheitenproduktion-und-taktiken-af-0009u)
  - [Advanced AI: mobile Waffenfabriken (AF-0011)](#advanced-ai-mobile-waffenfabriken-af-0011)
  - [Advanced AI: Slave Miner (AF-0012)](#advanced-ai-slave-miner-af-0012)
  - [KI-Änderungen ohne Advanced AI](#ki-änderungen-ohne-advanced-ai)
- [Benutzeroberfläche](#benutzeroberfläche)
  - [Beobachter-Kacheln und Beobachter-Uhr (AF-0010)](#beobachter-kacheln-und-beobachter-uhr-af-0010)
  - [Reichweitenanzeige (AF-0002)](#reichweitenanzeige-af-0002)
  - [Untertitel für Videos](#untertitel-für-videos)
- [Spielstände](#spielstände)
- [Fehlerbehebungen](#fehlerbehebungen)
- [Forschungs- und Diagnosedokumente](#forschungs--und-diagnosedokumente)
- [Dokumentenindex](#dokumentenindex)

---

## Gebäude

### Custom Foundations (freie Gebäudeform)

**Zweck:** Ein Gebäude belegt eine frei definierte Zellmaske statt eines Rechtecks
(Ringe, U-Formen, Löcher). Einheiten können durch freie Zellen fahren.

**INI** – alles in **ART.INI**, in der Bild-Sektion des Gebäudes (die Sektion, auf
die `Image=` zeigt). In RULES.INI wird `CustomFoundation` nicht gelesen.

```ini
; ART.INI
[MYBUILDING]
Foundation=3x3          ; nativer TS-Wert, bleibt Fallback, wenn die Maske abgelehnt wird
CustomFoundation=yes    ; Standard no
Foundation.X=5          ; Breite der Bounding-Box, 1–64
Foundation.Y=4          ; Höhe der Bounding-Box, 1–64
Foundation.0=0,0        ; belegte Zellen X,Y relativ zur linken oberen Ecke, Zählung ab 0
Foundation.1=1,0
; ... fortlaufend bis höchstens Foundation.118
```

**Bedingungen**

- Höchstens **119** belegte Zellen; Zelle `(0,0)` muss belegt sein.
- Die Liste wird ab `Foundation.0` fortlaufend gelesen; eine Lücke beendet sie.
- Jede Zelle muss in `0..X-1` / `0..Y-1` liegen. Doppelte Zellen, Kommazahlen,
  Hex oder Resttext lehnen die **ganze** Maske ab.
- `Foundation=` muss ein gültiger TS-Wert sein. Bei Ablehnung gilt er vollständig.
  `Foundation=Custom` aktiviert nichts. TS liest es als 1x1; laut AF-0005D4b ist es
  als Kartenditor-Markierung harmlos, solange die Maske gültig ist.
- Die Bounding-Box bestimmt weiter Shroud, Nachbarschaft (Bauen neben Gebäuden),
  KI-Bauplatzsuche, Mittelpunkt, Reichweiten und Zeichnen. Nur Belegung,
  Platzierung und Bewegung folgen der Maske.

**Ausgeschlossen** (die Maske wird abgelehnt, das Gebäude nutzt `Foundation=`):
Fabriken und Bauhof (Ausnahmen siehe Tabelle unten), Raffinerie, Weeder,
`FreeUnit`, Hospital, Armory, HoverPad, eigene `Dock=`-Listen, Mauern, Tore,
Laserzäune, Firestorm, Plugs/Upgrades, `ToTile`/`ToOverlay`, Deploy/Undeploy und
mobile Sondergebäude, `Bib=yes`, `CanPlaceAnywhere`, Gebäude ohne Footprint,
Brückenreparatur, `InvisibleInGame`, Marinebau, sowie jedes Gebäude, auf das ein
anderer Typ per `Dock=` oder `DeploysInto=` zeigt.

**Status:** **bestätigt** (Ring-/U-Masken, Platzierung, Bewegung durch freie Zellen,
Verkaufen/Zerstören, große Masken bis 119 Zellen, Sonic-Fix C1).
Offen: Save/Load und Multiplayer sind nicht ausdrücklich als bestätigt vermerkt.

**Spielstände:** Masken werden gespeichert und gehen in den Multiplayer-Abgleich
ein. Basis `0x160000` (AF-0005B).

**Details:** [AF-0005B](AF-0005B.md) (3x3-Prototyp), [AF-0005C](AF-0005C.md)
(freie Größe 1–64, 119 Zellen), [AF-0005C1](AF-0005C1.md) (Sonic/Disruptor gegen
große Gebäude). Forschung: [AF-0005A](AF-0005A.md), [AF-0005D](AF-0005D.md).

### Welche Gebäuderolle darf eine Custom Foundation haben?

| Gebäuderolle (RULES.INI) | Custom Foundation | Zusätzlich nötig | Doku |
| --- | --- | --- | --- |
| Gewöhnliches Gebäude ohne Sonderrolle | ja | – | [AF-0005C](AF-0005C.md) |
| Infanteriefabrik `Factory=InfantryType` (auch `GDIBarracks`/`NODBarracks`) | ja | optional ART `CustomExitCell=X,Y` | [AF-0005D1](AF-0005D1.md), [AF-0005D2](AF-0005D2.md) |
| Flugplatz `Factory=AircraftType` + `Helipad=yes` + `UnitReload=yes` (nur alle drei zusammen) | ja | ART `CustomDockCell`/`DockingCell0` oder belegte Mittelzelle; MultiDock mit `NumberOfDocks` | [AF-0005D3](AF-0005D3.md), [AF-0005D3c1](AF-0005D3c1.md) |
| Reparaturhalle `UnitRepair=yes` (optional `UnitReload=yes`), keine Fabrik | ja | ART `UnitRepairCell=X,Y` **Pflicht**, Maske muss zusammenhängend sein | [AF-0005D4b](AF-0005D4b.md) |
| Waffenfabrik `Factory=UnitType` + `WeaponsFactory=yes` (Land) | ja | ART `UnitFactoryExitCell=X,Y` **Pflicht** | [AF-0005D5](AF-0005D5.md) |
| Bauhof, Raffinerie, Weeder, Werft, HoverPad, Hospital, Armory, Mauern, Deploy-Gebäude | nein | – | [AF-0005D](AF-0005D.md) |

### Infanteriefabrik: CustomExitCell

**Zweck:** Infanteriefabriken mit Custom Foundation bekommen einen festen Ausgang.

**INI**

```ini
; RULES.INI
[MYBARRACKS]
Factory=InfantryType
ExitCoord=-64,64,0      ; bestehender TS-Key, Feinoffset in Leptons, wird einmal auf den Ausgang angewendet

; ART.INI
[MYBARRACKS]
CustomFoundation=yes
Foundation=3x3
Foundation.X=11
Foundation.Y=11
; ... Foundation.0..N
CustomExitCell=11,5     ; X,Y relativ zur Ecke (0,0); Standard: nicht gesetzt
```

**Bedingungen**

- Nur für reine Infanteriefabriken mit gültiger Custom Foundation.
- Erlaubter Bereich: `-1 <= X <= Breite` und `-1 <= Y <= Höhe`, also die Box plus
  ein Ring außen herum. Innen nur auf einer **nicht belegten** Zelle.
- Ein ungültiger Wert schaltet nur den Ausgang ab; die Foundation bleibt gültig.
- Suchreihenfolge: `CustomExitCell` → GDI-Barracks-Zelle → Nod-Barracks-Zelle →
  Rand der Box → kein Ausgang (Rückerstattung wie in TS).
- Ohne `CustomExitCell` sucht AF-0005D1 selbst einen Ausgang am Rand.
- Keine Garantie, dass ein Weg vom Spawn zum Ausgang durch die Maske führt.

**Status:** **bestätigt** (17x7- und 11x11-Masken, Ausgang (8,7), blockierter
Ausgang, Produktion nach Save/Load). Offen: Teile des Testplans in AF-0005D2.

**Spielstände:** Basis `0x170000` (AF-0005D2).

**Details:** [AF-0005D1](AF-0005D1.md), [AF-0005D2](AF-0005D2.md).

### Helipads und Flugplätze: CustomDockCell, MultiDock

**Zweck:** Flugplätze mit freier Form, frei gewählter Landezelle und bis zu 16
Landeplätzen.

**INI – ein Landeplatz**

```ini
; RULES.INI
[MYAIRFIELD]
Factory=AircraftType
Helipad=yes
UnitReload=yes
NumberOfDocks=1         ; optional, fehlt = 1

; ART.INI
[MYAIRFIELD]
DockingCell0=2,2        ; neue Schreibweise; alternativ (alt) CustomDockCell=2,2
```

**INI – mehrere Landeplätze (MultiDock)**

```ini
; RULES.INI
[MYAIRFIELD]
Factory=AircraftType
Helipad=yes
UnitReload=yes
NumberOfDocks=4         ; 2–16

; ART.INI
[MYAIRFIELD]
DockingCell0=1,1
DockingCell1=3,1
DockingCell2=1,3
DockingCell3=3,3
```

**Bedingungen**

- Alle drei Rollen `Factory=AircraftType`, `Helipad=yes`, `UnitReload=yes`
  zusammen; einzeln bleiben sie für Custom Foundations verboten.
- Die Flugzeuge brauchen den Flugplatz weiter in ihrer `Dock=`-Liste.
- Jede Dockzelle muss eine **belegte** Zelle der Maske sein (kein Loch, nicht
  außerhalb). Bei MultiDock: keine doppelten Zellen, alle `DockingCell0..N-1`
  vorhanden.
- Einzeldock ohne gültige Zelle: die Mittelzelle muss belegt sein, sonst wird die
  Custom Foundation abgelehnt.
- Ungültiges MultiDock fällt auf ein Einzeldock zurück; die Foundation bleibt.
- MultiDock funktioniert auch auf nativen Foundations.
- `BibShape=` (Grafik) ist bei diesen Flugplätzen erlaubt, `Bib=yes` nicht.
- `CustomDockCell` und `DockingCell0` mit verschiedenen Werten: die alte
  Schreibweise gewinnt (Warnung im Developer-Log).
- Keine Z-Höhe für Dockzellen ([AF-0005D3a](AF-0005D3.md#af-0005d3a--z-offset-research-mit-erreichtem-abbruchkriterium)),
  keine Rollbahnen, keine Warteschlangen, keine Kollisionsvermeidung zwischen Plätzen.
- FixedWing-Flugzeuge nutzen MultiDock ebenfalls (AF-0005D3c2).

**Status:** **bestätigt** für Einzeldock mit Custom Foundation (inkl. Reload,
Save/Load), zwei und vier Plätze, paralleles Nachladen, gemischte
Hubschrauber/FixedWing, Save/Load während des Anflugs. Offen: vollständige
Testmatrizen in den Dokumenten.

**Spielstände:** Basis `0x180000` (D3) und `0x190000` (D3c1).

**Details:** [AF-0005D3](AF-0005D3.md), [AF-0005D3c1](AF-0005D3c1.md),
[AF-0005D3c2](AF-0005D3c2.md).

### Reparaturhalle: UnitRepairCell

**Zweck:** Eine Reparaturhalle repariert Fahrzeuge auf einer frei gewählten Zelle
statt in der Mitte; auch mit Custom Foundation.

**INI**

```ini
; RULES.INI
[MYREPAIR]
UnitRepair=yes
UnitReload=yes          ; erlaubt, nicht nötig

; ART.INI
[MYREPAIR]
Foundation=Custom       ; optional als Editor-Markierung
CustomFoundation=yes
Foundation.X=5
Foundation.Y=5
; ... Foundation.0..24
UnitRepairCell=2,3      ; X,Y, muss eine belegte Zelle sein; Standard: Mitte (nativ)
BibShape=GADEPTBB       ; Grafik erlaubt
```

**Bedingungen**

- Genau eine Reparaturzelle, belegt, innerhalb der Box. Keine Fabrik.
- Custom Foundation: `UnitRepairCell` ist **Pflicht**, die Maske muss
  zusammenhängend sein (über Kanten, nicht nur Ecken). Sonst wird die ganze Custom
  Foundation abgelehnt.
- Native Foundation: ein ungültiger Wert wird ignoriert, es bleibt die Reparatur
  in der Mitte.
- Ausfahrt bei Custom Foundation: erste freie Zelle am äußeren Ring der Box.
- `Bib=yes` bleibt verboten. KI-Reparaturen nutzen weiter nur `[General] RepairBay`.

**Status:** **teilweise.** Custom Foundation mit Reparatur außerhalb der Mitte
bestätigt. Native Foundation: implementiert, nicht im Spiel bestätigt.

**Spielstände:** Basis `0x1A0000`.

**Details:** [AF-0005D4b](AF-0005D4b.md), Forschung
[AF-0005D4a](AF-0005D4a-Research.md).

### Waffenfabrik: UnitFactoryExitCell

**Zweck:** Waffenfabriken mit verschobenem Tor, auch mit Custom Foundation.

**INI**

```ini
; RULES.INI
[MYWEAP]
Factory=UnitType
WeaponsFactory=yes

; ART.INI
[MYWEAP]
UnitFactoryExitCell=3,1 ; X,Y der Tor-/Spurende-Zelle relativ zur Ecke (0,0); Standard: aus
; GAWEAP-Original entspricht Foundation=3x3 mit 3,1
```

**Bedingungen**

- Ohne den Key bleibt alles nativ; für eine Waffenfabrik mit Custom Foundation ist
  der Key **Pflicht**, sonst wird die Custom Foundation abgelehnt.
- Die Zelle darf **keine belegte Zelle** der Maske sein. Sie darf außerhalb der Box
  oder in einer offenen Stelle der Maske liegen; von dort muss ein Weg nach draußen
  führen.
- Die Ausfahrt zeigt immer nach **Osten** (TS-Spur 13 wird verschoben, nicht gedreht).
  Die Torgrafik muss zur Zelle passen.
- Nur Land-Waffenfabriken. Ausgeschlossen: Raffinerie, Weeder, `FreeUnit`,
  Reparatur/Reload, Flugzeug-, Infanterie-, Marinefabriken, Deploy-Rollen.
- `Bib=yes` ist erlaubt (nativ und, seit D5e, mit Custom Foundation); die Maske
  muss die Bib-Zeile dann selbst enthalten.

**Status:** **teilweise.** Bestätigt: native 3x3 mit (3,1), (3,3), (4,1) für Mech,
Hover, Drive; Custom Foundation 5x5 mit Einzelausgabe; Folgeproduktion für
Fahrzeuge und Mechs. Offen: Folgeproduktion von Hover-Einheiten (Fix D5g, nicht
im Spiel bestätigt).

**Spielstände:** Basis `0x1B0000`.

**Details:** [AF-0005D5](AF-0005D5.md).

### Optionaler WallTower und Mauer-Anschlüsse

**Zweck:** Der globale WallTower lässt sich abschalten. Beliebige Gebäude
(z. B. Abwehrtürme) können sich grafisch an Mauern anschließen.

**INI** (RULES.INI)

```ini
[General]
WallTower=none          ; oder leer: kein globaler WallTower

[GAVTWR]
ConnectsToWalls=yes     ; Standard no
WallConnection.Types=GAWALL   ; Liste von Wall-OverlayTypes, Standard leer; none = leeren
```

**Bedingungen:** Nur bestehende OverlayTypes mit `Wall=yes`; Laserzaun und
Firestorm sind ausgeschlossen. Unbekannte Einträge erzeugen eine Warnung.
Liste kürzer als 4095 Zeichen.

**Status:** **teilweise.** Bestätigt: Skirmish mit `WallTower=none`, KI baut weiter
Abwehr, richtige Mauerframes. Offen: Save/Load, Multiplayer, Custom-Foundation-
und Altfälle.

**Spielstände:** Basis `0x1E0000`.

**Details:** [AF-0007A – WallTower](AF-0007A.md#optional-walltower-and-building-wall-connections).

### Gebäude ersetzen eigene Mauern

**Zweck:** Ein Gebäude darf auf eigene Mauersegmente gebaut werden; die Mauer
verschwindet ohne Rückerstattung.

**INI** (RULES.INI)

```ini
[GAVTWR]
CanReplaceWalls=yes     ; Standard no
WallConnection.Types=GAWALL   ; Pflicht: welche Mauern ersetzt werden dürfen
```

**Bedingungen:** Nur Mauern aus `WallConnection.Types`, nur des eigenen Hauses
(nicht verbündet, nicht neutral). `ConnectsToWalls` ist nicht nötig. Die echte
Belegungsmaske zählt (auch Custom Foundations). Ein gültiger globaler `WallTower`
bleibt vollständig nativ.

**Status:** **teilweise.** Bestätigt: Bauen auf eigene Mauern (nach Fix B1).
Offen: Save/Load, Multiplayer, Custom-Foundation-Sonderfälle.

**Spielstände:** Basis `0x1F0000`.

**Details:** [AF-0007B](AF-0007B.md).

---

## Flugzeuge

### FixedWing (Starrflügler)

**Zweck:** Flugzeuge, die wie Flächenflugzeuge starten, im Anflug landen, kreisen
und Patrouille fliegen.

**INI** (RULES.INI)

```ini
[MYPLANE]               ; AircraftType
FixedWing=yes           ; Standard no
Dock=GAHPAD             ; wie bisher
```

**Verhalten**

- Start nach vorn mit Steigflug, Anflug mit Sinkflug, Landung auf dem Dock,
  Nachladen wie gewohnt.
- Angriffe nutzen den **nativen** TS-Flugzeugangriff (AF-0004H6B); der eigene
  Angriffsplaner aus AF-0004E bis H5B ist entfernt.
- `G` (Guard) = Patrouille (CAP) um einen Punkt; Guard auf eine eigene Einheit =
  Begleitschutz. Kreis-Rechteck 24 x 16 Zellen (AF-0004H6C).
- Ohne eigenes fertiges Dock: nach 2700 Ticks (3 Spielminuten) stürzt das Flugzeug
  ab (AF-0004G).
- Ist der Anflug aus der Vorzugsrichtung unmöglich (Kartenrand), wird die
  Gegenrichtung versucht (AF-0004G2).

**Ausgeschlossen:** Carryall, Dropship, Transporter/`MaxPassengers`, Spawner-
und Raketentypen, Hunter-Seeker/Kamikaze, Sonder-Locomotoren.
`FlightLevel`, `Speed` und `ROT` müssen positiv sein. Keine Rollbahn, kein Rollen
am Boden, keine Flugsicherung.

**Diagnose:** Startoption `-DEVELOPER`, im Debug-Log nach `[FWDOCK]`,
`[FWCAP]`, `[FIXEDWING]` suchen.

**Status:** **teilweise.** Bestätigt: Grundflug und Landung (C/D), Edge-Fallback
(G2), CAP, Begleitschutz, native Angriffe, CAP-Wiederaufnahme nach dem Angriff
(H6B). Nicht bestätigt: größeres Kreis-Rechteck H6C, Multiplayer, Save/Load in
allen Phasen.

**Spielstände:** Mehrere Grenzen, zuletzt Basis `0x150000` (H6A).

**Details und Verlauf:**

| Schritt | Inhalt | Doku |
| --- | --- | --- |
| A | Datenbasis `FixedWing=` (historisch) | [AF-0004A](AF-0004A.md) |
| C | Grundflugzyklus | [AF-0004C](AF-0004C.md) |
| E | eigener Angriffslauf (später ersetzt) | [AF-0004E](AF-0004E.md) |
| G | Absturz ohne Dock nach 3 Minuten | [AF-0004G](AF-0004G.md) |
| G1 | Diagnose Dock-Suche | [AF-0004G1](AF-0004G1.md) |
| G2 | Gegenrichtung am Kartenrand | [AF-0004G2](AF-0004G2.md) |
| H | Guard/CAP | [AF-0004H](AF-0004H.md) |
| H1 | CAP nur auf ausdrücklichen Befehl | [AF-0004H1](AF-0004H1.md) |
| H2 | Diagnose Escort/Angriff | [AF-0004H2](AF-0004H2.md) |
| H3 | Ausflug am Kartenrand (ersetzt) | [AF-0004H3](AF-0004H3.md) |
| H4 | Flugraum und Wenden (ersetzt) | [AF-0004H4](AF-0004H4.md) |
| H5A | Escort-Klick richtig übertragen | [AF-0004H5A](AF-0004H5A.md) |
| H5B | Wenden zum Ziel (ersetzt) | [AF-0004H5B](AF-0004H5B.md) |
| H6A | nativer Angriff, Experiment | [AF-0004H6A](AF-0004H6A.md) |
| H6B | nativer Angriff als einziger Angriff | [AF-0004H6B](AF-0004H6B.md) |
| H6C | größeres Kreis-Rechteck | [AF-0004H6C](AF-0004H6C.md) |

### FixedWingLandingDir

**Zweck:** Legt fest, aus welcher Richtung FixedWing-Flugzeuge ein Dock anfliegen.

**INI** (RULES.INI, Sektion des **Docks**, nicht des Flugzeugs)

```ini
[GAAIRC]
FixedWingLandingDir=2   ; 0–7, TS-Richtung des Endanflugs (0 = Nord, 2 = Ost, 4 = Süd, 6 = West); Standard: nicht gesetzt = bisherige Wahl
```

**Bedingungen:** Nur ganze Zahlen 0–7; alles andere wird mit Warnung ignoriert.
Wirkt auf Einzel- und MultiDock. Ändert den Anflug, nicht die Parkrichtung.
Ist die Richtung am Kartenrand unmöglich, wird die Gegenrichtung genutzt.

**Status:** **teilweise.** Bestätigt: Anflug, Landung und Gegenrichtung am Rand
(Richtungen 2 bis 6). Offen: alle acht Richtungen, Save/Load, Multiplayer.

**Spielstände:** Basis `0x1D0000`.

**Details:** [AF-0004B](AF-0004B.md).

### Animierte HVA-Modelle für Flugzeuge

**Zweck:** Flugzeug-Voxel mit mehreren HVA-Frames (z. B. drehende Rotoren) werden in
allen Flugphasen animiert, mit passendem Schatten.

**INI:** Kein neuer Key. Die Geschwindigkeit regeln die vorhandenen Keys
(ART.INI-Bildsektion, sonst RULES.INI):

```ini
; ART.INI
[APACHE]
WalkRate=2              ; Animation im Flug, Standard 1; 0 = Frame 0
IdleRate=10             ; Animation geparkt, Standard 0 = Frame 0
```

**Bedingungen:** HVA mit mehr als einem Frame, Abschnittszahlen von VXL und HVA
gleich, höchstens 64 Abschnitte. Sonst zeichnet TS wie bisher.

**Status:** **bestätigt** (Flug, Schweben, Schießen, Start/Landung, Schatten auf
flachem Boden und Hängen, WalkRate/IdleRate).

**Spielstände:** Keine neuen gespeicherten Daten.

**Details:** [AF-0006](AF-0006.md).

---

## Fahrzeuge

### BalloonHover (Luftschiff)

**Zweck:** Jumpjet-Fahrzeuge schweben dauerhaft wie ein Kirov, ohne zu landen.

**INI** (RULES.INI)

```ini
[MYAIRSHIP]             ; VehicleType
Locomotor={92612C46-F71F-11D1-AC9F-006008055BB5}   ; Jumpjet, Pflicht
MovementZone=Fly
SpeedType=Hover
BalloonHover=yes        ; Standard no
JumpjetCruiseHeight=500 ; übrige Jumpjet-Keys wie gewohnt
```

**Bedingungen:** Nur VehicleTypes mit Jumpjet-Locomotor. Keine Infanterie, keine
Flugzeuge. Aus der Waffenfabrik starten sie senkrecht durchs Dach (vorhandene Keys
`RoofDeployingAnim`, `RoofDoorAnim`, `UnderRoofDoorAnim`) und verteilen sich danach
(AF-0007A1).

**Status:** **teilweise.** Bestätigt: Aufstieg, Schweben, Move/Stop, Animation,
Dachstart, Folgeproduktion, Verteilung mit und ohne Sammelpunkt. Offen:
Save/Load, Multiplayer, KI-Teams, Sonderfälle. Ein Fix für fehlende Kartenaufdeckung
(Commit `86675add`) ist in der Doku nicht beschrieben.

**Spielstände:** Basis `0x1C0000`.

**Details:** [AF-0007A](AF-0007A.md).

### Slave Miner

**Zweck:** Mobile Raffinerie wie in Yuri's Revenge: Ein Fahrzeug entfaltet sich am
Tiberiumfeld, Infanterie-Sklaven ernten und liefern ab.

**INI** (RULES.INI)

```ini
[General]
SlaveMinerShortScan=-1        ; -1 = TiberiumShortScan
SlaveMinerLongScan=-1         ; -1 = TiberiumLongScan
SlaveMinerScanCorrection=3
SlaveMinerKickFrameDelay=-1   ; <0 = Miner eines Menschen startet nur auf Befehl
SlaveMinerSlaveScan=-1        ; -1 = 14
SlaveMinerHarvestRate=30

[SOMEMINER]                   ; VehicleType
DeploysInto=SOMEMINERBASE
SlaveMiner=yes
SlaveMiner.Slave=SOMESLAVE    ; InfantryType; ohne: keine Sklaven
SlaveMiner.SlaveCount=5
SlaveMiner.RegenRate=500
SlaveMiner.ReloadRate=25
SlaveMiner.SlaveScan=-1

[SOMEMINERBASE]               ; BuildingType
UndeploysInto=SOMEMINER
SlaveMiner.HarvestRadius=-1
SlaveMiner.Repairable=yes

[SOMESLAVE]                   ; InfantryType
Storage=4
TiberiumProof=yes
SlaveMiner.HarvestRate=-1
```

**Bedingungen und Ausschlüsse**

- Ohne `SlaveMiner.Slave=` aber mit `Refinery=yes` am Gebäude: mobile Raffinerie
  für normale Sammler. Ohne beides: kein Einkommen.
- Der Miner selbst erzeugt kein Geld; Geld kommt erst, wenn ein Sklave das Gebäude
  betritt.
- Sklaven sollten `TiberiumProof=yes` haben und nicht baubar sein.
- Noch nicht enthalten: Fahrzeug-Sklaven, Schürfanimation, Befreiung durch den
  Angreifer, Pips, Sounds.

**Status:** **teilweise.** Stufe 1 (Miner) im Spiel getestet. Stufe 2 (Sklaven):
laut Doku nicht im Spiel getestet. Save/Load und Multiplayer offen.

**Spielstände:** Neue Klasse, ältere Spielstände nicht ladbar.

**Details:** [SLAVE-MINER](SLAVE-MINER.md). KI: [AF-0012](#advanced-ai-slave-miner-af-0012).

### Sammler arbeiten nach Dockverlust weiter

**Zweck:** Ein Sammler, dessen Raffinerie zerstört oder verkauft wurde, nimmt die
Arbeit wieder auf, sobald eine neue fertig ist (TS ließ ihn für immer stehen).

**INI:** Keine. Gilt für alle `Harvester=yes` und Weed Eater. Vom Spieler
angehaltene Sammler und Teammitglieder bleiben unberührt.

**Status:** **offen** (Tests in der Doku aufgeführt, kein Ergebnis vermerkt).

**Details:** [SLAVE-MINER – Harvester](SLAVE-MINER.md#harvester-weiterarbeiten-nach-dockverlust).

---

## Infanterie

### Heilende Ingenieure (AF-0003)

**Zweck:** Infanterie, die Ingenieur ist und zugleich heilt (Waffe mit negativem
Schaden), behandelt Ziele als Patienten statt als Übernahmeziele. Sie sucht in Guard
selbst Patienten und läuft in Hunt/Area Guard nicht in Fahrzeuge hinein.

**INI:** Kein neuer Key. Laut Code gilt es für Infanterie, die als Ingenieur zählt
(`Engineer=yes`) und deren Waffe negativen Schaden macht.

**Status:** **nicht belegt** – kein Detail-Dokument, nur Commit `aca99e7e`.

---

## Superwaffen

### Framework für neue Superwaffen-Typen

**Zweck:** Neue Werte für `Type=` zusätzlich zu den sieben TS-Typen, die
unverändert bleiben.

**INI** (RULES.INI)

```ini
[SuperWeaponTypes]
8=MyReveal

[MyReveal]
Type=PsychicReveal
Action=...                    ; wie bisher
SW.Range=3                    ; Wirkungsradius in Zellen; bei TS-Typen nur Anzeige
SW.RangeIndicator=            ; nur Anzeige-Radius
SW.ShowRange=yes
SW.RangeIndicatorColor=       ; R,G,B, Standard Hausfarbe
SW.Animation=                 ; Animation auf der Zielzelle
SW.AnimationHeight=0
SW.AnimationVisibility=all    ; all, owner, allies, enemies
SidebarPalette=               ; eigene Cameo-Palette
```

**Status:** **bestätigt** für Framework und `PsychicReveal` (Mensch und KI,
Save/Load). Multiplayer offen. Für die übrigen Typen nennt die Doku keinen
Teststand.

**Spielstände:** Neue Felder; Save-Version zuletzt `0x210003`/`0x210004`.

**Details:** [NEW-SUPERWEAPON-TYPES](NEW-SUPERWEAPON-TYPES.md)
([englisch](NEW-SUPERWEAPON-TYPES-EN.md)).

### Die neuen Typen

| `Type=` | Wirkung | Wichtigste Keys | Standard-Radius |
| --- | --- | --- | --- |
| `PsychicReveal` | deckt Gebiet auf | `SW.Range`, `Reveal.Delay` | 3 (1–10) |
| `SpyPlane` | Aufklärungsflug | `SpyPlane.Type` (Pflicht), `SpyPlane.Count` | 5 |
| `ParaDrop` | Fallschirmjäger | `ParaDrop.Aircraft`, `ParaDrop.Types`, `ParaDrop.Num` (auch an der Side) | – |
| `ParaBomb` | Fallschirmbomben | `ParaBomb.Aircraft`, `ParaBomb.Weapon`, `ParaBomb.Bombs`, `ParaBomb.Count` (auch an der Side) | – |
| `IronCurtain` | Unverwundbarkeit | `IronCurtain.Duration`, `IronCurtain.KillInfantry`, `[AudioVisual] IronCurtainTint` | 1.5 |
| `LightningStorm` | Blitzsturm | `Lightning.*` | 10 |
| `GeneticMutator` | Infanterie verwandeln | `Mutate.Into`, `Mutate.*` | 1.5 |
| `ForceShield` | Schutzschild, danach Stromausfall | `ForceShield.*`, `[AudioVisual] ForceShieldTint` | 4 |
| `PsychicDominator` | Einheiten übernehmen | `Dominator.*`; TechnoType `ImmuneToPsionics` | 3 |
| `ChronoSphere` | Teleport mit zwei Klicks | `Chrono.*`; `[AudioVisual] SinkingSpeed` | 1.5 |
| `VeinBloom` | wachsendes Veinfeld, optional Monster | `Veins.*` | 3 |
| `EggDrop` | Infanterie in Kapseln | `Pod.*` | 2 |
| `FiendSwarm` | Tiberium-Kreaturen | `Fiend.*` | 3 |

Alle Werte und Standards stehen in [NEW-SUPERWEAPON-TYPES](NEW-SUPERWEAPON-TYPES.md).

### Trigger-Aktionen 140–153

| ID | Aktion |
| --- | --- |
| 140 | Paradrop Team at Waypoint |
| 141 | Parabombs at Waypoint |
| 142–152 | „… at Waypoint“ für PsychicReveal, SpyPlane, IronCurtain, LightningStorm, GeneticMutator, ForceShield, PsychicDominator, ChronoSphere, VeinBloom, EggDrop, FiendSwarm |
| 153 | Chrono Team at Waypoint |

Die Werte kommen von der ersten Superwaffe mit passendem `Type=`. Das Haus des
Triggers braucht die Superwaffe nicht zu besitzen.
Details: [Trigger-Aktionen](NEW-SUPERWEAPON-TYPES.md#trigger-aktionen-für-die-übrigen-superwaffen-142153).

### Veinhole-Todesanimation und Sinkgeschwindigkeit

```ini
; RULES.INI
[AudioVisual]
VeinholeDeathAnim=VHDIE ; Standard none: Monster verschwindet wie im Original
SinkingSpeed=1.0        ; Faktor für das Versinken (Eisbruch, ChronoSphere ins Wasser)
```

Gilt für alle Veinhole-Monster, auch die der Karte.
Details: [Todes-Animation](NEW-SUPERWEAPON-TYPES.md#todes-animation-des-veinhole-monsters).

---

## Waffen: Gatling

**Zweck:** Gatling-Waffen wie in Yuri's Revenge: Die Waffe dreht beim Feuern hoch
und wechselt in stärkere Stufen, ohne Ziel dreht sie wieder herunter.

**INI** (RULES.INI, Einheit, Infanterie, Flugzeug oder Gebäude)

```ini
[MYUNIT]
IsGattling=yes          ; Standard no
WeaponStages=3          ; 1–8, Standard 1
RateUp=1                ; Drehwert pro Frame beim Feuern
RateDown=2              ; pro Frame ohne Feuern; 0 = sofort auf Stufe 1
Stage1=50               ; ab hier Stufe 2
Stage2=100              ; ab hier Stufe 3
Stage3=150              ; letzter Wert = höchster Drehwert
Weapon1=GatStage1       ; Stufe 1, Bodenziele (Weapon2 = Luftziele)
Weapon3=GatStage2       ; Stufe 2, Bodenziele (Weapon4 = Luftziele)
Weapon5=GatStage3       ; Stufe 3, Bodenziele (Weapon6 = Luftziele)
```

Für Elite-Objekte gibt es `EliteStageN=` und `EliteWeaponN=`, in der ART.INI
`WeaponNFLH=` und `EliteWeaponNFLH=`.

**Bedingungen:** Jede Stufe braucht ihre Bodenwaffe (ungerade Nummer), sonst hört
das Objekt in dieser Stufe auf zu schießen. Luftwaffen dürfen fehlen, dann feuert
die Bodenwaffe. Noch nicht eingebaut: Dauerton und drehende Turm-Animation.

**Status:** **teilweise.** Bestätigt mit einem Fahrzeug: Hoch- und Herunterdrehen,
drei Stufen, Luftziele, Save/Load. Offen: Gebäude, Infanterie, Flugzeuge,
Elite-Werte, Multiplayer.

**Spielstände:** Neue gespeicherte Daten, ältere Spielstände nicht ladbar.

**Details:** [YR-FEATURES](YR-FEATURES.md#gatling) ([englisch](YR-FEATURES-EN.md)).

---

## Waffen: Magnetron

**Zweck:** Magnetron wie in Yuri's Revenge: Die Waffe hebt ein Fahrzeug an, zieht
es schwebend zum Schützen und lässt es dort fallen.

**INI** (RULES.INI)

```ini
[MyMagnetWarhead]
IsLocomotor=yes             ; Standard no; hebt an, statt Schaden zu machen
FallDamage=25%              ; Sturzschaden (Anteil der maximalen Stärke); Standard 0 wie YR
CloakWhileLifted=yes        ; no = gehaltene Fahrzeuge können sich nicht tarnen (wie YR)
FallBounce=yes              ; federt nach dem Aufprall nach
FallRocking=1.0             ; Stärke des Wippens, 0 = aus (nur Voxel)
FallAnim=                   ; Staub beim Aufprall, muss von selbst enden
FallSound=                  ; Ton beim Aufprall

[MyVehicle]
Size=1                      ; muss kleiner sein als Damage= der Waffe

[CombatDamage]
FallingDamageMultiplier=1.0 ; Schaden an der Umgebung, wenn das Fahrzeug zerschellt
CurrentStrengthDamage=yes   ; no = mit maximaler Stärke rechnen
```

**Bedingungen:** Nur Bodenfahrzeuge, Tunnelfahrzeuge nur an der Oberfläche. Gegen Infanterie und Gebäude braucht die
Einheit eine Zweitwaffe; gegen Fahrzeuge nimmt sie immer die Magnetwaffe (wie YR).
Ein Fahrzeug kann nur von einem Magnetron gleichzeitig gehalten werden. Bewegt sich der Schütze, fällt das Fahrzeug sofort.
Auf Fahrzeugen, Gebäuden und unpassierbarem Boden zerschellt es, im Wasser sinkt es.
Schwebehöhe und Tempo kommen aus `[JumpjetControls]`.

**Schatten:** SHP-Fahrzeuge werfen in der Luft ihre Silhouette auf den Boden, wie Jumpjet-Infanterie.
Beim Nachfedern gilt der Schatten aus der SHP.

**Abweichung von YR:** Sturzschaden (`FallDamage=`) und Aufprall (`FallBounce=` usw.) sind neu, gelandete Flugzeuge
lassen sich nicht anheben. Den sichtbaren Strahl schaltet `IsMagBeam=yes` ein, siehe
[Magnetstrahl](#waffen-magnetstrahl-und-schallstrahl).

**Status:** Im Spiel getestet.

**Spielstände:** Neue gespeicherte Daten, ältere Spielstände nicht ladbar.

**Details:** [YR-FEATURES](YR-FEATURES.md#magnetron) ([englisch](YR-FEATURES-EN.md)).

---

## Waffen: Magnetstrahl und Schallstrahl

**Zweck:** Der violette Magnetstrahl aus Yuri's Revenge und Einstellungen für das
Aussehen des Schallstrahls (Disruptor). Vorlage für die `SonicBeam…`-Schlüssel ist
Vinifera [PR 548](https://github.com/Vinifera-Developers/Vinifera/pull/548).

**INI** (RULES.INI)

```ini
[MyWeapon]
IsMagBeam=yes                       ; Magnetstrahl; Standard no

; für IsSonic=yes und IsMagBeam=yes, alle optional
SonicBeamColor=255,80,0             ; ohne: Tönung der Strahlart
SonicBeamAlpha=0.5                  ; Deckkraft der Farbe
SonicBeamIsClear=no                 ; yes = nur Verzerrung, keine Farbe
SonicBeamSineDuration=0.125         ; Dichte und Tempo der Wellen
SonicBeamSineAmplitude=12.0         ; Stärke der Wellen
SonicBeamOffset=0.49
SonicBeamSurfacePattern=circle      ; circle, ellipse, rhombus, square
SonicBeamSinePattern=circle         ; circle, square, sawtooth, triangle
SonicBeamStartPinLeft=30,-100,0     ; Ecken in Lepton: längs, quer
SonicBeamStartPinRight=30,100,0
SonicBeamEndPinLeft=-30,-100,0
SonicBeamEndPinRight=-30,100,0
```

**Bedingungen:** `IsMagBeam=` ist nur die Optik, der Strahl macht unterwegs keinen
Schaden. Er bleibt, solange das Fahrzeug gehalten oder das Ziel angegriffen wird.
Näher als 240 Lepton entsteht kein Strahl (wie YR).

**Fehlerbehebung:** Schallstrahlen lesen keine Pixel mehr außerhalb des Bildes
(möglicher Absturz am Bildrand).

**Status:** Im Spiel getestet.

**Spielstände:** Neue gespeicherte Daten, ältere Spielstände nicht ladbar.

**Details:** [YR-FEATURES](YR-FEATURES.md#magnetstrahl-und-schallstrahl) ([englisch](YR-FEATURES-EN.md)).

---

## Waffen: Mind Control

**Zweck:** Gedankenkontrolle wie in Yuri's Revenge: Die Waffe übernimmt ihr Ziel.
Stirbt der Kontrolleur, kehrt es zu seinem Besitzer zurück.

**INI** (RULES.INI)

```ini
[MyControlWarhead]
MindControl=yes                     ; Standard no; übernimmt, statt Schaden zu machen

[MyControlWeapon]
Damage=1                            ; Anzahl gleichzeitig kontrollierter Ziele
InfiniteMindControl=no              ; yes = beliebig viele, aber Überlastung (Superhirn)

[MyUnit]
ImmuneToPsionics=yes                ; nicht kontrollierbar; Standard no, bei Gebäuden yes
PipScale=MindControl                ; belegte Plätze als Pips

[CombatDamage]
ControlledAnimationType=MYANIM      ; Animation über kontrollierten Einheiten
MindControlAttackLineFrames=15      ; Linie nach der Übernahme
OverloadCount=3,5,8,12              ; Überlastung: Stufen, Schaden, Abstand in Frames
OverloadDamage=0,10,20,40
OverloadFrames=30,30,30,30

[AudioVisual]
YuriMindControlSound=
MindClearedSound=
MasterMindOverloadDeathSound=

[General]
AICaptureNormal=100                 ; KI: Team, Grinder, Bioreaktor, Jagen, Nichts (Prozent)
```

**Bedingungen:** Kontrollierte Einheiten und Kontrolleure mit Zielen können nicht in
Transporter. Iron Curtain, Force Shield und ein Magnetron schützen vor der Übernahme.
Ein kontrolliertes MBF bleibt als Bauhof kontrolliert.

**Abweichung von YR:** Kein Grinder und kein Bioreaktor. Auch an der Sekundärwaffe möglich.

**Status:** Im Spiel getestet.

**Spielstände:** Neue gespeicherte Daten, ältere Spielstände nicht ladbar.

**Details:** [YR-FEATURES](YR-FEATURES.md#mind-control) ([englisch](YR-FEATURES-EN.md)).

---

## Waffen: Terror Drone

**Zweck:** Parasiten wie die Terror Drone in Yuri's Revenge: Die Einheit springt in ihr
Ziel, beschädigt es von innen und kommt nach dessen Zerstörung wieder heraus.

**INI** (RULES.INI)

```ini
[MyDroneWarhead]
Parasite=yes                        ; Standard no; Schütze springt in das Ziel
Paralyzes=0                         ; Frames, die ein Biss das Fahrzeug anhält

[MyDroneWeapon]
Damage=50                           ; Schaden pro Biss
ROF=60                              ; Abstand der Bisse in Frames

[MyDrone]
SuppressionThreshold=10             ; stärkere Treffer auf das Opfer unterdrücken die Drohne
ChargeSpeedMultiplier=1.5           ; Standard 1.0; läuft beim Angriff schneller (jede Bodeneinheit)

[MyUnit]
Parasiteable=yes                    ; no = nicht befallbar

[MySonicWarhead]
Sonic=no                            ; yes = Treffer wirft die Drohne aus dem Opfer (nicht IsSonic= der Waffe)
```

**Bedingungen:** Nur Fahrzeuge und Infanterie am Boden. Infanterie stirbt sofort. Reparatur,
Iron Curtain und Force Shield töten die Drohne. Befallene Einheiten können nicht in Transporter.

**Abweichung von YR:** Kein Riesenkrake, keine Flugzeuge als Opfer. Auch an der Sekundärwaffe möglich.
Die Einheit selbst fliegt ins Ziel, nicht das Projektil.

**Status:** Befall und Sprung im Spiel getestet, schnelleres Laufen nach der Korrektur und Auswurf mit `Sonic=` noch nicht.

**Spielstände:** Neue gespeicherte Daten, ältere Spielstände nicht ladbar.

**Details:** [YR-FEATURES](YR-FEATURES.md#terror-drone-parasit) ([englisch](YR-FEATURES-EN.md)).

---

## Sprengköpfe: Strahlung

**Zweck:** Strahlung wie in Yuri's Revenge: Ein Sprengkopf hinterlässt eine
leuchtende Strahlungsquelle, die Bodeneinheiten schadet und abklingt.

**INI** (RULES.INI)

```ini
[MyRadWarhead]
RadLevel=300            ; Standard 0 = keine Strahlung
RadSpread=-1            ; Radius in Zellen; -1 = CellSpread

[MyUnit]
ImmuneToRadiation=no

[Radiation]
RadSiteWarhead=RadSite  ; Pflicht, sonst kein Schaden
RadDurationMultiple=1
RadApplicationDelay=16
RadLevelMax=500
RadLevelDelay=90
RadLightDelay=90
RadLevelFactor=0.2
RadLightFactor=0.1
RadTintFactor=1.0
RadColor=0,255,0
```

**Abweichung von YR:** `RadLevel=` steht am **Sprengkopf**, nicht an der Waffe.
Gebäude, fliegende Einheiten und Passagiere nehmen keinen Schaden.
Noch nicht eingebaut: Desolator-Verhalten, Strahlungstypen pro Waffe, Strahlung
durch Trigger oder Superwaffe.

**Status:** **bestätigt** (Schaden, Abklingen, Licht, Todesanimation).
Save/Load steht im Testplan; ein Ergebnis ist nicht vermerkt.

**Spielstände:** Neue gespeicherte Daten, ältere Spielstände nicht ladbar.

**Details:** [YR-FEATURES](YR-FEATURES.md#radiation) ([englisch](YR-FEATURES-EN.md)).

---

## Grafik

### Eigene Paletten

**Zweck:** Eigene `.PAL`-Dateien pro Objekt, wie in Yuri's Revenge/Ares.

**INI**

```ini
; ART.INI, Bildsektion
[MYUNIT]
Palette=custom          ; ohne Endung: CUSTOMTEM.PAL usw., sonst CUSTOM.PAL
CameoPalette=mycameo.pal

[MYEXPLOSION]           ; Animation
Palette=fire
AltPalette=yes          ; Hausfarbe des Besitzers

; RULES.INI
[MyProjectile]
FirersPalette=yes       ; Hausfarbe des Schützen

[MySuperWeapon]
SidebarPalette=mysw.pal
```

**Gilt für:** SHP-Infanterie, -Fahrzeuge, -Flugzeuge, Gebäudekörper und deren
Animationen, freie Animationen, Terrain, Overlays, Mauern, Projektile (SHP und
Voxel), Cameos, Voxel-Einheiten, Partikel.
**Ausnahmen:** Tiberium, Veins, Brücken, Gebäude mit `TerrainPalette=yes`,
Gebäude-Voxeltürme. Einträge 16–31 werden durch die Hausfarbe ersetzt (Techno-
Objekte), 240–254 werden nicht abgedunkelt.

**Status:** **teilweise.** Im Spiel getestet: Gebäude, Gebäudeanimationen, freie
Animationen, Remap, Terrain, Overlays, Mauern, Projektile, Cameos. Nicht getestet:
Voxel, Voxel-Projektile, Partikel.

**Spielstände:** Palettennamen werden gespeichert.

**Details:** [CUSTOM-PALETTES](CUSTOM-PALETTES.md).

### Schatten für Voxel-Türme

**Zweck:** Voxel-Türme und -Rohre von Fahrzeugen und Gebäuden werfen Schatten.

```ini
; RULES.INI
[AudioVisual]
DrawTurretShadow=no     ; für alle Voxel-Türme

; ART.INI, Fahrzeug oder Gebäude
TurretShadow=           ; überschreibt DrawTurretShadow
UseTurretShadow=no      ; wie YR: Turm statt Wanne wirft den Schatten
```

**Ausnahme:** Türme von SHP-Fahrzeugen bekommen keinen eigenen Schatten.
SHP-Animationen und SHP-Gebäudetürme nutzen `Shadow=yes` aus Vinifera.

**Status:** **bestätigt.**

**Spielstände:** Laut Doku neue Typdaten, ältere Spielstände nicht ladbar.

**Details:** [YR-FEATURES – Schatten](YR-FEATURES.md#schatten-für-türme-und-animationen).

### Silhouetten verdeckter Einheiten

**Status:** **teilweise.** Im Spiel bestätigt: Silhouetten, Umrandung und Gebäudeanimationen. Noch nicht einzeln bestätigt: Voxel-Geschütze und Fabriktore, Multiplayer.

Fahrzeuge und Infanterie hinter Gebäuden, Cliffs, Bäumen und Ähnlichem
erscheinen dort halbtransparent in ihrer Hausfarbe. Gefärbt werden nur die
wirklich verdeckten Pixel, der sichtbare Teil bleibt normal. Eine kräftige,
zwei Pixel breite Umrandung in heller Hausfarbe hebt sie vom Gebäude ab.

In `SUN.INI` (Wahl des Spielers):

```ini
[Options]
UnitSilhouettes=yes     ; Standard yes
```

In `RULES.INI`:

```ini
[AudioVisual]
EnemySilhouettes=yes    ; Standard yes; bei no nur eigene und verbündete Einheiten
```

- Auch Gebäudeanimationen (z. B. Radarschüsseln), Voxel-Geschütze und Fabriktore verdecken Einheiten. Mindestens halb durchsichtige Animationen zählen nicht.
- Unter 15 % Verdeckung gibt es keine Silhouette, bis 40 % blendet sie ein.
- Keine Silhouette unter Shroud und Fog, bei nicht erfassten getarnten Gegnern, unter der Erde, beim Versinken und auf der Grundfläche von Gebäuden (Waffenfabrik, Raffinerie, Tor).
- Verkleidete gegnerische Infanterie erscheint in der Farbe des Spielers, wie ihre Grafik.
- Sehr dunkle Hausfarben werden aufgehellt.
- Flugzeuge haben keine Silhouette.
- Rein visuell: kein Einfluss auf die Multiplayer-Synchronität.
- **Spielstände:** `EnemySilhouettes` wird gespeichert. Spielstände älterer Builds werden abgelehnt.

### Fahrzeugspuren

**Status:** **teilweise.** Bestätigt: Strecken, Kurven, Drehen auf der Stelle, Ausblenden, Laden von Spielständen und Abschalten mit `VehicleTracks=no`. Noch nicht getestet: Multiplayer.

Fahrzeuge hinterlassen beim Fahren zwei Spuren am Boden. Sie bleiben die erste
Hälfte ihrer Zeit voll sichtbar und blenden danach aus. Die Spuren folgen der
Bodenhöhe und damit auch Schrägen.

In `ART.INI`:

```ini
[GEFAEHRT]              ; Image-Sektion des Fahrzeugs
TrackMarks=yes          ; Standard no: hinterlässt Spuren
TrackMarkTreads=        ; Kettenmuster statt durchgehender Reifenspur; Standard no bei Radfahrzeugen (RULES.INI: Crusher=no ohne SpeedType, oder SpeedType=Wheel), sonst yes
TrackMarkOnRoads=no     ; auch auf Straßen
TrackMarkOffset=50      ; Leptons von der Fahrzeugmitte bis zur Mitte einer Spur (0-256)
TrackMarkWidth=28       ; Breite einer Spur in Leptons (1-128)
TrackMarkColor=90,70,50 ; Tönung des Bodens; dunklere Werte dunkeln stärker ab
TrackMarkOpacity=50     ; Stärke in Prozent (0-100)
TrackMarkDuration=450   ; Frames bis zum Verschwinden (1-9000)
```

- Durchgehende Spuren gibt es nur mit dem Drive-Locomotor, Fußabdrücke (siehe unten) bei Mechs. Schwebefahrzeuge und Infanterie hinterlassen nichts. Tunnelfahrzeuge hinterlassen nur Spuren, solange sie über der Erde fahren.
- Dreht ein Fahrzeug auf der Stelle, verbindet ein Bogen die alte und die neue Spur. Er erscheint erst beim Weiterfahren.
- Keine Spuren auf Wasser, Eis, Fels, Schienen, Brücken und unter Gebäuden.
- Getarnte Fahrzeuge hinterlassen keine. Gegnerische Fahrzeuge nur dort, wo der Spieler sie sieht.
- Es gibt höchstens 16384 Spurstücke, danach verschwinden die ältesten zuerst.
- Der Zeichenaufwand wächst mit der Zahl der sichtbaren Spurstücke, also mit Fahrzeugzahl und `TrackMarkDuration`.
- Bei Detailstufe 0 (niedrig) werden keine Spuren gezeichnet.
- Jeder Spieler kann Spuren und Fußabdrücke für sich abschalten, mit `VehicleTracks=no` unter `[Options]` in der `SUN.INI` (Standard `yes`). Sie werden dann auch nicht erzeugt. Der Wert wird beim Spielstart gelesen, steht nicht im Spielstand und darf im Multiplayer verschieden sein.
- Wird der Boden durch Explosionen verformt, verschwinden die Spuren dort.
- Rein visuell: kein Einfluss auf die Multiplayer-Synchronität.
- **Spielstände:** Die Spuren werden nicht gespeichert, die neuen Typ-Werte schon. Spielstände älterer Builds werden abgelehnt.

#### Fußabdrücke von Mechs

**Status:** Im Spiel getestet, Multiplayer noch nicht.

Einheiten mit dem Mech-Locomotor hinterlassen mit `TrackMarks=yes` statt
durchgehender Spuren einzelne Abdrücke, abwechselnd links und rechts. Ein
Abdruck entsteht, wenn der Fuß in der Laufanimation aufsetzt. Die Werte für
Farbe, Stärke, Dauer und Straßen gelten wie bei Fahrzeugen, `TrackMarkTreads`
hat keine Wirkung.

```ini
[MECH]                    ; Image-Sektion der Einheit
TrackMarks=yes
TrackMarkOffset=50        ; Leptons von der Mitte bis zur Mitte eines Fußes (0-256)
TrackMarkWidth=28         ; Breite eines Abdrucks in Leptons (1-128)
TrackMarkLength=100       ; Länge eines Abdrucks in Leptons (1-256)
TrackMarkStepFrames=0,7   ; Laufbild, in dem der linke und der rechte Fuß aufsetzt (ab 0); Standard 0 und WalkFrames/2
TrackMarkStepAhead=0      ; wie weit vor der Einheit der Fuß aufsetzt, in Leptons (-256 bis 256)
TrackMarkPixelShift=0     ; Abdrücke so viele Pixel nach unten schieben, falls die Grafik tiefer steht (-24 bis 24)
```

An den Grafiken gemessene Werte:

| Sektion | Offset | Width | Length | StepFrames | StepAhead | PixelShift |
|---|---|---|---|---|---|---|
| MMCH (Titan) | 45 | 60 | 115 | 0,7 | 55 | 3 |
| SMECH (Wolverine) | 32 | 45 | 70 | 6,0 | 35 | 0 |
| JUGGER (Juggernaut) | 66 | 80 | 125 | 0,7 | 65 | 0 |

- Gesetztes `TrackMarkStepFrames` schaltet auch bei anderen Einheiten mit Laufanimation auf Fußabdrücke um.
- Tritt eine Einheit auf der Stelle, kommt kein weiterer Abdruck dazu.

#### Abdrücke von Mehrbeinern

**Status:** Im Spiel getestet, Multiplayer noch nicht.

Für Einheiten mit mehr als zwei Beinen wird jedes Aufsetzen einzeln angegeben,
bis zu acht Einträge:

```ini
[WALKER]                     ; Image-Sektion der Einheit
TrackMarks=yes
TrackMarkLeg1=0,121,-68      ; Laufbild (ab 0), Leptons zur Seite (negativ = links), Leptons nach vorn (negativ = hinten)
TrackMarkLeg2=4,72,120       ; ... bis TrackMarkLeg8
```

Breite, Länge, `TrackMarkPixelShift`, Farbe, Stärke und Dauer gelten für alle
Beine. `TrackMarkOffset`, `TrackMarkStepFrames` und `TrackMarkStepAhead` haben
dann keine Wirkung. Der Locomotor spielt keine Rolle, die Einheit braucht aber
eine Laufanimation (`WalkFrames`). Zeilen ohne drei Werte werden ignoriert.

An den Grafiken gemessene Werte:

| Sektion | Leg1 | Leg2 | Leg3 | Leg4 | Width | Length | PixelShift |
|---|---|---|---|---|---|---|---|
| REAPER (Cyborg Reaper) | 0,121,-68 | 4,72,120 | 6,-102,-74 | 10,-71,122 | 26 | 26 | -2 |
| HMEC (Mammoth Mk. II) | 0,-86,181 | 4,86,-73 | 10,86,181 | 14,-86,-73 | 91 | 108 | 5 |
| SPITTER | 0,162,146 | 0,141,-109 | 8,-155,103 | 8,-154,-74 | 32 | 32 | -1 |
| SCDRON (Scrin Drone) | 0,-70,-42 | 0,69,90 | 3,-65,93 | 3,67,-45 | 24 | 24 | -1 |
| GDICRAWL (GDI Crawler) | 18,-198,-158 | 24,-197,343 | 41,198,-158 | 47,199,343 | 118 | 151 | 0 |

Die Laufanimation des GDI Crawlers enthält zwei Schrittfolgen. Er braucht
zusätzlich Leg5 bis Leg8: `66,-198,-158`, `72,-197,343`, `89,200,-158`, `96,200,345`.

Die Werte ermittelt das Werkzeug [tools/trackmarks](../tools/trackmarks/README.de.md),
auch für Fahrzeuge und Zweibeiner.

- **Spielstände:** Die Werte liegen in den gespeicherten Typdaten, ältere Spielstände werden abgelehnt.
- Infanterie (z. B. Tiberian Fiend) hinterlässt weiterhin keine Abdrücke.

---

## Künstliche Intelligenz

### Advanced AI: Aktivierung und Basenbau (AF-0009)

**Zweck:** Eigene Gebäudeplanung für Computer-Häuser nach dem Vorbild von DTA:
Strom, Raffinerien zu guten Feldern, Fabriken, Technologie, Abwehr.

**INI**

```ini
[AI]                    ; RULES.INI oder in der Szenario-Datei (z. B. spawnmap.ini)
UseAdvancedAI=yes       ; Standard no
```

**Bedingungen:** Nur Computer-Häuser, keine Beobachter. Ein Key nur in
`SPAWN.INI [AI]` wird nicht übernommen. Jedes Laden der Rules setzt den Wert
zurück. Benötigt den TS++-Stand mit zwei neuen Bindings (siehe AF-0009).

**Status:** **teilweise.** Bestätigt: Umschalten, Basenbau nach MCV, Fallback,
Stromplanung (GDI-Turbinen, Nod-Kraftwerke). Viele spätere Schritte (B2a bis C3a)
laut Tabelle in AF-0009 statisch geprüft, Ingame-Abnahme offen.

**Spielstände:** Basis `0x200000`; der Multiplayer-Abgleich prüft die Einstellung.

**Details:** [AF-0009](AF-0009.md), Analyse
[AF-0009 Bauziele](AF-0009-unit-ai-analysis.md).

### Advanced AI: Einheitenproduktion und Taktiken (AF-0009U)

**Zweck:** DTA-Einheitenproduktion: Taktiken, dynamische Teams, Einheitenwahl nach
Waffenwert gegen die Feindzusammensetzung.

**INI** (RULES.INI, `[AI]`, Standardwerte)

```ini
[AI]
AdvancedAIUnitProduction=yes
AdvancedAISameUnitAntiBias=0.1
AdvancedAIOverweightedArmorTypeAntiBias=5.0
AdvancedAIOffensiveWeaponValueMultiplier=50
AdvancedAISkipInfantryProductionValueThreshold=50
AdvancedAIConditionalSkipInfantryProductionValueThreshold=100
AdvancedAIVulnerableBuildingMaxThreat=50
AdvancedAILightlyDefendedBuildingMaxThreat=500
AdvancedAIMaxTeamSize=20
AdvancedAITeamInfantryCostPunishmentThreshold=3000
AdvancedAICheapInfantryCostThreshold=500
AdvancedAITeamCheapInfantryMax=30
AdvancedAITacticSelectionDelay=0,300,900
AdvancedAISelfDefense=yes
AdvancedAIEngineerCapture=yes
AdvancedAIKeepDefaultTactics=no
AdvancedAIDefenseSpread=yes
AdvancedAIRichFunds=8000
AdvancedAIHarvestersPerRefinery=2   ; 1–5

[AdvancedAIGroundTactics]           ; ebenso AdvancedAIAirTactics, AdvancedAINavalTactics
0=MyDirectAttack

[CAHOSP]                            ; BuildingType
AIEngineerCapture=yes               ; Standard no
```

**Bedingungen:** `UseAdvancedAI=yes`, Computer-Haus, nur **Skirmish und
Multiplayer**. Kampagnen behalten ihre TeamTypes. Ohne eigene Taktiken gelten
eingebaute Standardtaktiken (`AFAI_*`).

**Ersatz-MBF:** Verliert die KI ihren Bauhof, bestellt sie aus `BaseUnit=` nur ein
MBF, das ihre Fraktion bauen darf (`Owner=`, `RequiredHouses=`, `ForbiddenHouses=`,
`TechLevel=`). Vorher bestellte Nod bei `BaseUnit=GMCV,NMCV` immer wieder `GMCV`.
Im Log bestätigt: `GMCV` abgelehnt, `NMCV` bestellt.

**Status:** **offen** laut Kopf der Doku (implementiert und gebaut; Ingame-,
Savegame- und Multiplayer-Abnahme ausstehend). Die Doku enthält Nachbesserungen
nach Skirmish-Logs.

**Spielstände:** Basis `0x210000`; Multiplayer-Abgleich mit Revision 17.

**Details:** [AF-0009U](AF-0009U.md).

### Advanced AI: mobile Waffenfabriken (AF-0011)

**Zweck:** Die KI baut eine mobile Waffenfabrik (`DeploysInto=` auf ein Gebäude mit
`IsMobileWar=yes`) und entfaltet sie an einem Frontpunkt.

```ini
[AI]
AdvancedAIMobileWarFactory=yes
AdvancedAIMobileWarFactoryDelay=5400          ; Frames (6 Minuten)
AdvancedAIMobileWarFactoryRebuildDelay=2700   ; 3 Minuten
AdvancedAIMobileWarFactoryReserve=1000
AdvancedAIMobileWarFactoryFrontRatio=40       ; 10–80
AdvancedAIMobileWarFactorySafeDistance=12     ; 0–40
AdvancedAIMobileWarFactoryRelocateDistance=20 ; 0 = nie umziehen
AdvancedAIMobileWarFactoryRelocateDelay=4500  ; 5 Minuten
```

**Bedingungen:** Advanced AI aktiv, feste Waffenfabrik vorhanden, Typ für die KI
baubar. Hinweis der Doku: `MOBWARG` ist in den Aftermath-INIs `TechLevel=-1`, also
nur Nod (`MOBWARN`) nutzbar.

**Status:** **teilweise.** Im Skirmish getestet: Bau, Fahrt, Entfalten am Frontpunkt.
Offen: Umzug, Save/Load, Multiplayer.

**Spielstände:** Neue Hausdaten, ältere Spielstände nicht ladbar.

**Details:** [AF-0011](AF-0011-MOBILE-WAR-FACTORY.md).

### Advanced AI: Slave Miner (AF-0012)

**Zweck:** Die KI baut Slave Miner, schickt sie zu entfernten Feldern und ordnet
mobilen Raffinerien feste Sammler zu.

```ini
[AI]
AdvancedAISlaveMiner=yes
AdvancedAISlaveMinerDelay=7200          ; 8 Minuten
AdvancedAISlaveMinerRebuildDelay=2700
AdvancedAISlaveMinerMax=2               ; 0–10
AdvancedAISlaveMinerReserve=1500
AdvancedAISlaveMinerFieldValue=10000
AdvancedAISlaveMinerRefineryDistance=15 ; 0–100
AdvancedAISlaveMinerEnemyDistance=25    ; 0–100
AdvancedAISlaveMinerMaxTravel=40        ; 0–200, 0 = beliebig
AdvancedAIMobileRefineryHarvesters=-1   ; -1 = AdvancedAIHarvestersPerRefinery
```

**Status:** **offen** (kompiliert, laut Doku im Spiel nicht getestet).

**Spielstände:** Neue Hausdaten, ältere Spielstände nicht ladbar.

**Details:** [AF-0012](AF-0012-SLAVE-MINER-AI.md).

### KI-Änderungen ohne Advanced AI

- `[AI] AIVeinPathCost=10` – Computer-Einheiten umfahren schädliche Veins, außer
  sie sind immun; `0` schaltet ab. Ein anderer Wert als 10 geht in den
  Multiplayer-Abgleich ein.
- Computer-Einheiten wählen keine Ziele mehr, die sie in ihrer Höhe nicht treffen
  können (z. B. fliegende Jumpjets ohne Flugabwehr).
- Computer-Häuser kämpfen gegen bewaffnete Neutral-/Special-Objekte nur zur
  Selbstverteidigung.

**Status:** **nicht belegt** (in [What's New](Whats-New.md) ohne Testangabe).
**Details:** [AF-0009U – Nachbesserungen](AF-0009U.md#nachbesserungen-nach-dem-ersten-skirmish-test).

---

## Benutzeroberfläche

### Beobachter-Kacheln und Beobachter-Uhr (AF-0010)

**Zweck:** Beobachter sehen in der Sidebar pro Spieler eine Kachel (Geld, Strom,
Abschüsse) und statt des Geldes die Spielzeit.

```ini
; RULES.INI
[GDI]                       ; Side
ObserverTileBackground=     ; Standard OBS<Side>, z. B. OBSGDI (PNG/BMP/PCX vor SHP)
ObserverTileIcon=           ; Standard OBS<Side>I, z. B. OBSGDII
```

**Status:** **nicht belegt.** **Spielstände:** Die Uhr wird gespeichert.
**Details:** [User Interface – Spectator Info Tiles](User-Interface.md#spectator-info-tiles).

### Reichweitenanzeige (AF-0002)

AF-0002 (Commit `bc864d14`) zeichnete Waffenreichweiten in Hausfarbe. Diese Funktion
ist im aktuellen Code nicht mehr vorhanden; heute gelten die Reichweitenanzeigen aus
Vinifera 1.1 (`[AudioVisual] ShowRangeIndicators`, siehe
[Range Indicators](New-Features-and-Enhancements.md#range-indicators)).

### Untertitel für Videos

**Status:** **teilweise.** Im Spiel bestätigt: Anzeige der Untertitel. Noch nicht einzeln bestätigt: Laden aus `SUBTITLES.MIX`, Abschalten mit `MovieSubtitles=no`, Multiplayer.

Moderne Vollbildvideos (MP4, WMV, MPG, AVI) zeigen Untertitel aus einer
gleichnamigen SRT-Datei, z. B. `INTRO.SRT` zu `INTRO.MP4`. Ohne SRT läuft das
Video wie bisher. VQA-Videos und Radar-Videos haben keine Untertitel.

In `SUN.INI` (Wahl des Spielers):

```ini
[Options]
MovieSubtitles=yes      ; Standard yes
```

- **Sprache:** Die SRT-Dateien einer Sprache liegen in `SUBTITLES.MIX`. Der Client tauscht beim Sprachwechsel nur diese Datei aus. Sie wird beim Spielstart geladen und hat Vorrang vor `EXPANDxx.MIX`, `ECACHExx.MIX` und `ELOCALxx.MIX`.
- **Client:** `SUBTITLES.MIX` gehört nicht in die Prüfung auf veränderte Dateien, da sie je nach Sprache verschieden ist. Gibt es für eine Sprache keine Untertitel, muss der Client die alte Datei entfernen.
- **Zeichensatz:** UTF-8. Ist die Datei kein gültiges UTF-8, wird sie als Windows-1252 gelesen.
- **Aussehen:** Es gelten die `Subtitle*`-Keys unter `[Ingame]` in der `UI.INI`, wie bei den EVA-Untertiteln. Größen und Ränder beziehen sich bei Videos auf 480 Pixel Bildhöhe und wachsen mit dem Fenster. Die Schrift muss beim Spieler installiert sein und die Zeichen der Sprache enthalten.
- Formatierungen wie `<i>` werden ignoriert.
- Rein visuell: kein Einfluss auf die Multiplayer-Synchronität.
- **Spielstände:** nicht betroffen.

**Details:** [Miscellaneous – Movie Subtitles](Miscellaneous.md#movie-subtitles-aftermath).

---

## Spielstände

- **Laden über Durchläufe hinweg:** Im Einzelspieler-Ladedialog erscheinen auch
  kompatible Spielstände anderer Durchläufe (auch Autosaves). Multiplayer bleibt
  unverändert. Details: [Miscellaneous – Savegame loading](Miscellaneous.md#savegame-loading).
- **Absturz beim wiederholten Laden** behoben (BuildingType-Grafiken nach dem Laden).
- **Save-Basis-Historie** (aus den Detail-Dokumenten): `0x110000` FixedWing C → `0x120000` E →
  `0x130000` G → `0x140000` H → `0x150000` H6A → `0x160000` Custom Foundation →
  `0x170000` D2 → `0x180000` D3 → `0x190000` D3c1 → `0x1A0000` D4b →
  `0x1B0000` D5 → `0x1C0000` BalloonHover → `0x1D0000` FixedWingLandingDir →
  `0x1E0000` WallTower → `0x1F0000` CanReplaceWalls → `0x200000` Advanced AI →
  `0x210000` AF-0009U → aktuell `0x210004` (Beobachter, Superwaffen, VeinBloom,
  FiendSwarm, Vinifera 1.1).

---

## Fehlerbehebungen

Nur im Commit-Verlauf belegt, ohne eigenes Dokument:

- Absturz beim Laden mit Beobachter-Sidebar (`c990dbdb`).
- Heap-Beschädigung durch veraltete Map-Vektoren nach dem Laden (`8ba8b788`).
- Absturz beim Beenden nach dem Laden (Side-Grafiken, `9179eeab`).
- Crash-Log enthält Ausnahme- und Rücksprungadressen (`95a5d399`).
- BalloonHover-Einheiten decken die Karte auf (`86675add`).

---

## Forschungs- und Diagnosedokumente

| Dokument | Inhalt |
| --- | --- |
| [AF-0005A](AF-0005A.md) | Forschung: Custom Foundations in Ares/Phobos und TS |
| [AF-0005D](AF-0005D.md) | Forschung: Geometrie von Produktionsgebäuden |
| [AF-0005D4a](AF-0005D4a-Research.md) | Forschung: Reparaturhalle |
| [AF-0009 Bauziele](AF-0009-unit-ai-analysis.md) | Analyse: Bauziele und Einheitensteuerung |
| [AF-0004G1](AF-0004G1.md), [AF-0004H2](AF-0004H2.md) | Diagnose-Logs für FixedWing |

---

## Dokumentenindex

| Dokument | Abschnitt hier |
| --- | --- |
| [AF-0004A](AF-0004A.md) … [AF-0004H6C](AF-0004H6C.md) | [FixedWing](#fixedwing-starrflügler) |
| [AF-0004B](AF-0004B.md) | [FixedWingLandingDir](#fixedwinglandingdir) |
| [AF-0005A](AF-0005A.md), [AF-0005B](AF-0005B.md), [AF-0005C](AF-0005C.md), [AF-0005C1](AF-0005C1.md), [AF-0005D](AF-0005D.md) | [Custom Foundations](#custom-foundations-freie-gebäudeform) |
| [AF-0005D1](AF-0005D1.md), [AF-0005D2](AF-0005D2.md) | [Infanteriefabrik](#infanteriefabrik-customexitcell) |
| [AF-0005D3](AF-0005D3.md), [AF-0005D3c1](AF-0005D3c1.md), [AF-0005D3c2](AF-0005D3c2.md) | [Helipads](#helipads-und-flugplätze-customdockcell-multidock) |
| [AF-0005D4a](AF-0005D4a-Research.md), [AF-0005D4b](AF-0005D4b.md) | [Reparaturhalle](#reparaturhalle-unitrepaircell) |
| [AF-0005D5](AF-0005D5.md) | [Waffenfabrik](#waffenfabrik-unitfactoryexitcell) |
| [AF-0006](AF-0006.md) | [HVA-Animation](#animierte-hva-modelle-für-flugzeuge) |
| [AF-0007A](AF-0007A.md) | [BalloonHover](#balloonhover-luftschiff), [WallTower](#optionaler-walltower-und-mauer-anschlüsse) |
| [AF-0007B](AF-0007B.md) | [Mauern ersetzen](#gebäude-ersetzen-eigene-mauern) |
| [AF-0009](AF-0009.md), [AF-0009-unit-ai-analysis](AF-0009-unit-ai-analysis.md) | [Advanced AI](#advanced-ai-aktivierung-und-basenbau-af-0009) |
| [AF-0009U](AF-0009U.md) | [Einheitenproduktion](#advanced-ai-einheitenproduktion-und-taktiken-af-0009u) |
| [AF-0011](AF-0011-MOBILE-WAR-FACTORY.md) | [Mobile Waffenfabriken](#advanced-ai-mobile-waffenfabriken-af-0011) |
| [AF-0012](AF-0012-SLAVE-MINER-AI.md) | [Slave Miner KI](#advanced-ai-slave-miner-af-0012) |
| [SLAVE-MINER](SLAVE-MINER.md) | [Slave Miner](#slave-miner) |
| [CUSTOM-PALETTES](CUSTOM-PALETTES.md) | [Eigene Paletten](#eigene-paletten) |
| [NEW-SUPERWEAPON-TYPES](NEW-SUPERWEAPON-TYPES.md) | [Superwaffen](#superwaffen) |
| [YR-FEATURES](YR-FEATURES.md) | [Gatling](#waffen-gatling), [Magnetron](#waffen-magnetron), [Magnetstrahl](#waffen-magnetstrahl-und-schallstrahl), [Mind Control](#waffen-mind-control), [Terror Drone](#waffen-terror-drone), [Strahlung](#sprengköpfe-strahlung), [Turmschatten](#schatten-für-voxel-türme) |
