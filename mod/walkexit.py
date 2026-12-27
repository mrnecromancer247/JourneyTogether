"""walkexit.py <level> <zone> <next level> <who walks> <start x> <start y> <start z> <goal x> <goal z>: all four stand at the start, the light is switched on as the altar scene does it, one traveller WALKS into it. Do all four arrive and see each other?"""
import sys,subprocess as S,time,struct; sys.path.insert(0,'.')
from fires import *
L,zone,nx,who=sys.argv[1:5]; who=int(who); x,y,z,gx,gz=map(float,sys.argv[5:10]); c=[C(n) for n in (1,2,3,4)]
G=[int(re.findall(r'game object ([0-9A-F]+)',open(R+'journey%d.log'%n,encoding='utf8',errors='replace').read())[-1],16) for n in (1,2,3,4)]
import ctypes
k=ctypes.WinDLL('kernel32'); k.OpenProcess.restype=ctypes.c_void_p; k.ReadProcessMemory.argtypes=[ctypes.c_void_p]*3+[ctypes.c_size_t,ctypes.c_void_p]; H=[k.OpenProcess(0x10,False,int(open(R+'pid%d'%n).read())) for n in (1,2,3,4)]
def rd(h,a,n): b=ctypes.create_string_buffer(n); k.ReadProcessMemory(h,a,b,n,None); return b.raw
levels=lambda:[rd(h,g+0x1c02f0,32).split(b'\0')[0].decode('latin1').replace('Level_','') for h,g in zip(H,G)]
where=lambda n:[round(v,1) for v in c[n-1].f(c[n-1].barn+0xc0,3)]
if levels()!=[L]*4: print('not on the level',levels()); sys.exit(1)
if 'asis' in sys.argv: print('standing',[where(n) for n in (1,2,3,4)])  # after the altar scene: nobody is moved, nothing is switched on
else:
    q=[S.Popen([sys.executable,'put.py',str(n),str(x+dx),str(y),str(z+dz),'2'],stdout=S.DEVNULL) for n,(dx,dz) in {1:(-1,0),2:(1,0),3:(-1,-1.5),4:(1,-1.5)}.items()]; [p.wait() for p in q]; time.sleep(1)
    print('standing',[where(n) for n in (1,2,3,4)]); S.run([sys.executable,'fire.py','1,2,3,4',L,zone],stdout=S.DEVNULL); time.sleep(.8); print('after switching the light on:',levels())
import os
if os.path.exists(R+'heading%d'%who): os.remove(R+'heading%d'%who)
w=S.Popen([sys.executable,'seek.py',str(who),str(gx),str(gz),'.5','40'],stdout=S.DEVNULL); t=time.time(); track=[]; 
while time.time()-t<46:
    l=levels()
    if l==[nx]*4: break
    if l[who-1]==L and len(track)<12 and time.time()-t>len(track)*2: track.append(where(who))
    time.sleep(.3)
print('walked',track); print('levels after %.0f s'%(time.time()-t),levels()); time.sleep(9); out=S.run([sys.executable,'check4.py','0.1'],capture_output=True,text=True).stdout
sees=[len(re.findall(r'sees \d',v)) for v in out.split('\n') if v.startswith('copy')]; print('RESULT','PASS' if levels()==[nx]*4 and sees==[3]*4 else 'CHECK','each sees',sees)
