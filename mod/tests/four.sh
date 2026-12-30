#!/bin/sh
# Four connected copies + one picture of all views: ./four.sh [level] [seconds before the picture] [build]
cd /d/DEV/JourneyTogether/mod/tests; export W=${W:-720} H=${H:-480}; sh stop.sh; S='D:/DEV/JourneyTogether/runtime/shots'
if [ -n "$3" ]; then sh go.sh ${1:-Level_Desert} 4 1-2_2-3_3-4 || exit 1; else sh scenario.sh ${1:-Level_Desert} 4 1-2_2-3_3-4 || exit 1; fi
[ "$W" = 720 ] && powershell -ExecutionPolicy Bypass -File tile.ps1 -Go >/dev/null; powershell -ExecutionPolicy Bypass -File mute.ps1 >/dev/null # comfortable to watch on one monitor, and silent
sh lua.sh 1 '@invite'; sleep 0.7; sh lua.sh 2 '@invite'; sleep 0.7; sh lua.sh 3 '@invite'; sleep ${2:-3}
python check4.py 0.5; sh views.sh; grep -a "crash" ../../runtime/journey[1-4].log
