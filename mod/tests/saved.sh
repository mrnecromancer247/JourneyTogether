#!/bin/sh
# saved.sh: time of the last write of every copy's own save, and what the log says about it
cd /d/DEV/JourneyTogether/test/JourneyTogether/saves; stat -c '%y %n' SAVE?.BIN | cut -c12-19,36-; cd /d/DEV/JourneyTogether/runtime; grep -a "\[save\]" journey[1-4].log | grep -v opened | tail -${1:-8} | cut -c1-110
