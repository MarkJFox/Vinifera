"""Misst Spuren an VXL-Modellen und Fußabdrücke an SHP-Laufanimationen."""
import math

import numpy as np

from gamedata import LEPTONS_PER_UNIT, Shape, load_voxels
from i18n import Message, ToolError

# Projektion des Spiels: eine Zelle (256 Leptons) ist 48 x 24 Pixel groß.
PIXEL_X = 24 / 256
PIXEL_Y = 12 / 256

MAX_LEGS = 8

# Kleinere Füße (in Leptons, samt Messspielraum) sind Spitzen wie beim Cyborg Reaper.
SMALL_FOOT = 48


class Result:
    def __init__(self, kind):
        self.kind = kind        # 'track', 'feet' (zwei Füße) oder 'legs'
        self.values = {}        # Schlüssel in der Reihenfolge der Ausgabe
        self.notes = []
        self.flat = False       # Liegt flächig auf, also Boot, Luftkissenfahrzeug o. Ä.


# ---------------------------------------------------------------- Fahrzeuge

def runs(flags, max_gap):
    """Zusammenhängende Bereiche [Anfang, Ende], kleine Lücken zählen nicht."""
    found = []
    for i in np.nonzero(flags)[0]:
        if found and i - found[-1][1] <= max_gap + 1:
            found[-1][1] = int(i)
        else:
            found.append([int(i), int(i)])
    return found


def measure_vehicle(unit, model):
    """Spuren aus der untersten Voxelschicht, also dort, wo das Modell den Boden berührt."""
    points, _, size = model
    result = Result('track')
    floor = points[points[:, 2] < points[:, 2].min() + size[2] * .6]
    edge = points[:, 1].min() - size[1] / 2
    column = np.floor((floor[:, 1] - edge) / size[1] + .01).astype(int)
    columns = int(round(np.ptp(points[:, 1]) / size[1])) + 1
    length = np.array([len(np.unique(np.round(floor[column == i, 0] / size[0]))) for i in range(columns)])
    bands = runs(length >= max(1, length.max() * .42), 1)

    def position(col):
        return (edge + col * size[1]) * LEPTONS_PER_UNIT

    left, right = bands[0], bands[-1]
    if len(bands) == 1:
        width = position(left[1] + 1) - position(left[0])
        result.values['TrackMarkOffset'] = 0
        result.values['TrackMarkWidth'] = min(128, round(width))
        if left[1] - left[0] + 1 > columns * .5:
            result.flat = True
            result.notes.append(Message('note.flat'))
        else:
            result.notes.append(Message('note.single'))
    else:
        middle = [(position(b[0]) + position(b[1] + 1)) / 2 for b in (left, right)]
        width = [position(b[1] + 1) - position(b[0]) for b in (left, right)]
        result.values['TrackMarkOffset'] = round((middle[1] - middle[0]) / 2)
        result.values['TrackMarkWidth'] = max(1, round(sum(width) / 2))
        if abs(width[0] - width[1]) > 1.5 * size[1] * LEPTONS_PER_UNIT:
            result.notes.append(Message('note.uneven'))
        if sum(width) / 2 < 20:
            result.notes.append(Message('note.narrow'))

    # Räder berühren den Boden an mehreren kurzen Stellen, Ketten an einer langen.
    touching = np.isin(column, np.arange(left[0], left[1] + 1)) | np.isin(column, np.arange(right[0], right[1] + 1))
    along = np.round((floor[touching, 0] - points[:, 0].min()) / size[0]).astype(int)
    contact = np.bincount(along) > 0
    patches = runs(contact, 1)
    result.patches = [b - a + 1 for a, b in patches]
    result.treads = max(result.patches) >= 14
    return result


# ------------------------------------------------------------------ Walker

def facing_axes(facing, facings):
    """Vorne und rechts auf der Karte. Das erste Bild zeigt nach oben auf dem Bildschirm."""
    angle = (facing * 8 / facings - 1) * math.pi / 4
    return (math.sin(angle), -math.cos(angle)), (math.cos(angle), math.sin(angle))


def project(side, ahead, facing, facings):
    """Pixel relativ zur Bildmitte."""
    front, right = facing_axes(facing, facings)
    x = front[0] * ahead + right[0] * side
    y = front[1] * ahead + right[1] * side
    return (x - y) * PIXEL_X, (x + y) * PIXEL_Y


class Ground:
    """Rechnet aus den Blickrichtungen zurück, wo die Füße den Boden berühren.

    Ein Punkt des Bodens gehört zu einem Fuß, wenn er in allen Blickrichtungen
    innerhalb der Figur liegt."""

    GRID = 5

    def __init__(self, unit, shape):
        self.unit, self.shape = unit, shape
        self.frames = unit.walk_frames
        step = max(1, unit.facings // 8)
        self.views = list(range(0, unit.facings, step))
        if unit.start_walk + unit.facings * self.frames > shape.count:
            raise ToolError('error.frames')
        reach = int(min(400, shape.width / 2 / PIXEL_X / 1.3))
        self.axis = np.arange(-(reach // self.GRID) * self.GRID, reach + 1, self.GRID)
        ahead, side = np.meshgrid(self.axis, self.axis, indexing='ij')
        self.pixels = []
        for view in self.views:
            x, y = project(side, ahead, view, unit.facings)
            self.pixels.append((np.floor(shape.width / 2 + x).astype(int), np.floor(shape.height / 2 + y).astype(int)))
        self.masks = {}

    def mask(self, frame, view):
        key = frame, view
        if key not in self.masks:
            # Farbe 1 ist Schatten. Ein Pixel Spielraum für dünne Beine.
            solid = np.pad(self.shape.frame(self.unit.start_walk + view * self.frames + frame) > 1, 1)
            wide = solid | np.roll(solid, 1, 0) | np.roll(solid, -1, 0) | np.roll(solid, 1, 1) | np.roll(solid, -1, 1)
            self.masks[key] = wide[1:-1, 1:-1]
        return self.masks[key]

    def contact(self, frame, shift):
        touched = np.ones((len(self.axis),) * 2, bool)
        for view, (x, y) in zip(self.views, self.pixels):
            mask, row = self.mask(frame, view), y + shift
            inside = (x >= 0) & (x < self.shape.width) & (row >= 0) & (row < self.shape.height)
            touched &= inside
            touched[touched] = mask[row[touched], x[touched]]
        return touched

    def blobs(self, frame, shift):
        """[(Seite, vorn, Fläche, Breite, Länge)]"""
        touched = self.contact(frame, shift)
        found = []
        left = {(int(a), int(s)) for a, s in zip(*np.nonzero(touched))}
        while left:
            stack, cells = [left.pop()], []
            while stack:
                a, s = stack.pop()
                cells.append((a, s))
                for da in (-1, 0, 1):
                    for ds in (-1, 0, 1):
                        near = (a + da, s + ds)
                        if near in left:
                            left.remove(near)
                            stack.append(near)
            if len(cells) >= 3:
                cells = np.array(cells)
                spread = [np.ptp(np.percentile(cells[:, i], (4, 96))) * self.GRID + self.GRID for i in (1, 0)]
                found.append((float(self.axis[cells[:, 1]].mean()), float(self.axis[cells[:, 0]].mean()), len(cells), *spread))
        return found


def find_chains(blobs, frames):
    """Verfolgt Füße, die stehen: Sie wandern von Bild zu Bild unter der Einheit nach hinten."""
    following = {}
    for frame in range(frames):
        pairs = []
        for i, a in enumerate(blobs[frame]):
            for j, b in enumerate(blobs[(frame + 1) % frames]):
                side, ahead = b[0] - a[0], b[1] - a[1]
                if abs(side) <= 40 and -75 <= ahead <= 6:
                    pairs.append((abs(side) + abs(ahead), i, j))
        used_a, used_b = set(), set()
        for _, i, j in sorted(pairs):
            if i not in used_a and j not in used_b:
                used_a.add(i)
                used_b.add(j)
                following[frame, i] = ((frame + 1) % frames, j)
    targets = set(following.values())
    chains = []
    for start in following:
        if start in targets:
            continue
        chain, node = [start], start
        while node in following and len(chain) <= frames:
            node = following[node]
            chain.append(node)
        chains.append([(frame, blobs[frame][index]) for frame, index in chain])
    return chains


def choose_legs(chains):
    """Nur Ketten, in denen der Fuß deutlich nach hinten wandert, ab dem Aufsetzen."""
    if not chains:
        return []
    travel = [chain[0][1][1] - chain[-1][1][1] for chain in chains]
    longest = max(travel)
    legs = []
    for chain, way in zip(chains, travel):
        if way < max(15, longest * .4):
            continue
        # Ein großer Fuß steht, sobald er fast seine volle Fläche hat. Bei
        # dünnen Beinen schwankt die Fläche zu stark dafür.
        full = np.median([blob[2] for _, blob in chain])
        part = .6 if np.median([max(blob[3:]) for _, blob in chain]) >= SMALL_FOOT else .25
        landing = next(i for i, (_, blob) in enumerate(chain) if blob[2] >= full * part)
        legs.append(chain[landing:])
    return legs


def find_pairs(legs, period):
    """Ein linkes und ein rechtes Bein gehören zusammen, wenn sie spiegelbildlich
    und um einen halben Schrittzyklus versetzt aufsetzen."""
    options = []
    for i, a in enumerate(legs):
        for j in range(i + 1, len(legs)):
            b = legs[j]
            (frame_a, blob_a), (frame_b, blob_b) = a[0], b[0]
            if blob_a[0] * blob_b[0] >= 0:
                continue
            error = abs(abs(blob_a[0]) - abs(blob_b[0])) / 60 + abs(blob_a[1] - blob_b[1]) / 60 \
                + abs((frame_b - frame_a) % period - period / 2) / period * 8
            if error < 2.2:
                options.append((error, i, j))
    used, pairs = set(), []
    for error, i, j in sorted(options):
        if i not in used and j not in used:
            used |= {i, j}
            pairs.append((i, j, error))
    return pairs


def rate(legs, frames):
    """(Güte, Beine ohne Ausreißer) für eine angenommene Bodenhöhe."""
    best = 0, []
    for cycles in (1, 2, 3):        # Manche Animationen enthalten mehrere Schrittzyklen.
        period = frames / cycles
        if period < 4:
            break
        pairs = find_pairs(legs, period)
        if not pairs:
            continue
        stand = [min(len(legs[i]), period * .6) + min(len(legs[j]), period * .6) for i, j, _ in pairs]
        pairs = [pair + (s,) for pair, s in zip(pairs, stand) if s >= max(stand) * .45]
        keep = {k for pair in pairs for k in pair[:2]}
        value = sum(s * (1 - error / 4) for _, _, error, s in pairs)
        value -= .7 * sum(min(len(leg), period * .6) for k, leg in enumerate(legs) if k not in keep)
        # Sonst würde belohnt, wenn ein Fuß in seine Zehen zerfällt.
        value /= len(keep) ** .75
        if value > best[0]:
            best = value, [legs[k] for k in sorted(keep)]
    return best


def measure_walker(unit, shape):
    ground = Ground(unit, shape)
    frames = unit.walk_frames
    sample = range(0, frames, max(1, frames // 10))
    touching = [s for s in range(-12, 16) if np.mean([ground.contact(f, s).sum() for f in sample]) >= 1]
    if not touching:
        raise ToolError('error.no_contact')

    # Von unten nach oben alle Bodenhöhen probieren.
    tried = {}
    for shift in range(max(touching), max(touching) - 7, -1):
        legs = choose_legs(find_chains([ground.blobs(f, shift) for f in range(frames)], frames))
        tried[shift] = rate(legs, frames)
    best = max(value for value, _ in tried.values())
    if best <= 0:
        raise ToolError('error.no_steps')
    good = [s for s in tried if tried[s][0] >= best * .85]
    shift = max(good)

    def extent(legs):
        # Rechteck mit den Maßen des Fußes, verkleinert auf dessen Fläche.
        area, width, length = np.median([blob[2:] for leg in legs for _, blob in leg], axis=0)
        fill = min(1, area * Ground.GRID ** 2 / (width * length)) ** .5
        return width * fill, length * fill

    size = extent(tried[shift][1])
    if max(size) >= SMALL_FOOT and shift - 1 in good:
        # Ganz unten ist von großen Füßen nur ein Rand zu sehen.
        shift -= 1
        size = extent(tried[shift][1])
    # Der Spielraum von einem Pixel macht die Füße größer, als sie sind.
    width, length = (max(24, round(value - 6)) for value in size)
    legs = tried[shift][1]
    steps = sorted((leg[0][0], round(leg[0][1][0]), round(leg[0][1][1])) for leg in legs)
    return finish(unit, steps, width, length, shift)


def finish(unit, steps, width, length, shift):
    sides = [s for _, s, _ in steps]
    if len(steps) == 2 and min(sides) < 0 < max(sides):
        result = Result('feet')
        left, right = sorted(steps, key=lambda step: step[1])
        result.values['TrackMarkOffset'] = round((right[1] - left[1]) / 2)
        result.values['TrackMarkWidth'] = min(128, width)
        result.values['TrackMarkLength'] = min(256, length)
        result.values['TrackMarkStepFrames'] = '%d,%d' % (left[0], right[0])
        result.values['TrackMarkStepAhead'] = round((left[2] + right[2]) / 2)
        result.values['TrackMarkPixelShift'] = shift
    else:
        result = Result('legs')
        result.values['TrackMarkWidth'] = min(128, width)
        result.values['TrackMarkLength'] = min(256, length)
        result.values['TrackMarkPixelShift'] = shift
        for i, step in enumerate(steps[:MAX_LEGS]):
            result.values['TrackMarkLeg%d' % (i + 1)] = '%d,%d,%d' % step
        if len(steps) > MAX_LEGS:
            result.notes.append(Message('note.too_many', found=len(steps), limit=MAX_LEGS))
    return result


def load_model(unit, files):
    if unit.voxel:
        vxl, source = files.find(unit.image + '.VXL')
        if vxl is None:
            raise ToolError('error.not_found', file=unit.image + '.VXL')
        return load_voxels(vxl, files.find(unit.image + '.HVA')[0]), source
    shp, source = files.find(unit.image + '.SHP')
    if shp is None:
        raise ToolError('error.not_found', file=unit.image + '.SHP')
    return Shape(shp), source


def measure(unit, model):
    return measure_vehicle(unit, model) if unit.voxel else measure_walker(unit, model)
