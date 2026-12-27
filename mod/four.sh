#!/bin/sh
# Four connected copies + one picture of all views: ./four.sh [level] [seconds before the picture] [build]
cd /d/DEV/JourneyTogether/mod; export W=${W:-1280} H=${H:-720}; sh stop.sh; S='D:/DEV/JourneyTogether/runtime/shots'
if [ -n "$3" ]; then sh go.sh ${1:-Level_Desert} 4 1-2_2-3_3-4 || exit 1; else sh scenario.sh ${1:-Level_Desert} 4 1-2_2-3_3-4 || exit 1; fi
sh lua.sh 1 '@invite'; sleep 0.7; sh lua.sh 2 '@invite'; sleep 0.7; sh lua.sh 3 '@invite'; sleep ${2:-3}
python check4.py 0.5; sh views.sh; grep -a "crash" ../runtime/journey[1-4].log
