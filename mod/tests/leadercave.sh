#!/bin/sh
# leadercave.sh: the leader crashes, then the next one, while the Cave's guardians fly (fresh copies)
cd /d/DEV/JourneyTogether/mod/tests; sh cavestart.sh; (sh awake.sh 70 >/dev/null 2>&1 &); go(){ for c in $4; do sh tp.sh $c $(($1+c-2)) $2 $3 >/dev/null 2>&1; done; }; go 242 62 518 "1 2 3 4"; sleep 3; python fire.py 1 Cave Branch3_G1 >/dev/null
(sleep 20; go 238 62 560 "2 3 4"; sleep 5; go 235 62 600 "2 3 4"; sleep 9; go 242 62 678 "3 4"; sleep 5; go 229 64 735 "3 4"; sleep 6; go 244 64 785 "3 4") & python leadertest.py Cave 56 Creature1_G,Creature1_G7 9:1:kill 32:2:kill; wait; grep -a "crash\]" ../../runtime/journey[1-4].log
