"""slide.py <level> <seconds> [step]: all four enter a level at once; their places (x z, height) as time goes on, relative to the first one"""
import sys; A=sys.argv; exec(open('startgap.py').read().split("ORDER=")[0]); lv=A[1]; mark={n:len(T(n)) for n in C}
for n in C: open(R+'cmd%d.tmp'%n,'w').write("game:QueueLevel([[Level_%s]],true,true)"%lv); os.replace(R+'cmd%d.tmp'%n,R+'cmd%d.lua'%n)
t0=time.time()
while not all('beginning in' in T(n)[mark[n]:] or 'start place' in T(n)[mark[n]:] for n in C) and time.time()-t0<15: time.sleep(.03)
t0=time.time(); st=float(A[3]) if len(A)>3 else .5
while time.time()-t0<float(A[2]):
    P={n:struct.unpack('<3f',rd(h,b+0xc0,12)) for n,(h,g,b) in C.items()}; a=P[1]
    print('%4.1f  1:%7.1f %7.1f %7.1f '%(time.time()-t0,*a),' '.join('%d:%5.2f %5.2f %5.2f |'%(n,*(P[n][i]-a[i] for i in range(3))) for n in C if n>1)); time.sleep(st)
