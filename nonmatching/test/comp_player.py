import sys,equiv,random
from equiv import *
def extra(r,ix,ai):
    R=lambda a,b:r.randint(a,b); pick=lambda *x:r.choice(x)
    b=bytearray(344)
    def p(o,*v): b[o:o+4*len(v)]=w(*v)
    def ph(o,*v): b[o:o+2*len(v)]=h(*v)
    ob=OBJ; pos=struct.unpack('<3i',equiv.last[0x24:0x30]); info=equiv.lasti
    ph(0,pick(0,1,2,2,2),R(-0x2800,0x2800),R(-0x2000,0x2000),R(0,65535)); p(8,pick(0,R(-1500,1500),R(-40,40))); ph(0xC,R(0,65535)); p(0x10,R(0,0x10000),R(0,400),pick(R(0,0xFFF),R(0xE00,0xFFF)),R(0,7))
    sp=pick(0x1000,0x3000,0x9000)
    for q in range(4): p(0x20+4*q,pos[0]+R(-sp,sp)); p(0x30+4*q,pos[1]+R(-0x1000,0x1000)); p(0x40+4*q,pos[2]+R(-sp,sp))
    p(0x50,R(0,3)); 
    for q in range(3): p(0x54+16*q,R(0,1),R(0,1),pick(-1,R(0,7)),pick(-1,R(0,7)))
    p(0x84,R(0,1),pick(-1,R(0,7)),pick(-1,R(0,7)),0,pick(-1,R(0,7)),pick(-1,R(0,7)))
    slow=39300
    p(0x9C,pick(R(0,0x14000),slow,0x10000,R(0,0x9000),R(-3000,0)),pick(0,R(-300,300),R(-12,12)),pick(0,R(-310,300),R(-12,12)),2500,4700,300); ph(0xB4,pick(0,R(-0xfff,0),R(-0x8000,0x7fff))); p(0xB8,pick(0,1,2),pick(0,R(-0x8000,0x10000),R(-200,200)))
    for q in range(3): p(0xC0+12*q,R(-4096,4095),R(-4096,4095),R(-512,512))
    p(0xE4,R(0,1),*[R(-8192,8191) for _ in range(6)],R(0,1)); p(0x110,1,R(0,2)); ph(0x118,pick(-0xCCC,0xCCC,R(-3000,3000)),R(-32768,32767)); p(0x11C,pick(0,1,2,3),R(0,0x10000),R(0,40),R(0,4),R(5,60),R(0,60),R(0,1),R(0,2),slow); p(0x144,slow,950,0x10000000//950,0x8715468,0x87153e4)
    nodes=b''
    for q in range(8): nodes+=h(*[R(0,1500) for _ in range(3)],0,1,*[pick(0,1) for _ in range(4)])+bytes((pick(0,0,1),pick(0,0,1)))+h(R(0,1500),R(0,1500),R(-200,200),R(-200,200)); nx,nz=R(-256,256),R(-256,256); near=pos[0]*nx//256+pos[2]*nz//256; nodes+=h(nx,nz)+w(-near+pick(0,-60000,-20000)+R(-900,900),R(0,0x10000),0)
    st=[(ai,bytes(b)),(NODES,nodes),(A('gAiPathNodes'),w(NODES)),(A('gRaceFlags'),w(pick(0,2,2,2,2,2))),(A('gRacePlayerCount'),w(R(1,4)))]
    # three more racers
    order=list(range(4)); r.shuffle(order); gs=A('gGameSetup'); st+= [(gs+0x30,bytes(order.index(k) for k in range(4))),(gs+0x41,bytes(order))]
    objs=[]
    for q in range(4):
        if q==ix: objs.append(OBJ); continue
        a=0x0203B000+0x200*q; objs.append(a); o2=bytearray(0xA4); o2[0x24:0x30]=w(pos[0]+R(-0x3000,0x3000),pos[1],pos[2]+R(-0x3000,0x3000)); o2[0x54:0x58]=h(0,struct.unpack('<h',equiv.last[0x56:0x58])[0]+R(-0x1800,0x1800)); o2[0xA0:]=w(a+0x100); st.append((a,bytes(o2)))
        i2=bytearray(0xA0); i2[4:8]=w(q); i2[0x70:0x76]=h(R(0,3),0,R(0,5)); i2[0x80:0x84]=w(R(0,3000)); st.append((a+0x100,bytes(i2)))
    st.append((A('gRacerObjects'),w(*objs)))
    return st
equiv.main(sys.argv[1],'act_comp_player',int(sys.argv[2]),int(sys.argv[3]),lambda racer:(OBJ,),extra)
