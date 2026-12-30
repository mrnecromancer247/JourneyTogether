#!/bin/sh
# Start-up stability: ./starts.sh <rounds>. Each round starts four copies with the menu and four without it, and watches the first seconds of loading.
cd /d/DEV/JourneyTogether/mod/tests; R=../../runtime; one=0; two=0
for r in $(seq ${1:-3}); do for m in with without; do rm -f $R/journey[1-4].log; [ $m = with ] && unset JT_NOMENU || export JT_NOMENU=1
 powershell -ExecutionPolicy Bypass -File run.ps1 -Copies 4 >/dev/null; sleep 4; n=$(grep -al 'mod\] loaded' $R/journey[1-4].log | wc -l); [ $n = 4 ] || echo "round $r $m menu: only $n of 4 started"
 c=$(grep -ah 'crash\]' $R/journey[1-4].log); [ -n "$c" ] && { k=$(echo "$c" | grep -c ' at '); [ $m = with ] && one=$((one+k)) || two=$((two+k)); echo "$m menu: $c"; }; sh stop.sh; done; done
echo "rounds of four copies: $1; crashes with the menu $one, without it $two"
