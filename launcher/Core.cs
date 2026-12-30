// What the launcher does, without the window: finds the game, copies the ordinary save, puts the mod in, starts the game, updates.
using System; using System.Collections.Generic; using System.Diagnostics; using System.IO; using System.IO.Compression; using System.Linq; using System.Net; using System.Security.Cryptography;
using System.Text; using System.Threading; using System.Web.Script.Serialization; using Microsoft.Win32;

class Fault : Exception { public Fault(string s) : base(s) { } }

static class Core {
    public const string Repo = "mrnecromancer247/JourneyTogether", App = "638230";
    public static readonly string Exe = System.Reflection.Assembly.GetExecutingAssembly().Location, Dir = Path.GetDirectoryName(Exe), Own = Path.Combine(Dir, "JourneyTogether"),
        Saves = Path.Combine(Own, "saves"), Backups = Path.Combine(Saves, "backup"), Logs = Path.Combine(Own, "logs"), LogFile = Path.Combine(Logs, "JourneyTogether.log"),
        Mod = Path.Combine(Own, "libScePad.dll"), Pad = Path.Combine(Dir, "libScePad.dll"), Orig = Path.Combine(Dir, "libScePad_orig.dll"), StartFile = Path.Combine(Own, "start");

    static string Env(string n) {
#if TEST
        return Environment.GetEnvironmentVariable(n);
#else
        return null;
#endif
    }
    public static bool GameHere { get { return File.Exists(Path.Combine(Dir, "Journey.exe")); } }
    public static bool GameRuns { get { var p = Process.GetProcessesByName("Journey"); foreach (var x in p) x.Dispose(); return p.Length > 0; } }
    public static string Version { get { try { return File.ReadAllText(Path.Combine(Own, "version.txt")).Trim(); } catch { return "0"; } } }

    // The same file the mod writes to, so that there is one log to send.
    public static void Log(string s) {
        try { Directory.CreateDirectory(Logs); using (var f = new FileStream(LogFile, FileMode.Append, FileAccess.Write, FileShare.ReadWrite | FileShare.Delete)) { var b = Encoding.UTF8.GetBytes(DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss") + " [launcher] " + s + "\r\n"); f.Write(b, 0, b.Length); } } catch { } }

    static string SteamDir { get { var e = Env("JTL_STEAM"); if (e != null) return e; try { using (var k = Registry.CurrentUser.OpenSubKey(@"Software\Valve\Steam")) return k == null ? null : ((string)k.GetValue("SteamPath")).Replace('/', '\\'); } catch { return null; } } }
    // Where Steam keeps the game: only to help somebody who unpacked the launcher elsewhere.
    public static string FindGame() {
        try {
            var s = SteamDir; if (s == null) return null; var libs = new List<string> { s }; var f = Path.Combine(s, @"steamapps\libraryfolders.vdf");
            if (File.Exists(f)) foreach (var l in File.ReadAllLines(f)) { var q = l.Split('"'); if (q.Length >= 4 && q[1] == "path") libs.Add(q[3].Replace(@"\\", @"\")); }
            foreach (var l in libs) { var m = Path.Combine(l, @"steamapps\appmanifest_" + App + ".acf"); if (!File.Exists(m)) continue;
                foreach (var x in File.ReadAllLines(m)) { var q = x.Split('"'); if (q.Length >= 4 && q[1] == "installdir") { var d = Path.Combine(l, @"steamapps\common", q[3]); if (File.Exists(Path.Combine(d, "Journey.exe"))) return d; } } }
        } catch { } return null; }

    static string Hash(string f) { using (var h = SHA256.Create()) using (var s = new FileStream(f, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete)) return BitConverter.ToString(h.ComputeHash(s)).Replace("-", "").ToLowerInvariant(); }

    // ---- the ordinary save: only ever read -------------------------------------------------
    static Dictionary<string, string> OrdinarySaves() {
        var r = new Dictionary<string, string>(); var s = SteamDir; var u = s == null ? null : Path.Combine(s, "userdata");
        if (u != null && Directory.Exists(u)) foreach (var d in Directory.GetDirectories(u)) { var f = Path.Combine(d, App, @"remote\SAVE.BIN"); if (File.Exists(f)) r["cloud_" + Path.GetFileName(d) + ".BIN"] = f; }
        var l = Path.Combine(Env("JTL_LOCAL") ?? Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), @"Annapurna Interactive\Journey\Steam\SAVE.BIN"); if (File.Exists(l)) r["local.BIN"] = l; return r; }
    public static string LastBackup() { try { return Directory.GetDirectories(Backups).Where(x => !x.EndsWith(".part")).OrderBy(x => x).LastOrDefault(); } catch { return null; } }
    // The mod keeps a save of its own and never writes this one; the copy is only a safety net, so a failure does not stop the game from starting.
    // A new copy only when something changed since the last one. Copies are never deleted: they are a few kilobytes each. False: there is no save yet.
    public static bool Backup() {
        var now = OrdinarySaves(); if (now.Count == 0) return false;
        try {
            var last = LastBackup(); if (last != null && now.All(x => { var f = Path.Combine(last, x.Key); return File.Exists(f) && Hash(f) == Hash(x.Value); })) return true;
            var d = Path.Combine(Backups, DateTime.Now.ToString("yyyy-MM-dd_HH-mm-ss")); var part = d + ".part"; if (Directory.Exists(part)) Directory.Delete(part, true); Directory.CreateDirectory(part);
            foreach (var x in now) { var t = Path.Combine(part, x.Key); File.Copy(x.Value, t); if (Hash(t) != Hash(x.Value)) throw new IOException(x.Key); }
            Directory.Move(part, d); Log("the ordinary save copied to " + Path.GetFileName(d)); return true;
        } catch (Exception e) { Log("save copy failed: " + Why(e)); return false; } }

    // ---- the mod in the game folder --------------------------------------------------------
    static bool IsMod(string f) { return Encoding.ASCII.GetString(File.ReadAllBytes(f)).Contains("libScePad_orig"); }
    // An antivirus holds a file for a moment after it was written: try again for a few seconds before giving up.
    static void Try(Action a) { for (int i = 0; ; i++) try { a(); return; } catch (Exception e) { if (i >= 24 || !(e is IOException || e is UnauthorizedAccessException) || e is FileNotFoundException || e is DirectoryNotFoundException) throw; Thread.Sleep(250); } }
    static void Put(string from, string to) { var t = to + ".new"; Try(() => { File.Copy(from, t, true); File.SetAttributes(t, FileAttributes.Normal); }); Try(() => { if (File.Exists(to)) File.Replace(t, to, null); else File.Move(t, to); }); }
    // Windows words its own errors in the language of the system: give the number instead, so that everything here is English.
    public static string Why(Exception e) { var m = e.Message.Trim(); return m.All(c => c < 128) ? m : "Windows error 0x" + e.HResult.ToString("X8"); }
    public static void Install() {
        if (!File.Exists(Mod)) throw new Fault(T.S("noMod"));
        try {
            if (File.Exists(Pad) && !IsMod(Pad)) { Put(Pad, Orig); Put(Mod, Pad); Log("mod installed"); return; } // first time, or Steam has put its own file back
            if (!File.Exists(Orig)) throw new Fault(T.S("noOrig"));
            if (!File.Exists(Pad) || Hash(Pad) != Hash(Mod)) { Put(Mod, Pad); Log("mod file renewed"); }
        } catch (Fault) { throw; } catch (Exception e) { Log("install failed: " + Why(e)); throw new Fault(T.S("installFail") + "\n" + Why(e)); } }
    public static bool Installed { get { try { return File.Exists(Pad) && File.Exists(Orig) && IsMod(Pad); } catch { return false; } } }
    public static void Remove() {
        if (GameRuns) throw new Fault(T.S("running")); if (!Installed) return;
        try { Put(Orig, Pad); Try(() => File.Delete(Orig)); Log("mod removed"); } catch (Exception e) { throw new Fault(T.S("installFail") + "\n" + Why(e)); } }

    // ---- start -----------------------------------------------------------------------------
    // The mod wakes up only when the file "start" is fresh, so it is touched until the game runs (Steam may first have to start, log in or update).
    public static void Launch(Action<string> say) {
        if (GameRuns) throw new Fault(T.S("running")); Backup(); Install();
        long at = File.Exists(LogFile) ? new FileInfo(LogFile).Length : 0; Log("starting the game, version " + Version); File.WriteAllText(StartFile, "");
        try {
            Process.Start(Env("JTL_RUN") ?? "steam://rungameid/" + App); say(T.S("waiting")); var until = DateTime.UtcNow.AddMinutes(5);
            while (!GameRuns) { if (DateTime.UtcNow > until) { Log("the game did not start in five minutes"); throw new Fault(T.S("noStart")); } File.SetLastWriteTimeUtc(StartFile, DateTime.UtcNow); Thread.Sleep(500); }
            say(T.S("runs")); bool on = false; for (int i = 0; i < 40 && GameRuns && !on; i++) { on = Woke(at); File.SetLastWriteTimeUtc(StartFile, DateTime.UtcNow); Thread.Sleep(500); }
            if (!on && !Woke(at)) { Log("the game runs, but the mod is silent"); throw new Fault(T.S("silent")); }
        } finally { try { File.Delete(StartFile); } catch { } } }
    static bool Woke(long at) { try { using (var f = new FileStream(LogFile, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete)) { if (f.Length < at) at = 0; f.Position = at; return new StreamReader(f).ReadToEnd().Contains("the game starts, JourneyTogether"); } } catch { return false; } }

    // ---- update ----------------------------------------------------------------------------
    public class News { public string Version, Url, Sha; public bool Newer; }
    static readonly string Api = Env("JTL_API") ?? "https://api.github.com/repos/" + Repo + "/releases/latest", Files = Env("JTL_FILES") ?? "https://github.com/" + Repo + "/releases/download/";
    class Web : WebClient { protected override WebRequest GetWebRequest(Uri u) { var r = base.GetWebRequest(u); r.Timeout = 15000; var h = r as HttpWebRequest; if (h != null) { h.UserAgent = "JourneyTogether"; h.ReadWriteTimeout = 30000; } return r; } }
    // "0.8.3-beta" < "0.8.3" < "1.0.0"
    static Version Num(string s) { var p = s.Trim().TrimStart('v', 'V').Split('-'); var n = p[0].Split('.'); int a, b = 0, c = 0; if (!int.TryParse(n[0], out a) || n.Length > 1 && !int.TryParse(n[1], out b) || n.Length > 2 && !int.TryParse(n[2], out c)) return new Version(0, 0); return new Version(a, b, c, p.Length > 1 ? 0 : 1); }
    public static string Nice(string v) { return v.EndsWith("-beta") ? v.Substring(0, v.Length - 5) + " beta" : v; }
    // null: nothing is published yet
    public static News Check() {
        ServicePointManager.SecurityProtocol |= SecurityProtocolType.Tls12; string t;
        try { using (var w = new Web { Encoding = Encoding.UTF8 }) t = w.DownloadString(Api); }
        catch (WebException e) { var h = e.Response as HttpWebResponse; if (h != null && h.StatusCode == HttpStatusCode.NotFound) return null; throw; }
        var j = (Dictionary<string, object>)new JavaScriptSerializer { MaxJsonLength = 1 << 24 }.DeserializeObject(t); var tag = (string)j["tag_name"];
        foreach (Dictionary<string, object> a in (object[])j["assets"]) if ((string)a["name"] == "JourneyTogether.zip") {
            object d; a.TryGetValue("digest", out d); var sha = d as string; return new News { Version = tag.TrimStart('v', 'V'), Url = (string)a["browser_download_url"], Sha = sha != null && sha.StartsWith("sha256:") ? sha.Substring(7) : null, Newer = Num(tag) > Num(Version) }; }
        return null; }
    // Only the program's own files are ever replaced; saves and logs cannot be reached from the archive.
    static readonly string[] Parts = { "JourneyTogether.exe", "JourneyTogether/libScePad.dll", "JourneyTogether/README.txt", "JourneyTogether/version.txt" };
    public static void Update(News n, Action<string> say) {
        if (GameRuns) throw new Fault(T.S("running")); if (n.Url == null || !n.Url.StartsWith(Files, StringComparison.OrdinalIgnoreCase)) throw new Fault(T.S("badUpdate"));
        var tmp = Path.Combine(Own, "update"); var done = new List<string>();
        try {
            if (Directory.Exists(tmp)) Directory.Delete(tmp, true); Directory.CreateDirectory(tmp); var zip = Path.Combine(tmp, "new.zip"); say(T.S("loading")); using (var w = new Web()) w.DownloadFile(n.Url, zip);
            if (n.Sha == null || Hash(zip) != n.Sha.ToLowerInvariant()) throw new Fault(T.S("badUpdate"));
            using (var z = ZipFile.OpenRead(zip)) foreach (var p in Parts) { var e = z.GetEntry(p); if (e == null) throw new Fault(T.S("badUpdate")); e.ExtractToFile(Path.Combine(tmp, Path.GetFileName(p))); }
            foreach (var p in Parts) { var to = Path.Combine(Dir, p.Replace('/', '\\')); var old = to + ".old"; Try(() => File.Delete(old)); if (File.Exists(to)) Try(() => File.Move(to, old)); done.Add(to); Try(() => File.Move(Path.Combine(tmp, Path.GetFileName(p)), to)); } // a running exe may be renamed, not overwritten
            Log("updated to " + n.Version);
        } catch (Exception e) {
            foreach (var to in done) try { if (File.Exists(to + ".old")) { Try(() => File.Delete(to)); Try(() => File.Move(to + ".old", to)); } } catch { }
            Log("update failed: " + Why(e)); if (e is Fault) throw; throw new Fault(T.S("updateFail") + "\n" + Why(e));
        } finally { try { Directory.Delete(tmp, true); } catch { } } }
    public static void Tidy() { foreach (var p in Parts) try { File.Delete(Path.Combine(Dir, p.Replace('/', '\\')) + ".old"); } catch { } }
}
