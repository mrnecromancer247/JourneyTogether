#!/bin/sh
# savecheck.sh: with four copies running, make each save; the own saves must change, the players' own must not. Copies 1, 3: cloud on; 2, 4: off.
cd /d/DEV/JourneyTogether/mod/tests; R=../../runtime; O=../../test/JourneyTogether/saves
for c in 1 2 3 4; do md5sum "$R/save$c/Annapurna Interactive/Journey/Steam/SAVE.BIN" $O/SAVE$c.BIN; done > $R/before.md5
T=$(date +%s); for c in 1 2 3 4; do sh lua.sh $c "out('save',pcall(function() game:SaveToFile() end))"; done; sleep 3
for c in 1 2 3 4; do M=$O/SAVE$c.BIN; [ $(stat -c %Y $M) -ge $T ] && w=written || w="NOT WRITTEN"
 md5sum "$R/save$c/Annapurna Interactive/Journey/Steam/SAVE.BIN" | grep -qF "$(cut -d' ' -f1 $R/before.md5 | sed -n $((c*2-1))p)" && m=untouched || m="CHANGED"
 echo "copy $c: own save $w ($(stat -c %s $M) bytes), player's save $m"; grep -a "\[save\]" $R/journey$c.log | cut -c14- | sort | uniq -c; done
