// NewLand.cs: "New map" with land on it from the start. What the land looks like is worked out by the builder's fast.dll (newland.cpp, land_maker.hpp); here are what one wishes for, the page with the rolls, and what happens after a map was made: its land gets solid, so one can walk on it at the first start
using System; using System.Collections.Generic; using System.Diagnostics; using System.Drawing; using System.Drawing.Drawing2D; using System.Drawing.Imaging; using System.Globalization; using System.IO; using System.Linq; using System.Runtime.InteropServices; using System.Text; using System.Windows.Forms;
namespace AtlasVI
{
    public sealed class Wish // what somebody wants their land to be like. The same numbers make the same land on every PC, so a number can be given to a friend
    {
        public int Seed = 1, Style, Size = 1, High = 50, Ragged = 50, Wood = 50; public int First; /* only for design c: the number the eight on the page come from, 0 = its own */ // Style: 0 to 7, as in Names; Size: small, medium, large, huge, giant; the three wishes go from 0 to 100
        public static readonly string[] Names = { "Tropical island", "Mountain island", "Volcano island", "Island chain", "Horseshoe bay", "Green plains", "Desert island", "Fjords" }, Short = { "Tropical", "Mountain", "Volcano", "Chain", "Horseshoe", "Plains", "Desert", "Fjords" }, Lines = { "Broad beaches and a lagoon", "One big mountain, a wide plain", "A crater and black rock", "Small islands, shallow water", "A harbor inside a ring of hills", "Flat, with room for a city", "Dunes, tables of rock, an oasis", "High cliffs, deep arms of the sea" };
        public static int[] Shown = { 0, 1, 2, 3, 4, 5, 6, 7 }; // the kinds on the page, in this order. Leave one out here and it is gone; the numbers themselves stay as they are, every land that was ever made goes by them
        public static readonly int[] Across = { 1000, 2000, 4000, 8000, 16000 }, Room = { 1792, 2816, 4736, 8704, 17408 }; // metres: from coast to coast, and how much of the map it takes with its shallow water
        public int[] All { get { return new[] { Seed, Style, Size, High, Ragged, Wood }; } } public string Key { get { return string.Join("/", All); } } public Wish Twin() { return (Wish)MemberwiseClone(); }
        public static bool Fits(int size, MapSize m) { return m != null && Room[size] <= m.W && Room[size] <= m.H; }
        public static string[] Parts(float[] f) // the highest top (m), the land (square km), how much is flat
        {
            bool mi = Units.Miles; Func<double, string, string> n = (v, form) => v.ToString(form, CultureInfo.InvariantCulture); Func<double, double, double> to = (v, step) => Math.Round(v / step) * step; /* the picture is worked out more roughly than the land: only round numbers are true for both */ return new[] { n(mi ? f[1] / 2.589988 : f[1], "0.0") + (mi ? " sq mi" : " km\u00B2") + " of land", "up to " + (mi ? n(to(f[0] * 3.28084, 50), "0") + " ft" : n(to(f[0], 10), "0") + " m") + " high", "about " + n(to(f[2] * 100, 5), "0") + " % flat" };
        }
    }
    public static class LandMaker // the functions of fast.dll. A builder from before has none of them: then "New map" is the open sea, as always
    {
        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)] static extern IntPtr LoadLibraryW(string f); [DllImport("kernel32.dll", CharSet = CharSet.Ansi, ExactSpelling = true)] static extern IntPtr GetProcAddress(IntPtr m, string n);
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)] delegate int Preview_(int[] wish, int wide, int high, float round, IntPtr dots, float[] facts); [UnmanagedFunctionPointer(CallingConvention.Cdecl)] public delegate int Tell(int hundredths);
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)] delegate int Plan_(int[] wish, int[] map, [MarshalAs(UnmanagedType.LPWStr)] string folder, [MarshalAs(UnmanagedType.LPWStr)] string brushes, Tell tell, float[] facts);
        static Preview_ preview; static Plan_ plan; static string from = ""; static readonly object gate = new object();
        public static bool Ready(string builder) // builder: live_build.py, as ground.ini names it
        {
            lock (gate)
            {
                if (string.IsNullOrEmpty(builder)) return false; if (from == builder) return plan != null; from = builder; preview = null; plan = null; string f = Path.Combine(Path.GetDirectoryName(builder), @"fast\fast.dll"); if (!File.Exists(f)) return false; IntPtr m = LoadLibraryW(f); if (m == IntPtr.Zero) return false; IntPtr a = GetProcAddress(m, "newland_preview"), b = GetProcAddress(m, "newland_plan"); if (a == IntPtr.Zero || b == IntPtr.Zero) return false;
                preview = (Preview_)Marshal.GetDelegateForFunctionPointer(a, typeof(Preview_)); plan = (Plan_)Marshal.GetDelegateForFunctionPointer(b, typeof(Plan_)); return true;
            }
        }
        public static bool Draw(Wish w, Bitmap onto, float round, float[] facts) // the land from above over a picture of the sea
        {
            using (var b = new Bitmap(onto.Width, onto.Height, PixelFormat.Format32bppArgb))
            {
                var k = b.LockBits(new Rectangle(0, 0, b.Width, b.Height), ImageLockMode.WriteOnly, PixelFormat.Format32bppArgb); int r; try { r = preview(w.All, b.Width, b.Height, round, k.Scan0, facts); } finally { b.UnlockBits(k); } if (r != 0) return false; using (Graphics g = Graphics.FromImage(onto)) g.DrawImageUnscaled(b, 0, 0); return true; // the picture's rows lie close together: 4 bytes a dot
            }
        }
        public static string Write(Wish w, MapSize s, int[] start, string folder, string brushes, Func<int, bool> go) // the plan of the land into the folder of a new map. "" = good
        {
            Tell t = q => go(q) ? 0 : 1; int r = plan(w.All, new[] { s.X, s.Y, s.W, s.H, start[0], start[1] }, folder, File.Exists(brushes) ? brushes : null, t, new float[12]); GC.KeepAlive(t);
            return r == 0 ? "" : r == 1 ? "stopped" : r == 2 ? "This land is too big for a map of this size." : r == 3 ? "The land could not be saved. Is the disk full?" : "The land could not be made.";
        }
    }
    public sealed partial class NewMap
    {
        public Wish Want; public string Python, Home = ""; Process p; // Want: null = open sea
        string Shape(string half) { int[] s = size.Start ?? new[] { size.X + size.W / 2, size.Y + size.H / 2 }; return LandMaker.Write(Want, size, s, Path.Combine(half, "work"), Path.Combine(Home, @"Building Kit\Assets\Plants\Brushes.txt"), q => { if (!stop) Say("Shaping your land...", q, 100); return !stop; }); }
        string Ask(string py, string args, Action<string> line) // one start of the builder; gives back its last line. An exit code that is not 0 begins with "!"
        {
            var err = new StringBuilder(); string last = ""; p = Process.Start(new ProcessStartInfo(py, "-I -B -u -X utf8 \"" + ground.Builder + "\" " + args) { UseShellExecute = false, CreateNoWindow = true, RedirectStandardOutput = true, RedirectStandardError = true, StandardOutputEncoding = new UTF8Encoding(false), StandardErrorEncoding = new UTF8Encoding(false), WorkingDirectory = Path.GetDirectoryName(ground.Builder) });
            p.ErrorDataReceived += (s, e) => { if (e.Data != null) lock (err) if (err.Length < 4000) err.AppendLine(e.Data); }; p.BeginErrorReadLine(); if (stop) Halt(); for (string l; (l = p.StandardOutput.ReadLine()) != null;) if (l.Trim().Length > 0) { last = l.Trim(); if (line != null && !stop) line(last); } p.WaitForExit(); bool good = p.ExitCode == 0; p = null; if (good) return last; if (last.Length == 0) lock (err) last = err.ToString().Trim().Split('\n').Last().Trim(); return "!" + last;
        }
        void Halt() { Process q = p; try { if (q != null && !q.HasExited) Tool.Kill(q); } catch { } }
        string Raise(string map) // the land gets solid, as the Build button does it, so that one can walk on it at the first start. "" = good, else how the sentence goes on after the map's name
        {
            string world = Path.Combine(map, "world"), work = Path.Combine(map, "work"), outs = Path.Combine(work, "first build"), py = Tool.FindPython(Tool.Kit(Home), Python); if (py.Length == 0) return " is made. To make its land solid you need Python 3.10 or newer, it is free: python.org. After that:"; const string Halted = " is made, but you stopped before its land was solid.";
            try
            {
                int n = 0; Say("Getting the ground ready...", ++n, 12); string shells = Plants.Place(Home); if (Directory.Exists(shells)) Ask(py, "--ready \"" + world + "\" \"" + shells + "\"", null); if (!stop) { Say("Getting the rock ready...", ++n, 12); Ask(py, "--rock \"" + world + "\"", null); } if (stop) return Halted;
                string end = Ask(py, "\"" + work + "\" \"" + world + "\" \"" + outs + "\"", l => Say(l.StartsWith("Built") ? "Almost done..." : l + "...", Math.Min(++n, 12), 12)); return stop ? Halted : end.StartsWith("!") ? " is made, but its land could not be built: " + end.Substring(1).TrimEnd('.') + "." : "";
            }
            catch (Exception e) { return stop ? Halted : " is made, but its land could not be built: " + e.Message.TrimEnd('.') + "."; } finally { Away(outs); }
        }
    }
    public sealed partial class MainWindow
    {
        public const int LandBase = 6000 /* the open sea, then the eight kinds of land */, BtnRoll = 6010, BtnBack = 6011, BtnNext = 6012, LandSize = 6040 /* one for each size */, BtnArea = 6017, BtnNumber = 6018, PickBase = 6020, SlideBase = 6100; const int Stops = 11;
        public static char Design = 'a'; public static bool LandFirst = true; /* does the page begin with a land, or with the open sea? */ public Wish Want; readonly List<Wish> rolls = new List<Wish>(); int roll = -1; bool area; Image[] tiles; // Want: null = open sea; rolls: all of them, so that one can go back to one before
        sealed class Shot { public Bitmap B; public float[] F = new float[3]; } readonly Dictionary<string, Shot> shots = new Dictionary<string, Shot>(); readonly List<string> asked = new List<string>(); readonly HashSet<string> looked = new HashSet<string>(); /* what is on the page now: whoever rolls quickly does not wait for pictures nobody sees any more */ Shot shown; Bitmap water; internal bool Drawing { get { return asked.Count > 0; } } public TextBox Number; RectangleF numberAt;
        bool Lands { get { return Naming != null && !World_.Pick /* that page is about other things: no land sneaks in from here */ && Kind.Id != "leonida" && Under != null && LandMaker.Ready(Under.Builder); } }
        const string RollOn = "Roll until you like it. It comes with a few rock arches, and in the editor you can change all of it.", AllYours = "Nothing but water: all of the land will be yours.";
        void BeginLands() { area = false; rolls.Clear(); roll = -1; EndLands(); Want = Lands && LandFirst ? Roll_(new Wish { Style = Wish.Shown[0] }) : null; FitLand(); if (Lands) Tell(Want == null ? AllYours : RollOn, false); }
        void EndLands() { NumberDone(false); foreach (Shot e in shots.Values) e.B.Dispose(); shots.Clear(); shown = null; }
        bool grown; // the map got bigger by itself, for a land that had no room on it
        MapSize RoomFor(int size) { if (Wish.Fits(size, Size_)) return Size_; if (Wish.Fits(size, Usual)) return Usual; MapSize m = MapSize.Biggest(Usual); return Wish.Fits(size, m) ? m : null; } // the map for a land of this size: the chosen one, else the usual one, else the biggest. null = there is no ground for it
        void FitLand() { while (Want != null && Want.Size > 0 && !Wish.Fits(Want.Size, Size_)) --Want.Size; } // the map got smaller: so does the land
        void AskNumber() // the number itself is a button: a friend's land comes with its number
        {
            Number = new TextBox { BorderStyle = BorderStyle.None, MaxLength = 9, BackColor = L.Field, ForeColor = L.Text, Font = new Font("Segoe UI Semibold", 15 * S, GraphicsUnit.Pixel), Text = Want.Seed.ToString(), Left = (int)(numberAt.X * S), Top = (int)((numberAt.Y + 1) * S), Width = (int)(92 * S) }; Controls.Add(Number); Number.SelectAll(); Number.Focus(); Tell("Type the number of a land. With the same kind, size and sliders it is the same land on every PC.", false);
        }
        void NumberDone(bool take) { if (Number == null) return; TextBox t = Number; Number = null; int v; if (take && Want != null && int.TryParse(t.Text.Trim(), out v) && v > 0 && v != Want.Seed) { Wish w = Want.Twin(); Roll_(w).Seed = v; Want = rolls[roll]; } Controls.Remove(t); t.Dispose(); if (Naming != null) Naming.Focus(); Invalidate(); }
        Wish Roll_(Wish of) { Wish w = of.Twin(); w.First = 0; w.Seed = dice.Next(1, 100000); if (rolls.Count > roll + 1) rolls.RemoveRange(roll + 1, rolls.Count - roll - 1); rolls.Add(w); roll = rolls.Count - 1; return w; }
        internal List<Wish> Eight() { var o = new List<Wish>(); if (Want == null) return o; int f = Want.First > 0 ? Want.First : Want.Seed; for (int i = 0; i < 8; ++i) { Wish w = Want.Twin(); w.First = f; w.Seed = i == 0 ? f : 1 + (int)((f * 7919L + 104729L * i) % 99999); o.Add(w); } return o; } // design c: eight at once, the first is the one that was rolled, the others follow from its number
        public bool DoLand(int id) // a button of this page
        {
            if (Number != null) NumberDone(true); if (id < LandBase || id >= SlideBase + 64) return false; if (!Lands) return true; if (id == BtnNumber) { if (Want != null) AskNumber(); Invalidate(); return true; }
            if (id < BtnRoll) { if (id > LandBase + Wish.Shown.Length) return true; if (id == LandBase) Want = null; else { int kind = Wish.Shown[id - LandBase - 1]; Wish w = (Want ?? (rolls.Count > 0 ? rolls[roll] : new Wish())).Twin(); if (Want == null || w.Style != kind) { w.Style = kind; Want = Roll_(w); FitLand(); } } area = false; Tell(Want == null ? AllYours : RollOn, false); }
            else if (id == BtnArea) area = !area; else if (Want == null) return true; else if (id == BtnRoll) Want = Roll_(Want); else if (id == BtnBack) { if (roll > 0) { Want = rolls[--roll]; FitLand(); } } else if (id == BtnNext) { if (roll + 1 < rolls.Count) { Want = rolls[++roll]; FitLand(); } }
            else if (id >= LandSize && id < LandSize + Wish.Across.Length) { int size = id - LandSize; MapSize m = grown && Wish.Fits(size, Usual) ? Usual : RoomFor(size); if (m == null) Tell("That land is too big for the ground you have.", true); else { if (m != Size_) { Size_ = m; grown = m != Usual; } Want.Size = size; Tell(RollOn, false); } }
            else if (id >= PickBase && id < PickBase + 8) Want = rolls[roll] = Eight()[id - PickBase]; else if (id >= SlideBase) { int k = (id - SlideBase) / 16, v = (id - SlideBase) % 16; if (v < Stops) { v = v * 100 / (Stops - 1); if (k == 0) Want.High = v; else if (k == 1) Want.Ragged = v; else Want.Wood = v; } }
            if (Naming != null) Naming.Focus(); Invalidate(); return true;
        }
        Shot See(Wish w, float wide, float high, float round) // its picture; while it is being drawn, the one before stays
        {
            int a = Math.Max(16, (int)(wide * S)), b = Math.Max(16, (int)(high * S)); string key = w.Key + "|" + a + "x" + b + "|" + round.ToString("0.00"); Shot o; lock (looked) looked.Add(key); if (shots.TryGetValue(key, out o)) return o; if (!asked.Contains(key))
            {
                asked.Add(key); if (water == null || water.Width != a || water.Height != b) { if (water != null) water.Dispose(); water = OpenSea(a, b); } var s = new Shot { B = new Bitmap(water) }; Wish q = w.Twin(); Action put = () => { asked.Remove(key); if (shots.Values.Sum(e => 4L * e.B.Width * e.B.Height) > 80 << 20) { foreach (Shot e in shots.Values) if (e != shown) e.B.Dispose(); shots.Clear(); } if (s.F != null && Naming != null) shots[key] = s; else s.B.Dispose(); Invalidate(); };
                if (!IsHandleCreated) { LandMaker.Draw(q, s.B, round, s.F); put(); return s; } System.Threading.ThreadPool.QueueUserWorkItem(z => { bool late; lock (looked) late = !looked.Contains(key); if (late || !LandMaker.Draw(q, s.B, round, s.F)) s.F = null; try { BeginInvoke(put); } catch (InvalidOperationException) { } });
            } return null;
        }
        void Land_(Graphics g, Wish w, float x, float y, float wide, float high, float corner, float round, bool main) { Shot s = See(w, wide, high, round); if (main) { if (s != null) shown = s; else s = shown; } if (s != null && corner <= 0) g.DrawImage(s.B, Q(x, y, wide, high)); else if (s != null) Cover(g, s.B, x, y, wide, high, corner); else Box(g, x, y, wide, high, corner, Color.FromArgb(255, 17, 62, 118)); }
        Image Tile(int i) { if (tiles == null) { tiles = new Image[9]; tiles[0] = View("sea_small"); for (int k = 0; k < 8; ++k) using (Image r = Res("land_" + k + ".jpg")) tiles[k + 1] = new Bitmap(r); } return tiles[i]; }
        string[] Facts_ { get { return shown == null || shown.F[1] <= 0 ? new string[0] : Wish.Parts(shown.F); } }
        void Pips(Graphics g, float x, float y, float d, Color c, Color ink) { GraphicsState st = g.Save(); g.TranslateTransform((x + d / 2) * S, (y + d / 2) * S); g.RotateTransform(-12); g.TranslateTransform(-(x + d / 2) * S, -(y + d / 2) * S); Box(g, x, y, d, d, d * .24f, c); float p = d * .19f; foreach (var q in new[] { new[] { .27f, .27f }, new[] { .73f, .27f }, new[] { .5f, .5f }, new[] { .27f, .73f }, new[] { .73f, .73f } }) Box(g, x + d * q[0] - p / 2, y + d * q[1] - p / 2, p, p, p / 2, ink); g.Restore(st); } // a die that shows five
        void Step(Graphics g, float x, float y, float h, int id, bool can, int way) // a small arrow to the land before or after this one. Both stand there as soon as there is more than one, so none of them moves under the mouse
        {
            Box(g, x, y, 38, h, 9, Color.FromArgb(can && over == id ? 240 : 205, can && over == id ? L.Near : L.Side)); using (var n = new Pen(can ? L.Text : L.Faint, 2 * S) { StartCap = LineCap.Round, EndCap = LineCap.Round, LineJoin = LineJoin.Round }) g.DrawLines(n, new[] { new PointF((x + 19 - 3 * way) * S, (y + h / 2 - 6) * S), new PointF((x + 19 + 3 * way) * S, (y + h / 2) * S), new PointF((x + 19 - 3 * way) * S, (y + h / 2 + 6) * S) }); Hit(x, y, 38, h, id);
        }
        void RollButton(Graphics g, string t, float x, float y, float w, float h) { Box(g, x, y, w, h, 9, over == BtnRoll ? L.AccentNear : L.Accent); float text = Wide(g, t, 15.5f, 1), a = x + (w - text - 28) / 2; Pips(g, a, y + (h - 19) / 2, 19, L.Ink, over == BtnRoll ? L.AccentNear : L.Accent); Words(g, t, a + 28, y, text + 6, h, 15.5f, L.Ink, 1); Hit(x, y, w, h, BtnRoll); if (rolls.Count > 1) { Step(g, x - 86, y, h, BtnBack, roll > 0, -1); Step(g, x - 46, y, h, BtnNext, roll + 1 < rolls.Count, 1); } }
        void Shade(Graphics g, string t, float x, float y, float w, float h, float size, Color c, int kind) { Words(g, t, x, y + 1.2f, w, h, size, Color.FromArgb(150, 4, 14, 24), kind); Words(g, t, x, y, w, h, size, c, kind); }
        void DrawLands(Graphics g) // the upper part of the page
        {
            lock (looked) looked.Clear(); float x = Left_, wide = W - Left_, l = x + 32, right = W - 32; int many = Wish.Shown.Length + 1, on = Want == null ? 0 : Array.IndexOf(Wish.Shown, Want.Style) + 1; Func<int, int> kind = i => i == 0 ? 0 : Wish.Shown[i - 1] + 1; Func<int, string> name = i => i == 0 ? "Open sea" : Wish.Short[kind(i) - 1]; Box(g, x, 0, wide, Low, 0, L.Main);
            if (Design == 'a')
            { // the land large, the kinds in one slim row below it
                if (on == 0) Sea(g, Q(x, 0, wide, 440), Size_.W / 1000f, Size_.H / 1000f, true); else if (area) InMap(g, x, 0, wide, 440, 0); else { Land_(g, Want, x, 0, wide, 440, 0, 1.13f, true); Shade(g, Wish.Names[Want.Style], l, 20, 260, 34, 24, L.Text, 1); string[] f = Facts_; for (int i = 0; i < f.Length; ++i) Shade(g, f[i], l, 54 + 21 * i, 200, 22, 14.5f, L.Text, 0); Number_(g, l, 402, true); RollButton(g, "Roll again", right - 142, 388, 142, 38); }
                for (int i = 0; i < many; ++i) { float w = Math.Min(112, (right - l - (many - 1) * 8) / many), a = l + i * (w + 8); bool o = i == on; if (o || over == LandBase + i) Box(g, a - 2.5f, 450.5f, w + 5, 55, 9, o ? L.Accent : L.Near); Cover(g, Tile(kind(i)), a, 453, w, 50, 7); Words(g, name(i), a - 6, 508, w + 12, 19, 13, o ? L.Text : L.Dim, o ? 1 : 0, StringAlignment.Center); Hit(a - 4, 449, w + 8, 80, LandBase + i); }
            }
            else if (Design == 'b')
            { // a list of the kinds with a few words to each, the land beside it
                Sea(g, Q(x, 0, wide, Low), 0, 0, false); using (var b = new SolidBrush(Color.FromArgb(150, L.Side))) g.FillRectangle(b, Q(x, 0, wide, Low)); Words(g, "What do you want to begin with?", 345, 20, 560, 36, 23, L.Text, 1); Box(g, 345, 66, 809, 458, 14, L.Row);
                for (int i = 0; i < many; ++i) { float y = 76 + i * 48.6f; bool o = i == on; if (o || over == LandBase + i) Box(g, 355, y, 288, 46.6f, 9, o ? L.Field : Color.FromArgb(110, L.Field)); if (o) Box(g, 355, y + 9, 4, 28, 2, L.Accent); Cover(g, Tile(kind(i)), 368, y + 5, 60, 36.6f, 6); Words(g, i == 0 ? "Open sea" : Wish.Names[kind(i) - 1], 440, y + 4, 200, 21, 15.5f, o ? L.Text : L.Dim, 1); Words(g, i == 0 ? "Nothing but water" : Wish.Lines[kind(i) - 1], 440, y + 24, 200, 17, 12.5f, o ? L.Dim : L.Faint, 0); Hit(355, y, 288, 46.6f, LandBase + i); }
                if (on == 0) Sea_(g, 656, 80, 484, 374); else if (area) InMap(g, 656, 80, 484, 374, 10); else { Land_(g, Want, 656, 80, 484, 374, 10, 1.10f, true); Number_(g, 658, 463, false); Words(g, string.Join(", ", Facts_).Replace("up to ", "").Replace("about ", ""), 658, 488, 290, 20, 13.5f, L.Dim, 0); RollButton(g, "Roll again", 1140 - 142, 469, 142, 38); }
            }
            else
            { // eight rolls at once: one picks the best
                Words(g, on == 0 ? "Open sea" : "Pick the one you like", l, 18, 560, 34, 23, L.Text, 1); float a = l; for (int i = 0; i < many; ++i) { bool o = i == on; float w = Wide(g, name(i), 14, 1) + 23; Box(g, a, 62, w, 31, 8, o ? L.Accent : over == LandBase + i ? L.Near : L.Field); Words(g, name(i), a, 62, w, 31, 14, o ? L.Ink : L.Text, 1, StringAlignment.Center); Hit(a, 62, w, 31, LandBase + i); a += w + 6; }
                if (on == 0) Sea(g, Q(x, 104, wide, 436), Size_.W / 1000f, Size_.H / 1000f, true); else if (area) InMap(g, x, 104, wide, 436, 0); else { var e = Eight(); int mine = Math.Max(0, e.FindIndex(q => q.Seed == Want.Seed)); for (int i = 0; i < 8; ++i) { float w = (right - l - 3 * 8) / 4, h = 186, b = l + i % 4 * (w + 8), c = 106 + i / 4 * (h + 8); bool o = i == mine; if (o || over == PickBase + i) Box(g, b - 3, c - 3, w + 6, h + 6, 12, o ? L.Accent : L.Near); Land_(g, e[i], b, c, w, h, 9, 1.08f, o); Hit(b, c, w, h, PickBase + i); } Number_(g, l, 500, false); Words(g, string.Join(", ", Facts_), l + 110, 494, 420, 36, 14.5f, L.Dim, 0); RollButton(g, "Eight more", right - 142, 495, 142, 34); }
            }
        }
        void Number_(Graphics g, float x, float y, bool onPicture) // "No. 4711", and a click on it lets one type another one
        {
            string t = "No. " + (Number == null ? Want.Seed.ToString() : ""); float w = Wide(g, t, 14.5f, 1); numberAt = new RectangleF(x + Wide(g, "No. ", 14.5f, 1) + 3, y, 96, 24); if (Number != null) { Box(g, numberAt.X - 5, y - 1, 104, 26, 6, L.Field); Words(g, Number.Text, numberAt.X, y, 96, 24, 15, L.Text, 1); } else if (over == BtnNumber) Box(g, x - 6, y - 1, w + 12, 26, 6, Color.FromArgb(onPicture ? 205 : 255, L.Field)); if (onPicture) Shade(g, t, x, y, w + 6, 24, 14.5f, L.Text, 1); else Words(g, t, x, y, w + 6, 24, 14.5f, L.Text, 1); if (Number == null) Hit(x - 6, y - 1, w + 12, 26, BtnNumber);
        }
        void InMap(Graphics g, float x, float y, float w, float h, float corner) // somebody changes the size of the map: the land small in the middle of it
        {
            float km = Math.Max(Size_.W / 1000f / (w * .74f), Size_.H / 1000f / (h * .74f)); Shot s = See(Want, w, h, km * 1000 * Math.Min(w, h) / Wish.Across[Want.Size]); if (s == null) s = shown; if (s != null) using (var b = new Bitmap(s.B)) { using (Graphics q = Graphics.FromImage(b)) { q.SmoothingMode = SmoothingMode.AntiAlias; Overview.Frame(q, new RectangleF(0, 0, b.Width, b.Height), Size_.W / 1000f, Size_.H / 1000f, S, F(14, 1), true); } if (corner <= 0) g.DrawImage(b, Q(x, y, w, h)); else Cover(g, b, x, y, w, h, corner); }
        }
        void Sea_(Graphics g, float x, float y, float w, float h) { using (Bitmap b = OpenSea((int)(w * S), (int)(h * S))) { using (Graphics q = Graphics.FromImage(b)) { q.SmoothingMode = SmoothingMode.AntiAlias; Overview.Frame(q, new RectangleF(0, 0, b.Width, b.Height), Size_.W / 1000f, Size_.H / 1000f, S, F(14, 1), true); } Cover(g, b, x, y, w, h, 10); } }
        static readonly string[] SlideName = { "Hills", "Coast", "Forest" }; static readonly string[][] SlideWord = { new[] { "very low", "low", "usual", "high", "very high" }, new[] { "round", "smooth", "usual", "ragged", "wild" }, new[] { "none", "a little", "usual", "a lot", "all over" } };
        void Slide(Graphics g, int k, int v, float x, float y, float w) // a slim slider: its name, what it stands at, the line with its knob
        {
            bool near = over >= SlideBase + 16 * k && over < SlideBase + 16 * k + Stops; Words(g, SlideName[k], x, y, w, 18, 13, L.Dim, 0); Words(g, SlideWord[k][Math.Min(4, (v + 12) / 25)], x, y, w, 18, 13, L.Text, 0, StringAlignment.Far); float t = y + 26, p = (w - 13) * v / 100f; Box(g, x, t, w, 4, 2, L.Field); if (p > 2) Box(g, x, t, p + 6, 4, 2, L.Accent); Box(g, x + p, t - 4.5f, 13, 13, 6.5f, near ? L.AccentNear : L.Text); for (int i = 0; i < Stops; ++i) Hit(x + w * i / Stops, y + 15, w / Stops, 26, SlideBase + 16 * k + i);
        }
        bool Wishes(Graphics g, float l, float right) // the row under the name: how large the land is and three wishes. false: the open sea, or somebody wants to change the map's own size: the row as it always was
        {
            string t = area && Want != null ? "Back to the land" : "Map: " + MapSize.Both(Size_.W, Size_.H); if (Want != null) { Box(g, right - 240, 680, 240, 30, 7, over == BtnArea ? L.Field : L.Row); Words(g, t, right - 240, 680, 240, 30, 13.5f, over == BtnArea ? L.Text : L.Dim, 0, StringAlignment.Center); Hit(right - 240, 680, 240, 30, BtnArea); } if (Want == null || area) return false;
            const float first = 58, wide = 36; Words(g, "Size, " + Units.Name, l, 632, 58, 36, 13.5f, L.Dim, 0); Box(g, l + first, 633, wide * Wish.Across.Length, 34, 8, L.Field); for (int i = 0; i < Wish.Across.Length; ++i) { bool on = Want.Size == i, can = RoomFor(i) != null; float x = l + first + i * wide; if (on) Box(g, x, 633, wide, 34, 8, L.Accent); else if (over == LandSize + i) Box(g, x, 633, wide, 34, 8, L.Near); Words(g, Units.Of(Wish.Across[i], "0.#"), x, 633, wide, 34, 14, on ? L.Ink : can ? L.Text : L.Faint, 1, StringAlignment.Center); Hit(x, 633, wide, 34, LandSize + i); }
            float a = l + first + wide * Wish.Across.Length + 18, w = (l + 540 - a - 2 * 16) / 3f; Slide(g, 0, Want.High, a, 629, w); Slide(g, 1, Want.Ragged, a + w + 16, 629, w); Slide(g, 2, Want.Wood, a + 2 * (w + 16), 629, w); return true;
        }
    }
}
