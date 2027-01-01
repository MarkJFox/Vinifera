# TrackMarks: Spuren und Fußabdrücke ausmessen

[English](README.md)

Liest `RULES.INI`, `FIRESTRM.INI`, `ART.INI` und `ARTFS.INI`, listet die
Einheiten aus `[VehicleTypes]` auf, misst ihre Grafiken und gibt die
`TrackMark…`-Werte als fertigen Block für die `ART.INI` aus. Im Spielordner
wird nichts verändert.

## Start

Braucht Python 3 mit zwei Paketen:

```
python -m pip install numpy pillow
```

Dann `TrackMarks.bat` doppelklicken und den Spielordner wählen. Ordner und
Sprache werden in `settings.json` neben dem Programm gemerkt.

- Einheit anklicken: Sie wird gemessen, rechts erscheinen Vorschau und Block.
- Der Block lässt sich ändern, die Vorschau folgt sofort.
- „Werte aus ART.INI“ zeigt zum Vergleich, was schon eingetragen ist.
- „Kopieren“ legt den angezeigten Block in die Zwischenablage, „Ganze Liste messen und kopieren“ alle. Mit „nur Einheiten ohne Eintrag“ sind es nur die fehlenden.

Kommandozeile:

```
python trackmarks.pyw SPIELORDNER --list
python trackmarks.pyw SPIELORDNER --unit REAPER HMEC
python trackmarks.pyw SPIELORDNER --all --missing
```

## Sprachen

Die Sprache wird im Menü „Sprache“ gewählt, auf der Kommandozeile mit `--lang en`.
Ohne Auswahl gilt die Sprache von Windows, sonst Englisch.

Für eine weitere Sprache `lang/en.json` kopieren, z. B. nach `lang/fr.json`, und
die Texte rechts übersetzen. `language` ist der Name im Menü. Platzhalter wie
`{image}` müssen stehen bleiben. Fehlende Texte erscheinen auf Englisch. Nach
einem Neustart steht die Sprache im Menü.

## So wird gemessen

- **Fahrzeuge (VXL):** Die unterste Voxelschicht zeigt, wo das Modell den Boden berührt. Die äußeren Streifen ergeben `TrackMarkOffset` und `TrackMarkWidth`. Mehrere kurze Berührungen hintereinander gelten als Räder, eine lange als Kette. `TrackMarkTreads` wird nur ausgegeben, wenn das vom Standard des Spiels abweicht.
- **Walker (SHP):** Ein Punkt am Boden gehört zu einem Fuß, wenn er in allen acht Blickrichtungen innerhalb der Figur liegt. Ein stehender Fuß wandert von Bild zu Bild nach hinten, der Anfang dieser Bewegung ist das Aufsetzen. Linke und rechte Beine müssen um einen halben Schritt versetzt auftreten, das sortiert Fehlmessungen aus.
- Zwei Füße ergeben `TrackMarkStepFrames`, mehr Füße `TrackMarkLeg1` bis `TrackMarkLeg8`.

Farbe, Stärke, Dauer und `TrackMarkOnRoads` lassen sich nicht messen. Vorhandene
Werte der Einheit werden übernommen, sonst gelten die Vorgaben in `output.py`
(`STYLE`).

## Grenzen

- Verschlüsselte MIX-Dateien (Originaldateien von EA) werden nicht gelesen. Das Programm nennt sie.
- Infanterie und Walker als Voxelmodell werden nicht gemessen.
- Bei ungewöhnlichen Modellen kann die Messung danebenliegen, deshalb immer die Vorschau ansehen.
