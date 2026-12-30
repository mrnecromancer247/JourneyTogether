"""lastclimb.py [late seconds of copy 4]: the end of the Mountain on foot. All four are dropped below the last slope and WALK up by the stick; nothing is started by script.
The game: zone at z 675, 20 s later slower steps, 35 s later the scene, then the Summit. Shows places, whom each copy sees, which scene ran, pictures climb_*.png."""
import sys,time,struct,subprocess as S,mmap,threading; sys.path.insert(0,'.')
from fires import *
late=float(sys.argv[1]) if len(sys.argv)>1 else 0; A=(1,2,3,4); c={n:C(n) for n in A}; py=lambda *a:S.Popen([sys.executable,*map(str,a)],stdout=S.DEVNULL)
level=lambda n:c[n].rd(c[n].g+0x1c02f0,32).split(b'\0')[0].decode('latin1').replace('Level_',''); pos=lambda n:c[n].f(c[n].barn+0xc0,3)
logf=lambda n:open(R+'journey%d.log'%n,encoding='utf8',errors='replace').read(); n0={n:len(logf(n)) for n in A}
[p.wait() for p in [py('put.py',n,215+(n-2.5)*1.2,232,655,.6) for n in A]]; time.sleep(5); print('landed',[[round(v) for v in pos(n)] for n in A],flush=True)
m=mmap.mmap(-1,48,tagname='Local\\JourneyTogether.pad'); T=time.time(); go=True
def push():
    while go:
        for n in A:
            y=0 if n==4 and time.time()-T<late else 1
            m[(n-1)*12:n*12]=struct.pack('<HBBhhhh',0,0,0,0,int(y*32767),0,0)
        time.sleep(.05)
    m[0:48]=bytes(48)
th=threading.Thread(target=push); th.start()
def shot(k): S.run(['sh','views.sh'],stdout=S.DEVNULL,stderr=S.DEVNULL); S.run([sys.executable,'mosaic.py','climb_%s'%k])
shots=[25,50,66,76]; seen={}; K=[(i,v[1]) for i,v in names('Mountain').items() if v[1] in('EventFromRegion324_G','IfInRegion2_G1','Branch2_G1','Enable1292_G','Enable120_G1','ChangeLevel1_G1')]
try:
    while time.time()-T<105:
        t=time.time()-T; L=[level(n) for n in A]
        if L==['Summit']*4: break
        print('%3.0f s'%t,' '.join('%d:%.0f,%.0f,%.0f%s%s'%(n,*pos(n),'p' if c[n].rd(c[n].barn+0xa2,1)[0] else '-','T' if c[n].rd(c[n].barn+0xa4,1)[0] else '') for n in A),L if len(set(L))>1 else '',flush=True)
        if set(L)=={'Mountain'}:
            o=fires()
            for i,w in K:
                s=[o[n].get(i,(0,))[0] for n in A]
                if any(s) and seen.get(w)!=s: seen[w]=s; print('      ',w,'started',s,flush=True)
        if shots and t>shots[0]: shot(shots.pop(0))
        time.sleep(3)
finally: go=False; th.join()
print('levels after %.0f s'%(time.time()-T),[level(n) for n in A]); time.sleep(6); shot('after')
print(S.run([sys.executable,'check4.py','0.1'],capture_output=True,text=True).stdout)
for n in A: print(n,[l[:110] for l in logf(n)[n0[n]:].split('\n') if re.search('leav|together|crash|FAULT|partner|scene',l)][:12])
