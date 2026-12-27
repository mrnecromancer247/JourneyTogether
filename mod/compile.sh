#!/bin/sh
# compile.sh: build only, a few seconds; errors are shown and the exit code tells whether to go on
cd /d/DEV/JourneyTogether/mod; cmd //c "D:\\DEV\\JourneyTogether\\mod\\build.bat" > build/log.txt 2>&1; grep -aE "error" build/log.txt; grep -aq deployed build/log.txt && echo built || { tail -3 build/log.txt; echo "BUILD FAILED"; exit 1; }
