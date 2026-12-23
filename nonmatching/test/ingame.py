"""ingame.py version function test.gba course [calls] [frames between]
Real calls of a function: races in the emulator (build/emu/bprun, tools/emu), saves the memory and the registers at entries
of the function, and runs the original and the draft on exactly that in Unicorn. Compares r0, all of the memory
except the stack below, and the writes to the hardware. test.gba comes from tools/nonmatching_rom.py. No timing is involved."""
import sys, os, re, struct, subprocess, tempfile
from concurrent.futures import ThreadPoolExecutor
T = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, T + '/tools')
import cbuild, bptables                                                      # noqa: E402,E401
from unicorn import *                                                        # noqa: E402,F403
from unicorn.arm_const import *                                              # noqa: E402,F403
REGS = [globals()['UC_ARM_REG_' + n] for n in 'R0 R1 R2 R3 R4 R5 R6 R7 R8 R9 R10 R11 R12 SP LR'.split()]
TAPS = {'usa': 15, 'eur': 15, 'proto': 7}                                    # A presses to the first track
END = 0x08FE0000
CHAMPIONS = [2, 0, 5, 8, 3, 4, 6, 7]                                         # the characters of courses 32-39


def race(ver, rom, c):
    """bprun commands from power-on into course c"""
    a, sym = rom.t['courses'] + 0x1C * c, ver.addr
    level, mirrored, g = rom.u32(a + 4), rom.u32(a + 8), sym['gGameSetup']
    mode = 3 if 32 <= c < 40 else 6 if 40 <= c < 44 else 0
    s = ['run 600'] + ['tap A 4 90'] * (TAPS[ver.v] - 1) + ['tap A 4 0', 'until %d 40000000' % ((sym['game_init'] & ~1) + 4),
         'poke %d %d' % (g, mode | mirrored << 16)]
    if ver.v == 'proto':
        s += ['poke %d %d' % (g + 0x80, level << 16 | c)] + (['poke %d 2' % (g + 0x84)] if mode else [])
    else:
        s += ['poke %d %d' % (g + 0x1C, c << 16 | 0x706), 'poke %d %d' % (g + 0x20, (8 if mode == 0 else 2) << 16 | level)]
    if mode == 3:                                       # without its champion a fight has no item odds
        champion, player = CHAMPIONS[c - 32], 2 if c == 34 else 5
        s += ['poke %d %d' % (g + 4, champion << 16 | player)]
    if mode == 6:                                       # a battle is for linked players, and over when one is left: say two
        s += ['until %d 9000000' % ((sym['aiPlayerInit'] & ~1) + 4), 'poke %d 2' % sym['gRacePlayerCount']]
    return s + ['run 700', 'tap A']


def play(rom, entry, mem, reg, thumb, code=None):
    u = Uc(UC_ARCH_ARM, UC_MODE_ARM)
    for a, n in ((0x02000000, 0x40000), (0x03000000, 0x8000), (0x04000000, 0x1000), (0x05000000, 0x1000), (0x06000000, 0x18000),
                 (0x07000000, 0x1000), (0x08000000, 0x1000000)):
        u.mem_map(a, n)
    u.mem_write(0x08000000, rom[:0x1000000])
    u.mem_write(0x02000000, mem[:0x40000])
    u.mem_write(0x03000000, mem[0x40000:])
    if code:                                                                 # an ARM function: this ROM's code to IWRAM
        u.mem_write(entry, rom[code[0]:code[0] + code[1]])
    u.reg_write(UC_ARM_REG_CPSR, 0x3f if thumb else 0x1f)
    for r, x in zip(REGS, reg):
        u.reg_write(r, x)
    u.reg_write(UC_ARM_REG_LR, END | 1)
    hw, cov = [], set()

    def swi(u, no, d):                                                       # the BIOS calls that are used
        pc = u.reg_read(UC_ARM_REG_PC)
        n = u.mem_read(pc - 2, 1)[0]
        r0, r1, r2 = (u.reg_read(x) for x in REGS[:3])
        if n in (0x0B, 0x0C):                                                # CpuSet, CpuFastSet
            size = 4 if n == 0x0C or r2 & 1 << 26 else 2
            length = (r2 & 0x1fffff) * size
            if n == 0x0C:
                length = length + 31 & ~31
            r0, r1 = r0 & -size, r1 & -size
            data = bytes(u.mem_read(r0, size)) * (length // size) if r2 & 1 << 24 else bytes(u.mem_read(r0, length))
            u.mem_write(r1, data)
            hw.append(('set', r1, data))
        elif n == 6:                                                         # Div
            a, b = (x - (x >> 31 << 32) for x in (r0, r1))
            q = abs(a) // abs(b) * (1 if (a < 0) == (b < 0) else -1)
            for r, x in zip(REGS, (q, a - q * b)):
                u.reg_write(r, x & 0xffffffff)
            u.reg_write(UC_ARM_REG_R3, abs(q))
        elif n == 8:                                                         # Sqrt
            u.reg_write(UC_ARM_REG_R0, int(r0 ** .5))
        else:
            hw.append(('swi', n, 0))
            u.emu_stop()
    u.hook_add(UC_HOOK_INTR, swi)
    u.hook_add(UC_HOOK_MEM_WRITE, lambda u, t, a, n, x, d: hw.append((a, n, x)), begin=0x04000000, end=0x07ffffff)
    u.hook_add(UC_HOOK_BLOCK, lambda u, a, n, d: cov.add(a))
    err = ''
    try:
        u.emu_start(entry | thumb, END, count=3000000)
    except UcError as e:
        err = '%s at %08x' % (e, u.reg_read(UC_ARM_REG_PC))
    if not err and u.reg_read(UC_ARM_REG_PC) != END:
        err = 'did not return'
    out = bytearray(u.mem_read(0x02000000, 0x40000) + u.mem_read(0x03000000, 0x8000))
    sp = reg[13] - 0x03000000 + 0x40000
    out[sp - 0x800:sp] = bytes(0x800)
    if code:
        i = entry - 0x03000000 + 0x40000
        out[i:i + code[1]] = bytes(code[1])
    return bytes(out), hw, err, cov, u.reg_read(UC_ARM_REG_R0)


def capture(v, func, c, calls, gap, keys=('A', 'A+LEFT', 'A+UP', 'A+B', 'A+R', 'A+DOWN', 'A+RIGHT', 'A+L')):
    ver, rom = cbuild.Version(v), bptables.load(v)
    a = ver.addr[func]
    with tempfile.TemporaryDirectory() as t:
        s = race(ver, rom, c)
        for k in range(calls):                                               # every other call of a frame in turn
            s += ['run %d %s' % (gap, keys[(k * 3 + c) % len(keys)])]
            s += ['until %d 1500000' % ((a & ~1) + (4 if a & 1 else 8))] * (k % 7 + 1) + ['regs', 'dumpmem %s/%d' % (t, k)]
        out = subprocess.run([T + '/build/emu/bprun', T + '/baserom_%s.gba' % v], input='\n'.join(s) + '\n',
                             capture_output=True, text=True).stdout
        us, hit = [x.split()[1] == 'hit' for x in out.split('\n') if x.startswith('until')][2 if 40 <= c < 44 else 1:], []
        for k in range(calls):
            hit.append(all(us[:k % 7 + 1]))
            us = us[k % 7 + 1:]
        reg = [[int(x, 16) for x in re.findall(r'=(\w+)', l)] for l in out.split('\n') if l.startswith('r0=')]
        return ver, [(reg[k], open('%s/%d' % (t, k), 'rb').read()) for k in range(len(reg)) if hit[k]]


def main():
    v, func, test, c = sys.argv[1:4] + [int(sys.argv[4])]
    calls, gap = [int(x) for x in (sys.argv[5:] + ['40', '20'][len(sys.argv) - 5:])]
    ver, states = capture(v, func, c, calls, gap)
    draft = open(test, 'rb').read()
    a = ver.addr[func]
    marks = sorted((x & ~1, n) for n, x in ver.addr.items() if 0x02000000 <= x < 0x03008000)

    def name(x):
        i = max((k for k in range(len(marks)) if marks[k][0] <= x), default=0)
        return '%s+%X' % (marks[i][1], x - marks[i][0])

    off = ver.off[func] & ~1
    code = None if a & 1 else (off, min(x for x in ver.starts if x > off) - off)

    def one(st):
        return [play(rom, a & ~1, st[1], st[0], a & 1, code) for rom in (ver.data, draft)]
    bad, cov = 0, set()
    for k, st in enumerate(states):
        (m, h, e, cv, r), (m2, h2, e2, _, r2) = one(st)
        cov |= cv
        d = [(name((0x02000000 if i < 0x40000 else 0x02FC0000) + i), m[i:i + 4][::-1].hex(), m2[i:i + 4][::-1].hex())
             for i in range(0, len(m), 4) if m[i:i + 4] != m2[i:i + 4]] if m != m2 else []
        if d or h != h2 or e or e2:
            bad += 1
            if bad <= 4:
                print('call', k, 'r0=%08x' % st[0][0], e, '|', e2, d[:8], '' if h == h2 else 'hardware writes differ')
    print('%s %s course %d: %d of %d real calls differ, %d blocks run' % (v, func, c, bad, len(states), len(cov)))


if __name__ == '__main__':
    main()
