#!/bin/sh
# Close the test copies, build, put the result in test/; fails loudly.
cd /d/DEV/JourneyTogether/mod; sh tests/stop.sh; cmd //c "D:\\DEV\\JourneyTogether\\mod\\build.bat" > build/log.txt 2>&1; grep -aq deployed build/log.txt && echo built || { grep -a "error" build/log.txt; echo "BUILD FAILED"; exit 1; }
