# TrackMarks: measure tracks and footprints

[Deutsch](README.de.md)

Reads `RULES.INI`, `FIRESTRM.INI`, `ART.INI` and `ARTFS.INI`, lists the units in
`[VehicleTypes]`, measures their graphics and prints the `TrackMark…` values as
a block that is ready to paste into `ART.INI`. Nothing in the game folder is
changed.

## Getting started

Requires Python 3 with two packages:

```
python -m pip install numpy pillow
```

Then double-click `TrackMarks.bat` and choose the game folder. The folder and
the language are remembered in `settings.json` next to the program.

- Click a unit to measure it. The preview and the block appear on the right.
- You can edit the block, the preview follows immediately.
- "Values from ART.INI" shows what is already entered, for comparison.
- "Copy" puts the block shown on the clipboard, "Measure and copy whole list" puts all of them there. With "only units without an entry" it is only the missing ones.

Command line:

```
python trackmarks.pyw GAMEFOLDER --list
python trackmarks.pyw GAMEFOLDER --unit REAPER HMEC
python trackmarks.pyw GAMEFOLDER --all --missing
```

## Languages

Choose the language in the "Language" menu, or with `--lang de` on the command
line. Without a choice, the language of Windows is used if available, otherwise
English.

To add a language, copy `lang/en.json`, for example to `lang/fr.json`, and
translate the texts on the right. `language` is the name shown in the menu. Keep
placeholders such as `{image}`. Missing texts appear in English. The language is
in the menu after a restart.

## How it measures

- **Vehicles (VXL):** The lowest voxel layer shows where the model touches the ground. The outer strips give `TrackMarkOffset` and `TrackMarkWidth`. Several short contacts in a row count as wheels, one long contact as a caterpillar track. `TrackMarkTreads` is only printed if this differs from the default of the game.
- **Walkers (SHP):** A point on the ground belongs to a foot if it is inside the figure in all eight directions. A standing foot moves backwards from frame to frame, and the start of this movement is where it comes down. Left and right legs must be half a step apart, which sorts out wrong readings.
- Two feet give `TrackMarkStepFrames`, more feet give `TrackMarkLeg1` to `TrackMarkLeg8`.

Color, opacity, duration and `TrackMarkOnRoads` cannot be measured. Values the
unit already has are kept, otherwise the defaults in `output.py` (`STYLE`) apply.

## Limits

- Encrypted MIX files (the original files by EA) are not read. The program names them.
- Infantry and walkers made of voxels are not measured.
- Measurements can be off for unusual models, so always check the preview.
