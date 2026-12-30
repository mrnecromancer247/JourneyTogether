#!/bin/sh
# Players leave and come back again and again: ./churn.sh <rounds>   (four copies must be in one party)
cd /d/DEV/JourneyTogether/mod/tests; S='D:/DEV/JourneyTogether/runtime/shots'
for r in $(seq $1); do c=$((r%3+2)); sh lua.sh $c '@leave'; sleep 1; sh lua.sh $((c-1)) "@invite"; sleep 1.6; grep -aq "crash\]\|overwritten" ../../runtime/journey[1-4].log && break; done
echo "rounds done: $r"; grep -a -c "appears" ../../runtime/journey[1-4].log; grep -a "crash\]\|overwritten" ../../runtime/journey[1-4].log | cut -c1-700 | head; python check4.py 0.2 | cut -c1-230
