"""leadertest.py <level> <seconds> <creature,creature> <second:copy:console word>...: the leader of the creatures changes (for instance 5:1:@leave 25:2:@invite): how far apart the copies see each creature, how it moves, jumps. A copy that has gone is left out."""
import gzip,os,re,sys,time,math,subprocess as S; from procmem import *; from els import ptrs
lv,sec,names=sys.argv[1],float(sys.argv[2]),sys.argv[3].split(','); todo=sorted((float(a),c,w) for a,c,w in (x.split(':',2) for x in sys.argv[4:]))
b=gzip.decompress(open('../../test/Data/Scripts/Level_%s/__DynamicNodeInstances.lua.gz'%lv,'rb').read()).decode('latin1')
def stale(): # as if no shared variable had come over the game's own channel for 9 minutes (the event "stale")
    w=ctypes.windll.kernel32; w.OpenProcess.restype=ctypes.c_void_p
    for c,k in P.items():
        g=int(re.findall(r'game object ([0-9A-F]+)',open(R+'journey%d.log'%c,encoding='utf8',errors='replace').read())[-1],16); b=k.q(g+0x260); n=struct.unpack('<I',k.rd(b+0x2008,4))[0]; now=struct.unpack('<H',k.rd(b+0x200e,2))[0]
        h=ctypes.c_void_p(w.OpenProcess(0x28,False,int(open(R+'pid%d'%c).read())))
        for i in range(n): w.WriteProcessMemory(h,ctypes.c_void_p(b+0x10+i*32),struct.pack('<H',(now-0x9000)&0xffff),2,None)
E={m[1]:m[2].split('|')[-1] for m in re.finditer(r'ObjectName = "(\w+)"\s*, GardenerName = "([^"]*)"\s*, Type = "Creature"',b) if m[2].split('|')[-1].split(':')[-1] in names}
alive=lambda c: os.path.exists(R+'pid%d'%c) and open(R+'pid%d'%c).read().strip() in S.run(['tasklist','/FI','PID eq '+open(R+'pid%d'%c).read().strip()],capture_output=True,text=True,errors='replace').stdout
P={c:C(c) for c in (1,2,3,4) if alive(c)}; A={c:ptrs(c,E) for c in P}; t0=time.time(); last={}; jump={(c,i):0 for c in P for i in E}; line=0
while time.time()-t0<sec:
    t=time.time()-t0
    while todo and todo[0][0]<=t:
        _,c,w=todo.pop(0); print('%5.1f --- copy %s: %s'%(t,c,w))
        if w=='stale': stale(); continue
        S.run(['taskkill','/F','/PID',open(R+'pid'+c).read().strip()],capture_output=True) if w=='kill' else S.run(['sh','lua.sh',c,w])
        if w=='kill': P.pop(int(c))
    out=[]
    for i in E:
        q={c:P[c].f(A[c][i]+0x110,3) for c in P}
        for c in P:
            if (c,i) in last: jump[c,i]=max(jump[c,i],math.dist(last[c,i],q[c]))
            last[c,i]=q[c]
        far=lambda S_: max([math.dist(q[a],q[x]) for a in S_ for x in S_] or [0]); out.append('%s: all %.1f, without copy 1 %.1f, at %s'%(E[i][-14:],far(list(P)),far([c for c in P if c!=1]),tuple(round(x) for x in q[max(P)])))
    if t>=line: line+=2; print('%5.1f '%t+' | '.join(out)+' | jump '+' '.join('%d:%.0f'%(c,max(jump[c,i] for i in E)) for c in P),flush=True); jump={k:0 for k in jump}
    time.sleep(.1)
