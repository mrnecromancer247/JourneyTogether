#!/bin/sh
# hits.sh: what every copy logged about guardian attacks, and all scarf lengths
cd /d/DEV/JourneyTogether/mod/tests; for n in 1 2 3 4; do echo "copy $n: $(grep -a 'guardian \(attack\|hits\)\|crash' ../../runtime/journey$n.log | tail -${1:-5} | cut -c1-12,20-92 | tr '\n' ';')"; done; python maxscarf.py | tail -4 | cut -c1-95
