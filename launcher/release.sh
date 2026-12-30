#!/bin/sh
# release.sh <notes file>: publishes dist/JourneyTogether.zip as the version in VERSION. Run package.sh, commit and push first.
# The file name must stay JourneyTogether.zip: the launchers look for it. The version is in the label shown on the release page.
cd "$(dirname "$0")"; V=$(cat VERSION); N=$(echo "$V" | sed 's/-beta/ beta/'); [ -f "$1" ] || { echo "give a file with the notes"; exit 1; }
[ "$(unzip -p ../dist/JourneyTogether.zip JourneyTogether/version.txt | tr -d '\r\n')" = "$V" ] || { echo "the archive is of another version: run package.sh"; exit 1; }
gh release create "v$V" "../dist/JourneyTogether.zip#JourneyTogether $N (zip)" --target main --latest --title "JourneyTogether $N" --notes-file "$1"
