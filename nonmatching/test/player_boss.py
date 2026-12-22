"""player_boss.py draft.c [runs] [seed]: act_player_boss, the draft against the ROM, on random states of the plane, its path, the keys and the gates"""
import sys,struct
import equiv
from equiv import *
FUNC='act_player_boss'; SIZE=8360
equiv.NARG.update({'player_boss_choose_next_node':3,'weaponbossManager':1,'gamesfx_play_cb':9,'gamesfx_release':1})
BOSS=A('gPlayerBossAi'); MARK,MARKD=0x0203B000,0x0203C200
_stub=equiv.M.stub
def stub(s,u,a,sz,d):
    n=s.stubs[a]; _stub(s,u,a,sz,d)
    if n=='player_boss_choose_next_node': u.reg_write(UC_ARM_REG_R0,s.r.randrange(8))
    elif n.startswith('gamesfx_play'): u.reg_write(UC_ARM_REG_R0,s.r.choice((5,5,0xffffffff)))
equiv.M.stub=stub
_state=equiv.state
def state(func,seed):
    st,racer,ai,r,ix=_state(func,seed); return st,racer,BOSS,r,ix     # differences are then given by the offset in gPlayerBossAi
equiv.state=state
def extra(r,ix,ai):
    R=lambda a,b:r.randint(a,b); pick=lambda *x:r.choice(x)
    b=bytearray(0x208); info=bytearray(equiv.lasti); obj=bytearray(equiv.last)
    def p(o,*v): b[o:o+4*len(v)]=w(*v)
    ci=struct.unpack_from('<29i',ver.data,struct.unpack_from('<I',ver.data,ver.addr['gCharInfo']-0x8000000+4*R(0,8))[0]-0x8000000)
    maxY,minY=ci[0x3C//4],ci[0x40//4]
    edge=lambda:pick(minY,minY+500,maxY+500,maxY+1000)+pick(0,R(-3,3),R(-200,200))
    y=pick(edge(),edge(),R(minY,maxY+1000),R(minY,maxY+1000),R(-3300,minY)); hit=pick(0,0,0,1)
    pos=[R(0,0x60000),y+pick(0,R(-300,300)),R(0,0x60000)]
    phase=pick(0,1,2,2)
    if hit: pos[1]=pick(R(-2600,-1500),R(minY-600,minY+900)) if phase else R(-2600,maxY)
    obj[0x24:0x3C]=w(*pos,pos[0]+R(-900,900),pos[1]+R(-300,300),pos[2]+R(-900,900)); obj[0x4C:0x50]=w(pick(0,R(-400,400),R(-60,60)))
    fl=0
    for bit,pr in ((1,.1),(4,.2),(5,.2),(7,.1),(8,.1),(11,.3),(12,.3),(16,.4),(17,.2),(20,.3),(21,.4),(23,.1),(26,.25)): fl|=(r.random()<pr)<<bit
    state=pick(-1,0,1,1,1,3,3,3,2,4,4) if r.random()<.97 else pick(5,6)
    info[0:4]=w(fl); info[8:12]=w(state); info[0x20:0x28]=w(R(0,0xffff),R(0,0xffff)); info[0x5E:0x60]=h(pick(0,1,2,3,R(0,300))); info[0x68:0x6A]=h(pick(0,1,2,3,R(0,30)))
    info[0x62:0x66]=h(R(0,7),pick(0,1,2,3,R(0,30))); info[0x6A:0x6C]=h(pick(0,0,R(1,11)))
    small=lambda n,m:pick(0,R(-n,n),R(-m,m)); ang=lambda:small(0x3000,0x200)
    p(0,ang(),ang(),R(0,65535),ang(),pick(0x10000,R(0,0x14000)),small(400,40),0,pick(0,R(0,400)),pick(R(0,0xFFF),R(0xD00,0xFFF)),R(0,7))
    sp=pick(0x100,0x1000,0x9000)
    for q in range(4): p(0x28+4*q,pos[0]+R(-sp,sp)); p(0x38+4*q,pos[1]+R(-sp,sp)); p(0x48+4*q,pos[2]+R(-sp,sp))
    p(0x58,R(0,3),pos[0]+R(-900,900),y,pos[2]+R(-900,900),pos[0]+R(-900,900),y,pos[2]+R(-900,900),pick(0,R(-4000,4000),pick(-3990,3990)))
    bt=pick(0,R(-0x2800,0x2800)); p(0x7C,small(0x900,0x40),pick(bt,ang()),pick(0,1,2,3),bt,small(0x1000,0x80),pick(0x40,0x80))
    p(0x94,small(0x900,0x40),pick(ang(),R(-0x40,0x40)),0,ang(),small(0x900,0x40),pick(ang(),0x1800,-0x1800,R(-0x40,0x40)))
    p(0xB4,pick(0,R(-0x18000,0x18000),R(-0x18000,0x18000),0x18000,-0x18000,0xFFFF,-0xFFFF),pick(0,0,0,1,-1),0,maxY,minY)
    roll=pick(-1,1); p(0xC8,pick(0,1),pick(0x80,R(1,0x200))*pick(roll,roll,-roll),pick(0,R(0,0x2000))*pick(roll,roll,-roll),small(200,18),pick(0,R(0,0x10000),R(0x7000,0x8100),R(0xE000,0x10000))*roll)
    p(0xDC,hit,phase,small(0x3000,0x100),pick(-5,10,R(-40,10)),pick(R(-250,0),R(-20,200),0),pick(-1,R(0,7)))
    vs=pick(0,0x400,-0x400); p(0xF4,vs,pick(0,0x400,0x7C00,0x8000,R(0,0x8000)),ang(),pick(0x5C8,R(0,0x5C8)),pick(-7,7,0),pick(0,2,0x3E,0x40,R(0,0x40)),R(-3000,3000),pick(0,2,0x3E,0x40,R(0,0x40)),pick(1,-1,0),R(0,300),R(0,300),R(0,0x20000),R(0,127),pick(1,2,3,4,5,6,7,8,0))
    p(0x12C,small(0x3000,0x100),pick(0,78,79,80,81,R(0,79)),pick(-1,0),pick(0,R(-300,10)),ang(),*[small(0x2000,20) for _ in range(6)],pick(0,1))
    p(0x160,*[ci[k] for k in (0x44//4,0x50//4,0x48//4,0x54//4,0x4C//4,0x58//4)]); p(0x174,0,0)
    p(0x160,pick(100,R(20,300)),0,pick(2,4,8,R(1,20)),0,pick(1,2,4,8,R(1,20)),pick(0,0,1),pick(0,0,1),R(50,0x600),R(4,64),R(4,64)); p(0x188,0,0,0,127,R(20,127),R(0,1),R(0,7),R(0,7),R(0,7),2*R(0,10),*[MARK+0x100*(k%8) for k in range(22)])
    if r.random()<.25: b[0x60:0x64]=w(-3000+R(-300,300)); b[0x6C:0x70]=b[0x60:0x64]
    gate=R(0,7)
    nodes=bytearray(NODE*8)
    for q in range(8):
        nx,nz=R(-256,256),R(-256,256); o=q*NODE
        for k in range(0,NODE-3,2): nodes[o+k:o+k+2]=h(R(0,1500))
        nodes[o+NX:o+NX+2]=h(nx); nodes[o+NX+2:o+NX+4]=h(nz); nodes[o+DIST:o+DIST+4]=w(-((pos[0]*nx>>8)+(pos[2]*nz>>8))+R(-900,900)); nodes[o+0x28]=q==gate or r.random()<.5; nodes[o+0x29]=r.random()<.4; nodes[o+0x2A]=R(0,1)
    st=[(OBJ,bytes(obj)),(INFO,bytes(info)),(BOSS,bytes(b)),(NODES,bytes(nodes)),(A('gBossPathNodes'),w(NODES)),(A('gRaceFlags'),w(R(0,3))),(A('gRaceTicks'),w(R(0,7)))]
    keys=0
    for bit in range(10): keys|=(r.random()<.35)<<bit
    st+=[(A('gPlayerKeysHeld')+2*ix,h(keys)),(A('gPlayerKeysPressed')+2*ix,h(keys&r.getrandbits(10)))]
    for q in range(8): m=bytearray(0xA4); m[0xA0:]=w(MARKD+0x40*q); st+=[(MARK+0x100*q,bytes(m)),(MARKD+0x40*q,w(0,0,R(0,1),R(0,1)))]
    return st
NODE,NX,DIST=0x2C,0x1C,0x20
if __name__=='__main__':
    seen=set(); cov=equiv.coverage
    def coverage(m):
        cov(m); m.u.hook_add(UC_HOOK_CODE,lambda u,a,z,d:seen.add(a),begin=m.entry,end=m.entry+SIZE)
    equiv.coverage=coverage
    equiv.main(sys.argv[1],FUNC,int(sys.argv[2]) if len(sys.argv)>2 else 300,int(sys.argv[3]) if len(sys.argv)>3 else 0,lambda racer:(OBJ,),extra)
    print('%d instructions of the ROM function run'%len(seen))
    if len(sys.argv)>4: open(sys.argv[4],'w').write('\n'.join('%x'%(a-A(FUNC)) for a in sorted(seen)))
