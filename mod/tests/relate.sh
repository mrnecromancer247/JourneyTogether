#!/bin/sh
# relate.sh <rounds>: a party of three: players leave and come back in quick turns; after each round: how long until a pair is whole again (at most 60 s) and does everybody see everybody
cd /d/DEV/JourneyTogether/mod/tests; R=../../runtime; for r in $(seq $1); do for c in 2 3; do sh lua.sh $c '@leave'; sleep 3; sh lua.sh $((c-1)) '@invite'; sleep 5; done; t=$(date +%s)
for i in $(seq 30); do n=$(python hosts.py 2>/dev/null | grep -c "linked 1"); [ $n = 2 ] && break; sleep 2; done; echo "round $r: linked $n of 3 after $(($(date +%s)-t)) s, repairs $(cat $R/journey[1-3].log | grep -ac 'nobody calls')"; done; python triopose.py; grep -a "crash\]" $R/journey[1-3].log | head -3
