#!/bin/sh
# Guests must appear beside a host who is far into a level: ./beside.sh <level> <x> <y> <z> [first]   "first": start the four copies; otherwise use the running ones (they leave the party and are invited anew)
cd /d/DEV/JourneyTogether/mod/tests; R=../../runtime; S=D:/DEV/JourneyTogether/runtime/shots
if [ "$5" = first ]; then sh stop.sh; rm -f ../../test/JourneyTogether/saves/SAVE[1-4].BIN; rm -f $R/journey[1-4].log; EXE=${EXE:-Journey.exe} sh scenario.sh Level_Barrens 4 1-2_2-3_3-4 | tail -1; else for c in 4 3 2 1; do sh lua.sh $c '@leave'; done; sleep 1; for c in 2 3 4; do sh lua.sh $c "game:QueueLevel('Level_${FROM:-Barrens}',true,true)"; done; fi
for c in 1 2 3 4; do wc -l < $R/journey$c.log > $R/n$c; done
sh lua.sh 1 "game:QueueLevel('$1',true,true)"; sleep ${WAIT:-8}; sh tp.sh 1 $2 $3 $4; sleep 2; python pad.py 1 NONE 1 0 1; sleep 2
sh lua.sh 1 '@invite'; sleep 2; sh lua.sh 2 '@invite'; sleep 2; sh lua.sh 3 '@invite'
for t in $(seq 45); do k=0; for c in 2 3 4; do tail -n +$(cat $R/n$c) $R/journey$c.log | grep -aq "beside the host\|could not get\|no way to" && k=$((k+1)); done; [ $k = 3 ] && break; sleep 1; done; sleep 2
echo "== $1 after $t s"; for c in 2 3 4; do tail -n +$(cat $R/n$c) $R/journey$c.log | grep -aE "host|crash|FAULT" | sed "s/^/$c: /"; done; python check4.py 0.2 | cut -c1-38
powershell -ExecutionPolicy Bypass -File shot.ps1 -Out $S >/dev/null; python -c "
from PIL import Image
o=Image.new('RGB',(1280,750))
for i in range(4): o.paste(Image.open(r'$S/shot%d.png'%(i+1)).resize((640,375)),(i%2*640,i//2*375))
o.save(r'$S/beside_$1.png')"
