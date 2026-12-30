"""muraltour.py <level> [noload]: every mural of a level: 1 and 2 sing at its stones, 3 stands before it, 4 stays away and comes 12 s later without singing. Who gets it, and is it written to the save?"""
import sys,subprocess,time,re,gzip,struct,os; sys.path.insert(0,'.')
L=sys.argv[1]; from procmem import *; from found import state,bits
rd=lambda f:gzip.decompress(open('../../test/Data/Scripts/Level_%s/%s'%(L,f),'rb').read()).decode('latin1')
b=rd('__TriggerInstances.lua.gz'); cl=rd('__ClumpInstances.lua.gz'); O={m[1]:m[0] for m in re.finditer(r'\{ ObjectName = "(\w+)".*?\n\s*\}\s*\n',b.replace('\r',''),re.S)}
CL={m[1]:re.findall(r'"([0-9a-f]{32})"',m[2]) for m in re.finditer(r'ObjectName = "(\w+)"(.*?)(?=ObjectName|\Z)',cl,re.S)}
P={h:re.search(r'paintingNum = (\d+)',v)[1] for h,v in O.items() if '"SetPaintingCollected"' in v}; M=[]
for h,v in O.items():
    if 'Type = "EventOnGravestone"' not in v: continue
    e=re.search(r'effects = Names\["(\w+)"\]',v)[1]; n=[P[x] for x in ([e] if e in O else CL.get(e,[])) if x in P]
    if L=='Desert' and 'EventOnGravestone9_G"' in v: n=['3'] # starts its mural through a timeline
    if n:
        z=re.search(r'activationRegion = Names\["(\w+)"\]',v)[1]; o=subprocess.run([sys.executable,'hullbox.py',L,z],capture_output=True,text=True).stdout; M.append((int(n[0]),[float(x) for x in re.findall(r'-?[\d.]+',o.split(' ',1)[1])[:6]]))
if 'noload' not in sys.argv:
    N={'Barrens':1,'Desert':2,'Canyon':3,'Cave':4,'Ruins':5,'Mountain':6}[L]; log=lambda n:open(R+'journey%d.log'%n,encoding='utf8',errors='replace').read().count('level %d epoch'%N); was=[log(n) for n in (1,2,3,4)]
    for n in (1,2,3,4):
        open(R+'cmd%d.tmp'%n,'w').write("game:QueueLevel([[Level_%s]],true,true)"%L); os.replace(R+'cmd%d.tmp'%n,R+'cmd%d.lua'%n)
    t0=time.time()
    while time.time()-t0<25 and any(log(n)==w for n,w in zip((1,2,3,4),was)): time.sleep(.3)
    if time.time()-t0>=25: sys.exit('LEVEL DID NOT CHANGE')
    time.sleep(8)
cs={n:C(n) for n in (1,2,3,4)}
def forget():
    k.WriteProcessMemory.argtypes=[ctypes.c_void_p]*3+[ctypes.c_size_t,ctypes.c_void_p]
    for n,c in cs.items(): h=k.OpenProcess(0x438,False,int(open(R+'pid%d'%n).read())); k.WriteProcessMemory(h,c.q(c.g+0x170)+0x30,bytes(4),4,None)
if 'keep' not in sys.argv: forget()
has=lambda n,num:cs[n].rd(cs[n].q(cs[n].g+0x170)+0x30,4)[num//8]>>num%8&1
put=lambda n,x,y,z,t:subprocess.Popen([sys.executable,'put.py',str(n)]+['%.2f'%v for v in (x,y,z,t)],stdout=subprocess.DEVNULL)
def stones(c,x,z):
    b=c.q(c.g+0x1f0); r=[]
    for p in struct.unpack('<2048Q',c.rd(b+0x38,16384))[:struct.unpack('<I',c.rd(b+0x4038,4))[0]]:
        if p:
            o=c.f(p+0x90,3)
            if (o[0]-x)**2+(o[2]-z)**2<150: r.append((o,p))
    return r
for num,(x0,y0,z0,x1,y1,z1) in sorted(M):
    cx,cz=(x0+x1)/2,(z0+z1)/2; [x.wait() for x in [put(n,cx+(n-2)*.8,(y0+y1)/2,cz,.6) for n in (1,2,3)]]; time.sleep(2.2); S=stones(cs[1],cx,cz); print('mural',num,'zone %.0f..%.0f %.0f..%.0f %.0f..%.0f stones %d'%(x0,x1,y0,y1,z0,z1,len(S)),flush=True)
    if not S: print('   no stones there yet'); continue
    a=max(S,key=lambda s:max((s[0][0]-t[0][0])**2+(s[0][2]-t[0][2])**2 for t in S))[0]; e=max(S,key=lambda t:(a[0]-t[0][0])**2+(a[2]-t[0][2])**2)[0]
    def near(s): d=((cx-s[0])**2+(cz-s[2])**2)**.5; return s[0]+(cx-s[0])*3.4/d,s[1]-.6,s[2]+(cz-s[2])*3.4/d
    w=[put(1,*near(a),6),put(2,*near(e),6),put(3,cx,(a[1]+e[1])/2-.4,cz,6)]; time.sleep(1.5); f=[os.path.getmtime('../../test/JourneyTogether/saves/SAVE%d.BIN'%n) for n in cs]
    subprocess.Popen([sys.executable,'pad.py','1,2','B','1.6']); t=time.time(); got={}
    while time.time()-t<8:
        for n in cs:
            if n not in got and has(n,num): got[n]=round(time.time()-t,1)
        time.sleep(.05)
    print('   after the song:',got,'stones off',[bool(c.rd(p+0xa1,1)[0]) for c in (cs[1],) for _,p in S].count(True)); [x.wait() for x in w]; time.sleep(3)
    put(4,cx,(a[1]+e[1])/2-.4,cz,4).wait(); time.sleep(3.5); print('   the late one:',bool(has(4,num)),'| all',[has(n,num) for n in cs],'| saves written',[os.path.getmtime('../../test/JourneyTogether/saves/SAVE%d.BIN'%n)>g for n,g in zip(cs,f)],flush=True)
