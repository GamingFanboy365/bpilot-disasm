#!/usr/bin/env python3
"""
Measure how far the disassembly is, per build, and write PROGRESS.md and the
table between the progress markers in README.md.

  Rebuilt      bytes of the ROM the build reproduces (0 unless its SHA-1 matches)
  Code         bytes of the code areas decoded as instructions or literal pools
  Functions    functions with a real name (class<N> placeholders don't count)
  Data         bytes of the other areas whose type is known (config/<v>/data_map.txt)
  Understood   (bytes in named functions + identified data) / everything but padding

  Written in C bytes of the code areas that src/ reproduces

Needs the ROMs and the output of `make all` and `make c`.
"""
import sys, os, json, re, hashlib, bisect
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from analyze import parse_cfg, ROM   # noqa: E402

TOP = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUILDS = (('usa', 'USA'), ('eur', 'Europe'), ('proto', 'Prototype, Sep 29, 2004'), ('voxel', 'Voxel prototype'))


def measure(v):
    rel = lambda *p: os.path.join(TOP, *p)   # noqa: E731
    data = open(rel('baserom_%s.gba' % v), 'rb').read()
    cfg = parse_cfg(rel('config', v, 'rom.cfg'))
    rom = ROM(data, cfg)
    db = json.load(open(rel('build', v, 'db.json')))
    want = open(rel('config', v, 'rom.sha1')).read().split()[0]
    built = rel('bpilot_%s.gba' % v)
    ok = os.path.exists(built) and hashlib.sha1(open(built, 'rb').read()).hexdigest() == want
    # code areas: up to code_end, and the overlays
    code = bytearray(len(data))
    areas = [(0, cfg['code_end'])] + [(lo, hi) for _, lo, hi, _ in cfg['overlays']]
    for lo, hi in areas:
        code[lo:hi] = b'\1' * (hi - lo)
    for line in open(rel('config', v, 'data_map.txt')):      # identified data between the functions
        if line[0] == '0':
            o, s = (int(x, 16) for x in line.split()[:2])
            if any(lo <= o and o + s <= hi for lo, hi in cfg['data']):
                code[o:o + s] = bytes(s)
    seen = bytearray(len(data))
    for k, x in db['insns'].items():
        seen[int(k):int(k) + x[0]] = b'\1' * x[0]
    for k in db['pools']:
        seen[int(k):int(k) + 4] = b'\1' * 4
    for k, x in db['jtables'].items():
        seen[int(k):int(k) + 4 * x['count']] = b'\1' * (4 * x['count'])
    # zeros and nops that align what follows (at most 32 bytes) are padding, as between data
    i = pad = 0
    while i < 0x60000:
        if code[i] and not seen[i]:
            j = i
            while j < 0x60000 and code[j] and not seen[j]:
                j += 1
            left = data[i:j].replace(b'\x00\x00\xa0\xe1', b'').replace(b'\xc0\x46', b'').replace(b'\0', b'')
            if j - i <= 32 and not left:
                code[i:j] = bytes(j - i)
                pad += j - i
            i = j
        i += 1
    ncode = code.count(1)
    dec = sum(a & b for a, b in zip(code[:0x60000], seen[:0x60000]))
    # named functions
    names = {}
    for line in open(rel('config', v, 'symbols.txt')):
        p = line.split('#')[0].split()
        if len(p) >= 2:
            if ':' in p[0]:
                n, a = p[0].split(':')
                seg = [s for s in rom.segs if s.name == n][0]
                a = int(a, 16)
            else:
                a = int(p[0], 16)
                seg = rom.seg_of_vma(a & ~1)
            names[seg.to_rom(a & ~1)] = p[1]
    fs = sorted(int(k) for k in db['funcs'])
    named = named_bytes = 0
    for i, f in enumerate(fs):
        end = min(fs[i + 1] if i + 1 < len(fs) else 1 << 30, rom.seg_of_rom(f).rom_end)
        if f < cfg['code_end'] < end:
            end = cfg['code_end']
        if f in names and not re.search(r'class\d+$|^sub_|^unk', names[f]):
            named += 1
            named_bytes += sum(seen[f:end])
    # functions written in C that compile to the same bytes (make c)
    inc = json.load(open(rel('build', v, 'c', 'index.json')))
    # only bytes that count as code: src/ also gives switch tables that lie with the data, and alignment
    cbytes = 0
    for k, x in inc.items():
        cbytes += code.count(1, int(k), int(k) + x[0])
    # data
    known = 0
    types = {}
    for line in open(rel('config', v, 'data_map.txt')):
        if line[0] != '0':
            continue
        o, s, t, n = line.split()
        o, s = int(o, 16), int(s, 16)
        s -= code.count(1, o, o + s)
        if t == 'fill':
            pad += s
        elif t != 'unnamed':               # located, but nobody knows yet what it is

            known += s
            c = types.setdefault(t, [0, 0])
            c[0] += 1
            c[1] += s
    ndata = len(data) - ncode - pad
    return dict(v=v, size=len(data), ok=ok, code=ncode, dec=dec, funcs=len(fs), named=named, named_bytes=named_bytes,
                cfuncs=sum(x[1] is not None for x in inc.values()), cbytes=cbytes, data=ndata, known=known, pad=pad, types=types,
                understood=(named_bytes + known) / (ncode + ndata))


def bar(x, n=20):
    k = int(x * n)
    return '`' + '█' * k + '░' * (n - k) + '`'


def pct(a, b=1):
    x = 100 * a / b                    # rounded down: 100% only when complete
    return '%.1f%%' % (int(x * 10) / 10)


def main():
    res = [measure(v) for v, _ in BUILDS]
    t = ['| Build | Rebuilt | Code decoded | Functions named | Data identified | **Understood overall** | **Written in C** |', '|---|---|---|---|---|---|---|']
    for r, (_, title) in zip(res, BUILDS):
        t.append('| **%s** | %s | %s | %s (%d / %d) | %s | %s **%s** | **%s** (%d) |' % (
            title, '100% ✔' if r['ok'] else 'no match', pct(r['dec'], r['code']), pct(r['named'], r['funcs']), r['named'], r['funcs'],
            pct(r['known'], r['data']), bar(r['understood']), pct(r['understood']),
            pct(r['cbytes'], r['code']), r['cfuncs']))
    table = '\n'.join(t)
    p = ['# Progress', '', '*Written by `make progress`; do not edit.*', '', table, '',
         '- **Rebuilt**: `make compare` gives a byte-identical ROM. This says nothing about how much is understood.',
         '- **Code decoded**: bytes of the code areas that are real instructions, literal pools or jump tables, not raw data; alignment is left out.',
         '- **Functions named**: functions with a meaningful name. Some names are carried over from Diddy Kong Pilot (2003) by '
         'similarity; `config/<build>/symbols.txt` says where each comes from.',
         '- **Data identified**: bytes outside the code whose type and exact extent are known.',
         '- **Understood overall**: code in named functions plus identified data, out of everything except padding.',
         '- **Written in C**: bytes of the code that come from `src/` and compile to exactly the bytes of the ROM (number of functions '
         'in brackets). Switch tables among the data and alignment are not counted. `make c` builds the ROM with them.', '']
    for r, (_, title) in zip(res, BUILDS):
        p += ['## ' + title, '', '%d bytes: %d code, %d data, %d padding.' % (r['size'], r['code'], r['data'], r['pad']), '',
              '| Data type | Pieces | Bytes | Of the data |', '|---|--:|--:|--:|']
        for k, (n, b) in sorted(r['types'].items(), key=lambda x: -x[1][1]):
            p.append('| %s | %d | %d | %s |' % (k, n, b, pct(b, r['data'])))
        p += ['| *not identified* | | %d | %s |' % (r['data'] - r['known'], pct(r['data'] - r['known'], r['data'])), '']
    open(os.path.join(TOP, 'PROGRESS.md'), 'w').write('\n'.join(p))
    rd = os.path.join(TOP, 'README.md')
    s = open(rd).read()
    a, b = '<!-- progress -->', '<!-- /progress -->'
    if a in s:
        s = s[:s.index(a) + len(a)] + '\n' + table + '\n' + s[s.index(b):]
        open(rd, 'w').write(s)
    print(table)


if __name__ == '__main__':
    main()
