#!/usr/bin/env python3
"""
Data of the voxel prototype, found by following the program's own tables.

Usage: find_voxel.py map <out.txt>       lines "0xOFFSET 0xSIZE type name"
       find_voxel.py render <outdir>     top-down PNGs of every voxel map
       find_voxel.py check               decompress every asset, compare the
                                         length read with the space in the bank
       find_voxel.py usage               bank entries and which level uses them

Reads baserom_voxel.gba from the current directory, $VOXEL_ROM, or beside tools/.
See docs/voxel_prototype.md for the formats.
"""
import os
import re
import struct
import sys

BASE = 0x08000000
ASSET_TABLE, ASSET_BASE, NBANKS = 0x531D4, 0x53200, 11      # asset_get_ptr 0x08002068
PAGES, NPAGES = 0xDA6668, 0xDA6B7C                          # page_get_record 0x080286E4
LEVELS, NLEVELS = 0xDA6B80, 0xDA7168                        # level_get_record 0x080286F4
CLASSES, NCLASSES = 0xDA5E4C, 0xDA6664                      # sub_080037DC
SONGS, SFX = 0xDA80C8, 0xDA7FD4                             # audio, 0x0803AA4C / 0x0803AA54
AUDIO_COUNTS = 0xED1D18                                     # u32 songs, u32 sound effects, u32 0
FONTS, NFONTS = 0xED2F1C, 5                                 # sub_0803C188
BANKS = {0: 'palettes', 1: 'sprites', 2: 'page_blocks', 3: 'page_layouts', 4: 'tiles', 5: 'collision',
         6: 'objects', 7: 'waypoints', 8: 'text', 9: 'maps', 10: 'legal_palette'}
RATES = (8000, 11025, 12000, 12000, 13379, 14000, 16000, 22050, 32000, 44100, 48000)
# window shapes of the screen wipes: (address, rows read by the code, spans per row);
# sub_08011C30, sub_08011E6C and sub_080122E0 set all three
WIPES = [(0x449D8, 159, 1), (0x44C58, 82, 1), (0x44DA4, 360, 2), (0x458EC, 206, 2), (0x45F64, 400, 2),
         (0x46BEC, 296, 2), (0x47534, 459, 2), (0x48394, 575, 2), (0x49594, 466, 2), (0x4A42C, 393, 2),
         (0x4B07C, 491, 2), (0x4BFDC, 482, 2), (0x4CEF4, 366, 2), (0x4DA6C, 480, 2)]
ANIMS = [0xDA766C, 0xDA76E0, 0xDA7754, 0xDA77C8]            # 6 x {u16 0, u16 count, u8 *frames}
LETTERS, CREDITS = 0xDA716C, 0xDA7854
CODE_END = 0x42C64


def rom_path():
    here = os.path.dirname(os.path.abspath(__file__))
    for p in (os.environ.get('VOXEL_ROM'), 'baserom_voxel.gba', here + '/../baserom_voxel.gba',
              here + '/../../baserom_voxel.gba'):
        if p and os.path.exists(p):
            return p
    sys.exit('baserom_voxel.gba not found')


D = open(rom_path(), 'rb').read()


def u16(o):
    return struct.unpack_from('<H', D, o)[0]


def u32(o):
    return struct.unpack_from('<I', D, o)[0]


def ptr(o):
    w = u32(o)
    return w - BASE if BASE <= w < BASE + len(D) else None


# --- decompression: every decoder returns (bytes, end offset) ---------------

def lz77(o):
    size, out, i = u32(o) >> 8, bytearray(), o + 4
    while len(out) < size:
        f = D[i]
        i += 1
        for b in range(8):
            if len(out) >= size:
                break
            if f << b & 0x80:
                n, k = (D[i] >> 4) + 3, ((D[i] & 15) << 8 | D[i + 1]) + 1
                i += 2
                if k > len(out):
                    raise ValueError('lz77')
                for _ in range(n):
                    out.append(out[-k])
            else:
                out.append(D[i])
                i += 1
    return bytes(out[:size]), i


def rle(o):
    size, out, i = u32(o) >> 8, bytearray(), o + 4
    while len(out) < size:
        f = D[i]
        i += 1
        if f & 0x80:
            out += D[i:i + 1] * ((f & 0x7F) + 3)
            i += 1
        else:
            out += D[i:i + (f & 0x7F) + 1]
            i += (f & 0x7F) + 1
    return bytes(out[:size]), i


def huff_static(o):
    """type 5, sub_08012DA8: symbol counts in ranges, then a Huffman tree built
    from them; bits from the low end of 32-bit words; symbol 0x100 ends"""
    cnt, i = [0] * 0x201, o + 4
    a, b = D[i], D[i + 1]
    i += 2
    while True:
        for s in range(a, b + 1):
            cnt[s] = D[i]
            i += 1
        a, b = D[i], D[i + 1]
        i += 2
        if not a:
            break
    i = (i - 1 + 3) & ~3
    cnt[0x100] = 1
    kids, n = {}, 0x101
    while True:
        live = [(cnt[s], s) for s in range(n) if cnt[s]]
        if len(live) < 2:
            break
        live.sort()
        (wa, x), (wb, y) = live[:2]
        kids[n] = (x, y)
        cnt[n], cnt[x], cnt[y] = (wa + wb) & 0xFFFF, 0, 0
        n += 1
    out, root, nb, w = bytearray(), n - 1, 0, 0
    while True:
        s = root
        while s > 0x100:
            if not nb:
                w, nb, i = u32(i), 32, i + 4
            s = kids[s][w & 1]
            w >>= 1
            nb -= 1
        if s == 0x100:
            return bytes(out), i
        out.append(s)


def huff_adaptive(o):
    """type 6, sub_08012A5C: adaptive Huffman code; symbol 0x100 ends, 0x101
    announces a new byte (8 bits, high bit first).  Tables as in the program:
    weight, parent and child (leaf: 0x8000 | symbol) per node, siblings adjacent"""
    W, P, C = [0] * 700, [0] * 700, [0] * 700
    W[0:3], P[0:3], C[0:3] = [2, 1, 1], [-1, 0, 0], [1, 0x8100, 0x8101]
    leaf, n = {0x100: 1, 0x101: 2}, 3
    out, i, w, nb = bytearray(), o + 4, 0, 0
    lim = min(len(D), o + 0x80000)
    while True:
        k = C[0]
        while k < 0x8000:
            if not nb:
                w, nb, i = u32(i), 32, i + 4
                if i > lim:
                    raise ValueError('huff')
            k = C[k + (w & 1)]
            w >>= 1
            nb -= 1
        s = k & 0x7FFF
        if s == 0x100:
            return bytes(out), i
        if s == 0x101:
            s = 0
            for _ in range(8):
                if not nb:
                    w, nb, i = u32(i), 32, i + 4
                s = s << 1 | w & 1
                w >>= 1
                nb -= 1
            # split the lightest node
            m = n - 1
            W[n + 1], P[n + 1], C[n + 1] = 0, m, 0x8000 | s
            W[n], P[n], C[n] = W[m], m, C[m]
            leaf[s] = n + 1
            leaf[C[m] & 0x7FFF] = n
            C[m] = n
            n += 2
        out.append(s)
        if W[0] >= 0x8000:
            # halve the leaves and build the tree again
            r = n - 1
            for q in range(n - 1, -1, -1):
                if C[q] & 0x8000:
                    W[r], P[r], C[r] = (W[q] + 1) >> 1, P[q], C[q]
                    r -= 1
            q = n - 2
            while r >= 0:
                x = W[q] + W[q + 1]
                j = r + 1
                while x < W[j]:
                    j += 1
                j -= 1
                W[r:j], C[r:j] = W[r + 1:j + 1], C[r + 1:j + 1]
                W[j], C[j] = x, q
                q -= 2
                r -= 1
            for q in range(n - 1, -1, -1):
                if C[q] & 0x8000:
                    leaf[C[q] & 0x7FFF] = q
                else:
                    P[C[q]] = P[C[q] + 1] = q
        k = leaf[s]
        while k >= 0:
            W[k] = x = W[k] + 1
            if k and W[k - 1] < x:
                j = k - 1
                while j and W[j - 1] < x:
                    j -= 1
                W[k], W[j], C[k], C[j] = W[j], W[k], C[j], C[k]
                for q in (k, j):
                    c = C[q]
                    if c & 0x8000:
                        leaf[c & 0x7FFF] = q
                    else:
                        P[c] = P[c + 1] = q
                k = j
            k = P[k]


def unpack(o):
    """an asset with header (type nibble << 4 | size << 8), as asset_load does"""
    t, size = D[o] >> 4, u32(o) >> 8
    if t in (0, 4):
        n = (size + 3) & ~3
        return D[o + 4:o + 4 + n], o + 4 + n
    if t not in (1, 3, 5, 6):
        raise ValueError('compression %d at %06x' % (t, o))
    out, e = {1: lz77, 3: rle, 5: huff_static, 6: huff_adaptive}[t](o)
    if len(out) != size:
        raise ValueError('size %d != %d at %06x' % (len(out), size, o))
    return out, e


# --- the banks --------------------------------------------------------------

def bank(t):
    """-> (table offset, [entry], end of the last entry); an entry is an offset
    or (entry, 512-byte slot) for a palette that is part of another one"""
    b = ASSET_BASE + u32(ASSET_TABLE + 4 * t)
    n = u32(b)
    ents = []
    for i in range(n):
        w = u32(b + 4 + 4 * i)
        ents.append((w >> 8 & 0xFFFF, w & 0xFF) if w >> 31 else ASSET_BASE + w)
    end = u32(b + 4 + 4 * n)            # -1 in the two banks whose table follows directly
    return b, ents, b if end == 0xFFFFFFFF else (ASSET_BASE + end + 3) & ~3


def slots(t):
    """[(index, offset, size)] of the entries that hold data"""
    b, ents, end = bank(t)
    r = [(i, e) for i, e in enumerate(ents) if not isinstance(e, tuple)]
    return [(i, e, f - e) for (i, e), (_, f) in zip(r, r[1:] + [(None, end)])]


def raw_palette(i):
    return i < 165                      # sub_08005B80 copies these without a header


def level(k):
    o = LEVELS + 0x24 * k
    f = struct.unpack_from('<IIHHHHHHHHHHHBBbBH', D, o)
    return dict(zip(('id', 'name', 'flags', 'pal', 'sky_colours', 'collision', 'objects', 'waypoints', 'h14', 'height',
                     'colour', 'panorama', 'colour_cycle', 'b1e', 'b1f', 'hud', 'b21', 'h22'), f),
                title=string(f[1] - BASE), n=k + u32(NPAGES))


def string(o):
    return D[o:D.index(b'\0', o)].decode('latin1')


def usage():
    """{(bank, entry): [level or page numbers]}"""
    use = {}

    def add(t, i, n):
        if i not in (0xFFFF, 0xFF, -1):
            use.setdefault((t, i), []).append(n)
    for k in range(u32(NLEVELS)):
        v = level(k)
        for t, f in ((0, 'pal'), (0, 'sky_colours'), (5, 'collision'), (6, 'objects'), (7, 'waypoints'),
                     (9, 'height'), (9, 'colour'), (9, 'panorama'), (9, 'hud')):
            add(t, v[f], v['n'])
    for n in range(u32(NPAGES)):
        r = PAGES + 0x64 * n
        add(0, u16(r + 8), n)
        for x in range(r + 0x14, r + 0x64, 0x14):       # 4 layers, sub_0800CD2C
            if u16(x) != 0xFFFF:
                for t, k in ((2, 0), (4, 2), (3, 4)):
                    add(t, u16(x + k), n)
    return use


# --- voxel maps -------------------------------------------------------------

def map_parts(o):
    """-> index offset, tile stream offset (or None), raw tiles offset, raw size"""
    p = o + 8 + ((u32(o + 4) + 3) & ~3)
    q = p + 4 + ((u32(p) + 3) & ~3)
    return o + 8, (p + 4 if u32(p) else None), q + 4, u32(q)


def load_map(i):
    """bank 9 entry -> numpy array (side x side), as sub_080159A8 builds it"""
    import numpy as np
    o = bank(9)[1][i]
    idx, comp, raw, size = map_parts(o)
    ids = np.frombuffer(unpack(idx)[0], '<u2' if u32(o) == 1 else 'u1')
    tiles = np.frombuffer(D[raw:raw + size], 'u1').reshape(-1, 0x404).copy()
    n = 0
    if comp is not None:
        t = np.frombuffer(unpack(comp)[0], 'u1').reshape(-1, 0x404).copy()
        n, tiles = len(t), np.concatenate((t, tiles))
    for t in tiles:
        if t[0] & 2:                    # stored as differences, sub_0801595C
            t[4:] = np.cumsum(t[4:], dtype='u1')
    side = int(len(ids) ** .5)
    a = tiles[ids][:, 4:].reshape(side, side, 32, 32).transpose(0, 2, 1, 3).reshape(side * 32, side * 32)
    return a, tiles, ids, n


def palette(i):
    """256 RGB colours of bank 0 entry i, sub_08005EA0"""
    import numpy as np
    e = bank(0)[1][i]
    s = 0
    if isinstance(e, tuple):
        e, s = bank(0)[1][e[0]], e[1]
    c = np.frombuffer(unpack(e)[0], '<u2')[256 * s:256 * s + 256]
    return np.stack([(c >> k & 31) * 255 // 31 for k in (0, 5, 10)], 1).astype('u1')


def render(out):
    import numpy as np
    from PIL import Image
    os.makedirs(out, exist_ok=True)
    lv = [level(k) for k in range(u32(NLEVELS))]
    cache = {}

    def get(i):
        if i not in cache:
            cache[i] = load_map(i)[0]
        return cache[i]

    def slug(s):
        return ''.join(c if c.isalnum() else '_' for c in s.strip().lower()).strip('_')

    def save(a, name, pal=None):
        im = Image.fromarray(a, 'P' if pal is not None else 'L')
        if pal is not None:
            im.putpalette(pal.tobytes())
        im.save('%s/%s.png' % (out, name), optimize=False)
    seen = set()
    for v in lv:
        if v['pal'] == 0xFFFF:
            continue                    # Credits: map 9/10 without a palette
        key = (v['colour'], v['pal'])
        first = v['height'] not in seen
        name = '%02d_%s' % (v['n'], slug(v['title']))
        if key not in seen:
            save(get(v['colour']), name + '_colour', palette(v['pal']))
        if first:
            save(get(v['height']), name + '_height')
        seen |= {key, v['height']}
    used = {x for v in lv for x in (v['height'], v['colour'], v['panorama'], v['hud'])}
    for i, o, s in slots(9):
        if i < 7:
            v = [v for v in lv if v['panorama'] == i][0 if i else 1]
            save(np.repeat(panorama(o)[0], 2, 1), 'panorama_%d' % i, palette(v['pal']))
        elif i == 7:
            save(np.frombuffer(D[o:o + s], 'u1').reshape(32, 240), 'boss_hud', palette(lv[33]['pal']))
        elif i not in used:
            save(get(i), 'unused_map_%02d_colour' % i, palette(lv[0]['pal']))
            save(get(i), 'unused_map_%02d_grey' % i)
    print(len(os.listdir(out)), 'files in', out)


def panorama(o):
    """128 columns, two pixels wide: u16 offset[128]; column: u8 empty rows, pad to
    4, then 160 - rows pixels (0x08016AF4).  -> (160 x 128 array, end offset)"""
    import numpy as np
    a, end = np.zeros((160, 128), 'u1') + 1, 0
    for x in range(128):
        p = o + u16(o + 2 * x)
        top, q = D[p], p + 4 & ~3
        a[top:, x] = np.frombuffer(D[q:q + 160 - top], 'u1')
        end = max(end, q + 160 - top)
    return a, end


# --- everything as a list of places -----------------------------------------

class Places:
    def __init__(self):
        self.a = {}

    def add(self, o, size, typ, name):
        if o is None or size <= 0:
            return
        old = self.a.get(o)
        if old and old[0] != size:
            raise ValueError('%06x: %s and %s' % (o, old, (size, typ, name)))
        self.a.setdefault(o, (size, typ, name))


def collect():
    m = Places()
    add = m.add
    add(ASSET_TABLE, 4 * NBANKS, 'table', 'assets/banks')
    use = usage()
    titles = {k + u32(NPAGES): level(k)['title'].strip().replace(' ', '_') for k in range(u32(NLEVELS))}
    for t in range(NBANKS):
        b, ents, end = bank(t)
        add(b, 4 * len(ents) + 8, 'table', 'assets/%s/table' % BANKS[t])
        for i, o, s in slots(t):
            nm = 'assets/%s/%03d' % (BANKS[t], i)
            if not s:
                continue
            if t == 0 and raw_palette(i):
                typ = 'pal'
            elif t == 1:
                typ = {0: 'resource', 1: 'resource_lz', 6: 'resource_huff'}[D[o] >> 4]
            elif t == 9 and i < 8:
                typ = 'panorama' if i < 7 else 'bitmap'
            elif t == 9:
                x, comp, raw, size = map_parts(o)
                who = [n for n in use.get((9, i), [])]
                kind = 'unused' if not who else 'height' if level(who[0] - u32(NPAGES))['height'] == i else 'colour'
                nm += '_' + kind + ('_' + titles[who[-1 if who[0] == 13 and len(who) < 2 else 0]] if who else '')
                add(o, raw - o, 'map_index', nm + '/index')
                add(raw, size, 'map_tiles', nm + '/tiles')
                if raw + size != o + s:
                    raise ValueError('map %d' % i)
                continue
            else:
                typ = {0: 'pal', 10: 'pal', 2: 'blocks', 3: 'grid', 4: 'tiles', 5: 'mesh', 6: 'objects',
                       7: 'points', 8: 'text'}[t]
            add(o, s, typ, nm)
    # records
    add(CLASSES, 28 * u32(NCLASSES), 'table', 'objects/classes')
    add(NCLASSES, 4, 'table', 'objects/class_count')
    add(PAGES, 0x64 * u32(NPAGES), 'table', 'levels/pages')
    add(NPAGES, 4, 'table', 'levels/page_count')
    add(LEVELS, 0x24 * u32(NLEVELS), 'table', 'levels/records')
    add(NLEVELS, 4, 'table', 'levels/count')
    strings = {ptr(PAGES + 0x64 * i + 4) for i in range(u32(NPAGES))}
    strings |= {ptr(LEVELS + 0x24 * i + 4) for i in range(u32(NLEVELS))}
    for a, rows, spans in WIPES:
        add(a, 4 * spans * (rows + 1), 'table', 'wipes/%06x' % a)
    for a in ANIMS:
        add(a, 48, 'table', 'anims/%06x' % a)
        for i in range(6):
            add(ptr(a + 8 * i + 4), u16(a + 8 * i + 2), 'anim', 'anims/%06x_%d' % (a, i))
    for i in range(5):                  # the same kind of table, one entry each; no code names them
        o = [0xDA7804, 0xDA7818, 0xDA782C, 0xDA7840, 0xDA784C][i]
        add(o, 8, 'table', 'anims/%06x_no_reference' % o)
        add(ptr(o + 4), u16(o + 2), 'anim', 'anims/%06x_no_reference_0' % o)
    add(0xDA59F8, 512, 'table', 'math/sine')                    # 0x08013478, index & 0xFF
    add(0xDA5BF8, 9 * 16, 'table', 'text/button_icons')         # 0x0800A818, 9 rows
    add(0xDA5C88, 28 * 16, 'table', 'text/box_sprites')         # 0x0800C334, 28 rows
    add(LETTERS, 4 * 39, 'table', 'text/name_entry_letters')    # 0x0803081E, 39 rows
    strings |= {ptr(LETTERS + 4 * i) for i in range(39)}
    o = CREDITS                                                 # 20-byte steps up to one of type 5
    while u16(o) != 5:
        o += 20
    add(CREDITS, o + 20 - CREDITS, 'table', 'text/credits_script')
    audio(add)
    # fonts
    add(FONTS, 4 * NFONTS, 'table', 'fonts/table')
    for i in range(NFONTS):
        r = ptr(FONTS + 4 * i)
        add(r, 0x18, 'table', 'fonts/%d_record' % i)
        add(ptr(r + 0x14), 4 * 224, 'table', 'fonts/%d_glyphs' % i)
    # 0x30-byte plane parameters, each one named by the code
    a = ptr(FONTS + 4 * NFONTS - 4) + 0x18 + 4 * NFONTS
    pool = {u32(o) - BASE for o in range(0, CODE_END, 4)}
    recs = sorted(p for p in pool if a <= p < len(D))
    for o, e in zip(recs, recs[1:] + [len(D)]):
        add(o, 0x60 if e - o == 0x60 else 0x30, 'table', 'planes/params_%06x' % o)       # 0x60: computer players, 24 x lowest, highest
    # strings named by a table or a literal pool
    for o in sorted(p for p in pool if CODE_END <= p < ASSET_TABLE):
        e = D.index(b'\0', o)
        s = D[o:e]
        if len(s) >= 2 and all(32 <= c < 127 for c in s) and (b'%' in s or len(s) >= 4) and D[o - 1] == 0:
            strings.add(o)
    for o in strings:
        add(o, len(string(o)) + 1, 'string', 'strings/%06x' % o)
    return m.a


ARGS = {0: 3, 1: 1, 2: 2, 3: 3, 5: 2, 6: 2, 7: 2, 8: 1, 10: 2, 11: 0}      # process_tune, same as the release


def audio(add):
    nsong, nsfx = u32(AUDIO_COUNTS), u32(AUDIO_COUNTS + 4)
    add(AUDIO_COUNTS, 12, 'table', 'audio/counts')
    add(SONGS, 4 * nsong, 'table', 'audio/songs/table')
    add(SFX, 4 * nsfx, 'table', 'audio/sfx/table')
    lists, samples = {}, {}
    for k in range(nsong):
        r = ptr(SONGS + 4 * k)
        n, tl = u32(r), ptr(r + 8)
        add(r, 20, 'table', 'audio/songs/%02d_record' % k)
        add(tl, 4 * n, 'table', 'audio/songs/%02d_tracklist' % k)
        for x in range(n):
            i = b = ptr(tl + 4 * x)
            while True:
                c = D[i] & 15
                i += 1 + ARGS[c]
                if c == 11:
                    break
            add(b, i - b, 'track', 'audio/songs/%02d_track_%02d' % (k, x))
        lists[ptr(r + 16)] = ptr(r + 12)
    insts = {ptr(SFX + 4 * i) for i in range(nsfx)}
    keymaps, todo = set(lists.values()), list(lists.items())
    while todo:                         # a drum kit has its own key map and list
        lst, pm = todo.pop()
        insts |= {ptr(lst + 4 * i) for i in range(1 + max(x for x in D[pm:pm + 128] if x != 255))}
        for r in insts:
            pm, sub = ptr(r + 0x1C), ptr(r + 0x20)
            if pm and sub:
                keymaps.add(pm)
                if sub not in lists:
                    lists[sub] = pm
                    todo.append((sub, pm))
    for lst, _ in lists.items():        # several key maps share a list: up to the next list
        e = min([x for x in lists if x > lst] + [SFX])
        add(lst, e - lst, 'table', 'audio/instruments/list_%06x' % lst)
        insts |= {ptr(lst + 4 * i) for i in range((e - lst) // 4)}
    for r in sorted(insts):
        add(r, 0x44, 'table', 'audio/instruments/%06x' % r)
        s, e = ptr(r + 0x10), ptr(r + 0x18)
        if u32(r + 4) != 0xFFFFFFFF and s and e and e > s:
            samples[s] = max(samples.get(s, (0, 0)), (e + 1 - s, u32(r + 8)))
    for pm in keymaps:
        add(pm, 128, 'table', 'audio/keymaps/%06x' % pm)
    for n, s in enumerate(sorted(samples)):
        add(s, samples[s][0], 'sample', 'audio/samples/%03d_%dhz' % (n, samples[s][1]))


def final(a):
    out, end, lost = [], 0, 0
    for o in sorted(a):
        s, t, n = a[o]
        if o < end:
            raise ValueError('overlap at %06x %s' % (o, a[o]))
        out.append((o, s, t, n))
        end = o + s
    return out


def cmd_map(path):
    a = collect()
    for l in open('config/voxel/symbols.txt'):       # tables with a size in their note
        m = re.match(r'0x(\w+)\s+(\w+)\s+# \[(\d+)\]', l)
        if m and int(m[1], 16) - 0x8000000 not in a:
            a[int(m[1], 16) - 0x8000000] = (int(m[3]), 'constants', 'code/' + m[2])
    ents = final(a)
    lines, end, gaps, pad = [], CODE_END, [], 0
    for o, s, t, n in ents + [(len(D), 0, '', '')]:
        if o > end:
            g = D[end:o]
            if o - end <= 256 and not any(g):   # alignment, unused zeros
                lines.append((end, o - end, 'fill', 'fill/%06x' % end))
                pad += o - end
            else:
                gaps.append((end, o - end))
        if t:
            lines.append((o, s, t, n))
        end = o + s
    lines[:0] = [(4, 0xBC, 'header', 'header'), (0x174B0, 0x10000, 'table', 'math/reciprocal'),
                 (0x274B0, 0x402, 'table', 'math/quarter_sine'),
                 (0x1E64, 0x204, 'table', 'math/atan'),                  # u16[257]: atan(n / 256), 0x10000 a full turn
                 (0x220, 8, 'table', 'code/start_literals'), (0x39560, 8, 'table', 'audio/ram_code_header'),
                 (0x13344, 0x10, 'table', 'code/bit_reverse_4'), (0x281FC, 0x24, 'table', 'code/obj_sizes'),
                 (0x39DC4, 0x34, 'table', 'audio/event_jumps'), (0x3B004, 0x200, 'table', 'audio/note_steps'),
                 (0x3B204, 0x64, 'table', 'audio/envelope_rates'), (0x3B268, 0x404, 'table', 'audio/vibrato_sine'),
                 (0x3B66C, 0xB1A, 'table', 'audio/messages')] + [
                 x for b, n in ((0x15ED4, 'boss'), (0x16A14, 'track')) for x in (
                     (b, 0x30, 'table', 'renderer/%s_patches' % n),      # frame buffer addresses and instructions written into the code
                     (b + 0x4C, 0x78, 'workspace', 'renderer/%s_column_tops' % n),      # top line of each of the 120 columns
                     (b + 0x22C, 0xF0, 'workspace', 'renderer/%s_tops_before' % n),     # the same for the last frame in each of the two buffers
                     (b + 0x98C, 0xF2, 'table', 'renderer/%s_ray_cosines' % n),
                     (b + 0xA8C, 4, 'table', 'renderer/%s_size' % n))] + [    # 0xB30, for the copy to the heap
                 (0x27E58, 24, 'table', 'code/read_test_bytes')]          # what the two reading loops before it read   # inside the code
    lines.sort()
    with open(path, 'w') as f:
        f.write('# Data map: <rom offset> <size> <type> <name>   (generated by tools/find_voxel.py)\n')
        f.writelines('0x%06X 0x%06X %-11s %s\n' % x for x in lines)
    by = {}
    for o, s, t, n in lines:
        by.setdefault(t, [0, 0])
        by[t][0] += 1
        by[t][1] += s
    total = len(D) - CODE_END
    known = sum(v[1] for k, v in by.items() if k != 'fill')
    for k, (n, s) in sorted(by.items(), key=lambda x: -x[1][1]):
        print('%-12s %5d %9d' % (k, n, s))
    left = sum(s for _, s in gaps)
    print('data area %d, identified %d (%.3f%%), fill %d, not identified %d in %d gaps' % (
        total, known, 100 * known / total, pad, left, len(gaps)))
    for o, s in sorted(gaps, key=lambda x: -x[1])[:60]:
        print('  gap %06X %6d' % (o, s))


def cmd_check():
    bad = n = 0
    kinds = {}
    for t in range(NBANKS):
        for i, o, s in slots(t):
            if t == 8 or t == 9 and i < 8 or t == 0 and raw_palette(i) or not s:
                continue
            jobs = [(o, o + s)]
            if t == 9:
                x, comp, raw, size = map_parts(o)
                jobs = [(x, comp - 4 if comp else raw - 8)] + ([(comp, raw - 4)] if comp else [])
            for a, e in jobs:
                n += 1
                k = D[a] >> 4
                kinds[k] = kinds.get(k, 0) + 1
                try:
                    out, z = unpack(a)
                    if not 0 <= e - z < 4 or any(D[z:e]):
                        raise ValueError('ends at %06x, room to %06x' % (z, e))
                except (ValueError, IndexError) as x:
                    bad += 1
                    print('bank %d entry %d type %d: %s' % (t, i, k, x))
    for i, o, s in slots(9)[:7]:
        print('panorama %d: ends at %06x, room to %06x' % (i, panorama(o)[1], o + s))
    print(n, 'streams,', bad, 'bad; by compression type', dict(sorted(kinds.items())))


def cmd_usage():
    use = usage()
    for t in (0, 2, 3, 4, 5, 6, 7, 9):
        ents = bank(t)[1]
        print('bank %d %s: %d entries; not named by any level or page record: %s' % (
            t, BANKS[t], len(ents), [i for i in range(len(ents)) if (t, i) not in use and not (t == 0 and i < 165)]))
    for k in range(u32(NLEVELS)):
        v = level(k)
        print(v['n'], v['title'], {f: v[f] for f in v if f not in ('id', 'name', 'n', 'title')})


if __name__ == '__main__':
    a = sys.argv[1:]
    if a[:1] == ['map'] and len(a) == 2:
        cmd_map(a[1])
    elif a[:1] == ['render'] and len(a) == 2:
        render(a[1])
    elif a == ['check']:
        cmd_check()
    elif a == ['usage']:
        cmd_usage()
    else:
        sys.exit(__doc__)
