"""varwatch.py <seconds>: shared variables that hold a place (guardian rails and attacks): received (+0x10) and own (+0x20) value in every copy; prints when copies 2..4 stop agreeing."""
import sys,time,struct,math; from procmem import *
P={n:C(n) for n in (1,2,3,4)}; V={0x66d2b8:'place',0x66ef08:'rail',0x66eea0:'x'}; end=time.time()+float(sys.argv[1]); old={}
def table(c):
    vb=c.q(c.g+0x260); n=struct.unpack('<I',c.rd(vb+0x2008,4))[0]; t=c.rd(vb+8,n*32); return [struct.unpack_from('<Q',t,i*32)[0] for i in range(n)]
T={n:table(c) for n,c in P.items()}; K={i:hex(P[1].q(v)-P[1].b) for i,v in enumerate(T[1])}
if len(sys.argv)>2:
    import collections; print(collections.Counter(K.values()))
while time.time()<end:
    for i in K:
        r={n:struct.unpack('<8f',P[n].rd(T[n][i]+0x10,32)) for n in P}; 
        if not any(1<abs(x)<5000 for n in r for x in r[n][:3]+r[n][4:7]): continue
        a=[r[n][:3] for n in (2,3,4)]; bad=max(math.dist(x,y) for x in a for y in a)>3
        if bad!=old.get(i,False): old[i]=bad; print(time.strftime('%H:%M:%S'),'var',i,K[i],'DIFFER' if bad else 'agree','received',[tuple(round(x) for x in r[n][:3]) for n in P],'own',[tuple(round(x) for x in r[n][4:7]) for n in P],flush=True)
    time.sleep(.1)
