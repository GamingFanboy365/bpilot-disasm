#!/usr/bin/env python3
"""
Decode the front end's text (USA, Europe and September 2004 builds).

Each language is a table of u16 string offsets (in 4-byte units), the packed
size, and a block with a GBA BIOS style header: type 0x00 is stored, 0x10 is
LZ77.  English is stored, the other four languages are LZ77.

Usage: text.py <version> [outdir]    default outdir: assets/<version>/text
"""
import sys, os, struct

TOP = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LANGS = ('english', 'french', 'german', 'spanish', 'italian')


def lz77(d, o):
    """-> (bytes, end offset)"""
    size = struct.unpack_from('<I', d, o)[0] >> 8
    typ = d[o]
    o += 4
    if typ == 0:
        return d[o:o + size], o + size
    if typ != 0x10:
        raise ValueError('type %02x' % typ)
    out = bytearray()
    while len(out) < size:
        flags = d[o]
        o += 1
        for bit in range(8):
            if len(out) >= size:
                break
            if flags & (0x80 >> bit):
                a, b = d[o], d[o + 1]
                o += 2
                dist = ((a & 15) << 8 | b) + 1
                if dist > len(out):
                    raise ValueError('bad distance')
                for _ in range((a >> 4) + 3):
                    out.append(out[-dist])
            else:
                out.append(d[o])
                o += 1
    return bytes(out[:size]), o


def blocks(d):
    """Yield (table offset, count, data offset, end, strings) per language."""
    first = d.find(b'SELECT A SLOT\0')
    if first < 0:
        return
    hdr = first - 8
    tab = hdr - 4
    while struct.unpack_from('<H', d, tab - 2)[0] <= struct.unpack_from('<H', d, tab)[0] or tab == hdr - 4:
        tab -= 2
        if struct.unpack_from('<H', d, tab)[0] == 0:
            break
    n = (hdr - 4 - tab) // 2
    for _ in LANGS:
        size = struct.unpack_from('<I', d, hdr)[0] >> 8
        text, end = lz77(d, hdr)
        offs = struct.unpack_from('<%dH' % n, d, tab)
        strs = []
        for x in offs:
            x *= 4
            if x >= size:
                strs.append(None)
                continue
            strs.append(text[x:text.index(b'\0', x)] if 0 in text[x:] else text[x:])
        yield tab, n, hdr, end, strs
        tab = (end + 3) & ~3
        hdr = tab + 2 * n + 4
        hdr = (hdr + 3) & ~3
        if d[hdr] not in (0, 0x10):
            print('no block at 0x%X' % hdr, file=sys.stderr)
            return


def show(s):
    if s is None:
        return '(outside the block)'
    return ''.join('\\n' if c == 10 else chr(c) if 32 <= c < 127 or c >= 0xa0 else '{%02X}' % c for c in s)


def main():
    v = sys.argv[1]
    d = open('%s/baserom_%s.gba' % (TOP, v), 'rb').read()
    out = sys.argv[2] if len(sys.argv) > 2 else '%s/assets/%s/text' % (TOP, v)
    os.makedirs(out, exist_ok=True)
    for lang, (tab, n, hdr, end, strs) in zip(LANGS, blocks(d)):
        print('%s: table 0x%X (%d strings), block 0x%X-0x%X (type 0x%02X)' % (lang, tab, n, hdr, end, d[hdr]))
        with open('%s/%s.txt' % (out, lang), 'w', encoding='utf-8') as f:
            for i, s in enumerate(strs):
                f.write('%03d: %s\n' % (i, show(s)))


if __name__ == '__main__':
    main()
