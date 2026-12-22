#!/usr/bin/env python3
"""
Build a ROM that runs the C drafts of nonmatching/ in place of the original functions.

Usage: nonmatching_rom.py [-v usa|eur|proto] [-o out.gba] [function ...]
                                                             (default: every Thumb draft)
       a function can also come from any other file: charsel_update=src/fe_big_char.c

Each draft is compiled, linked into the empty space at the end of the ROM, and the start of
the original function is overwritten with a jump to it (through the stack, since r0-r3 hold the
arguments).  The rest of the original function is filled
with 0xDE (undefined instructions), so nothing can run the old code unnoticed.
The two ARM drafts (obj_draw_all, obj_check_hits) are only put in when they are named: the originals
run from IWRAM, where there is no room for longer code, and the drafts run from the ROM, which is
several times slower.  That is for comparing single calls (nonmatching/test/ingame.py).
The result is for testing.  It is not the original ROM and is not counted anywhere.
"""
import sys, os, struct, glob, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cbuild                                                                # noqa: E402

TOP = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FREE, FREE_END = 0xD07000, 0xFD0000
# matches in the other builds, but not in the prototype
PROTO = {'charsel_update': TOP + '/src/fe_big_char.c'}


def drafts():
    """-> {function: file}; a file named after its function"""
    out = {}
    for f in sorted(glob.glob(TOP + '/nonmatching/*.c') + glob.glob(TOP + '/nonmatching/small/*.c')):
        n = os.path.basename(f)[:-2]
        out[n[6:] if n.startswith('iwram_') else n] = f
    return out


def main():
    args, v = sys.argv[1:], 'usa'
    if args[:1] == ['-v']:
        v, args = args[1], args[2:]
    out = TOP + '/build/bpilot_%s-nonmatching.gba' % v
    if args[:1] == ['-o']:
        out, args = args[1], args[2:]
    ver = cbuild.Version(v)
    rom = bytearray(ver.data)
    if rom[FREE:FREE_END].strip(b'\xff'):
        sys.exit('the free space is not empty')
    files, at = drafts(), FREE
    if v == 'proto':
        files.update(PROTO)
        del files['intro_scroll_update']            # matches there: src/intro_scroll.c
    for i, x in enumerate(args):
        if '=' in x:
            args[i], f = x.split('=')
            files[args[i]] = os.path.abspath(f)
    unknown = set(args) - set(files)
    if unknown:
        sys.exit('no draft: ' + ' '.join(sorted(unknown)))
    sizes = {o: e - o for o, e in zip(ver.starts, ver.starts[1:])}
    for name in args or [n for n in files if ver.addr[n] & 1]:
        with tempfile.TemporaryDirectory() as t:
            cbuild.compile_c(files[name], v, t + '/a.s')
            cbuild.assemble(t + '/a.s', t + '/a.o')
            code, rel = cbuild.functions(t + '/a.o')[name]
        base = 0x08000000 + at
        blob, ext = bytearray(code + bytes(-len(code) % 4)), []
        for r in rel:
            if r[2] == '.rodata':                       # tables of switch statements
                if not r[3]:
                    sys.exit('%s: data that is not a switch table' % name)
                struct.pack_into('<I', blob, r[0], base + len(blob))
                blob += struct.pack('<%dI' % len(r[3]), *[base + x for x in r[3]])
            else:
                ext.append(r)
        far, ok = {}, []
        for r in ext:                                   # a Thumb bl reaches 4 MB: go through a jump
            if r[1] == 10 and r[2] != cbuild.HERE:
                if r[2] not in far:
                    far[r[2]] = base + len(blob)
                    blob += stub(ver.addr[r[2]] | 1)
                ok.append((r[0], r[1], '*' + r[2], r[3]))
            elif r[1] in (28, 29):                      # ARM: IWRAM is out of reach
                if r[2] not in far:
                    far[r[2]] = base + len(blob)
                    blob += struct.pack('<3I', 0xE59FC000, 0xE12FFF1C, ver.addr[r[2]])      # ldr ip,=x; bx ip
                ok.append((r[0], r[1], '*' + r[2], r[3]))
            else:
                ok.append(r)
        addr = dict(ver.addr)
        addr.update({'*' + k: v for k, v in far.items()})
        done, bad = cbuild.link(bytes(blob), ok, base, addr)
        if bad:
            sys.exit('%s: cannot link %s' % (name, bad))
        thumb = ver.addr[name] & 1
        old = ver.off[name] & ~1
        size = sizes[old]
        rom[at:at + len(done)] = done
        jump = stub(base | 1, old & 2) if thumb else struct.pack('<2I', 0xE51FF004, base)     # ldr pc,=base
        rom[old:old + size] = (jump + b'\xde' * size)[:size]
        print('%-24s %5d bytes at 0x%08X' % (name, len(done), base))
        at += len(done) + 15 & ~15
    open(out, 'wb').write(rom)
    print(out)


def stub(target, odd=0):
    """push {r0}; push {r0}; ldr r0,=target; str r0,[sp,#4]; pop {r0,pc}   (keeps every register)
    ARMv4T's pop {pc} stays in Thumb, which is all that is needed here."""
    code = [0xB401, 0xB401, 0x4801, 0x9001, 0xBD01, 0x46C0]
    if odd:                                             # keep the literal on a word
        code = [0x46C0] + code[:2] + [0x4801] + code[3:]
    b = struct.pack('<%dH' % len(code), *code)
    pc = (odd + 2 * (code.index(0x4801)) + 4) & ~3
    lit = len(b)
    code[code.index(0x4801)] = 0x4800 | (lit + odd - pc) // 4
    return struct.pack('<%dH' % len(code), *code) + struct.pack('<I', target)


if __name__ == '__main__':
    main()
