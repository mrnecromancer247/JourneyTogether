"""one.py <level> <copy> <x> <y> <z> <element name pattern>: one copy goes to a place; which elements of that name started in which copy, second by second?"""
import sys,subprocess,time; sys.path.insert(0,'.')
from fires import *
L,A=sys.argv[1],sys.argv[2]; N=names(L); W=[i for i,k in N.items() if re.search(sys.argv[6],k[1])]
def show(t,o): print(t,{N[i][1]:'starts %s on %s'%([o[n][i][0] for n in (1,2,3,4)],' '.join('%d%d'%o[n][i][2:] for n in (1,2,3,4))) for i in W})
show('before',fires()); q=subprocess.Popen([sys.executable,'put.py',A,*sys.argv[3:6],'2'],stdout=subprocess.DEVNULL)
for t in range(1,7): time.sleep(1); show('%d s'%t,fires())
print('where',[[round(v) for v in C(n).f(C(n).barn+0xc0,3)] for n in (1,2,3,4)])
