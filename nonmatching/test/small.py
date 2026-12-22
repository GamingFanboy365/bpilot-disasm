"""small.py function draft.c [runs] [seed]: the functions of nonmatching/small, the draft against the ROM on the same random
states in unicorn. Compares the calls (in order, with their arguments and the buffers on the stack), the result, the saved
registers and all of the memory; then lists the blocks and the sides of branches of the ROM function that no state reached.
Every callee is replaced by a stand-in with random results."""
import sys, os, random, struct
P = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [P]
import equiv
from equiv import ver, build, HERE
from unicorn import *
from unicorn.arm_const import *

A = lambda n: ver.addr[n] & ~1
w = lambda *v: struct.pack('<%dI' % len(v), *[x & 0xffffffff for x in v])
h = lambda *v: struct.pack('<%dH' % len(v), *[x & 0xffff for x in v])
S1, S2, S3, S4, LIST, BUF = 0x02020000, 0x02021000, 0x02022000, 0x02023000, 0x02024000, 0x02028000
INIT = 0x08210000               # init functions of the front-end objects, only stand-ins
STK, END = 0x03007E00, 0x0827FFF0
ARGS = (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3)
SAVED = [UC_ARM_REG_R4, UC_ARM_REG_R5, UC_ARM_REG_R6, UC_ARM_REG_R7, UC_ARM_REG_R8, UC_ARM_REG_R9, UC_ARM_REG_R10, UC_ARM_REG_R11]
VOID = lambda m, *a: 0xBAD0
WORD = lambda m, *a: m.r.getrandbits(32)
junk = lambda r, n: bytes(r.getrandbits(8) for _ in range(n))


def put(b, o, d):
    b[o:o + len(d)] = d


# stand-ins: (number of arguments, result and effect)
def link_recv(m, buf, size, player):
    if player == 0 or m.r.random() < .8:        # without a new packet the buffer stays as it was
        m.write(buf, junk(m.r, size))
    return 0xBAD0

def feobj_add_piece(m, head, res, a2):
    m.write(head, w(S3))
    if m.r.random() < .3:
        m.write(head + 0x14, w(m.r.randrange(4)))       # another type
    return S3

def feobj_init(m, obj):
    m.write(obj + 0x20, w(m.r.getrandbits(32)))
    if m.r.random() < .2:
        m.write(A('gFeObjHead'), w(m.r.choice((0, S3)))); m.write(A('gFeObjTail'), w(S3))
    return 0xBAD0

def sprintf(m, buf, fmt, value):
    m.write(buf, junk(m.r, 8))
    return 8

def mem_alloc_largest(m, flags, size):
    n = m.r.choice((0, 0x20, 0x100, 0x400, 0x2000, 0x8000, m.r.randrange(0x4000)))
    m.write(size, w(n))
    return BUF if n else 0

def fast_set(m, src, dst, control):
    m.write(dst, bytes(m.u.mem_read(src, (control & 0x1fffff) * 4)))
    return 0xBAD0

def cpu_set(m, src, dst, control):
    v = bytes(m.u.mem_read(src, 2)); m.log.append(('fill', v.hex()))
    assert control >> 24 == 1
    m.write(dst, v * (control & 0x1fffff))
    return 0xBAD0

def shared_load(m, shared, res):
    m.write(shared + 2, h(m.r.randrange(0x400), m.r.randrange(64)))
    return 0xBAD0

def obj_new(m, cls):
    m.count += 1
    return LIST + 0x100 * m.count

CALLS = {
    'link_send': (1, VOID), 'link_recv': (3, link_recv),
    'mem_alloc': (2, lambda m, *a: 0 if m.r.random() < .1 else S1), 'feobj_add_piece': (3, feobj_add_piece), 'feobj_destroy': (1, VOID),
    'cos_fx': (1, WORD), 'sin_fx': (1, WORD),
    'sprintf': (3, sprintf), 'text_sprite_create_str': (2, WORD), 'spr_ptr': (1, WORD),
    'objtile_free': (2, VOID), 'objtile_alloc': (1, lambda m, *a: m.r.choice((-1, m.r.randrange(0x400), m.r.randrange(0x400)))),
    'mem_alloc_largest': (2, mem_alloc_largest), 'mem_free': (1, VOID), 'CpuFastSet': (3, fast_set), 'shared_tiles_load': (2, shared_load),
    'spr_res_is_shared': (1, lambda m, *a: m.r.choice((0, 0, 1, 0x80))),
    'racer_init_character': (1, lambda m, *a: S3), 'player_boss_choose_next_node': (3, lambda m, *a: m.r.randrange(16)),
    'player_boss_node_height': (3, WORD), 'CpuSet': (3, cpu_set), 'obj_new': (1, obj_new), 'obj_initialise': (2, VOID),
}


# states: (memory, arguments)
def link_keys_exchange(r):
    return [(A('gKeysHeld'), junk(r, 0x34))], (r.choice((0, 1, 2, 3, 4, 4, -1)),)

def feobj_create(r):
    types = b''.join(w(k) + h(r.choice((-1, r.randrange(0x1ff))), 0) + w(INIT + 0x10 * k + 1, 1, 1) + bytes((r.randrange(256), 0)) + h(r.randrange(65536)) for k in range(4))
    st = [(ver.addr['gFeObjTypes'], types), (S1, junk(r, 0x100)), (S2, junk(r, 0x100)), (S3, junk(r, 0x100)),
          (A('gFeLayoutRecord'), w(r.choice((0, S4)))), (A('gFeObjNextId'), w(r.choice((r.getrandbits(32), -2, -2, -1, -3, 0xffff)))),
          (A('gFeObjHead'), w(*r.choice(((0, 0), (0, S2), (S2, S2), (S3, S2)))))]
    return st, (r.randrange(4), r.getrandbits(32), r.getrandbits(32), r.getrandbits(32))

def player_boss_advance(r):
    speed = r.choice((r.randint(-0x14000, 0x14000), r.getrandbits(32), 0))
    return [(S1, junk(r, 0x208)), (S1 + 8, w(r.getrandbits(32))), (S1 + 0x10, w(speed))], (S2, S1)

def pal_rotate(r):
    first = r.randrange(256); last = r.choice((r.randrange(256), min(255, first + r.randrange(16)), first))
    a, b = r.choice(((S1, S2), (S1, S2), (S1, S1), (S1, S1 + 2), (S1 + 2, S1)))
    return [(S1 - 0x200, junk(r, 0x800)), (S2 - 0x200, junk(r, 0x800))], (a, b, first, last, r.choice((1, 1, 0, -1, 2)))

def text_icon_place(r):
    # the array has four entries, but the search has no end: with all in use it goes on behind them
    used = r.choice((0, 1, 2, 3, 4, 4, 5, 8, None))
    icons = bytearray(junk(r, 0x14 * 9))
    for k in range(9):
        free = r.random() < .4 if used is None else k >= used
        put(icons, 0x14 * k + 4, w(0 if free else r.getrandbits(32) | 1))
    table = [struct.unpack_from('<h', ver.data, ver.addr['gTextIconTable'] - 0x08000000 + 16 * k + 4)[0] for k in range(9)]
    code = r.choice((r.choice(table), r.choice(table), r.choice(table), r.randrange(256)))
    return [(A('gTextIcons'), w(S1)), (S1, bytes(icons)), (S2, junk(r, 0x34)), (S3, junk(r, 0x18))], \
        (r.getrandbits(24) << 8 | code, r.getrandbits(32), r.getrandbits(32), S2, S3)

def scroll_update(r):
    R, pick = r.randint, lambda *x: r.choice(x)
    width, height = pick(240, 512, 1024, 2048, R(200, 3000)), pick(160, 256, 512, 1024, R(100, 2000))
    x, y = R(-20, width) * 256 + R(0, 255), R(-20, height) * 256 + R(0, 255)
    if r.random() < .3:
        x = pick(0, -1, (width - 240) * 256 + pick(0, 1, 256, R(0, 9000)))
    if r.random() < .3:
        y = pick(0, -1, (height - 160) * 256 + pick(0, 1, 256, R(0, 9000)))
    near = lambda v, m: pick(R(0, m) * 256, v + R(-1500, 1500), v + R(-60, 60) * 256, v + R(-200, 200) * 256)
    kind = pick(0, 1, 2, 3, 4, 4, R(5, 9)); mode = R(0, 8); ox, oy = pick(0, R(-60, 60)), pick(0, R(-60, 60))
    tx, ty = near(x, width) + 120 * 256, near(y, height) + pick(80, 98) * 256
    speed = lambda: pick(0, R(-0x600, 0x600), R(-0x80, 0x80), R(-0x4000, 0x4000))
    s = w(kind, mode, pick(0, 1, 2, 2, 2, 3), S2, x, y, R(-9, 9), R(-9, 9), speed(), speed(), tx, ty, R(-9, 9), R(-9, 9), ox, oy)
    if r.random() < .05:
        s = s[:0x10] + junk(r, 0x30)
    f = w(near(x, width) + 120 * 256, r.getrandbits(32), near(y, height) + 80 * 256)
    bg = bytearray(junk(r, 0x170)); put(bg, 0xC, w(width, height)); bg[0x14] = pick(255, 0, 1, 2, 3)
    for k in range(4):
        o = 0x18 + 0x54 * k
        put(bg, o + 0x2A, h(pick(0, 0x200) | r.getrandbits(16) & ~0x200)); put(bg, o + 0x30, h(pick(0x100, 0x80, r.getrandbits(16))))
        put(bg, o + 0x34, w(R(-600, 600), R(-600, 600), pick(R(-0x40000, 0x40000), r.getrandbits(32)), R(-0x40000, 0x40000)))
    return [(A('gScroll'), s), (A('gBgSystem'), w(S1)), (S1, bytes(bg)), (S2, f)], ()

def counter_count(r):
    v = r.randint(-300, 300); d = r.choice((0, 0, 1, -1, 49, 50, 51, -49, -50, -51, r.randint(-300, 300)))
    o = bytearray(junk(r, 0x80))
    put(o, 0x28, w(S2)); put(o, 0x48, w(v, v + d)); put(o, 0x54, w(r.choice((0, 0, 0, 0, 1, 2, r.getrandbits(32))), S4)); put(o, 0x5C, w(r.choice((0, 1, r.getrandbits(32)))))
    p = bytearray(junk(r, 0x40)); put(p, 0x30, w(S3))
    return [(S1, bytes(o)), (S2, bytes(p)), (S3, junk(r, 0x40)), (S4, junk(r, 0x20))], (S1,)

def intro_scroll_update(r):
    R, pick = r.randint, lambda *x: r.choice(x)
    i = bytearray(junk(r, 0x1D4)); bg = bytearray(junk(r, 0x170)); st = []; goal = [R(-0x800, 0x800) for _ in range(2)]
    step = [R(0, 0x60) for _ in range(2)]
    now = [pick(g, g + pick(1, -1) * s, g + R(-0x70, 0x70), g + R(-0x900, 0x900)) for g, s in zip(goal, step)]
    put(i, 0x1AC, w(*now, *[pick(R(-0x1000, 0x1000), R(-0x100000, 0x100000)) for _ in range(2)], S3))
    for k in range(4):
        put(bg, 0x18 + 0x54 * k + 4, w(S4 + 0x10 * k)); put(bg, 0x18 + 0x54 * k + 0x30, h(pick(0x100, 0x80, R(0, 0x2000))))
        st.append((S4 + 0x10 * k, h(R(1, 64), R(1, 64))))
    return st + [(A('gIntro'), w(S1)), (S1, bytes(i)), (A('gBgSystem'), w(S2)), (S2, bytes(bg)), (S3, w(*step, *goal))], ()

def objtile_compact(r):
    pick = lambda *x: r.choice(x)
    n = pick(0, -1, 1, 2, r.randrange(80), r.randrange(20)); st = []; few = r.random() < .5
    for k in range(16):
        st.append((S3 + 0x10 * k, h(r.getrandbits(16), r.getrandbits(16), pick(0, 1, 4, 16, 64) if few else r.randrange(65), 0)))
    for k in range(80):
        b = bytearray(junk(r, 0x34)); flags = r.getrandbits(32) & ~0x400400
        flags |= pick(0, 0, 0, 0x400000) | pick(0, 0x400)
        put(b, 0, w(S3 + 0x10 * r.randrange(16))); put(b, 0xC, h(pick(-1, r.randrange(189), r.randrange(189)))); put(b, 0x10, h(r.randrange(0x3C0))); put(b, 0x14, w(flags))
        st.append((LIST + 0x34 * k, bytes(b)))
    shared = b''.join(h(pick(-1, r.randrange(189)), r.randrange(0x400), r.randrange(64), r.getrandbits(16)) for _ in range(11))
    vram = random.Random(r.random()).randbytes(0x8000)
    return st + [(A('gSharedTiles'), w(S1)), (S1, shared), (A('gSprArray'), w(LIST)), (A('gSprCount'), h(n)), (0x06010000, vram)], ()

def init_player_boss(r):
    nodes = bytearray(junk(r, 0x2C * 16)); p = r.choice((.15, .5, 1))
    for k in range(16):
        # only the low byte of the flag counts
        put(nodes, 0x2C * k + 0x28, bytes((r.randrange(1, 256) if k == 0 or r.random() < p else 0,)) + junk(r, 3))
    data = bytearray(junk(r, 0xA0)); put(data, 4, w(r.randrange(8))); obj = bytearray(junk(r, 0xA4)); put(obj, 0xA0, w(S2))
    st = [(S1, bytes(obj)), (S2, bytes(data)), (S3, junk(r, 0x74)), (S4, bytes(nodes)), (A('gPlayerPads'), junk(r, 12 * 8)),
          (A('gPlayerBossAi'), junk(r, 0x208)), (A('gBossPathNodes'), w(S4)), (A('gBossPathHeader'), h(r.randrange(16)))]
    for k in range(1, 23):
        st += [(LIST + 0x100 * k, junk(r, 0xA0) + w(BUF + 0x40 * k)), (BUF + 0x40 * k, junk(r, 0x40))]
    return st, (S1,)

STATES = {f.__name__: f for f in (link_keys_exchange, feobj_create, player_boss_advance, pal_rotate, text_icon_place, scroll_update,
                                  counter_count, intro_scroll_update, objtile_compact, init_player_boss)}
RESULT = {'feobj_create', 'text_icon_place', 'intro_scroll_update'}     # the others return nothing


def blocks(entry):
    """The starts of the blocks of a Thumb function without jump tables, and its conditional branches: address -> (target, next)"""
    half = lambda a: struct.unpack_from('<H', ver.data, a - 0x08000000)[0]
    starts, cond, todo, done = {entry}, {}, [entry], set()
    while todo:
        a = todo.pop()
        while a not in done:
            done.add(a); op = half(a)
            if op >> 12 == 13 and op >> 8 & 15 < 14:
                t = a + 4 + ((op & 255) - (op << 1 & 256)) * 2
                cond[a] = (t, a + 2); starts |= {t, a + 2}; todo.append(t)
            elif op >> 11 == 28:
                t = a + 4 + ((op & 2047) - (op << 1 & 2048)) * 2
                starts.add(t); todo.append(t); break
            elif op >> 7 == 0x8E or op >> 8 == 0xBD:
                break
            elif op >> 11 == 30:
                a += 2
            a += 2
    return starts, cond, max(done) + 2


class Machine:
    def __init__(s, func, code=None):
        u = s.u = Uc(UC_ARCH_ARM, UC_MODE_THUMB)
        for a, n in ((0x08000000, 0x1000000), (0x02000000, 0x40000), (0x03000000, 0x8000), (0x06000000, 0x20000)):
            u.mem_map(a, n)
        u.mem_write(0x08000000, ver.data[:0x1000000])
        s.entry, s.func, s.edges, s.last = A(func), func, set(), None
        if code:
            u.mem_write(HERE, code)
            s.entry = HERE
        else:
            u.hook_add(UC_HOOK_CODE, s.step, None, s.entry, blocks(s.entry)[2])
        for n, (count, f) in ((n, c) for n, c in CALLS.items() if n in ver.addr):
            u.hook_add(UC_HOOK_CODE, s.call, (n, count, f), A(n), A(n))
        for k in range(4):
            u.hook_add(UC_HOOK_CODE, s.call, ('init %d' % k, 1, feobj_init), INIT + 16 * k, INIT + 16 * k)
        u.hook_add(UC_HOOK_MEM_INVALID, s.bad)

    def step(s, u, a, z, d):
        s.edges.add((s.last, a)); s.last = a

    def bad(s, u, t, a, sz, v, d):
        s.log.append(('BAD ACCESS', hex(a)))
        return False

    def write(s, a, b):
        s.u.mem_write(a, b)

    def call(s, u, a, sz, d):
        n, count, f = d
        args = [u.reg_read(x) for x in ARGS[:count]]
        s.log.append((n,) + tuple('stack' if STK - 0x300 <= x < STK else hex(x) for x in args))
        u.reg_write(UC_ARM_REG_R0, f(s, *args) & 0xffffffff)
        for q in ARGS[1:]:
            u.reg_write(q, 0x0BADBAD0)
        u.reg_write(UC_ARM_REG_PC, u.reg_read(UC_ARM_REG_LR))

    def run(s, state, args, seed):
        u, s.r, s.log, s.count, s.last = s.u, random.Random(seed), [], 0, None
        u.mem_write(0x02000000, bytes(0x40000)); u.mem_write(0x06000000, bytes(0x20000))
        u.mem_write(0x03000000, equiv.s_iwram + bytes(0x8000 - len(equiv.s_iwram)))
        for a, b in state:
            u.mem_write(a, b)
        for q, v in zip(ARGS, args):
            u.reg_write(q, v & 0xffffffff)
        u.mem_write(STK, w(*args[4:]) if args[4:] else b'')
        for k, q in enumerate(SAVED):
            u.reg_write(q, 0x1000 + k)
        u.reg_write(UC_ARM_REG_SP, STK); u.reg_write(UC_ARM_REG_LR, END | 1)
        try:
            u.emu_start(s.entry | 1, END, count=400000)
        except UcError as e:
            s.log.append(('ERROR', str(e)))
        if u.reg_read(UC_ARM_REG_PC) != END:
            s.log.append(('STOP',))
        s.log.append(('return', hex(u.reg_read(UC_ARM_REG_R0)) if s.func in RESULT else 'nothing', u.reg_read(UC_ARM_REG_SP) == STK,
                      [u.reg_read(q) for q in SAVED] == [0x1000 + k for k in range(8)]))
        return [(a, bytes(u.mem_read(a, n))) for a, n in ((0x02000000, 0x40000), (0x03000000, 0x7B00), (0x06000000, 0x20000))]


def main(func, src, n=300, seed0=0):
    a, b = Machine(func), Machine(func, build(src, func))
    bad = errors = 0
    for k in range(seed0, seed0 + n):
        st, args = STATES[func](random.Random(k * 7919 + 1))
        ma, mb = a.run(st, args, k), b.run(st, args, k)
        errors += any(x[0] in ('BAD ACCESS', 'ERROR', 'STOP') for x in a.log)
        d = []
        if a.log != b.log:
            q = next((i for i, (x, y) in enumerate(zip(a.log, b.log)) if x != y), min(len(a.log), len(b.log)))
            d.append(('call %d' % q, a.log[q:q + 2], b.log[q:q + 2]))
        for (base, x), (_, y) in zip(ma, mb):
            if x != y:
                d += [('%X' % (base + i), x[i:i + 4].hex(), y[i:i + 4].hex()) for i in range(0, len(x), 4) if x[i:i + 4] != y[i:i + 4]]
        if d:
            bad += 1
            if bad <= 8:
                print('state', k, [hex(x & 0xffffffff) for x in args], d[:4])
    starts, cond, _ = blocks(a.entry)
    ran = {t for _, t in a.edges}
    print('%s: %d of %d states differ, %d end in an error in the ROM' % (func, bad, n, errors))
    print('%d of %d blocks of the ROM function reached; not reached: %s' % (len(starts & ran), len(starts), ' '.join('%X' % x for x in sorted(starts - ran)) or 'none'))
    one = ['%X %s' % (x, 'never taken' if (x, t) not in a.edges else 'always taken') for x, (t, f) in sorted(cond.items())
           if x in ran and t != f and ((x, t) in a.edges) != ((x, f) in a.edges)]
    print('branches that always went the same way: %s' % (', '.join(one) or 'none'))
    return bad


if __name__ == '__main__':
    a = sys.argv[1:]
    main(a[0], a[1], int(a[2]) if len(a) > 2 else 300, int(a[3]) if len(a) > 3 else 0)
