#!/usr/bin/env python3
"""
Compile C with the game's compiler and compare it with a ROM.

  cbuild.py check <version> [file.c ...]      which functions match (default: all of src/)
  cbuild.py diff  <version> file.c function   both listings side by side
  cbuild.py emit  <version>                   write the matching functions to build/<version>/c/
                                              for gen_asm.py, which uses them in place of the assembly

Every function is placed at the address its name has in
config/<version>/symbols.txt and compared byte for byte, pools included.
Files named src/iwram_*.c are compiled to ARM code, all others to Thumb code.
Files named src/lib_*.c are Nintendo's and the compiler's libraries, compiled with the old compiler for every build.
CC1 and CFLAGS can be set in the environment to try another compiler, NAMES to a
file of extra names (lines of <version> <address> <name>).
"""
import sys, os, re, struct, subprocess, json, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from analyze import parse_cfg, ROM   # noqa: E402

TOP = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PREFIX = os.environ.get('PREFIX', 'arm-none-eabi-')
AS = PREFIX + 'as'
GCC34 = 'cc1', '-quiet -O2 -mthumb -mthumb-interwork'     # GCC 3.4, September 2004 and later
AGBCC = 'agbcc', '-mthumb-interwork -O2'                  # the GCC 2.9 of Nintendo's kit
# Nintendo's EEPROM library, src/lib_*.c; the voxel prototype has an older one
LIB = '-mthumb-interwork -O', '-mthumb-interwork -O -fprologue-bugfix'
GCC34_ARM = 'cc1', '-quiet -O2 -marm -mthumb-interwork'    # its ARM code, for src/iwram_*.c
CC = {'usa': GCC34, 'eur': GCC34, 'proto': GCC34, 'voxel': AGBCC}

HERE = '(this function)'                                  # relocation against the function itself


def is_arm(path):
    return os.path.basename(path).startswith('iwram_')


class Version:
    def __init__(self, v):
        rel = lambda *p: os.path.join(TOP, *p)   # noqa: E731
        self.v = v
        self.data = open(rel('baserom_%s.gba' % v), 'rb').read()
        self.rom = ROM(self.data, parse_cfg(rel('config', v, 'rom.cfg')))
        db = json.load(open(rel('build', v, 'db.json')))
        self.funcs = {int(k): x for k, x in db['funcs'].items()}
        self.starts = sorted(self.funcs)
        self.addr = {}                       # name -> run address (bit 0 set: Thumb function)
        self.off = {}                        # name -> ROM offset
        for f in ('symbols.txt', 'ram_symbols.txt'):
            for line in open(rel('config', v, f)):
                p = line.split('#')[0].split()
                if len(p) < 2:
                    continue
                if ':' in p[0]:
                    n, a = p[0].split(':')
                    seg = [s for s in self.rom.segs if s.name == n]
                    if not seg:
                        continue
                    a, seg = int(a, 16), seg[0]
                else:
                    a = int(p[0], 16)
                    seg = self.rom.seg_of_vma(a & ~1)
                o = seg.to_rom(a & ~1) if seg and f == 'symbols.txt' else None
                if o in self.funcs:
                    self.off[p[1]] = o
                    a = a & ~1 | (self.is_thumb(o))
                self.addr[p[1]] = a
        if os.path.exists(rel('config', v, 'aliases.txt')):      # second names of an address, for labels in C
            for line in open(rel('config', v, 'aliases.txt')):
                p = line.split('#')[0].split()
                if len(p) >= 2:
                    self.addr[p[1]] = int(p[0], 16)
        for seg in self.rom.segs:            # the linker script's names for the overlays
            if seg.name != 'rom':
                self.addr['__%s_lma' % seg.name] = 0x08000000 + seg.rom_start
                self.addr['__%s_size' % seg.name] = seg.rom_end - seg.rom_start
                for o in self.starts:        # gen_asm.py's names for a function inside, at its place in the ROM
                    if seg.rom_start < o < seg.rom_end:
                        self.addr['__%s_lma_%08X' % (seg.name, seg.to_vma(o))] = 0x08000000 + o
        if os.environ.get('NAMES'):          # names not in config/ yet: <version> <address> <name>
            for line in open(os.environ['NAMES']):
                p = line.split('#')[0].split()
                if len(p) >= 3 and p[0] == v:
                    self.addr[p[2]] = int(p[1], 16)

    def is_thumb(self, o):
        return int(self.funcs[o]['thumb'])


def compile_c(path, version, out):
    cc1, flags = GCC34_ARM if is_arm(path) else CC[version]
    if os.path.basename(path).startswith('lib_'):
        cc1, flags = AGBCC[0], AGBCC[1] if 'muldi3' in path else LIB[version == 'voxel']
    cc1 = os.environ.get('CC1', os.path.join(TOP, 'build', 'gcc', cc1))
    if not os.path.exists(cc1):
        raise SystemExit('%s is missing: run tools/setup_compiler.sh' % cc1)
    # the old compiler cannot preprocess, so both get preprocessed source
    pre = out[:-2] + '.i'
    r = subprocess.run([PREFIX + 'gcc', '-E', '-P', '-undef', '-nostdinc', '-I', os.path.join(TOP, 'include'),
                        '-DVERSION_' + version.upper(), path, '-o', pre], capture_output=True, text=True)
    if r.returncode:
        raise SystemExit(r.stderr)
    r = subprocess.run([cc1, *os.environ.get('CFLAGS', flags).split(), pre, '-o', out], capture_output=True, text=True)
    err = r.stderr.replace(pre, path)
    if r.returncode:
        raise SystemExit(err)
    # the assembler of the time filled alignment with zeros, today's with nops
    s = re.sub(r'(?m)^(\t\.align\t\d+)$', r'\1, 0', open(out).read())
    open(out, 'w').write(s)
    return err


def assemble(s, o):
    subprocess.run([AS, '-mcpu=arm7tdmi', '-mthumb-interwork', '-o', o, s], check=True)


def functions(obj):
    """ELF object -> {function: (bytes, [(offset, type, symbol, switch table)])}
    A switch table is a list of offsets into the function."""
    d = open(obj, 'rb').read()
    shoff, = struct.unpack_from('<I', d, 0x20)
    n, stri = struct.unpack_from('<HH', d, 0x30)
    sh = [struct.unpack_from('<10I', d, shoff + 40 * i) for i in range(n)]
    st = lambda base, o: d[base + o:d.index(b'\0', base + o)].decode()   # noqa: E731
    names = [st(sh[stri][4], s[0]) for s in sh]
    funcs, relocs = [], {}
    for s in sh:
        if s[1] == 2:                                  # symbols
            for k in range(s[4], s[4] + s[5], 16):
                y = struct.unpack_from('<IIIBBH', d, k)
                if y[3] & 15 == 2 and y[2]:
                    funcs.append((st(sh[s[6]][4], y[0]), y[5], y[1] & ~1, y[2]))
        elif s[1] == 9:                                # relocations
            sym, strs = sh[s[6]], sh[sh[s[6]][6]]
            for k in range(s[4], s[4] + s[5], 8):
                o, info = struct.unpack_from('<II', d, k)
                y = struct.unpack_from('<IIIBBH', d, sym[4] + 16 * (info >> 8))
                relocs.setdefault(s[7], []).append((o, info & 255, st(strs[4], y[0]) if y[0] else names[y[5]]))
    # GCC 3.4 puts the tables of switch statements into .rodata
    word = lambda i, o: struct.unpack_from('<I', d, sh[i][4] + o)[0]   # noqa: E731
    ro = names.index('.rodata') if '.rodata' in names else None
    used = sorted({word(i, o) for i in relocs for o, t, y in relocs[i] if y == '.rodata'}) + [sh[ro][5] if ro else 0]
    inro = {o for o, t, y in relocs.get(ro, []) if y == '.text'}
    out = {}
    for f, i, a, size in funcs:
        r = []
        for o, t, y in relocs.get(i, []):
            if a <= o < a + size:
                tab = None
                if y == '.rodata':
                    k = word(i, o)
                    span = range(k, used[used.index(k) + 1], 4)
                    tab = [word(ro, x) - a for x in span] if all(x in inro for x in span) else []
                r.append((o - a, t, y, tab))
        code = bytearray(d[sh[i][4] + a:sh[i][4] + a + size])
        # GCC 2.9 puts them behind the jump: entries relative to the function
        for k, (o, t, y, tab) in enumerate(r):
            if y == '.text' and t == 2:
                x, = struct.unpack_from('<I', code, o)
                if a <= x < a + size:
                    struct.pack_into('<I', code, o, x - a)
                    r[k] = o, t, HERE, tab
        out[f] = bytes(code), r
    return out


def link(code, relocs, base, addr):
    b, bad = bytearray(code), []
    for o, t, sym, _ in relocs:
        if t == 40:                                            # R_ARM_V4BX: marks a bx
            continue
        if sym != HERE and sym not in addr:
            bad.append(sym)
            continue
        a = base if sym == HERE else addr[sym]
        if t == 2:                                             # R_ARM_ABS32
            struct.pack_into('<I', b, o, (struct.unpack_from('<I', b, o)[0] + a) & 0xffffffff)
        elif t == 10:                                          # R_ARM_THM_CALL
            x = ((a & ~1) - (base + o + 4)) >> 1
            struct.pack_into('<HH', b, o, 0xf000 | x >> 11 & 0x7ff, 0xf800 | x & 0x7ff)
        elif t in (1, 28, 29) and not a & 1:                   # R_ARM_PC24, R_ARM_CALL, R_ARM_JUMP24
            w, = struct.unpack_from('<I', b, o)
            add = ((w & 0xffffff) << 2) - ((w & 0x800000) << 3)
            struct.pack_into('<I', b, o, w & 0xff000000 | (a + add - (base + o)) >> 2 & 0xffffff)
        else:
            bad.append('%s (relocation %d)' % (sym, t))
    return bytes(b), bad


def tables(ver, name, relocs):
    """-> [(relocation of a switch table, ROM offset the ROM has in its place)]"""
    out = []
    for r in relocs:
        if r[2] == '.rodata':
            v, = struct.unpack_from('<I', ver.data, ver.off[name] + r[0])
            seg = ver.rom.seg_of_vma(v) if 0x08000000 <= v < 0x08000000 + len(ver.data) - 0x1000 else None
            out.append((r, seg.to_rom(v) if seg else None))
    return out


def compare(ver, name, code, relocs):
    """-> (matching?, built bytes, ROM bytes, unresolved symbols)"""
    o = ver.off[name]
    for r, off in tables(ver, name, relocs):
        # the table is where the ROM says, if the ROM has the same table there
        base = ver.addr[name] & ~1
        if r[3] and off is not None and list(struct.unpack_from('<%dI' % len(r[3]), ver.data, off)) == [base + x for x in r[3]]:
            code = code[:r[0]] + struct.pack('<I', ver.rom.seg_of_rom(off).to_vma(off)) + code[r[0] + 4:]
            relocs = [x for x in relocs if x is not r]
    built, bad = link(code, relocs, ver.addr[name] & ~1, ver.addr)
    i = ver.starts.index(o)
    n = len(built)
    end = ver.starts[i + 1] if i + 1 < len(ver.starts) else o + n
    want = ver.data[o:max(o + n, end)]
    # (what follows is padding, or small functions that nothing calls)
    return not bad and want[:n] == built and o + n <= end, built, want, bad


def build(ver, path):
    with tempfile.TemporaryDirectory(dir=os.path.join(TOP, 'build')) as t:
        warn = compile_c(path, ver.v, t + '/a.s')
        assemble(t + '/a.s', t + '/a.o')
        return functions(t + '/a.o'), warn


def fragment(asm, name, tag):
    """The function's part of the compiler's output, for .include, and its
    switch tables in the order of their labels -> (code, [table])"""
    lines = asm.split('\n')
    i = lines.index(name + ':')
    j = next(k for k in range(i, len(lines)) if re.match(r'\t\.size\t', lines[k]))
    code, tabs, ro = [], [], False
    for x in lines[i + 1:j]:
        if re.match(r'\t\.section\t\.rodata', x):
            ro = True
            tabs.append([])
        elif x == '\t.text':
            ro = False
        elif re.match(r'\t\.(section|data|rodata|comm|lcomm)', x):
            raise SystemExit('%s: data inside the function' % name)
        else:
            (tabs[-1] if ro else code).append(x)
    # labels that the table and the function share are global
    shared = set(re.findall(r'\.L\w+', ' '.join(sum(tabs, []))))
    new = lambda m: ('%s_%s' % (name, m[0][1:])) if m[0] in shared else '.L%s_%s' % (tag, m[0][2:])   # noqa: E731
    ren = lambda t: re.sub(r'\.L\w+', new, '\n'.join(t)) + '\n'   # noqa: E731
    out = []
    for t in [code] + tabs:
        t = [x for x in t if not (t is not code and x.startswith('\t.align'))]
        out.append(''.join('\t.global %s\n' % new([x[:-1]]) for x in t if x[:-1] in shared and x[-1] == ':') + ren(t))
    return out[0], out[1:]


def sources():
    d = os.path.join(TOP, 'src')
    return sorted(os.path.join(d, f) for f in os.listdir(d) if f.endswith('.c'))


def emit(ver):
    out = os.path.join(TOP, 'build', ver.v, 'c')
    os.makedirs(out, exist_ok=True)
    index = {}
    for p in sources():
        tag = os.path.basename(p)[:-2]
        s = os.path.join(out, tag + '.s')
        compile_c(p, ver.v, s)
        assemble(s, s[:-2] + '.o')
        asm = open(s).read()
        for n, (code, rel) in functions(s[:-2] + '.o').items():
            if n in ver.off and compare(ver, n, code, rel)[0]:
                f = os.path.join(out, n + '.inc')
                text, tabs = fragment(asm, n, tag)
                open(f, 'w').write(text)
                index[ver.off[n]] = [len(code), n, os.path.relpath(f, TOP), tag]
                found = [(4 * len(r[3]), off) for r, off in tables(ver, n, rel)]
                if len(found) != len(tabs):
                    raise SystemExit('%s: %d switch tables, %d used' % (n, len(tabs), len(found)))
                for k, (t, (size, off)) in enumerate(zip(tabs, found)):
                    f = os.path.join(out, '%s.tab%d.inc' % (n, k))
                    open(f, 'w').write(t)
                    index[off] = [size, None, os.path.relpath(f, TOP), tag]
    json.dump(index, open(os.path.join(out, 'index.json'), 'w'), indent=0)
    print('%s: %d functions, %d bytes from C' % (ver.v, sum(x[1] is not None for x in index.values()), sum(x[0] for x in index.values())))


def listing(b, base, arm=False):
    import capstone as cs
    if arm:
        md = cs.Cs(cs.CS_ARCH_ARM, cs.CS_MODE_ARM)
        out = []
        for i in range(0, len(b) - 3, 4):
            x = next(md.disasm(b[i:i + 4], base + i, 1), None)
            t = '%s %s' % (x.mnemonic, x.op_str) if x else '.word 0x%08x' % struct.unpack_from('<I', b, i)
            m = re.match(r'(ldr\w*) (\w+), \[pc(?:, #(\w+))?\]$', t)
            p = i + 8 + int(m[3] or '0', 0) if m else len(b)
            if p + 4 <= len(b):
                t = '%s %s, =0x%x' % (m[1], m[2], struct.unpack_from('<I', b, p)[0])
            m = re.match(r'(b\w{0,3}) #(0x\w+)$', t)
            if m and base <= int(m[2], 0) < base + len(b):
                t = '%s +%x' % (m[1], int(m[2], 0) - base)
            out.append((i, t))
        return out
    md = cs.Cs(cs.CS_ARCH_ARM, cs.CS_MODE_THUMB)
    out, i = [], 0
    while i + 1 < len(b):
        x = next(md.disasm(b[i:i + 4], base + i, 1), None)
        n = x.size if x else 2
        t = '%s %s' % (x.mnemonic, x.op_str) if x else '.hword 0x%04x' % struct.unpack_from('<H', b, i)
        m = re.match(r'ldr (r\d), \[pc, #(\w+)\]', t)
        if m:
            p = (i + 4 & ~3) + int(m[2], 0)
            if p + 4 <= len(b):
                t = 'ldr %s, =0x%x' % (m[1], struct.unpack_from('<I', b, p)[0])
        out.append((i, t))
        i += n
    return out


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    cmd, v, *rest = sys.argv[1:]
    ver = Version(v)
    if cmd == 'diff':
        import difflib
        fs, warn = build(ver, rest[0])
        ok, built, want, bad = compare(ver, rest[1], *fs[rest[1]])
        a, b = (listing(x, ver.addr[rest[1]] & ~1, is_arm(rest[0])) for x in (built, want))
        print('match' if ok else 'NO MATCH', '%d bytes built, %d in the ROM (with padding)' % (len(built), len(want)), *bad)
        sm = difflib.SequenceMatcher(None, [re.sub(r'#0x8\w{6}', '', x[1]) for x in a], [re.sub(r'#0x8\w{6}', '', x[1]) for x in b], False)
        print('   %-36s   %s' % ('C', 'ROM'))
        for op, i, j, k, l in sm.get_opcodes():
            for n in range(max(j - i, l - k)):
                x = '%03x %s' % a[i + n] if i + n < j else ''
                y = '%03x %s' % b[k + n] if k + n < l else ''
                print(' %s %-36s   %s' % (' ' if op == 'equal' else '|', x, y))
        return
    if cmd == 'emit':
        return emit(ver)
    files = rest or sources()
    good = total = 0
    for p in files:
        try:
            fs, warn = build(ver, p)
        except (SystemExit, subprocess.CalledProcessError) as e:
            print('%-32s DOES NOT COMPILE\n%s' % (os.path.relpath(p, TOP), e))
            total += 1
            continue
        if warn:
            print(warn, file=sys.stderr)
        if len(files) > 1:
            print('-- ' + os.path.basename(p))
        for n, (code, rel) in fs.items():
            if n not in ver.off:
                print('%-32s not in this build' % n)
                continue
            ok, built, want, bad = compare(ver, n, code, rel)
            total += 1
            good += ok
            d = sum(x != y for x, y in zip(built, want))
            print('%-32s %s' % (n, 'ok %d bytes' % len(built) if ok else 'DIFFERS %d of %d bytes%s' % (d + abs(len(want) - len(built)), len(want), ', unknown: ' + ' '.join(sorted(set(bad))) if bad else '')))
    print('%d of %d functions match' % (good, total))


if __name__ == '__main__':
    main()
