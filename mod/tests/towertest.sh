#!/bin/sh
# towertest.sh <together|inturn>: Desert afresh, finds forgotten; copies 1 3 4 2 take the symbol on the tower at once or one after another; every scarf is watched
cd /d/DEV/JourneyTogether/mod/tests; for n in 1 2 3 4; do sh lua.sh $n "game:QueueLevel('Level_Desert',true,true)" & done; wait; sleep 11; python found.py clear | cut -c1-60; (sh awake.sh 36 >/dev/null 2>&1 &)
python grow.py 30 > ../../runtime/grow.txt & 
up(){ python put.py $1 $2 70.6 $3 .5; }
if [ "$1" = together ]; then up 1 361 500.3 & up 4 359.8 500.3 & up 3 360.4 501 & up 2 360.4 499.6 & sleep 1; else for n in 1 3 4 2; do up $n 360.4 500.8; sleep 6; done; fi
wait; cat ../../runtime/grow.txt; grep -a "symbol 3 found$\|crash" ../../runtime/journey?.log | tail -${2:-4} | cut -c12-80
