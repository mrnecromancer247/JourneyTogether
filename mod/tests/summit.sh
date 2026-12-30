#!/bin/sh
# summit.sh [build]: start four copies on the mountain and lead all of them to the Summit, as they arrive in the real game
sh stop.sh; sh four.sh Level_Mountain 1 $1 2>&1 | grep -iE "error|crash|unexpected|timeout|FAILED"; (sh awake.sh 110 >/dev/null 2>&1 &); sleep 1; python fire.py 1,2,3,4 Mountain ChangeLevel1_G1
for t in $(seq 20); do sleep 1; [ "$(sh state.sh | grep -c Summit)" = 4 ] && break; done; echo "on the summit after $t s"; python hosts.py | cut -c1-26
