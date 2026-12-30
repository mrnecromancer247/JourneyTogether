"""fishcharge.py <seconds per traveller> [tenths ahead] [copies, e.g. 2,3]: every traveller in turn, scarf emptied, is put right in the way of the Desert's companion Creature18 again and again; the scarf of all in their own copies."""
import gzip,re,sys,time,subprocess as S; from procmem import *; from els import ptrs
sec=float(sys.argv[1]); AHEAD=float(sys.argv[2]) if len(sys.argv)>2 else 3 # tenths of a second the order takes
b=gzip.decompress(open('../../test/Data/Scripts/Level_Desert/__DynamicNodeInstances.lua.gz','rb').read()).decode('latin1')
i=re.search(r'ObjectName = "(\w+)"\s*, GardenerName = "[^"]*Creature18_G"',b)[1]; P={c:C(c) for c in (1,2,3,4)}; a={c:ptrs(c,[i])[i] for c in P}; w=ctypes.windll.kernel32; w.OpenProcess.restype=ctypes.c_void_p
charge=lambda c: struct.unpack('<i',P[c].rd(P[c].barn+0x118,4))[0]
for c in [int(x) for x in sys.argv[3].split(",")] if len(sys.argv)>3 else P:
    h=ctypes.c_void_p(w.OpenProcess(0x28,False,int(open(R+'pid%d'%c).read()))); w.WriteProcessMemory(h,ctypes.c_void_p(P[c].barn+0x118),struct.pack('<i',0),4,None); seen=[charge(c)]; t=time.time(); at=0; near=1e9
    while time.time()-t<sec:
        q=P[c].f(a[c]+0x110,3); m=P[c].f(P[c].barn+0xc0,3); near=min(near,sum((x-y)**2 for x,y in zip(q,m))**.5)
        if time.time()-at>.7: at=time.time(); q0=q; time.sleep(.1); q=P[c].f(a[c]+0x110,3); S.run(['sh','tp.sh',str(c)]+[str(y+(y-x)*AHEAD) for x,y in zip(q0,q)])
        k=charge(c)
        if k!=seen[-1]: seen.append(k)
        time.sleep(.03)
    print('traveller %d: scarf %s, nearest %.1f m'%(c,seen,near),flush=True)
