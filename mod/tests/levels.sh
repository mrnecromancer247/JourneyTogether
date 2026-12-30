#!/bin/sh
# levels.sh <changes> [seconds between]: change the level again and again in all four running copies, to catch the rare sound crash; says how many copies are alive
cd /d/DEV/JourneyTogether/mod/tests; set -- $1 ${2:-5}; n=0; for l in $(python -c "print(' '.join((['Desert','Mountain','Barrens','Summit','Canyon','Ruins','Cave']*20)[:$1]))"); do
for c in 1 2 3 4; do sh lua.sh $c "game:QueueLevel('Level_$l',true,true)" & done; wait; sleep $2; n=$((n+1)); grep -aq "\[crash\] at" ../../runtime/journey[1-4].log && break; done
echo "$n changes; crashes:"; grep -a "\[crash\]" ../../runtime/journey[1-4].log | cut -c1-170 | head -4
