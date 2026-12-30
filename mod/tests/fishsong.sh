#!/bin/sh
# fishsong.sh: every traveller in turn empties the own scarf and sings beside the Desert's small companions; songs heard and scarves in all copies (after fishtest.sh)
cd /d/DEV/JourneyTogether/mod/tests; true
for c in 1 2 3 4; do set -- $(python - <<P
from els import ptrs; from procmem import *; import re,gzip
b=gzip.decompress(open('../../test/Data/Scripts/Level_Desert/__DynamicNodeInstances.lua.gz','rb').read()).decode('latin1')
i=re.search(r'ObjectName = "(\w+)"\s*, GardenerName = "[^"]*Creature18_G"',b)[1]; a=ptrs(1,[i])[i]; print(*C(1).f(a+0x110,3))
P
); echo "== traveller $c beside $1 $2 $3"; for k in 1 2 3 4; do sh tp.sh $k $(python -c "print($1+(($k-$c)%4)*7,$2,$3)"); done; sleep 2.5
  (python poke.py $c 0 > ../../runtime/poke$c.txt 2>&1 &); python pad.py $c B 1.8 & python songs.py 6 | cut -c1-520; wait; tail -2 ../../runtime/poke$c.txt | cut -c1-200; done
grep -a "creature lifts\|crash" ../../runtime/journey[1-4].log | cut -d/ -f3 | tail -12
