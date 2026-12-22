"""equiv.py draft.c function [runs] [seed]: runs the draft and the ROM's function on the same random states in unicorn
and compares the calls they make and all of the memory afterwards"""
import sys,os,random,struct,tempfile,subprocess,collections
P=os.path.dirname(os.path.abspath(__file__))
T=os.path.dirname(os.path.dirname(P))
sys.path[:0]=[T+'/tools',P]
import cbuild
from unicorn import *
from unicorn.arm_const import *
VERSION=os.environ.get('VERSION','usa')       # VERSION=proto python3 speech.py ...
ver=cbuild.Version(VERSION)
A=lambda n:ver.addr[n]&~1
HERE=0x08200000
OBJ,INFO,PAD,PART,NEW,NEWD,STK=0x0203E000,0x0203E100,0x0203E200,0x0203E400,0x0203F000,0x0203F100,0x03007E00
RAND=random.Random()
NARG={'gamesfx_play':6,'gamesfx_play_at':9,'gamesfx_play_voice':3,'music_jingle_set_timer':1,'obj_new':1,'obj_initialise':2,'gamesfx_stop':1,
 'rng_a_u16':0,'rng_b_u16':0,'particle_new_reserved':0,'racer_item_level':1,'hits_floor_type':2,'planePlayer':3,
 'ai_choose_next_node':3,'ai_pick_gate_fraction':3,'ai_pick_gate_height':3,'comp_engine_sound':2,'racer_pal_pulse_update':1,'racer_flash_update':1,
 'racer_setup_sprite':1,'racer_restore_palette':1,'racer_pal_pulse_end':1,'weaponManager':1,'obj_update_sweep_box':1}
RET={'gamesfx_play':1,'gamesfx_play_at':1,'comp_engine_sound':0}
class M:
    def __init__(s,code=None,func=None):
        u=s.u=Uc(UC_ARCH_ARM,UC_MODE_ARM|UC_MODE_THUMB); s.log=[]; s.func=func
        u.mem_map(0x08000000,0x1000000); u.mem_map(0x02000000,0x40000); u.mem_map(0x03000000,0x8000); u.mem_map(0x04000000,0x1000)
        u.mem_write(0x08000000, ver.data[:0x1000000]); s.entry=A(func)
        if code: u.mem_write(HERE,code); s.entry=HERE
        s.stubs={A(n):n for n in NARG if n in ver.addr and n!=func}
        for a in s.stubs: u.hook_add(UC_HOOK_CODE,s.stub,begin=a,end=a)
        u.hook_add(UC_HOOK_MEM_INVALID,s.bad)
    def bad(s,u,t,a,sz,v,d): s.log.append(('BAD ACCESS',hex(a))); return False
    def stub(s,u,a,sz,d):
        n=s.stubs[a]; k=NARG[n]
        r=[u.reg_read(x) for x in(UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3)][:k]
        if k>4: r+=struct.unpack('<%dI'%(k-4),u.mem_read(u.reg_read(UC_ARM_REG_SP),4*(k-4)))
        s.log.append((n,)+tuple(r)); x=0
        if n in('rng_a_u16','rng_b_u16'): x=s.r.randrange(65536)
        elif n=='particle_new_reserved': s.np+=1; x=PART+32*s.np if s.r.random()<.9 else 0
        elif n=='racer_item_level': x=s.lv
        elif n=='hits_floor_type':
            x=s.fl; 
        elif n=='obj_new': x=NEW
        elif n=='ai_choose_next_node': x=s.r.randrange(8)
        elif n in('ai_pick_gate_fraction','ai_pick_gate_height'): x=s.r.randrange(65536)
        u.reg_write(UC_ARM_REG_R0,x)
        for q in(UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3): u.reg_write(q,0x0BADBAD0)
        lr=u.reg_read(UC_ARM_REG_LR); u.reg_write(UC_ARM_REG_PC,lr)
    def run(s,st,args,seed):
        u=s.u; s.r=random.Random(seed); s.np=-1; s.lv=s.r.randrange(8); s.fl=s.r.choice((0,0,s.r.randrange(256))); s.log=[]
        u.mem_write(0x02000000,bytes(0x40000)); u.mem_write(0x03000000,s_iwram+bytes(0x8000-len(s_iwram)))
        for a,b in st: u.mem_write(a,b)
        for q,v in zip((UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3),args): u.reg_write(q,v)
        u.reg_write(UC_ARM_REG_CPSR,0x3f); u.reg_write(UC_ARM_REG_SP,STK); u.reg_write(UC_ARM_REG_LR,0x0827FFF1)
        try: u.emu_start(s.entry|1,0x0827FFF0,count=400000)
        except UcError as e: s.log.append(('ERROR',str(e)))
        if u.reg_read(UC_ARM_REG_PC)!=0x0827FFF0: s.log.append(('STOP',))
        return bytes(u.mem_read(0x02000000,0x40000)),bytes(u.mem_read(0x03000000,0x7400))
iw=bytearray(0x7000)
for g in ver.rom.segs:
    if g.name in('iwram','irq'): iw[g.vma-0x03000000:g.vma-0x03000000+g.rom_end-g.rom_start]=ver.data[g.rom_start:g.rom_end]
s_iwram=bytes(iw)
def build(src,func):
    with tempfile.TemporaryDirectory() as t:
        cbuild.compile_c(src,VERSION,t+'/a.s'); cbuild.assemble(t+'/a.s',t+'/a.o')
        code,rel=cbuild.functions(t+'/a.o')[func]
    blob=bytearray(code+bytes(-len(code)%4)); rr=[]
    for r in rel:
        if r[2]=='.rodata':
            struct.pack_into('<I',blob,r[0],HERE+len(blob)); blob+=struct.pack('<%dI'%len(r[3]),*[HERE+x for x in r[3]])
        else: rr.append(r)
    out,bad=cbuild.link(bytes(blob),rr,HERE,ver.addr)
    assert not bad,bad
    return out

NODES,POINTS=0x0203D000,0x0203D800
def w(*v): return struct.pack('<%dI'%len(v),*[x&0xffffffff for x in v])
def h(*v): return struct.pack('<%dH'%len(v),*[x&0xffff for x in v])
def state(func,seed):
    r=random.Random(seed*7919+1); R=lambda a,b:r.randint(a,b); pick=lambda *x:r.choice(x)
    ch=R(0,8); ci=struct.unpack_from('<29i',ver.data,struct.unpack_from('<I',ver.data,ver.addr['gCharInfo']-0x8000000+4*ch)[0]-0x8000000) if CIPTR else struct.unpack_from('<29i',ver.data,ver.addr['gCharInfo']-0x8000000+0x74*ch)
    minY,maxY=ci[0x40//4],ci[0x3C//4]
    o=[R(-2**31,2**31-1)&0 for _ in range(41)]
    pos=[R(0,0x60000),pick(R(minY-50,maxY+1100),R(minY,minY+600),R(maxY+400,maxY+1050),minY),R(0,0x60000)]
    obj=bytearray(0xA4); info=bytearray(0xA0); rc=bytearray(0x208)
    def p(b,o,*v): b[o:o+4*len(v)]=w(*v)
    def ph(b,o,*v): b[o:o+2*len(v)]=h(*v)
    obj[0:4]=bytes((R(0,255),R(0,255),1,0)); p(obj,0x24,*pos); p(obj,0x30,*[x+R(-900,900) for x in pos]); p(obj,0x3C,R(-2000,2000),R(-500,500),R(-2000,2000))
    p(obj,0x48,pick(0,R(-300,300),R(-12,12)),R(-300,300),R(0,2500)); ph(obj,0x54,R(-0x3000,0x3000),R(0,65535),R(0,65535),3); p(obj,0xA0,INFO)
    fl=0
    for b_ in (4,5,6,7,8,9,10,11,12,13,14,15,16,17,20,21,22,23,24): fl|=(r.random()<(.25 if b_ not in(7,8,23) else .12))<<b_
    ix=R(0,3); p(info,0,fl,ix,R(-1,7)); ph(info,0xC,*[R(0,65535) for _ in range(4)]); ang=pick(0,R(-0x10000,0x10000),pick(-1,1)*pick(0xBFF0,0x7FF0,0xFFF0)); p(info,0x14,ang,R(-0x8000,0x7fff),0,R(-0x8000,0x7fff),R(-0x8000,0x7fff),0,pick(0,0x10000,R(-0x9000,0x10000)),0,pick(0,3000,R(0,3000)))
    ph(info,0x38,R(0,65535)); p(info,0x48,R(0,0xffff)); ph(info,0x5A,pick(R(0,30),R(0,255))); ph(info,0x5E,R(0,200),R(0,200),R(0,6),R(0,30),0,R(0,300),R(0,12)); info[0x7C]=r.random()<.2; ph(info,0x74,R(0,5))
    p(rc,0xC,pick(0x100,R(0,0x100))); p(rc,0x10,pick(0,0,1,2),pick(0,0,R(-800,800),R(-70,70)))
    p(rc,0x24,pick(0,1,2,3,4),pick(R(0,40),2),pick(0,R(0,4)),pick(0,0x10000,R(0,0x10000)),0,R(0,65535),R(0,1),R(0,2),R(5,60),R(0,60),R(0,3),R(0,2))
    hs=pick(0,0,0,1,2,3,4,5); p(rc,0x54,hs,pick(-5,-8,R(-256,256),pick(-1,1)*pick(32,128,256)),pick(0,R(-900,900)),R(0,2)); ph(rc,0x64,pick(0,0,1,1,2),pick(R(-0x3000,0x4000),R(-0xfff,-1),R(-0x8000,0x7fff))); p(rc,0x68,R(0,2)); ph(rc,0x6C,pick(-0xCCC,0xCCC,R(-3000,3000)),R(-32768,32767))
    p(rc,0x70,pick(0,R(-900,900),R(-15,15)),pick(0,R(-0x10000,0x10000)),pick(0,0,1,2),pick(0,R(-0x40000,0x40000)),R(0,1),R(minY,maxY)); p(rc,0x88,maxY,minY)
    p(rc,0x98,pick(0,R(-0x18000,0x18000)),pick(0,R(-900,900)),R(-0x3000,0x3000)); p(rc,0xA4,R(0,3),pick(0,0x2800,-0x2800,0x1AA8,-0x1AA8,6824,1706),pick(0,R(-0x1000,0x1000)),pick(64,128,256),pick(0,R(-900,900)),R(-0x1800,0x1800),R(-0x600,0x600))
    p(rc,0xC0,ci[17],ci[20],ci[18],ci[21],ci[19],ci[22]); p(rc,0xD8,pick(0,0,1,2,3),pick(0,0,1),pick(R(0,0x14000),R(0,0x14000),ci[14],0x10000,0x8000,0x13333,R(-3000,0)),R(-900,900),pick(0,R(-500,500),R(-25,25)))
    for q in range(3): p(rc,0x100+12*q,R(-4096,4095),R(-4096,4095),R(-600,600))
    p(rc,0x124,R(0,1),*[R(-8192,8191) for _ in range(6)],pick(0,1)); p(rc,0x144,R(0,9)); a=pick(0,1,2); p(rc,0x14C,a,pick(R(0,120),R(0,3),R(50,70)),R(0,3000)); ph(rc,0x15C,R(0,65535)); 
    p(rc,0x160,*[R(-0x8000,0x7fff) for _ in range(3)],R(-3000,3000),R(-3000,3000),R(-3000,3000),R(-0x8000,0x7fff)); p(rc,0x17C,R(0x8000,0x18000),R(0,600),R(0,600)); p(rc,0x198,pick(0,1,2,10,11),R(0,800),R(0,0x1000)); p(rc,0x1A4,R(0,7))
    for q in range(4): p(rc,0x1A8+4*q,pos[0]+R(-0x3000,0x3000)); p(rc,0x1B8+4*q,pos[1]+R(-0x1000,0x1000)); p(rc,0x1C8+4*q,pos[2]+R(-0x3000,0x3000))
    p(rc,0x1D8,R(0,3)); p(rc,0x1E4,ci[9],ci[10],ci[11],0,ci[13],ci[14],0x10000000//ci[13],ci[27],ci[28])
    pad=h(r.getrandbits(10),r.getrandbits(10))+w(pick(-256,0,256),pick(-256,0,256))
    gs=bytearray(0x1A4); ph(gs,0,pick(0,1,4,6,2,3),R(0,2)); ph(gs,4,*[R(0,8) for _ in range(8)]); ph(gs,0x14,R(0,6)); ph(gs,0x22,4); p(gs,0x24,pick(R(0,8),7)); gs[0x30:0x50]=bytes(R(0,3) for _ in range(32))
    gp=A('gGameSetup'); racer=A('gRacerData')+0x208*ix; ai=A('gAiRacers')+344*ix
    pts=b''.join(h(R(0,1500),R(0,60),R(0,1500),R(k+1,7) if k<7 and r.random()<.7 else -1,R(0,7),R(0,1)) for k in range(8))
    globals()['last']=bytes(obj); globals()['lasti']=bytes(info)
    st=[(OBJ,bytes(obj)),(INFO,bytes(info)),(racer,bytes(rc)),(PAD,pad),(gp,bytes(gs)),(A('gLocalPlayerIndex'),w(pick(ix,ix,(ix+1)%4))),(POINTS,pts),(A('gAutopilotPoints'),w(POINTS)),(NEW+0xA0,w(NEWD))]
    return st,racer,ai,r,ix
CIPTR=1
def coverage(m):
    m.cov=set(); m.u.hook_add(UC_HOOK_BLOCK,lambda u,a,z,d:m.cov.add(a),begin=m.entry,end=m.entry+0x3000)
def main(src,func,n=300,seed0=0,argsf=None,extra=None,verbose=1):
    a=M(None,func); b=M(build(src,func),func); coverage(a); bad=0
    for k in range(seed0,seed0+n):
        st,racer,ai,r,ix=state(func,k)
        if extra: st+=extra(r,ix,ai)
        args=argsf(racer) if argsf else (OBJ,racer,PAD)
        ma=a.run(st,args,k); mb=b.run(st,args,k)
        NM={'obj':OBJ,'info':INFO,'racer':racer,'pad':PAD,'ai':ai,'part':PART}
        d=[]
        if a.log!=b.log:
            q=next((i for i,(x,y) in enumerate(zip(a.log,b.log)) if x!=y),min(len(a.log),len(b.log))); d.append(('call',a.log[q:q+1],b.log[q:q+1]))
        for x,y,base in((ma[0],mb[0],0x02000000),(ma[1],mb[1],0x03000000)):
            if x!=y:
                for i in range(0,len(x),4):
                    if x[i:i+4]!=y[i:i+4]:
                        g=max(((v,nm) for nm,v in NM.items() if v<=base+i),default=(0,''))
                        d.append(('%s+%X'%(g[1],base+i-g[0]),struct.unpack('<i',x[i:i+4])[0],struct.unpack('<i',y[i:i+4])[0]))
        if d:
            bad+=1
            if verbose and bad<=8: print(k,'hitState',struct.unpack('<i',dict(st)[racer][0x54:0x58])[0],'flags %X'%struct.unpack('<I',dict(st)[INFO][:4])[0],d[:6])
    print('%s: %d of %d states differ; %d blocks of the ROM function reached'%(func,bad,n,len(a.cov)))
if __name__=='__main__': main(sys.argv[1],sys.argv[2],int(sys.argv[3]) if len(sys.argv)>3 else 300,int(sys.argv[4]) if len(sys.argv)>4 else 0)
