#!/bin/sh
# Put a test copy somewhere: ./tp.sh <copy> <x> <y> <z>
cd /d/DEV/JourneyTogether/mod/tests; sh lua.sh $1 "local d=game:playerBarn():GetLocalDude() d:DebugTeleport({$2,$3,$4,1},game:cameraSystem())"
