"""red_zinger.py draft.c [runs] [seed]: act_red_zinger, the draft against the ROM, on random states of the zinger, its target and the listener"""
import sys,struct
import equiv
from equiv import *
FUNC='act_red_zinger'; SIZE=2276
equiv.NARG.update({'destroy_red_zinger':2,'gamesfx_play_cb':9,'player_hit_spin':4,'comp_hit':3,'boss_take_hit':3,'voice_hit_victim':2,
 'voice_hit_attacker':2,'racer_take_damage':2,'obj_free':1,'spr_set_shadow_size':1})
TARGETS,DATA=0x0203A000,0x0203A800     # four planes, 0x100 apart
_stub=equiv.M.stub
def stub(s,u,a,sz,d):
    n=s.stubs[a]; _stub(s,u,a,sz,d)
    if n=='destroy_red_zinger': u.mem_write(INFO,w(3))
    elif n in('player_hit_spin','comp_hit','boss_take_hit'): u.reg_write(UC_ARM_REG_R0,s.r.randrange(2))
    elif n=='gamesfx_play_cb': u.reg_write(UC_ARM_REG_R0,s.r.choice((5,0xffffffff)))
equiv.M.stub=stub
def extra(r,ix,ai):
    R=lambda a,b:r.randint(a,b); pick=lambda *x:r.choice(x)
    obj=bytearray(equiv.last); pos=[R(0,0x60000),pick(R(0,0x8000),R(-600,600)),R(0,0x60000)]
    obj[0x24:0x48]=w(*pos,*[x+R(-900,900) for x in pos],*[R(-1500,1500) for _ in range(3)]); obj[0x54:0x5C]=h(R(-0x3000,0x3000),R(0,65535),0,R(0,31))
    speed=pick(R(0,0x900),0x708); z=bytearray(0xA0); id_=R(0,3)
    z[0:0x38]=w(pick(0,0,1,1,1,2,2,3),pick(0,1,2,R(3,20),R(20,150)),R(0,3),R(0,3),speed,pick(0x708,0x825,0x62C),pick(4,10,14),R(0,0x1000),5,pick(-1,5),-1,5,R(0,0x20000),id_)
    st=[(OBJ,bytes(obj)),(INFO,bytes(z)),(A('gRacerObjects'),w(*[TARGETS+0x100*k for k in range(4)])),(A('gRedZingerBuzzOwner'),w(pick(-1,-1,id_,R(0,3)))),(A('gLocalPlayerIndex'),w(R(0,3))),
        (A('gAreaMinX'),w(-0x8000)),(A('gAreaSizeX'),w(0x70000)),(A('gAreaMinZ'),w(-0x8000)),(A('gAreaSizeZ'),w(0x70000)),
        (A('gGameSetup'),h(pick(0,1,2,3,3,6,6),pick(7,7,7,6)))]
    for k in range(4):
        t=bytearray(0xA4); d=pick(300,3000,0x8000,0x40000); q=[x+R(-d,d) for x in pos]
        t[2]=pick(1,1,2,0x32,0x35); t[0x24:0x48]=w(*q,*[x+R(-1500,1500) for x in q],*[R(-1500,1500) for _ in range(3)]); t[0x54:0x5A]=h(R(-0x3000,0x3000),R(0,65535),0)
        t[0x64:0x6C]=w(pick(0xffffffff,r.getrandbits(32)),pick(0xffffffff,r.getrandbits(32))); t[0xA0:0xA4]=w(DATA+0x100*k); st.append((TARGETS+0x100*k,bytes(t)))
        fl=0
        for bit,pr in ((10,.8),(12,.15),(14,.4),(22,.2),(24,.2),(7,.2)): fl|=(r.random()<pr)<<bit
        st.append((DATA+0x100*k,w(fl,k,R(0,4))))
    for k in range(32): st.append((A('gSprites')+24*k,h(0,0,0,0,R(0,31)|pick(0,0x8000),R(8,200),0,0)))
    for k in range(32): st.append((A('gAnims')+32*k+0x18,w(R(0,3))))
    return st
if __name__=='__main__':
    seen=set(); cov=equiv.coverage
    def coverage(m):
        cov(m); m.u.hook_add(UC_HOOK_CODE,lambda u,a,z,d:seen.add(a),begin=m.entry,end=m.entry+SIZE)
    equiv.coverage=coverage
    equiv.main(sys.argv[1],FUNC,int(sys.argv[2]) if len(sys.argv)>2 else 300,int(sys.argv[3]) if len(sys.argv)>3 else 0,lambda racer:(OBJ,),extra)
    print('%d instructions of the ROM function run'%len(seen))
    if len(sys.argv)>4: open(sys.argv[4],'w').write('\n'.join('%x'%(a-A(FUNC)) for a in sorted(seen)))
