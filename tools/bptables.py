#!/usr/bin/env python3
"""
Shared access to Banjo-Pilot's data tables, for every build (usa, eur, proto)
and for Diddy Kong Pilot 2003 (dkp2003), which has the same layouts.

  load(version) -> Rom    baserom_<version>.gba of the repository root
                          (override the directory with BP_ROMS=<dir>)

Table addresses are below; the counts are where the entries stop being valid.
"""
import os, struct

BASE = 0x08000000
TOP = os.environ.get('BP_ROMS') or os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# sprites: {gfx, palette, anim scripts, type} x 16 bytes; classes: {init, act,
# react, free}; levels: 0x94-byte headers; courses: 0x1C-byte records;
# songs: pointers to {tracks, division, track list, program map, instruments}
TABLES = {
    'usa':     dict(sprites=0x0828E0F0, classes=0x0828ED60, levels=0x0828F5BC, courses=0x08059A4C,
                    chars=0x0871461C, songs=0x08B46E6C, nsprites=199, nlevels=30, ncourses=45, nsongs=34),
    'eur':     dict(sprites=0x0828ECC0, classes=0x0828F930, levels=0x0829018C, courses=0x08059D70,
                    chars=0x087149DC, songs=0x08B4722C, nsprites=199, nlevels=30, ncourses=45, nsongs=34),
    'proto':   dict(sprites=0x082898E0, classes=0x0828A400, levels=0x0828AC18, courses=0x080578C0,
                    chars=0x086EF79C, songs=0x08AC0190, nsprites=178, nlevels=30, ncourses=45, nsongs=31),
    'dkp2003': dict(sprites=0x08713650, classes=0x08713FD0, levels=0x087146C0, courses=0x08051D40,
                    chars=0x0884DF24, songs=0x088506A8, nsprites=152, nlevels=34, ncourses=48, nsongs=28),
}
LEVEL_SIZE = 0x94
FIELDS = {0x00: 'palette', 0x04: 'bg_a', 0x08: 'bg_b', 0x0C: 'bg_c', 0x10: 'bg_d', 0x14: 'ground',
          0x1C: 'horizon_a', 0x20: 'horizon_b', 0x24: 'horizon_c', 0x34: 'objects', 0x38: 'ai_path',
          0x3C: 'ai_path_rev', 0x40: 'hits', 0x44: 'edges_in', 0x48: 'edges_out', 0x4C: 'edges_in_rev',
          0x50: 'edges_out_rev', 0x54: 'flyby', 0x58: 'flyby_rev', 0x5C: 'checkpoints',
          0x60: 'checkpoints_rev', 0x64: 'camera', 0x68: 'camera_rev', 0x6C: 'autopilot',
          0x70: 'autopilot_rev'}


class Rom:
    def __init__(self, version):
        self.version = version
        self.d = open(os.path.join(TOP, 'baserom_%s.gba' % version), 'rb').read()
        self.t = TABLES[version]

    def u16(self, a):
        return struct.unpack_from('<H', self.d, a - BASE)[0]

    def u32(self, a):
        return struct.unpack_from('<I', self.d, a - BASE)[0]

    def words(self, a, n):
        return struct.unpack_from('<%dI' % n, self.d, a - BASE)

    def isptr(self, v):
        return BASE <= v < BASE + len(self.d)

    def sprite(self, i):
        """-> (gfx, palette, anims, type)"""
        return self.words(self.t['sprites'] + 16 * i, 4)

    def level(self, i):
        """-> dict field offset -> word"""
        return {4 * k: w for k, w in enumerate(self.words(self.t['levels'] + LEVEL_SIZE * i, 37))}

    def objects(self, i):
        """Level i's objects: (x, y, z, classinfo address), signed coordinates."""
        a, out = self.level(i)[0x34], []
        while self.isptr(a) and self.isptr(self.u32(a + 12)):
            out.append(struct.unpack_from('<3iI', self.d, a - BASE))
            a += 16
        return out


def load(version):
    return Rom(version)
