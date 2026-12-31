# JourneyTogether: what is checked and what is next

As of 2026-12-30.

Everything below was checked with test copies of the game on one computer (four, unless said otherwise), not through real Steam.

## Checked

### Network and general

- [x] The party menu in the game (F1 or both sticks), inviting and leaving
- [x] All four see each other; everybody is connected to everybody directly, not through a host
- [x] Singing, charging each other's scarves, glow of the scarf and the robe
- [x] Flying carpets, murals, exits and level changes
- [x] Frequent level changes: no crashes since the sound fix (the crash is rare, so no full guarantee)
- [x] The ordinary `Journey.exe`: four copies, 3 times leaving and returning, 9 level changes, no crashes
- [x] An invited friend is taken to the level of whoever invited: from the main menu, from another level, from pause, and when the game is started by the invite. They appear beside the inviter
- [x] The mod's own save next to `Journey.exe` (since 2026-12-30 in `JourneyTogether/saves`): begins as a copy of the ordinary one, which does not change; checked with the cloud, without it and without any save (the cloud in the tests is not real)
- [x] The crash in the Canyon caused by taking over the guardians is fixed
- [x] The symbol on the chest is seen by all four and does not shine through whoever stands in front
- [x] At an altar one can stand up with the stick until everybody sits, and sit down again (checked in the Desert)
- [x] The first to walk into the light leads everybody, with a line on the screen: exits of the Desert, Canyon, Cave, Temple and Mountain, one portal, two portals at once (the exit was switched on by a script, not on foot)
- [x] Symbols and murals are saved at once, within about two seconds, and stay after a restart
- [x] All 9 murals open with a song and count for everybody who stands in front of the mural. A latecomer sings for themselves after the others already have it (checked in the Desert)
- [x] Everybody takes a scarf symbol for themselves; all four see the flash, the signs fly to the finder
- [x] At the start of a level the travellers do not merge; on the Mountain they walk two by two and do not hit the walls
- [x] The vision waits for everybody with three and with two players (Desert)
- [x] Zones and objects that change the world in the Desert, Canyon, Cave, Temple, Mountain and Summit: the fourth traveller went round them, events began in the same way for the partner and for the other pair (**the objects are checked, the way to them on foot is not**: a script moved the traveller; level events were compared, not the picture)
- [x] The four cages with flags in the Canyon: each opened by another traveller, the counter reached four for everybody
- [x] Whole exits: four sit at the altar, vision, stand up, one walks into the light, all are on the new level and see each other: Canyon, Cave, Temple. In the Desert all four walked to the carpets and flew to the Canyon
- [x] Mountain to Summit on foot: four climbed the last slope, the scene is shared, the Summit loaded for everybody
- [x] The flight on the Summit with four and with three, the walk to the light, the credits: everybody sees everybody. A script moved some of them over parts of the way: the third traveller at the bottom (with four), from the waterfall to the last path (with three), the start of the last path
- [x] The crash in the cloth computation (`1e03d9`) is fixed: it is a race in the game itself, more frequent with four travellers. Test by shaking the cloth: without the fix all four copies crash within 8 to 11 s, with it 45 s without a crash
- [x] An invited friend appears beside the inviter on the Summit (after their own intro, about 85 s) and in the Graveyard. It did not work on the Summit before, fixed
- [x] Standing up at an altar without waiting for the others, and sitting down again: Canyon, Cave, Temple, Graveyard
- [x] Bad network (2026-12-30, simulated between copies on one computer): ping 120; 120 to 200 with 2 % loss; 200 to 400 with 5 % loss. Nobody dropped out. Friends are seen about 0.3 / 0.4 / 0.6 m behind, everybody sees the songs, 9 times leaving and returning on each of the last two networks, altar and vision with four at 120 to 200. Guardians in different copies differ by 1 to 3 m (0.3 m without delay)
- [x] Robe colours on a bad network: different ones at once; the same colour at the same moment (one gets it, the others are red); leaving and returning. Everybody sees the same
- [x] Robe colours in the visions (2026-12-30, four different colours, from pictures): all six levels with an altar: Graveyard, Bridge, Desert, Canyon, Cave, Temple. In the vision everybody has their own colour, the white figure stays white; after it the colours are in place on all six. The traveller painted on a mural is red for everybody, that is the painting itself
- [x] The crash when a level loads (`CreatureVar`, 2026-12-30) is fixed: the mod read memory before a variable where there could be none. Not related to the network or colours. After the fix 18 level changes on a bad network without a crash; the crash is rare and was not provoked on purpose. Colours, leaving and returning, walking and songs, and the altar on a bad network (60 40 2) were repeated after the fix
- [x] The portals of the first level (2026-12-30): all five on foot, each time led by another player (Desert, Canyon, Cave, Temple, Mountain). The other three are taken along, all are on the new level and see each other. Desert, Canyon, Cave: only the one who entered had finished the game, the portals of the others were closed. Temple: on a bad network
- [x] Sliding while seated after a level change (2026-12-30) is fixed: who sat before the change slid along seated on the friends' screens (9 cases per change before). 0 cases after: Cave, Desert (bad network), Temple, Canyon. Ordinary sitting is seen by everybody, who joins sees the seated ones, the altar works with four
- [x] After a vision the partner stood up late (2026-12-30), fixed: the friend already stood, but sat on the partner's screen until their next move, more than 20 seconds (seen in the Cave, older than the mod's recent changes). Now 0.3 seconds. Checked: Cave, Bridge (bad network); who really sits stays seated for everybody; no sliding after a level change
- [x] Party of three (2026-12-30, three copies, different colours): the third without a pair sees both and is seen by both; altar and vision in the Canyon, the Temple and on the Bridge; the third led everybody from the Desert to the Canyon
- [x] Crash and return with three (2026-12-30), while the room still counts the crashed player for a minute: the others are not stuck, the vision at the altar waits only for those who are left (the partner's frozen figure disappears after about 20 seconds). Fixed:
  - who returned was not placed beside friends who stood at an altar after its vision, and after a minute the mod stopped trying; now they are placed, and it tries for 3 minutes;
  - who returned saw seated friends sliding;
  - after a long game who returned could stay unseen for long (packet numbers start from zero). Checked after two minutes of play, not after an hour
- [x] Never strangers (2026-12-30): with the mod on the game does not search for strangers even without a party. Checked with two copies on one level: they do not meet, no call goes to the public search; after an invite they do, also after leaving and a second invite
- The game's own pair does not form while the players sit idle; it forms a few seconds after they walk. That is how the game works; everybody sees everybody without the pair too

### Launcher (2026-12-30)

`launcher/check.py` runs it against a made-up game folder, Steam folder and GitHub. It covers: putting the mod in, Steam restoring its own file, the copy of the ordinary save, the mod sleeping when the game is started from Steam and waking for the launcher or an invite, updating, damaged and incomplete updates, no connection, a mod file removed by an antivirus.

- The launcher, the instructions and everything on GitHub are in English only (the user's decision).
- Versions: 0.8.3 beta first, then 1.0.0 and on. A release is tagged like `v0.8.3-beta` with `JourneyTogether.zip` attached. It must not be marked as a pre-release on GitHub: the launcher asks for the latest full release and would not see it.
- One log for all starts: `JourneyTogether/logs/JourneyTogether.log`. Past 20 MB it becomes `JourneyTogether.old.log`.
- Not checked: starting the real game through real Steam, updating from the real GitHub.

### By level

| Place | What is checked |
|---|---|
| Desert | altar with four, vision |
| Canyon | altar, vision, start of the level |
| Cave | altar, vision, guardians |
| Temple | water lifts everybody, glow under water, altar, vision, walking at the start |
| Mountain | cold, warming, storm (also with three), guardian, walking at the start |
| Summit | white scene, take-off, walk to the light, credits |
| Barrens | walked by four: the bridge built separately, the altar waits for everybody, vision, exit to the Desert |
| Graveyard | start beside each other, intro for everybody, the altar waits for everybody, vision, exit to the Barrens on foot |

## Not checked

- [ ] Real Steam with friends on different computers (**the main thing**). The mod has never been started with real Steam. In this order:
  1. alone: start from the launcher, menu, invite window, exit; send `JourneyTogether.log`;
  2. two: invite, level change, altar, "Join game" after a crash;
  3. three: the same, and everybody leaves and returns once
- [ ] The first copy of the save from the real Steam cloud
- [ ] Achievements in real Steam
- [ ] The room in real Steam (right by the code, never seen live):
  - a stranger does not get into the party, and the party does not find strangers;
  - whether a friend of a member can enter without an invite through "Join game" (the room is for friends now, `party::Invite`, type 1); what happens if a friend without the mod presses it;
  - not decided: make the room invite-only (type 0)
- [ ] The ordinary `SAVE.BIN` and the cloud do not change: compare before and after a game with the mod, first with one person
- [ ] Walking through whole levels: separate places were checked, travellers were moved there

### First session in real Steam (2026-12-30, two players, 0.8.4 beta)

- Worked: accepting an invite, the link, going to the friend's level and beside them, choosing colours. No crash in either log.
- Fixed in 0.8.5: friends in one party in the title menu, one begins a new journey: everybody begins it, with the opening film. Before, the guest got "Companions Met Along The Way" instead. Seen with two and four copies (`mod/tests/joinfirst.sh menu 2|4`).
- Fixed in 0.8.5: the list and the night it is shown in belong after the credits only; the first level loaded any other way is in daylight, without the list. Checked: joining during the film (the friend gets the film from its start, `joinfirst.sh film`); joining a friend who has walked off (beside them at once, no film, no list; `joinfirst.sh hand`). Until the host is 2 m from the start, whoever comes gets the film; the credits loaded by script and then the first level: the list comes, with all names. (After credits really walked to it did not come: see the second session.)
- Fixed in 0.8.5: travellers led into one point in the first level's scenes. Checked with four on the first dune, at the first symbol (`mod/tests/ledge.sh`) and at the altar (`mod/tests/altarfirst.sh`). Once one of three copies got no title scene when put on the dune by script; not seen when walking up.
- Fixed in 0.8.5: after the vision of the first level all sat in one point; and on every level the others appeared only when the controls came back, 9 s after the altar was in view. Now they are shown again as soon as the game puts everybody back to the altar, while the screen is still covered. Seen with four at all six altars, everybody in a place of their own (`mod/tests/visionback.sh <level>`, `backshots.sh`).
- Fixed in 0.8.5: while sitting, a few points of a robe jumped up to 11 cm every frame; now 2 to 4 mm, as in the plain game (`mod/tests/robemenu.sh`).
- Open: the user saw the robe jerk while WALKING. Not reproduced: `mod/tests/stride.py` shows one's own robe as even as in the plain game, the friend's slightly less. Not measured: full screen at 1080p.
- On the first level the game itself never makes a pair, so there the mod draws the friend. That is normal.

### Second session in real Steam (2026-12-30 evening, three players, 0.8.5 beta)

- The whole game with three, about 1 h 40 min, first level to credits: no crash and no lost link in the three logs, all six visions fine, everybody shown again right after each.
- Fault of 0.8.5: no "Companions Met Along The Way" after the credits. Two more scenes (levels 10 and 11) lie between the credits (8) and the first level, and the mod forgot there that the credits had been. The scene with the list also hands out the achievements kept for the end (7, 8, 9: they live in memory only), so all three players lost those. Fixed in 0.8.6. Checked with four, credits played to the end without a skip: list with all names, 7, 8 and 9 given in all four copies.
- After the credits the menu has only "Begin". The end can be repeated from there: begin together, walk to the first altar, through the door to the Mountain, to the end. Checked with three up to the last light: achievements 7 and 9 are earned that way too (no clock was changed).
- Fixed in 0.8.6: on the bridge in the credits, and in the two scenes after, everybody stood in one point and glowed. Now a row along the bridge, 1 m apart with four. Its piece is only 3.4 by 1.9 m, across it the outer two fell off. Checked with four: nobody touches anybody in all three scenes (`mod/tests/creditwatch.py`).

### Third session in real Steam (2026-12-31, three players, the end of the game repeated through the door to the Mountain)

- Two players on 0.8.6: list after the credits, achievements 7, 8 and 9 given. The third still had 0.8.5 (Update not pressed) and got neither.
- So 0.8.5 and 0.8.6 DO connect: only the version of the party's messages is compared, not that of the release. The launcher starts an old version without a word. Not decided yet: refuse other versions, ask for the update before the start, keep the final achievements on the disk.
- Fixed in 0.8.7: on the bridge in the credits the middle one of three stood behind a stone post and could not be seen. Seen on every screen with three and with four; with two only the places were measured, both lie where others are seen.

- Jerky movement with the counter at 60 (the user, "sometimes it moved in jerks"), probably also the robes that jerked while walking. The game moves the world by "now minus the last frame"; that wavers between 12 and 22 ms while the screen shows the frames evenly. The plain game has it too. Released in 0.8.7: the step is evened out (`EvenStep` in multi.cpp). Measured with `mod/tests/dt.py`: spread 1.74 -> 0.19 ms, the mean unchanged. With three (`stride.py`): the uneven part of a step, 99th percentile, 18 -> 2 mm for oneself, 20 -> 4 mm for friends; frames in which a robe jumps 48..72 -> 0..15 of 477. In windows on one computer; NOT seen yet in full screen, at another refresh rate or in real Steam. `JT_RAWSTEP=1` gives a test copy the old way.
- The log now has a line `[frames]` every minute: how many frames came late, the worst one, and whether the game, the screen or the mod took the time. Long ones (up to 0.4 s) were seen only while levels load.

- Achievement 0 (Threshold, crossing the bridge of the second chapter without completing it) was given to the two friends although the three had built the whole bridge, each a part. The mod handed it to those taken along without asking. Released in 0.8.7: not given when all three parts are in place, by one's own count or by that of the one who leaves. Checked with three copies (parts and exit started by a script): three parts, one opened by each: nobody gets it; two parts: both who are taken along get it. NOT checked: somebody who joins after the bridge is built. What was given by mistake stays given.

- The sound crackled in co-op. The game mixes 320 sounds at once; every traveller keeps about fifty loops running, silent and hidden ones too. The plain game has 170 to 240, with the mod there are 330 to 520, so FMOD kept dropping and bringing back sounds. Released in 0.8.7: the limit is 1024 (`RaiseVoices`). Recorded with three copies and a bad network, 14 s each in Barrens, Canyon and Ruins: 18 clicks at 320, none at 1024; four copies in the Canyon: none. Cost, measured with four copies on one computer (Canyon, 20 s each way): the sound engine takes 30 percent of its time instead of 15, at most 36; each copy uses 2 to 4 percent more of its processor time (401 -> 409 percent of one core on average); 1064 frames became 1052 (about 1 percent, one run each way). Four copies through eight levels three times (24 level changes, loaded by a script): no crash, the number of sounds does not grow, at most 694 of 1024 places (Mountain), load at most 40 percent; memory grew by about 35 MB a round, and by about 30 with the old limit, so the growth is not from this change (its cause is not known, the plain game was not measured). NOT confirmed: that this is all the user heard; they said it crackled all the time, the recordings had a click every few seconds at most. Not seen in real Steam. The `[frames]` line now has the number of sounds and the load. Tools: `mod/tests/sound/`, `@sounds`, `JT_SOUNDLOG=1`, `JT_VOICES=320` for the old way.

- On the Mountain a gust by the stones throws a traveller back, but only they saw it: on every other screen, the game's own partner's too, the friend glided back with walking legs. The strength of the storm itself was the same in all copies (difference 0.07 at most). The movement "PushBack" and the flight after it ("Boost") are worked out from forces that exist only on the owner's computer; now the owner sends both numbers (`mPush`). Checked on foot against the storm: two on a bad network, three (also on the final build), four: every screen shows both. `tests/gust.py`; the old way with `JT_OLDPUSH=1`. Not seen in real Steam.
- The opening scene of the Summit (freezing in the snow) is for one traveller, but often all three were in it, when the pair was not linked yet. The others are now hidden while it lasts. NOT finished checking: pictures during the scene, whether everybody comes back after it, two and four players, the collapse at the end of the Mountain.

- One of the friends heard "the wrong music" on the sunny sand slide of the Canyon. NOT reproduced, the cause is not proven. Each piece starts when the player's own traveller enters a zone, friends have no part in it. The plain game (`JT_NOMULTI=1`), three and four with the mod start the same pieces in the same places, also with one player ahead. Not full: the table of flat sounds (8 to 10 of 32, plain 9). With the released limit of 320 sounds a stream of music was left out of the mix in 4 of 260 looks with three and in 1 of 249 with four (a silent one), with 1024 in none of 256 and 244, in the plain game in 1 of 88: too rare to explain it alone, but the noise of the overrun limit was there all the time. The log now has a line `[music] <piece> at <place>` for every piece that begins. Tests: `music.py`, `slidemusic.py`, `zonemusic.py`, `flat.py`. Trap: a traveller put into a zone by a script can miss it, distant zones are looked at only every 3 s.

- The wrong music, continued: the friend says that in the sunny hall there should have been a more rhythmic piece (`M_4m6b`), it came late or not at all; in the dark fall it was right again. A likely cause, not proven for that session: the piece is started by a wall 3 m thick, and the game looks at a zone 50 m away only every 3 s, so whoever is fast flies through between two looks. Moved through by a script at 22 m/s: noticed in 2 of 6 passes; with zones looked at four times as often (`Zone`, old way `JT_OLDZONES=1`) in 6 of 6. At 15 and 18 m/s 6 of 6 both ways. A traveller on foot near there reached 17 m/s, 20 on a later slide. The plain game has the same rule. A miss means the piece never comes, it does not explain a late one. NOT checked: three and four on this build, the cost in frames, the way through the zone on foot. Tests: `gate.py`, `speed.py`, `route.py`.

- Checks on the build for 0.8.7 (2026-12-31, test copies on one computer, not real Steam). Passed: the freezing scene with two, three and four (nobody sees the others in it, asked from the figures in memory; they are back when the flight begins); the ending with three to the list (achievements 7 and 8 for all three, 9 for the two who were a pair; three apart on the bridge); a new journey from the menu with four; thrown back by the wind with four, seen on every screen; the music of the Canyon with four, no piece put aside. One earlier run of the beginning left copy 4 alone; its logs were lost, so the cause is not known. Likely the test: whoever accepts a second invitation leaves the first party. The repeat was right. NOT checked: the thin wall of the rhythmic music on foot (`hall.py`: the walker finds no way round the wall at z 227); the cost of looking at zones more often, measured once: 4.32 cores a copy against 4.10 the old way, may be chance; the collapse at the end of the Mountain. `check4.py` now asks the figure itself whether it is shown, the log is silent at a change of level.

## Known small things

- At the very edge of a song (6 to 7 m from the singer) a friend's robe lights up on one screen and hardly on another: each copy computes the glow from its own distances. The songs reach everybody (`mod/tests/songreach.py`, 2026-12-30: 912 of 912, standing, moving and on a bad network). Probably also the reason for 2 of 30 `net.py` measurements that missed 3 of 12 glows; distances were not recorded there. Not to be fixed, harmless.
- Everybody needs the same version of the mod. Neighbouring releases connect all the same and nobody is told (see the third session).
- The whales on the Summit fly in different phases for different players (17 to 35 m apart). The game's own pair has the same, it is not the mod.
- At the start of the Desert the running travellers go in a tight group for a few seconds.
- At the start of a level somebody rarely slid for less than a second. Sliding while seated is fixed since 2026-12-30 and may have been the same; if you see somebody slide while standing, note the level.
- On the Summit and in one place of the Cave the game itself does not form a new pair after somebody left and returned. Everybody still sees everybody.

## What to do next

1. **Real Steam** (the main thing), in the order above. How to install: `launcher/README.txt`. If something fails, the log from every player is needed.
2. Walk the middle of the Mountain and the flight on the Summit with four: in the whole run of 2026-12-28 one traveller did these two places and the game took the others along. The rest, from the Graveyard to the credits, was walked by four without script moves and without crashes until the credits (the crash right after them is described below).

**Notes from the whole run and after it:**

- **Done 12-28: crash after the credits.** The game copied the Russian description of an achievement (177 bytes) into a buffer of 128; the mod now cuts the text. Checked at the same place.
- **Done 12-28: everybody walks the last way to the light alone** and takes nobody along. The achievements of the finale (together; with one and the same companion) also go to those who arrive after their companion. Checked with copies, not in Steam yet.
- **Done 12-28: small scarves freed by singing** work for everybody, even when the others are far away. Checked in the Canyon: all four cages, in all four copies.
- **Done 12-28: frozen scarves on the Mountain.** A strip thawed by a quarter thaws completely for everybody, even when the others are far away. Checked with one scarf at the start of the Mountain (`thawtest.py`).
- **Done 12-28: the screen at a level change** fades for everybody as for the first one: to white or to black, depending on the level. Checked: Canyon to Cave, Temple to Mountain, Mountain to Summit (the last two started by a script). Graveyard to Barrens, Barrens to Desert, Desert to Canyon and Cave to Temple were not measured.
- **Done 12-28: in the vision at an altar everybody sees only themselves.** The others disappear while the screen is white and return before the altar is in view again (since 0.8.5). Checked with four at all six altars; a script brought the travellers to the altar.
- **Done 12-28: achievements.** Checked with copies that the game decides to give them (copies send nothing to Steam):
  - no. 10 (sit together): only the game's own partner counted before, now any of the four;
  - no. 11 (ten different companions): everybody you have seen counts, not only the partner;
  - no. 9 (one companion for almost the whole way): the time is counted with each one, any friend who is still in the party will do;
  - no. 0 (leaving the Barrens) and no. 4 (the Cave with a whole scarf): their zones are right at the exit, and who was taken along got nothing; now they get it;
  - no changes were needed: no. 2 (Desert, one worked and all got it), no. 5 (Temple, everybody in turn), no. 7 and 8 (the last light);
  - not checked live: no. 1 and 3 (depend on the player), 6 and 13 (own murals and symbols, others' do not count), 12. Helper: `mod/tests/ach.py`.
- **Fixed 12-30: an orange band at the bottom of a glowing robe** in turquoise, green and plum (and on scarves). In the glow textures red goes to white through orange, and the recolouring took that for the golden trim. Checked on pictures in the Cave: no band with any of the three colours. The user compared it with the old look and chose the new one; `@oldglow` in the test console shows the old. The white robe is not recoloured.
- **Fixed 12-30: sand under a sand fall** now breaks on the travellers of the other pair too (the game counted only you and your partner). Checked in the Cave on travellers 1 to 3 (`mod/tests/sand.py`), the fourth did not get under the fall. The single sound of the first hit of sand is not made for the other pair.
- **The small carpet `Creature26` in the Cave** (circles at the fall) flies differently for everybody: the authors made it a local one (`network = false`), an ordinary pair has the difference too. Once it froze in copy 4, the cause is not proven (the travellers had been moved by jumps before); after a fresh start it moved in all four for about 10 s. Whether to make it the same is for the user to decide.
- `python mod/tests/alive.py <copy>` compares the memory of the partner and of the other players while everybody walks and sings.
- **Fixed 12-30: scarves of the second pair went through the robe.** 33 balls per traveller keep the cloth outside the body and there are only 128 places, so the mod left the two others 23 each, and all 9 balls that hold the scarf were dropped. Now these 9 stay and nearly identical robe balls are left out. Measured while moving in the Desert (copy 1): 15 to 19 % of scarf points were deeper than 0.03 in the body, now 0; robe 0.2 to 0.4 % (own pair 0.1 to 0.2 %). Everybody has touches. Other levels and flight were not looked at.
- **Done 12-30: the robe colour is chosen in the menu (F1 or both sticks), line "Robe", left and right.** Everybody may wear red; turquoise, green and plum only one player in the party each, a taken one is skipped. Red by default. The choice is kept in `JourneyTogether/saves/colour.txt`, the game's save does not change. If two come with the same colour, it belongs to who was in the party earlier (of two newcomers, to the lower Steam number), the other is red and sees a message. Outside a party the robe is red. The white robe and its scarf are always white. The party version is 7: an older mod does not connect. Checked with four copies: keyboard and gamepad, the dispute, leaving and a new party, reading the choice after a start, the white robe, Desert, Cave, Mountain. The purple base of the scarf is fixed. Not checked: real Steam, the other levels, a DualSense used directly. At the first change of colour the game stops for about 0.1 s. For tests: `@colour N` in the console.
- **Done 12-28: the screen "Companions Met Along The Way".** It shows the Steam names of everybody you travelled with, each once; who left earlier stays; the list is kept in the save and survives a restart. A name is shown whole (the game cuts at 23 bytes), a long one is squeezed, Russian and other letters are drawn by the mod. The game itself has no number in the title. Checked with four copies, the screen started by a script; also 16 wild names (emoji, zalgo, Arabic, 32 characters), "New Journey" clears the list, a new companion gets into it. Not checked: right after real credits and in real Steam. List: `python mod/tests/met.py`, screen: `fire.py <copies> Graveyard Enable1500_G`, other names for the copies: `runtime/names.txt`.
- **Done 12-28: small flying carpets.** One leader for the whole party (the lowest number), the carpets are in the same places for everybody: usually within 1 to 2 m. They answer a song and everybody hears it; they charge the scarf and lift each of the four. Checked in the Desert with four copies. The big carpets at the end of the Desert are left to the guest and the host of a pair, as in the game: they carry, the party goes to the Canyon.
- **Done 12-28: guardians in the Cave** are in one place for all four, within 2 m, also after attacks. The cause was: copies 3 and 4 sent copy 2 empty coordinates.
- **Done 12-28: change of the leader** (left, returned, crashed) with 4, 3 and 2 players for carpets, with 4 for guardians. If the leader crashed, the carpets hang for 5 to 7 seconds until the connection counts as lost, then fly on.
- **Explained 12-28: finds that are listed right after "New Journey" are not a fault.** The game keeps a list of symbols and murals over all journeys and does not clear it (only the times per level). A symbol already found can be taken again and the scarf grows all the same. With an empty save the list is empty. Checked with four copies.
- **Left: the Canyon.** The guest of each pair leads some creatures there, so the two pairs may differ. Not measured.
- **Left: entering the Cave early.** Once copy 2 entered a minute and a half before the others: its guardians were up to 79 m off, then they met. It did not repeat when all entered together. The cause is not known.
- **Probably not to be done: a stop before the descent in the Canyon,** at the window above the room with the cages (434, 853, 227), so that nobody slides down early. The altar gathers everybody at the bottom anyway. The idea was a visible gate that opens when all players of the party (2, 3 or 4) are at the top.

Decided not to do: crediting everybody with a symbol or mural that one player found.
