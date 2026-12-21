#!/usr/bin/env python3
"""
List and draw the sprite table (gSpriteTable), and compare it between builds.

Usage: sprites.py list  <version> [other ...]   one line per entry: address of the graphics,
                                                size, frames, and the entries of the other
                                                versions whose graphics are byte-identical
       sprites.py sheet <version> <out.png> [first last]   contact sheet, first frames
       sprites.py frames <version> <id> <out.png>          every frame of one entry

Frames are drawn as Rare's encoder splits them (64/32/16/8-pixel squares side
by side), so a sprite made of several pieces can look taken apart.
"""
import sys, os, hashlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.environ.get("BP_ROMS", os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), "tools"))
import rare_sprite as rs                               # noqa: E402
from bptables import load as _load, BASE            # noqa: E402


def container(rom, i):
    """-> (meta, frames, size) of entry i, or None if it is not a container"""
    g = rom.sprite(i)[0]
    if not rom.isptr(g):
        return None
    try:
        return rs.parse(rom.d[g - BASE:g - BASE + 0x200000])
    except Exception:                                   # not a container
        return None


def digest(rom, i, size):
    g = rom.sprite(i)[0] - BASE
    return hashlib.sha1(rom.d[g:g + size]).hexdigest()


def listing(version, others):
    index = {}
    for o in others:
        r = _load(o)
        for i in range(r.t['nsprites']):
            c = container(r, i)
            if c and c[1]:
                index.setdefault(digest(r, i, c[2]), []).append('%s:%d' % (o, i))
                for f in c[1]:
                    if len(set(f)) > 2 and len(f) >= 128:
                        index.setdefault(f, set()).add('%s:%d' % (o, i))
    r = _load(version)
    for i in range(r.t['nsprites']):
        g, p, an, ty = r.sprite(i)
        c = container(r, i)
        if not c:
            print('%3d %08X pal %08X anim %08X type %d  -' % (i, g, p, an, ty))
            continue
        meta, fr, size = c
        same = index.get(digest(r, i, size), [])
        part = sum(1 for f in fr if f in index)
        src = sorted({x for f in fr if f in index for x in index[f]})
        print('%3d %08X pal %08X anim %08X type %d size %6X frames %3d tiles %-9s same: %s%s' % (
            i, g, p, an, ty, size, len(fr), ','.join(str(x) for x in sorted({len(f) // 32 for f in fr})[:4]),
            ' '.join(same) or '-', '' if same or not part else '  (%d/%d frames in %s)' % (part, len(fr), ' '.join(src))))


def image(rom, pal, data):
    from PIL import Image
    n = len(data) // 32
    w, h, px = rs.to_pixels([n], [data])
    cols = [(0x50, 0x50, 0x70)] + [tuple(((c >> s) & 31) * 8 for s in (0, 5, 10)) for c in
                                  ([rom.u16(pal + 2 * k) for k in range(1, 16)] if rom.isptr(pal) else [k * 0x842 for k in range(1, 16)])]
    im = Image.new('RGB', (w, h))
    im.putdata([cols[v] for v in px])
    return im


def sheet(tiles, out, cols, cell):
    from PIL import Image, ImageDraw
    rows = (len(tiles) + cols - 1) // cols
    im = Image.new('RGB', (cols * cell, rows * (cell + 10)))
    d = ImageDraw.Draw(im)
    for k, (label, t) in enumerate(tiles):
        x, y = k % cols * cell, k // cols * (cell + 10)
        d.text((x, y), label, fill='yellow')
        if t:
            if t.width > cell - 2 or t.height > cell:
                s = min((cell - 2) / t.width, cell / t.height)
                t = t.resize((max(1, int(t.width * s)), max(1, int(t.height * s))))
            im.paste(t, (x, y + 10))
    im.save(out)


def main():
    a = sys.argv[1:]
    if a and a[0] == 'list':
        listing(a[1], a[2:])
    elif a and a[0] == 'sheet':
        r = _load(a[1])
        lo, hi = (int(a[3]), int(a[4])) if len(a) > 4 else (0, r.t['nsprites'] - 1)
        t = []
        for i in range(lo, hi + 1):
            c = container(r, i)
            if not c or not c[1]:
                t.append(('%d -' % i, None))
                continue
            fr = c[1]
            for k in sorted({0, len(fr) // 2}):
                t.append(('%d.%d' % (i, k), image(r, r.sprite(i)[1], fr[k]) if fr[k] else None))
        sheet(t, a[2], 16, 72)
    elif a and a[0] == 'frames':
        r = _load(a[1])
        fr = container(r, int(a[2]))[1]
        sheet([(str(k), image(r, r.sprite(int(a[2]))[1], f) if f else None) for k, f in enumerate(fr)], a[3], 16, 72)
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main()
