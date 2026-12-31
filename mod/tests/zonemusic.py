"""zonemusic.py <copies> <x> <y> <z> <seconds held> [seconds watched]: goes straight to one place; which pieces of music live before and after, and where the traveller is."""
import sys,time,struct,re,subprocess; a=sys.argv[:]; sys.argv=['x',a[1]]; sys.path.insert(0,'.')
src=open('music.py',encoding='utf8').read(); exec(src[:src.index('def heard') if 'def heard' in src else src.index('def run')]); E={n:emitters(n) for n in C_}
show=lambda t:print(t,' || '.join('%d at %.0f %.0f %.0f: %s'%(n,*C_[n].f(C_[n].barn+0xc0,3),' '.join(x[2:] for x in sorted(alive(n)))) for n in C_))
show('before '); ps=[subprocess.Popen([sys.executable,'put.py',str(n),str(float(a[2])+n*.7),a[3],a[4],a[5]],stdout=subprocess.DEVNULL) for n in C_]; [p.wait() for p in ps]; show('held   ')
for i in range(int(float(a[6]) if len(a)>6 else 6)//2): time.sleep(2); show('+%d s  '%(2*i+2))
