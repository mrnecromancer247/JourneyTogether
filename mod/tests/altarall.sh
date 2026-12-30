#!/bin/sh
# altarall.sh <level> <x> <y> <z> <controls element> <zone>: the altar with four: one sits, stands, sits again; then all; a push during the vision must not raise anybody
cd /d/DEV/JourneyTogether/mod/tests; L=../../runtime; sh altarone.sh $1 $2 $3 $4 $5 $6 ${7:-12} $8
python light.py $1 Timeline25_G $6 2>/dev/null | grep -oE "copy .|hull on ." | tr '\n' ' '; echo; for c in 2 3 4; do python pad.py $c NONE .3 0 1; done
sh altar.sh "2 3 4" $2 $3 $4 | grep -v "sees\|see$"; sleep 2; echo "- push during the vision"; python pad.py 1,2,3,4 NONE 1 0 -1; sleep 1; for c in 1 2 3 4; do echo "copy $c: stood up $(tail -n +$(($(cat $L/mark$c)+1)) $L/journey$c.log | grep -a -A99 'vision begins' | grep -ac 'standing up'), vision $(tail -n +$(($(cat $L/mark$c)+1)) $L/journey$c.log | grep -ac 'vision begins')"; done
