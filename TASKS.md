# Notes for whoever works on the mod next

The whole picture: `STATUS.md`. The mod is in `mod/`, its test scripts in `mod/tests/` (run them from anywhere, they find their folder), the launcher in `launcher/`.

## Where it stands

- The whole game was walked by four copies on one computer, from the Graveyard to the credits.
- The launcher is written. **Next: real Steam**, the order is in `STATUS.md`, "Not checked".

Not checked:
- The fade of the screen: Graveyard to Barrens, Barrens to Desert, Desert to Canyon, Cave to Temple.
- Frozen scarves: one strip was checked.
- The middle of the Mountain and the flight on the Summit with four.
- Creatures of the Canyon led by the guest of a pair (`varowner.py` shows which); one player entering the Cave early.
- Real Steam and its achievements.

## How to test

- Build: `sh mod/compile.sh`. Four copies: `sh mod/tests/four.sh Level_Cave`, they place themselves 2 by 2 and without sound. Close: `sh mod/tests/stop.sh`.
- Send no commands to the copies (`lua.sh`, `state.sh`) until `four.sh` has written `sees`: a command during loading crashes a copy.
- `sh mod/tests/lua.sh <copy> "game:QueueLevel('Level_Cave',true,true)"`: load a level. For a party send it to all four.
- `python mod/tests/check4.py 0.5`: who sees whom. `sh mod/tests/views.sh`: a picture of all windows in `runtime/shots/all.png`.
- `sh mod/tests/awake.sh <seconds>`: keeps the travellers from falling asleep. `sh mod/tests/seatall.sh x y z`: seats everybody at an altar; if it says `seated 0000`, the level was still showing its intro, repeat.
- Three players: `sh mod/tests/trio.sh start Level_Desert`, `sh mod/tests/trio.sh altar Canyon`. Crash and return: `sh mod/tests/comeback.sh 7`. No strangers: `sh mod/tests/alone.sh`.
- Change of the leader: `sh mod/tests/fishfew.sh 4 1-2_2-3_3-4_4-1 "1 2 3" 56 4:1:@leave 16:4:@invite 32:0:stale 34:1:kill 45:2:kill` for carpets, `sh mod/tests/leadercave.sh` for guardians.
- The whole Cave: `sh mod/tests/cavestart.sh`, then `attack1.sh` and `cavehop.sh`. Big carpets: `sh mod/tests/ridestart.sh`, after the vision `python mod/tests/ride.py 34`.
- Songs, lifting, scarf: `fishtest.sh`, `fishsong.sh`, `fishlift.py`, `fishcharge.py`. Achievements: `python mod/tests/ach.py` shows what was given and what waits for the end.
- Release: raise `launcher/VERSION`, `sh launcher/package.sh`, commit and push, then `sh launcher/release.sh <notes file>`. The archive is always named `JourneyTogether.zip` (the launchers look for it), the version is in its label.
- Launcher: `sh launcher/build.sh test`, `sh launcher/package.sh`, then `python launcher/check.py <empty folder>`.

## Rules

- Everything in the repository and in the programs is in English. Talk to the user in Russian, simply.
- When the user takes over the controls, stop the walking scripts at once, release the sticks and wait.
- Close only programs you started.
- Split long commands into parts of about a minute, but skip no checks.
- Do not write "checked" if the code changed after the check: check again.
- Do not touch real saves and strangers' lobbies, work only in `test/`.
- Windows not larger than 1280x720.
- What one player finds (symbols, murals) is not credited to the others.
- Commit and push only when asked.
- Update `STATUS.md` after every fix.
- The party version (`VER` in `party.cpp`) goes up when old and new mods must not connect; `launcher/VERSION` goes up with every release.
