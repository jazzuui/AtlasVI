// Core.cs: what the launcher knows, without any window: paths.ini, the maps, and the start of the game
using System; using System.Collections.Generic; using System.Diagnostics; using System.IO; using System.Linq; using System.Text; using System.Text.RegularExpressions;
namespace AtlasVI
{
    // A map is a folder with map.ini in it: name, world (common, commoncrc, platform, stream, heights.txt), scripts and the editor's own files.
    public sealed class Map
    {
        public string Folder = "", Name = "", World = "", Edits = "", Wrong = ""; public string Picture { get { string p = Path.Combine(Folder, "picture.jpg"); return File.Exists(p) ? p : ""; } }
        public string Ini { get { return Path.Combine(Folder, "map.ini"); } }
        public bool Good { get { return Wrong.Length == 0; } }
        public string Work() // what has been built on it, in a few words
        {
            try { string p = Path.Combine(Edits, "plan.json"); if (!File.Exists(p)) return "Nothing built on it yet"; string t = File.ReadAllText(p); int things = Regex.Matches(t, "\"model\"").Count, roads = Regex.Matches(t, "\"oneway\"").Count; var w = new List<string>(); if (roads > 0) w.Add(roads + (roads == 1 ? " road" : " roads")); if (things > 0) w.Add(things + (things == 1 ? " thing" : " things")); if (Regex.IsMatch(t, "\"terrain\"[^}]*\"fields\": *\\[ *\\[")) w.Add("shaped land"); if (Regex.IsMatch(t, "\"paint\"[^}]*\"fields\": *\\[ *\\[")) w.Add("painted ground"); if (w.Count == 0) w.Add("Saved, nothing built yet"); return string.Join(", ", w.ToArray()) + "   saved " + File.GetLastWriteTime(p).ToString("d MMM yyyy, HH:mm", System.Globalization.CultureInfo.InvariantCulture); } catch { return ""; }
        }
        public double Amount() // how much has been built on it: the maps can be sorted by it. Land of its own counts most, then every shaped or painted square, piece of road and thing
        {
            double n = 0; try { string s; if (Land.Ini(Ini).TryGetValue("heights", out s) && s.Length > 0) n += 100000; string p = Path.Combine(Edits, "plan.json"); if (File.Exists(p)) { string t = File.ReadAllText(p); n += Regex.Matches(t, "\"model\"").Count + 5 * Regex.Matches(t, "\"oneway\"").Count + Land.Numbers(t, "terrain").Count / 2 + Land.Numbers(t, "paint").Count / 2; } } catch (Exception) { } return n;
        }
        public DateTime Made() // when the project began: the line created= in map.ini, else the folder's own date
        {
            try { DateTime d; string l = File.ReadAllLines(Ini).FirstOrDefault(q => q.StartsWith("created=", StringComparison.OrdinalIgnoreCase)); if (l != null && DateTime.TryParse(l.Substring(8).Trim(), System.Globalization.CultureInfo.InvariantCulture, System.Globalization.DateTimeStyles.None, out d)) return d; return Directory.GetCreationTime(Folder); } catch (Exception) { return DateTime.MinValue; }
        }
        static Map Bad(string folder, string name, string why) { return new Map { Folder = folder, Name = name, Wrong = why }; }
        // The Empty Canvas is the one original of every new map: nothing in the Building Kit is ever opened or written to.
        const string KitWords = "This belongs to the Building Kit and must stay as it is. Open a copy of it instead.";
        static bool InKit(string path) { return Regex.IsMatch(path, @"[\\/]Building Kit([\\/]|$)", RegexOptions.IgnoreCase); }
        public static Map Read(string folder)
        {
            string name = "";
            try
            {
                folder = (folder ?? "").Trim().Trim('"', '\'').Trim(); if (folder.Length == 0) return Bad("", "", "No folder was given.");
                if (string.Equals(Path.GetFileName(folder), "map.ini", StringComparison.OrdinalIgnoreCase)) folder = Path.GetDirectoryName(folder);
                if (!Path.IsPathRooted(folder)) return Bad(folder, folder, "This is not a whole path.");
                folder = Path.GetFullPath(folder); if (folder.Length > 3) folder = folder.TrimEnd('\\'); name = Path.GetFileName(folder);
                if (!Directory.Exists(folder)) return Bad(folder, name, "This folder is not there.");
                if (InKit(folder)) return Bad(folder, name, KitWords);
                string ini = Path.Combine(folder, "map.ini"); if (!File.Exists(ini)) return Bad(folder, name, "No map.ini in it: not ready for AtlasVI yet.");
                var v = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase); foreach (string l in File.ReadAllLines(ini)) { int e = l.IndexOf('='); if (e > 0 && l[0] != ';') v[l.Substring(0, e).Trim()] = l.Substring(e + 1).Trim(); }
                Func<string, string, string> get = (k, d) => { string s; return v.TryGetValue(k, out s) && s.Length > 0 ? s : d; }; Func<string, string> full = p => Path.GetFullPath(Path.Combine(folder, p));
                name = get("name", name); var m = new Map { Folder = folder, Name = name, World = full(get("world", "world")), Edits = full(get("edits", "work")) };
                if (InKit(m.Edits)) return Bad(folder, name, KitWords);
                foreach (string f in new[] { "common", "commoncrc", "platform", "stream" }) if (!Directory.Exists(Path.Combine(m.World, f))) return Bad(folder, name, "Missing: " + Path.Combine(m.World, f));
                if (!File.Exists(Path.Combine(m.World, "heights.txt"))) return Bad(folder, name, "Missing: " + Path.Combine(m.World, "heights.txt"));
                if (!Directory.EnumerateFileSystemEntries(Path.Combine(m.World, "stream")).Any()) return Bad(folder, name, "Its world is empty: " + Path.Combine(m.World, "stream"));
                if (get("heights", "") == "" && get("floor", "") == "") return Bad(folder, name, "map.ini has no line heights= or floor=");
                foreach (string k in new[] { "tiles", "edits" }) if (get(k, "") == "") return Bad(folder, name, "map.ini has no line " + k + "=");
                foreach (string k in new[] { "heights", "allow", "tiles", "guide", "twins", "library" }) if (get(k, "") != "" && !File.Exists(full(get(k, ""))) && !(k == "library" && Directory.Exists(full(get(k, ""))))) return Bad(folder, name, "Missing: " + full(get(k, "")));
                string pools = Path.Combine(m.World, "pools.txt"); if (File.Exists(pools)) { string c = File.ReadAllText(pools).Trim(); if (!Directory.Exists(c)) return Bad(folder, name, "Its colors are missing: " + c); }
                return m;
            }
            catch (Exception e) { return Bad(folder ?? "", name, e.Message); }
        }
    }
    // The note beside AtlasVI.exe. People may read and change it too.
    public sealed class Paths
    {
        public string File_, Game = "", Port = "", Saves = "", Look = "", MapsFolder = "", Last = "", Rage = "", Sort = ""; string rageWas = ""; public List<string> Maps = new List<string>(); public bool New;
        public static string Default(string home) { return Path.Combine(home, "paths.ini"); }
        public static Paths Read(string file, string home)
        {
            var p = new Paths { File_ = file, New = !File.Exists(file) }; string part = "";
            if (!p.New) foreach (string raw in File.ReadAllLines(file))
            {
                string l = raw.Trim(); if (l.Length == 0 || l[0] == ';') continue; if (l[0] == '[') { part = l.Trim('[', ']').Trim().ToLowerInvariant(); continue; }
                int e = l.IndexOf('='); if (e < 1) continue; string k = l.Substring(0, e).Trim().ToLowerInvariant(), v = l.Substring(e + 1).Trim().Trim('"').Replace('/', '\\'); if (v.Length == 0) continue;
                if (part == "game" && k == "path") p.Game = v; else if (part == "port" && k == "folder") p.Port = v; else if (part == "port" && k == "saves") p.Saves = v; else if (part == "launcher" && k == "look") p.Look = v; else if (part == "launcher" && k == "sort") p.Sort = Regex.IsMatch(v, "^(name|date|built)( back)?$") ? v : ""; else if (part == "openrage" && k == "folder") p.Rage = p.rageWas = v; else if (part == "maps" && k == "folder") p.MapsFolder = v; else if (part == "maps" && k == "last") p.Last = v; else if (part == "maps" && Regex.IsMatch(k, "^[0-9]+$") && !p.Maps.Contains(v, StringComparer.OrdinalIgnoreCase)) p.Maps.Add(v);
            }
            string local = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData); if (p.Port.Length == 0) p.Port = FindPort(Path.Combine(local, @"AmericasLauncher\sources\vodka\target\release")); if (p.Saves.Length == 0) p.Saves = FindSaves(p.Port, Path.Combine(local, @"larp\data")); if (p.MapsFolder.Length == 0) p.MapsFolder = Path.Combine(home, "maps"); if (p.Game.Length == 0) p.Game = FindGame(); return p;
        }
        // Parts of the file that belong to other tools stay as they are.
        static List<string> Others(string file)
        {
            var o = new List<string>(); bool keep = false; if (File.Exists(file)) foreach (string raw in File.ReadAllLines(file)) { string l = raw.Trim(); if (l.StartsWith("[")) { keep = !new[] { "game", "port", "maps", "launcher" }.Contains(l.Trim('[', ']').Trim().ToLowerInvariant()); if (keep) o.Add(""); } if (keep && l.Length > 0) o.Add(raw); } return o;
        }
        public void Write()
        {
            var t = new List<string> { "; The paths AtlasVI uses. You can change them here or in the launcher.", "", "[game]", "path=" + Game, "", "[port]", "; the port you play with: its settings are read from here at every start, never changed", "folder=" + Port, "; its saves", "saves=" + Saves, "", "[maps]", "; every map in this folder is in the list by itself", "folder=" + MapsFolder, "; the map that was opened last", "last=" + Last, "; maps from other places (1=path, 2=path ...)" };
            for (int i = 0; i < Maps.Count; ++i) t.Add((i + 1) + "=" + Maps[i]); if (Look.Length + Sort.Length > 0) { t.AddRange(new[] { "", "[launcher]" }); if (Look.Length > 0) t.Add("look=" + Look); if (Sort.Length > 0) t.Add("sort=" + Sort); } var o = Others(File_); if (Rage != rageWas) { int at = o.FindIndex(l => string.Equals(l.Trim(), "[openrage]", StringComparison.OrdinalIgnoreCase)); if (at < 0) o.AddRange(new[] { "", "[openrage]", "; a free program that takes the files for the Empty Canvas out of your game", "folder=" + Rage }); else { int i = at + 1; while (i < o.Count && !o[i].TrimStart().StartsWith("[") && !Regex.IsMatch(o[i], @"^\s*folder\s*=", RegexOptions.IgnoreCase)) ++i; if (i < o.Count && !o[i].TrimStart().StartsWith("[")) o[i] = "folder=" + Rage; else o.Insert(at + 1, "folder=" + Rage); } rageWas = Rage; } t.AddRange(o); string tmp = File_ + ".new"; File.WriteAllLines(tmp, t.ToArray(), new UTF8Encoding(true)); if (File.Exists(File_)) File.Replace(tmp, File_, null); else File.Move(tmp, File_); New = false;
        }
        public static string KnownGame = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), @"AmericasLauncher\config.json"), KnownPort = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData), @"app.skuza.vodka\launcher-config.json"); // the notes of other launchers: the AmericasLauncher's, and the one that VODKA and Vodka Continued share
        static string Noted(string name, string file = null) { try { file = file ?? KnownPort; if (!File.Exists(file)) return ""; Match m = Regex.Match(File.ReadAllText(file), "\"" + name + "\"\\s*:\\s*\"((?:[^\"\\\\]|\\\\.)*)\""); return m.Success ? Regex.Unescape(m.Groups[1].Value) : ""; } catch { return ""; } }
        public static string FindGame() // another launcher already knows where the game is
        {
            string g = Noted("GameExe", KnownGame); if (g.Length > 0) return g; g = Noted("gameDir"); try { if (g.Length > 0) g = Path.Combine(g, "game_scarlett_master.exe"); return File.Exists(g) ? g : ""; } catch { return ""; }
        }
        static bool Its(string port, string file) { try { return Path.GetFullPath(Path.GetDirectoryName(Noted("larpExe", file))).TrimEnd('\\').Equals(Path.GetFullPath(port).TrimEnd('\\'), StringComparison.OrdinalIgnoreCase); } catch { return false; } } // is this the port that launcher starts?
        static bool HasSave(string data) // has somebody played with it? As Has-Save in atlas.ps1 looks
        {
            try { foreach (string t in Directory.GetDirectories(data)) if (Directory.Exists(Path.Combine(t, "saves"))) foreach (string p in Directory.GetDirectories(Path.Combine(t, "saves"))) foreach (string r in Directory.GetDirectories(p)) if (Directory.GetDirectories(r, "SettingsProfileSettings*").Length > 0 && Directory.GetDirectories(r, "Player*").Length > 0) return true; } catch { } return false;
        }
        public static string FindSaves(string port, string now) // that launcher keeps the saves in a place of its own. Its notes lie beside it when it is kept in one folder
        {
            try { foreach (string f in new[] { Path.Combine(port, "launcher-config.json"), KnownPort }) if (Its(port, f)) { string s = Noted("dataDir", f); return Directory.Exists(s) ? s : now; } string own = Path.Combine(port, "data"); if (port.Length > 0 && HasSave(own)) return own; } catch { } return now; // the AmericasLauncher starts Vodka Continued with the folder data inside of the port's own
        }
        public static string FindPort(string usual) { string e = Noted("larpExe"); try { return !Directory.Exists(usual) && File.Exists(e) ? Path.GetDirectoryName(e) : usual; } catch { return usual; } }
        public List<Map> List() // those of the maps folder first, by name, then the others in the order they were added
        {
            var seen = new HashSet<string>(StringComparer.OrdinalIgnoreCase); var o = new List<Map>();
            try { if (Directory.Exists(MapsFolder)) foreach (string d in Directory.GetDirectories(MapsFolder).OrderBy(x => x, StringComparer.CurrentCultureIgnoreCase)) if (File.Exists(Path.Combine(d, "map.ini")) && seen.Add(d)) o.Add(Map.Read(d)); } catch { }
            foreach (string d in Maps) if (seen.Add(d)) o.Add(Map.Read(d)); return Ordered(o);
        }
        List<Map> Ordered(List<Map> l) // as the user wants the list: name, date (the oldest first) or built (the most first); "back": the other way round. Those that cannot be opened come last
        {
            if (Sort.Length == 0) return l; bool back = Sort.EndsWith(" back"); string by = Sort.Split(' ')[0]; var o = l.OrderBy(m => m.Good ? 0 : 1); var n = StringComparer.CurrentCultureIgnoreCase; if (by == "name") return (back ? o.ThenByDescending(m => m.Name, n) : o.ThenBy(m => m.Name, n)).ToList();
            Func<Map, double> k = m => by == "date" ? m.Made().Ticks : -m.Amount(); return (back ? o.ThenByDescending(k) : o.ThenBy(k)).ThenBy(m => m.Name, n).ToList();
        }
        public bool Added(string folder) { return Maps.Contains(folder, StringComparer.OrdinalIgnoreCase); }
        public string Add(string folder) // "" = it is in the list now, else what is wrong
        {
            Map m = Map.Read(folder); if (!m.Good) return m.Wrong; if (!List().Any(x => string.Equals(x.Folder, m.Folder, StringComparison.OrdinalIgnoreCase))) Maps.Add(m.Folder); return "";
        }
    }
    // The start itself is done by door\atlas.ps1, in the background; it writes what it is doing into a small file.
    public sealed class Start
    {
        public string Script, Note, Status; Process p; int seen;
        public void Go(string home, string map, bool test)
        {
            Script = Script ?? Path.Combine(home, @"door\atlas.ps1"); if (!File.Exists(Script)) throw new FileNotFoundException("A piece of AtlasVI is missing: door\\atlas.ps1"); Status = Path.Combine(Path.GetTempPath(), "AtlasVI-" + Guid.NewGuid().ToString("N") + ".txt"); File.WriteAllText(Status, "");
            p = Process.Start(new ProcessStartInfo("powershell.exe", "-NoProfile -ExecutionPolicy Bypass -File \"" + Script + "\" -Map \"" + map + "\" -Paths \"" + Note + "\" -Status \"" + Status + "\"" + (test ? " -Test" : "")) { UseShellExecute = false, CreateNoWindow = true, WorkingDirectory = home });
        }
        public bool Over { get { return p.HasExited; } }
        public List<KeyValuePair<string, string>> News() // what is new since the last look: busy, open, stop, done
        {
            var o = new List<KeyValuePair<string, string>>(); try { string[] l; using (var f = new FileStream(Status, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete)) using (var r = new StreamReader(f)) l = r.ReadToEnd().Split(new[] { "\r\n" }, StringSplitOptions.None); for (; seen < l.Length - 1; ++seen) { int b = l[seen].IndexOf('|'); if (b > 0) o.Add(new KeyValuePair<string, string>(l[seen].Substring(0, b), l[seen].Substring(b + 1))); } } catch (IOException) { } return o;
        }
        public void Tidy() { try { File.Delete(Status); } catch { } }
    }
    // The icon of the program's own file follows the look. The three .ico files are alike in every size, so a copy of the file with the other icon's bytes in the place of the present one's is the same program. A running file cannot be written but renamed: the old one goes to <spare>\launcher.old and is deleted at the next start.
    public static class Coat
    {
        [System.Runtime.InteropServices.DllImport("shell32.dll", CharSet = System.Runtime.InteropServices.CharSet.Unicode)] static extern void SHChangeNotify(int what, uint how, string a, string b); static readonly object gate = new object(); static volatile int wanted;
        public static byte[] Read(string name) { using (Stream s = typeof(Coat).Assembly.GetManifestResourceStream(name)) { var b = new byte[s.Length]; int n = 0, k; while (n < b.Length && (k = s.Read(b, n, b.Length - n)) > 0) n += k; return b; } }
        public static int[][] Parts(byte[] ico) { var o = new int[BitConverter.ToUInt16(ico, 4)][]; for (int i = 0; i < o.Length; ++i) o[i] = new[] { BitConverter.ToInt32(ico, 18 + 16 * i), BitConverter.ToInt32(ico, 14 + 16 * i) }; return o; } // its pictures: where, how long; the biggest is the last
        static bool Place(byte[] exe, out int from, out int to) // the part of the program that holds its icon
        {
            from = to = 0; if (exe.Length < 1024 || exe[0] != 'M' || exe[1] != 'Z') return false; int pe = BitConverter.ToInt32(exe, 60); if (pe < 0 || pe + 24 > exe.Length || BitConverter.ToUInt32(exe, pe) != 0x4550) return false; int n = BitConverter.ToUInt16(exe, pe + 6), s = pe + 24 + BitConverter.ToUInt16(exe, pe + 20);
            for (int i = 0; i < n && s + 40 * (i + 1) <= exe.Length; ++i) if (Encoding.ASCII.GetString(exe, s + 40 * i, 8).TrimEnd('\0') == ".rsrc") { from = BitConverter.ToInt32(exe, s + 40 * i + 20); to = from + BitConverter.ToInt32(exe, s + 40 * i + 16); return from > 0 && to > from && to <= exe.Length; } return false;
        }
        static int Find(byte[] a, int from, int to, byte[] b, int at, int size) { for (int i = from; i + size <= to; ++i) { int k = 0; while (k < size && a[i + k] == b[at + k]) ++k; if (k == size) return i; } return -1; }
        public static int Worn(byte[] exe, byte[][] icos) { int a, b; if (Place(exe, out a, out b)) for (int i = 0; i < icos.Length; ++i) if (Parts(icos[i]).All(p => Find(exe, a, b, icos[i], p[0], p[1]) >= 0)) return i; return -1; } // which icon the file has, -1 = none of ours
        static byte[] Dyed(byte[] exe, byte[] was, byte[] now) // null = it does not fit
        {
            int a, b; if (!Place(exe, out a, out b)) return null; int[][] x = Parts(was), y = Parts(now); if (x.Length != y.Length) return null; var o = (byte[])exe.Clone();
            for (int i = 0; i < x.Length; ++i) { int f = x[i][1] == y[i][1] ? Find(exe, a, b, was, x[i][0], x[i][1]) : -1; if (f < 0) return null; Buffer.BlockCopy(now, y[i][0], o, f, y[i][1]); } return o;
        }
        static void Move(string a, string b) { for (int i = 0; ; ++i) try { File.Move(a, b); return; } catch (IOException) { if (i > 9) throw; System.Threading.Thread.Sleep(100); } catch (UnauthorizedAccessException) { if (i > 9) throw; System.Threading.Thread.Sleep(100); } } // a scanner may look at it for a moment
        public static string Put(string exe, string spare, byte[][] icos, int look) // "" = the file has this look's icon now
        {
            string fresh = Path.Combine(spare, "launcher.new"), old = Path.Combine(spare, "launcher.old");
            try
            {
                byte[] b = File.ReadAllBytes(exe); int w = Worn(b, icos); if (w == look) return ""; byte[] o = w < 0 ? null : Dyed(b, icos[w], icos[look]); if (o == null) return "This program has another icon.";
                using (var f = new FileStream(fresh, FileMode.Create, FileAccess.Write, FileShare.None)) { f.Write(o, 0, o.Length); f.Flush(true); }
                Tidy(spare, false); for (int i = 2; File.Exists(old); ++i) old = Path.Combine(spare, "launcher.old" + i); Move(exe, old); try { Move(fresh, exe); } catch { Move(old, exe); throw; }
                Tidy(spare, false); SHChangeNotify(0x2000, 0x1005, exe, null); SHChangeNotify(0x8000000, 0, null, null); return ""; // this file has changed; and the shortcuts to it
            }
            catch (Exception e) { try { File.Delete(fresh); } catch { } return e.Message; }
        }
        public static void Tidy(string spare, bool all) { try { foreach (string f in Directory.GetFiles(spare, "launcher.old*")) try { File.Delete(f); } catch { } if (all) File.Delete(Path.Combine(spare, "launcher.new")); } catch { } } // one that still runs stays
        public static void Later(string exe, string spare, byte[][] icos, int look) { wanted = look; new System.Threading.Thread(() => { lock (gate) Put(exe, spare, icos, wanted); }).Start(); } // the program's end waits for it
    }
    public static class Pc { public static double FreeGigabytes() { using (var c = new System.Management.ManagementObjectSearcher("SELECT FreePhysicalMemory FROM Win32_OperatingSystem")) foreach (System.Management.ManagementObject o in c.Get()) return Convert.ToDouble(o["FreePhysicalMemory"]) / 1048576.0; return 99; } }
}
