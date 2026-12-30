#!/bin/sh
# guardseq.sh: the guardian goes for traveller 4, then traveller 3 walks into the next zone; places of both guardians in all copies (copies must be in Level_Cave)
cd /d/DEV/JourneyTogether/mod/tests; for c in 1 2 3; do sh tp.sh $c $((241+c)) 62 678; done; sh tp.sh 4 232 62 655; sleep 1; python fire.py 1 Cave Branch7_G1; sleep ${1:-26}
sh tp.sh 3 225 62 703; (sleep 7; sh tp.sh 3 214 62 703) & python carpets.py Cave ${2:-30} patrol_guardian:Creature1_G Creature1_G7 | sed 's/patrol_guardian:Creature1_G //; s/Creature1_G7 //; s/off owner//g; s/copy //; s/host//g; s/partner//g; s/()//' | awk 'NR%30<5' | paste - - - - - | cut -c1-290
grep -a "guardian \(attack\|hits\)\|event 530\|crash" ../../runtime/journey[1-4].log | cut -d/ -f3 | cut -c1-110
