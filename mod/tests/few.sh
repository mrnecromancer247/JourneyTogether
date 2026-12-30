#!/bin/sh
# few.sh <2|3>: a party of two or three: starts in the Desert, sits at its altar, then the last copy leaves the level for all; places in the Canyon and on the mountain
cd /d/DEV/JourneyTogether/mod/tests; R=../../runtime; N=$1; sh stop.sh; rm -f $R/mark*; [ $N = 2 ] && F=1-2 A=1,2 L="1 2" || F=1-2_2-3 A=1,2,3 L="1 2 3"
W=1280 H=720 sh scenario.sh Level_Desert $N $F || exit 1; sh lua.sh 1 '@invite'; [ $N = 3 ] && { sleep .7; sh lua.sh 2 '@invite'; }; sleep 3
for c in 1 2 3 4; do echo 0 > $R/mark$c; done; python fire.py $A Desert Branch2_G; sleep 1; timeout 45 sh sitall.sh "$L" 2>/dev/null | cut -c1-100; sleep 1; sh views.sh; cp $R/shots/all.png $R/shots/few$N.png
python fire.py $N Desert ChangeLevel_G; sleep 10; python slide.py Canyon 5 2.4 | cut -c1-90; python slide.py Mountain 9 4 | cut -c1-90; grep -a "leaves for\|leaving for\|crash" $R/journey[1-4].log | cut -c12-110
