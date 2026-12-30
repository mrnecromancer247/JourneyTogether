#!/bin/sh
# cavestart.sh: four fresh copies in the Canyon, then the change into the Cave for all at once; ends when both pairs are linked there
cd /d/DEV/JourneyTogether/mod/tests; sh four.sh Level_Canyon 1 >/dev/null 2>&1; for c in 1 2 3 4; do sh lua.sh $c "game:QueueLevel('Level_Cave',true,true)"; done
for i in $(seq 40); do sleep 1; [ $(grep -a "level 4 epoch" ../../runtime/journey[1-4].log | wc -l) -ge 4 ] && [ $(python hosts.py | grep -c 'linked 1') = 4 ] && break; done; python hosts.py | cut -c1-27 | tr '\n' ' '; echo "after $i s"; grep -a crash ../../runtime/journey[1-4].log
