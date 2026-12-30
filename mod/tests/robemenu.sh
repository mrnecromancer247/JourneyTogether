#!/bin/sh
# robemenu.sh [plain]: two copies in the title menu (both travellers sit), in one party; how much the robes tremble. plain = the game without the mod's players.
cd /d/DEV/JourneyTogether/mod/tests; R=../../runtime; sh stop.sh; rm -f $R/journey[1-4].log; [ "$1" = plain ] && export JT_NOMULTI=1
powershell -ExecutionPolicy Bypass -File run.ps1 -Copies 2 -Friends 1-2 -W 720 -H 480 >/dev/null; for i in $(seq 40); do sleep 1; [ $(cat $R/journey[12].log 2>/dev/null | grep -ac "console ready") -ge 2 ] && break; done; powershell -ExecutionPolicy Bypass -File mute.ps1 >/dev/null; powershell -ExecutionPolicy Bypass -File tile.ps1 -Go >/dev/null 2>&1; sleep 4
[ "$1" = plain ] || sh lua.sh 1 '@invite'; sleep 9; python jitter.py 4 1 2 | grep -v median; grep -a "crash\]\|tangled\|calmed" $R/journey[12].log | cut -c1-110 | tail -4
