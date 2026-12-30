#!/bin/sh
# seatall.sh <x> <y> <z>: all four to the altar at that place: copy 1 lights it with a song, then each is put beside the circle and walks in; nobody who sits is touched. About 25 s
cd /d/DEV/JourneyTogether/mod/tests; R=../../runtime; sat(){ grep -a "seated at\|standing up\|vision is over\|level [0-9]* epoch" $R/journey$1.log | tail -1 | grep -c "seated at"; }
python put.py 1 $1 $2 $3 .8 >/dev/null; sleep .5; python pad.py 1 B 1.6; sleep 1.5
for k in 1 2 3; do for c in 1 2 3 4; do [ $(sat $c) = 1 ] || { [ $k = 1 ] && [ $c != 1 ] && python put.py $c $1 $2 $3 .6 >/dev/null; [ $k = 1 ] || python pad.py $c NONE 1.2 0 -1; sleep .3; [ $(sat $c) = 1 ] || python seek.py $c $1 $3 .3 5 >/dev/null; sleep .6; }; done; s=$(for c in 1 2 3 4; do sat $c; done | tr -d '\n'); echo "seated $s"; [ $s = 1111 ] && break; done
