#!/usr/bin/env python3
"""
The music: Rare's sequence format, conversion to text and back, to standard MIDI files and
a SoundFont with the game's instruments.

A song record (gSongTable points to them) is

  u32 tracks          number of tracks (up to 16, "more than 16 tracks in song")
  u32 division        ticks per quarter note
  ptr track list      the tracks' start addresses
  ptr program map     128 bytes, program -> number of an instrument, 0xFF none
  ptr instruments     list of instrument records (0x44 bytes)

A track is a stream of commands.  The low four bits are the command, the high ones its channel
(Diddy Kong Pilot has the channel in a byte of its own instead):

  0 t0 t1 t2          tempo, microseconds per quarter note
  1 d / 2 d d / 3 d d d   wait d ticks
  5 note vel          note on
  6 note vel          note off
  7 ctrl val          controller: 1 modulation, 7 volume, 102/103 (loop markers, by their use)
  8 prog              program change (the game's instrument numbers, not GM)
  A lsb msb           pitch bend, 14 bits, 0x2000 = centre
  B                   end of the track

  music.py <usa|eur|proto|voxel> outdir      write song_NN.mid and music.sf2
"""
import struct, sys, os

ROM_BASE = 0x08000000
ARGS = {0: 3, 1: 1, 2: 2, 3: 3, 5: 2, 6: 2, 7: 2, 8: 1, 10: 2, 11: 0}


def u32(d, o):
    return struct.unpack_from('<I', d, o)[0]


def commands(d, i):
    """yields (command, channel, arguments) up to the end of the track"""
    while True:
        c = d[i] & 15
        if c not in ARGS:
            raise ValueError('unknown command %02X at 0x%06X' % (d[i], i))
        yield c, d[i] >> 4, d[i + 1:i + 1 + ARGS[c]]
        i += 1 + ARGS[c]
        if c == 11:
            return


def song(rom, p):
    """record at offset p -> division, [track events]; an event is (tick, command, channel, arguments)"""
    ntracks, division, tlist = struct.unpack_from('<3I', rom, p)
    tracks = []
    for t in range(ntracks):
        tick, ev = 0, []
        for c, ch, a in commands(rom, u32(rom, tlist - ROM_BASE + 4 * t) - ROM_BASE):
            if c in (1, 2, 3):
                tick += int.from_bytes(a, 'little')
            else:
                ev.append((tick, c, ch, a))
        tracks.append(ev)
    return division, tracks


def vlq(n):
    b = [n & 0x7F]
    n >>= 7
    while n:
        b.append(0x80 | (n & 0x7F))
        n >>= 7
    return bytes(reversed(b))


def to_midi(division, tracks):
    chunks = []
    for ev in tracks:
        data, last = bytearray(), 0
        for tick, c, ch, a in ev:
            data += vlq(tick - last)
            last = tick
            if c == 11:
                data += b'\xFF\x2F\x00'
            elif c == 0:
                data += b'\xFF\x51\x03' + bytes(reversed(a))      # tempo is big-endian in MIDI
            else:
                kind = {5: 0x90, 6: 0x80, 7: 0xB0, 8: 0xC0, 10: 0xE0}[c]
                data += bytes([kind | ch]) + bytes(x & 0x7F for x in a)
        chunks.append(b'MTrk' + struct.pack('>I', len(data)) + bytes(data))
    return b'MThd' + struct.pack('>IHHH', 6, 1, len(tracks), division) + b''.join(chunks)


# --- tracks as text, one command per line ---
#   tempo <us per quarter>    wait <ticks>         end
#   on <ch> <note> <vel>      off <ch> <note> <vel>
#   ctrl <ch> <ctrl> <value>  prog <ch> <program>  bend <ch> <low 7 bits> <high 7 bits>
# A wait is written in as few bytes as it needs (as in every original track).
TEXT_CMDS = {5: 'on', 6: 'off', 7: 'ctrl', 8: 'prog', 10: 'bend'}


def track_to_text(data, title, division):
    out = ['# %s: tempo <us per quarter note>, wait <ticks> (%d a quarter note), on/off <channel> <note> <velocity>,' % (title, division),
           '# ctrl <channel> <controller> <value>, prog <channel> <program>, bend <channel> <low 7 bits> <high 7 bits>, end']
    for c, ch, a in commands(data, 0):
        if c in (0, 1, 2, 3):
            out.append('%s %d' % ('wait' if c else 'tempo', int.from_bytes(a, 'little')))
        elif c == 11:
            out.append('end')
        else:
            out.append(' '.join([TEXT_CMDS[c], str(ch)] + [str(x) for x in a]))
    return '\n'.join(out) + '\n'


def track_from_text(text, path='track'):
    names = {v: k for k, v in TEXT_CMDS.items()}
    out = bytearray()
    for ln, line in enumerate(text.split('\n'), 1):
        line = line.split('#')[0].split()
        if not line:
            continue
        try:
            op, v = line[0], [int(x) for x in line[1:]]
            if op == 'wait':
                k = 1 if v[0] < 1 << 8 else 2 if v[0] < 1 << 16 else 3
                out += bytes([k]) + v[0].to_bytes(k, 'little')
            elif op == 'tempo':
                out += b'\x00' + v[0].to_bytes(3, 'little')
            elif op == 'end':
                out.append(11)
            elif op in names:
                c = names[op]
                if len(v) != ARGS[c] + 1 or not 0 <= v[0] < 16:
                    raise ValueError('%s takes a channel (0-15) and %d values' % (op, ARGS[c]))
                out += bytes([v[0] << 4 | c] + v[1:])
            else:
                raise ValueError('unknown command %r' % op)
        except (ValueError, IndexError, OverflowError) as e:
            raise ValueError('line %d: %s' % (ln, e))
    if out[-1:] != b'\x0b':
        raise ValueError('a track must finish with "end"')
    return bytes(out)


def soundfont(rom, songs):
    """-> SF2 file for the songs (offsets of their records); each program map with its list of
    instruments is a bank.  Without the engine's envelopes, vibrato and volume curves.

    Instrument record: type 0x20 one sample: mode, rate, base note, start, length, last byte; the
    modes 2 and 4 jump back by `length` bytes at the end, 1 and 3 play once.  Type 0x23 (keys) and
    0x22 (drums): +0x1C 128 bytes note -> index into the list at +0x20; a drum plays at its own pitch."""
    samples, sdata, shdr = {}, bytearray(), []

    def rec(p):
        return struct.unpack_from('<17I', rom, p - ROM_BASE)

    def sample(r):
        mode, rate, base, start, length, end = r[1:7]
        looped = mode in (2, 4) and 0 < length <= end - start
        key = (start, end, rate, length if looped else 0)
        if key not in samples:
            s0 = len(sdata) // 2
            sdata.extend(b''.join(struct.pack('<h', (b - 256 if b > 127 else b) << 8) for b in rom[start - ROM_BASE:end - ROM_BASE + 1]))
            s1 = len(sdata) // 2
            sdata.extend(bytes(46 * 2))                                      # SF2 wants 46 zeros after each
            last = s0 + end - start
            samples[key] = len(shdr)
            shdr.append(('s%06X' % (start - ROM_BASE), s0, s1, last - length if looped else s0, last if looped else s1, rate))
        return samples[key], base, looped

    def zones(r):
        if r[0] == 0x20:
            return [(0, 127) + sample(r)]
        out, note = [], 0
        if r[0] in (0x22, 0x23):
            keys = rom[r[7] - ROM_BASE:r[7] - ROM_BASE + 128]
            while note < 128:
                k = keys[note]
                hi = note
                while r[0] == 0x23 and hi < 127 and keys[hi + 1] == k:
                    hi += 1
                if k != 0xFF:
                    sub = rec(u32(rom, r[8] - ROM_BASE + 4 * k))
                    if sub[0] == 0x20:
                        i, base, looped = sample(sub)
                        out.append((note, hi, i, note if r[0] == 0x22 else base, looped))
                note = hi + 1
        return out

    banks = []
    for p in songs:
        x = struct.unpack_from('<II', rom, p + 12)
        if x not in banks:
            banks.append(x)
    insts, number, presets = [], {}, []
    for bank, (pm, lst) in enumerate(banks):
        for prog in range(128):
            k = rom[pm - ROM_BASE + prog]
            if k == 0xFF:
                continue
            p = u32(rom, lst - ROM_BASE + 4 * k)
            if p not in number:
                number[p] = len(insts)
                insts.append(('inst%06X' % (p - ROM_BASE), zones(rec(p))))
            presets.append(('bank%d prog%d' % (bank, prog), prog, bank, number[p]))

    def name20(s):
        return s.encode()[:19].ljust(20, b'\0')
    ibag, igen, rows = [], [], []
    for name, zs in insts:
        rows.append((name, len(ibag)))
        for lo, hi, i, root, looped in zs:
            ibag.append(len(igen))
            igen += [(43, lo | hi << 8), (38, (-3986) & 0xFFFF), (58, root), (54, int(looped)), (53, i)]   # keys, release 0.1 s, root, loop, sample
    rows.append(('EOI', len(ibag)))
    ibag.append(len(igen))
    igen.append((0, 0))

    def chunk(tag, data):
        return tag + struct.pack('<I', len(data)) + data + bytes(len(data) % 2)

    def lst(tag, data):
        return chunk(b'LIST', tag + data)
    n = len(presets)
    pdta = b''.join([
        chunk(b'phdr', b''.join(name20(a) + struct.pack('<HHHIII', p, b, k, 0, 0, 0) for k, (a, p, b, _) in enumerate(presets)) +
              name20('EOP') + struct.pack('<HHHIII', 0, 0, n, 0, 0, 0)),
        chunk(b'pbag', b''.join(struct.pack('<HH', k, 0) for k in range(n + 1))),
        chunk(b'pmod', bytes(10)),
        chunk(b'pgen', b''.join(struct.pack('<HH', 41, x[3]) for x in presets) + bytes(4)),
        chunk(b'inst', b''.join(name20(a) + struct.pack('<H', z) for a, z in rows)),
        chunk(b'ibag', b''.join(struct.pack('<HH', g, 0) for g in ibag)),
        chunk(b'imod', bytes(10)),
        chunk(b'igen', b''.join(struct.pack('<HH', *g) for g in igen)),
        chunk(b'shdr', b''.join(name20(a) + struct.pack('<IIIIIBbHH', *x, 60, 0, 0, 1) for a, *x in shdr) + name20('EOS') + bytes(26))])
    body = (b'sfbk' + lst(b'INFO', chunk(b'ifil', struct.pack('<HH', 2, 1)) + chunk(b'isng', b'EMU8000\0') + chunk(b'INAM', b'Banjo-Pilot\0')) +
            lst(b'sdta', chunk(b'smpl', bytes(sdata))) + lst(b'pdta', pdta))
    return b'RIFF' + struct.pack('<I', len(body)) + body


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    import assets
    b = assets.Build(sys.argv[1])
    os.makedirs(sys.argv[2], exist_ok=True)
    for k, p in enumerate(b.songs()):
        with open('%s/song_%02d.mid' % (sys.argv[2], k), 'wb') as f:
            f.write(to_midi(*song(b.d, p)))
    with open(sys.argv[2] + '/music.sf2', 'wb') as f:
        f.write(soundfont(b.d, b.songs()))
    print('wrote %d songs to %s' % (len(b.songs()), sys.argv[2]))


if __name__ == '__main__':
    main()
