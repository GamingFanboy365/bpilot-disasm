#!/usr/bin/env python3
"""
Extract the assets of a build into files that can be edited, and put edited files back.

  assets.py extract <version> [force]    writes assets/<version>/ from baserom_<version>.gba; stops if files
                                         were edited there, unless told to force it
  assets.py build   <version> [out.gba]  baserom + the files that were changed -> bpilot_<version>-mod.gba
  assets.py check   <version>            converts every asset there and back and compares it with the ROM

version: usa, eur, proto or voxel.  What is where comes from config/<version>/data_map.txt.

  .png  sprites, tiles, voxel maps, the group picture: indexed; also keep to the colours that are there. Sprites of the race are
                           split into squares as in the ROM, those of the front end are put together:
                           one row for each animation
  .pal  palettes           JASC-PAL; 5 bits for each colour. The colours in a PNG are only for looking at
  .wav  samples            8-bit mono. The rate is in the name, the rate of the WAV is not used
  .txt  music, text, layouts, lists; # starts a comment. A line at the top says what the columns are
  .bin  the rest of the compressed data, unpacked

An edited file may be larger than before: it then goes to free space (or behind the end of the
voxel ROM) and what points at it is changed.  Lists of the data/ folder and .bin files that
nothing is known to point at must keep their size.

previews/ is only for looking and listening, build does not read it: the ground of every course, the
pages of the front end, the music as MIDI with the game's instruments (music.sf2), and in the USA build
four languages that the game cannot reach.

assets/ and the ROM that build makes come from your own ROM and are not part of the repository.
"""
import sys, os, struct, hashlib, json, re
from multiprocessing import Pool
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np                                                           # noqa: E402
from PIL import Image                                                        # noqa: E402
import rare_sprite, text, hits, music                                        # noqa: E402,E401

TOP = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BASE = 0x08000000
SHAPES = ((8, 8), (16, 16), (32, 32), (64, 64), (16, 8), (32, 8), (32, 16), (64, 32), (8, 16), (8, 32), (16, 32), (32, 64))
GREY = [(i, i, i) for i in range(256)]
SKIP = {'fill', 'jumptable', 'header', 'debugstub', 'workspace', 'log', 'string'}


class Error(Exception):
    pass


def u16(d, o):
    return struct.unpack_from('<H', d, o)[0]


def u32(d, o):
    return struct.unpack_from('<I', d, o)[0]


# --- compression: a word (type in bits 4-7, size above bit 8), then the data ---------------------

def lz77_pack(b):
    """LZ77 of the BIOS; no distance of 1, so that it can also be unpacked to video memory"""
    out, i, n, last = bytearray(struct.pack('<I', len(b) << 8 | 0x10)), 0, len(b), {}
    while i < n:
        flag, group = 0, bytearray()
        for bit in range(8):
            if i >= n:
                break
            size, dist = 0, 0
            for p in reversed(last.get(b[i:i + 3], ())[-64:]):
                if i - p > 4096:
                    break
                if i - p < 2:
                    continue
                k = 3
                while k < 18 and i + k < n and b[p + k] == b[i + k]:
                    k += 1
                if k > size:
                    size, dist = k, i - p
                    if k == 18:
                        break
            step = 1
            if size >= 3 and i + 3 <= n:
                flag |= 0x80 >> bit
                group += bytes(((size - 3) << 4 | (dist - 1) >> 8, (dist - 1) & 255))
                step = size
            else:
                group.append(b[i])
            for k in range(i, i + step):
                last.setdefault(b[k:k + 3], []).append(k)
            i += step
        out.append(flag)
        out += group
    return bytes(out)


def unpack(d, o):
    """-> (bytes, end)"""
    kind, size = d[o] >> 4, u32(d, o) >> 8
    if kind in (0, 4):
        return d[o + 4:o + 4 + size], o + 4 + size
    import find_voxel
    find_voxel.D = d                                                         # it has the decoders for all builds
    out, e = {1: find_voxel.lz77, 3: find_voxel.rle, 5: find_voxel.huff_static, 6: find_voxel.huff_adaptive}[kind](o)
    if len(out) != size:
        raise Error('size at %06x' % o)
    return out, e


def pack(old, b):
    """b with a header; compressed if the old data were"""
    return struct.pack('<I', len(b) << 8 | old[0] & 0xFF) + b if old[0] >> 4 in (0, 4) else lz77_pack(b)


# --- pictures ------------------------------------------------------------------------------------

def untile(b, bpp):
    """-> array [tile][y][x]"""
    a = np.frombuffer(b, 'u1')
    if bpp == 4:
        a = np.stack((a & 15, a >> 4), 1).reshape(-1)
    return a.reshape(-1, 8, 8)


def retile(a, bpp):
    a = np.ascontiguousarray(a, 'u1').reshape(-1)
    if bpp == 4:
        if a.size and a.max() > 15:
            raise Error('only the first 16 colours can be used')
        a = a[::2] | a[1::2] << 4
    return a.tobytes()


def rows_of(tiles, wide):
    """tiles one after the other -> picture that is `wide` tiles wide"""
    n = -(-len(tiles) // wide) * wide
    if n != len(tiles):
        tiles = np.concatenate((tiles, np.zeros((n - len(tiles), 8, 8), 'u1')))
    return tiles.reshape(-1, wide, 8, 8).swapaxes(1, 2).reshape(-1, wide * 8)


def tiles_of(pic):
    h, w = pic.shape
    return pic.reshape(h // 8, 8, w // 8, 8).swapaxes(1, 2).reshape(-1, 8, 8)


def rgb(b):
    return [tuple((c >> s & 31) * 255 // 31 for s in (0, 5, 10)) for c in struct.unpack('<%dH' % (len(b) // 2), b)]


def png(pic, pal, clear=False):
    import io
    im = Image.fromarray(np.ascontiguousarray(pic), 'P')
    pal = (list(pal) + [(0, 0, 0)] * 256)[:256]
    im.putpalette([v for c in pal for v in c])
    f = io.BytesIO()
    im.save(f, 'PNG', **({'transparency': 0} if clear else {}))
    return f.getvalue()


def unpng(b, old, pal, clear=False):
    """colour numbers of an edited PNG. If an editor has changed the palette the colours are looked up"""
    import io
    im = Image.open(io.BytesIO(b))
    if im.size != (old.shape[1], old.shape[0]):
        raise Error('must be %d x %d pixels' % (old.shape[1], old.shape[0]))
    pal = (list(pal) + [(0, 0, 0)] * 256)[:256]
    if im.mode == 'P':
        have = im.getpalette('RGB')
        have = [tuple(have[k:k + 3]) for k in range(0, len(have), 3)]
        a = np.array(im)
        used = np.unique(a)
        if all(v < len(have) and have[v] == pal[v] for v in used):
            return a.astype('u1')
    a = np.array(im.convert('RGBA'))
    pal = np.array(pal, 'i4')
    out = old.copy()
    changed = (a[..., :3] != pal[old]).any(-1) | (a[..., 3] < 128)
    seen = {}
    for y, x in zip(*np.nonzero(changed)):
        c = tuple(int(v) for v in a[y, x])
        key = c, old[y, x] >> 4
        if key not in seen:
            hit = np.nonzero((pal == c[:3]).all(-1))[0]
            hit = hit[hit > 0] if clear and len(hit) > 1 else hit
            near = hit[hit >> 4 == old[y, x] >> 4]                           # rather one of the same 16
            hit = near if len(near) else hit
            if clear and c[3] < 128:
                hit = [0]
            if not len(hit):
                raise Error('colour %d %d %d is not in the palette' % c[:3])
            seen[key] = int(hit[0])
        out[y, x] = seen[key]
    return out


def layout(b):
    """blocks of a background: u16 count (bit 15: no matter), 16 words each.  One of them, the crowd at the
    end of a race, has the rows of the palette behind the blocks, a byte for each word"""
    n = u16(b, 0) & 0x7FFF
    e = np.frombuffer(b, '<u2', 16 * n, 2)
    if len(b) >= 2 + 48 * n:
        e = e | np.frombuffer(b, 'u1', 16 * n, 2 + 32 * n).astype('<u2') << 8
    return e


# --- lists: u32 count, records ------------------------------------------------------------------

def num(v):
    return '%d' % v


LISTS = {      # type: (format of the count, format of a record, columns)
    'edges': ('I', '12i2H', 'normalX normalZ distance startX startZ startDistance x1 z1 x2 z2 dirX dirZ prev next'),
    'points': ('I', '3i', 'x y z'),
    'checkpoints': ('I', '4i', 'x1 z1 x2 z2'),
    'flyby': ('h2x', '6h', ''),
    'objects': (None, '3iI', 'x y z info'),
    'odds': (None, '8i', 'one row for each item, one column for each place'),
    's32list': (None, 'i', ''),
    'icons': (None, '2i', 'x y'),
}
NODE = ('x y z firstLink linkCount heading turboZone redZone yellowZone fixedHeight gateX gateZ gateDX gateDZ normalX normalZ '
        'distance fraction marker passing markerSide last')
NODE_FORMAT = '<3h7H6h2i4B'


def list_text(name, b, typ):
    head, rec, cols = LISTS[typ]
    lead = struct.calcsize('<' + head) if head else 0
    n = struct.calcsize('<' + rec)
    if (len(b) - lead) % n or head and struct.unpack_from('<' + head, b)[0] != (len(b) - lead) // n:
        return None
    rows = [struct.unpack_from('<' + rec, b, lead + n * i) for i in range((len(b) - lead) // n)]
    out = ['# ' + name] + (['# ' + cols] if cols else [])
    if typ == 'objects':
        rows = [r[:3] + ('0x%08X' % r[3],) for r in rows]
    return '\n'.join(out + [' '.join(map(str, r)) for r in rows]) + '\n'


def numbers(t):
    return [[int(v, 0) for v in l.split('#')[0].split()] for l in t.split('\n') if l.split('#')[0].strip()]


def list_bytes(t, typ, old):
    head, rec, _ = LISTS[typ]
    rows = numbers(t)
    b = b''.join(struct.pack('<' + rec, *r) for r in rows)
    if head:                                                                 # the bytes beside a short count stay
        b = struct.pack('<' + head[0], len(rows)) + old[struct.calcsize('<' + head[0]):struct.calcsize('<' + head)] + b
    return b


def path_text(name, b):
    start, n = struct.unpack_from('<Hh', b)
    n = max(n, 0)
    nodes = [struct.unpack_from(NODE_FORMAT, b, 4 + 44 * i) for i in range(n)]
    links = struct.iter_unpack('<HH', b[4 + 44 * n:])
    return '\n'.join(['# ' + name, 'start %d' % start, '# ' + NODE] + ['node ' + ' '.join(map(str, r)) for r in nodes] +
                     ['# to node, weight'] + ['link %d %d' % x for x in links]) + '\n'


def path_bytes(t):
    start, nodes, links = 0, [], []
    for l in t.split('\n'):
        v = l.split('#')[0].split()
        if not v:
            continue
        n = [int(x, 0) for x in v[1:]]
        if v[0] == 'start':
            start = n[0]
        elif v[0] == 'node':
            nodes.append(struct.pack(NODE_FORMAT, *n))
        elif v[0] == 'link':
            links.append(struct.pack('<HH', *n))
        else:
            raise Error('unknown line: ' + l)
    return struct.pack('<Hh', start, len(nodes)) + b''.join(nodes + links)


def grid_text(name, b, what):
    w, h = struct.unpack_from('<HH', b)
    c = struct.unpack_from('<%dH' % (w * h), b, 4)
    return '# %s: %s, %d x %d\n' % (name, what, w, h) + ''.join(' '.join(map(str, c[y * w:y * w + w])) + '\n' for y in range(h))


def grid_bytes(t):
    rows = numbers(t)
    if len({len(r) for r in rows}) != 1:
        raise Error('the rows must have the same length')
    return struct.pack('<HH', len(rows[0]), len(rows)) + b''.join(struct.pack('<%dH' % len(r), *r) for r in rows)


def cells_text(name, b, fmt, per, what):
    v = struct.unpack('<%d%s' % (len(b) // struct.calcsize(fmt), fmt), b)
    return '# %s: %s\n' % (name, what) + ''.join(' '.join(map(str, v[k:k + per])) + '   # %d\n' % (k // per) for k in range(0, len(v), per))


def cells_bytes(t, fmt):
    v = [x for r in numbers(t) for x in r]
    return struct.pack('<%d%s' % (len(v), fmt), *v)


# --- a build -------------------------------------------------------------------------------------

class Build:
    def __init__(self, v):
        self.v = v
        try:
            self.d = open('%s/baserom_%s.gba' % (TOP, v), 'rb').read()
        except OSError:
            sys.exit('baserom_%s.gba is missing: see README.md' % v)
        self.dir = '%s/%s' % (os.environ.get('BP_ASSETS') or TOP + '/assets', v)
        if v == 'voxel':
            import find_voxel
            find_voxel.D = self.d
        self.map = []
        for l in open('%s/config/%s/data_map.txt' % (TOP, v)):
            if l[0] != '#':
                o, s, t, n = l.split()
                self.map.append((int(o, 16), int(s, 16), t, n[7:] if n.startswith('assets/') else n))
        out = []
        for o, s, t, n in self.map:
            if t == 'map_tiles':                                             # voxel map: one file for the index and the tiles
                o, s, n = out[-1][0], out[-1][1] + s, n[:-6]
                out[-1] = (o, s, 'map', n)
            else:
                out.append((o, s, t, n))
        self.map = out
        self.at = {o: (s, t, n) for o, s, t, n in self.map}
        self.name = {n: (o, s, t) for o, s, t, n in self.map}
        self.sym = {}
        for l in open('%s/config/%s/symbols.txt' % (TOP, v)):
            p = l.split('#')[0].split()
            if len(p) >= 2 and ':' not in p[0]:
                self.sym[p[1]] = int(p[0], 16) - BASE
        self.pals = {}
        if v != 'voxel':
            t = self.sym['gSpriteTable']
            for k in range((self.sym['gObjClassTable'] - t) // 16):
                g, p = u32(self.d, t + 16 * k), u32(self.d, t + 16 * k + 4)
                if p:
                    self.pals.setdefault(g - BASE, p - BASE)
        self.shapes = SHAPES
        self.voxel = v == 'voxel'
        self.levels = []
        if not self.voxel:
            from bptables import TABLES, LEVEL_SIZE
            t = TABLES[v]
            self.levels = [struct.unpack_from('<37I', self.d, t['levels'] - BASE + LEVEL_SIZE * k) for k in range(t['nlevels'])]

    # the resources of the front end: a table of banks, each with its own table of offsets
    def bank(self, k):
        """-> (offset of the table, what the offsets count from)"""
        t = 0x531D4 if self.voxel else self.sym['gResTables']
        return t + 44 + u32(self.d, t + 4 * k), t + 44

    def res(self, k, i):
        """-> offset of a resource, row of 256 colours"""
        h, base = self.bank(k)
        w = u32(self.d, h + 4 + 4 * i)
        if k == 0 and w >> 31:
            return base + u32(self.d, h + 4 + 4 * (w >> 8 & 0xFFFF)), w & 0xFF
        return base + w, 0

    def palette(self, o, size=None):
        """colours at an offset, unpacked if they are packed"""
        size = size or self.at[o][0]
        if self.packed(o, size):
            return unpack(self.d, o)[0]
        return self.d[o:o + size]

    def packed(self, o, size):
        if self.d[o] not in (0, 0x10, 0x30, 0x50, 0x60) or not 0 < u32(self.d, o) >> 8 <= 0x4000 or self.d[o] == 0 and size % 32 == 0:
            return False
        try:
            return size - 4 < unpack(self.d, o)[1] - o <= size
        except (Error, KeyError, IndexError, ValueError, struct.error):
            return False

    def res_palette(self, i):
        o, row = self.res(0, i)
        return rgb(self.palette(o))[256 * row:]

    def level_palette(self, o):
        """colours of the first level that uses the tiles at o"""
        for w in self.levels:
            if BASE + o in (w[1], w[3], w[4]) and w[0]:
                return rgb(self.d[w[0] - BASE:w[0] - BASE + 512])

    # --- sprites of the front end
    def spr_frames(self, b):
        """-> palette, [animation][frame] = [(x, y, w, h, offset of the tiles)], topmost first"""
        out = []
        for a in range(b[2]):
            at = u32(b, 8 + 4 * a)
            anim = []
            for f in range(b[at]):
                tiles, pieces, n, _ = struct.unpack_from('<4H', b, at + 4 + 8 * f)
                p, t, x, y = [], at + tiles, 0, 0
                for k in range(n):
                    dx, dy, count, shape = struct.unpack_from('<bbBB', b, at + pieces + 4 * k)
                    x, y = x + dx, y + dy                                    # counted from the piece before
                    p.append((x, y) + self.shapes[shape] + (t,))
                    t += 32 * count
                anim.append(p)
            out.append(anim)
        return u16(b, 0), out

    def spr_layout(self, anims):
        """-> size of the sheet, [(x, y, w, h, tiles)] on it from the back to the front"""
        ps = [p for a in anims for f in a for p in f]
        if not ps:
            return (8, 8), []
        x0, y0 = min(p[0] for p in ps), min(p[1] for p in ps)
        w, h = max(p[0] + p[2] for p in ps) - x0, max(p[1] + p[3] for p in ps) - y0
        wide = max(1, min(max(map(len, anims)), 2048 // w))
        out, row = [], 0
        for a in anims:
            for k, f in enumerate(a):
                cx, cy = k % wide * w, (row + k // wide) * h
                out += [(cx + x - x0, cy + y - y0, pw, ph, t) for x, y, pw, ph, t in reversed(f)]
            row += -(-len(a) // wide)
        return (wide * w, row * h), out

    def spr_picture(self, b):
        pal, anims = self.spr_frames(b)
        (w, h), ps = self.spr_layout(anims)
        pic = np.zeros((h, w), 'u1')
        for x, y, pw, ph, t in ps:
            a = rows_of(untile(b[t:t + pw * ph // 2], 4), pw // 8)
            to = pic[y:y + ph, x:x + pw]
            to[a > 0] = a[a > 0]
        return pic, pal, ps

    def spr_edit(self, b, new, old, ps):
        """only pixels that were changed go back, to the topmost piece that covers them"""
        if new.max() > 15:
            raise Error('only the first 16 colours can be used')
        b, todo = bytearray(b), new != old
        for x, y, pw, ph, t in reversed(ps):
            here = todo[y:y + ph, x:x + pw]
            if here.any():
                a = rows_of(untile(bytes(b[t:t + pw * ph // 2]), 4), pw // 8).copy()
                n = new[y:y + ph, x:x + pw]
                a[here] = n[here]
                b[t:t + pw * ph // 2] = retile(tiles_of(a), 4)
                here &= n == 0                                               # clear the pieces behind it too
        if todo.any() and new[todo].any():
            raise Error('a changed pixel lies outside the pieces of the sprite')
        return bytes(b)

    # --- text: u32 count, {u16 first, u16 last, u32 offset}[count], u16 place[], block of records
    def text_tables(self):
        d, out = self.d, {}
        if self.voxel:
            for o, s, t, n in self.map:
                if t == 'text':
                    out[o] = {'000': 'text/english', '001': 'text/english_common'}[n[-3:]]
            return out
        h, base = self.bank(8)
        for i in range(u32(d, h)):
            w = u32(d, h + 4 + 4 * i)
            if w < 0xFFFFFF00:
                out[base + w] = None
        for o, s, t, n in self.map:
            if t == 'text':                                                  # its table lies before it
                for x in sorted(out):
                    if u32(d, x) == 1 and u32(d, x + 8) + x + 12 == o:
                        out[x] = n
                        break
        for x in out:
            if out[x] is None:
                out[x] = 'text/common'
        return out

    def text_parts(self, x):
        """-> first id, [place in words of every text], offset of the block, block, end"""
        first, last, off = struct.unpack_from('<HHI', self.d, x + 4)
        assert u32(self.d, x) == 1
        o = x + 12 + off
        b, e = unpack(self.d, o)
        return first, list(struct.unpack_from('<%dH' % (last - first + 1), self.d, x + 12)), o, b, e

    def text_leftovers(self):
        """texts that no table of the game leads to: offset -> name.  The USA ROM still has the end of the
        European one behind its data, with four languages; the start of the French table is overwritten"""
        used = {self.text_parts(x)[2] for x in self.text_tables()} if not self.voxel else {o for o, s, t, n in self.map if t == 'text'}
        return {o: n for o, s, t, n in self.map if t == 'text' and o not in used}

    def text_records(self, b):
        """places of the texts of a block, by going through it: u32 flag, string, zeros up to the next word"""
        p, out = 0, []
        while p + 4 < len(b) and u32(b, p) in (0, 0x100):
            out.append(p // 4)
            p = (b.index(b'\0', p + 4) + 4) & ~3
        return out

    def text_file(self, x, name):
        first, places, _, b, _ = self.text_parts(x)
        return self.text_show(first, places, b, name)

    def text_show(self, first, places, b, name):
        out = ['# %s: number, S for a speech shown in pages, text' % name,
               '# {0A} and the like: a byte. {PAGE}: new page. \\n: new line']
        for i, p in enumerate(places):
            e = b.index(b'\0', 4 * p + 4)
            s = text.show(b[4 * p + 4:e].replace(b'{', b'\x01OPEN').replace(b'\\', b'\x01BACK'))
            out.append('%d%s| %s' % (first + i, ' S ' if u32(b, 4 * p) else ' ', s.replace('{01}OPEN', '{7B}').replace('{01}BACK', '{5C}')))
        return '\n'.join(out) + '\n'

    def text_new(self, x, t):
        """-> places, block"""
        first, places, _, b, _ = self.text_parts(x)
        got = {}
        for l in t.split('\n'):
            m = re.match(r'(\d+) (S )?\| ?(.*)$', l)
            if m:
                s = m[3].replace('\\n', '\n').replace('{PAGE}', '\f')
                raw = b''.join(bytes([int(k[1:3], 16)]) if len(k) == 4 else k.encode('latin1') for k in re.findall(r'\{[0-9A-F]{2}\}|[\s\S]', s))
                got[int(m[1]) - first] = struct.pack('<I', 0x100 if m[2] else 0) + raw + b'\0'
            elif l.strip() and l[0] != '#':
                raise Error('unknown line: ' + l)
        if sorted(got) != list(range(len(places))):
            raise Error('the numbers must stay as they are')
        out, where, new = bytearray(), {}, [0] * len(places)
        for i in sorted(got, key=lambda i: (places[i], i)):
            if got[i] not in where or places[i] != where[got[i]][1]:
                out += bytes(-len(out) % 4)
                where[got[i]] = (len(out) // 4, places[i])
                out += got[i]
            new[i] = where[got[i]][0]
        if max(new) > 0xFFFF:
            raise Error('too much text')
        return new, bytes(out) + bytes(-len(out) % 4)

    # --- one asset -> {ending: bytes}
    def decode(self, o, s, t, n):
        d, b = self.d, self.d[o:o + s]
        if t in ('pal', 'res_pal'):
            c = self.palette(o, s)
            if len(c) % 32 and len(c) != 16:
                return {'.bin': c}
            v = struct.unpack('<%dH' % (len(c) // 2), c)
            return {'.pal': ('JASC-PAL\n0100\n%d\n' % len(v) + ''.join('%d %d %d\n' % tuple((x >> k & 31) * 255 // 31 for k in (0, 5, 10)) for x in v)).encode()}
        if t in ('tiles4', 'tiles8', 'res_tileset', 'tiles'):
            return {'.png': png(*self.tiles(o, s, t, n)[:2])}
        if t == 'rsprite':
            pic, pal = self.race_sprite(b, o)[:2]
            return {'.png': png(pic, pal, True)}
        if t in ('res_resource', 'resource', 'resource_lz', 'resource_huff'):
            x = unpack(d, o)[0]
            if any(p[4] + p[2] * p[3] // 2 > len(x) for a in self.spr_frames(x)[1] for f in a for p in f):
                return {'.bin': x}                                           # only the places of pieces, for texts
            pic, pal, _ = self.spr_picture(x)
            return {'.png': png(pic, self.res_palette(pal)[:16], True)}
        if t in ('res_font', 'bitmap', 'panorama', 'map'):
            return {'.png': png(*self.bitmap(o, t, n))}
        if t == 'sample':
            pcm = bytes(x ^ 0x80 for x in b)
            rate = int(re.search(r'_(\d+)hz', n)[1]) if 'hz' in n else 11025
            return {'.wav': b'RIFF' + struct.pack('<I', 36 + s + s % 2) + b'WAVEfmt ' + struct.pack('<IHHIIHH', 16, 1, 1, rate, rate, 1, 8) +
                    b'data' + struct.pack('<I', s) + pcm + bytes(s % 2)}
        if t == 'track':
            return {'.txt': music.track_to_text(b, n, u32(self.d, self.songs()[int(re.search(r'(\d+)_track', n)[1])] + 4)).encode()}
        if t == 'aipath':
            return {'.txt': path_text(n, b).encode()}
        if t == 'hits':
            area, polys, _ = hits.parse(d, o)
            return {'.txt': hits.to_text(area, polys, n).encode()}
        if t in ('blocks', 'res_layout', 'grid', 'res_res3') and (self.voxel or t[:3] == 'res'):
            c = unpack(d, o)[0]
            if t in ('blocks', 'res_layout'):
                return {'.txt': ('# %s: blocks of 4 x 4 tiles, as in the map of a background (tile, 1024 and 2048 flips, 4096 * palette)\n' % n +
                                 ''.join(' '.join(map(str, e)) + '   # %d\n' % k for k, e in enumerate(layout(c).reshape(-1, 16)))).encode()}
            return {'.txt': grid_text(n, c, 'numbers of blocks').encode()}
        if t == 'grid' and s > 4:
            return {'.txt': grid_text(n, b, 'numbers of blocks').encode()}
        if t == 'blocks':
            f = ('H', 'two bytes each: tile, 1024 and 2048 flips, 4096 * palette') if 'horizon' in n else ('B', 'numbers of tiles')
            return {'.txt': cells_text(n, b, f[0], 16, 'blocks of 4 x 4 tiles, ' + f[1]).encode()}
        if t in LISTS and not self.voxel:
            x = list_text(n, b, t)
            if x:
                return {'.txt': x.encode()}
        if t in ('mesh', 'objects', 'points'):
            return {'.bin': unpack(d, o)[0]}
        return {'.bin': b}

    def bitmap(self, o, t, n):
        """-> picture, colours.  The group picture (240 x 160); of the voxel prototype: maps, the skies
        (each pixel is two wide on the screen) and the bar of the fight (240 x 32)"""
        if t == 'res_font':
            pal = self.res_palette(154 if self.v == 'proto' else 157)        # PALETTE_GROUP_PICTURE
            return np.frombuffer(unpack(self.d, o)[0], 'u1').reshape(160, 240), pal
        import find_voxel as fv
        k = int(re.search(r'/(\d+)', n)[1])
        if t == 'bitmap':
            return np.frombuffer(self.d[o:o + 7680], 'u1').reshape(32, 240), self.res_palette(fv.level(33)['pal'])
        levels = [v for v in map(fv.level, range(u32(self.d, fv.NLEVELS))) if v['pal'] != 0xFFFF]
        if t == 'panorama':
            return fv.panorama(o)[0], self.res_palette([v for v in levels if v['panorama'] == k][-1 if k else 1]['pal'])
        if '_height' in n:
            return fv.load_map(k)[0], GREY
        return fv.load_map(k)[0], self.res_palette(([v for v in levels if v['colour'] == k] or levels)[0]['pal'])

    def panorama_bytes(self, o, s, old, new):
        """128 columns: u16 offsets; u8 empty rows, padding to 4, the pixels below them"""
        b = bytearray(self.d[o:o + s])
        for x in range(128):
            p = u16(b, 2 * x)
            top, q = b[p], p + 4 & ~3
            if (new[:top, x] != old[:top, x]).any():
                raise Error('the empty rows at the top must stay empty (column %d)' % x)
            b[q:q + 160 - top] = new[top:, x].tobytes()
        return bytes(b)

    def map_bytes(self, o, s, old, new):
        """u32 1 if the numbers of tiles are 16 bits; u32 size, numbers; u32 size, packed tiles; u32 size, tiles.
        A tile: flags (1 one colour, 2 stored as differences), highest, lowest, 0, 32 x 32 values.
        Tiles that have changed go behind the others; those that were there stay"""
        if (new == old).all():
            return self.d[o:o + s]
        import find_voxel as fv
        i, _, raw, size = fv.map_parts(o)
        ids = np.frombuffer(unpack(self.d, i)[0], '<u2' if u32(self.d, o) == 1 else 'u1').astype('<u2')
        side = int(len(ids) ** .5)
        first = u32(self.d, i + (u32(self.d, o + 4) + 3 & ~3))               # size of the packed tiles
        packed = len(unpack(self.d, i + (u32(self.d, o + 4) + 3 & ~3) + 4)[0]) // 0x404 if first else 0
        add, seen = bytearray(), {}
        for k in range(len(ids)):
            y, x = k // side * 32, k % side * 32
            t = new[y:y + 32, x:x + 32]
            if (t != old[y:y + 32, x:x + 32]).any():
                t = t.tobytes()
                if t not in seen:
                    seen[t] = packed + size // 0x404 + len(add) // 0x404
                    add += bytes((max(t) == min(t), max(t), min(t), 0)) + t
                ids[k] = seen[t]
        idx = lz77_pack(ids.tobytes())
        idx += bytes(-len(idx) % 4)
        middle = self.d[i + (u32(self.d, o + 4) + 3 & ~3):raw - 4]           # the packed tiles with their size
        return struct.pack('<II', 1, len(idx)) + idx + middle + struct.pack('<I', size + len(add)) + self.d[raw:raw + size] + bytes(add)

    def tiles(self, o, s, t, n):
        """-> picture, colours, number of tiles, bits, tiles in a row"""
        if t in ('tiles4', 'tiles8'):
            bpp = int(t[5])
            b = self.d[o + 2:o + s]
            pal = self.level_palette(o) or (GREY if bpp == 8 else [(i * 17,) * 3 for i in range(16)])
        else:
            b, bpp, k = unpack(self.d, o)[0], 4, int(n[-3:])
            x, row, pal = untile(b, 4), np.zeros(len(b) // 32, 'u1'), GREY
            for _, p, layers in reversed(self.pages()):                      # 16 colours for each tile: the first use decides
                for l in layers:
                    if l[1] == k:
                        pal = self.res_palette(p)
                        e = layout(unpack(self.d, self.res(2, l[0])[0])[0])[::-1]
                        e = e[(e & 0x3FF) < len(x)]
                        row[e & 0x3FF] = e >> 12
            if pal is GREY:
                pal = [(i * 17,) * 3 for i in range(16)] * 16
            return rows_of(x + 16 * row[:, None, None], 16), pal, len(x), 4
        x = untile(b, bpp)
        return rows_of(x, 16), pal, len(x), bpp

    def race_sprite(self, b, o):
        meta, frames, size = rare_sprite.parse(b, False)
        counts = [len(f) // 32 for f in frames]
        cw, ch, per, rows = rare_sprite.sheet_layout(counts)
        pic, places = np.zeros((ch * rows, cw * per), 'u1'), []
        for i, f in enumerate(frames):
            x, y, t = i % per * cw, i // per * ch, 0
            for side, cnt in rare_sprite.pieces(counts[i]):
                pic[y:y + side, x:x + side] = rows_of(untile(f[32 * t:32 * (t + cnt)], 4), side // 8)
                places.append((i, x, y, side))
                x, t = x + side, t + cnt
        p = self.pals.get(o)
        if p is None:                                                        # one that nothing names: the colours of its neighbour
            p = self.pals[max([x for x in self.pals if x < o] or [min(self.pals)])]
        return pic, rgb(self.d[p:p + 32]), places, meta, frames

    # --- {ending: bytes} -> bytes for the ROM
    def encode(self, o, s, t, n, f):
        d, b = self.d, self.d[o:o + s]
        if '.bin' in f:
            x = f['.bin']
            if t in ('mesh', 'objects', 'points', 'res_resource', 'resource', 'resource_lz', 'resource_huff') and (self.voxel or t[:3] == 'res'):
                return pack(b, x)
            if t in ('pal', 'res_pal') and self.packed(o, s):
                return pack(b, x)
            return x
        if t in ('pal', 'res_pal'):
            old = self.palette(o, s)
            l = [x.split() for x in f['.pal'].decode().split('\n') if x.strip()]
            v = [tuple(map(int, x[:3])) for x in l[3:]]
            if l[0] != ['JASC-PAL'] or len(v) != len(old) // 2:
                raise Error('must be a JASC-PAL file with %d colours' % (len(old) // 2))
            five = lambda x: (x * 31 + 254) // 255                           # noqa: E731
            x = b''.join(struct.pack('<H', five(r) | five(g) << 5 | five(bl) << 10 | u16(old, 2 * k) & 0x8000) for k, (r, g, bl) in enumerate(v))
            return pack(b, x) if self.packed(o, s) else x
        if t in ('tiles4', 'tiles8', 'res_tileset', 'tiles'):
            pic, pal, n, bpp = self.tiles(o, s, t, n)
            new = unpng(f['.png'], pic, pal)
            if t in ('res_tileset', 'tiles'):
                if ((new ^ pic) & 0xF0).any():
                    raise Error('a tile can only use the row of 16 colours that it has')
                new = new & 15
            x = retile(tiles_of(new)[:n], bpp)
            return b[:2] + x if t in ('tiles4', 'tiles8') else pack(b, x)
        if t == 'rsprite':
            pic, pal, places, meta, frames = self.race_sprite(b, o)
            new = unpng(f['.png'], pic, pal, True)
            out = [b''] * len(frames)
            for i, x, y, side in places:
                out[i] += retile(tiles_of(new[y:y + side, x:x + side]), 4)
            return rare_sprite.build(meta, out)
        if t in ('res_resource', 'resource', 'resource_lz', 'resource_huff'):
            x = unpack(d, o)[0]
            pic, pal, ps = self.spr_picture(x)
            return pack(b, self.spr_edit(x, unpng(f['.png'], pic, self.res_palette(pal)[:16], True), pic, ps))
        if t in ('res_font', 'bitmap', 'panorama', 'map'):
            old, pal = self.bitmap(o, t, n)
            x = unpng(f['.png'], old, pal)
            if t == 'map':
                return self.map_bytes(o, s, old, x)
            if t == 'panorama':
                return self.panorama_bytes(o, s, old, x)
            return x.tobytes() if t == 'bitmap' else pack(b, x.tobytes())
        if t == 'sample':
            return unwav(f['.wav'])
        x = f['.txt'].decode()
        if t == 'track':
            return music.track_from_text(x, n)
        if t == 'aipath':
            return path_bytes(x)
        if t == 'hits':
            return hits.build(*hits.from_text(x))
        if t in ('blocks', 'res_layout', 'grid', 'res_res3') and (self.voxel or t[:3] == 'res'):
            if t in ('blocks', 'res_layout'):
                r = numbers(x)
                old = unpack(d, o)[0]
                was = u16(old, 0) & 0x7FFF
                e = np.array(r, '<u2').reshape(-1)
                head = struct.pack('<H', len(r) | u16(old, 0) & 0x8000)
                if len(old) >= 2 + 48 * was:
                    return pack(b, head + (e & 0xFFF).tobytes() + (e >> 8 & 0xF0).astype('u1').tobytes() + old[2 + 48 * was:])
                return pack(b, head + e.tobytes() + old[2 + 32 * was:])
            old = unpack(d, o)[0]                                            # the bytes after the map stay
            return pack(b, grid_bytes(x) + old[4 + 2 * u16(old, 0) * u16(old, 2):])
        if t == 'grid':
            return grid_bytes(x)
        if t == 'blocks':
            return cells_bytes(x, 'H' if 'horizon' in n else 'B')
        return list_bytes(x, t, b)

    # --- pages of the front end
    def pages(self):
        """-> [(name, palette, [(blocks, tiles, map, priority)])]"""
        d, out = self.d, []
        if self.voxel:
            t, size, count, first = 0xDA6668, 0x64, u32(d, 0xDA6B7C), 0x14
        else:
            t, size, count, first = self.sym['gFePages'], 0x5C, 31, 0xC
        for k in range(count):
            r = t + size * k
            name = u32(d, r + 4) - BASE
            layers = [struct.unpack_from('<4HB', d, r + first + 0x14 * i) for i in range(4)]
            title = d[name:d.index(b'\0', name)].decode('latin1')
            out.append((title, u16(d, r + 8), [l[:3] + (l[4],) for l in layers if l[0] != 0xFFFF and l[1] and not l[3] & 0x300]))
        return out

    def page_picture(self, layers):
        pic = None
        for blocks, tiles, grid, _ in sorted(layers[::-1], key=lambda l: -l[3]):    # of the same priority the first is in front
            x = untile(unpack(self.d, self.res(4, tiles)[0])[0], 4)
            bl = layout(unpack(self.d, self.res(2, blocks)[0])[0]).reshape(-1, 4, 4)
            m = np.frombuffer(unpack(self.d, self.res(3, grid)[0])[0], '<u2')
            m = m[2:2 + m[0] * m[1]].reshape(m[1], m[0])
            e = bl[m].swapaxes(1, 2).reshape(4 * m.shape[0], -1)
            a = x[np.minimum(e & 0x3FF, len(x) - 1)]
            a = np.where(a > 0, a + 16 * (e >> 12).astype('u1')[..., None, None], 0)
            a = np.where((e & 0x400).astype(bool)[..., None, None], a[..., ::-1], a)
            a = np.where((e & 0x800).astype(bool)[..., None, None], a[..., ::-1, :], a)
            a = a.swapaxes(1, 2).reshape(8 * e.shape[0], -1)
            if pic is None:
                pic = a.copy()
            else:
                h, w = min(a.shape[0], pic.shape[0]), min(a.shape[1], pic.shape[1])
                pic[:h, :w][a[:h, :w] > 0] = a[:h, :w][a[:h, :w] > 0]
        return pic

    def ground_picture(self, k):
        w = self.levels[k]
        o = w[1] - BASE
        g = w[5] - BASE
        if o not in self.at or g not in self.at or not w[0]:
            return None
        x = untile(self.d[o + 2:o + self.at[o][0]], 8)
        width, height = struct.unpack_from('<HH', self.d, g)
        m = np.frombuffer(self.d[g + 4:g + 4 + 2 * width * height], '<u2').reshape(height, width)
        o, s, _ = self.name['levels/ground_blocks']
        e = np.frombuffer(self.d[o:o + s], 'u1').reshape(-1, 4, 4)[m].swapaxes(1, 2).reshape(4 * height, -1).astype(int)
        return x[np.minimum(e, len(x) - 1)].swapaxes(1, 2).reshape(8 * e.shape[0], -1), rgb(self.d[w[0] - BASE:w[0] - BASE + 512])

    def songs(self):
        o, s, _ = self.name['audio/songs/table']
        return [u32(self.d, o + 4 * k) - BASE for k in range(s // 4)]


def unwav(b):
    if b[:4] != b'RIFF' or b[8:12] != b'WAVE':
        raise Error('not a WAV file')
    o, fmt = 12, None
    while o + 8 <= len(b):
        n = u32(b, o + 4)
        if b[o:o + 4] == b'fmt ':
            fmt = struct.unpack_from('<HHIIHH', b, o + 8)
        elif b[o:o + 4] == b'data':
            if not fmt or fmt[0] != 1 or fmt[1] != 1 or fmt[5] != 8:
                raise Error('must be 8-bit mono PCM')
            return bytes(x ^ 0x80 for x in b[o + 8:o + 8 + n])
        o += 8 + n + n % 2
    raise Error('no sound in it')


# --- small tables of one kind go together into one file of data/: a line [name] offset size, then the bytes
def grouped(b):
    single = {'pal', 'res_pal', 'tiles4', 'tiles8', 'res_tileset', 'tiles', 'rsprite', 'res_resource', 'resource', 'resource_lz',
              'resource_huff', 'sample', 'track', 'aipath', 'hits', 'blocks', 'res_layout', 'grid', 'res_res3', 'mesh', 'res_font',
              'map', 'panorama', 'bitmap', 'text'} | set(LISTS)
    ones, groups = [], {}
    for o, s, t, n in b.map:
        if t in SKIP or t == 'text':
            continue
        if t in single or n.startswith('math/'):
            ones.append((o, s, t, n))
        else:
            groups.setdefault(t, []).append((o, s, n))
    return ones, groups


def group_text(b, items):
    out = ['# bytes; an entry keeps its size', '']
    for o, s, n in items:
        out.append('[%s] 0x%06X %d' % (n, o, s))
        out += [b.d[k:min(k + 16, o + s)].hex(' ') for k in range(o, o + s, 16)]
    return '\n'.join(out) + '\n'


def group_bytes(t):
    out, at = {}, None
    for l in t.split('\n'):
        l = l.split('#')[0].strip()
        if l.startswith('['):
            _, o, s = l.rsplit(None, 2)
            at = int(o, 16)
            out[at] = (int(s), bytearray())
        elif l:
            out[at][1].extend(bytes.fromhex(l))
    for o, (s, x) in out.items():
        if len(x) != s:
            raise Error('the entry at 0x%06X has %d bytes, not %d' % (o, len(x), s))
    return out


# --- commands ------------------------------------------------------------------------------------

B = None


def start(v):
    global B
    B = Build(v)


def write(name, b, into=None):
    p = '%s/%s' % (B.dir, name)
    os.makedirs(os.path.dirname(p), exist_ok=True)
    with open(p, 'wb') as f:
        f.write(b)
    return name, hashlib.sha1(b).hexdigest()


def one(e):
    return [write(e[3] + k, x) for k, x in B.decode(*e).items()]


def slug(s):
    return re.sub(r'\W+', '_', s.strip()).strip('_').lower()


def preview(job):
    kind, k = job
    if kind == 'ground':
        p = B.ground_picture(k)
        if p:
            write('previews/courses/level_%02d.png' % k, png(*p))
    elif kind == 'page':
        name, pal, layers = B.pages()[k]
        if layers:
            write('previews/pages/%02d_%s.png' % (k, slug(name)), png(B.page_picture(layers), B.res_palette(pal)))
    elif kind == 'song':
        write('previews/music/song_%02d.mid' % k, music.to_midi(*music.song(B.d, B.songs()[k])))
    elif kind == 'soundfont':
        write('previews/music/music.sf2', music.soundfont(B.d, B.songs()))


def edited():
    """files that differ from what the last extract wrote"""
    try:
        sums = json.load(open(B.dir + '/.sums.json'))
    except OSError:
        return [], []
    old, new = [], []
    for name, h in sums.items():
        try:
            x = open('%s/%s' % (B.dir, name), 'rb').read()
        except OSError:
            continue
        old.append(name)
        if hashlib.sha1(x).hexdigest() != h:
            new.append(name)
    return old, new


def extract(v, force=False):
    start(v)
    old, new = edited()
    if new and not force:
        sys.exit('%d files in %s were edited (%s%s) and would be lost. Move them away, or run  assets.py extract %s force'
                 % (len(new), os.path.relpath(B.dir), ', '.join(new[:5]), ', ...' if len(new) > 5 else '', v))
    ones, groups = grouped(B)
    jobs = [('page', k) for k in range(len(B.pages()))] + [('song', k) for k in range(len(B.songs()))] + [('soundfont', 0)]
    jobs += [('ground', k) for k in range(len(B.levels))]
    with Pool(initializer=start, initargs=(v,)) as p:
        rest = p.map_async(preview, jobs, 1)
        sums = dict(x for y in p.imap_unordered(one, ones, 16) for x in y)
        rest.get()
    for t, items in groups.items():
        sums.update([write('data/%s.txt' % t, group_text(B, items).encode())])
    for x, n in B.text_tables().items():
        sums.update([write(n + '.txt', B.text_file(x, n).encode('utf-8'))])
    for o, n in B.text_leftovers().items():
        b = unpack(B.d, o)[0]
        write('previews/leftover_%s.txt' % n.replace('/', '_'), B.text_show(0, B.text_records(b), b, n + ', which the game cannot reach').encode('utf-8'))
    for name in set(old) - set(sums):                                        # of an older version of this tool
        os.remove('%s/%s' % (B.dir, name))
    write('.sums.json', json.dumps(sums, indent=0, sort_keys=True).encode())
    n = {}
    for o, s, t, _ in ones:
        n[t] = n.get(t, 0) + 1
    print('%s: %d files in %s (%s)' % (v, len(sums), os.path.relpath(B.dir), ', '.join('%d %s' % (c, t) for t, c in sorted(n.items(), key=lambda x: -x[1]))))


class Patch:
    """a copy of the ROM with room for data that have grown"""
    def __init__(self, b):
        self.b, self.d = b, bytearray(b.d)
        o, s = max(((o, s) for o, s, t, n in b.map if t == 'fill'), key=lambda x: x[1])
        self.free, self.end = ((o + 3) & ~3, o + s) if s > 0x10000 else ((len(b.d) + 3) & ~3, 0x2000000)
        self.log = []

    def room(self, x):
        o = self.free
        self.free = (o + len(x) + 3) & ~3
        if self.free > self.end:
            raise Error('no room left in the ROM')
        self.d += b'\xff' * (self.free - len(self.d))
        self.d[o:o + len(x)] = x
        return o

    def words(self, o):
        """places that hold the address: in the code and the tables, not in pictures or sound"""
        d, w, out, i = self.b.d, struct.pack('<I', BASE + o), [], -1
        if not hasattr(self, 'closed'):
            self.closed = np.zeros(len(d) // 4 + 1, bool)
            for x, s, t, n in self.b.map:
                if t not in ('table', 'constants', 'soundinfo', 'charinfo', 'objects', 'classinfo', 'unnamed', 'tileanim'):
                    self.closed[(x + 3) // 4:(x + s) // 4] = True
        while True:
            i = d.find(w, i + 1)
            if i < 0:
                return out
            if not i & 3 and not self.closed[i // 4]:
                out.append(i)

    def put(self, o, s, t, n, x):
        if len(x) == s or len(x) < s and t != 'sample':
            self.d[o:o + s] = x + bytes(s - len(x)) if len(x) < s else x
            self.log.append('%s: %d of %d bytes' % (n, len(x), s))
            return
        kind = {'sprites': 1, 'page_blocks': 2, 'page_layouts': 3, 'tiles': 4, 'collision': 5, 'objects': 6, 'waypoints': 7, 'palettes': 0, 'maps': 9}
        m = re.match(r'frontend/res/(\d+)_(\d+)$', n) if not self.b.voxel else None
        bank = int(m[1]) if m else kind.get(n.split('/')[0]) if self.b.voxel else None
        if bank is not None:                                                 # an offset in the table of its bank
            h, base = self.b.bank(bank)
            at = [h + 4 + 4 * i for i in range(u32(self.b.d, h)) if u32(self.b.d, h + 4 + 4 * i) == o - base]
            value = lambda new: new - base                                   # noqa: E731
        else:
            at, value = self.words(o), lambda new: BASE + new
        if not at:
            raise Error('has grown from %d to %d bytes, and nothing is known to point at it' % (s, len(x)))
        new = o if len(x) <= s else self.room(x)
        if new == o:
            self.d[o:o + s] = x + bytes(s - len(x))
        for i in at:
            struct.pack_into('<I', self.d, i, value(new))
            if t == 'sample':                                                # start, length (or loop), last byte
                loops = u32(self.b.d, i - 12) in (2, 4)
                struct.pack_into('<II', self.d, i + 4, min(u32(self.b.d, i + 4), len(x) - 1) if loops else len(x) - 1, BASE + new + len(x) - 1)
        self.log.append('%s: %d bytes instead of %d, %s' % (n, len(x), s, 'in its place' if new == o else 'now at 0x%06X' % new))

    def put_text(self, x, n, t):
        first, old, o, b, e = self.b.text_parts(x)
        places, block = self.b.text_new(x, t)
        struct.pack_into('<%dH' % len(places), self.d, x + 12, *places)
        new = pack(self.b.d[o:o + 4], block)
        at = o
        if len(new) <= e - o:
            self.d[o:e] = new + bytes(e - o - len(new))
        else:
            at = self.room(new)
            struct.pack_into('<I', self.d, x + 8, at - x - 12)
        self.log.append('%s: %d bytes instead of %d%s' % (n, len(new), e - o, '' if at == o else ', now at 0x%06X' % at))


def build(v, out):
    start(v)
    try:
        sums = json.load(open(B.dir + '/.sums.json'))
    except OSError:
        sys.exit('assets/%s is missing: first run  assets.py extract %s' % (v, v))
    ones, groups = grouped(B)
    p, bad = Patch(B), 0

    def changed(name):
        try:
            x = open('%s/%s' % (B.dir, name), 'rb').read()
        except OSError:
            return None                                                      # deleted: as in the ROM
        return x if hashlib.sha1(x).hexdigest() != sums[name] else None
    ends = {}
    for name in sums:
        ends.setdefault(os.path.splitext(name)[0], []).append(name)
    jobs = [(n, lambda f, e=(o, s, t, n): p.put(*e, B.encode(*e, f))) for o, s, t, n in ones]
    jobs += [(n, lambda f, x=x, n=n: p.put_text(x, n, f['.txt'].decode('utf-8'))) for x, n in B.text_tables().items()]

    def group(f):
        for o, (s, x) in group_bytes(f['.txt'].decode()).items():
            if x != B.d[o:o + s]:
                p.put(o, s, 'table', B.at[o][2], bytes(x))
    jobs += [('data/' + t, group) for t in groups]
    for n, job in jobs:
        f = {name[len(n):]: changed(name) for name in ends[n]}
        if all(x is not None for x in f.values()):
            try:
                job(f)
            except (Error, SystemExit, ValueError, struct.error, IndexError, TypeError) as e:
                print('%s: %s' % (ends[n][0], e))
                bad += 1
    if bad:
        sys.exit('%d files have mistakes, no ROM written' % bad)
    print('\n'.join(p.log) or 'nothing was changed')
    with open(out, 'wb') as f:
        f.write(p.d)
    print('wrote ' + os.path.relpath(out))


def same(e):
    """one asset there and back -> (type, exact, name if it is wrong)"""
    o, s, t, n = e
    old = B.d[o:o + s]
    try:
        new = B.encode(*e, B.decode(*e))
        if new == old or new + bytes(max(0, s - len(new))) == old:
            return t, True, None
        if new[0] >> 4 == 1 and old[0] >> 4 in (1, 3, 5, 6) and unpack(new, 0)[0] == unpack(B.d, o)[0]:
            return t, False, None                                            # packed in another way
        return t, False, n
    except Exception as x:                                                   # every kind of mistake is a finding here
        return t, False, '%s (%s: %s)' % (n, type(x).__name__, x)


def check(v):
    start(v)
    ones, groups = grouped(B)
    n, bad = {}, []
    with Pool(initializer=start, initargs=(v,)) as p:
        for t, exact, wrong in p.imap_unordered(same, ones, 16):
            c = n.setdefault(t, [0, 0, 0])
            c[2 if wrong else 1 - exact] += 1
            bad += [wrong] if wrong else []
    for t, items in groups.items():
        ok = all(x == B.d[o:o + s] for o, (s, x) in group_bytes(group_text(B, items)).items())
        n[t] = [len(items), 0, 0] if ok else [0, 0, len(items)]
        bad += [] if ok else ['data/' + t]
    for x, name in B.text_tables().items():
        first, places, o, b, e = B.text_parts(x)
        new, block = B.text_new(x, B.text_file(x, name))
        n.setdefault('text', [0, 0, 0])[0 if new == places and block.rstrip(b'\0') == b.rstrip(b'\0') else 2] += 1
        bad += [] if new == places and block.rstrip(b'\0') == b.rstrip(b'\0') else [name]
    a = [sum(c[k] for c in n.values()) for k in range(3)]
    print('%s: %d assets come back exactly, %d the same but packed in another way, %d wrong' % (v, *a))
    for t, c in sorted(n.items()):
        if c[1] or c[2]:
            print('  %-14s %d exact, %d packed in another way, %d wrong' % (t, *c))
    for x in bad[:40]:
        print('  wrong: ' + x)
    return not bad


def main():
    a = sys.argv[1:]
    if len(a) < 2 or a[0] not in ('extract', 'build', 'check') or a[1] not in ('usa', 'eur', 'proto', 'voxel'):
        sys.exit(__doc__)
    if a[0] == 'extract':
        extract(a[1], a[2:] == ['force'])
    elif a[0] == 'build':
        build(a[1], a[2] if len(a) > 2 else '%s/bpilot_%s-mod.gba' % (TOP, a[1]))
    else:
        sys.exit(0 if check(a[1]) else 1)


if __name__ == '__main__':
    main()
