# JourneyTogether

A mod for the Steam version of **Journey** that lets up to four friends travel together.

- Everybody sees everybody: singing, scarves, carpets, murals, altars and visions work for the whole party.
- Friends only: you never meet strangers while the mod is on.
- Each player can pick a robe colour.
- The mod has its own save. Your ordinary save is not changed.
- Started from Steam as usual, the game stays the ordinary Journey.

## Install

1. Download `JourneyTogether.zip` from [Releases](https://github.com/mrnecromancer247/JourneyTogether/releases/latest) (not "Download ZIP", that is the source code).
2. In Steam: Journey → Manage → Browse local files. Unpack the archive there, so that `JourneyTogether.exe` lies next to `Journey.exe`.
3. Open `JourneyTogether.exe` and press **Launch JourneyTogether**. When a newer version is out, an **Update** button appears.

Every player needs the same version.

## Play together

Open the menu in the game with **F1** or both sticks of the gamepad, choose **Invite friend** and pick friends in the Steam window. The Steam overlay must be on. A friend who accepts is taken to your level and placed beside you.

Achievements earned with the mod are real and stay on your Steam account.

## If something goes wrong

Send `JourneyTogether\logs\JourneyTogether.log` from every player.

## Building

`mod/` is the mod (C++, `mod/compile.sh`) with its test scripts in `mod/tests/`, `launcher/` is the launcher (C#, `launcher/build.sh`). `launcher/package.sh` makes the archive. The game itself is not included and is needed to play.

This is a fan project, not affiliated with thatgamecompany or Annapurna Interactive.
