import sys,equiv
from equiv import *
def extra(r,ix,ai):
    R=lambda a,b:r.randint(a,b); pos=struct.unpack('<3i',equiv.last[0x24:0x30]); st=[]
    n=8; T=0x0203C000
    import math
    for l in range(4):
        cx,cz=pos[0]+R(-9000,9000),pos[2]+R(-9000,9000); rad=R(3000,60000); P=[(int(cx+rad*math.cos(k*math.pi/4)),int(cz+rad*math.sin(k*math.pi/4))) for k in range(n)]
        if r.random()<.5: P=P[::-1]
        b=w(n)
        for k in range(n):
            x1,z1=P[k];x2,z2=P[(k+1)%n]; dx,dz=x2-x1,z2-z1; L=math.hypot(dx,dz)
            nx,nz=int(-dz/L*256),int(dx/L*256); sx,sz=int(dx/L*256),int(dz/L*256)
            b+=w(nx,nz,-(nx*x1+nz*z1>>8),sx,sz,-(sx*x1+sz*z1>>8),x1,z1,x2,z2,int(dx/L*65536),int(dz/L*65536))+h((k-1)%n,(k+1)%n)
        st.append((T+0x1C0*l,b))
    # the level header's list pointers live in ROM: the test puts the lists where a patched header points
    st.append((A('gTrackEdgeCells'),b''.join(w(-1 if r.random()<.8 else 0,-1) for _ in range(n)))); st.append((A('gTrackEdgeCells2'),b''.join(w(-1,-1 if r.random()<.8 else 0) for _ in range(n))))
    for nm,v in(('gAreaMinX',pos[0]-200000),('gAreaMinZ',pos[2]-200000),('gAreaSizeX',400000),('gAreaSizeZ',400000)): st.append((A(nm),w(v)))
    st.append((A('gGameSetup')+0x20,h(0)))
    o=OBJ+0x6C; st.append((o,w(pos[0]-500,pos[0]+500))); st.append((OBJ+0x7C,w(pos[2]-500,pos[2]+500)))
    rl=equiv.A('gRacerData')+0x208*ix; st.append((rl,h(R(0,7),R(0,7))))
    return st
hd=A('gLevelHeaders')-0x8000000
d=bytearray(equiv.ver.data); d[hd+0x44:hd+0x54]=w(*[0x0203C000+0x1C0*l for l in range(4)]); equiv.ver.data=bytes(d)
equiv.main(sys.argv[1],'player_track_edges',int(sys.argv[2]),0,lambda racer:(OBJ,racer),extra)
