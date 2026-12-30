#!/bin/sh
# Take the four running copies to the altar of a level and start the seating: ./altars.sh <level> <picture name>
cd /d/DEV/JourneyTogether/mod/tests; case $1 in Barrens) B=Branch5_G1; P="253 48 692";; Desert) B=Branch5_G; P="244 78 718";; Canyon) B=Branch8_G; P="126 463 910";; Cave) B=Branch49_G; P="245 7 965";; Ruins) B=Branch24_G; P="238 134 639";; esac
[ -n "$NOQ" ] || for c in 1 2 3 4; do sh lua.sh $c "game:QueueLevel('Level_$1',true,true)"; done; [ -n "$NOQ" ] || sleep ${W0:-12}
if [ -n "$B" ]; then set -- $1 $2 $P; for c in 1 2 3 4; do sh tp.sh $c $(($3+c)) $4 $5; done; sleep 2.5; python pad.py 1,2,3,4 NONE 0.15 0 1; python fire.py 1,2,3,4 $1 $B; sleep ${W4:-4}; fi
sh views.sh; cp ../../runtime/shots/all.png ../../runtime/shots/$2.png; grep -ah "crash" ../../runtime/journey[1-4].log
