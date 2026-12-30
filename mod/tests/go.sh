#!/bin/sh
# Build, then start the scenario only if the build succeeded: ./go.sh <level> <copies> [friends]
cd /d/DEV/JourneyTogether/mod/tests; cmd //c "D:\\DEV\\JourneyTogether\\mod\\build.bat" > ../build/log.txt 2>&1; grep -aE "error|warning" ../build/log.txt; grep -aq deployed ../build/log.txt || { echo "BUILD FAILED"; exit 1; }
sh scenario.sh "$@"
