#!/bin/sh
# With copies 1 and 2 connected: separate by 300+ m, disconnect on copy $1 (default 1), expect a clean reconnect.
cd /d/DEV/JourneyTogether/mod/tests; R=../../runtime; W=${1:-1}
ST='local pb=game:playerBarn() local r=pb:GetRemoteDude() local a=pb:GetLocalDude():GetPos() local s="none" if r then local b=r:GetPos() s=string.format("%.0f m",math.sqrt((a[1]-b[1])^2+(a[2]-b[2])^2+(a[3]-b[3])^2)) end out("STATUS",game:GetCurrentLevelString(),"multiplayer",pb:IsMultiplayer(),"distance",s)'
status() { for c in 1 2; do sh lua.sh $c "$ST"; done; sleep 1; for c in 1 2; do echo "$1 copy $c: $(grep -a STATUS $R/journey$c.log | tail -1 | cut -c1-120)"; done; }
[ -n "$2" ] || sh lua.sh 2 'local d=game:playerBarn():GetLocalDude() local p=d:GetPos() d:DebugTeleport({p[1]+150,p[2]+60,p[3]+250,1},game:cameraSystem())'
sleep 3; status before; sh lua.sh $W 'game:matchmaker():Disconnect()'
sleep 1; status "just after"
sleep ${3:-14}; status after
for c in 1 2; do echo "== $c"; grep -aE "Lobby [0-9a-f]|CreateLobby|accept|close P2P|hung|error" $R/journey$c.log | tail -9 | cut -c1-120; done
