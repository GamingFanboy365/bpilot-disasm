"""speech.py [draft.c] [runs] [seed]: runs speech_update of the ROM and the draft on the same random states of the front end
in unicorn and compares the calls they make (in order, with their arguments), the result and all of the memory afterwards.
VERSION=proto in the environment runs that of the September prototype.
The functions that only read memory are the real ones; the others are replaced by stand-ins with random results."""
import sys, os, random, struct
P = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [P]
import equiv
from equiv import ver, build, HERE
from unicorn import *
from unicorn.arm_const import *

FUNC = 'speech_update'
PROTO = equiv.VERSION == 'proto'
ITEMS = 20 if PROTO else 21


def O(o):
    """offset of a field of struct Fe, from that in the usa build"""
    if not PROTO or o < 0xE8 or 0x380 <= o < 0x610:
        return o
    if o < 0x2A4 or 0x1028 <= o < 0x104C:
        return o - 4
    return {0x2511: 0x2483, 0x264C: 0x25BC}.get(o) or (o - 0x90 if 0x2514 <= o < 0x274C else o - 0x9C)


A = lambda n: ver.addr[n] & ~1
w = lambda *v: struct.pack('<%dI' % len(v), *[x & 0xffffffff for x in v])
FE, BOX, DIALOG, NEW, PIECE = 0x02010000, 0x02014000, 0x02014100, 0x02014200, 0x02014400
STK, END = 0x03007E00, 0x0827FFF0
ARGS = (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3)
BOOL = lambda s: s.r.random() < .6
VOID = lambda s: 0xBAD0
SPRITE = lambda s: s.r.randrange(100)
# number of arguments and result
CALLS = {
    'music_play_track': (1, VOID), 'unlock_flag_set': (1, None), 'shop_notice_create': (3, lambda s: NEW + 0x100),
    'shop_notice_set_target': (3, VOID), 'fe_open_page': (1, VOID), 'win_open': (0, VOID), 'pal_bg_set_brightness': (2, VOID),
    'spr_res_is_compressed': (1, BOOL), 'spr_res_is_loaded': (1, BOOL), 'spr_res_load': (1, VOID), 'spr_res_free': (1, VOID),
    'piece_list_init': (1, VOID), 'feobj_add_piece': (3, None), 'spr_create': (1, SPRITE), 'spr_set_layer': (3, VOID),
    'spr_free': (1, VOID), 'mem_alloc': (2, lambda s: NEW), 'mem_free': (1, VOID), 'speech_box_create': (4, None),
    'speech_box_update': (3, BOOL), 'wipe_start_full': (2, VOID), 'wipe_update': (0, BOOL), 'counter_anim_update': (0, BOOL),
    'fe_cube_wipe_update': (0, BOOL), 'autosave_screen_update': (0, BOOL), 'counter_pay': (3, lambda s: NEW + 0x180),
    'counter_start': (2, VOID), 'counter_finish': (1, VOID), 'grand_prix_gold_check': (0, VOID), 'class_unlock': (1, VOID),
    'shop_list_build': (0, VOID), 'shop_row_create': (1, VOID), 'shop_scroll': (1, VOID), 'fe_item_draw': (1, VOID),
    'fe_item_draw2': (1, VOID), 'text_sprite_create_line': (3, None), 'piece_free_sprite': (1, VOID), 'piece_delete': (2, VOID),
    'piece_seq_once': (3, BOOL), 'piece_draw': (4, VOID), 'rand': (1, None), 'spr_anim_loop': (2, VOID), 'spr_set_pos': (4, VOID),
    'fe_bg_scroll_update': (0, VOID),
}


class Machine:
    def __init__(s, code=None):
        u = s.u = Uc(UC_ARCH_ARM, UC_MODE_THUMB)
        u.mem_map(0x08000000, 0x2000000); u.mem_map(0x02000000, 0x40000); u.mem_map(0x03000000, 0x8000)
        u.mem_write(0x08000000, ver.data)
        s.entry, s.cov = A(FUNC), set()
        if code:
            u.mem_write(HERE, code)
            s.entry = HERE
        for n in CALLS:
            u.hook_add(UC_HOOK_CODE, s.call, n, A(n), A(n))
        u.hook_add(UC_HOOK_MEM_INVALID, s.bad)
        u.hook_add(UC_HOOK_BLOCK, lambda u, a, z, d: s.cov.add(a), None, s.entry, s.entry + 0x1210)

    def bad(s, u, t, a, sz, v, d):
        s.log.append(('BAD ACCESS', hex(a)))
        return False

    def call(s, u, a, sz, n):
        count, result = CALLS[n]
        args = [u.reg_read(x) for x in ARGS[:count]]
        s.log.append((n,) + tuple(map(hex, args)))
        if n == 'unlock_flag_set':          # the real effect, is_unlocked reads it
            p = A('gSave') + 2 + (args[0] >> 3)
            u.mem_write(p, bytes([u.mem_read(p, 1)[0] | 1 << (args[0] & 7)]))
            x = 0xBAD0
        elif n == 'feobj_add_piece':
            u.mem_write(args[0], w(PIECE))
            x = PIECE
        elif n == 'speech_box_create':
            u.mem_write(args[0], w(DIALOG))
            x = 0xBAD0
        elif n == 'text_sprite_create_line':
            u.mem_write(A('gTextWidth'), struct.pack('<h', s.r.randrange(80)))
            x = SPRITE(s)
        elif n == 'rand':
            x = s.r.randrange(max(1, args[0]))
        else:
            x = result(s)
        u.reg_write(UC_ARM_REG_R0, x)
        for q in ARGS[1:]:
            u.reg_write(q, 0x0BADBAD0)
        u.reg_write(UC_ARM_REG_PC, u.reg_read(UC_ARM_REG_LR))

    def run(s, state, args, seed):
        u, s.r, s.log = s.u, random.Random(seed), []
        u.mem_write(0x02000000, bytes(0x40000))
        u.mem_write(0x03000000, equiv.s_iwram + bytes(0x8000 - len(equiv.s_iwram)))
        for a, b in state:
            u.mem_write(a, b)
        for q, v in zip(ARGS, args):
            u.reg_write(q, v)
        for q in range(UC_ARM_REG_R4, UC_ARM_REG_R4 + 8):
            u.reg_write(q, 0x1000 + q)
        u.reg_write(UC_ARM_REG_SP, STK); u.reg_write(UC_ARM_REG_LR, END | 1)
        try:
            u.emu_start(s.entry | 1, END, count=400000)
        except UcError as e:
            s.log.append(('ERROR', str(e)))
        if u.reg_read(UC_ARM_REG_PC) != END:
            s.log.append(('STOP',))
        s.log.append(('return', u.reg_read(UC_ARM_REG_R0), u.reg_read(UC_ARM_REG_SP) == STK))
        return bytes(u.mem_read(0x02000000, 0x40000)), bytes(u.mem_read(0x03000000, 0x7B00))


SPEECH = lambda k: ver.addr['gSpeeches'] + 8 * k
TEXTS = {struct.unpack_from('<2I', ver.data, SPEECH(k) - 0x08000000)[1]: SPEECH(k) for k in range(100)}
SPECIAL = [k for k in range(100) if struct.unpack_from('<I', ver.data, SPEECH(k) - 0x08000000 + 4)[0] in
           (0x9E, 0xA2, 0xA6, 0xAA, 0xAB, 0xB4, 0xBA, 0xC2, 0x98, 0x9B, 0xCB, 0xCE, 0xD0, 0xD3, 0xD7, 0xD9, 0xEF, 0xF1,
            0xFC, 0xFE, 0x107, 0x108)]


def state(seed):
    r = random.Random(seed * 7919 + 1)
    R, pick = r.randint, lambda *x: r.choice(x)
    fe = bytearray(0x2900)
    save = bytearray(r.getrandbits(8) for _ in range(0x300))
    mode = bytearray(0x104)
    p = lambda b, o, *v: b.__setitem__(slice(o, o + 4 * len(v)), w(*v))
    shop = r.random() < .45
    step = 5 if shop else pick(0, 0, 3, 5, 5, 5, 5, 5, 10, 11, 12, R(0, 14))
    k = pick(91, 92, 93, 94, 96, 99) if shop else pick(R(0, 99), pick(*SPECIAL))
    p(fe, 0xD8, R(0, 72), 0, R(0, 9), step)
    link = R(0, 3)
    for i in range(4):
        p(fe, O(0x114) + 4 * i, pick(0, 1, 2, 3, 4, 5, 5, 6, 7, 8))
    p(fe, O(0x148), R(0, 1)); fe[O(0x168):O(0x16A)] = struct.pack('<H', R(0, 65535)); p(fe, O(0x16C), 0x55)
    fe[O(0x27C):O(0x280)] = bytes((R(0, 1), R(0, 1), pick(0, 1, 2), 0)); fe[O(0x298)] = R(0, 255)
    p(fe, O(0x29C), NEW + 0x180); p(fe, 0x38C, BOX, NEW + 0x40)
    p(fe, 0x60C, R(0, 1))
    for o in range(0x5AC, 0x60C, 4):
        p(fe, o, R(0, 0xFF))
    p(fe, O(0x1028), PIECE, ver.addr['gBottlesTalkAnims'], R(-1, 40), SPEECH(k), R(0x64, 0x68) if PROTO else R(0x6B, 0x70), R(0, 240), R(0, 160),
      ver.addr['gJinjoTalkAnims'], R(1, 6))
    fe[O(0x2511)] = R(0, 1); wait = pick(0, 0, 0, 1, 2)
    if not PROTO:
        fe[0x2512] = wait
    for o in range(0x2514, 0x264C, 4):
        p(fe, O(o), R(0, 0xFF))
    count = pick(R(4, ITEMS), R(0, 3)); first = R(0, max(0, count - 4)); row = pick(0, 3, R(0, 3))
    fe[O(0x264C)] = row
    for i in range(ITEMS):
        p(fe, O(0x2650) + 12 * i, R(0, ITEMS - 1), pick(1, R(1, 999)), pick(0, 0, 0, 1))
    fe[O(0x274C):O(0x274C) + 4] = bytes((count, first)) + struct.pack('<H', R(0, 999))
    save[0x52:0x72] = bytes(6 if r.random() < pick(.95, 1) else R(0, 5) for _ in range(32))
    if r.random() < .5:
        save[0x52:0x72] = bytes([6]) * 32
    save[0x72:0x74] = struct.pack('<H', pick(R(0, 999), fe[O(0x274E)] | fe[O(0x274F)] << 8))
    for o in list(range(0x74, 0xF4, 4)) + list(range(0x154, 0x1D4, 4)):
        p(save, o, R(0, 20000))
    p(mode, 0xC, pick(3, R(0, 5)), R(0, 3), R(0, 3), R(0, 2), R(0, 3)); mode[0xDC] = link
    box = w(pick(0, 0, DIALOG) if shop else DIALOG, R(0, 9), R(0, 4), R(0, 9), -1)
    st = [(FE, bytes(fe)), (BOX, box), (DIALOG + 0x20, w(NEW + 0x60)), (NEW, bytes(r.getrandbits(8) for _ in range(0x40))),
          (PIECE, bytes(r.getrandbits(8) for _ in range(0x38))), (A('gSave'), bytes(save[:0x2F4])),
          (A('gGameMode'), bytes(mode)), (A('gFe'), w(FE)), (A('gCubeWipe'), w(pick(0, NEW + 0x300))), (A('gTextWidth'), b'\x30\0')]
    return st, (k, R(0, 72), pick(2, 3)), (step, k, link)


def main(src, n=300, seed0=0):
    a, b = Machine(), Machine(build(src, FUNC))
    bad = errors = 0
    for k in range(seed0, seed0 + n):
        st, args, info = state(k)
        ma, mb = a.run(st, args, k), b.run(st, args, k)
        errors += any(x[0] in ('BAD ACCESS', 'ERROR', 'STOP') for x in a.log)
        d = []
        if a.log != b.log:
            q = next((i for i, (x, y) in enumerate(zip(a.log, b.log)) if x != y), min(len(a.log), len(b.log)))
            d.append(('call %d' % q, a.log[q:q + 2], b.log[q:q + 2]))
        for x, y, base in ((ma[0], mb[0], 0x02000000), (ma[1], mb[1], 0x03000000)):
            d += [('%X' % (base + i), x[i:i + 4].hex(), y[i:i + 4].hex()) for i in range(0, len(x), 4) if x[i:i + 4] != y[i:i + 4]]
        if d:
            bad += 1
            if bad <= 8:
                print(k, 'step %d speech %d link %d' % info, d[:4])
    print('%s: %d of %d states differ, %d end in an error in the ROM; %d blocks of the ROM function reached' % (FUNC, bad, n, errors, len(a.cov)))
    return a


if __name__ == '__main__':
    a = sys.argv[1:]
    main(a[0] if a else os.path.join(os.path.dirname(os.path.dirname(P)), 'src', 'fe_big_title.c'), int(a[1]) if len(a) > 1 else 300, int(a[2]) if len(a) > 2 else 0)
