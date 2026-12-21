#!/usr/bin/env python3
"""
Decode the front end's text (USA, Europe and September 2004 builds).

A language block has a GBA BIOS style header: type 0x00 is stored, 0x10 is
LZ77.  English is stored, the others are LZ77.  A block is a list of records:
u32 flag (0x100 = speech shown in pages, {PAGE} separates them; marked * in the
output), then a NUL-terminated string padded to 4 bytes.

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


def records(t):
    """Yield (offset, flag, text) of the records in a decoded block."""
    o = 0
    while o + 5 <= len(t):
        flag = struct.unpack_from('<I', t, o)[0]
        e = t.find(b'\0', o + 4)
        if flag not in (0, 0x100) or e < 0:
            return
        yield o, flag, t[o + 4:e]
        o = (e + 4) & ~3


def blocks(d):
    """Yield (data offset, end, [(offset, flag, text)]) per language."""
    first = d.find(b'SELECT A SLOT\0')
    if first < 0:
        return
    hdr = first - 8
    text, end = lz77(d, hdr)
    recs = list(records(text))
    yield hdr, end, recs
    n, o = len(recs), end
    # the other languages: LZ77 blocks of about the same number of records
    while True:
        o = d.find(b'\xcd\xcd\x10', o)
        if o < 0:
            return
        o += 2
        size = struct.unpack_from('<I', d, o)[0] >> 8
        if not 0x3000 < size < 0x10000:
            continue
        try:
            text, end = lz77(d, o)
        except (ValueError, IndexError):
            continue
        r = list(records(text))
        if n * .9 <= len(r) <= n * 1.1:
            yield o, end, r


def show(s):
    out = ''
    for c in s:
        out += '\\n' if c == 10 else '{PAGE}' if c == 12 else chr(c) if 32 <= c < 127 or c >= 0xa0 else '{%02X}' % c
    return out


def main():
    v = sys.argv[1]
    d = open('%s/baserom_%s.gba' % (TOP, v), 'rb').read()
    out = sys.argv[2] if len(sys.argv) > 2 else '%s/assets/%s/text' % (TOP, v)
    os.makedirs(out, exist_ok=True)
    for lang, (hdr, end, recs) in zip(LANGS, blocks(d)):
        print('%s: %d strings, block 0x%X-0x%X (%s)' % (lang, len(recs), hdr, end, 'LZ77' if d[hdr] else 'stored'))
        with open('%s/%s.txt' % (out, lang), 'w', encoding='utf-8') as f:
            for i, (o, flag, t) in enumerate(recs):
                f.write('%03d%s %s\n' % (i, '*' if flag else ':', show(t)))


if __name__ == '__main__':
    main()
