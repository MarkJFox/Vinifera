"""Ausgabe als ART.INI-Block und Vorschaubilder dazu."""
import numpy as np
from PIL import Image, ImageDraw, ImageFont

from gamedata import LEPTONS_PER_UNIT, number, parse_ini, yes
from i18n import tr
from measure import MAX_LEGS, project

GROUND = (150, 130, 95)
PRINT = (70, 52, 40)
LANDING = (210, 45, 45)

# Gelten nur, solange in der ART.INI noch nichts steht.
STYLE = {'TrackMarkOnRoads': 'yes', 'TrackMarkColor': '0,0,0', 'TrackMarkOpacity': '', 'TrackMarkDuration': '150'}


def label_font():
    """Die eingebaute Schrift von Pillow kennt z. B. kein Kyrillisch."""
    try:
        return ImageFont.truetype('segoeui.ttf', 12)
    except OSError:
        return ImageFont.load_default()


def format_block(unit, result, style=STYLE):
    lines = ['[%s]' % unit.image, 'TrackMarks=yes']
    lines += ['%s=%s' % item for item in result.values.items()]
    if result.kind == 'track' and result.treads != unit.default_treads:
        lines.append('TrackMarkTreads=' + ('yes' if result.treads else 'no'))
    for key, value in style.items():
        value = unit.art.get(key.lower()) or value
        if key == 'TrackMarkOnRoads' and result.kind != 'track' and key.lower() not in unit.art:
            continue
        if not value and key == 'TrackMarkOpacity':
            small = result.values.get('TrackMarkLength', 99) < 48
            value = '50' if result.kind == 'track' else '40' if small else '20'
        if value:
            lines.append('%s=%s' % (key, value))
    return '\n'.join(lines) + '\n'


def existing_block(unit):
    """Was schon in der ART.INI steht."""
    names = ['TrackMarks', 'TrackMarkOffset', 'TrackMarkWidth', 'TrackMarkLength', 'TrackMarkStepFrames', 'TrackMarkStepAhead',
             'TrackMarkPixelShift'] + ['TrackMarkLeg%d' % i for i in range(1, MAX_LEGS + 1)] \
        + ['TrackMarkTreads', 'TrackMarkOnRoads', 'TrackMarkColor', 'TrackMarkOpacity', 'TrackMarkDuration']
    return '\n'.join(['[%s]' % unit.image] + ['%s=%s' % (n, unit.art[n.lower()]) for n in names if n.lower() in unit.art]) + '\n'


def read_block(unit, text):
    """Werte eines Blocks mit den Standardwerten und Grenzen des Spiels."""
    entries = {}
    for section in parse_ini(text).values():
        entries.update(section)

    def value(key, default, low, high):
        return min(high, max(low, number(entries.get('trackmark' + key), default)))

    def numbers(key, count):
        parts = entries.get('trackmark' + key, '').split(',')
        try:
            return tuple(int(part) for part in parts[:count]) if len(parts) >= count else None
        except ValueError:
            return None

    offset = value('offset', 50, 0, 256)
    ahead = value('stepahead', 0, -256, 256)
    legs = [leg for leg in (numbers('leg%d' % i, 3) for i in range(1, MAX_LEGS + 1)) if leg and leg[0] >= 0]
    if not legs:
        steps = numbers('stepframes', 2)
        if not steps or min(steps) < 0:
            steps = (0, unit.walk_frames // 2)
        legs = [(steps[0], -offset, ahead), (steps[1], offset, ahead)]
    return {'offset': offset, 'width': value('width', 28, 1, 128), 'length': value('length', 100, 1, 256),
            'shift': value('pixelshift', 0, -24, 24), 'legs': legs,
            'treads': yes(entries.get('trackmarktreads'), unit.default_treads)}


def draw_vehicle(model, values):
    """Modell von unten und von hinten, die Spuren rot darüber."""
    points, colors, size = model
    scale = min(9, 520 / np.ptp(points[:, 1]), 380 / np.ptp(points[:, 0]))
    margin = 30
    low = points.min(0) - size / 2
    high = points.max(0) + size / 2
    reach = max(abs(low[1]), abs(high[1]), (values['offset'] + values['width'] / 2) / LEPTONS_PER_UNIT)
    width = max(330, int(2 * reach * scale) + 2 * margin)
    long, tall = int((high[0] - low[0]) * scale), int((high[2] - low[2]) * scale)
    image = Image.new('RGB', (width, long + tall + 3 * margin), 'white')
    draw = ImageDraw.Draw(image)
    middle = width / 2
    height = (points[:, 2] - low[2]) / max(size[2], .01)

    def block(x, y, w, h, color):
        draw.rectangle((x, y, x + w * scale, y + h * scale), fill=color)

    order = np.argsort(-height)
    for i in order:             # Das Unterste zuletzt.
        shade = int(min(225, 60 + 28 * (height[i] - .5)))
        block(middle + (points[i, 1] - size[1] / 2) * scale, margin + (high[0] - points[i, 0] - size[0] / 2) * scale,
              size[1], size[0], (shade,) * 3)
    if colors.max() < 40:       # Manche Modelle enthalten keine eigene Palette.
        depth = (high[0] - points[:, 0]) / (high[0] - low[0])
        colors = np.repeat((60 + 140 * depth).astype(int)[:, None], 3, axis=1)
    for i in np.argsort(points[:, 0])[::-1]:
        color = tuple(int(c) for c in np.minimum(255, colors[i] + 25))
        block(middle + (points[i, 1] - size[1] / 2) * scale, long + 2 * margin + (high[2] - points[i, 2] - size[2] / 2) * scale,
              size[1], size[2], color)

    overlay = Image.new('RGB', image.size, LANDING)
    mask = Image.new('L', image.size, 0)
    marks = ImageDraw.Draw(mask)
    half, offset = values['width'] / 2 / LEPTONS_PER_UNIT * scale, values['offset'] / LEPTONS_PER_UNIT * scale
    for center in (middle - offset, middle + offset):
        marks.rectangle((center - half, margin, center + half, margin + long), fill=110)
        marks.rectangle((center - half, long + tall + 2 * margin, center + half, long + tall + 2 * margin + 8), fill=255)
    image.paste(overlay, (0, 0), mask)
    font = label_font()
    draw.text((6, 8), tr('preview.below'), fill='black', font=font)
    draw.text((6, long + margin + 9), tr('preview.behind'), fill='black', font=font)
    return image


class WalkPreview:
    """Läuft auf der Stelle, die Abdrücke ziehen darunter weg."""

    DIRECTIONS = (1, 2, 4, 7)       # Karten-Nord, rechts, unten, links oben
    SCALE = 2

    def __init__(self, unit, shape):
        self.unit, self.shape = unit, shape
        self.cache = {}

    def sprite(self, view, frame):
        key = view, frame
        if key not in self.cache:
            pixels = self.shape.frame(self.unit.start_walk + view * self.unit.walk_frames + frame).astype(int)
            solid = pixels > 1
            size = (self.shape.width * self.SCALE, self.shape.height * self.SCALE)
            gray = Image.fromarray(np.where(solid, 245 - pixels * 5 % 130, 0).astype(np.uint8)).resize(size, 0)
            mask = Image.fromarray(np.where(solid, 185, 0).astype(np.uint8)).resize(size, 0)
            self.cache[key] = gray.convert('RGB'), mask
        return self.cache[key]

    def draw(self, values, frame, directions=DIRECTIONS):
        unit, k = self.unit, self.SCALE
        frames = unit.walk_frames
        wide, high = max(150, self.shape.width + 30), max(115, self.shape.height + 20)
        image = Image.new('RGB', (2 * wide * k, (len(directions) + 1) // 2 * high * k), GROUND)
        per_frame = unit.speed * unit.walk_rate
        for n, direction in enumerate(directions):
            view = direction * unit.facings // 8
            tile = Image.new('RGB', (wide * k, high * k), GROUND)
            draw = ImageDraw.Draw(tile)
            for back in range(min(3 * frames, 150), -1, -1):
                now = (frame - back) % frames
                for step, side, ahead in values['legs']:
                    if step % frames != now:
                        continue
                    corners = []
                    for s, a in ((-.5, -.5), (.5, -.5), (.5, .5), (-.5, .5)):
                        x, y = project(side + s * values['width'], ahead + a * values['length'] - back * per_frame, view, unit.facings)
                        corners.append(((wide / 2 + x) * k, (high / 2 + y + values['shift']) * k))
                    draw.polygon(corners, fill=LANDING if back < 2 else PRINT)
            sprite, mask = self.sprite(view, frame % frames)
            tile.paste(sprite, (int((wide - self.shape.width) / 2 * k), int((high - self.shape.height) / 2 * k)), mask)
            image.paste(tile, (n % 2 * wide * k, n // 2 * high * k))
        return image
