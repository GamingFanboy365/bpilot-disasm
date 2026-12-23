"""voxel.py function draft.c [runs] [seed]: drafts of voxel functions (all five match by now, see src/voxel_*.c) against the ROM of the voxel prototype, with the
machine, the report and the stand-ins of small.py. Compares the calls (in order, with their arguments), the result, the saved
registers and all of the memory; then lists the blocks and the sides of branches of the ROM function that no state reached."""
import sys, os, random, struct
P = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [P]
import equiv, small
from small import w, h, junk, put, VOID, WORD, S1, S2, S3, S4, LIST, STK
from unicorn.arm_const import *

ver = small.ver = equiv.ver = equiv.cbuild.Version('voxel')
iwram = bytearray(0x7000)
for g in ver.rom.segs:
    if g.name != 'rom':
        iwram[g.vma - 0x03000000:g.vma - 0x03000000 + g.rom_end - g.rom_start] = ver.data[g.rom_start:g.rom_end]
equiv.s_iwram = bytes(iwram)
A = lambda n: ver.addr[n] & ~1
SPR, RES, STR, FONT, GLYPHS, GFX, PARTS, SIZE = LIST, S1, S2, S3, S3 + 0x100, 0x02030000, S4, S4 + 0x800
SPRITES = 8                     # sprite -1 is what a failed creation gives
OBJ, DATA = 0x02026000, 0x02027000


def build(src, func):
    """equiv.build for the compiler and the addresses of the voxel version"""
    fs, _ = equiv.cbuild.build(ver, src)
    code, rel = fs[func]
    out, bad = equiv.cbuild.link(bytes(code), rel, equiv.HERE, ver.addr)
    assert not bad and not any(x[2] == '.rodata' for x in rel), bad
    return out


# stand-ins: (number of arguments, result and effect); those of 16 bits come back extended, as the callers rely on it
def text_measure(m, s, font):
    m.write(A('gTextWidth'), h(m.r.randint(-20, 400))); m.write(A('gTextHeight'), h(m.r.randint(0, 160)))
    m.write(A('gTextChars'), h(m.r.choice((0, 1, m.r.randrange(80), m.r.getrandbits(16)))))
    return 0xBAD0

def obj_create(m, *a):
    m.count += 1
    return OBJ + 0x200 * m.count

small.CALLS = {
    'font_get': (1, lambda m, *a: FONT), 'text_measure': (2, text_measure), 'text_find_sprite_size': (2, lambda m, *a: SIZE),
    'sprite_create_sized': (2, lambda m, *a: m.r.randrange(-1, SPRITES)), 'sprite_create_custom': (1, lambda m, *a: m.r.randrange(-1, SPRITES)),
    'sprite_set_layer': (3, VOID), 'sprite_get_tile_p': (1, lambda m, *a: m.r.randrange(-1, 0x400)), 'mem_fill32': (3, VOID),
    'text_align_x': (3, lambda m, *a: m.r.randint(-100, 240)), 'text_icon_place': (5, lambda m, *a: m.r.randrange(40)),
    'text_draw_char': (6, lambda m, *a: m.r.randrange(20)), 'text_create_per_char': (2, lambda m, *a: m.r.randrange(-1, SPRITES)),
    'sprite_res_build': (2, lambda m, *a: RES), 'tiles_for_size': (2, lambda m, *a: m.r.choice((1, 2, 4, 8, 64, m.r.getrandbits(32)))),
    'sprite_res_anim_ptr': (2, lambda m, *a: PARTS + 0x700), 'sprite_anim_frame_ptr': (2, lambda m, *a: PARTS + 0x704),
    'sprite_frame_parts_ptr': (2, lambda m, *a: PARTS), 'sprite_part_set': (5, VOID), 'asset_get_ptr': (2, lambda m, *a: GFX), 'CpuSet': (3, VOID),
    'sprite_res_get': (1, lambda m, *a: RES), 'sprite_pool_pop': (0, lambda m, *a: 0 if m.r.random() < .1 else SPR),
    'pal_obj_ref': (1, lambda m, *a: m.r.choice((-1, m.r.randrange(16), m.r.randrange(16)))), 'objtile_free': (2, VOID), 'sprite_pool_push': (1, VOID),
    'obj_layout_find_id': (1, lambda m, *a: S1 + 0x10 * m.r.randrange(8)), 'link_player_count': (0, lambda m, *a: m.r.randrange(5)),
    'obj_create': (5, obj_create), 'obj_add_collider': (2, VOID), 'camera_set_target': (1, VOID), 'camera_set_mode2': (1, VOID),
    'camera_start': (1, VOID), 'race_positions_update': (0, VOID),
}


# states: (memory, arguments)
def sprites(r):
    return [(SPR - 0x34, junk(r, 0x34 * (SPRITES + 1))), (A('gSprites'), w(SPR)), (A('gTextWidth'), junk(r, 2)), (A('gTextHeight'), junk(r, 2))] + \
        [(SPR + 0x34 * k + 0x10, h(r.randrange(0x3C0))) for k in range(-1, SPRITES)]

def text(r):
    """A string that ends with 0 or a page; button symbols, spaces and lines among the letters"""
    one = lambda: r.choice((10, 32, r.randrange(1, 32), r.randrange(32, 127), r.randrange(32, 127), r.randrange(32, 256)))
    s = bytearray(one() for _ in range(r.choice((0, 1, 2, 5, r.randrange(40)))))
    if s and r.random() < .3:
        s[r.randrange(len(s))] = 12
    return (STR, bytes(s) + b'\0')

def font(r):
    if r.random() < .1:         # negative sizes: no font has them, but the code divides with a sign
        return [(FONT, h(*[r.randint(-40, 40) for _ in range(4)]) + junk(r, 12) + w(GLYPHS)), (GLYPHS, junk(r, 4 * 224))]
    f = h(r.choice((8, 16, 24, r.randrange(1, 40))), r.randrange(4, 33), r.choice((8, 16, 24, 32)), r.randrange(0, 9), r.randrange(-8, 8), r.randrange(-8, 8),
          r.randrange(1, 9), r.randrange(8), r.randrange(-1, 256), 0) + w(GLYPHS)
    return [(FONT, f), (GLYPHS, junk(r, 4 * 224))]

def text_create(r):
    size = h(*[r.choice((8, 16, 32, 64)) for _ in range(2)], r.getrandbits(16), r.randrange(0x10F), r.choice((r.randrange(0x4000), r.getrandbits(16))), r.getrandbits(16), r.getrandbits(16), 4)
    return sprites(r) + font(r) + [text(r), (SIZE, size)], (STR, r.choice((0, 0, 0, 0x1000)) | r.getrandbits(32) & ~0x1000)

def text_create_per_char(r):
    glyphs = b''.join(h(r.choice((r.randrange(64), r.randrange(64), r.getrandbits(16)))) + bytes((r.getrandbits(8), 0)) for _ in range(224))
    return sprites(r) + font(r) + [text(r), (GLYPHS, glyphs), (RES, junk(r, 0x40)), (GFX, junk(r, 0x100))], (STR, r.getrandbits(32))

def glyph_blit(r):
    size = [r.choice((8, 16, 32, 64)), r.choice((8, 16, 32, 64)), r.getrandbits(16), 0, 0, 0, 0, r.choice((1, 1, 2, 4))]
    x, y = r.choice((r.randrange(0, 200), r.randrange(-8, 0), r.randrange(8))), r.choice((r.randrange(0, 90), r.randrange(-8, 0), r.randrange(8)))
    if size[0] == 8:
        x = r.randrange(-8, 1)      # with 8 pixels the loop over the pieces would never end
    up = lambda v: r.getrandbits(16) << 16 | v & 0xffff
    vram = random.Random(r.random()).randbytes(0x20000)
    return [(SPR, junk(r, 0x34)), (SPR + 0x10, h(r.randrange(0x100))), (S1, junk(r, 0x100)), (SIZE, h(*size)), (0x06000000, vram)], \
        (S1, up(x), up(y), up(r.choice((8, 16, r.randrange(1, 33), 0, -3))), SPR, SIZE)

def players_create(r):
    st = [(A('gGameMode'), junk(r, 0x10C)), (A('gGameMode'), w(r.choice((1, 2, 4, 8)))), (A('gGameMode') + 0xE6, h(r.choice((0, 1, 2, 4, 8, 8, r.randrange(9))))),
          (A('gPlayerInit'), junk(r, 0x10)), (A('gLinkActive'), bytes((r.choice((0, 0, 1, 255)),))), (A('gLocalPlayer'), bytes((r.randrange(9),))),
          (S1, junk(r, 0x80)), (A('gSaveData') + 0x30, b''.join(w(r.choice((0, 1, r.getrandbits(32)))) for _ in range(5)))]
    for k in range(8):
        st.append((A('gGameMode') + 0x30 + 0x10 * k, bytes((r.randrange(9), r.randrange(3)))))
    st += [(OBJ + 0x200 * k + 0x50, w(DATA + 0x100 * k)) for k in range(9)]
    return st, ()

def sprite_create_no_tiles_p(r):
    return [(SPR, junk(r, 0x34)), (RES, junk(r, 0x10)), (A('gObjPriority'), w(r.choice((r.randrange(4), r.getrandbits(32))))), (A('gSpritesInUse'), junk(r, 4))], \
        (r.choice((r.randrange(0x10F), -1, r.getrandbits(32), r.getrandbits(16) << 16 | 0x8000)), r.choice((-1, r.randrange(0x400), r.getrandbits(32))))

small.STATES = {f.__name__: f for f in (text_create, text_create_per_char, glyph_blit, players_create, sprite_create_no_tiles_p)}
small.RESULT = {'text_create', 'text_create_per_char', 'sprite_create_no_tiles_p'}
small.build = build


class Machine(small.Machine):
    def __init__(s, func, code=None):
        small.CALLS.pop(func, None)
        super().__init__(func, code)

    def call(s, u, a, sz, d):
        """As in small.py, but writes down the arguments on the stack too"""
        n, count, f = d
        args = [u.reg_read(x) for x in small.ARGS[:count]]
        if count > 4:
            args += struct.unpack('<%dI' % (count - 4), u.mem_read(u.reg_read(UC_ARM_REG_SP), 4 * (count - 4)))
        s.log.append((n,) + tuple('stack' if STK - 0x300 <= x < STK else hex(x) for x in args))
        u.reg_write(UC_ARM_REG_R0, f(s, *args) & 0xffffffff)
        for q in small.ARGS[1:]:
            u.reg_write(q, 0x0BADBAD0)
        u.reg_write(UC_ARM_REG_PC, u.reg_read(UC_ARM_REG_LR))

small.Machine = Machine


if __name__ == '__main__':
    a = sys.argv[1:]
    small.main(a[0], a[1], int(a[2]) if len(a) > 2 else 300, int(a[3]) if len(a) > 3 else 0)
