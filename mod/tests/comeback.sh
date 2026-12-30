#!/bin/sh
# comeback.sh <seconds before the return>: copy 2 of a party of three dies and is started anew by the invite line ("Join game" in Steam); the lobby lists it for a minute (net.txt, 4th number). Then: who is where, on every screen.
cd /d/DEV/JourneyTogether/mod/tests; R=../../runtime; echo "0 0 0 60" > $R/net.txt; sleep 1.2; L=$(grep -a "\[party\] entered" $R/journey1.log | tail -1 | tr -d '\r' | grep -oE "[0-9a-f]+$"); D=$(python -c "print(int('$L',16))")
P=$(cat $R/pid2); powershell -Command "Get-Process -Id $P | Where-Object { \$_.Path -like 'D:\\DEV\\JourneyTogether\\test\\*' } | Stop-Process -Force"; sleep $1
powershell -ExecutionPolicy Bypass -File run.ps1 -Exe Journey.exe.unpacked.exe -First 2 -Copies 2 -Friends 2-3 -W 720 -H 480 -GameArgs "+connect_lobby $D"; sleep 10; powershell -ExecutionPolicy Bypass -File mute.ps1 >/dev/null; powershell -ExecutionPolicy Bypass -File tile.ps1 -Go >/dev/null 2>&1
for i in $(seq 14); do grep -aq "beside the host\|could not get\|no way" $R/journey2.log && break; sleep 3; done; sleep 4; python triopose.py; grep -a "beside\|host is\|no way\|stood up\|seated\|crash" $R/journey2.log | cut -c1-110
