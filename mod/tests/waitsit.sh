#!/bin/sh
# waitsit.sh [seconds]: wait until all four sit (idle travellers do after about a minute and a half) and everybody sees it
cd /d/DEV/JourneyTogether/mod/tests; for i in $(seq $((${1:-100}/4))); do n=$(python sitslide.py .3 now | grep -c ": Med"); [ $n = 16 ] && break; sleep 3; done; echo "sitting: $n of 16"
