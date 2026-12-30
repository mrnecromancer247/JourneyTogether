#!/bin/sh
# Which level every test copy is in and whom it sees: ./state.sh
cd /d/DEV/JourneyTogether/mod/tests; for c in 1 2 3 4; do sh lua.sh $c 'local pb=game:playerBarn() local p=pb:GetLocalDude():GetPos() out("STATE",game:GetCurrentLevelString(),string.format("%.0f %.0f %.0f",p[1],p[2],p[3]),"pair",pb:IsMultiplayer())'; done; sleep .5
for c in 1 2 3 4; do L=../../runtime/journey$c.log; echo "copy $c: $(grep -a STATE $L | tail -1 | cut -d' ' -f2-) | sees $(awk '/slot [0-9] appears/{for(i=1;i<NF;i++)if($i=="slot")s[$(i+1)]=1} /slot [0-9] disappears/{for(i=1;i<NF;i++)if($i=="slot")s[$(i+1)]=0} /unloaded/{delete s} END{n=0;for(k in s)n+=s[k];print n}' $L) extras"; done
