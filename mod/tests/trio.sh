#!/bin/sh
# trio.sh start <Level_X>: a party of three (red, turquoise, green), windows tiled, silent
# trio.sh altar <level>: the three go to the altar of a level, vision, picture after it (runtime/shots/trio_<level>.png), poses on every screen
cd /d/DEV/JourneyTogether/mod/tests; R=../../runtime
if [ "$1" = start ]; then sh stop.sh; W=720 H=480 sh scenario.sh ${2:-Level_Desert} 3 1-2_2-3 | tail -1; powershell -ExecutionPolicy Bypass -File tile.ps1 -Go >/dev/null; powershell -ExecutionPolicy Bypass -File mute.ps1 >/dev/null
sh lua.sh 1 '@invite'; sleep 1; sh lua.sh 2 '@invite'; sleep 6; sh lua.sh 2 '@colour 1'; sh lua.sh 3 '@colour 2'; sleep 2; python check4.py .3 | cut -c1-230; exit; fi
case $2 in Barrens) B=Branch5_G1; P="253 48 692";; Desert) B=Branch5_G; P="244 78 718";; Canyon) B=Branch8_G; P="126 463 910";; Cave) B=Branch49_G; P="245 7 965";; Ruins) B=Branch24_G; P="238 134 639";; esac
L=$2; for c in 1 2 3; do sh lua.sh $c "game:QueueLevel([[Level_$L]],true,true)" & done; wait; sleep 9; set -- $P; for c in 1 2 3; do wc -l < $R/journey$c.log > $R/mark$c; sh tp.sh $c $(($1-2+c)) $2 $(($3-6)); done; sleep 2.5; python pad.py 1,2,3 NONE 0.15 0 1; python fire.py 1,2,3 $L $B >/dev/null; sleep 4
sh altar.sh "1 2 3" $1 $2 $3 >/dev/null; n=0; for c in 1 2 3; do t="$(tail -n +$(($(cat $R/mark$c)+1)) $R/journey$c.log)"; echo "$t" | grep -aq "everybody sits" && n=$((n+1)); echo "copy $c: $(echo "$t" | grep -a "seated\|crash" | cut -c14-70 | tr '\n' ';')"; done; echo "$L: vision in $n of 3"
