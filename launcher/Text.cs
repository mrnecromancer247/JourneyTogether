using System.Collections.Generic;
// Words of the launcher: English only (the user's wish).
static class T {
    public static string S(string k) { return D[k]; }
    static readonly Dictionary<string, string> D = new Dictionary<string, string> {
        { "sub", "Journey for up to four friends" },
        { "version", "Version" },
        { "checking", "Checking for updates…" },
        { "latest", "You have the latest version" },
        { "offline", "Could not check for updates" },
        { "newer", "Version {0} is out" },
        { "update", "Update" },
        { "loading", "Downloading…" },
        { "saved", "JourneyTogether has its own save. Your ordinary one is not changed, a copy is kept just in case ({0})" },
        { "noSave", "JourneyTogether has its own save. Your ordinary one is not changed" },
        { "saves", "Saves" },
        { "logs", "Logs" },
        { "remove", "Remove the mod" },
        { "removeAsk", "This takes the mod out of the game folder; its saves and logs stay. Click \"Remove the mod\" once more to confirm." },
        { "removed", "The mod is removed" },
        { "waiting", "Waiting for Steam to start the game…" },
        { "runs", "The game is running" },
        { "running", "Journey is already running. Close it first." },
        { "notHere", "Journey.exe is not in this folder. Put JourneyTogether.exe and the JourneyTogether folder next to it." },
        { "openGame", "Open the game folder" },
        { "noMod", @"JourneyTogether\libScePad.dll is missing. An antivirus may have removed it. Unpack the archive again." },
        { "noOrig", "The game's own libScePad.dll is missing. In Steam: Journey, Properties, Installed Files, Verify integrity." },
        { "installFail", "The files in the game folder could not be changed." },
        { "noStart", "The game did not start in five minutes. Is Steam running?" },
        { "silent", "The game started without the mod. An antivirus may have blocked libScePad.dll." },
        { "badUpdate", "The downloaded update is damaged. Nothing was changed." },
        { "updateFail", "The update failed, the old version stays." },
    };
}
