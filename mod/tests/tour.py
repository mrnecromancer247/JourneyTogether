# tour2.py <level>...: per level: load in all four copies, walk, sing, jump; pairs, everybody seen in the right place by everybody, loose pieces of kind 15, crash lines, picture
import sys,time,subprocess,collections,re,shutil; sys.path[:0]=['.']
from sym import *
CS={n:C(n) for n in (1,2,3,4)}; sh=lambda *a:subprocess.run(a,capture_output=True,text=True).stdout
for l in sys.argv[1:]:
    for p in [subprocess.Popen(['sh','lua.sh',str(n),"game:QueueLevel([[Level_%s]],true,true)"%l]) for n in CS]: p.wait()
    t=time.time(); time.sleep(6)
    while time.time()-t<14 and not all(c.rd(c.barn+0xa2,1)[0] for c in CS.values()): time.sleep(.3)
    time.sleep(1.5)
    for a in (['NONE','1.5','0','1'],['B','.6'],['A','1','.5','1']): sh(sys.executable,'pad.py','1,2,3,4',*a)
    o=sh(sys.executable,'check4.py','.3'); e=re.findall(r'sees (\d) via (\w+) err mean ([\d.]+)',o); sh('sh','views.sh'); shutil.copy('../../runtime/shots/all.png','../../runtime/shots/tour_%s.png'%l)
    print('%-9s %4.1f s sightings %d worst %.2f m hidden %d linked %s kinds %s'%(l,time.time()-t,len(e),max([float(x[2]) for x in e] or [-1]),sum(x[1]=='hidden' for x in e),[c.rd(c.barn+0xa2,1)[0] for c in CS.values()],dict(collections.Counter(x[1] for x in strands(CS[1])))),flush=True)
