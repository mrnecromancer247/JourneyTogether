# inject.py <copy>: clear "partner is here" in one copy, as the failure does, and watch the pair for 9 s
import sys,time; sys.path[:0]=['.']
from procmem import *
n=int(sys.argv[1]); c=C(n); k.WriteProcessMemory.argtypes=[ctypes.c_void_p]*3+[ctypes.c_size_t,ctypes.c_void_p]; h=k.OpenProcess(0x38,False,int(open(R+'pid%d'%n).read())); f=lambda:sorted(c.rd(c.barn+0xa2,1)[0] for _ in range(21) if not time.sleep(.004))[10]
print('before',f()); 
for a,v in ((0xa1,b'\1'),(0xa2,b'\0')): k.WriteProcessMemory(h,c.barn+a,v,1,None)
t=time.time(); r=[]
while time.time()-t<9: r.append((round(time.time()-t,1),f(),c.rd(c.barn+0xa1,1)[0])); time.sleep(.6)
print('time, partner here, waiting:',r)
