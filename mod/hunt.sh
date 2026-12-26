#!/bin/sh
# Start the level with four players again and again until memory damage or a crash shows up: JT_GUARD=1 ./hunt.sh <rounds>
cd /d/DEV/JourneyTogether/mod; export W=1280 H=720
for r in $(seq $1); do sh stop.sh; sh scenario.sh Level_Desert 4 1-2_2-3_3-4 | tail -1; for c in 1 2 3; do sh lua.sh $c '@invite'; sleep 0.7; done; sleep 7
  alive=$(powershell -Command "(Get-Process -Id $(cat ../runtime/pid1),$(cat ../runtime/pid2),$(cat ../runtime/pid3),$(cat ../runtime/pid4) -ErrorAction SilentlyContinue).Count"); echo "round $r alive $alive"
  if grep -aq "overwritten\|crash\]" ../runtime/journey[1-4].log || [ "$alive" != 4 ]; then mkdir -p ../runtime/hunt; cp ../runtime/journey[1-4].log ../runtime/hunt/; for t in 1 2 3 4 5 6 7 8; do for x in /c/ProgramData/Microsoft/Windows/WER/ReportQueue/AppCrash_Journey*/*.mdmp /c/ProgramData/Microsoft/Windows/WER/Temp/*.mdmp; do [ -r "$x" ] && [ -s "$x" ] && cp "$x" ../runtime/hunt/wer.dmp 2>/dev/null && break 2; done; sleep 1; done; mv ../runtime/crash[1-4].dmp ../runtime/hunt/ 2>/dev/null; ls -la ../runtime/hunt/*.dmp; grep -a "overwritten\|crash\]" ../runtime/journey[1-4].log | cut -c1-900; break; fi; done; sh stop.sh; echo hunt over
