"""music.py <copies> [seconds per place] [lead: seconds copy 1 is ahead]: the Canyon's music along the way. Puts every copy into the zones that start the pieces, one after another, and writes down from the game's own
table of sounds (512 places, game+0x150) every piece "M_...": when it began and ended, in seconds from the copy's own start. The plain game (JT_NOMULTI=1) and the mod must give the same."""
import subprocess,sys,time,re,threading,struct; sys.path.insert(0,'.')
from procmem import *; from els import *
N=int(sys.argv[1]); S=float(sys.argv[2]) if len(sys.argv)>2 else 5; LEAD=float(sys.argv[3]) if len(sys.argv)>3 else 0
W=[('4m3',345,886,150),('4m4',404,884,165),('6b',430,858,235),('6b_end+7',68,742,533),('8L1',300,680,740),('8L2',282,656,738),('8L3',195,585,820),('8_end+9',166,520,858)]
C_={n:C(n) for n in range(1,N+1)}; T0={}; marks={n:[] for n in C_}; play={n:{} for n in C_}; most={n:0 for n in C_}; done=set()
def emitters(n):
    """name -> address of every music emitter: found from one that a level element switches on (SoundEmitter, class 0x5d0370; its piece at +0x1d9, FMOD channel at +0x1c0)."""
    c=C_[n]; q=lambda a:struct.unpack('<Q',c.rd(a,8))[0]; I={i:v for i,v in ids('Canyon','Enable').items() if v[0]=='Enable1249_G'}; p=ptrs(n,I); o=q(q(q(next(iter(p.values()))+0x48)+8)); r={}
    a=o-0x20000; b=b''.join((c.rd(a+k_,0x1000) or bytes(0x1000)) for k_ in range(0,0x40000,0x1000))
    for m in re.finditer(re.escape(struct.pack('<Q',0x1405d0370)),b):
        name=b[m.start()+0x1d9:m.start()+0x1f9].split(b'\0')[0].decode('latin1')
        if name.startswith('M_'): r[name]=a+m.start()
    return r
def alive(n):
    """name -> key of the pieces whose voice lives: the sound engine's table ([0x3cdd9e0]+0x10: +0x2f0 voices, +0x308 how many) holds the same key at +0x418."""
    c=C_[n]; q=lambda a:struct.unpack('<Q',c.rd(a,8))[0]; mix=q(q(0x140000000+0x3cdd9e0)+0x10); arr=q(mix+0x2f0); m=struct.unpack('<I',c.rd(mix+0x308,4))[0]; o={}
    for name,e in E[n].items():
        h=struct.unpack('<I',c.rd(e+0x1c0,4))[0]
        if h>2:
            v=q(arr+8*(h%m)); b=c.rd(v+0x418,4) if v else None
            if b and struct.unpack('<I',b)[0]==h: o[name]=h
    return o
def run(n):
    if n>1: time.sleep(LEAD)
    T0[n]=time.time()
    for name,x,y,z in W:
        t=time.time(); marks[n].append((name,t-T0[n])); subprocess.run([sys.executable,'put.py',str(n),str(x+n*.7),str(y),str(z),'1.2'],stdout=subprocess.DEVNULL); time.sleep(max(0,S-(time.time()-t)))
    done.add(n)
E={n:emitters(n) for n in C_}; T=[threading.Thread(target=run,args=(n,)) for n in C_]; [t.start() for t in T]
def look(n):
    while n not in done:
        if n in T0:
            now=time.time()-T0[n]
            for name,h in alive(n).items(): p=play[n].setdefault((name,h),[now,now]); p[1]=now
        time.sleep(.1)
drop={n:[0,0,0,0,0] for n in C_}; worst={n:0 for n in C_}
def mixed(n):
    """are the music streams (12 s buffers, flat) really mixed, or put aside by FMOD because there are too many sounds?"""
    f=R+'journey%d.log'%n
    while n not in done:
        if n in T0:
            a=len(open(f,'rb').read()); subprocess.run(['sh','lua.sh',str(n),'@sounds'],capture_output=True); t=''
            for _ in range(40):
                t=open(f,'rb').read()[a:].decode('latin1')
                if '[sounds] end' in t: break
                time.sleep(.03)
            l=re.findall(r' len 12000 loop \d 3d 0 heard ([\d.]+) vol ([\d.]+) virtual (\d)',t); d=drop[n]; d[0]+=1; d[1]+=len(l); v=sum(x[2]=='1' for x in l); d[2]+=v; d[3]+=v>0; d[4]+=sum(x[2]=='1' and float(x[1])>.01 for x in l)
            e=re.search(r'end: (\d+)',t); worst[n]=max(worst[n],int(e[1]) if e else 0)
        time.sleep(.25)
L=[threading.Thread(target=look,args=(n,)) for n in C_]+[threading.Thread(target=mixed,args=(n,)) for n in C_]; [t.start() for t in L]; [t.join() for t in T+L]
for n in C_: print('copy',n,'| zones',' '.join('%s@%.0f'%m for m in marks[n]),'\n   ',' | '.join('%s %.1f-%.1f'%(name,*p) for (name,h),p in sorted(play[n].items(),key=lambda x:x[1][0]))); d=drop[n]; print('    looks %d, music streams seen %d, put aside %d (loud ones %d), looks with one put aside %d; most sounds %d'%(d[0],d[1],d[2],d[4],d[3],worst[n]))
