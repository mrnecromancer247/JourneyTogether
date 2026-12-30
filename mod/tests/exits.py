"""exits.py <level> <exit zone or element> <next level> <height of the floor there | fire>: four running copies in one party. Copy 1 leaves the level first (do the others stay?), then the rest; does everybody see everybody afterwards?
The zone is the real one of the level: travellers are put into it. fire = start the element itself where the level has no such zone."""
import ctypes,gzip,os,re,struct,subprocess as S,sys,time
sys.stdout.reconfigure(line_buffering=True)
lv,el,nx=sys.argv[1:4]; fire=sys.argv[4]=='fire'; Y=0 if fire else float(sys.argv[4]); run=lambda *a:S.run(a,capture_output=True,text=True).stdout
s=gzip.decompress(open('../../test/Data/Scripts/Level_%s/__TriggerInstances.lua.gz'%lv,'rb').read()).decode('latin1')
full=[m[1].split('|')[-1] for m in re.finditer(r'GardenerName = "([^"]*)"',s) if re.search(r'[|:]'+re.escape(el)+r'\|',m[1])][-1]
k=ctypes.WinDLL('kernel32'); k.OpenProcess.restype=ctypes.c_void_p; k.ReadProcessMemory.argtypes=[ctypes.c_void_p]*3+[ctypes.c_size_t,ctypes.c_void_p]
R='../../runtime/'; H=[k.OpenProcess(0x10,False,int(open(R+'pid%d'%c).read())) for c in (1,2,3,4)]; G=[int(re.findall(r'game object ([0-9A-F]+)',open(R+'journey%d.log'%c,encoding='utf8',errors='replace').read())[-1],16) for c in (1,2,3,4)]
def rd(h,a,n): b=ctypes.create_string_buffer(n); k.ReadProcessMemory(h,a,b,n,None); return b.raw
def levels(): return [rd(h,g+0x1c02f0,32).split(b'\0')[0].decode('latin1').replace('Level_','') for h,g in zip(H,G)] # name of the level that is loaded
def lua(cs,code):
    for c in cs: S.run(['sh','lua.sh',str(c),code])
    e=time.time()+3
    while time.time()<e and any(os.path.exists(R+'cmd%d.lua'%c) for c in cs): time.sleep(.05) # a later command would overwrite one not yet read
    time.sleep(.1)
def wait(f,t):
    e=time.time()+t; b=time.time()
    while time.time()<e:
        if f(levels()): return '%.0f s'%(time.time()-b)
        time.sleep(.4)
    return None
if levels()!=[lv]*4: lua((1,2,3,4),"game:QueueLevel([[Level_%s]],true,true)"%lv); print('on',lv,'after',wait(lambda l:l==[lv]*4,25)); time.sleep(6)
if not fire:
    i=s.index(full+'"'); u=re.search(r'hulls = Names\["(\w+)"',s[i:i+1500])[1]; import hullbox; sys.argv[1]=lv
    m=re.search(r'ObjectName = "'+u+r'"[^{]*\{([^}]*)',hullbox.c); B=[x for k in [u]+(re.findall(r'"(\w{32})"',m[1]) if m else []) for x in hullbox.box(k)]
    lo,hi,_=B[0]; p=[(lo[0]+hi[0])/2,lo[1],(lo[2]+hi[2])/2]; print(full,'zone from',lo,'to',hi)
def leave(cs):
    if fire: run(sys.executable,'fire.py',','.join(map(str,cs)),lv,full); time.sleep(.3); return
    for c in cs: lua([c],'local d=game:playerBarn():GetLocalDude() d:DebugTeleport({%g,%g,%g,1},game:cameraSystem())'%(p[0]+(c-2.5)*.8,Y,p[2]))
if not fire: run(sys.executable,'fire.py','1,2,3,4',lv,full); time.sleep(1); print('zone switched on; anyone gone by that alone:',levels()!=[lv]*4) # as the scene before it does; it reacts to walking in
def go(cs,ok,what):
    leave(cs); t=wait(ok,16)
    print(what,'after '+t if t else 'NOT LEFT',levels()); return t
if not fire:
    for c in (1,2,3,4): lua([c],'local d=game:playerBarn():GetLocalDude() d:DebugTeleport({%g,%g,%g,1},game:cameraSystem())'%(p[0]+(c-2.5)*.8,Y,lo[2]-3))
    time.sleep(2.5); run('powershell','-ExecutionPolicy','Bypass','-File','shotfull.ps1','-Out','D:/DEV/JourneyTogether/runtime/shots'); run(sys.executable,'shotgrid.py','exit_'+lv,'0','0','1','1')
    print('before the zone:',[' '.join('%.0f'%x for x in struct.unpack('<3f',rd(h,struct.unpack('<Q',rd(h,g+0x1e0,8))[0]+0xc0,12))) for h,g in zip(H,G)])
a=go([1],lambda l:l[0]==nx,'one leaves:'); time.sleep(5); l=levels(); print('5 s later:',l,'-> others stay' if l[1:]==[lv]*3 else '-> OTHERS MOVED TOO')
rest=[c for c in (2,3,4) if l[c-1]==lv]
if rest: go(rest,lambda l:l==[nx]*4,'the rest leave:')
seen=lambda:[len(re.findall(r'sees \d|, sees',x)) for x in run(sys.executable,'check4.py','0.1').split('\n') if x.startswith('copy')]
e=time.time()+15; n=[]
while time.time()<e and n!=[3]*4: n=[len(re.findall(r'sees \d',x)) for x in run(sys.executable,'check4.py','0.1').split('\n') if x.startswith('copy')]; time.sleep(.5)
bad=sum(open('../../runtime/journey%d.log'%c,errors='replace').read().count('[crash]') for c in (1,2,3,4)); print('RESULT',lv,'->',nx,'PASS' if a and n==[3]*4 and levels()==[nx]*4 and not bad else 'CHECK','| each sees',n,'| crashes',bad)
