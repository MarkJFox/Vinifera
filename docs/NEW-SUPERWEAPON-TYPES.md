# Neue Superwaffen-Typen (Framework)

Stand: 2026-11-29, Branch `feature/new-superweapon-types`. Framework und erster Typ `PsychicReveal` im Spiel getestet (Mensch und KI, Aufdecken ohne Höhenverdeckung). Speichern/Laden und Mehrspieler noch nicht geprüft.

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

- `SW.Range=` – Reichweite der Wirkung in Zellen (Gleitkommazahl, wie in Ares). Nur für neue Typen; ohne Angabe gilt der Standard des Typs.
- Unbekannte `Type=`-Namen werden wie im Original ignoriert, im Debug-Log steht eine Warnung.
- Gebäude vergeben die Superwaffe wie bisher über `SuperWeapon=` / `SuperWeapon2=`.

## Verfügbare Typen

### `Type=PsychicReveal`

Deckt die Karte um die Zielzelle für den Besitzer auf (wie Psychic Reveal in Yuri's Revenge). Mit `AllyReveal=yes` in den Rules sehen Verbündete das aufgedeckte Gebiet ebenfalls (Verhalten von `MapClass::Sight_From`).

- `SW.Range=` – Radius in Zellen, Standard 3, gerundet, begrenzt auf 1–10 (TS kann nicht weiter als 10 Zellen auf einmal aufdecken).
- Ziel: jede Zelle im sichtbaren Kartenbereich. Außerhalb zeigt der Cursor `ActionOutOfRange`.
- Der ganze Kreis wird aufgedeckt, unabhängig vom Gelände. Auch mit `RevealByHeight=yes` bleiben höher gelegene Zellen nicht verdeckt (wie bei der Trigger-Aktion „Reveal around waypoint“ mit P4 ≠ 0).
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
IsPowered=true
RechargeTime=1
SidebarImage=PulsIcon          ; vorhandenes Cameo zum Testen
ShowTimer=yes

[GARADR]                       ; zum Test an das GDI-Radar hängen
SuperWeapon=RevealSpecial
```

Prüfpunkte:
1. Radar bauen → Button erscheint in der Sidebar, lädt eine Minute.
2. Klicken → Zielcursor. Auf schwarzes Gebiet klicken → Radius 5 wird aufgedeckt, Ladung startet neu.
3. **Gleicher Cursor wie die Ionenkanone:** Bei gleichzeitig bereiter Ionenkanone muss trotzdem Reveal auslösen (Fix von `From_Action`, siehe unten) und umgekehrt.
4. KI mit Radar: Im Debug-Log (Developer-Modus) erscheint `PsychicReveal: house=...`.
5. Speichern und Laden mit geladener Superwaffe.
6. Im Mehrspieler: Auslösen auf beiden Seiten ohne Desync.

## Funktionsweise

| Stelle | Adresse | Verhalten |
|---|---|---|
| `SuperWeaponTypeClassExtension::Read_INI` | – | liest `Type=`. Neuer Name → `NewType` = Index, Original-`Type` wird auf `SUPER_NONE` gesetzt. Damit fallen alle Original-Prüfungen (`== SUPER_FIRESTORM`, `== SUPER_CHEM_MISSILE`, KI-`switch`, …) ohne Wirkung durch. |
| `SuperClass::Place` | Hook `0x0060BF80` (vor dem `switch` über `Class->Type`) | Original-Typ → weiter im Original. Neuer Typ → `Can_Fire_At` (für den Besitzer) und `Activate`, Zielmodus zurücksetzen, `IsRecalcNeeded`, Rücksprung über den Epilog `0x0060C6D5`. |
| `SuperWeaponTypeClass::What_Action` | bestehender Ersatz `0x0060D6C0` | neuer Typ → `Can_Fire_At` (für `PlayerPtr`) entscheidet zwischen `Action` und `ActionOutOfRange`. |
| `HouseClass::AI_Super_Weapons` | Hook `0x004C9EF8` (vor dem `switch`) | neuer Typ → `AI_Choose_Target`; bei `true` wird `Discharged` mit dem Ziel aufgerufen. Standard: die KI feuert den Typ nicht. |
| `SuperWeaponTypeClass::From_Action` | Ersatz `0x0060D5F0` | gilt für **alle** Superwaffen: Liefert zuerst die Superwaffe, mit der der Spieler gerade zielt, wenn deren `Action=` passt. Das Original liefert immer die erste Superwaffe mit dieser `Action=`, sodass sich zwei Superwaffen mit gleichem Cursor gegenseitig auslösten. |

Sidebar, Netzwerk-Event (`EVENT_SPECIAL_PLACE` → `Place_Special_Blast` → `Discharged` → `Place`), Aufladen, Strom und Freischaltung über Gebäude sind generisch und brauchen keine Änderung.

## Einen neuen Typ hinzufügen (Code)

1. Klasse von `NewSuperWeaponType` ableiten (`src/new/supertype/newsupertype.h`):
   - `Type_Name()` – der `Type=`-Name (darf keinem Original-Namen entsprechen, sonst Fatal-Assert).
   - `Activate(super, cell, player)` – die Wirkung.
   - optional `Can_Fire_At(...)` – Zielprüfung, optional `AI_Choose_Target(...)` – KI-Ziel.
2. In `NewSuperWeaponType::Registry()` (`newsupertype.cpp`) **am Ende** eintragen (Index 0 = `PsychicReveal`). Die Reihenfolge ist Teil des Savegames und darf sich nicht ändern.
3. Optionen pro Superwaffen-Sektion gehören in `SuperWeaponTypeClassExtension`, nicht in den Handler (ein Handler bedient alle Sektionen seines Typs).

**Netzwerk:** `Activate`, `Can_Fire_At` (im `Place`-Pfad) und `AI_Choose_Target` laufen auf allen Clients und müssen deterministisch sein. Dort nie `PlayerPtr` lesen, sondern `super->House`.

## Savegame

`NewType` und `Range` liegen in `SuperWeaponTypeClassExtension` und werden mit dem Binärblock der Extension gespeichert und in den CRC aufgenommen. Die Save-Version wurde erhöht (`0x210001`), alte Spielstände werden abgelehnt.

## Offene Punkte

- **Fehlschlag kostet die Ladung:** `Discharged` setzt die Superwaffe nach `Place` immer zurück. Lehnt `Can_Fire_At` im `Place`-Pfad ab (z.B. Ziel inzwischen ungültig), ist die Ladung verbraucht. Für normale Klicks verhindert der Cursor das. Falls nötig, später über einen Hook in `Discharged` (`0x0060B8E0`) lösen.
- **Zeitverzögerte Effekte** (Lightning Storm, Chrono Warp) brauchen noch eine Ablaufsteuerung mit Speichern/Laden (wie `SWStateMachine` in Ares).
- **Weitere Hilfen** für Typen (Reichweite, Inhibitoren/Designatoren, betroffene Häuser) kommen mit den ersten Typen, die sie brauchen.
