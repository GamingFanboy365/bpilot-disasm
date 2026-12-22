#!/usr/bin/env python3
"""
Map the data of one build: walks the game's own tables and writes
config/<version>/data_map.txt (<offset> <size> <type> <name>).  It holds only
places, sizes and types, no game content; progress.py and extract.py read it.

The table layouts are those of Diddy Kong Pilot (2003 build), see docs/data.md.
The voxel build has none of these tables; there only sprite containers,
samples, songs and text are looked for.

Usage: find_data.py <version>
"""
import sys, os, re, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rare_sprite, music, text   # noqa: E402

TOP = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BASE = 0x08000000
# bytes of a level object's settings, by class (the spacing of the records)
# tables among the code; the same offsets in all three builds (checked by the formulas)
CODE_DATA = ((0x260, 8, 'code/start_literals'),                    # where IntrMain's address goes, AgbMain
             (0xE70, 8, 'audio/ram_code_header'),               # size and run address of the mixer behind it
             (0x5E4, 0x10, 'code/bit_reverse_4'),               # 4-bit numbers mirrored, for the Huffman decoder
             (0xBDC, 0x24, 'code/obj_sizes'),                   # OBJ widths, heights by shape and size
             (0x16D4, 0x34, 'audio/event_jumps'),               # relative jumps by event type
             (0x283C, 0x200, 'audio/note_steps'),               # u32[128]: 0x40000 * 2 ^ ((note - 4) / 12)
             (0x2A3C, 0x64, 'audio/envelope_rates'),            # u8[100], falling from 254 to 0
             (0x2AA0, 0x404, 'audio/vibrato_sine'),             # s32[257]: 335544 * sin
             (0x2EA4, 0xB1A, 'audio/messages'))                 # 30 error messages
USERS = {'rare_ghost_get': ('ghostkeys', 'rare_ghost'), 'wipe_start': ('wipe', 'wipe_shape'),
         'weaponInit': ('odds', 'item_odds'), 'weaponbossInit': ('odds', 'item_odds_boss'),
         'save_buf_clear': ('constants', 'save_header')}     # who reads a constant says what it is
INFO_SIZE = {4: 8, 8: 8, 15: 12, 18: 8, 19: 8, 20: 16, 24: 12, 27: 4, 35: 8, 44: 36, 45: 28, 46: 16}
RATES = (8000, 11025, 12000, 13379, 14000, 16000, 22050, 32000, 44100, 48000)
LEVEL = 0x94
GRID, EDGES, POINTS = 'grid', 'edges', 'points'
LEVEL_FIELDS = {
    0x00: ('palette', 'pal'), 0x04: ('bg_a', 'tiles8'), 0x0C: ('bg_c', 'tiles4'), 0x10: ('bg_d', 'tiles8'),
    0x14: ('ground', GRID), 0x1C: ('horizon_a', GRID), 0x20: ('horizon_b', GRID), 0x24: ('horizon_c', GRID),
    0x34: ('objects', 'objects'), 0x38: ('ai_path', 'aipath'), 0x3C: ('ai_path_rev', 'aipath'), 0x40: ('hits', 'hits'),
    0x44: ('edges_in', EDGES), 0x48: ('edges_out', EDGES), 0x4C: ('edges_in_rev', EDGES), 0x50: ('edges_out_rev', EDGES),
    0x54: ('flyby', 'flyby'), 0x58: ('flyby_rev', 'flyby'), 0x5C: ('checkpoints', 'checkpoints'),
    0x60: ('checkpoints_rev', 'checkpoints'), 0x64: ('camera', POINTS), 0x68: ('camera_rev', POINTS),
    0x6C: ('autopilot', POINTS), 0x70: ('autopilot_rev', POINTS)}


def symbols(v):
    out = {}
    for line in open('%s/config/%s/symbols.txt' % (TOP, v)):
        p = line.split('#')[0].split()
        if len(p) >= 2 and ':' not in p[0]:
            out[p[1]] = int(p[0], 16)
    return out


class Map:
    def __init__(self, v):
        self.v = v
        self.d = open('%s/baserom_%s.gba' % (TOP, v), 'rb').read()
        self.a = {}
        self.sym = symbols(v)
        self.bad = []

    def u16(self, o):
        return struct.unpack_from('<H', self.d, o)[0]

    def u32(self, o):
        return struct.unpack_from('<I', self.d, o)[0]

    def ptr(self, o):
        w = self.u32(o)
        return w - BASE if BASE < w < BASE + len(self.d) else None

    def add(self, o, size, typ, name):
        if o is None or o in self.a and self.a[o][0] >= size:
            return
        if size <= 0 or o + size > len(self.d):
            self.bad.append((o, size, typ, name))
            return
        self.a[o] = (size, typ, name)

    # sizes, by type
    def size(self, typ, o):
        d = self.d
        if typ == 'tiles8':
            return 2 + 64 * self.u16(o)
        if typ == 'tiles4':
            return 2 + 32 * self.u16(o)
        if typ == GRID:
            return 4 + 2 * self.u16(o) * self.u16(o + 2)
        if typ == EDGES:
            return 4 + 52 * self.u32(o)
        if typ == POINTS:
            return 4 + 12 * self.u32(o)
        if typ == 'flyby':
            return 4 + 12 * struct.unpack_from('<h', d, o)[0]
        if typ == 'checkpoints':
            return 4 + 16 * self.u32(o)
        if typ == 'aipath':
            n = struct.unpack_from('<Hh', d, o)[1]
            if n <= 0:
                return 4
            if n > 400:
                return 0
            nl = max(sum(struct.unpack_from('<HH', d, o + 4 + 0x2C * i + 6)) for i in range(n))
            return 4 + 0x2C * n + 4 * nl
        if typ == 'hits':
            import hits
            return hits.size(d, o)
        if typ == 'objects':
            n = 0
            while self.ptr(o + 16 * n + 12) is not None and 1 <= d[self.ptr(o + 16 * n + 12)] < 64:
                n += 1
            return 16 * n + (16 if d[o + 16 * n:o + 16 * n + 16] == bytes(16) else 0)
        raise ValueError(typ)

    def sprite(self, o, name):
        try:
            size = rare_sprite.parse(self.d[o:o + 0x100000])[2]
        except (ValueError, struct.error, IndexError):
            return False
        self.add(o, size, 'rsprite', name)
        return True

    def levels(self):
        t = self.sym['gLevelHeaders'] - BASE
        self.add(t, 30 * LEVEL, 'table', 'levels/headers')
        for k in range(1, 30):
            for f, (n, typ) in LEVEL_FIELDS.items():
                p = self.ptr(t + k * LEVEL + f)
                if p is None:
                    continue
                size = 0x200 if typ == 'pal' else self.size(typ, p)
                self.add(p, size, typ, 'levels/%02d/%s' % (k, n))
                if typ == 'objects':
                    for i in range(size // 16):
                        q = self.ptr(p + 16 * i + 12)
                        if q:
                            self.add(q, INFO_SIZE.get(self.d[q], 4), 'classinfo', 'levels/classinfo/%06x' % q)

    def blocks(self):
        """the 4 x 4 blocks the horizons (32 bytes) and grounds (16 bytes) are made of"""
        for name, fields, n, sym in (('ground_blocks', ('ground',), 16, 'gGroundBlocks'),
                                     ('horizon_blocks', ('horizon_a', 'horizon_b'), 32, 'gHorizonBlocks')):
            top = 0
            for o, (s, t, nm) in self.a.items():
                if t == GRID and nm.split('/')[-1] in fields:
                    top = max(top, max(struct.unpack_from('<%dH' % ((s - 4) // 2), self.d, o + 4) or (0,)))
            self.top = getattr(self, 'top', {})
            self.top[name] = top
            if name == 'horizon_blocks':        # a few maps hold entries, not block numbers
                top = min(top, (self.sym['gGroundBlocks'] - self.sym[sym]) // n - 1)
            if sym in self.sym:
                self.add(self.sym[sym] - BASE, n * (top + 1), 'blocks', 'levels/' + name)

    def sprites(self):
        t, e = self.sym['gSpriteTable'] - BASE, self.sym['gObjClassTable'] - BASE
        self.add(t, e - t, 'table', 'sprites/table')
        self.add(e, 1080, 'table', 'objects/class_table')
        for k in range((e - t) // 16):
            g, p = self.ptr(t + 16 * k), self.ptr(t + 16 * k + 4)
            if g and not self.sprite(g, 'sprites/%03d' % k):
                self.bad.append((g, 0, 'rsprite', 'sprites/%03d' % k))
            if p:
                self.add(p, 0x20, 'pal', 'sprites/%03d_palette' % k)

    def loose_sprites(self):
        """Every other Rare sprite container: header size field, then 0x16"""
        d, o = self.d, 0
        starts = sorted((x, x + s[0]) for x, s in self.a.items() if s[1] == 'rsprite')
        import bisect
        while True:
            o = d.find(b'\x16\x00', o + 1)
            if o < 0:
                return
            c = o - 2
            if c & 3:
                continue
            i = bisect.bisect_right(starts, (c, 1 << 40)) - 1
            if i >= 0 and starts[i][0] <= c < starts[i][1]:
                o = starts[i][1] - 1
                continue
            ft = self.u16(c)
            if not 0x16 <= ft <= 0x2000 or self.u16(c + 4) == 0 and ft & 1:
                continue
            try:
                meta, frames, size = rare_sprite.parse(d[c:c + 0x100000])
                ok = len(frames) > 0 and sum(map(len, frames)) >= 32 and size >= 48
                ok = ok and rare_sprite.build(meta, frames) == d[c:c + size]
            except (ValueError, struct.error, IndexError, KeyError):
                continue
            if ok:
                self.add(c, size, 'rsprite', 'sprites/other/%06x' % c)
                o = c + size - 1

    def courses(self):
        t = self.sym['gCourses'] - BASE
        k = 0
        while 0 < self.u32(t + 0x1C * k) < 0x200 and self.u32(t + 0x1C * k + 4) < 30:
            p, q = self.ptr(t + 0x1C * k + 12), self.ptr(t + 0x1C * k + 16)
            if p:
                self.add(p, 0x200, 'pal', 'courses/%02x_palette' % self.u32(t + 0x1C * k))
            if q:
                self.add(q, 0x100, 'pal', 'courses/%02x_sky' % self.u32(t + 0x1C * k))
            k += 1
        self.add(t, 0x1C * k, 'table', 'courses/records')

    def chars(self):
        t = self.sym['gCharInfo'] - BASE
        for k in range(16):
            r = self.ptr(t + 4 * k)
            if r is None or not (t < r < t + 0x4000):
                break
            self.add(r, 0x7C, 'charinfo', 'characters/%d' % k)
        self.add(t, 4 * k, 'table', 'characters/records')

    def samples(self):
        d = self.d
        W = struct.unpack_from('<%dI' % (len(d) // 4), d)
        n, r = 0, {}
        for i in range(3, len(W) - 3):
            s, e = W[i], W[i + 2]
            if BASE <= s < BASE + len(d) and s < e < BASE + len(d) and e - s < 0x100000 and \
                    W[i - 2] in RATES and W[i - 1] < 128 and W[i - 3] < 8:
                r.setdefault(s - BASE, (e + 1 - s, W[i - 2]))
        for n, s in enumerate(sorted(r)):
            self.add(s, r[s][0], 'sample', 'audio/samples/%03d_%dhz' % (n, r[s][1]))

    def songs(self):
        """songs: gSongTable -> {tracks, division, track list, program map, instruments}"""
        args = {0: 3, 1: 1, 2: 2, 3: 3, 5: 2, 6: 2, 7: 2, 8: 1, 10: 2, 11: 0}   # by low nibble; the high one is the channel
        self.nsongs, self.song_records, seen = 0, [], set()
        t = self.sym.get('gSongTable')
        if t is None:
            return
        t -= BASE
        d = self.d
        while True:
            r = self.ptr(t + 4 * self.nsongs)
            if r is None or not 1 <= self.u32(r) <= 16 or self.ptr(r + 8) is None:
                break
            k, n, tl = self.nsongs, self.u32(r), self.ptr(r + 8)
            for x in range(n):
                i = b = self.ptr(tl + 4 * x)
                while True:
                    c = d[i] & 15
                    i += 1 + args[c]
                    if c == 11:
                        break
                if b not in seen:
                    seen.add(b)
                    self.add(b, i - b, 'track', 'audio/songs/%02d_track_%02d' % (k, x))
            self.add(tl, 4 * n, 'table', 'audio/songs/%02d_tracklist' % k)
            self.add(r, 20, 'table', 'audio/songs/%02d_record' % k)
            self.song_records.append(r)
            self.nsongs += 1
        self.add(t, 4 * self.nsongs, 'table', 'audio/songs/table')

    def text(self):
        for lang, (h, e, r) in zip(text.LANGS, text.blocks(self.d)):
            self.add(h, e - h, 'text', 'text/' + lang)
        f = self.d.find(b'SELECT A SLOT\0') - 8
        if f > 0 and self.d[f] == 0:
            o = f - 6
            while self.u16(o) and f - o < 0x1000:
                o -= 2
            self.add(o - 12, f - o + 12, 'table', 'text/offsets')   # with its header

    def fill(self, lo, hi):
        """padding in a gap nothing else covers: long runs of one byte or of
        a repeated pair of bytes (the prototype's upper half is all 0C 0F)"""
        import numpy as np
        x = np.frombuffer(self.d[lo:hi], 'u1')
        if len(x) < 256:
            return []
        same = np.concatenate(([0], (x[2:] == x[:-2]).astype('i1'), [0]))
        e = np.flatnonzero(np.diff(same))
        out = []
        for i, j in zip(e[::2], e[1::2]):
            n = int(j - i) + 2
            if n >= (256 if x[i] == 255 else 1024):
                out.append((lo + int(i), n))
        return out

    def res_size(self, d, o):
        """Size of a framework resource (0 if there is none): {u16 pieces, CDCD,
        u32 offset[k], 8 bytes, ...}; offsets count from the first one, which
        is 4k + 8, and the last is the end.  Compressed ones have 4 more bytes
        (u16, u8 1, pad) in front."""
        if d[o + 2:o + 4] != b'\xcd\xcd' or o + 12 > len(d):
            return 0
        first = struct.unpack_from('<I', d, o + 4)[0]
        if first & 3 or not 0x10 <= first <= 0x800 or o + 4 + first > len(d):
            return 0
        offs = struct.unpack_from('<%dI' % ((first - 8) // 4), d, o + 4)
        if any(x >= y for x, y in zip(offs, offs[1:])) or offs[-1] > 0x80000:
            return 0
        return offs[-1] + 4

    def resources(self):
        """front-end sprites (also the voxel build's), stored or LZ77"""
        import re
        self.res = [0, 0]
        o = 2
        while True:
            o = self.d.find(b'\xcd\xcd', o)
            if o < 0:
                break
            n = self.res_size(self.d, o - 2) if o & 3 == 2 else 0
            if n:
                self.res[0] += 1
                self.add(o - 2, n, 'resource', 'frontend/sprites/%06x' % (o - 2))
                o += n - 2
            o += 2
        W = set(struct.unpack('<%dI' % (len(self.d) // 4), self.d))
        end = -1
        for m in re.finditer(rb'(?=\x10...)', self.d, re.S):
            o = m.start()
            if o & 3 or o < end:
                continue
            size = self.u32(o) >> 8
            if not 0x20 <= size <= 0x40000:
                continue
            near = end >= 0 and o == (end + 3) & ~3
            # the stream must start as a resource, follow another stream or be pointed at
            res = self.d[o + 4] == 0 and b'\xcd\xcd' in self.d[o + 5:o + 13]
            if not (near or res or o + BASE in W):
                continue
            try:
                out, e = text.lz77(self.d, o)
            except (ValueError, IndexError):
                continue
            if e - o > size * 9 // 8 + 8 or not (res or e - o < size * .95):
                continue
            if self.res_size(out, 4) or self.res_size(out, 0):
                self.add(o, e - o, 'resource_lz', 'frontend/sprites_lz/%06x' % o)
            else:
                self.add(o, e - o, 'lz77', 'lz77/%06x' % o)
            self.res[1] += 1
            end = e

    def banks(self):
        """gResTables: 11 offsets to a count, then that many offsets and the end"""
        if 'gResTables' not in self.sym:
            return
        t = self.sym['gResTables'] - BASE
        b = t + 44
        kinds = ('pal', 'resource', 'layout', 'res3', 'tileset', 'res5', 'res6', 'res7', 'text', 'res9', 'font')
        self.add(t, 44, 'table', 'frontend/res/tables')
        for k in range(11):
            h = b + self.u32(t + 4 * k)
            n = self.u32(h)
            offs = [self.u32(h + 4 + 4 * i) for i in range(n + 1)]
            self.add(h, 8 + 4 * n, 'table', 'frontend/res/%d_index' % k)
            for i in range(n):
                if offs[i] >= 0xFFFFFF00 or k == 8:              # none, or the text (see text())
                    continue
                e = min([x for x in offs[i + 1:] if offs[i] < x < 0xFFFFFF00] + [h - b])
                self.force(b + offs[i], e - offs[i], 'res_' + kinds[k], 'frontend/res/%d_%03d' % (k, i))

    def force(self, o, size, typ, name):
        """like add, but a table's extent replaces what a scan found inside it"""
        for x in [x for x in self.a if o <= x < o + size]:
            del self.a[x]
        self.add(o, size, typ, name)

    def sounds(self):
        """sound effects, instruments and their key maps"""
        for sym in ('gSfxTable', 'gInstrumentTable', 'gProgramMap'):
            if sym not in self.sym:
                return
        t, e = self.sym['gSfxTable'] - BASE, self.sym['gResTables'] - BASE
        self.add(t, e - t, 'table', 'audio/sfx_table')              # the instruments are its last entries
        top = 0
        for k in range((e - t) // 4):
            r = self.ptr(t + 4 * k)
            self.add(r, 0x44, 'soundinfo', 'audio/sfx/%03d' % k)
            q, n = self.ptr(r + 16), self.u32(r + 20)
            if q is not None and q not in self.a and n < 0x40000:   # a sample the scan of the samples missed
                self.add(q, n, 'sample', 'audio/samples/sfx_%03d' % k)
            top = max(top, r + 0x44)
        m = self.sym['gProgramMap'] - BASE
        self.add(m, 128, 'table', 'audio/program_map')
        for k in range((m - top) // 128):
            self.add(top + 128 * k, 128, 'keymap', 'audio/keymaps/%d' % k)

    def fixed(self):
        for sym, size, name in (('gSinTable', 0x204, 'sin'), ('gTanTable', 0x204, 'tan'), ('gAtanTable', 0x402, 'atan'),
                                ('gReciprocalTable', 0x10000, 'reciprocal')):
            if sym in self.sym:
                self.add(self.sym[sym] - BASE, size, 'table', 'math/' + name)
        if 'gTanTable' in self.sym:
            self.add(self.sym['gTanTable'] - BASE + 0x204, 0x202, 'table', 'math/asin')
        if 'gSpriteViewFrames' in self.sym:
            self.add(self.sym['gSpriteViewFrames'] - BASE, 0x1088, 'table', 'sprites/view_frames')
        if self.d[0xFE0000:0xFE0004] == b'\x0e\0\0\xea':           # see docs/data_formats.md
            for o, n in ((0xFE0000, 0x70C), (0xFE0FFE, 0x16B2), (0xFE3000, 0x90)):
                self.add(o, n, 'debugstub', 'debug/stub_%06x' % o)
            if self.d[0xFFF000:0xFFF004] == b'\x0e\0\0\xea':
                self.add(0xFFF000, 0x830, 'debugstub', 'debug/stub_fff000')
        o = self.d.find(b'SOUND MONITOR ACTIVE')
        if o > 0:
            o &= ~0xFFFF
            self.add(o, self.d.index(b'\xff', o) - o, 'log', 'debug/sound_monitor_log')
        self.add(4, 0xBC, 'header', 'header')
        for l in open('%s/config/%s/symbols.txt' % (TOP, self.v)):      # tables with a size in their note
            m = re.match(r'0x(\w+)\s+(\w+)\s+# (?:own: )?\[(\d+)\]', l)
            if m:
                self.add(int(m[1], 16) - BASE, int(m[3]), 'constants', 'code/' + m[2])
        for o, n, name in CODE_DATA:
            self.add(o, n, 'table', name)
        t = self.sym.get('gLevelHeaders')
        if t:                                                    # animated tiles of two levels
            for k in range(1, 30):
                p = self.ptr(t - BASE + k * LEVEL + 8)
                if p is not None and self.u32(p) == 1:
                    q = [self.ptr(p + 16 + 4 * i) for i in range(self.u16(p + 14 - 2))]
                    if q and all(q):
                        self.add(p, max(q) + (q[1] - q[0]) - p, 'tileanim', 'levels/%02d/bg_b' % k)

    pal_before = []

    def constants(self, v):
        """constants of the code: a block runs from an address the code (or a
        table) holds to the next one, inside the regions of the linker's rodata"""
        if 'gCourses' not in self.sym:
            return
        import json
        db = json.load(open('%s/build/%s/db.json' % (TOP, v)))
        refs = {x - BASE for x in db['pools'].values() if isinstance(x, int) and BASE <= x < BASE + len(self.d)}
        refs.discard(self.sym.get('gRareLapTimes', BASE) - BASE + 8)     # the code starts at the second entry
        names = {a - BASE: n for n, a in self.sym.items() if a >= BASE}
        code = {int(k) for k in db['insns']}
        first = min(o for o, x in self.a.items() if x[2] == 'levels/01/palette' or x[2].startswith('courses/') and x[1] == 'pal')
        eep = self.d.find(b'EEPROM_V')
        regions = [(self.sym['gSinTable'] - BASE, first),
                   (self.sym['gObjClassTable'] - BASE + 1080, self.sym['gLevelHeaders'] - BASE),
                   (eep, max(o for o, x in self.a.items() if x[1] == 'charinfo') + 0x7C)]
        fe = self.sym['gFePages'] - BASE
        regions.append((regions[2][1], min(o for o, x in self.a.items() if o > fe and x[1] in ('track', 'sample'))))
        import bisect
        fs = sorted(int(k) for k in db['funcs'])
        fname = {(a & ~1) - BASE: n for n, a in self.sym.items() if a >= BASE}
        user = {}
        for k, x in db['pools'].items():
            if isinstance(x, int):
                user.setdefault(x - BASE, set()).add(fname.get(fs[bisect.bisect_right(fs, int(k)) - 1], ''))
        chars = [o for o, x in self.a.items() if x[1] == 'charinfo']
        # 31 palettes nothing points at, straight before those of the levels
        while first - 0x200 > regions[0][0] and len(self.pal_before) < 31:
            first -= 0x200
            self.pal_before.append(first)
            self.add(first, 0x200, 'pal', 'unreferenced/%06x' % first)
        for lo, hi in regions:
            r = {x for x in refs if lo <= x < hi} | {lo} | {x for x in names if lo <= x < hi}
            for o in range((lo + 3) & ~3, hi - 3, 4):            # tables inside the region
                q = self.ptr(o)
                if q is not None and lo <= q < hi:
                    r.add(q)
            if lo == self.sym['gObjClassTable'] - BASE + 1080:   # animation scripts, from the sprite table
                for o in range(self.sym['gSpriteTable'] - BASE, lo - 1080, 16):
                    q = self.ptr(o + 8)
                    if q is not None and lo <= q < hi:
                        r.add(q)
            for c in chars:                                       # speed curves of the characters
                r |= {q for q in (self.ptr(c + i) for i in range(0, 0x7C, 4)) if q is not None and lo <= q < hi}
            taken = sorted((o, o + x[0]) for o, x in self.a.items() if o < hi and o + x[0] > lo)
            r |= {e for _, e in taken if lo < e < hi}
            cuts = sorted(r) + [hi]
            for o, e in zip(cuts, cuts[1:]):
                nxt = [a for a, b in taken if a >= o]
                if any(a <= o < b for a, b in taken):
                    continue
                e = min([e] + nxt)
                if e <= o:
                    continue
                w = [self.ptr(x) for x in range(o, e - 3, 4)] if o % 4 == 0 else []
                typ = 'jumptable' if w and all(x in code for x in w) else 'constants' if o in names else 'unnamed'
                if typ != 'jumptable':
                    for f in user.get(o, ()):
                        if f in USERS:
                            typ, n = USERS[f]
                            names.setdefault(o, '%s_%06x' % (n, o))
                if typ == 'unnamed':
                    if lo == regions[1][0] and self.d[o:e].find(b'\xff') >= 0:
                        typ, names[o] = 'anim', 'anim_%06x' % o
                    if (e - o) % 896 == 0 and all(self.d[i + 3] == 0 for i in range(o, e, 4)):
                        typ, names[o] = 'glyphs', 'glyphs_%06x' % o       # u16 tile, u8 width for 224 characters
                    if (e - o) == 132 and any(self.ptr(c + i) == o for c in chars for i in range(0, 0x7C, 4)):
                        typ, names[o] = 's32list', 'curve_%06x' % o
                # 'unnamed': the start is known, the meaning is not; progress.py doesn't count it
                self.add(o, e - o, typ, 'code/' + names.get(o, '%06x' % o))

    def unreferenced(self):
        """Gaps between known pieces that well-formed pieces of the neighbours'
        kinds fill exactly: 'located' if some word holds the address, else
        'unreferenced'."""
        order = ['aipath', 'aipath', 'checkpoints', 'checkpoints', EDGES, EDGES, EDGES, EDGES, 'flyby', 'flyby',
                 POINTS, POINTS, POINTS, POINTS, POINTS, POINTS]

        def chain(o, end, kinds, k=0, ordered=False):
            if o == end:
                return []
            for i in range(k if ordered else 0, len(kinds)):
                try:
                    n = self.size(kinds[i], o)
                except (struct.error, IndexError):
                    continue
                if n < 4 or o + n > end:
                    continue
                r = chain(o + n, end, kinds, i + 1, ordered)
                if r is None and n & 3 and not any(self.d[o + n:(o + n + 3) & ~3]) and (o + n + 3) & ~3 <= end:
                    r = chain((o + n + 3) & ~3, end, kinds, i + 1, ordered)
                if r is not None:
                    return [(o, n, kinds[i])] + r
            return None

        words = set(struct.unpack('<%dI' % (len(self.d) // 4), self.d))
        where = lambda o: ('located' if BASE + o in words else 'unreferenced') + '/%06x' % o   # noqa: E731
        items = sorted((o, x[0], x[1], x[2]) for o, x in self.a.items())
        end, prev = 0, ('', '')
        for o, n, typ, name in items + [(len(self.d), 0, 'end', '')]:
            if o > end and prev[0]:
                g, around = o - end, {prev[0], typ}
                tag = where(end)
                blob = self.d[end:o]
                if g <= 8 and not any(blob):
                    self.add(end, g, 'fill', 'align/%06x' % end)
                elif around == {'sample'}:
                    self.add(end, g, 'sample', 'audio/samples/' + tag)
                elif (around <= {'pal', 'tiles8', 'rsprite'} or name == 'sprites/table') and 'pal' in around and g % 0x20 == 0 and \
                        not any(self.d[end + i + 1] & 0x80 for i in range(0, g, 2)):
                    step = 0x200 if g % 0x200 == 0 else 0x20
                    for i in range(0, g, step):
                        self.add(end + i, step, 'pal', where(end + i))
                elif 'gLifeMeterGlowPalette' in self.sym and g == 16 and blob == self.d[self.sym['gLifeMeterGlowPalette'] - BASE:][:16]:
                    self.add(end, g, 'pal', 'sprites/life_meter_glow_half')      # 8 colours of the 16
                elif around <= {'rsprite'} and self.u16(end + 2) == 0x16:
                    self.add(end, g, 'rsprite', tag)
                elif self.fill(end, o):                          # padding, or what lies between padding
                    f = self.fill(end, o)[0][0]
                    if prev[0] == 'text' and f - end < 0x800:
                        self.add(end, f - end, 'table', prev[1] + '_index')
                elif prev[1].startswith('frontend/res/') and typ == 'text' and g % 2 == 0 and \
                        all(self.u16(i) <= self.u16(i + 2) for i in range(end, o - 40, 2)):
                    self.add(end, g, 'table', name + '_index')
                elif prev[0] == 'text' and g < 0x800:
                    self.add(end, g, 'table', prev[1] + '_index')
                else:
                    if around & {'aipath', 'checkpoints', EDGES, POINTS, 'flyby'}:
                        c = chain(end, o, order, 0, True)
                    elif around & {'tiles8', 'tiles4', GRID}:
                        c = chain(end, o, ['tiles4', 'tiles8'] if GRID not in around else [GRID])
                    else:
                        c = None
                    for x, m, t in c or ():
                        self.add(x, m, t, where(x))
            if o + n > end:
                end, prev = o + n, (typ, name)

    def pages(self):
        if 'gFePages' in self.sym:
            self.add(self.sym['gFePages'] - BASE, 31 * 0x5C, 'table', 'frontend/pages')


def main():
    v = sys.argv[1]
    m = Map(v)
    if 'gLevelHeaders' in m.sym:
        m.levels(), m.blocks(), m.sprites(), m.courses(), m.chars(), m.pages()
    m.resources(), m.songs(), m.samples(), m.text(), m.loose_sprites()
    m.banks(), m.sounds(), m.fixed(), m.constants(v), m.unreferenced()
    out, end = [], 0

    def pad(lo, hi):
        for x, n in m.fill(lo, hi):
            out.append('0x%06X 0x%06X %-11s %s' % (x, n, 'fill', 'fill/%06x' % x))
    for o in sorted(m.a):
        s, t, n = m.a[o]
        if o < end:                            # overlap: keep the first
            continue
        pad(end, o)
        out.append('0x%06X 0x%06X %-11s %s' % (o, s, t, n))
        end = o + s
    pad(end, len(m.d))
    with open('%s/config/%s/data_map.txt' % (TOP, v), 'w') as f:
        f.write('# Data map: <rom offset> <size> <type> <name>   (generated by tools/find_data.py)\n' + '\n'.join(out) + '\n')
    by = {}
    for l in out:
        p = l.split()
        by.setdefault(p[2], [0, 0])
        by[p[2]][0] += 1
        by[p[2]][1] += int(p[1], 16)
    print(v, 'songs', m.nsongs, ' '.join('%s:%d/%d' % (k, a, b) for k, (a, b) in sorted(by.items())), getattr(m, 'top', ''), m.res, 'BAD', len(m.bad), m.bad[:4])


if __name__ == '__main__':
    main()
