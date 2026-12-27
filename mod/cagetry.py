"""cagetry.py: Canyon, the two cages cages.py may miss: copy 3 and copy 1 stand at theirs at the same time and sing up to three times; prints the element state (01 = freed) in all copies."""
import sys,subprocess,time; sys.path.insert(0,'.')
from fires import *
run=lambda *a:subprocess.Popen([sys.executable,*map(str,a)],stdout=subprocess.DEVNULL)
for k_ in range(3):
    a=[run('put.py',3,466.7,845.6,174.8,6),run('put.py',1,463.9,844.4,209.6,6)]; time.sleep(1); run('pad.py','1,3','B','1.5').wait(); [x.wait() for x in a]; time.sleep(3); o=fires()
    c=[C(n) for n in(1,3)]; print('try',k_+1,{i:' '.join('%d%d'%o[n][i][2:] for n in(1,2,3,4)) for i in(228,232)},'scarf',[struct.unpack('<2i',x.rd(x.barn+0xb0+0x68,8)) for x in c],flush=True)
    if all(o[1][i][2]==0 for i in(228,232)): break
