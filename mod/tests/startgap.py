"""startgap.py <level>...: all copies enter a level at once; how near the nearest two stand during the first seconds there (first 1 s, then every 2 s up to 9 s), and the places given out"""
import ctypes,os,re,struct,sys,time,math,itertools
k=ctypes.WinDLL('kernel32'); k.OpenProcess.restype=ctypes.c_void_p; k.ReadProcessMemory.argtypes=[ctypes.c_void_p]*3+[ctypes.c_size_t,ctypes.c_void_p]
R='D:/DEV/JourneyTogether/runtime/'; T=lambda n:open(R+'journey%d.log'%n,encoding='utf8',errors='replace').read(); C={}
def rd(h,a,s): b=ctypes.create_string_buffer(s); k.ReadProcessMemory(h,a,b,s,None); return b.raw
for n in range(1,5):
    if not os.path.exists(R+'pid%d'%n): continue
    h=k.OpenProcess(0x10,False,int(open(R+'pid%d'%n).read())); g=int(re.findall(r'game object ([0-9A-F]+)',T(n))[-1],16); C[n]=(h,g,struct.unpack('<Q',rd(h,g+0x1e0,8))[0])
ORDER='Graveyard Barrens Desert Canyon Cave Ruins Mountain Summit'.split()
for lv in sys.argv[1:]:
    mark={n:len(T(n)) for n in C}
    for n in C:
        open(R+'cmd%d.tmp'%n,'w').write("game:QueueLevel([[Level_%s]],true,true)"%lv); os.replace(R+'cmd%d.tmp'%n,R+'cmd%d.lua'%n) # not through sh: the quotes get lost on the way
    t0=time.time()
    while time.time()-t0<30 and not all('extra players loaded' in T(n)[mark[n]:] for n in C): time.sleep(.1)
    t0=time.time(); S=[]
    while time.time()-t0<9:
        P={n:struct.unpack('<3f',rd(h,b+0xc0,12)) for n,(h,g,b) in C.items() if struct.unpack('<i',rd(h,b+0x14,4))[0]==ORDER.index(lv)}
        if len(P)>1: S.append((time.time()-t0,min((math.dist(P[a],P[b]),a,b) for a,b in itertools.combinations(P,2)),P))
        time.sleep(.1)
    out=[]
    for a,b in ((0,1),(1,3),(3,5),(5,7),(7,9)):
        w=[s[1] for s in S if a<=s[0]<b]
        if w: out.append('%d-%ds %.2f (%d,%d)'%(a,b,*min(w)))
    print('%-9s'%lv,' | '.join(out)); print('          end',{n:[round(v,1) for v in p] for n,p in S[-1][2].items()})
    for n in C: 
        for l in re.findall(r'\[multi\] ((?:start |beginning in )?place [^\n]*)',T(n)[mark[n]:]): print('          copy',n,l) if 'partner' not in l else 0
    if any('[crash]' in T(n)[mark[n]:] for n in C): print('CRASH')
