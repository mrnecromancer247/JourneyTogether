#!/bin/sh
# glide.sh <level> <picture> [seconds] [wait]: load a level in the running copies and look for sliding travellers at its start; frame series from copies 1 and 3 (console "@oldpose" switches the fix off and on)
for c in 1 2 3 4; do sh lua.sh $c "game:QueueLevel('Level_$1',true,true)" & done; wait
python anims.py ${3:-11} > ../../runtime/glide_$2.txt 2>&1 &
sleep ${4:-5}; for c in 1 3; do python burst.py $c $2$c 6 0.15 ${BOX:-0.05 0.2 0.95 0.95} & done; wait
cut -c1-${CUT:-210} ../../runtime/glide_$2.txt; python hosts.py | cut -c1-22 | tr '\n' ' '; echo
