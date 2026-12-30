#!/bin/sh
# faces.sh <picture>: four running copies in one party on Level_Barrens: travellers in a row, every camera turned to their faces
cd /d/DEV/JourneyTogether/mod/tests; for c in 1 2 3 4; do sh tp.sh $c "$(python -c "print(253.2+$c*0.9)")" 28 533; done; sleep 2
python pad.py 1,2,3,4 NONE 0.3 0 1; sleep 4; python pad.py 1,2,3,4 NONE ${TURN:-2.2} 0 0 1 0; sleep 0.7
powershell -ExecutionPolicy Bypass -File shotfull.ps1 -Out D:/DEV/JourneyTogether/runtime/shots >/dev/null; python shotgrid.py $1 0.2 0.3 0.8 0.9
