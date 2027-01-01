// NewMap.cs: "New map": a real copy of the Empty Canvas with a name, a size and a map.ini. The canvas itself is only read.
using System; using System.Collections.Generic; using System.Globalization; using System.IO; using System.Linq; using System.Text; using System.Text.RegularExpressions; using System.Threading;
namespace AtlasVI
{
    public sealed class MapSize // the area to build on, and how far the big map can be moved and zoomed; in metres
    {
        public string Words; public int X, Y, W, H; public float[] Big; public float Zoom; public bool Own; public int[] Room, Start; // Room: the ground there is (x, y, width, height), a map can not be larger; Start: where one arrives, always inside
        // Own: exactly what the canvas has, nothing to change
        // The box round the game's own state border, 8,704 m further east, where the canvas has Leonida's sea. The canvas tools use the same numbers.
        public static MapSize Leonida() { return new MapSize { X = -1088, Y = -8192, W = 12416, H = 17856, Big = new float[] { -2088, -10192, 12328, 11664 }, Zoom = .04f }; }
        public static MapSize All() { return new MapSize { X = -16384, Y = -16384, W = 32768, H = 32768, Own = true, Words = "the whole of Leonida" }; } // the game's own land with the sea round it
        public static string Km(int m) { return Units.Of(m, "0.0"); }
        public static string Both(int w, int h) { return Km(w) + " x " + Km(h) + " " + Units.Name; }
        public const int Least = 2000, Most = 24576;
        public static MapSize Next(MapSize now, MapSize usual, int w, int h) // a whole kilometre (or mile) more or less, round the same middle; back at the usual size it is exactly that one again
        {
            Func<int, int, int> to = (v, d) => { double u = Units.One; int k = d > 0 ? (int)Math.Floor((v + 1) / u) + 1 : d < 0 ? (int)Math.Ceiling((v - 1) / u) - 1 : 0; return d == 0 ? v : Math.Max(Least, Math.Min(Most, (int)Math.Round(k * u))); }; return Of(usual, to(now.W, w), to(now.H, h));
        }
        public static MapSize Biggest(MapSize usual) { return Of(usual, usual.Room != null ? usual.Room[2] : Most, usual.Room != null ? usual.Room[3] : Most); } // the hard limit: all the ground there is
        static MapSize Of(MapSize usual, int W_, int H_) // round the same middle
        {
            if (usual.Room != null) { W_ = Math.Min(W_, usual.Room[2]); H_ = Math.Min(H_, usual.Room[3]); } if (W_ == usual.W && H_ == usual.H) return usual;
            int cx = usual.X + usual.W / 2, cy = usual.Y + usual.H / 2; if (usual.Start != null) { cx = usual.Start[0]; cy = usual.Start[1]; } int x = (int)Math.Floor((cx - W_ / 2) / 64.0) * 64, y = (int)Math.Floor((cy - H_ / 2) / 64.0) * 64; if (usual.Room != null) { x = Inside(x, W_, usual.Room[0], usual.Room[2]); y = Inside(y, H_, usual.Room[1], usual.Room[3]); } return new MapSize { Room = usual.Room, Start = usual.Start, X = x, Y = y, W = W_, H = H_, Big = new float[] { x - 1000, y - 2000, x + W_ + 1000, y + H_ + 2000 }, Zoom = Math.Min(usual.Zoom, (float)Math.Round(360.0 / Math.Max(W_, H_), 4)), Words = Both(W_, H_) }; // a bigger map can be zoomed out further
        }
        public static MapSize Part(MapSize all, int w, int h) { return Of(all, w, h); }
        static int Inside(int a, int size, int low, int room) { return Math.Max(low, Math.Min(low + (room - size) / 64 * 64, a)); }
        bool Same(MapSize o) { return X == o.X && Y == o.Y && W == o.W && H == o.H; }
        public static float[] Line(string[] all, string key, int n) { string l = all.FirstOrDefault(q => q.StartsWith(key + " ")); if (l == null) throw new InvalidDataException("the canvas has no line " + key + " in world\\heights.txt"); var o = new List<float>(); foreach (string q in l.Substring(2).Split(new[] { ' ' }, StringSplitOptions.RemoveEmptyEntries)) { float f; if (!float.TryParse(q, NumberStyles.Float, CultureInfo.InvariantCulture, out f)) break; o.Add(f); } if (o.Count != n) throw new InvalidDataException("the canvas has a wrong line " + key + " in world\\heights.txt"); return o.ToArray(); }
        public static MapSize Of(string canvas)
        {
            string[] l = File.ReadAllLines(Path.Combine(canvas, @"world\heights.txt")); float[] k = Line(l, "K", 4), g = Line(l, "G", 4), z = Line(l, "Z", 1); var s = new MapSize { X = (int)k[0], Y = (int)k[1], W = (int)(k[2] - k[0]), H = (int)(k[3] - k[1]), Big = g, Zoom = z[0], Own = true }; if (s.W < 64 || s.H < 64 || s.W > 65536 || s.H > 65536) throw new InvalidDataException("the canvas has a wrong line K in world\\heights.txt"); return s;
        }
        // The size of the canvas is the size of its maps: whoever makes another canvas gets other maps.
        public static List<MapSize> For(string canvas)
        {
            MapSize own = Of(canvas), leo = Leonida(); string km = Both(own.W, own.H); leo.Words = Both(leo.W, leo.H) + ", as big as Leonida"; if (own.Same(leo)) { own.Words = leo.Words; return new List<MapSize> { own }; }
            if (File.Exists(Path.Combine(canvas, "leonida-first.txt"))) { own.Words = km + ", wider with more sea"; return new List<MapSize> { leo, own }; } // a canvas may say so
            own.Words = km + ", like your Empty Canvas"; return new List<MapSize> { own };
        }
    }
    // Real ground under the sea: a world made once, of which every new map gets a twin (hard links: no room, a few seconds). Building Kit\Ground\ground.ini says where it is; without it a new map is a copy of the canvas, as before.
    public sealed class Ground
    {
        public string World = "", Tiles = "", Twins = "", Builder = "", Scripts = "", Floor = "", Textures = ""; public MapSize Size; public int[] Area; // Area: the ground that is really there
        // Bigger maps need more ground than the usual one. It is made when somebody wants such a map for the first time, and lies beside the usual ground: whatever fits into that one still gets that one
        public const string WideName = "Big ground", WideArgs = "--size=24 --small"; public const double WideRoom = 3.0, WideFree = 9; public static readonly int[] Wide = { -10240, -11264, 24576, 24576 }; // as the canvas tools have it (ground.py, SIZES); the gigabytes it takes, and how many have to be free
        public static string Place(string home, bool wide = false) { return Path.Combine(home, "Building Kit", wide ? WideName : "Ground", "ground.ini"); }
        public static Ground Read(string home, bool wide = false) // null = there is none
        {
            string f = Place(home, wide); return File.Exists(f) ? From(f) : null;
        }
        public static bool Links(string home, string maps) { try { return string.Equals(Path.GetPathRoot(Path.GetFullPath(home)), Path.GetPathRoot(Path.GetFullPath(maps)), StringComparison.OrdinalIgnoreCase); } catch (Exception) { return true; } } // on another drive a map can't share the files of its ground: it gets copies of all of them, 15 GB of the big one
        public const double WideWhole = 15.1; public static bool HasWide(string home) { return File.Exists(Place(home, true)); }
        public static bool CanWide(string home) { try { return HasWide(home) || File.ReadAllText(Canvas.GroundTool(home)).Contains("--size="); } catch (Exception) { return false; } } // older canvas tools know only the usual ground
        public bool Holds(MapSize s) { return s.X >= Area[0] && s.Y >= Area[1] && s.X + s.W <= Area[0] + Area[2] && s.Y + s.H <= Area[1] + Area[3]; }
        public static Ground From(string f)
        {
            var k = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase); foreach (string raw in File.ReadAllLines(f)) { string l = raw.Trim(); int e = l.IndexOf('='); if (e > 0 && l[0] != ';') k[l.Substring(0, e).Trim()] = l.Substring(e + 1).Trim(); }
            Func<string, string> path = q => { string v; if (!k.TryGetValue(q, out v) || v.Length == 0) throw new InvalidDataException("ground.ini has no line " + q + "="); v = Path.GetFullPath(Path.Combine(Path.GetDirectoryName(f), v)); if (!File.Exists(v) && !Directory.Exists(v)) throw new InvalidDataException("the ground is not whole, this is missing: " + v); return v; };
            Func<string, int, int[]> nums = (q, n) => { string v; int[] o = null; if (k.TryGetValue(q, out v)) try { o = v.Split(new[] { ' ' }, StringSplitOptions.RemoveEmptyEntries).Select(z => int.Parse(z, CultureInfo.InvariantCulture)).ToArray(); } catch (FormatException) { } if (o == null || o.Length != n) throw new InvalidDataException("ground.ini has a wrong line " + q + "="); return o; };
            var g = new Ground { World = path("world"), Tiles = path("tiles"), Twins = path("twins"), Builder = path("builder"), Scripts = path("scripts"), Textures = k.ContainsKey("textures") ? path("textures") : "", Floor = nums("floor", 1)[0].ToString(CultureInfo.InvariantCulture) }; string[] h = File.ReadAllLines(Path.Combine(g.World, "heights.txt")); int[] a = nums("area", 4), s = nums("start", 2); if (a[2] < MapSize.Least || a[3] < MapSize.Least || a.Any(v => v % 64 != 0) || s[0] <= a[0] || s[1] <= a[1] || s[0] >= a[0] + a[2] || s[1] >= a[1] + a[3]) throw new InvalidDataException("ground.ini has a wrong area or start");
            g.Area = a; g.Size = new MapSize { X = a[0], Y = a[1], W = a[2], H = a[3], Big = MapSize.Line(h, "G", 4), Zoom = MapSize.Line(h, "Z", 1)[0], Own = true, Room = a, Start = s, Words = MapSize.Both(a[2], a[3]) + ", with real ground" }; if (k.ContainsKey("usual")) { int[] u = nums("usual", 2); if (u[0] < MapSize.Least || u[1] < MapSize.Least || u[0] > a[2] || u[1] > a[3]) throw new InvalidDataException("ground.ini has a wrong line usual="); if (u[0] < a[2] || u[1] < a[3]) { MapSize all = g.Size; g.Size = MapSize.Part(all, u[0], u[1]); g.Size.Words += ", with real ground"; } } return g; // usual: the size a map has when nobody changes it, inside the area
        }
        [System.Runtime.InteropServices.DllImport("kernel32.dll", CharSet = System.Runtime.InteropServices.CharSet.Unicode, SetLastError = true)] static extern bool CreateHardLinkW(string to, string from, IntPtr none);
        public static void Twin(string from, string to) { if (!CreateHardLinkW(to, from, IntPtr.Zero)) File.Copy(from, to, false); } // another disk, or a file that has all the names it can have
    }
    public sealed partial class NewMap : Job
    {
        const string Half = " (being made "; readonly string from, maps, name; readonly MapSize size; Ground ground; readonly World_ kind; public string Folder { get; private set; }
        public Canvas First; // the big ground, when it is not there yet: it is made before the map
        public static readonly string[] Names = Names_(); // map_names.txt: one name on a line, as many as one likes
        static string[] Names_() { using (var s = typeof(NewMap).Assembly.GetManifestResourceStream("map_names.txt")) using (var r = new StreamReader(s, Encoding.UTF8)) return r.ReadToEnd().Split('\n').Select(Clean).Where(l => l.Length > 0 && l[0] != ';').Distinct(StringComparer.OrdinalIgnoreCase).ToArray(); }
        public NewMap(string home, string maps, string name, MapSize size, Ground ground = null, World_ kind = null) { this.kind = kind ?? World_.All[0]; this.ground = this.kind.Land ? null : ground; from = this.kind.Land ? World_.LeonidaPlace(home) : Canvas.Place(home); this.maps = maps; this.name = Clean(name); this.size = size; }
        public override string Title { get { return "MAKING YOUR MAP..."; } }
        public static string Clean(string name) { return Regex.Replace(name ?? "", @"\s+", " ").Trim(); }
        public static string FolderOf(string name) // plain letters only: the game's tools do not all read others
        {
            var b = new StringBuilder(); foreach (char c in Clean(name).Normalize(NormalizationForm.FormD)) if (c < 128 && (char.IsLetterOrDigit(c) || c == ' ' || c == '-' || c == '_')) b.Append(c); string f = Regex.Replace(b.ToString(), " +", " ").Trim(); return f.Length == 0 ? "Map" : Regex.IsMatch(f, "^(con|prn|aux|nul|com[0-9]|lpt[0-9])$", RegexOptions.IgnoreCase) ? f + " map" : f;
        }
        public static string Suggest(Paths p, Random r) { var used = new HashSet<string>(p.List().Select(m => m.Name), StringComparer.CurrentCultureIgnoreCase); var free = Names.Where(n => !used.Contains(n) && !Taken(p.MapsFolder, n)).ToArray(); return free.Length > 0 ? free[r.Next(free.Length)] : "My map"; }
        static bool Taken(string maps, string name) { string t = Path.Combine(maps, FolderOf(name)); return Directory.Exists(t) || File.Exists(t); }
        public static string Before(string home, Paths p, string name, World_ kind = null) // "" = it can start
        {
            name = Clean(name); { string why = (kind ?? World_.All[0]).Lacks(home); if (why.Length > 0) return why; } if (name.Length == 0) return "Give your map a name first."; if (name.Length > 40) return "That name is too long, 40 letters at most."; if (name.IndexOfAny(new[] { '"', '\\', '|', '<', '>' }) >= 0) return "Please leave \" \\ | < > out of the name.";
            try { string full = Path.GetFullPath(p.MapsFolder); if (Regex.IsMatch(full, @"[\\/]Building Kit([\\/]|$)", RegexOptions.IgnoreCase)) return "The maps folder may not be inside the Building Kit. Choose another one under Settings."; if (Taken(full, name) || p.List().Any(m => string.Equals(m.Name, name, StringComparison.CurrentCultureIgnoreCase))) return "You have a map called " + name + " already. Take another name."; } catch (Exception e) { return "The maps folder does not work: " + e.Message; } return "";
        }
        static string N(float f) { return f.ToString("0.####", CultureInfo.InvariantCulture); }
        string GroundIni() { return string.Join("\r\n", new[] { "; a map for AtlasVI: open sea with real ground under it, so land can be raised, built and walked on. Paths without a drive letter count from this folder.", "name=" + name, "created=" + DateTime.Now.ToString("yyyy-MM-dd HH:mm", CultureInfo.InvariantCulture), "world=world", "scripts=scripts", "bare_map=1", "; no height file: open sea everywhere, this deep", "floor=" + ground.Floor, "base=empty", "grid=flat", "crc32=0", "; the area to build on, in metres", "x0=" + size.X, "y0=" + size.Y, "width=" + size.W, "height=" + size.H, "; how far the big map can be moved (west south east north), and its smallest zoom", "map=" + string.Join(" ", size.Big.Select(N)) + " " + N(size.Zoom), "tiles=" + ground.Tiles, "twins=" + ground.Twins, "builder=" + ground.Builder, "edits=work" }.Concat(ground.Textures.Length > 0 ? new[] { "; pictures of the ground that this map brings along", "textures=textures", "" } : new[] { "" })); }
        void Twin(string half) // the world of the ground out of hard links; the lists (.txt) are copies of their own, because building writes in them
        {
            string w = ground.World.TrimEnd('\\'); int cut = w.Length + 1, done = 0; var files = new List<string>(); var todo = new Stack<string>(); todo.Push(w);
            while (todo.Count > 0) { string d = todo.Pop(); Directory.CreateDirectory(d.Length == w.Length ? Path.Combine(half, "world") : Path.Combine(half, "world", d.Substring(cut))); files.AddRange(Directory.GetFiles(d)); foreach (string q in Directory.GetDirectories(d)) { string n = Path.GetFileName(q).ToLowerInvariant(); if (n != "before-edits" && n != "built") todo.Push(q); } }
            foreach (string f in files) { if (stop) return; string t = Path.Combine(half, "world", f.Substring(cut)); if (Path.GetDirectoryName(f).Length == w.Length && f.EndsWith(".txt", StringComparison.OrdinalIgnoreCase)) File.Copy(f, t, false); else Ground.Twin(f, t); if (++done % 256 == 0) Say("Laying the ground...", done, files.Count); }
            if (ground.Textures.Length > 0) { Directory.CreateDirectory(Path.Combine(half, "textures")); foreach (string f in Directory.GetFiles(ground.Textures)) File.Copy(f, Path.Combine(half, "textures", Path.GetFileName(f)), false); } Directory.CreateDirectory(Path.Combine(half, "scripts")); foreach (string f in Directory.GetFiles(ground.Scripts, "*.luau")) File.Copy(f, Path.Combine(half, "scripts", Path.GetFileName(f)), false); if (Directory.EnumerateFiles(Path.Combine(half, "world"), "*", SearchOption.AllDirectories).Count() != files.Count) throw new IOException("not everything of the ground was taken over");
        }
        string Ini() { return string.Join("\r\n", new[] { "; a map for AtlasVI: a copy of the Empty Canvas. Paths without a drive letter count from this folder.", "name=" + name, "created=" + DateTime.Now.ToString("yyyy-MM-dd HH:mm", CultureInfo.InvariantCulture), "world=world", "scripts=scripts", "bare_map=1", "; no height file: open sea everywhere, this deep", "floor=-70", "base=empty", "grid=flat", "crc32=0", "; the area to build on, in metres", "x0=" + size.X, "y0=" + size.Y, "width=" + size.W, "height=" + size.H, "; how far the big map can be moved (west south east north), and its smallest zoom", "map=" + string.Join(" ", size.Big.Select(N)) + " " + N(size.Zoom), "tiles=tiles.bin", "edits=work", "" }); }
        string LandIni() { return string.Join("\r\n", new[] { "; a map for AtlasVI: the game's own Leonida, without its missions (a copy of the Leonida Canvas). Paths without a drive letter count from this folder.", "name=" + name, "created=" + DateTime.Now.ToString("yyyy-MM-dd HH:mm", CultureInfo.InvariantCulture), "world=world", "scripts=scripts", "floor=-70", "base=leonida", "grid=flat", "crc32=0", "; the area to build on, in metres", "x0=" + size.X, "y0=" + size.Y, "width=" + size.W, "height=" + size.H, "tiles=tiles.bin", "edits=work", "" }); }
        public static string Settings(string text, MapSize s) // the same sizes for the plugin that loads the world. Its building area may only grow: old things of the game are kept out of it
        {
            string nl = text.Contains("\r\n") ? "\r\n" : "\n"; string[] l = text.Split(new[] { nl }, StringSplitOptions.None); float[] o = MapSize.Line(l, "K", 4); MapSize.Line(l, "G", 4); MapSize.Line(l, "Z", 1); if (s.Own) return text; Action<string, string> put = (k, v) => l[Array.FindIndex(l, q => q.StartsWith(k + " "))] = k + " " + v;
            put("K", string.Join(" ", new[] { Math.Min(o[0], s.X), Math.Min(o[1], s.Y), Math.Max(o[2], s.X + s.W), Math.Max(o[3], s.Y + s.H) }.Select(N))); put("G", string.Join(" ", s.Big.Select(N))); put("Z", N(s.Zoom)); return string.Join(nl, l);
        }
        protected override void Work()
        {
            string half = ""; string end = ""; bool good = false;
            if (First != null)
            {
                First.Python = Python; First.Go(); if (stop) First.Stop(); while (!First.Wait(100)) if (!stop) Say(First.Text, 1 + (int)(1000 * First.Part), 1000);
                try { if (First.Good) ground = Ground.Read(Home, true); } catch (Exception e) { end = "It did not work: " + e.Message; } if (!First.Good || end.Length > 0) { Finish(false, end.Length > 0 ? end : First.End); return; }
            }
            try
            {
                string to = Path.Combine(Path.GetFullPath(maps), FolderOf(name)); Say("Looking at the canvas...", 0, 0); Directory.CreateDirectory(maps); foreach (string old in Directory.GetDirectories(maps, "*" + Half + "????????)")) if (Regex.IsMatch(old, @" \(being made [0-9a-f]{8}\)$")) Away(old); /* left behind when the PC went off halfway */ var files = new List<FileInfo>(); if (ground == null) foreach (string part in new[] { "world", "scripts" }) files.AddRange(new DirectoryInfo(Path.Combine(from, part)).EnumerateFiles("*", SearchOption.AllDirectories)); long all = files.Sum(f => f.Length), done = 0;
                if (ground != null && !Ground.Links(ground.World, to)) all = new DirectoryInfo(ground.World).EnumerateFiles("*", SearchOption.AllDirectories).Sum(f => f.Length); double free = new DriveInfo(Path.GetPathRoot(to)).AvailableFreeSpace / 1073741824.0, need = all / 1073741824.0 + 1; if (free < need) end = "Only " + free.ToString("0.0", CultureInfo.InvariantCulture) + " GB are free on that disk. It needs " + need.ToString("0.0", CultureInfo.InvariantCulture) + " GB.";
                else
                {
                    half = to + Half + Guid.NewGuid().ToString("N").Substring(0, 8) + ")"; int cut = from.TrimEnd('\\').Length + 1; if (ground != null) { Directory.CreateDirectory(half); Twin(half); } else foreach (string d in new[] { "world", "scripts" }) { Directory.CreateDirectory(Path.Combine(half, d)); foreach (string q in Directory.EnumerateDirectories(Path.Combine(from, d), "*", SearchOption.AllDirectories)) Directory.CreateDirectory(Path.Combine(half, q.Substring(cut))); }
                    foreach (FileInfo f in files) { if (stop) break; string t = Path.Combine(half, f.FullName.Substring(cut)); f.CopyTo(t, false); if ((f.Attributes & FileAttributes.ReadOnly) != 0) File.SetAttributes(t, FileAttributes.Normal); done += f.Length; Say("Copying the canvas...", (int)(done / 1024) + 1, (int)(all / 1024) + 1); }
                    if (!stop)
                    {
                        Say("Finishing " + name + "...", 0, 0); var there = new DirectoryInfo(half).EnumerateFiles("*", SearchOption.AllDirectories).ToList(); if (ground == null && (there.Count != files.Count || there.Sum(f => f.Length) != all)) throw new IOException("not everything was copied");
                        if (ground == null) File.WriteAllBytes(Path.Combine(half, "tiles.bin"), new byte[0]); string h = Path.Combine(half, @"world\heights.txt"); string was = File.ReadAllText(h), now = kind.Land ? was : Settings(was, size); if (now != was) File.WriteAllText(h, now, new UTF8Encoding(false)); Directory.CreateDirectory(Path.Combine(half, "work")); File.WriteAllText(Path.Combine(half, "map.ini"), kind.Land ? LandIni() : ground != null ? GroundIni() : Ini(), new UTF8Encoding(false)); if (Want != null && ground != null) { string why = Shape(half); if (why.Length > 0) throw new InvalidDataException(why); } Map m = Map.Read(half); if (!m.Good) throw new InvalidDataException(m.Wrong);
                        for (int i = 0; ; ++i) try { Directory.Move(half, to); break; } catch (IOException) { if (i > 20 || Directory.Exists(to)) throw; Thread.Sleep(250); } Folder = to; good = true; string not = Want != null && ground != null ? Raise(to) : ""; end = not.Length == 0 ? name + " is ready! Press Open and start building." : name + not + " Open it and press Build in the editor.";
                    }
                }
            }
            catch (Exception e) { end = "It did not work: " + e.Message; }
            if (!good) { if (stop) end = "Stopped. No map was made."; if (half.Length > 0) Away(half); } Finish(good, end);
        }
        public override void Stop() { stop = true; Say("Stopping...", 0, 0); if (First != null) First.Stop(); Halt(); }
    }
    public sealed class Trash : Job // "Delete this map": its folder goes to the Recycle Bin, where one can get it back. Only a folder in which nothing lies but what AtlasVI made itself
    {
        public readonly Map Of; readonly bool good_bye; public Trash(Map m, bool forever = false) { Of = m; good_bye = forever; } public override string Title { get { return "DELETING THE MAP..."; } } public override void Stop() { }
        static readonly Regex ours = new Regex(@"^(map\.ini|tiles\.bin|picture( before)?\.jpg|scripts|textures|work|world([ -].*)?|desktop\.ini|thumbs\.db)$", RegexOptions.IgnoreCase);
        public static Func<string, Action<float>, string> Throw = Bin.Throw; // "" = it is in the bin
        public static string Before(string home, Map m) // "" = it may go
        {
            try
            {
                string f = Path.GetFullPath(m.Folder).TrimEnd('\\'), all = Path.GetFullPath(home).TrimEnd('\\') + "\\"; if (!Directory.Exists(f)) return "Its folder is not there any more."; if (all.StartsWith(f + "\\", StringComparison.OrdinalIgnoreCase) || f.Length < 4 || !File.Exists(Path.Combine(f, "map.ini"))) return "That is not the folder of a map. AtlasVI leaves it alone."; if (Library.Playing()) return "Please close the game first.";
                var other = new DirectoryInfo(f).EnumerateFileSystemInfos().Where(q => !ours.IsMatch(q.Name) || (q.Attributes & FileAttributes.ReparsePoint) != 0).Select(q => q.Name).ToArray(); if (other.Length > 0) return "There are other things in its folder too: " + string.Join(", ", other.Take(3)) + (other.Length > 3 ? " and " + (other.Length - 3) + " more" : "") + ". AtlasVI only deletes what it made itself."; return "";
            }
            catch (Exception e) { return "It did not work: " + e.Message; }
        }
        void At(string t, float part) { Say(t, 1 + (int)(Math.Max(0, Math.Min(1f, part)) * 1000), 1000); }
        protected override void Work()
        {
            string why = "", name = Of.Name; var watch = System.Diagnostics.Stopwatch.StartNew();
            try
            {
                At("Counting its files...", 0); var files = new List<string>(); var folders = new List<string>(); var next = new Stack<string>(); next.Push(Of.Folder); // links are never followed
                while (next.Count > 0) { string d = next.Pop(); folders.Add(d); foreach (var q in new DirectoryInfo(d).EnumerateFileSystemInfos()) if ((q.Attributes & FileAttributes.Directory) == 0) files.Add(q.FullName); else if ((q.Attributes & FileAttributes.ReparsePoint) != 0) throw new IOException("there is a link to another folder in it: " + q.Name); else next.Push(q.FullName); }
                if (good_bye)
                {
                    int n = 0; foreach (string f in files) { var a = File.GetAttributes(f); if ((a & FileAttributes.ReadOnly) != 0) File.SetAttributes(f, a & ~FileAttributes.ReadOnly); File.Delete(f); if (++n % 50 == 0) At("Deleting it for good...", n / (float)files.Count * .98f); }
                    for (int i = folders.Count - 1; i >= 0; --i) Directory.Delete(folders[i], false);
                }
                else
                { // Windows moves the folder in one go and only says when it is done. Until then the bar follows how long so many files take: 0.06 ms each, measured
                    string words = "Moving it to the Recycle Bin..."; double all = 400 + files.Count * .065, from = watch.Elapsed.TotalMilliseconds; bool done = false; var tick = new Thread(() => { while (!done) { double x = (watch.Elapsed.TotalMilliseconds - from) / all; At(words, (float)(x < .8 ? x : .8 + .19 * (1 - Math.Exp((.8 - x) * 3)))); Thread.Sleep(40); } }) { IsBackground = true }; tick.Start();
                    try { why = Throw(Of.Folder, null); } finally { done = true; tick.Join(); }
                }
            }
            catch (Exception e) { why = "It did not work: " + e.Message; }
            if (why.Length == 0) { At("Done!", 1); int rest = 900 - (int)watch.ElapsedMilliseconds; Thread.Sleep(Math.Max(350, rest)); } // long enough to be read
            Finish(why.Length == 0, why.Length > 0 ? why : good_bye ? name + " is gone for good." : name + " is in the Recycle Bin. You can still get it back from there.");
        }
    }
}
