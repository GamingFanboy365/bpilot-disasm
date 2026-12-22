"""race_small.py function draft.c [runs] [seed]: camera_chase, init_start_pos or racer_pal_pulse_update, the draft against
the ROM, on random states of the racers and the camera"""
import os,sys
import equiv
from equiv import *
SIZE={'camera_chase':668,'init_start_pos':588,'racer_pal_pulse_update':344}
RACERS,DATA,CAM,CAMD,LEVEL,START=0x0203A000,0x0203A800,0x0203C000,0x0203C100,0x0203C200,0x0203C300
equiv.NARG.update({'ghost_exists':0,'obj_free':1})
_stub=equiv.M.stub
def stub(s,u,a,sz,d):
    n=s.stubs[a]; _stub(s,u,a,sz,d)
    if n=='ghost_exists': u.reg_write(UC_ARM_REG_R0,s.r.randrange(2))
equiv.M.stub=stub
def camera_chase(r,ix,ai):
    R=lambda a,b:r.randint(a,b); pick=lambda *x:r.choice(x)
    o=bytearray(0xA4); o[2]=pick(1,1,1,1,0x32,0x35,2); o[0x24:0x30]=w(R(0,0x60000),R(-0x1000,0x10000),R(0,0x60000)); o[0xA0:]=w(DATA)
    z=bytearray(r.getrandbits(8) for _ in range(0xA0)); z[0:4]=w(r.getrandbits(23)|pick(0,1<<23)|r.getrandbits(8)<<24)
    z[0x28:0x38]=w(R(-0x3000,0x3000),pick(0,R(0,0x10000),R(-0x8000,0x18000)),pick(R(-6000,6000),R(-2000,2000)),R(-0x1000,0x10000)); z[0x3C:0x48]=w(*[R(0,0x60000) for _ in range(3)])
    c=bytearray(0xA4); c[0x24:0x30]=w(*[R(0,0x60000) for _ in range(3)]); c[0x54:0x5A]=h(R(-0x4000,0x4000),R(0,65535),0); c[0xA0:]=w(CAMD)
    return [(RACERS,bytes(o)),(DATA,bytes(z)),(CAM,bytes(c)),(CAMD,w(pick(0,R(-0x9000,0x9000),R(-40,40)),0,0,0)),(A('gCamPitch'),w(pick(0x34C,R(-3000,3000)))),(A('gCamDistance'),w(pick(0xD00,R(0,0x3000))))]
def init_start_pos(r,ix,ai):
    R=lambda a,b:r.randint(a,b); pick=lambda *x:r.choice(x)
    o=bytearray(0xA4); o[0x24:0x30]=w(*[R(0,0x60000) for _ in range(3)]); o[0x9C:0xA0]=w(LEVEL)
    place=pick(0,1,2,3,R(0,7)); order=list(range(8)); r.shuffle(order); gs=A('gGameSetup')
    proto=os.environ.get('VERSION')=='proto'     # there: the racer of each place, and other offsets
    st=[(OBJ,bytes(o)),(LEVEL+0xC,w(START)),(START,bytes((0,place,R(0,255),0))+w(pick(0,0,1,1,2))),(gs,h(pick(0,1,1,1,2,3,3,4,6),pick(0,0,1,1,2))),
        (gs+(0x3A if proto else 0x16),bytes(order)),(gs+(0x84 if proto else 0x22),h(pick(8,8,4,2))),(A('gRacePlayerCount'),w(R(1,4)))]
    if r.random()<.5:
        if proto: order.remove(0); order.insert(place,0); st[4]=(gs+0x3A,bytes(order))
        else: order.remove(place); st[4]=(gs+0x16,bytes([place]+order))     # the player's own place, needed for the ghost
    st.append((A('gRacerObjects'),w(*[RACERS+0x100*k for k in range(8)])))
    for k in range(8): st+=[(RACERS+0x100*k+0xA0,w(DATA+0x100*k)),(DATA+0x100*k,bytes(r.getrandbits(8) for _ in range(0xA0)))]
    return st
def racer_pal_pulse_update(r,ix,ai):
    R=lambda a,b:r.randint(a,b); pick=lambda *x:r.choice(x)
    # (at a time of 0 or 1 both divide by zero, that is left out)
    b=w(pick(0,0,R(-0x4000,0x20000)),pick(0,R(0,0x3FFFFFF)),pick(0x100000,R(-0x100000,0x400000),R(0,0x3000000)))+b''.join(h(*[R(0,0x7FFF) for _ in range(3)],*[R(-0x7FFF,0x7FFF) for _ in range(3)]) for _ in range(16))
    return [(A('gRacerPulse')+0xEC*ix,b),(INFO+0x5E,h(pick(R(2,119),R(2,119),R(118,121),R(120,900)))),(OBJ+0x5A,h(R(0,255)))]
FUNCS={'camera_chase':(camera_chase,lambda racer:(CAM,RACERS)),'init_start_pos':(init_start_pos,lambda racer:(OBJ,)),'racer_pal_pulse_update':(racer_pal_pulse_update,lambda racer:(OBJ,))}
if __name__=='__main__':
    func=sys.argv[1]; extra,args=FUNCS[func]; seen=set(); cov=equiv.coverage
    def coverage(m):
        cov(m); m.u.hook_add(UC_HOOK_CODE,lambda u,a,z,d:seen.add(a),begin=m.entry,end=m.entry+SIZE[func]-1)
    equiv.coverage=coverage
    equiv.main(sys.argv[2],func,int(sys.argv[3]) if len(sys.argv)>3 else 300,int(sys.argv[4]) if len(sys.argv)>4 else 0,args,extra)
    print('%d instructions of the ROM function run'%len(seen))
    if len(sys.argv)>5: open(sys.argv[5],'w').write('\n'.join('%x'%(x-A(func)) for x in sorted(seen)))
