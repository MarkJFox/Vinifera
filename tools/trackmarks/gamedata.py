"""Liest INI-, MIX-, SHP- und VXL-Dateien eines Tiberian-Sun-Ordners. Schreibt nie."""
import glob
import mmap
import os
import re
import struct
import zlib

import numpy as np

from i18n import Message, ToolError

# Ein Voxel-Maß in Leptons: 256 Leptons sind 48 / Wurzel(2) Einheiten.
LEPTONS_PER_UNIT = 256 / (48 / 2 ** .5)

LOCOMOTORS = {
    '4A582741': 'Drive', '4A582742': 'Hover', '4A582743': 'Tunnel', '4A582744': 'Walk', '4A582745': 'DropPod',
    '4A582746': 'Fly', '4A582747': 'Teleport', '55D141B8': 'Mech', '2BEA74E1': 'Ship', '92612C46': 'Jumpjet',
    '3DC0B295': 'Levitate',
}


def parse_ini(text):
    """Abschnitte und Schlüssel in Kleinbuchstaben."""
    data, section = {}, None
    for line in text.splitlines():
        line = line.split(';', 1)[0].strip()
        match = re.match(r'\[(.+?)\]', line)
        if match:
            section = data.setdefault(match[1].strip().lower(), {})
        elif '=' in line and section is not None:
            key, value = line.split('=', 1)
            section[key.strip().lower()] = value.strip()
    return data


def mix_id(name):
    data = name.upper().encode('latin1', 'replace')
    length = len(data)
    if length & 3:
        data += bytes([length & 3])
        while len(data) & 3:
            data += data[length & ~3:(length & ~3) + 1]
    return zlib.crc32(data)


def mix_index(buf, base, size):
    """{ID: (Position, Länge)}, None bei verschlüsseltem Kopf, {} wenn es keine MIX ist."""
    if size < 10:
        return {}
    pos = base
    if buf[pos:pos + 2] == b'\0\0':
        if struct.unpack_from('<I', buf, pos)[0] & 0x20000:
            return None
        pos += 4
    count, body = struct.unpack_from('<HI', buf, pos)
    start = pos + 6 + 12 * count
    if count == 0 or start > base + size or start + body > base + size + 20:
        return {}
    index = {}
    for i in range(count):
        key, offset, length = struct.unpack_from('<IiI', buf, pos + 6 + 12 * i)
        if offset < 0 or start + offset + length > base + size:
            return {}
        index[key] = (start + offset, length)
    return index


NESTED = ('local.mix', 'conquer.mix', 'cache.mix', 'temperat.mix', 'snow.mix', 'generic.mix', 'isogen.mix')


class GameFiles:
    """Sucht Dateien wie das Spiel: lose Dateien, dann EXPAND99-00, ECACHE99-00, dann der Rest."""

    def __init__(self, folder):
        self.folder = folder
        self.loose = {}
        self.encrypted = []
        self.archives = []      # (Name, mmap, Index)
        self._maps = []
        for sub in ('', 'INI', 'MIX'):
            path = os.path.join(folder, sub)
            if os.path.isdir(path):
                for entry in os.scandir(path):
                    if entry.is_file():
                        self.loose.setdefault(entry.name.lower(), entry.path)

        def order(name):
            match = re.match(r'(expand|ecache)(\d\d)\.mix', name)
            if match:
                return (0 if match[1] == 'expand' else 1, -int(match[2]), name)
            return (2, 0, name)

        skip = re.compile(r'movies|scores|speech|sounds|vox', re.I)
        for name in sorted((n for n in self.loose if n.endswith('.mix') and not skip.search(n)), key=order):
            with open(self.loose[name], 'rb') as file:
                if os.fstat(file.fileno()).st_size < 10:
                    continue
                buf = mmap.mmap(file.fileno(), 0, access=mmap.ACCESS_READ)
            self._maps.append(buf)
            self._add(name, buf, 0, len(buf), 0)

    def _add(self, name, buf, base, size, depth):
        index = mix_index(buf, base, size)
        if index is None:
            self.encrypted.append(name)
            return
        if not index:
            return
        self.archives.append((name, buf, index))
        if depth < 2:
            for nested in NESTED:
                if mix_id(nested) in index:
                    self._add(name + '/' + nested, buf, *index[mix_id(nested)], depth + 1)

    def find(self, name):
        """(Inhalt, Herkunft) oder (None, None)."""
        path = self.loose.get(name.lower())
        if path:
            with open(path, 'rb') as file:
                return file.read(), os.path.relpath(path, self.folder)
        key = mix_id(name)
        for archive, buf, index in self.archives:
            if key in index:
                offset, length = index[key]
                return buf[offset:offset + length], archive
        return None, None

    def ini(self, *names):
        """Liest die Dateien nacheinander, spätere überschreiben einzelne Werte."""
        data, sources = {}, []
        for name in names:
            raw, source = self.find(name)
            if raw is not None:
                sources.append(source)
                for section, entries in parse_ini(raw.decode('latin1')).items():
                    data.setdefault(section, {}).update(entries)
        return data, sources


def yes(value, default=False):
    return default if not value else value[0].lower() in 'yt1'


def number(value, default):
    try:
        return int(float(value))
    except (TypeError, ValueError):
        return default


class Shape:
    """SHP-Datei."""

    def __init__(self, data):
        self.data = data
        zero, self.width, self.height, self.count = struct.unpack_from('<HHHH', data)
        if zero != 0 or not self.width or not self.height or 8 + 24 * self.count > len(data):
            raise ToolError('error.shp')

    def frame(self, number):
        image = np.zeros((self.height, self.width), np.uint8)
        if not 0 <= number < self.count:
            return image
        x, y, w, h, flags, _, _, pos = struct.unpack_from('<HHHHIIII', self.data, 8 + 24 * number)
        if not pos:
            return image
        data = self.data
        for row in range(h):
            if flags & 2:
                size = struct.unpack_from('<H', data, pos)[0]
                line, i, end = bytearray(), pos + 2, pos + size
                while i < end:
                    if data[i] == 0 and i + 1 < end:
                        line += bytes(data[i + 1])
                        i += 2
                    else:
                        line.append(data[i])
                        i += 1
                pos += size
            else:
                line = data[pos:pos + w]
                pos += w
            line = bytes(line[:w]).ljust(w, b'\0')
            image[y + row, x:x + w] = np.frombuffer(line, np.uint8)
        return image


def load_voxels(vxl, hva):
    """Alle Voxel eines Modells: Punkte (x vorn, y seitlich, z oben) in Modelleinheiten, Farben, Voxelgröße."""
    if vxl[:9] != b'Voxel Ani':
        raise ToolError('error.vxl')
    sections, tailers, body = struct.unpack_from('<III', vxl, 20)
    palette = np.frombuffer(vxl, np.uint8, 768, 34).reshape(256, 3).astype(int)
    if palette.max() < 64:
        palette = palette * 4
    body_start = 802 + 28 * sections
    points, colors, sizes = [], [], []
    for section in range(sections):
        tail = body_start + body + 92 * section
        starts, _, spans, scale = struct.unpack_from('<IIIf', vxl, tail)
        box = struct.unpack_from('<6f', vxl, tail + 64)
        nx, ny, nz = vxl[tail + 88:tail + 91]
        if not (nx and ny and nz):
            continue
        cells = []
        for y in range(ny):
            for x in range(nx):
                offset = struct.unpack_from('<i', vxl, body_start + starts + 4 * (y * nx + x))[0]
                if offset < 0:
                    continue
                pos, z = body_start + spans + offset, 0
                while z < nz:
                    z += vxl[pos]
                    run = vxl[pos + 1]
                    pos += 2
                    for _ in range(run):
                        cells.append((x, y, z, vxl[pos]))
                        pos += 2
                        z += 1
                    pos += 1
        if not cells:
            continue
        cells = np.array(cells)
        low = np.array(box[:3])
        size = (np.array(box[3:]) - low) / (nx, ny, nz)
        world = low + (cells[:, :3] + .5) * size
        if hva and len(hva) >= 24:
            _, count = struct.unpack_from('<II', hva, 16)
            where = 24 + 16 * count + 48 * section
            if section < count and where + 48 <= len(hva):
                matrix = np.array(struct.unpack_from('<12f', hva, where)).reshape(3, 4)
                world = world @ matrix[:, :3].T + matrix[:, 3] * scale
        points.append(world)
        colors.append(palette[cells[:, 3]])
        sizes.append(size)
    if not points:
        raise ToolError('error.vxl_empty')
    return np.concatenate(points), np.concatenate(colors), sizes[0]


class Unit:
    """Eine Einheit aus [VehicleTypes] mit dem, was für Spuren wichtig ist."""

    def __init__(self, name, rules, art):
        entry = rules.get(name.lower(), {})
        self.id = name
        self.name = entry.get('name', '')
        self.image = (entry.get('image') or name).upper()
        self.art = art.get(self.image.lower(), {})
        self.voxel = yes(self.art.get('voxel'))
        loco = entry.get('locomotor', '').strip('{} ').upper()[:8]
        self.locomotor = LOCOMOTORS.get(loco, loco or '?')
        self.walk_frames = number(self.art.get('walkframes'), 0)
        self.start_walk = max(0, number(self.art.get('startwalkframe'), 0))
        self.facings = max(1, number(self.art.get('facings'), 8))
        self.walk_rate = max(1, number(entry.get('walkrate'), 1))
        self.speed = number(entry.get('speed'), 0) * 256 / 100     # Leptons je Frame
        # Wie das Spiel: ohne SpeedType zählt nur Crusher.
        speed_type = entry.get('speedtype', '').lower()
        self.default_treads = speed_type != 'wheel' if speed_type else yes(entry.get('crusher'))
        self.has_marks = yes(self.art.get('trackmarks'))

    @property
    def kind(self):
        """'track', 'walker' oder der Grund, warum es keine Spuren gibt."""
        if self.voxel:
            return 'track' if self.locomotor in ('Drive', 'Tunnel') else Message('kind.none', locomotor=self.locomotor)
        if self.locomotor in ('Drive', 'Mech', 'Tunnel') and self.walk_frames > 1:
            return 'walker'
        if self.locomotor in ('Drive', 'Mech', 'Tunnel'):
            return Message('kind.no_walk')
        return Message('kind.none', locomotor=self.locomotor)


def load_units(files):
    rules, rule_files = files.ini('rules.ini', 'firestrm.ini')
    art, art_files = files.ini('art.ini', 'artfs.ini')
    units, seen = [], set()
    for name in rules.get('vehicletypes', {}).values():
        if name and name.lower() not in seen:
            seen.add(name.lower())
            units.append(Unit(name, rules, art))
    return units, rule_files + art_files
