"""objects.py draw|hits [draft.c] [runs] [seed]: runs obj_draw_all or obj_check_hits of the ROM and the draft on the same
random states in unicorn (ARM code, all of IWRAM as in a race) and compares the calls they make and all of the memory
afterwards. Nothing is replaced but the react functions of the objects: their stand-in logs the arguments and now and
then changes a speed, a ghost flag or a deletion, as the real ones do."""
import sys, os, random, struct, tempfile, re
P = os.path.dirname(os.path.abspath(__file__))
T = os.path.dirname(os.path.dirname(P))
sys.path[:0] = [T + '/tools']
import cbuild
from unicorn import *
from unicorn.arm_const import *

VERSION = os.environ.get('VERSION', 'usa')     # VERSION=proto python3 objects.py ...
ver = cbuild.Version(VERSION)
ver.addr.setdefault('gParticlePalette', 0x08287CE0)    # as long as it is not in config/
A = lambda n: ver.addr[n] & ~1
u32 = lambda a: struct.unpack_from('<I', ver.data, a - 0x08000000)[0]
w = lambda *v: struct.pack('<%dI' % len(v), *[x & 0xffffffff for x in v])
h = lambda *v: struct.pack('<%dH' % len(v), *[x & 0xffff for x in v])
HERE, END, STK = 0x02100000, 0x02180000, 0x03007E00
RAM = 0x02020000                    # objects and their data
ARGS = (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3)
LOGGED = {'pal_slot_get': 1, 'rspr_queue_frame': 2, 'rspr_frame_info': 2, 'obj_update_sweep_box': 1}

iw = bytearray(0x8000)
for g in ver.rom.segs:
    if g.name in ('iwram', 'irq', 'ovl_a'):
        iw[g.vma - 0x03000000:g.vma - 0x03000000 + g.rom_end - g.rom_start] = ver.data[g.rom_start:g.rom_end]
REACTS = {u32(ver.addr['gObjClassTable'] + 16 * k + 8) & ~1 for k in range(64)} - {0}


class Machine:
    def __init__(s, entry, code=None):
        u = s.u = Uc(UC_ARCH_ARM, UC_MODE_ARM)
        u.mem_map(0x08000000, 0x2000000); u.mem_map(0x02000000, 0x40000)
        u.mem_map(0x03000000, 0x8000); u.mem_map(HERE, 0x100000)
        u.mem_write(0x08000000, ver.data)
        if code:
            u.mem_write(HERE, code)
        s.entry, s.size, s.cov = entry, 0x1C00, set()
        for n, k in LOGGED.items():
            u.hook_add(UC_HOOK_CODE, s.call, (n, k), A(n), A(n))
        for a in REACTS:
            u.hook_add(UC_HOOK_CODE, s.react, None, a, a)
        u.hook_add(UC_HOOK_MEM_INVALID, s.bad)
        u.hook_add(UC_HOOK_BLOCK, lambda u, a, z, d: s.cov.add(a), None, entry, entry + s.size)

    def bad(s, u, t, a, sz, v, d):
        s.log.append(('BAD ACCESS', hex(a), hex(u.reg_read(UC_ARM_REG_PC))))
        return False

    def call(s, u, a, sz, d):
        s.log.append((d[0],) + tuple(hex(u.reg_read(x)) for x in ARGS[:d[1]]))

    def react(s, u, a, sz, d):
        obj, other, rest = [u.reg_read(x) for x in ARGS[:3]]
        s.log.append(('react %X' % a, hex(obj), hex(other), rest))
        k = s.r.randrange(8)
        flags, = struct.unpack('<H', u.mem_read(obj, 2))
        if k == 0:
            u.mem_write(obj, h(flags | 1 << 14))
        elif k == 1:
            u.mem_write(obj + 0x3C, w(*[s.r.randrange(-1500, 1500) for _ in range(3)]))
        elif k == 2:
            u.mem_write(obj + 0x90, w(other))
        for q, x in zip(ARGS, (0x0BADBAD0,) * 4):
            u.reg_write(q, x)
        lr = u.reg_read(UC_ARM_REG_LR)
        u.reg_write(UC_ARM_REG_CPSR, u.reg_read(UC_ARM_REG_CPSR) & ~0x20 | (lr & 1) << 5)
        u.reg_write(UC_ARM_REG_PC, lr)

    def run(s, st, seed):
        u = s.u
        s.r, s.log = random.Random(seed), []
        u.mem_write(0x02000000, bytes(0x40000)); u.mem_write(0x03000000, bytes(iw))
        for a, b in st:
            u.mem_write(a, b)
        u.reg_write(UC_ARM_REG_CPSR, 0x1f)
        u.reg_write(UC_ARM_REG_SP, STK); u.reg_write(UC_ARM_REG_LR, END)
        for q in range(4, 12):
            u.reg_write(UC_ARM_REG_R0 + q, 0x0BAD0000 + q)
        try:
            u.emu_start(s.entry, END, count=3000000)
        except UcError as e:
            s.log.append(('ERROR', str(e)))
        if u.reg_read(UC_ARM_REG_PC) != END:
            s.log.append(('STOP',))
        else:
            s.log.append(tuple(hex(u.reg_read(UC_ARM_REG_R0 + q)) for q in range(4, 12)) + (hex(u.reg_read(UC_ARM_REG_SP)),))
        return bytes(u.mem_read(0x02000000, 0x40000)), bytes(u.mem_read(0x03000000, 0x7000))


def build(src, func):
    with tempfile.TemporaryDirectory() as t:
        c = t + '/iwram_draft.c'            # the name makes it ARM code
        open(c, 'w').write(open(src).read())
        cbuild.compile_c(c, VERSION, t + '/a.s'); cbuild.assemble(t + '/a.s', t + '/a.o')
        code, rel = cbuild.functions(t + '/a.o')[func]
    out, bad = cbuild.link(code, rel, HERE, ver.addr)
    assert not bad, bad
    return out


def obj_bytes(**k):
    b = bytearray(0xA4)
    for n, v in k.items():
        o = int(n[1:], 16)
        v = v if isinstance(v, bytes) else w(v) if n[0] == 'w' else h(v) if n[0] == 'h' else bytes((v,))
        b[o:o + len(v)] = v
    return bytes(b)


def lists(names, objs):
    """chain objects: {address: bytearray}, link offset, head symbol"""
    head, off, addrs = names
    st = [(A(head), w(addrs[0] if addrs else 0))]
    for k, a in enumerate(addrs):
        objs[a][off:off + 4] = w(addrs[k + 1] if k + 1 < len(addrs) else 0)
    return st


SPR = [struct.unpack_from('<4I', ver.data, ver.addr['gSpriteTable'] - 0x08000000 + 16 * i) for i in range(199)]
SPR = [x for x in SPR if x[0]]


def frames(gfx):
    o = struct.unpack_from('<H', ver.data, gfx - 0x08000000 + 2)[0]
    return struct.unpack_from('<H', ver.data, gfx - 0x08000000 + o)[0] // 2


def draw_state(seed):
    r = random.Random(seed * 7919 + 1); R = r.randint; pick = lambda *x: r.choice(x)
    st, objs = [], {}
    buf = R(0, 2)
    cam = [R(-0x60000, 0x60000), R(-0x4000, 0x8000), R(-0x60000, 0x60000)]
    yaw, pitch = pick(0, R(-0x1800, 0x1800), R(-0x4000, 0x4000)), R(0, 65535)
    sinf = lambda a: __import__('math').sin(a * 6.283185307 / 65536)
    cosf = lambda a: sinf(a + 0x4000)
    CAM = RAM + 0x1F000
    st.append((CAM, obj_bytes(w24=w(*cam), h54=h(yaw, pitch, 0)))); st.append((A('gCamera'), w(CAM)))
    st += [(A('gDrawBuffer'), w(buf)), (A('gRaceTicks'), w(R(0, 99))), (A('gRaceFlags'), w(R(0, 1) << 13 | R(0, 0xfff)))]
    st += [(A('gRsprBuffer1'), w(0x02010000)), (A('gRsprBuffer2'), w(0x02011000)), (0x02010000, bytes(r.randrange(256) for _ in range(0x600)))]
    st.append((0x02011000, bytes(r.randrange(256) for _ in range(0xC00))))
    # the frames and palettes queued: none yet
    spr, nxt, anims, free = bytearray(0x1800), bytearray(b'\xff' * 256), bytearray(), 0
    for k in range(128):
        anims += w(0, 0, R(0, 7), 0, 0, 0, 0, 1)
    big = pick(0, 0, 1)

    def chain(world, depth, body=False):
        nonlocal free
        first = 0xFF
        for q in range(pick(0, 1, 1, 1, 2, 2, 3)):
            if free >= 250:
                break
            ty = 2 if body else pick(0, 0, 0, 1, 2) if world else 0
            gfx, pal, an, t = r.choice([x for x in SPR if x[3] == ty])
            fl = t | pick(0, 0, 0x10, 0x20, 0x30)
            if ty == 0:
                fl |= pick(0, 0, 0, 0x80)
            if r.random() < .1: fl |= 0x100
            if r.random() < .05: fl |= R(0, 0xfff) & ~3
            n = frames(gfx)
            anim = R(0, n - 1) if r.random() < .7 else 0x8000 | R(0, 127)
            if n < 8: anim = R(0, n - 1)
            sc = pick(0x100, 0x100, 0x80, R(0x20, 0x1ff), R(0x40, 0x180)) if not world else pick(0x100, 0x80, R(0x20, 0x200), R(1, 0x700))
            if world and depth:        # near the size of the ROM's special cases
                sc = pick(sc, max(1, min(0xffff, depth * pick(0x100, 0x100, 0x101, 0x120, 0x1f0, 0xbf, 0xc0, 0x60, 0x30) >> 16 or 1)))
            spr[free * 24:free * 24 + 24] = h(pick(0, 0, R(-60, 60)), pick(0, 0, R(-40, 40)), pick(0, 0, R(-60, 60)), fl, anim, sc, pick(0, 0, 0, sc, R(0x20, 0x1ff))) + h(0) + w(pal, 0 if r.random() < .04 else gfx)
            if first == 0xFF: first = free
            else: nxt[prev] = free
            prev = free; free += 1
        return first

    scr, wor = [], []
    for k in range(pick(0, 2, 6, 14, 25) if not big else 30):
        a = RAM + 0x400 + 0xB0 * k; scr.append(a)
        objs[a] = bytearray(obj_bytes(w24=w(R(-20, 260) << 8 | R(0, 255), R(-20, 180) << 8, 0), h5A=chain(0, 0)))
    for k in range(pick(0, 3, 10, 25, 50)):
        a = RAM + 0x4000 + 0xB0 * k; wor.append(a)
        d = pick(R(0x1000, 0x40000), R(0x800, 0x6000), R(0x1000, 0x10000), R(-0x4000, 0x4000))
        side = R(-abs(d), abs(d)) if r.random() < .8 else R(-0x30000, 0x30000); 
        up = R(-abs(d), abs(d)) * 6 // 10 if r.random() < .6 else R(-3000, 3000)
        if r.random() < .1: side = up = R(-0x100, 0x100)
        axis = r.random() < .15         # a body seen from above or from below: its up axis along the line of sight
        if axis: d, side, up = R(0x1100, 0x8000), R(-0x400, 0x400), R(-0x400, 0x400)
        x = cam[0] + int(d * sinf(pitch) + side * cosf(pitch)); z = cam[2] + int(d * cosf(pitch) - side * sinf(pitch))
        y = cam[1] + up + int(-d * sinf(yaw) * (1 if axis else pick(1, 1, 0, -1)))
        an = [pick(0, R(-0x8000, 0x7fff), R(-0x1000, 0x1000)) for _ in range(3)]
        if axis:
            an = [pick(0x4000, -0x4000) - yaw + R(-0x500, 0x500), pitch + pick(0, 0x8000), pick(0, 0x8000)]
        objs[a] = bytearray(obj_bytes(w24=w(x, y, z), h54=h(*an), h5A=chain(1, d, axis)))
        objs[a][0x90:0x9C] = w(*[pick(0, R(-2**31, 2**31 - 1)) for _ in range(3)])
    st += lists(('gObjDrawList', 0x0C, scr), objs) + lists(('gObjDrawList2', 0x0C, wor), objs)
    parts = b''
    many = pick(.1, .5, 1)
    for k in range(68):
        d = pick(R(0x100, 0x4000), R(-0x400, 0x20000)); side, up = R(-d - 9, d + 9) if d >= 0 else 0, R(-abs(d), abs(d)) * 6 // 10
        parts += w(cam[0] + int(d * sinf(pitch) + side * cosf(pitch)), cam[1] + up - int(d * sinf(yaw)), cam[2] + int(d * cosf(pitch) - side * sinf(pitch)),
                   0, 0, 0, R(1, 64) if r.random() < many else 0, R(0, 3) | pick(0, 16, R(0, 15) << 4) | pick(0, 0x200))
    st += [(0x02012000, parts), (A('gParticles'), w(0x02012000)), (A('gSprites'), bytes(spr)), (A('gSpriteNext'), bytes(nxt)), (A('gAnims'), bytes(anims))]
    return st + [(a, bytes(b)) for a, b in objs.items()]


CLASSES = [0x15, 0x16, 0x17, 0x2B, 0x2C, 0x18, 4, 0x1B, 0x2D, 0x2E, 3, 5, 0x10, 0x20]


def hits_state(seed):
    r = random.Random(seed * 104729 + 3); R = r.randint; pick = lambda *x: r.choice(x)
    st, objs = [], {}
    vec, sta = [], []
    span = pick(0x800, 0x1800, 0x4000)

    def box(b):
        old, new = struct.unpack_from('<3i', b, 0x84), struct.unpack_from('<3i', b, 0x24)
        rad = struct.unpack_from('<H', b, 0x5C)[0]
        v = []
        for p, q in zip(old, new): v += [min(p, q) - rad, max(p, q) + rad]
        b[0x6C:0x84] = w(*v)
        b[0x64:0x6C] = w(pick(0xffffffff, 1, 3, 2), pick(0xffffffff, 0xffffffff, 6))

    for k in range(pick(1, 2, 3, 4, 6)):
        a = RAM + 0x400 * k; vec.append(a)
        cl = pick(1, 1, 2, 2, 1, 2, r.choice(CLASSES), r.choice(CLASSES), 0x32, 0x35)
        if VERSION == 'proto' and r.random() < .25: cl = pick(0x2D, 0x2E)        # they are in this list there
        old = [R(-span, span), R(0, span // 2), R(-span, span)]
        sp = [R(-1500, 1500), R(-500, 500), R(-1500, 1500)]
        if vec and r.random() < .7:         # towards or into another one
            q = struct.unpack_from('<3i', objs[r.choice(vec[:-1] or vec)] if vec[:-1] else bytes(b''.join([w(*old)])), 0x84 if vec[:-1] else 0)
            t = pick(1, 1, 2)
            old = [x + R(-0x700, 0x700) for x in q]
            sp = [(x - y) * t + R(-200, 200) for x, y in zip(q, old)]
        if r.random() < .1: sp = [0, 0, 0]
        b = bytearray(obj_bytes(h0=pick(0, 0, 0x200, 0x4000) | react_flag(cl), b2=cl, w24=w(*[p + q for p, q in zip(old, sp)]), w30=w(*old), w3C=w(*sp),
                                w48=w(R(-99, 99), R(-99, 99), R(-99, 99)), h5C=h(R(0x20, 0x300), R(0x20, 0x900)), w84=w(*old), wA0=a + 0x100))
        if r.random() < .1: b[0x90:0x94] = w(pick(RAM, RAM + 0x400, RAM + 0x8000))
        box(b); objs[a] = b
        inf = bytearray(0xA0)
        inf[0:4] = w((r.random() < .15) << 23 | (r.random() < .2) << 4 | R(0, 0x7fffff) & R(0, 0x7fffff) & R(0, 0x7fffff))
        inf[0x50:0x54] = w(R(0x80, 0x180)); inf[0x58:0x5A] = h(R(-0x8000, 0x7fff)); inf[0x7C] = r.random() < .2
        st.append((a + 0x100, bytes(inf)))
    for k in range(pick(0, 0, 1, 3, 6)):
        a = RAM + 0x8000 + 0x100 * k; sta.append(a)
        pos = [R(-span, span), R(0, span // 2), R(-span, span)]
        rad = R(0x20, 0x500)
        cl = r.choice(CLASSES)
        b = bytearray(obj_bytes(h0=pick(0x400, 0x800, 0x400, 0x800, 0xC00, 0) | react_flag(cl), b2=cl, w24=w(*pos), w84=w(*pos), h5C=h(rad, R(0x20, 0x1800))))
        if r.random() < .1: b[0x90:0x94] = w(r.choice(vec))
        box(b); objs[a] = b
        if r.random() < .5: b[0x78:0x7C] = w(pos[1] + 0x1800)
    st += lists(('gObjVectorHitList', 0x1C, vec), objs) + lists(('gObjStaticHitList', 0x14, sta), objs)
    for n in ('gAreaMinX', 'gAreaMinZ'):
        st.append((A(n), w(-0x20000)))
    for n in ('gAreaSizeX', 'gAreaSizeZ'):
        st.append((A(n), w(0x40000)))
    return st + [(a, bytes(b)) for a, b in objs.items()]


def missing(m, func):
    """blocks of the ROM function that were not reached: the targets of its branches and what follows them"""
    a = A(func)
    end = min(x & ~1 for x in ver.addr.values() if (x & ~1) > a and x < 0x03008000)
    code, lead = bytes(m.u.mem_read(a, end - a)), {a}
    ins = struct.unpack('<%dI' % (len(code) // 4), code)
    pool = {a + 4 * k + 8 + (x & 0xfff) for k, x in enumerate(ins) if x & 0x0f7f0000 == 0x051f0000}
    for k, x in enumerate(ins):
        if x & 0x0f000000 == 0x0a000000 and a + 4 * k not in pool:
            lead |= {a + 4 * k + 8 + (((x & 0xffffff) ^ 0x800000) - 0x800000) * 4, a + 4 * k + 4}
    return sorted(x - a for x in lead - pool if a <= x < end and x not in m.cov), len(lead - pool)


def react_flag(cl):
    return bool(u32(ver.addr['gObjClassTable'] + 16 * cl + 8)) << 7


KIND = {'draw': ('obj_draw_all', draw_state, 'iwram_obj_draw_all.c'), 'hits': ('obj_check_hits', hits_state, 'iwram_obj_check_hits.c')}
SYMS = sorted((a & ~1, n) for n, a in ver.addr.items() if 0x02000000 <= a < 0x03008000)


def place(a):
    if 0x02010000 <= a < 0x02010600: return 'links[%d][%d]' % divmod((a - 0x02010000) // 4, 128)
    if 0x02011000 <= a < 0x02011C00: return 'oam[%d][%d]+%d' % (*divmod((a - 0x02011000) // 8, 128), a & 7)
    if a >= RAM and a < 0x03000000: return 'ram+%X' % (a - RAM)
    s = max(x for x in SYMS + [(0, '')] if x[0] <= a)
    return '%s+%X' % (s[1], a - s[0])


def main(kind, src=None, n=300, seed0=0, verbose=6):
    func, state, default = KIND[kind]
    a, b = Machine(A(func)), Machine(HERE, build(src or os.path.join(os.path.dirname(P), default), func))
    bad, calls, wild = 0, 0, 0
    for k in range(seed0, seed0 + n):
        st = state(k)
        ma, mb = a.run(st, k), b.run(st, k)
        d = []
        calls += len(a.log)
        for m in a, b:      # a crash counts as the same at the same address, wherever the code is
            m.log[:] = [x[:2] if x[0] == 'BAD ACCESS' else x for x in m.log]
        if a.log != b.log:
            q = next((i for i, (x, y) in enumerate(zip(a.log, b.log)) if x != y), min(len(a.log), len(b.log)))
            d.append(('call %d' % q, a.log[q:q + 1], b.log[q:q + 1]))
        for x, y, base in ((ma[0], mb[0], 0x02000000), (ma[1], mb[1], 0x03000000)):
            if x != y:
                d += [(place(base + i), x[i:i + 4].hex(), y[i:i + 4].hex()) for i in range(0, len(x), 4) if x[i:i + 4] != y[i:i + 4]]
        wild += bool(a.log) and a.log[-1][0] == 'STOP'
        if d:
            bad += 1
            if bad <= verbose:
                print(k, len(d), d[:5])
    print('%s: %d of %d states differ; %d calls; the ROM function did not return in %d'
          % (func, bad, n, calls, wild))
    left, total = missing(a, func)
    print('not reached, of %d:' % total, ' '.join('%x' % x for x in left))


if __name__ == '__main__':
    v = sys.argv[1:]
    src = v.pop(1) if len(v) > 1 and v[1].endswith('.c') else None
    main(v[0], src, *map(int, v[1:3]))
