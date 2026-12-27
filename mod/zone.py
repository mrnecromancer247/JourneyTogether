"""zone.py <level> <element> [copies]: is this region element running / allowed, and has it fired."""
import sys; sys.path.insert(0,'.')
from procmem import *; from els import *
ty=sys.argv[2].split('_')[0].rstrip('0123456789').split(':')[-1]; I={i:v for i,v in ids(sys.argv[1],ty).items() if v[0]==sys.argv[2]}
for n in [int(x) for x in (sys.argv[3] if len(sys.argv)>3 else '1,2,3,4').split(',')]:
    c=C(n); print('copy',n,{I[i][0]:'started %d running %d may start %d'%tuple(c.rd(a+8,3)) for i,a in ptrs(n,I).items()})
