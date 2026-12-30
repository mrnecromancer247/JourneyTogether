#!/bin/sh
# begin4.sh <Level_X>: four copies at 720x480 in a grid on the main monitor, one party, waits until every pair is linked (at most 75 s)
cd /d/DEV/JourneyTogether/mod/tests; (W=720 H=480 sh four.sh $1 1 > ../../runtime/start.txt 2>&1 &); sleep 12; for i in 1 2 3 4 5 6 7 8 9 10 11 12; do powershell -ExecutionPolicy Bypass -File tile.ps1 -Go | grep -c 736x; [ "$(python hosts.py 2>/dev/null | grep -c 'linked 1')" = 4 ] && break; sleep 3; done | tail -1; grep -a crash ../../runtime/start.txt; python hosts.py | cut -c1-24
