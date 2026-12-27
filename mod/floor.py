"""floor.py <level> <x> <z> [r]: heights of the level's solid shapes under a point (tops of the boxes that contain it), from the level's own file."""
import re,sys; sys.argv,a=[sys.argv[0],sys.argv[1]],sys.argv
import hullbox as h
x,z=float(a[2]),float(a[3]); out=set()
for u in {m[0].decode() for m in re.finditer(rb'(?<![0-9a-f])[0-9a-f]{32}(?![0-9a-f])',h.b)}:
    for lo,hi,n in h.box(u):
        if lo[0]<=x<=hi[0] and lo[2]<=z<=hi[2] and hi[0]-lo[0]<120: out.add((hi[1],lo,hi,u[:8]))
for o in sorted(out,reverse=True)[:9]: print('top %.1f'%o[0],o[1:])
