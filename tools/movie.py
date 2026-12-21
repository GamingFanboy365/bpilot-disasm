#!/usr/bin/env python3
"""
The intro movies (fe_movie_process, fe_movie_decode): the Nintendo logo with
Diddy's plane (40 frames, at 0x6F0CB0) and the turning Rareware logo
(59 frames, at 0x65A120).  Decoded to a 240x160 8bpp bitmap (BG mode 4).

  u16 frames
  u16 palette[256]       (pal_load)
  then per frame a stream of u16 codes, written to VRAM 0x06000000 from its
  start; the screen keeps what the previous frame left:
    bit 15 set   fill: (c >> 8 & 0x7F) + 1 halfwords of the byte c & 0xFF
    bit 14 set   copy: (c & 0x3FFF) + 1 halfwords follow in the stream
    else         skip: (c & 0x3FFF) + 1 halfwords stay as they are
    0            end of the frame

Asset form: a PNG with the frames one below the other (assets/movies/
<name>.png, the movie's palette) and a .json with the palette and, per
frame, the run layout of the original stream ("s<n> c<n> f<n>"), so an
unchanged movie re-encodes to the same bytes.  A frame whose pixels no
longer fit its layout is encoded afresh (skip unchanged halfwords, fill runs
of 2 or more equal byte pairs, copy the rest).

  movie.py check <rom>          decode and re-encode both movies
"""
import struct, sys

W, H = 240, 160
FRAME = W * H
MOVIES = ((0x6F0CB0, 'intro_nintendo'), (0x65A120, 'intro_rareware'))


def parse(data):
    """data starts at the frame count -> (palette, frames, layouts, size)."""
    nf = struct.unpack_from('<H', data, 0)[0]
    pal = list(struct.unpack_from('<256H', data, 2))
    s = 0x202
    vram = bytearray(FRAME)
    frames, layouts = [], []
    for _ in range(nf):
        d, runs = 0, []
        while True:
            c = struct.unpack_from('<H', data, s)[0]
            s += 2
            if c == 0:
                break
            if c & 0x8000:
                n = (c >> 8 & 0x7F) + 1
                vram[d:d + 2 * n] = bytes([c & 0xFF]) * (2 * n)
                runs.append('f%d' % n)
            elif c & 0x4000:
                n = (c & 0x3FFF) + 1
                vram[d:d + 2 * n] = data[s:s + 2 * n]
                s += 2 * n
                runs.append('c%d' % n)
            else:
                n = (c & 0x3FFF) + 1
                runs.append('s%d' % n)
            d += 2 * n
        if d > FRAME:
            raise ValueError('frame writes past the screen')
        frames.append(bytes(vram))
        layouts.append(' '.join(runs))
    return pal, frames, layouts, s


def _encode_layout(prev, cur, layout):
    out, d = bytearray(), 0
    for tok in layout.split():
        k, n = tok[0], int(tok[1:])
        a, b = cur[d:d + 2 * n], prev[d:d + 2 * n]
        if len(a) != 2 * n:
            return None
        if k == 's':
            if a != b:
                return None
            out += struct.pack('<H', n - 1)
        elif k == 'f':
            if a != bytes([a[0]]) * (2 * n):
                return None
            out += struct.pack('<H', 0x8000 | (n - 1) << 8 | a[0])
        else:
            out += struct.pack('<H', 0x4000 | (n - 1)) + a
        d += 2 * n
    if cur[d:] != prev[d:]:
        return None
    return out


def _encode_fresh(prev, cur):
    out, d = bytearray(), 0
    hw = lambda b, i: b[i:i + 2]  # noqa: E731
    while d < FRAME:
        n = 0
        while d + 2 * n < FRAME and n < 0x4000 and hw(cur, d + 2 * n) == hw(prev, d + 2 * n):
            n += 1
        if n >= 2 or (n and d + 2 * n >= FRAME):
            if d + 2 * n < FRAME:            # trailing unchanged pixels need no code
                out += struct.pack('<H', n - 1)
            d += 2 * n
            continue
        # (a skip of 1 would be the code 0, the end of the frame: copy it instead)
        v = cur[d]
        n = 0
        while d + 2 * n < FRAME and n < 128 and cur[d + 2 * n] == v and cur[d + 2 * n + 1] == v:
            n += 1
        if n >= 2:
            out += struct.pack('<H', 0x8000 | (n - 1) << 8 | v)
            d += 2 * n
            continue
        n = 1
        while d + 2 * n < FRAME and n < 0x4000:
            e = d + 2 * n
            if cur[e:e + 4] == prev[e:e + 4] and e + 4 <= FRAME:
                break                        # 2 unchanged halfwords: skip them
            if e + 4 <= FRAME and cur[e:e + 4] == bytes([cur[e]]) * 4:
                break                        # 2 equal byte pairs: fill them
            n += 1
        out += struct.pack('<H', 0x4000 | (n - 1)) + cur[d:d + 2 * n]
        d += 2 * n
    return out


def build(pal, frames, layouts):
    out = bytearray(struct.pack('<H', len(frames)) + struct.pack('<256H', *pal))
    prev = bytes(FRAME)
    for i, cur in enumerate(frames):
        enc = _encode_layout(prev, cur, layouts[i]) if i < len(layouts) else None
        if enc is None:
            enc = _encode_fresh(prev, cur)
        out += enc + b'\0\0'
        prev = cur
    return bytes(out)


def main():
    if sys.argv[1] == 'check':
        rom = open(sys.argv[2], 'rb').read()
        for off, name in MOVIES:
            pal, frames, layouts, size = parse(rom[off:])
            ok = build(pal, frames, layouts) == rom[off:off + size]
            fresh = build(pal, frames, [])
            back = parse(fresh)[1]
            print('%-15s 0x%06X  %2d frames  %6d bytes  exact: %s  fresh encoder: %d bytes, decodes back: %s'
                  % (name, off, len(frames), size, ok, len(fresh), back == frames))


if __name__ == '__main__':
    main()
