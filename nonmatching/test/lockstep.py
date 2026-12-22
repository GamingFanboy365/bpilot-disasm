"""lockstep.py version test.gba course [course ...]
The same race in the original ROM and in test.gba (from tools/nonmatching_rom.py), lined up by steps of the game and not by
frames of the screen: the buttons change at the same call of game_process in both. A draft that only takes more or fewer cycles
can then change nothing but what depends on the time, like the sound. Compares all of the memory in blocks of 1 KB.

"slow" in the place of test.gba: the original against itself, where the second one reads the cartridge without the prefetch
buffer (WAITCNT) and so only takes more cycles. What differs there is due to the time alone, no matter what code runs. slow=0x4310 sets
WAITCNT to that value: only a little slower (the game itself uses 0x4314)."""
import sys, os, subprocess, collections
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ingame                                                                # noqa: E402
import cbuild, bptables                                                      # noqa: E402,E401
KEYS = ['A', 'A+LEFT', 'A', 'A+RIGHT', 'A+UP', 'A+B', 'A+DOWN', 'A+R+LEFT', 'A+L', 'A+R']
STEPS, EVERY, BLOCK = int(os.environ.get('STEPS', 1300)), 20, 256
BLOCKS = [0x02000000 + 4 * BLOCK * i for i in range(256)] + [0x03000000 + 4 * BLOCK * i for i in range(28)]


def script(ver, rom, c, slow=0):
    step = (ver.addr['game_process'] & ~1) + 4
    s = ingame.race(ver, rom, c)[:-2] + ['pass %d 1' % step]
    s += ['poke %d %d' % (ver.addr[n] + 4 * k, 0x12345678 + 99 * k) for n in ('gRngA', 'gRngB', 'gRngC') for k in (0,)]
    if slow:
        s += ['poke %d %d' % (0x04000204, slow)]
    for n in range(0, STEPS, EVERY):
        k = 'A' if n in (100, 160) else '' if n < 260 else KEYS[(n // 40 * 7 + c) % 10]         # A ends the flight over the course
        s += ['keys ' + k, 'pass %d %d' % (step, EVERY)] + ['hash %d %d' % (b, BLOCK) for b in BLOCKS]
        s += ['peek %d 1' % ver.addr['gRaceTicks'], 'peek %d 1' % (ver.addr['gGameSetup'] + (0x88 if ver.v == 'proto' else 0x24))]
    return '\n'.join(s) + '\n'


def org(v):
    return ingame.T + '/baserom_%s.gba' % v


def run(a):
    v, c, gba = a
    ver, rom = cbuild.Version(v), bptables.load(v)
    slow = int((gba.split('=') + ['0x14'])[1], 0) if gba.startswith('slow') else 0
    out = subprocess.run([ingame.T + '/build/emu/bprun', org(v) if slow else gba], input=script(ver, rom, c, slow), capture_output=True, text=True).stdout
    r, cur = [], []
    for l in out.split('\n'):
        if '#' in l:
            cur.append(l.split()[1])
        elif ':' in l and not l.startswith(('until', 'pass')):
            cur.append(l.split(':')[1])
            if len(cur) == len(BLOCKS) + 2:
                r.append(cur)
                cur = []
    return r, 'timeout' in out


def main():
    v, gba, cs = sys.argv[1], sys.argv[2], [int(x) for x in sys.argv[3:]]
    ver = cbuild.Version(v)
    marks = sorted((x & ~1, n) for n, x in ver.addr.items() if 0x02000000 <= x < 0x03008000)

    def names(i):
        a = BLOCKS[i]
        return '%x(%s..)' % (a, next((n for x, n in reversed(marks) if x <= a), ''))
    with ThreadPoolExecutor(os.cpu_count()) as ex:
        res = list(ex.map(run, [(v, c, g) for c in cs for g in (org(v), gba)]))
    for k, c in enumerate(cs):
        (a, ta), (b, tb) = res[2 * k:2 * k + 2]
        first = collections.OrderedDict()
        for n, (x, y) in enumerate(zip(a, b)):
            for i in range(len(x)):
                if x[i] != y[i]:
                    first.setdefault(i, (n + 1) * EVERY)
        print('%s course %d: %d steps%s, ends with ticks %s phase %s; blocks that ever differ: %d of %d' % (
            v, c, min(len(a), len(b)) * EVERY, ' TIMEOUT' if ta or tb else '', a[-1][-2], a[-1][-1].strip(), len(first), len(BLOCKS)))
        print('   ', ', '.join('%s@%d' % (names(i) if i < len(BLOCKS) else 'ticks/setup', n) for i, n in first.items())[:1500], flush=True)


if __name__ == '__main__':
    main()
