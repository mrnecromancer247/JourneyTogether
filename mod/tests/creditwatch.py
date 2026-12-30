# creditwatch.py <copies> <seconds>: from the credits on: every second the level, the own place and the gaps to the others as drawn; pictures of copy 1 when the level is new and every 6 s
import sys,time,subprocess as SP; sys.path.insert(0,'.')
from procmem import *
N=list(map(int,sys.argv[1].split(','))); c={n:C(n) for n in N}; T=time.time(); last=None; shot=0; k=0; R0='D:/DEV/JourneyTogether/runtime/shots/'
lv=lambda n:c[n].rd(c[n].g+0x1c02f0,32).split(b'\0')[0].decode('latin1')
while time.time()-T<float(sys.argv[2]):
    l=lv(N[0])
    if l in('Level_Credits','Level_Matt','Level_Chris'):
        p={n:c[n].f(c[n].barn+0xc0,3) for n in N}; g=[round(sum((a-b)**2 for a,b in zip(p[i],p[j]))**.5,2) for i in N for j in N if i<j]
        print(time.strftime('%H:%M:%S'),l,[[round(v,1) for v in p[n]] for n in N],'gaps',g,flush=True)
        if l!=last or time.time()-shot>6:
            shot=time.time(); k+=1; SP.run(['powershell','-ExecutionPolicy','Bypass','-File','D:/DEV/JourneyTogether/mod/tests/shot.ps1','-Out',R0],stdout=SP.DEVNULL)
            import shutil; shutil.copy(R0+'shot1.png',R0+'cr%02d.png'%k); print('  picture',k,flush=True)
    last=l; time.sleep(1)
