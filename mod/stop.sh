#!/bin/sh
# Stop only the test copies started by run.ps1 (their ids are in runtime/pid1..4)
cd /d/DEV/JourneyTogether/runtime; for n in 1 2 3 4; do [ -f pid$n ] && powershell -Command "Get-Process -Id $(cat pid$n) -ErrorAction SilentlyContinue | Where-Object { \$_.Path -like 'D:\\DEV\\JourneyTogether\\test\\*' } | ForEach-Object { \$_ | Stop-Process; [void]\$_.WaitForExit(8000) }" & done; wait; rm -f pid[1-4]
