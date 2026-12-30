#!/bin/sh
# warm.sh <title>: set everybody's coldness to 0.79 (needs limits 0.75..0.80), wait 5 s: near 0.80 = nobody warms, falling to 0.75 = being warmed
cd /d/DEV/JourneyTogether/mod/tests; python cold.py 5 set=0.79 > /tmp/warm.txt; echo "$1: $(grep '^copy' /tmp/warm.txt | sed -n '1,4p' | cut -d' ' -f4 | tr '\n' ' ') -> $(grep '^copy' /tmp/warm.txt | tail -4 | cut -d' ' -f4 | tr '\n' ' ') (travellers 1 2 3 4)"
