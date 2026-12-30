#!/bin/sh
# package.sh: what the players get: dist/JourneyTogether/ and dist/JourneyTogether.zip. Build the mod first (mod/compile.sh).
cd "$(dirname "$0")"; sh build.sh || exit 1; D=../dist/JourneyTogether; rm -rf "$D" ../dist/JourneyTogether.zip; mkdir -p "$D/JourneyTogether"
cp build/JourneyTogether.exe "$D/" && cp ../mod/build/libScePad.dll README.txt "$D/JourneyTogether/" && cp VERSION "$D/JourneyTogether/version.txt" || exit 1
python - "$D" <<'P'
import sys,os,zipfile
d=sys.argv[1]
with zipfile.ZipFile(d+'.zip','w',zipfile.ZIP_DEFLATED) as z:
    for r,_,f in os.walk(d):
        for n in sorted(f): p=os.path.join(r,n); z.write(p,os.path.relpath(p,d).replace('\\','/'))
print(*zipfile.ZipFile(d+'.zip').namelist(),sep='\n')
P
