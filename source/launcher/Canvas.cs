// Canvas.cs: "Make my Empty Canvas" and "Fill the Library": run the tools of the Building Kit, which make everything from the person's own game. The game is only read.
// Each is made in a folder of its own and gets its real name at the very end, when all of it is there. A canvas that exists is never touched.
using System; using System.Collections.Generic; using System.Diagnostics; using System.IO; using System.Linq; using System.Text; using System.Text.RegularExpressions; using System.Threading;
namespace AtlasVI
{
    public abstract class Job // work in the background that the window can look at and stop
    {
        protected volatile bool stop; Thread worker; readonly object gate = new object(); string text = "Getting ready..."; int n, of; volatile string end;
        public string End { get { return end; } } public bool Good { get; private set; } public abstract string Title { get; } // End: how it ended; null = still at it
        public string Text { get { lock (gate) return text; } } public float Part { get { lock (gate) return of > 0 ? Math.Max(0, Math.Min(1f, (n - 1) / (float)of)) : 0; } }
        protected void Say(string t, int a, int b) { lock (gate) { text = t; if (b > 0) { n = a; of = b; } } } protected int Steps { get { lock (gate) return of; } }
        protected void Finish(bool good, string how) { Good = good; end = how; }
        protected static void Away(string folder) { for (int i = 0; Directory.Exists(folder); ++i) try { Directory.Delete(folder, true); } catch (Exception) { if (i > 20) break; Thread.Sleep(250); } }
        protected abstract void Work(); public abstract void Stop(); public void Go() { worker = new Thread(Work) { IsBackground = true }; worker.Start(); } public bool Wait(int ms) { return worker == null || worker.Join(ms); }
    }
    public abstract class Tool : Job // one of the tools: python -I -u -X utf8 <tool> <new folder> <paths.ini> --launcher. It says how far it is: "@step n of words", at the end "@done files" or "@stop why"
    {
        protected readonly string kit, tool, note; string folder; Process p; public string Python; public double Room = 2; public float Share = 1; protected string More = ""; // gigabytes that must be free; how much of a longer job it is; what else the tool is told
        protected Tool(string home, string tool, string note) { kit = Kit(home); this.tool = tool; this.note = note; }
        protected abstract string Name { get; } protected string Half { get { return Name + " (being made "; } } // only the launcher makes folders with this name
        protected abstract string Lacks_(string folder); protected abstract string Ready(string files); protected virtual string Taken(string to) { return ""; } // what is missing in a finished folder; what to say in the end; may it take the place of one that is there?
        public static string Kit(string home) { return Path.Combine(home, "Building Kit"); }
        static string Ask(string exe, string first) // does this Python work, and is it new enough? The one Windows only pretends to have says nothing
        {
            try { using (var q = Process.Start(new ProcessStartInfo(exe, first + "-I -c \"import sys; print(sys.version_info >= (3, 10), sys.executable, sep='|')\"") { UseShellExecute = false, CreateNoWindow = true, RedirectStandardOutput = true, RedirectStandardError = true })) { var o = q.StandardOutput.ReadToEndAsync(); if (!q.WaitForExit(15000)) { q.Kill(); return ""; } string t = o.Result.Trim(); return t.StartsWith("True|") ? t.Substring(5) : ""; } } catch { return ""; }
        }
        string FindPython() { return FindPython(kit, Python); } public static string FindPython(string kit, string given) { if (given != null) return given; string own = Path.Combine(kit, @"Canvas tools\python\python.exe"); foreach (var c in new[] { new[] { own, "" }, new[] { "py.exe", "-3 " }, new[] { "python.exe", "" } }) { if (c[0] == own && !File.Exists(own)) continue; string e = Ask(c[0], c[1]); if (e.Length > 0) return e; } return ""; }
        public override void Stop() { stop = true; Say("Stopping...", 0, 0); Process q = p; try { if (q != null && !q.HasExited) Kill(q); } catch { } } public static void Kill(Process q) { using (var k = Process.Start(new ProcessStartInfo("taskkill.exe", "/PID " + q.Id + " /T /F") { UseShellExecute = false, CreateNoWindow = true })) k.WaitForExit(10000); }
        void Clear() { foreach (string d in Directory.GetDirectories(kit, Half + "*")) Away(d); }
        static void Move(string from, string to) { for (int i = 0; ; ++i) try { Directory.Move(from, to); return; } catch (IOException) { if (i > 20 || Directory.Exists(to)) throw; Thread.Sleep(250); } }
        protected virtual string Put(string folder) // the finished folder gets its real name, in place of an older one; gives back why it may not
        {
            string to = Path.Combine(kit, Name), was = Directory.Exists(to) ? Taken(to) : "", old = ""; if (was.StartsWith("!")) return was.Substring(1);
            if (was.Length > 0) { old = Path.Combine(kit, Half + "old " + Guid.NewGuid().ToString("N").Substring(0, 8) + ")"); Move(to, old); } else if (Directory.Exists(to)) Directory.Delete(to, false); // only an empty folder can go this way
            try { Move(folder, to); } catch { if (old.Length > 0 && !Directory.Exists(to)) Move(old, to); throw; } return "";
        }
        protected override void Work()
        {
            string end = "", wrong = ""; bool good = false;
            try
            {
                Clear(); double free = new DriveInfo(Path.GetPathRoot(Path.GetFullPath(kit))).AvailableFreeSpace / 1073741824.0; string py = FindPython();
                if (free < Room) end = "Only " + free.ToString("0.0", System.Globalization.CultureInfo.InvariantCulture) + " GB are free on this disk. It needs " + Room.ToString("0.#", System.Globalization.CultureInfo.InvariantCulture) + " GB."; else if (py.Length == 0) end = "Python 3.10 or newer is needed. It is free: python.org"; else if (!stop)
                {
                    folder = Path.Combine(kit, Half + Guid.NewGuid().ToString("N").Substring(0, 8) + ")"); int told = -1; var err = new StringBuilder();
                    p = Process.Start(new ProcessStartInfo(py, "-I -u -X utf8 \"" + tool + "\" \"" + folder + "\" \"" + note + "\" --launcher" + More) { UseShellExecute = false, CreateNoWindow = true, RedirectStandardOutput = true, RedirectStandardError = true, StandardOutputEncoding = new UTF8Encoding(false), StandardErrorEncoding = new UTF8Encoding(false), WorkingDirectory = kit });
                    p.ErrorDataReceived += (s, e) => { if (e.Data != null) lock (err) { if (err.Length < 4000) err.AppendLine(e.Data); } }; p.BeginErrorReadLine(); if (stop) Stop();
                    for (string l; (l = p.StandardOutput.ReadLine()) != null;) { Match m = Regex.Match(l, @"^@step (\d{1,6}) (\d{1,6}) (.+)$"); if (m.Success && !stop) Say(m.Groups[3].Value.Trim(), int.Parse(m.Groups[1].Value), int.Parse(m.Groups[2].Value)); else if ((m = Regex.Match(l, @"^@done (\d{1,8})\s*$")).Success) told = int.Parse(m.Groups[1].Value); else if (l.StartsWith("@stop ")) wrong = l.Substring(6).Trim(); }
                    p.WaitForExit(); if (stop) end = "Stopped. Nothing was changed."; else if (wrong.Length > 0) end = wrong;
                    else if (p.ExitCode != 0 || told < 0) { string t; lock (err) t = err.ToString().Trim(); string last = t.Split('\n').Last().Trim(); end = "It did not work" + (last.Length > 0 ? ": " + last : ". The tools ended without a word."); }
                    else { Say("Checking it...", Steps + 1, Steps); string miss = Directory.Exists(folder) ? Lacks_(folder) : "everything"; int count = miss.Length == 0 ? Directory.EnumerateFiles(folder, "*", SearchOption.AllDirectories).Count() : 0;
                        if (miss.Length > 0) end = "It is not whole, so it was not kept. Missing: " + miss; else if (count != told) end = "It is not whole, so it was not kept: " + count + " of " + told + " files."; else { string no = Put(folder); if (no.Length > 0) end = no; else { good = true; end = Ready(count.ToString("N0", System.Globalization.CultureInfo.InvariantCulture)); } } }
                }
                if (stop && !good) end = "Stopped. Nothing was changed.";
            }
            catch (Exception e) { end = "It did not work: " + e.Message; }
            try { if (Directory.Exists(kit)) Clear(); } catch { }
            Finish(good, end);
        }
    }
    public sealed class Canvas : Tool
    {
        // One tool makes the canvas AND the real ground under its sea (make_ground.py, into Building Kit\Ground, with a ground.ini inside). Without that tool it is the canvas alone, as before.
        readonly bool full, wide; public static string GroundTool(string home) { return Path.Combine(Kit(home), @"Canvas tools\make_ground.py"); } public static bool Full(string home) { return File.Exists(GroundTool(home)); } static string Home(string home, bool wide = false) { return Full(home) ? Path.Combine(Kit(home), wide ? Ground.WideName : "Ground") : Place(home); }
        public override string Title { get { return "MAKING YOUR CANVAS..."; } } protected override string Name { get { return full ? wide ? Ground.WideName : "Ground" : "Empty Canvas"; } }
        public static string Place(string home) { return Path.Combine(Kit(home), "Empty Canvas"); } public static string Make(string home) { return Path.Combine(Kit(home), @"Canvas tools\make_canvas.py"); }
        public Canvas(string home, string note, bool wide = false) : base(home, Full(home) ? GroundTool(home) : Make(home), note) { full = Full(home); if (full) Room = 6; if (full && wide) { this.wide = true; Room = Ground.WideFree; More = " " + Ground.WideArgs; } } // wide: the ground for bigger maps
        protected override string Lacks_(string folder) { return Lacks(folder, full); } protected override string Ready(string files) { return "Your Empty Canvas is ready! " + files + " files, all from your own game."; }
        public static string Missing(string folder) // "" = a whole canvas
        {
            foreach (string f in new[] { @"world\common", @"world\commoncrc", @"world\platform", @"world\stream", "scripts" }) if (!Directory.Exists(Path.Combine(folder, f))) return f; if (!File.Exists(Path.Combine(folder, @"world\heights.txt"))) return @"world\heights.txt"; return Directory.EnumerateFileSystemEntries(Path.Combine(folder, @"world\stream")).Any() ? "" : @"the files in world\stream";
        }
        static string Lacks(string folder, bool full) // the same for a canvas with ground: its ground.ini says where everything is
        {
            if (!full) return Missing(folder); string f = Path.Combine(folder, "ground.ini"); if (!File.Exists(f)) return "ground.ini"; try { Ground.From(f); return ""; } catch (Exception e) { return e.Message; }
        }
        public static bool There(string home) { try { return Ground.Read(home) != null || !Full(home) && Missing(Place(home)).Length == 0; } catch { return true; } } // in doubt nothing is offered
        public static string Before(string home, Paths p, bool wide = false) // what is still missing for a start; "paths|..." = the Settings page helps
        {
            if (!Full(home) && !File.Exists(Make(home))) return @"The canvas tools are not here yet. They belong in Building Kit\Canvas tools."; string to = Home(home, wide); if (Directory.Exists(to) && Directory.EnumerateFileSystemEntries(to).Any()) return (wide ? "There is a ground for big maps already (" : "There is an Empty Canvas already (") + to + "), but this is missing in it: " + Lacks(to, Full(home)) + ". Please move that folder away first.";
            if (!File.Exists(p.Game)) return "paths|Please choose where the game is."; if (!File.Exists(Path.Combine(p.Rage, "openrage-cli.exe"))) return "paths|Please choose the folder of OpenRage, the one with openrage-cli.exe in it."; if (Full(home) && p.MapsFolder.Length > 0 && !string.Equals(Path.GetPathRoot(Path.GetFullPath(p.MapsFolder)), Path.GetPathRoot(Path.GetFullPath(home)), StringComparison.OrdinalIgnoreCase)) return "paths|Your maps folder has to be on the same drive as AtlasVI. Please choose one there."; return "";
        }
    }
    public sealed class Houses : Tool // the whole houses of the Library: Library tools\make_houses.py builds them after houses.plan, a list of numbers
    {
        public override string Title { get { return "MAKING THE HOUSES..."; } } protected override string Name { get { return "House pieces"; } } readonly string plan, says;
        public static string Place(string home) { return Path.Combine(Kit(home), "House pieces"); } static string Make(string home) { return Path.Combine(Kit(home), @"Library tools\make_houses.py"); } static string Plan(string home) { return Path.Combine(Kit(home), @"Library tools\houses.plan"); }
        public Houses(string home, string note) : base(home, Make(home), note) { plan = Plan(home); Room = Number(home, "work") / 1073741824.0; says = "The houses are ready: " + Number(home, "houses") + " of them, " + Number(home, "walk") + " with rooms to walk into" + Big(home) + "."; }
        static long Number(string home, string what) { try { Match m = Regex.Match(File.ReadLines(Plan(home)).First(), "\"" + what + "\":(\\d+)"); return m.Success ? long.Parse(m.Groups[1].Value) : 0; } catch { return 0; } } // the plan's first line says how many they are and how much room they take
        static string Stamp(string plan) { using (var h = System.Security.Cryptography.SHA256.Create()) using (var f = File.OpenRead(plan)) return BitConverter.ToString(h.ComputeHash(f)).Replace("-", "").ToLowerInvariant(); }
        static string Lacks(string folder, string plan) { if (!File.Exists(Path.Combine(folder, "lines.txt"))) return "lines.txt"; string f = Path.Combine(folder, "plan.txt"); return File.Exists(f) && File.ReadAllText(f).Trim() == Stamp(plan) ? "" : "the houses of this version"; }
        public static int State(string home) { try { if (!File.Exists(Make(home)) || !File.Exists(Plan(home))) return 2; if (!File.Exists(Path.Combine(Place(home), "lines.txt"))) return 0; return Lacks(Place(home), Plan(home)).Length == 0 ? 2 : 1; } catch { return 2; } } // 0: not there, 1: from an older plan, 2: nothing to do (also when the tools are not here: then nothing is offered)
        protected override string Lacks_(string folder) { return Lacks(folder, plan); } protected override string Ready(string files) { return says; }
        protected override string Taken(string to) { string own = Directory.EnumerateFileSystemEntries(to).FirstOrDefault(f => Directory.Exists(f) || !new[] { ".zdr", ".zmap", ".ztyp", ".txt" }.Contains(Path.GetExtension(f).ToLowerInvariant())); return own != null ? "!There is something in " + to + " that AtlasVI did not make: " + Path.GetFileName(own) + ". Please move it away first." : Directory.EnumerateFileSystemEntries(to).Any() ? "old" : ""; }
        static string Big(string home) { long n = Number(home, "big"); return n > 0 ? ", and " + n + " big buildings" : ""; } // skyscrapers, public buildings, shops and piers: from 1.15.0 on
        public static string About(string home) { return Number(home, "houses") + " whole houses, " + Number(home, "walk") + " of them with rooms to walk into" + Big(home); } public static long Done(string home) { return Number(home, "done"); } public static int Work_(string home) { return (int)Math.Ceiling(Number(home, "work") / 1073741824.0); }
    }
    public sealed class Pictures : Tool // the small pictures of everything in the Library and the names of its things: Library tools\make_pictures.py draws and reads them. They go into the folder Assets, beside the lists
    {
        static readonly string[] files = { "pictures.pic", "names.txt", "lists.txt" }; readonly string assets; // lists.txt is the last: it says for which lists they were made
        public override string Title { get { return "DRAWING THE PICTURES..."; } } protected override string Name { get { return "Pictures"; } }
        static string Make(string home) { return Path.Combine(Kit(home), @"Library tools\make_pictures.py"); } static string Packs(string home) { return Path.Combine(Kit(home), @"Library tools\packs.txt"); } static string Assets(string home) { return Path.Combine(Kit(home), "Assets"); }
        public Pictures(string home, string note) : base(home, Make(home), note) { assets = Assets(home); Room = 3; Share = 4; }
        static IEnumerable<string> Lists(string home) { string a = Assets(home); return Directory.GetFiles(a, "*.bin", SearchOption.AllDirectories).Where(f => !Path.GetFileName(f).Equals("Mine.bin", StringComparison.OrdinalIgnoreCase)).OrderBy(f => f.Substring(a.Length + 1).ToLowerInvariant(), StringComparer.Ordinal); }
        public static string Mark(string home) // the same sum as mark() in make_pictures.py: all lists but Mine.bin (what "Get" brought in the catalog: it needs no pictures), and packs.txt with its version
        {
            using (var all = new MemoryStream()) using (var h = System.Security.Cryptography.SHA256.Create()) { foreach (string f in Lists(home)) { byte[] s = h.ComputeHash(File.ReadAllBytes(f)); all.Write(s, 0, s.Length); } byte[] t = h.ComputeHash(Encoding.UTF8.GetBytes(File.ReadAllText(Packs(home)).Replace("\r\n", "\n"))); all.Write(t, 0, t.Length); return BitConverter.ToString(h.ComputeHash(all.ToArray())).Replace("-", "").ToLowerInvariant(); }
        }
        public static int State(string home) { try { if (!File.Exists(Make(home)) || !File.Exists(Packs(home)) || !Lists(home).Any()) return 2; if (files.Any(f => !File.Exists(Path.Combine(Assets(home), f)))) return 0; string t = File.ReadAllText(Path.Combine(Assets(home), "lists.txt")).Trim(); bool with = t.EndsWith(" photos"); if (with && !File.Exists(Path.Combine(Assets(home), "photos.pic"))) return 1; return (with ? t.Substring(0, t.Length - 7) : t) == Mark(home) ? 2 : 1; } catch { return 2; } } // 0: not there, 1: other lists or an older tool, 2: nothing to do
        protected override string Lacks_(string folder) { return files.FirstOrDefault(f => !File.Exists(Path.Combine(folder, f)) || new FileInfo(Path.Combine(folder, f)).Length == 0) ?? ""; }
        protected override string Put(string folder)
        {
            foreach (string f in files) for (int i = 0; ; ++i) try { string to = Path.Combine(assets, f), old = Path.Combine(folder, "old " + f); if (File.Exists(to)) File.Move(to, old); File.Move(Path.Combine(folder, f), to); break; } catch (IOException) { if (i > 20) throw; Thread.Sleep(250); } Directory.Delete(folder, true); return "";
        }
        public static int Count(string home) // how many things have a picture: the drawn ones and the real screenshots of the catalog
        {
            var all = new HashSet<ulong>(); int n = 0; foreach (string f in new[] { "pictures.pic", "photos.pic" }) try { using (var r = new BinaryReader(File.OpenRead(Path.Combine(Assets(home), f)))) { r.ReadInt32(); int k = r.ReadInt32(); if (f == "pictures.pic") n = k; for (int i = 0; i < k; ++i) { ulong m = r.ReadUInt64(); r.ReadInt64(); if (r.ReadInt64() != 0) all.Add(m); } } } catch (Exception) { } return Math.Max(n, all.Count);
        }
        protected override string Ready(string n) { return "The pictures are ready."; }
    }
    public sealed class Plants : Tool // what the brush for plants needs: three empty lists out of the game, a few seconds. Library tools\make_plants.py takes them
    {
        static readonly string[] files = { "plants-near.bin", "plants-far.bin", "plants-picture.bin" }; public override string Title { get { return "LOOKING AT THE PLANTS..."; } } protected override string Name { get { return "Plant lists"; } }
        static string Make(string home) { return Path.Combine(Kit(home), @"Library tools\make_plants.py"); } public static string Place(string home) { return Path.Combine(Kit(home), "Plant lists"); }
        public Plants(string home, string note) : base(home, Make(home), note) { Room = .5; Share = .05f; }
        static string Lacks(string folder) { return files.FirstOrDefault(f => !File.Exists(Path.Combine(folder, f)) || new FileInfo(Path.Combine(folder, f)).Length == 0) ?? ""; }
        public static int State(string home) { try { return !File.Exists(Make(home)) || Lacks(Place(home)).Length == 0 ? 2 : 1; } catch { return 2; } } // 1: an "Update", as for one who has an older Library; 2: nothing to do
        protected override string Lacks_(string folder) { return Lacks(folder); } protected override string Ready(string n) { return "The brush for plants is ready."; }
        protected override string Taken(string to) { string own = Directory.EnumerateFileSystemEntries(to).FirstOrDefault(f => !files.Contains(Path.GetFileName(f))); return own != null ? "!There is something in " + to + " that AtlasVI did not make: " + Path.GetFileName(own) + ". Please move it away first." : Directory.EnumerateFileSystemEntries(to).Any() ? "old" : ""; }
    }
    public sealed class Fresh : Tool // the better look of the ground (fresher grass, leaves and sand, soft light and dark) for whoever made the ground with an older version: Canvas tools\better_ground.py takes it out of the game, 2 seconds. It goes into Building Kit\Ground, so every new map has it from then on
    {
        static readonly string[] grounds = { "grass", "leaves", "moss", "sand" }, ends = { "-heights.dgtex", "-bumps.dgtex", ".dgtex" }, pictures = grounds.SelectMany(g => ends.Select(e => g + e)).ToArray(), shell = { "piece.bin", "piece.json" }; readonly string ground; // piece.json is always the last one: it says that the new look is there
        public override string Title { get { return "BETTER GROUND..."; } } protected override string Name { get { return "Ground look"; } } static string Make(string home) { return Path.Combine(Kit(home), @"Canvas tools\better_ground.py"); } static string Ground_(string home) { return Path.Combine(Kit(home), "Ground"); }
        readonly string at; public Fresh(string home, string note) : base(home, Make(home), note) { at = home; ground = Ground_(home); Room = .5; Share = .05f; }
        public static bool Old(string world) { string f = Path.Combine(world, @"ground\piece.json"); return File.Exists(f) && File.Exists(Path.Combine(world, @"ground\piece.bin")) && !File.ReadAllText(f).Contains("\"soft\""); } // ground of AtlasVI, with the look from before
        static bool Soft(string world) { string f = Path.Combine(world, @"ground\piece.json"); return File.Exists(f) && File.Exists(Path.Combine(world, @"ground\piece.bin")) && File.ReadAllText(f).Contains("\"soft\""); }
        public static bool Plain(string world, string textures) { return Soft(world) && pictures.Any(f => !File.Exists(Path.Combine(textures, f))); } // the better look, but still with the pictures from before AtlasVI 1.15.0: one saw rows of the same tufts
        public static bool Rows(string home) { try { return Plain(Path.Combine(Ground_(home), "world"), Path.Combine(Ground_(home), "textures")); } catch { return false; } }
        public static bool New(string home) { string w = Path.Combine(Ground_(home), "world"); return File.Exists(Path.Combine(w, @"ground\piece.json")) && !Old(w) && pictures.All(f => File.Exists(Path.Combine(Ground_(home), "textures", f))); }
        public static int State(string home) { try { return File.Exists(Make(home)) && (Old(Path.Combine(Ground_(home), "world")) || Rows(home)) ? 1 : 2; } catch { return 2; } } // 1: an "Update"; 2: nothing to do
        protected override string Lacks_(string folder) { return shell.Concat(pictures).FirstOrDefault(f => !File.Exists(Path.Combine(folder, f)) || new FileInfo(Path.Combine(folder, f)).Length == 0) ?? ""; } protected override string Ready(string n) { return "The ground has its better look."; }
        public static void Swap(string from, string to) // never into the old file itself: many maps share it
        {
            string fresh = to + ".new"; File.Copy(from, fresh, true); for (int i = 0; ; ++i) try { if (File.Exists(to)) File.Delete(to); File.Move(fresh, to); return; } catch (IOException) { if (i > 20) throw; Thread.Sleep(250); }
        }
        public static bool Widen(string world) // the water itself has to lie as far east as the grid of its pictures (the line W of heights.txt, squares of 512 m). Grounds made before end 6 km too early: a straight line in the sea, seen from above. The same as widen() in source\builder\coast.py, which does it for maps
        {
            string f = Path.Combine(world, @"platform\levels\americas\water.zmt"), l = File.Exists(Path.Combine(world, "heights.txt")) ? File.ReadLines(Path.Combine(world, "heights.txt")).LastOrDefault(q => q.StartsWith("W ")) : null; double w; if (l == null || !File.Exists(f) || !double.TryParse(l.Split(' ')[1], System.Globalization.NumberStyles.Float, System.Globalization.CultureInfo.InvariantCulture, out w)) return false; int east = 512 * (int)w; byte[] b = File.ReadAllBytes(f); bool done = false; if (east == 0 || b.Length < 0x34) return false;
            for (int o = 0x30, n = BitConverter.ToInt32(b, 12) / 44; n > 0 && o + 44 <= b.Length; --n, o += 44) if (BitConverter.ToInt16(b, o + 4) == 11264 && BitConverter.ToInt16(b, o) < 11264) { BitConverter.GetBytes((short)(11264 + east)).CopyTo(b, o + 4); if (BitConverter.ToInt16(b, o) == -19456) BitConverter.GetBytes((short)(east - 19456)).CopyTo(b, o); done = true; }
            if (done) { File.WriteAllBytes(f + ".made", b); try { Swap(f + ".made", f); } finally { File.Delete(f + ".made"); } } return done;
        }
        public static void Give(string shells, string skins, string world, string textures, string ini) // into a ground or a map. Its .ini has to name the pictures too
        {
            Directory.CreateDirectory(textures); foreach (string f in pictures) Swap(Path.Combine(skins, f), Path.Combine(textures, f));
            if (!Land.Ini(ini).ContainsKey("textures")) { byte[] b = File.ReadAllBytes(ini); string t = File.ReadAllText(ini); File.WriteAllText(ini + ".new", t.TrimEnd() + "\r\ntextures=" + Path.GetFileName(textures) + "\r\n", new UTF8Encoding(b.Length > 2 && b[0] == 0xEF && b[1] == 0xBB)); File.Delete(ini); File.Move(ini + ".new", ini); }
            foreach (string f in shell) Swap(Path.Combine(shells, f), Path.Combine(world, "ground", f));
        }
        public static void Give(string home, string world, string textures, string ini) { Give(Path.Combine(Ground_(home), @"world\ground"), Path.Combine(Ground_(home), "textures"), world, textures, ini); }
        public static string Textures(Map m) { var v = Land.Ini(m.Ini); return v.ContainsKey("textures") ? Path.GetFullPath(Path.Combine(m.Folder, v["textures"])) : Path.Combine(m.Folder, "textures"); }
        static byte[] Bytes(string f) { return File.Exists(f) ? File.ReadAllBytes(f) : new byte[0]; }
        void Follow(Dictionary<string, byte[]> was) // a map made with the better look brings copies of its pictures: where they are still the ones this ground had, the new ones take their place, and its next start shows them. A picture somebody put there themselves stays
        {
            foreach (Map m in Paths.Read(Paths.Default(at), at).List()) try { if (!m.Good || !Soft(m.World)) continue; string t = Textures(m); foreach (string g in grounds) if (was[g].Length > 0 && Bytes(Path.Combine(t, g + ".dgtex")).SequenceEqual(was[g])) foreach (string e in ends) Swap(Path.Combine(ground, "textures", g + e), Path.Combine(t, g + e)); } catch (Exception) { } // trouble with one map is none for the others
        }
        protected override string Put(string folder) { var was = grounds.ToDictionary(g => g, g => Bytes(Path.Combine(ground, "textures", g + ".dgtex"))); Give(folder, folder, Path.Combine(ground, "world"), Path.Combine(ground, "textures"), Path.Combine(ground, "ground.ini")); Widen(Path.Combine(ground, "world")); Follow(was); Directory.Delete(folder, true); return ""; }
    }
    public sealed class Greens : Job // "Better ground" in the menu of a map that was made before: it takes the look of Building Kit\Ground, and its builder makes its land once more. The land itself, roads, plants and things stay as they are
    {
        public readonly Map Of; readonly string home, note; volatile Process p; volatile Tool first; public string Python; public override string Title { get { return "BETTER GROUND..."; } } public Greens(string home, string note, Map m) { this.home = home; this.note = note; Of = m; }
        public static bool Can(string home, Map m) { try { return m.Good && (Fresh.Old(m.World) || !Land.Ini(m.Ini).ContainsKey("heights") /* land of its own has its own look */ && Fresh.Plain(m.World, Fresh.Textures(m))) && (Fresh.New(home) || Fresh.State(home) == 1); } catch { return false; } }
        public static string Before(Map m) { return Library.Playing() ? "Please close the game first." : !File.Exists(Path.Combine(m.World, @"ground\piece.json")) ? "Its folder is not there any more." : ""; }
        public override void Stop() { stop = true; Say("Stopping...", 0, 0); Tool t = first; if (t != null) t.Stop(); Process q = p; try { if (q != null && !q.HasExited) Tool.Kill(q); } catch { } }
        protected override void Work()
        {
            string end = ""; bool good = false; string shell = Path.Combine(Of.World, "ground"), keep = Path.Combine(shell, "before"), outs = Path.Combine(Of.Edits, "better ground"); string[] two = { "piece.bin", "piece.json" };
            try
            {
                if (!Fresh.New(home)) { var t = new Fresh(home, note) { Python = Python }; first = t; t.Go(); if (stop) t.Stop(); while (!t.Wait(100)) Say(t.Text, 1, 14); first = null; if (!t.Good) { Finish(false, t.End); return; } }
                string py = Tool.FindPython(Tool.Kit(home), Python), textures = Fresh.Textures(Of), builder = Land.Ini(Of.Ini).ContainsKey("builder") ? Path.GetFullPath(Path.Combine(Of.Folder, Land.Ini(Of.Ini)["builder"])) : "";
                if (py.Length == 0) { Finish(false, "Python 3.10 or newer is needed. It is free: python.org"); return; } if (!File.Exists(builder)) { Finish(false, "This map has no builder, so its ground cannot be made again."); return; } if (stop) { Finish(false, "Stopped. Nothing was changed."); return; }
                Directory.CreateDirectory(keep); foreach (string f in two) File.Copy(Path.Combine(shell, f), Path.Combine(keep, f), true); // the old look is kept in the map's folder
                Say("The new look...", 2, 14); Fresh.Give(home, Of.World, textures, Of.Ini); good = true;
                if (File.Exists(Path.Combine(Of.Edits, "plan.json")))
                {
                    var err = new StringBuilder(); string last = ""; int n = 2; p = Process.Start(new ProcessStartInfo(py, "-I -u -X utf8 \"" + builder + "\" \"" + Of.Edits + "\" \"" + Of.World + "\" \"" + outs + "\"") { UseShellExecute = false, CreateNoWindow = true, RedirectStandardOutput = true, RedirectStandardError = true, StandardOutputEncoding = new UTF8Encoding(false), StandardErrorEncoding = new UTF8Encoding(false), WorkingDirectory = Path.GetDirectoryName(builder) });
                    p.ErrorDataReceived += (s, e) => { if (e.Data != null) lock (err) { if (err.Length < 4000) err.AppendLine(e.Data); } }; p.BeginErrorReadLine(); if (stop) Stop(); for (string l; (l = p.StandardOutput.ReadLine()) != null;) if (l.Trim().Length > 0) { last = l.Trim(); if (!stop) Say(last + "...", Math.Min(++n, 14), 14); } p.WaitForExit(); good = p.ExitCode == 0 && !stop;
                    if (!good) { if (last.Length == 0) lock (err) last = err.ToString().Trim().Split('\n').Last().Trim(); foreach (string f in two) Fresh.Swap(Path.Combine(keep, f), Path.Combine(shell, f)); end = stop ? "Stopped. " + Of.Name + " keeps its ground as it was." : "It did not work: " + last; }
                }
                if (good) end = Of.Name + " has the better ground now. Your land is as you made it.";
            }
            catch (Exception e) { good = false; end = "It did not work: " + e.Message; try { foreach (string f in two) if (File.Exists(Path.Combine(keep, f))) Fresh.Swap(Path.Combine(keep, f), Path.Combine(shell, f)); } catch { } }
            Away(outs); Finish(good, end);
        }
    }
    public sealed class Library : Job // "Fill the Library": the houses first, so that they are there early, then the pictures and names. The button is there until both are, and again when a new version of AtlasVI has more or better ones
    {
        readonly List<Tool> todo = new List<Tool>(); volatile Tool now; public string Python; readonly string home; public override string Title { get { return "FILLING THE LIBRARY..."; } }
        public Library(string home, string note) { this.home = home; if (Fresh.State(home) < 2) todo.Add(new Fresh(home, note)); if (Plants.State(home) < 2) todo.Add(new Plants(home, note)); if (Houses.State(home) < 2) todo.Add(new Houses(home, note)); if (Pictures.State(home) < 2) todo.Add(new Pictures(home, note)); }
        public static int State(string home) { int a = Houses.State(home), b = Pictures.State(home); return a == 0 || b == 0 ? 0 : a == 1 || b == 1 || Plants.State(home) == 1 || Fresh.State(home) == 1 ? 1 : 2; }
        public override void Stop() { stop = true; Tool t = now; if (t != null) t.Stop(); }
        protected override void Work()
        {
            float at = 0, all = todo.Sum(t => t.Share); string before = ""; bool rows = Fresh.Rows(home); // only its pictures are new
            foreach (Tool t in todo)
            {
                if (stop) { Finish(false, before.Length > 0 ? before + "Stopped." : "Stopped. Nothing was changed."); return; } now = t; t.Python = Python; t.Go(); if (stop) t.Stop(); while (!t.Wait(100)) Say(t.Text, 1 + (int)(1000 * (at + t.Share * t.Part) / all), 1000);
                if (!t.Good) { Finish(false, stop && before.Length > 0 ? before + "Stopped." : before + t.End); return; } at += t.Share; if (t is Houses) before = "The houses are ready, the pictures are not. "; else if (t is Plants && t != todo.Last()) before = "The brush for plants is ready, the rest is not. "; else if (t is Fresh && t != todo.Last()) before = "The ground has its better look, the rest is not ready. ";
            }
            if (todo.All(t => t is Fresh)) { Finish(true, rows ? "The ground has its new pictures now, and so have the maps with the better ground." : "The ground has its better look now. A map you made before gets it with a right click on it: Better ground."); return; } Finish(true, "The Library is ready: " + Houses.About(home) + ", and " + Pictures.Count(home).ToString("N0", System.Globalization.CultureInfo.InvariantCulture) + " pictures.");
        }
        const long Picture_ = 171L << 20; static string Megabytes(long b) { return (b >> 20) > 995 ? "about " + (b / 1073741824.0).ToString("0.0", System.Globalization.CultureInfo.InvariantCulture) + " GB" : "about " + ((b >> 20) + 5) / 10 * 10 + " MB"; } // so much do all pictures and names need: measured
        public static string About(string home) // what the question says before it starts
        {
            bool h = Houses.State(home) < 2, p = Pictures.State(home) < 2; const string from = " What it needs comes out of your own copy of the game, which is only read.\n\nIt takes a few seconds."; bool gr = Fresh.State(home) < 2, pl = Plants.State(home) < 2; if (!h && !p) return (gr && Fresh.Rows(home) ? "This gives the ground new pictures: grass, leaves and sand without rows of the same tufts. Your maps with the better ground have them from their next start on." : gr ? "This gives the ground fresher grass, leaves and sand, with soft light and dark. Every new map has it then. A map you made before gets it with a right click on it: Better ground." : "") + (gr && pl ? "\n\nIt also makes the brush for plants ready." : pl ? "This makes the brush for plants ready." : "") + (gr ? from.Replace("a few seconds", "about half a minute") : from); return "This makes " + (h ? Houses.About(home) : "") + (h && p ? ", and " : "") + (p ? "a small picture and a name for about 15,600 things" : "") + ". All of it comes out of your own copy of the game, which is only read.\n\nIt needs " + Megabytes((h ? Houses.Done(home) : 0) + (p ? Picture_ : 0)) + " on your disk, and " + Math.Max(h ? Houses.Work_(home) : 0, p ? 3 : 0) + " GB for a moment while it works. " + (h && p ? "A fast PC needs 5 minutes for it, a slower one maybe 20." : h ? "A fast PC needs 3 minutes for it, a slower one maybe 10." : "A fast PC needs 2 minutes for it, a slower one maybe 10.");
        }
        public static Func<bool> Playing = () => Process.GetProcessesByName("vodka").Length + Process.GetProcessesByName("vodka-continued").Length > 0; // the game reads these files
        public static string Before(Paths p) { if (Playing()) return "Please close the game first."; if (!File.Exists(p.Game)) return "paths|Please choose where the game is."; return File.Exists(Path.Combine(p.Rage, "openrage-cli.exe")) ? "" : "paths|Please choose the folder of OpenRage, the one with openrage-cli.exe in it."; }
    }
}
