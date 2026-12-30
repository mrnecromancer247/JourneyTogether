"""flags.py <level>: elements that wait for a cloth to change colour, for a song, for a counter ...: running (1) or done (0) in copies 1-4 now."""
import sys; sys.path.insert(0,'.')
from fires import *
L=sys.argv[1]; N=names(L); o=fires()
for i,k_ in sorted(N.items()):
    if re.search('EventOnClothColor|EventFromCloth|EventOnShout|Counter|FrozenCloth|GrowCloth|SetPainting|EventOnSee|EventOnScarf',k_[2]):
        v=['%d%d'%o[n][i][2:] for n in (1,2,3,4)]; print(' ' if len(set(v))==1 else '!',i,k_[1],k_[2],' '.join(v))
