"""ride.py [seconds] [branch...]: the big carpets at the end of the Desert. All four jump off the terrace beyond the altar; both carpets, their riders and the travellers in all copies, until the next level."""
import re,sys,time,math,subprocess as S,gzip; from procmem import *; from els import ptrs
sec=float(sys.argv[1]) if len(sys.argv)>1 else 45; b=gzip.decompress(open('../../test/Data/Scripts/Level_Desert/__DynamicNodeInstances.lua.gz','rb').read()).decode('latin1')
E={m[1]:m[2] for m in re.finditer(r'ObjectName = "(\w+)"\s*, GardenerName = "\|(Creature4[01])\|',b)}; P={c:C(c) for c in (1,2,3,4)}; A={c:ptrs(c,E) for c in P}
for c in P: S.run(['sh','tp.sh',str(c),str(252+c*2.0),'66','742'])
time.sleep(1.5); 
if sys.argv[2:]: S.run([sys.executable,'fire.py','1','Desert']+sys.argv[2:])
p=S.Popen([sys.executable,'pad.py','1,2,3,4','NONE','6','0','1']); t0=time.time(); worst={k:0 for k in E}
while time.time()-t0<sec:
    q={i:[P[c].f(A[c][i]+0x110,3) for c in P] for i in E}; me=[P[c].f(P[c].barn+0xc0,3) for c in P]; lv=[struct.unpack('<i',P[c].rd(P[c].barn+0x14,4))[0] for c in P]
    if len(set(lv))>1 or lv[0]!=2: print('levels',lv); break
    for i in E: worst[i]=max(worst[i],max(math.dist(a,x) for a in q[i] for x in q[i]))
    if int((time.time()-t0)*2)%4==0: print('%4.1f'%(time.time()-t0),' '.join('%s %s apart %.1f'%(E[i][-2:],tuple(round(x) for x in q[i][0]),max(math.dist(a,x) for a in q[i] for x in q[i])) for i in E),'| travellers',[tuple(round(x) for x in m) for m in me],flush=True)
    time.sleep(.5)
p.wait(); print('worst apart',{E[i]:round(w,1) for i,w in worst.items()})
