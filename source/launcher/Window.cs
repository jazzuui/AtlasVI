// Window.cs: the launcher's window. On the left the maps, on the right the picture of the chosen one; under it one button to open it. Every button is a zone with a number
using System; using System.Collections.Generic; using System.Diagnostics; using System.Drawing; using System.Drawing.Drawing2D; using System.IO; using System.Linq; using System.Runtime.InteropServices; using System.Windows.Forms;
namespace AtlasVI
{
    public sealed class MainWindow : Form
    {
        internal sealed class Dress // one set of colours: the same roles everywhere, as in the editor. Flat, no shine; the maps' pictures bring the colour
        {
            public string Name, Sky, Ico; public Color Side, Main, Row, Field, Near, Accent, AccentNear, Text, Dim, Faint, Red, Ink; static Color C(int r, int g, int b) { return Color.FromArgb(255, r, g, b); }
            public static readonly Dress[] All = {
                new Dress { Name = "Lagoon", Ico = "atlas.ico", Side = C(11, 22, 28), Main = C(16, 31, 38), Row = C(23, 41, 49), Field = C(38, 59, 69), Near = C(51, 77, 87), Accent = C(33, 189, 179), AccentNear = C(74, 214, 204), Text = C(250, 240, 217), Dim = C(158, 179, 181), Faint = C(107, 128, 133), Red = C(255, 138, 114), Ink = C(5, 26, 28) },
                new Dress { Name = "Sunset", Ico = "atlas_sunset.ico", Sky = "sky.jpg", Side = C(28, 14, 40), Main = C(38, 20, 52), Row = C(52, 29, 69), Field = C(72, 42, 92), Near = C(92, 56, 114), Accent = C(255, 146, 92), AccentNear = C(255, 174, 126), Text = C(255, 246, 236), Dim = C(204, 182, 214), Faint = C(146, 122, 160), Red = C(255, 142, 142), Ink = C(48, 16, 20) },
                new Dress { Name = "Neon night", Ico = "atlas_neon.ico", Sky = "neon.jpg", Side = C(7, 13, 33), Main = C(11, 21, 47), Row = C(17, 32, 66), Field = C(27, 48, 90), Near = C(38, 64, 114), Accent = C(255, 108, 184), AccentNear = C(255, 146, 204), Text = C(242, 250, 255), Dim = C(162, 188, 218), Faint = C(108, 132, 166), Red = C(255, 146, 134), Ink = C(48, 6, 34) } };
            public Image Logo() { byte[] b = Coat.Read(Ico); int[] p = Coat.Parts(b).Last(); using (var s = new MemoryStream(b, p[0], p[1])) using (Image i = Image.FromStream(s)) return new Bitmap(i); } public Icon Window() { using (var s = new MemoryStream(Coat.Read(Ico))) return new Icon(s); } // with all its sizes: sharp in the taskbar
            public static byte[][] Icons() { return All.Select(x => Coat.Read(x.Ico)).ToArray(); }
        }
        Dress L = Dress.All[0];
        public const int BtnLibrary = 7, BtnOpen = 1, BtnAdd = 2, BtnOff = 3, BtnShow = 4, BtnClose = 5, BtnSmall = 6, TabMaps = 10, TabPaths = 11, TabKeys = 12, PathBase = 20, BtnNote = 30, BtnLook = 31, BtnCanvas = 32, BtnHalt = 33, BtnNew = 34, BtnMake = 35, BtnCancel = 36, BtnOther = 37, BtnSize = 38, BtnYes = 40, BtnNo = 41, BtnPicture = 42, BtnDrawn = 43, BtnWider = 44, BtnNarrower = 45, BtnTaller = 46, BtnLower = 47, BtnKeysBack = 48, BtnUnits = 49, BtnMost = 39, FolderBase = 50, KeyBase = 60, BtnAway = 90, BtnDelete = 91, SortName = 92, SortDate = 93, SortBuilt = 94, WorldBase = 95, CardBase = 100; int Missing { get { return (NoCanvas ? 1 : 0) + (LibraryIs < 2 ? 1 : 0); } } int Rows { get { return 7 - Missing; } } const int Left_ = 320, Low = 540; public const int W = 1180, H = 740;
        struct Zone { public RectangleF R; public int Id; }
        readonly string home; public Paths P; public List<Map> Maps = new List<Map>(); public int Chosen = -1, Top_, Tab = TabMaps; readonly List<Zone> zones = new List<Zone>(); int over = -1; string say = ""; bool bad, busy, running; readonly float S; readonly Dictionary<string, Font> fonts = new Dictionary<string, Font>();
        Image sky, logo; Image picture; Bitmap sea; string seaOf = ""; string pictureOf = "", work = ""; Start start; public Job Making; public TextBox Naming; public MapSize Size_, Usual; public Ground Under; public World_ Kind = World_.All[0]; readonly Dictionary<string, Image> views = new Dictionary<string, Image>(); public Binds Keys_; public int Catch = -1; int catchWith, catchAlone; bool own; readonly HashSet<string> drawing = new HashSet<string>(); readonly Random dice = new Random(); public bool NoCanvas; public int LibraryIs = 2; readonly Timer clock = new Timer { Interval = 300 };
        public Func<string, string, string> PickFolder; public Func<string, string> PickGame; public Func<string> PickPicture; public Action<Map> Launch; sealed class Question { public string Title, Text, Yes, No; public Action Go; public bool Red; } Question ask; sealed class Popup { public float X, Y; public string Folder; } Popup menu; public bool Open_ { get { return menu != null; } } /* the small menu of the right mouse button */ bool leaving; public bool Asking { get { return ask != null; } } // asked inside the window
        public double Loading = -1, Needs = 240; DateTime began; string loads = ""; readonly Dictionary<string, Bitmap> small = new Dictionary<string, Bitmap>();
        void Ask(string title, string text, string yes, string no, Action go) { ask = new Question { Title = title, Text = text, Yes = yes, No = no, Go = go }; Invalidate(); }
        Image View(string n) { Image i; if (!views.TryGetValue(n, out i)) using (Image r = Res("world_" + n + ".jpg")) views[n] = i = new Bitmap(r); return i; } // our own drawings of the worlds one can begin with
        static Image Res(string n) { using (Stream s = typeof(MainWindow).Assembly.GetManifestResourceStream(n)) return new Bitmap(s); }
        public MainWindow(string home, string note)
        {
            this.home = home; using (Graphics g = Graphics.FromHwnd(IntPtr.Zero)) S = Math.Max(g.DpiX / 96f, Math.Min(2f, Screen.PrimaryScreen.WorkingArea.Height * .6f / H)); AutoScaleMode = AutoScaleMode.None; Text = "AtlasVI"; FormBorderStyle = FormBorderStyle.None; StartPosition = FormStartPosition.CenterScreen; ClientSize = new Size((int)(W * S), (int)(H * S)); DoubleBuffered = true; BackColor = L.Side; AllowDrop = true; KeyPreview = true;
            using (var p = Round(new RectangleF(0, 0, ClientSize.Width, ClientSize.Height), 12 * S)) Region = new Region(p);
            PickFolder = (title, at) => FolderDialog.Ask(Handle, title, at); PickGame = AskGame; PickPicture = AskPicture; Keys_ = new Binds(home); Launch = Go; P = Paths.Read(note, home); Wear(P.Look); Refresh_(P.Last); if (P.Last.Length == 0) Tell(Maps.Count > 0 ? "Welcome! Pick your first map." : NoCanvas ? "First press Make my Empty Canvas. That is the open sea every map starts with." : "Press New map to make your first one.", false); clock.Tick += (s, e) => Look();
            DragEnter += (s, e) => e.Effect = e.Data.GetDataPresent(DataFormats.FileDrop) ? DragDropEffects.Copy : DragDropEffects.None; DragDrop += (s, e) => { var f = e.Data.GetData(DataFormats.FileDrop) as string[]; if (f != null && f.Length > 0) Dropped(f[0]); };
            FormClosing += (s, e) => { if (Making == null) return; if (e.CloseReason == CloseReason.UserClosing && !leaving) { e.Cancel = true; Ask("Stop and close?", "AtlasVI is still making something for you. What is half done is thrown away.", "Stop and close", "Keep going", () => { leaving = true; Close(); }); return; } Making.Stop(); Making.Wait(15000); }; Activated += (s, e) => { if (!busy) Refresh_(Chosen >= 0 && Chosen < Maps.Count ? Maps[Chosen].Folder : P.Last); };
        }
        protected override CreateParams CreateParams { get { var c = base.CreateParams; c.Style |= 0x20000 | 0x80000; c.ClassStyle |= 0x20000; return c; } } // may be made small from the taskbar, and has a shadow
        void Wear(string name) { L = Dress.All.FirstOrDefault(x => string.Equals(x.Name, name, StringComparison.OrdinalIgnoreCase)) ?? Dress.All[0]; if (sky != null) sky.Dispose(); sky = L.Sky == null ? null : Res(L.Sky); if (logo != null) logo.Dispose(); logo = L.Logo(); Icon was = icon; Icon = icon = L.Window(); if (was != null) was.Dispose(); BackColor = L.Side; small.Clear(); seaOf = ""; Invalidate(); if (Dyes != null) Dyes(LookNow); }
        Icon icon; public Action<int> Dyes; public int LookNow { get { return Array.IndexOf(Dress.All, L); } }
        public void Follow(string exe) { string spare = Path.Combine(home, "door"); if (!Directory.Exists(spare)) return; Coat.Tidy(spare, true); byte[][] all = Dress.Icons(); Dyes = i => Coat.Later(exe, spare, all, i); Dyes(LookNow); } // from now on the icon of the program's own file goes with the look
        void Tell(string t, bool b) { say = t; bad = b; Invalidate(); }
        public string Said { get { return say; } } public bool Busy { get { return busy; } }
        void Same_() { string n = Units.Look(home); Dress d = Dress.All.FirstOrDefault(x => string.Equals(x.Name, n, StringComparison.OrdinalIgnoreCase)); if (d != null && d != L) { P.Look = d.Name; Wear(d.Name); } } // the look may have been chosen in the game
        public void Refresh_(string choose) { Units.Read(home); Same_(); NoCanvas = !Canvas.There(home); LibraryIs = Library.State(home); Maps = P.List(); Chosen = Maps.FindIndex(m => string.Equals(m.Folder, choose, StringComparison.OrdinalIgnoreCase)); if (Chosen < 0) Chosen = Maps.FindIndex(m => m.Good); Top_ = Math.Max(0, Math.Min(Top_, Maps.Count - Rows)); Seen(); foreach (Map m in Maps) if (m.Good && m.Picture.Length == 0 && !Overview.Fresh(m) && (File.Exists(Path.Combine(m.Edits, "plan.json")) || File.Exists(Overview.Place(m)))) DrawLand(m); Invalidate(); } // every picture follows the work: also after the game was closed
        void Seen() { if (Chosen >= 0) { if (Chosen < Top_) Top_ = Chosen; if (Chosen >= Top_ + Rows) Top_ = Chosen - Rows + 1; } Map m = Chosen >= 0 ? Maps[Chosen] : null; work = m != null && m.Good ? m.Work() : ""; string f = m == null ? "" : m.Folder + Stamp(m); if (f == pictureOf) return; pictureOf = f; if (picture != null) picture.Dispose(); picture = null; own = false; if (m == null) return; own = m.Picture.Length > 0; picture = Picture_(own ? m.Picture : m.Good && Overview.Fresh(m) ? Overview.Place(m) : ""); if (picture == null && m.Good && !own) DrawLand(m); }
        static string Stamp(Map m) { try { return "|" + (m.Picture.Length > 0 ? File.GetLastWriteTimeUtc(m.Picture).Ticks : 0) + "|" + File.GetLastWriteTimeUtc(Path.Combine(m.Edits, "plan.json")).Ticks + "|" + File.GetLastWriteTimeUtc(m.Ini).Ticks; } catch (Exception) { return ""; } }
        static Image Picture_(string p) { try { if (p.Length > 0) using (var m = new MemoryStream(File.ReadAllBytes(p))) using (var i = Image.FromStream(m)) return new Bitmap(i); } catch (Exception) { } return null; }
        void DrawLand(Map m) // the map's land becomes its picture, beside the window's own work; the sea shows until then
        {
            string key = m.Folder + Stamp(m); if (!drawing.Add(key)) return; Bitmap open = OpenSea(Overview.Wide, Overview.High); Func<Bitmap> make = () => { try { return Overview.Draw(m, open); } catch (Exception) { return null; } };
            Action<Bitmap> done = b => { if (b == null) { open.Dispose(); return; } Overview.Keep(m, b); small.Remove(m.Folder); if (Chosen >= 0 && Maps[Chosen].Folder == m.Folder && picture == null) picture = b; else b.Dispose(); Invalidate(); };
            if (!IsHandleCreated) { done(make()); return; } System.Threading.ThreadPool.QueueUserWorkItem(q => { Bitmap b = make(); try { BeginInvoke((Action)(() => done(b))); } catch (InvalidOperationException) { } });
        }
        string AskPicture() { using (var d = new OpenFileDialog { Title = "Choose a picture for this map", Filter = "Pictures (*.png;*.jpg)|*.png;*.jpg;*.jpeg;*.bmp" }) return d.ShowDialog(this) == DialogResult.OK ? d.FileName : ""; }
        public void OwnPicture(string file) { if (Chosen < 0 || file.Length == 0) return; Map m = Maps[Chosen]; string why = Overview.Own(m, file); small.Remove(m.Folder); pictureOf = "?"; Seen(); Tell(why.Length > 0 ? why : "That looks great on " + m.Name + "!", why.Length > 0); }
        public void Dropped(string f) { string e = Path.GetExtension(f).ToLowerInvariant(); if (!busy && Tab == TabMaps && Naming == null && Chosen >= 0 && Maps[Chosen].Good && File.Exists(f) && (e == ".png" || e == ".jpg" || e == ".jpeg" || e == ".bmp")) OwnPicture(f); else AddMap(f); }
        void Keep() { try { P.Write(); } catch (Exception e) { Tell("paths.ini could not be written: " + e.Message, true); } }
        public void AddMap(string folder) { string why = P.Add(folder); if (why.Length > 0) { Tell(why, true); return; } Keep(); Tab = TabMaps; Refresh_(Map.Read(folder).Folder); Tell(Maps[Chosen].Name + " is in your list now.", false); }
        string AskGame(string at) { using (var d = new OpenFileDialog { Title = "Where is the game?", Filter = "The game (*.exe)|*.exe" }) { try { if (at.Length > 0) d.InitialDirectory = Path.GetDirectoryName(at); } catch { } return d.ShowDialog(this) == DialogResult.OK ? d.FileName : ""; } }
        void Choose(int i) { Chosen = i; Seen(); Tell(Maps[i].Good ? "" : Maps[i].Wrong, !Maps[i].Good); }
        public void Do(int id)
        {
            if (ask != null) { if (id == BtnYes) { Action go = ask.Go; ask = null; Invalidate(); go(); return; } if (id == BtnNo) { ask = null; Invalidate(); return; } if (id != BtnSmall) return; }
            if (id >= SortName && id <= SortBuilt) { string by = new[] { "name", "date", "built" }[id - SortName], was = P.Sort.Length == 0 ? "name" : P.Sort; P.Sort = was == by ? by + " back" : by; Keep(); Refresh_(Chosen >= 0 ? Maps[Chosen].Folder : P.Last); return; } if (menu != null) { menu = null; Invalidate(); if (id == BtnAway) return; } // the menu stays open while one sorts
            if (id == BtnClose) { Close(); return; } if (id == BtnSmall) { WindowState = FormWindowState.Minimized; return; } if (id >= TabMaps && id <= TabKeys) { EndNaming(); Catch = -1; Tab = id; if (!busy) Tell("", false); if (id == TabKeys) Keys_.Read(); if (!busy) Units.Read(home); Invalidate(); return; } if (id >= FolderBase && id < FolderBase + 5) { ShowPlace(id - FolderBase); return; } if (id == BtnShow) { if (Chosen >= 0 && Directory.Exists(Maps[Chosen].Folder)) Process.Start("explorer.exe", "\"" + Maps[Chosen].Folder + "\""); return; } if (id == BtnHalt) { if (Making != null) Making.Stop(); return; } if (busy) return;
            if (id >= WorldBase && id < WorldBase + World_.All.Length) { ChooseWorld(id - WorldBase); return; } if (id == BtnMake) { MakeMap(); return; } if (id == BtnOther) { Naming.Text = NewMap.Suggest(P, dice); Naming.SelectAll(); Naming.Focus(); Invalidate(); return; } if (id == BtnSize) { Size_ = Usual; Invalidate(); return; } if (id == BtnMost) { Size_ = MapSize.Biggest(Usual); Invalidate(); return; } if (id >= BtnWider && id <= BtnLower) { Size_ = MapSize.Next(Size_, Usual, id == BtnWider ? 1 : id == BtnNarrower ? -1 : 0, id == BtnTaller ? 1 : id == BtnLower ? -1 : 0); Invalidate(); return; } EndNaming(); if (id == BtnNew) { StartNaming(); return; } if (id == BtnCancel) { Tell("", false); return; }
            if (id >= CardBase && id < CardBase + Maps.Count) Choose(id - CardBase); else if (id == BtnOpen) OpenChosen();
            else if (id == BtnAdd) { string f = PickFolder("Choose the folder of a map", P.MapsFolder); if (f.Length > 0) AddMap(f); }
            else if (id == BtnOff) { if (Chosen < 0 || !P.Added(Maps[Chosen].Folder)) return; string n = Maps[Chosen].Name, d = Maps[Chosen].Folder; P.Maps.RemoveAll(x => string.Equals(x, d, StringComparison.OrdinalIgnoreCase)); Keep(); Refresh_(P.Last); Tell(n + " is off the list. Its folder stays where it is.", false); }
            else if (id == BtnDelete) { if (Chosen < 0) return; Map m = Maps[Chosen]; string why = Trash.Before(home, m); if (why.Length > 0) { Tell(why, true); return; } Tell("", false); Ask("Delete " + m.Name + "?", "The whole map goes to the Recycle Bin, with its land, roads and everything you placed on it. You can get it back from there until you empty the bin.", "Delete it", "Keep it", () => Delete(m, false)); ask.Red = true; }
            else if (id == BtnCanvas) MakeCanvas(null);
            else if (id == BtnLibrary) { string why = Library.Before(P); if (why.Length > 0) { if (why.StartsWith("paths|")) { Tab = TabPaths; why = why.Substring(6); } Tell(why, true); return; } Tell("", false); Ask(LibraryIs == 1 ? "Update the Library" : "Fill the Library", Library.About(home), LibraryIs == 1 ? "Update it" : "Fill it", "Not now", () => FillLibrary(null)); }
            else if (id == BtnPicture) OwnPicture(PickPicture()); else if (id == BtnDrawn) { if (Chosen >= 0 && own) { try { Overview.Aside(Maps[Chosen]); small.Remove(Maps[Chosen].Folder); pictureOf = "?"; Seen(); Tell("Your picture is kept in the map's folder as \"picture before.jpg\".", false); } catch (Exception e) { Tell("It did not work: " + e.Message, true); } } }
            else if (id >= KeyBase && id < KeyBase + Keys_.All.Count) { Catch = Catch == id - KeyBase ? -1 : id - KeyBase; catchWith = catchAlone = 0; Tell(Catch >= 0 ? "Press the new keybind for \"" + Keys_.All[Catch].Name + "\". Backspace clears it, Esc leaves it as it is." : "", false); } else if (id == BtnKeysBack) { Catch = -1; foreach (Bind b in Keys_.All) b.Now = b.Is; string why = Keys_.Write(); Tell(why.Length > 0 ? why : "All keybinds are back to the usual ones.", why.Length > 0); }
            else if (id == PathBase + 4) { string f = PickFolder("Choose the folder of OpenRage, the one with openrage-cli.exe in it", P.Rage); if (f.Length > 0) { P.Rage = f; Keep(); bool ok = File.Exists(Path.Combine(f, "openrage-cli.exe")); Tell(ok ? "Saved in paths.ini." : "Saved, but there is no openrage-cli.exe in that folder.", !ok); } }
            else if (id == PathBase) { string f = PickGame(P.Game); if (f.Length > 0) { P.Game = f; Keep(); Tell("The game's path is saved.", false); } }
            else if (id > PathBase && id < PathBase + 4) { string[] t = { "", "Choose the folder of the port you play with", "Choose the folder with the port's saves", "Choose the folder where your maps are" }; int k = id - PathBase; string f = PickFolder(t[k], k == 1 ? P.Port : k == 2 ? P.Saves : P.MapsFolder); if (f.Length > 0) { if (k == 1) { P.Port = f; P.Saves = Paths.FindSaves(f, P.Saves); } else if (k == 2) P.Saves = f; else P.MapsFolder = f; Keep(); Refresh_(P.Last); Tell(k == 3 && Maps.Count == 0 ? "Saved. There is no map in that folder yet." : "Saved in paths.ini.", false); } }
            else if (id == BtnUnits) { string t = Units.Write(home, !Units.Miles); Tell(t.Length > 0 ? t : "Distances are shown in " + (Units.Miles ? "miles" : "kilometers") + " now, in the editor too.", t.Length > 0); Invalidate(); }
            else if (id == BtnLook) { P.Look = Dress.All[(Array.IndexOf(Dress.All, L) + 1) % Dress.All.Length].Name; Wear(P.Look); Keep(); string t = Units.Wear(home, P.Look); Tell(t.Length > 0 ? t : "Your colors are " + P.Look + " now, in the editor too.", t.Length > 0); }
            else if (id == BtnNote) { if (P.New) Keep(); try { Process.Start("notepad.exe", "\"" + P.File_ + "\""); } catch (Exception e) { Tell(e.Message, true); } }
            Invalidate();
        }
        void ShowPlace(int i) // the folder behind a path, with the game's file marked in it
        {
            string p = new[] { P.Game, P.Port, P.Saves, P.MapsFolder, P.Rage }[i]; try { if (i == 0 && File.Exists(p)) ShowFolder("/select,\"" + p + "\""); else if (Directory.Exists(p)) ShowFolder("\"" + p + "\""); else Tell("That folder is not there.", true); } catch (Exception e) { Tell(e.Message, true); }
        }
        public Action<string> ShowFolder = a => Process.Start("explorer.exe", a);
        public void OpenChosen() { if (busy) return; if (Chosen < 0) { Tell("Add a map first.", true); return; } Map m = Map.Read(Maps[Chosen].Folder); if (!m.Good) { Tell(m.Wrong, true); return; } if (!File.Exists(P.Game)) { Tab = TabPaths; Tell("Please choose where the game is.", true); return; } Launch(m); }
        void Go(Map m)
        {
            try { double free = Pc.FreeGigabytes(); if (free < 11) { Ask("Your PC is rather full", "Only " + free.ToString("0.0", System.Globalization.CultureInfo.InvariantCulture) + " GB of memory are free. The map runs smoother when the browser and other programs are closed.", "Open it anyway", "Not yet", () => Begin(m, false, null)); return; } } catch (Exception) { } Begin(m, false, null);
        }
        public void Begin(Map m, bool test, string script) { try { P.Last = m.Folder; Keep(); if (L != Dress.All[0] && Units.Look(home).Length == 0) Units.Wear(home, L.Name); /* chosen before the editor had colours of its own */ loads = m.Name; Needs = Times(m.Folder, -1); Loading = -1; start = new Start { Note = P.File_, Script = script }; start.Go(home, m.Folder, test); busy = true; running = false; Tell("Getting ready...", false); clock.Start(); } catch (Exception e) { busy = false; Tell(e.Message, true); } }
        public void MakeCanvas(string python) { if (busy) return; string why = Canvas.Before(home, P); if (why.Length > 0) { if (why.StartsWith("paths|")) { Tab = TabPaths; why = why.Substring(6); } Tell(why, true); return; } Keep(); Making = new Canvas(home, P.File_) { Python = python }; busy = true; Tell("Making your Empty Canvas...", false); Making.Go(); clock.Start(); }
        public void FillLibrary(string python) { if (busy) return; Keep(); Making = new Library(home, P.File_) { Python = python }; busy = true; Tell("Filling the Library...", false); Making.Go(); clock.Start(); }
        double Times(string folder, double now) // how long a map took to load the last time: kept in door\\loading.txt, for the bar
        {
            try { string f = Path.Combine(home, @"door\loading.txt"); var l = File.Exists(f) ? File.ReadAllLines(f).ToList() : new List<string>(); if (now < 0) { string w = l.FirstOrDefault(q => q.EndsWith("|" + folder)); double v; return w != null && double.TryParse(w.Split('|')[0], System.Globalization.NumberStyles.Float, System.Globalization.CultureInfo.InvariantCulture, out v) && v > 20 && v < 1200 ? v : 240; } l.RemoveAll(q => q.EndsWith("|" + folder)); l.Add(now.ToString("0", System.Globalization.CultureInfo.InvariantCulture) + "|" + folder); File.WriteAllLines(f, l); } catch (Exception) { } return 240;
        }
        static string Rest(double s) { int m = (int)Math.Round(s / 60); return s < 25 ? "Almost there" : s < 50 ? "Less than a minute" : m <= 1 ? "About a minute" : "About " + m + " minutes"; }
        void Load_() { if (Loading < 0 || Loading >= 1) return; double t = (DateTime.Now - began).TotalSeconds; Loading = Math.Min(.97, t / Needs); if (hold.Length > 0) { Tell(hold, false); return; } Tell("Loading " + loads + ".  " + (t > Needs + 60 ? "It takes a little longer this time" : Rest(Needs - t)), false); }
        string hold = "";
        void StartNaming()
        {
            if (!Canvas.There(home)) { Tell("You need an Empty Canvas first.", true); return; } Kind = World_.All[0]; if (!Ready()) return; Tab = TabMaps; Naming = new TextBox { BorderStyle = BorderStyle.None, MaxLength = 40, BackColor = L.Field, ForeColor = L.Text, Font = new Font("Segoe UI Semibold", 20 * S, GraphicsUnit.Pixel), Text = NewMap.Suggest(P, dice), Left = (int)(366 * S), Top = (int)(585 * S), Width = (int)(360 * S) }; Naming.TextChanged += (s, e) => Invalidate(); Controls.Add(Naming); Naming.SelectAll(); Naming.Focus(); Tell("Pick a name, or take this one.", false);
        }
        void EndNaming() { if (Naming == null) return; TextBox t = Naming; Naming = null; Controls.Remove(t); t.Dispose(); Focus(); Invalidate(); }
        bool Ready() // the size and the ground of the chosen world; false = it says why not
        {
            string why = Kind.Lacks(home); if (why.Length > 0) { Tell(why, true); return false; }
            try { Under = Kind.Land ? null : Kind.Id == "clean" ? Ground.From(World_.CleanIni(home)) : Ground.Read(home); Size_ = Usual = Kind.Land ? MapSize.All() : Under != null ? Under.Size : MapSize.For(Canvas.Place(home))[0]; return true; } catch (Exception e) { Tell("A new map is not possible: " + e.Message, true); return false; }
        }
        public bool Can { get { return Naming != null && Kind.Lacks(home).Length == 0 && Clean_.Length > 0; } }
        void ChooseWorld(int i) // a size one has chosen already goes along, if the other world has the same room
        {
            if (!World_.Pick || Naming == null || i < 0 || i >= World_.All.Length || World_.All[i] == Kind) return; MapSize had = Size_, usual = Usual; Kind = World_.All[i]; if (Ready()) { if (!Kind.Land && had != null && had != usual && usual.W == Usual.W && usual.H == Usual.H && usual.X == Usual.X && usual.Y == Usual.Y) Size_ = had; Tell("Pick a name, or take this one.", false); } Naming.Focus(); Invalidate();
        }
        void MakeMap() { if (Naming == null) return; string why = NewMap.Before(home, P, Naming.Text, Kind); if (why.Length > 0) { Tell(why, true); return; } var j = new NewMap(home, P.MapsFolder, Naming.Text, Size_, Under, Kind); EndNaming(); Making = j; busy = true; Tell("Making your map...", false); j.Go(); clock.Start(); }
        void Delete(Map m, bool forever) { Making = new Trash(m, forever); busy = true; Tell("", false); Making.Go(); clock.Start(); Invalidate(); }
        void LookCanvas() { if (Making.End == null) { Tell(Making.Text, false); return; } bool ok = Making.Good; string t = Making.End; var fresh = Making as NewMap; var gone = Making as Trash; Making = null; if (gone != null && ok) { string f = gone.Of.Folder; P.Maps.RemoveAll(x => string.Equals(x, f, StringComparison.OrdinalIgnoreCase)); if (string.Equals(P.Last, f, StringComparison.OrdinalIgnoreCase)) P.Last = ""; Keep(); small.Remove(f); Chosen = -1; } busy = false; clock.Stop(); Refresh_(fresh != null && ok ? fresh.Folder : P.Last); Tell(t, !ok && !t.StartsWith("Stopped")); if (gone != null && t == Bin.TooBig) { Map m = gone.Of; Ask("Delete " + m.Name + " for good?", "It is too big for the Recycle Bin. AtlasVI can delete it for good instead. Then nobody can get it back, not even you!", "Delete for good", "Keep it", () => { string why = Trash.Before(home, m); if (why.Length > 0) Tell(why, true); else Delete(m, true); }); ask.Red = true; } }
        public void Look() // what the start has to tell
        {
            if (Making != null) { LookCanvas(); return; } if (start == null) return; bool over_ = start.Over; bool end = false; foreach (var n in start.News()) { if (n.Key == "busy") Tell(n.Value, false); else if (n.Key == "open") { running = true; loads = n.Value.Length > 1 ? n.Value : loads; began = DateTime.Now; Loading = 0; hold = ""; } else if (n.Key == "news") hold = n.Value.StartsWith("Loading") ? "" : n.Value; else if (n.Key == "here") { if (Loading >= 0) { Times(P.Last, (DateTime.Now - began).TotalSeconds); Loading = 1; } hold = ""; Tell("Have fun on " + loads + "!  " + Keys_.Of("key_open") + " opens the editor", false); } else if (n.Key == "stop") { end = true; Tell(n.Value, true); } else if (n.Key == "done") { end = true; Refresh_(P.Last); Tell("Welcome back! Everything you saved on " + n.Value + " is kept.", false); } }
            if (!over_ && !end) Load_(); if (over_ || end) { Loading = -1; hold = ""; if (!end) Tell("The start ended without a word. Please try again.", true); clock.Stop(); start.Tidy(); start = null; busy = running = false; Units.Read(home); Invalidate(); }
        }
        // ----- drawing: two kinds of letters (names of maps and titles, all the rest), one corner size, no frames inside frames
        Font F(float size, int kind) { string k = size + "/" + kind; Font f; if (!fonts.TryGetValue(k, out f)) { string n = kind == 2 ? "Bahnschrift SemiBold" : kind == 1 ? "Segoe UI Semibold" : "Segoe UI"; f = new Font(n, size * S, GraphicsUnit.Pixel); if (kind == 2 && f.Name != n) f = new Font("Segoe UI Semibold", size * S, GraphicsUnit.Pixel); fonts[k] = f; } return f; }
        static GraphicsPath Round(RectangleF r, float d) { var p = new GraphicsPath(); d *= 2; p.AddArc(r.X, r.Y, d, d, 180, 90); p.AddArc(r.Right - d, r.Y, d, d, 270, 90); p.AddArc(r.Right - d, r.Bottom - d, d, d, 0, 90); p.AddArc(r.X, r.Bottom - d, d, d, 90, 90); p.CloseFigure(); return p; }
        RectangleF Q(float x, float y, float w, float h) { return new RectangleF(x * S, y * S, w * S, h * S); }
        void Box(Graphics g, float x, float y, float w, float h, float d, Color c) { using (var b = new SolidBrush(c)) if (d <= 0) g.FillRectangle(b, Q(x, y, w, h)); else using (var p = Round(Q(x, y, w, h), d * S)) g.FillPath(b, p); }
        void Words(Graphics g, string t, float x, float y, float w, float h, float size, Color c, int kind, StringAlignment al = StringAlignment.Near, StringTrimming trim = StringTrimming.EllipsisCharacter) { using (var b = new SolidBrush(c)) using (var f = new StringFormat(StringFormat.GenericTypographic) { Alignment = al, LineAlignment = StringAlignment.Center, Trimming = trim }) { if (trim != StringTrimming.EllipsisWord) f.FormatFlags |= StringFormatFlags.NoWrap; g.DrawString(t, F(size, kind), b, Q(x, y, w, h), f); } }
        float Wide(Graphics g, string t, float size, int kind) { return g.MeasureString(t, F(size, kind), 9999, StringFormat.GenericTypographic).Width / S; }
        void Hit(float x, float y, float w, float h, int id) { zones.Add(new Zone { R = Q(x, y, w, h), Id = id }); }
        void Button(Graphics g, string t, int id, float x, float y, float w, float h, bool can) { Box(g, x, y, w, h, 8, !can ? L.Row : over == id ? L.Near : L.Field); Words(g, t, x + 6, y, w - 12, h, 15, can ? L.Text : L.Faint, 1, StringAlignment.Center); if (can) Hit(x, y, w, h, id); }
        void Main_(Graphics g, string t, int id, float x, float y, float w, float h, bool can) { Box(g, x, y, w, h, 10, !can ? L.Row : over == id ? L.AccentNear : L.Accent); Words(g, t, x + 10, y, w - 20, h, h < 44 ? 16 : 19, can ? L.Ink : L.Faint, 1, StringAlignment.Center); if (can) Hit(x, y, w, h, id); }
        protected override void OnPaint(PaintEventArgs e)
        {
            Graphics g = e.Graphics; g.Clear(L.Main); g.SmoothingMode = SmoothingMode.AntiAlias; g.InterpolationMode = InterpolationMode.HighQualityBicubic; g.PixelOffsetMode = PixelOffsetMode.HighQuality; g.TextRenderingHint = System.Drawing.Text.TextRenderingHint.AntiAliasGridFit; zones.Clear(); bool free = !busy; Hit(0, 0, W, 84, 0);
            if (Tab == TabMaps) DrawMap(g, free); else if (Tab == TabPaths) DrawPaths(g, free); else DrawKeys(g, free);
            DrawSide(g, free);
            for (int i = 0; i < 2; ++i) { int id = i == 0 ? BtnSmall : BtnClose; float x = W - 92 + i * 42; Box(g, x, 12, 36, 32, 8, over == id ? i == 1 ? Color.FromArgb(255, 198, 58, 52) : L.Near : Color.FromArgb(Tab == TabMaps ? 190 : 0, L.Side)); using (var n = new Pen(L.Text, 1.6f * S)) if (i == 0) g.DrawLine(n, (x + 12) * S, 28 * S, (x + 24) * S, 28 * S); else { g.DrawLine(n, (x + 12) * S, 22 * S, (x + 24) * S, 34 * S); g.DrawLine(n, (x + 24) * S, 22 * S, (x + 12) * S, 34 * S); } Hit(x, 12, 36, 32, id); }
            if (menu != null && ask == null) DrawMenu(g);
            if (ask == null && Making is Trash)
            { // a small window of its own while a map is being deleted
                using (var b = new SolidBrush(Color.FromArgb(190, L.Side))) g.FillRectangle(b, 0, 0, ClientSize.Width, ClientSize.Height); zones.Clear(); Hit(0, 0, W, 84, 0); Hit(W - 92, 12, 36, 32, BtnSmall);
                float part = Making.Part; Box(g, 350, 272, 480, 172, 12, L.Row); Words(g, "Deleting " + ((Trash)Making).Of.Name, 380, 292, 330, 36, 22, L.Text, 1); Words(g, (int)(part * 100) + " %", 700, 292, 100, 36, 22, L.Accent, 1, StringAlignment.Far);
                Box(g, 380, 346, 420, 14, 7, L.Field); if (part > .02f) Box(g, 380, 346, 420 * part, 14, 7, L.Accent); Words(g, Making.Text, 380, 376, 420, 28, 15.5f, L.Dim, 0); Words(g, "One moment, please.", 380, 402, 420, 24, 13.5f, L.Faint, 0);
            }
            if (ask != null)
            {
                using (var b = new SolidBrush(Color.FromArgb(190, L.Side))) g.FillRectangle(b, 0, 0, ClientSize.Width, ClientSize.Height); zones.Clear(); Hit(0, 0, W, 84, 0);
                float high = Math.Max(78, g.MeasureString(ask.Text, F(15.5f, 0), (int)(420 * S), StringFormat.GenericTypographic).Height / S + 8), y = 362 - (high + 146) / 2; Box(g, 350, y, 480, high + 146, 12, L.Row); Words(g, ask.Title, 380, y + 20, 420, 36, 22, L.Text, 1); Words(g, ask.Text, 380, y + 62, 420, high, 15.5f, L.Dim, 0, StringAlignment.Near, StringTrimming.EllipsisWord); y += high + 80; // the box is as high as its words
                Box(g, 380, y, 204, 42, 8, ask.Red ? Color.FromArgb(255, over == BtnYes ? 222 : 198, over == BtnYes ? 78 : 58, over == BtnYes ? 70 : 52) : over == BtnYes ? L.AccentNear : L.Accent); Words(g, ask.Yes, 386, y, 192, 42, 15.5f, ask.Red ? L.Text : L.Ink, 1, StringAlignment.Center); Hit(380, y, 204, 42, BtnYes); Button(g, ask.No, BtnNo, 596, y, 204, 42, true);
            }
        }
        // The menu of the right mouse button. On a map: open, show, delete; everywhere in the list: how it is sorted. A second click on the same line turns the order round
        void DrawMenu(Graphics g)
        {
            Map m = menu.Folder.Length == 0 ? null : Maps.FirstOrDefault(q => q.Folder == menu.Folder); bool off = m != null && P.Added(m.Folder); const float wide = 262, row = 34; float high = 12 + (m == null ? 0 : 28 + row * (off ? 4 : 3) + 13) + 28 + 3 * row, x = Math.Min(menu.X, W - wide - 8), y = Math.Min(menu.Y, H - high - 8); zones.Clear(); Hit(0, 0, W, H, BtnAway); Box(g, x - 1, y - 1, wide + 2, high + 2, 11, L.Near); Box(g, x, y, wide, high, 10, L.Row); y += 6;
            Action<string, int, bool, Color, string, Color> line = (t, id, can, c, side, c2) => { if (can && over == id) Box(g, x + 6, y, wide - 12, row, 7, L.Field); Words(g, t, x + 18, y, wide - 36, row, 15.5f, can ? c : L.Faint, 1); if (side.Length > 0) Words(g, side, x + 18, y, wide - 36, row, 14.5f, c2, 0, StringAlignment.Far); if (can) Hit(x + 6, y, wide - 12, row, id); y += row; };
            if (m != null) { Words(g, m.Name, x + 18, y, wide - 36, 28, 13.5f, L.Dim, 0); y += 28; line("Open", BtnOpen, !busy && m.Good, L.Text, "", L.Dim); line("Show folder", BtnShow, true, L.Text, "", L.Dim); if (off) line("Take off list", BtnOff, !busy, L.Text, "", L.Dim); line("Delete this map", BtnDelete, !busy, L.Red, "", L.Dim); using (var p = new Pen(L.Field, S)) g.DrawLine(p, (x + 12) * S, (y + 6) * S, (x + wide - 12) * S, (y + 6) * S); y += 13; }
            Words(g, "Sort the list by", x + 18, y, wide - 36, 28, 13.5f, L.Dim, 0); y += 28; string now = P.Sort.Length == 0 ? "name" : P.Sort; string[] by = { "name", "date", "built" }, t1 = { "Name", "Date", "Built" }, t2 = { "A to Z", "Oldest to newest", "Most to least" }, t3 = { "Z to A", "Newest to oldest", "Least to most" }; for (int i = 0; i < 3; ++i) { bool on = now.StartsWith(by[i]); line(t1[i], SortName + i, true, on ? L.Accent : L.Text, on && now.EndsWith(" back") ? t3[i] : t2[i], on ? L.Accent : L.Faint); }
        }
        public void RightClick(float px, float py) // the right mouse button, in dots of the window
        {
            if (ask != null) return; menu = null; float x = px / S, y = py / S; int i = x >= 14 && x < 306 && y >= 90 ? (int)((y - 90) / 70) : -1; i = i >= 0 && i < Rows && (y - 90) % 70 < 66 && Top_ + i < Maps.Count ? Top_ + i : -1; int o = At(px, py); if (x >= Left_ || y < 84 || (o > 0 && o < CardBase && o != BtnAway && i < 0)) { Invalidate(); return; }
            EndNaming(); if (i >= 0 && i != Chosen && !busy) Choose(i); menu = new Popup { X = x, Y = y, Folder = i >= 0 ? Maps[i].Folder : "" }; over = -1; Invalidate();
        }
        string Clean_ { get { return Naming == null ? "" : NewMap.Clean(Naming.Text); } }
        public string Empty_ { get { return NoCanvas ? "No maps here yet.\nFirst make your own Empty Canvas from your game, with the button below. Or add a map, or drop its folder into this window." : "No maps here yet.\nPress New map to make your first one. Or add a map, or drop its folder into this window."; } }
        void DrawSide(Graphics g, bool free)
        {
            Box(g, 0, 0, Left_, H, 0, L.Side); g.DrawImage(logo, Q(24, 22, 44, 44)); Words(g, "Atlas", 80, 24, 200, 40, 30, L.Text, 2); Words(g, "VI", 80 + Wide(g, "Atlas", 30, 2) + 1, 24, 60, 40, 30, L.Accent, 2);
            float y = 90; if (Maps.Count == 0) Words(g, Empty_, 28, y - 6, 264, 116, 15, L.Dim, 0, StringAlignment.Near, StringTrimming.EllipsisWord);
            for (int i = Top_; i < Maps.Count && i < Top_ + Rows; ++i, y += 70)
            {
                Map m = Maps[i]; int id = CardBase + i; bool on = i == Chosen; if (on || (over == id && free)) Box(g, 14, y, 292, 66, 10, on ? L.Field : L.Row); Bitmap pic = Small(m); g.DrawImage(pic, Q(24, y + 10, 78, 46));
                Words(g, m.Name, 116, y + 8, 182, 26, 17, m.Good ? L.Text : L.Dim, 1); Words(g, m.Good ? Built(m) : m.Wrong, 116, y + 34, 182, 20, 13.5f, m.Good ? L.Dim : L.Red, 0); Hit(14, y, 292, 66, id);
            }
            if (Maps.Count > Rows) Words(g, "Scroll for more: " + (Top_ + 1) + " to " + Math.Min(Maps.Count, Top_ + Rows) + " of " + Maps.Count, 28, Missing == 0 ? 586 : Missing == 1 ? 512 : 443, 264, 20, 13, L.Faint, 0);
            if (LibraryIs < 2) Button(g, LibraryIs == 1 ? "Update the Library" : "Fill the Library", BtnLibrary, 24, 576, 272, 40, free); float at = LibraryIs < 2 ? 528 : 576; // what is still to be made out of the person's own game
            if (NoCanvas) { if (Maps.Count == 0) Main_(g, "Make my Empty Canvas", BtnCanvas, 24, at, 272, 40, free); else Button(g, "Make my Empty Canvas", BtnCanvas, 24, at, 272, 40, free); Button(g, "Add a map", BtnAdd, 24, 624, 272, 40, free); } else { Button(g, "New map", BtnNew, 24, 624, 132, 40, free); Button(g, "Add a map", BtnAdd, 164, 624, 132, 40, free); }
            string[] tabs = { "Maps", "Settings", "Keybinds" }; for (int i = 0; i < 3; ++i) { bool on = Tab == TabMaps + i; float x = i == 0 ? 24 : i == 1 ? 104 : 200, wide = i == 0 ? 76 : i == 1 ? 92 : 96; if (on || over == TabMaps + i) Box(g, x, 676, wide, 40, 8, on ? L.Field : L.Row); Words(g, tabs[i], x, 676, wide, 40, 15.5f, on ? L.Text : L.Dim, 1, StringAlignment.Center); Hit(x, 676, wide, 40, TabMaps + i); }
        }
        // The picture of the map; a map without one is open sea with the box. net: with squares of 2 km, for a new map
        void Sea(Graphics g, RectangleF r, float kmw, float kmh, bool net)
        {
            string key = L.Name + r.Width + "/" + r.Height; if (seaOf != key) { if (sea != null) sea.Dispose(); sea = OpenSea((int)r.Width + 1, (int)r.Height + 1); seaOf = key; } g.DrawImageUnscaled(sea, (int)r.X, (int)r.Y); Overview.Frame(g, r, kmw, kmh, S, F(14, 1), net); // straight into the window, as over a drawn map
        }
        static float Rough(int x, int y) { unchecked { int n = x * 374761393 + y * 668265263; n = (n ^ (n >> 13)) * 1274126177; return ((n ^ (n >> 16)) & 0xFFFF) / 65535f; } }
        static float Soft(float x, float y) { int i = (int)Math.Floor(x), j = (int)Math.Floor(y); float a = x - i, b = y - j; a = a * a * (3 - 2 * a); b = b * b * (3 - 2 * b); return (Rough(i, j) * (1 - a) + Rough(i + 1, j) * a) * (1 - b) + (Rough(i, j + 1) * (1 - a) + Rough(i + 1, j + 1) * a) * b; }
        internal static Bitmap OpenSea(int wide, int high)
        {
            var b = new Bitmap(wide, high, System.Drawing.Imaging.PixelFormat.Format32bppRgb); const int sw = 430, sh = 270; using (var low = new Bitmap(sw, sh, System.Drawing.Imaging.PixelFormat.Format32bppRgb)) using (Graphics g = Graphics.FromImage(b))
            {
                Color deep = Color.FromArgb(16, 58, 112), near = Color.FromArgb(24, 128, 168); var px = new int[sw * sh]; for (int y = 0; y < sh; ++y) for (int x = 0; x < sw; ++x)
                {
                    float u = x * .8f + y * .6f, v = y * .8f - x * .6f, wx = Soft(x / 70f + 3, y / 70f) - .5f, wy = Soft(x / 70f, y / 70f + 9) - .5f, n = Soft(x / 120f + wx * 1.6f, y / 120f + wy * 1.6f) * .5f + Soft(u / 58f + wy * 2, v / 58f + wx * 2) * .27f + Soft(x / 27f + wx * 3, y / 27f - wy * 3) * .15f + Soft(u / 12f, v / 12f) * .08f; n = Math.Max(0, Math.Min(1, (n - .24f) * 1.75f)); n = n * n * (3 - 2 * n) * .85f;
                    px[y * sw + x] = (int)(deep.R + (near.R - deep.R) * n) << 16 | (int)(deep.G + (near.G - deep.G) * n) << 8 | (int)(deep.B + (near.B - deep.B) * n);
                }
                var lk = low.LockBits(new Rectangle(0, 0, sw, sh), System.Drawing.Imaging.ImageLockMode.WriteOnly, low.PixelFormat); Marshal.Copy(px, 0, lk.Scan0, px.Length); low.UnlockBits(lk);
                g.InterpolationMode = InterpolationMode.HighQualityBicubic; g.DrawImage(low, -4, -4, b.Width + 8, b.Height + 8); 
            }
            return b;
        }
        static float[] Shape(Map m) // width and height in km, from map.ini
        {
            var o = new float[2]; try { foreach (string l in File.ReadAllLines(m.Ini)) { string q = l.Replace(" ", ""); float v; if (q.StartsWith("width=") && float.TryParse(q.Substring(6), out v)) o[0] = v / 1000; else if (q.StartsWith("height=") && float.TryParse(q.Substring(7), out v)) o[1] = v / 1000; } } catch (Exception) { } return o;
        }
        string[] Tips { get { Func<string, string> k = Keys_.Of; return new[] { k("key_open") + " opens and closes the editor.", "Hold the right mouse button to look around, " + k("key_forward") + " " + k("key_left") + " " + k("key_back") + " " + k("key_right") + " to fly.", k("key_faster") + " makes you fly faster.", "Ctrl + Z takes a step back, Ctrl + Shift + Z brings it back.", "Roads snap to each other and make a junction by themselves.", "Ctrl + S saves. Your real save is never touched.", k("key_noclip") + " switches noclip on and off.", k("key_cars") + " hides the cars you called while you build.", "Every key can be changed under Keybinds." }; } }
        void Cover(Graphics g, Image im, float x, float y, float w, float h, float round) { GraphicsState st = g.Save(); var r = Q(x, y, w, h); using (var p = Round(r, round * S)) using (var b = new TextureBrush(im, WrapMode.Clamp)) { float k = Math.Max(r.Width / im.Width, r.Height / im.Height); b.TranslateTransform(r.X + (r.Width - im.Width * k) / 2, r.Y + (r.Height - im.Height * k) / 2); b.ScaleTransform(k, k); g.FillPath(b, p); } g.Restore(st); }
        void Dot(Graphics g, char kind, float x, float y) // a tick, a cross or a "good to know"
        {
            Box(g, x, y, 20, 20, 10, kind == '+' ? L.Accent : kind == '-' ? L.Red : Color.FromArgb(255, 255, 196, 96)); using (var n = new Pen(L.Ink, 2.2f * S) { StartCap = LineCap.Round, EndCap = LineCap.Round, LineJoin = LineJoin.Round }) { Func<float, float, PointF> p = (a, b) => new PointF((x + a) * S, (y + b) * S); if (kind == '+') g.DrawLines(n, new[] { p(5.6f, 10.4f), p(8.8f, 13.6f), p(14.6f, 6.8f) }); else if (kind == '-') { g.DrawLine(n, p(6.8f, 6.8f), p(13.2f, 13.2f)); g.DrawLine(n, p(13.2f, 6.8f), p(6.8f, 13.2f)); } else { g.DrawLine(n, p(10, 5.2f), p(10, 10.8f)); g.DrawLine(n, p(10, 14.6f), p(10, 14.7f)); } }
        }
        void DrawWorlds(Graphics g, RectangleF r) // "New map": the worlds one can begin with on the left, what has been done to the chosen one on the right
        {
            Sea(g, r, 0, 0, false); using (var b = new SolidBrush(Color.FromArgb(150, L.Side))) g.FillRectangle(b, r); Words(g, "Choose where to build", 345, 24, 560, 36, 24, L.Text, 1); Box(g, 345, 76, 809, 446, 14, L.Row);
            for (int i = 0; i < World_.All.Length; ++i)
            {
                World_ k = World_.All[i]; bool on = k == Kind, there = k.Lacks(home).Length == 0; float y = 90 + i * 88; if (on || over == WorldBase + i) Box(g, 359, y, 284, 78, 10, on ? L.Field : Color.FromArgb(110, L.Field)); if (on) Box(g, 359, y + 16, 4, 46, 2, L.Accent);
                Cover(g, View(k.Picture + "_small"), 375, y + 12, 84, 54, 7); if (!there) Box(g, 375, y + 12, 84, 54, 7, Color.FromArgb(150, L.Row)); Words(g, k.Name, 472, y + 14, 166, 26, 17, on ? L.Text : there ? L.Dim : L.Faint, 1); Words(g, there ? k.Line : "Not on this PC yet", 472, y + 41, 166, 20, 13.5f, on ? L.Dim : L.Faint, 0); Hit(359, y, 284, 78, WorldBase + i);
            }
            using (var n = new Pen(L.Field, S)) { g.DrawLine(n, 658 * S, 92 * S, 658 * S, 506 * S); g.DrawLine(n, 674 * S, 458 * S, 1140 * S, 458 * S); }
            Cover(g, View(Kind.Picture + "_wide"), 672, 90, 468, 120, 10); Words(g, Kind.Title, 674, 220, 466, 32, 21, L.Text, 1); Words(g, "What has been done to it", 674, 253, 466, 22, 14, L.Accent, 1);
            for (int i = 0; i < Kind.Facts.Length; ++i) { float y = 284 + i * 33; Dot(g, Kind.Facts[i][0], 674, y + 2); Words(g, Kind.Facts[i].Substring(1), 706, y, 434, 24, 15.5f, L.Text, 0); }
            bool any = Kind.Id == "sea"; string save = any ? "Any save" : "100 %"; float wide = Wide(g, save, 14.5f, 1) + 26; Box(g, 674, 474, wide, 28, 8, any ? L.Accent : Color.FromArgb(255, 255, 196, 96)); Words(g, save, 674, 474, wide, 28, 14.5f, L.Ink, 1, StringAlignment.Center); Words(g, Kind.Save, 674 + wide + 14, 474, 380, 28, 15, L.Text, 1);
        }
        void DrawMap(Graphics g, bool free)
        {
            float x = Left_, wide = W - Left_; var r = Q(x, 0, wide, Low); bool naming = Naming != null; Map m = Chosen >= 0 ? Maps[Chosen] : null;
            if (naming && World_.Pick) DrawWorlds(g, r); else if (naming) Sea(g, r, Size_.W / 1000f, Size_.H / 1000f, true);
            else if (picture != null || (sky != null && m == null)) { Image im = picture ?? sky; float k = Math.Max(r.Width / im.Width, r.Height / im.Height), w = im.Width * k, h = im.Height * k; GraphicsState st = g.Save(); g.SetClip(r); g.DrawImage(im, r.X + (r.Width - w) / 2, r.Y + (r.Height - h) * .2f, w, h); g.Restore(st); if (picture != null && m != null && m.Good) { float[] q = Shape(m); if (!own) Overview.Frame(g, r, q[0], q[1], S, F(14, 1), false); else if (q[0] > 0) { string t = Overview.Km(q[0]) + " x " + Overview.Km(q[1]) + " " + Units.Name; float tw = Wide(g, t, 14, 1) + 24; Box(g, W - 16 - tw, Low - 52, tw, 36, 8, Color.FromArgb(200, L.Side)); Words(g, t, W - 16 - tw, Low - 52, tw, 36, 14, L.Text, 1, StringAlignment.Center); } } }
            else if (m != null && m.Good && World_.Of(m).Land) { GraphicsState st = g.Save(); g.SetClip(r); Image im = View("leonida"); float k = Math.Max(r.Width / im.Width, r.Height / im.Height); g.DrawImage(im, r.X + (r.Width - im.Width * k) / 2, r.Y + (r.Height - im.Height * k) / 2, im.Width * k, im.Height * k); g.Restore(st); }
            else { float[] q = m != null ? Shape(m) : new float[2]; Sea(g, r, q[0], q[1], false); }
            if (!naming && m != null && m.Good && !busy) { float bx = x + 16; Glass(g, "Own picture", BtnPicture, bx, Low - 52, 118); bx += 126; if (own) { Glass(g, "Draw my land", BtnDrawn, bx, Low - 52, 126); bx += 134; } { const string t = "Fits best: 1720 x 1080 pixels"; float tw = Wide(g, t, 14, 0) + 24; Box(g, bx, Low - 52, tw, 36, 8, Color.FromArgb(150, L.Side)); Words(g, t, bx + 12, Low - 52, tw, 36, 14, L.Dim, 0); } }
            float l = x + 32, right = W - 32; bool bar = (Making != null && !(Making is Trash)) || (Loading >= 0 && Loading < 1);
            if (naming)
            {
                Words(g, "Name of your map", l, 554, 300, 20, 13.5f, L.Dim, 0); Box(g, l, 576, 386, 44, 8, L.Field); Words(g, Naming.Text, l + 16, 576, 354, 44, 20, L.Text, 1); Button(g, "Another name", BtnOther, l + 398, 576, 126, 44, true); if (Kind.Land) Words(g, "Size: the whole of Leonida", l, 632, 520, 38, 15, L.Dim, 0); else { float sx = l; for (int i = 0; i < 2; ++i) { Words(g, i == 0 ? "Width" : "Height", sx, 632, 50, 38, 13.5f, L.Dim, 0); sx += i == 0 ? 46 : 52; int v = i == 0 ? Size_.W : Size_.H; Button(g, "\u2212", i == 0 ? BtnNarrower : BtnLower, sx, 634, 34, 34, v > MapSize.Least); Words(g, MapSize.Km(v) + " " + Units.Name, sx + 34, 632, 70, 38, 15.5f, L.Text, 1, StringAlignment.Center); Button(g, "+", i == 0 ? BtnWider : BtnTaller, sx + 104, 634, 34, 34, v < (Size_.Room == null ? MapSize.Most : Size_.Room[i + 2])); sx += 152; } Button(g, "Default", BtnSize, l + 398, 632, 72, 38, Size_ != Usual); { MapSize most = MapSize.Biggest(Usual); Button(g, "Biggest", BtnMost, l + 476, 632, 72, 38, Size_.W != most.W || Size_.H != most.H); } }
                Main_(g, "Make it", BtnMake, right - 240, 576, 240, 44, Can); Button(g, "Cancel", BtnCancel, right - 240, 632, 240, 38, true);
            }
            else
            {
                Words(g, m == null ? Maps.Count == 0 ? "Welcome!" : "Pick a map" : m.Name, l, 554, 520, 52, 42, L.Text, 2); string facts = m == null ? "" : m.Good ? Loading >= 0 && Loading < 1 ? Tips[(int)(Math.Max(0, (DateTime.Now - began).TotalSeconds) / 9) % Tips.Length] : Big(work.Replace("   saved", ".  Saved")) : m.Wrong; Words(g, facts, l, 608, 540, 24, 15.5f, m == null || m.Good ? L.Dim : L.Red, 0); if (m != null && m.Good && !bar) Words(g, Made(m), l, 632, 540, 22, 15.5f, L.Dim, 0);
                Main_(g, running ? Loading >= 0 && Loading < 1 ? "Loading..." : "The game is open" : Making != null ? "One moment..." : busy ? "Getting ready..." : "Open", BtnOpen, right - 240, 562, 240, 56, free && m != null && m.Good);
                if (bar) { Box(g, l, 652, right - l, 6, 3, L.Field); float part = Making != null ? Making.Part : (float)Loading; if (part > .008f) Box(g, l, 652, (right - l) * part, 6, 3, L.Accent); }
                if (Making != null && !(Making is Trash)) Button(g, "Stop", BtnHalt, right - 110, 676, 110, 40, true); else if (m != null) { bool off = free && P.Added(m.Folder); Button(g, "Show folder", BtnShow, right - (off ? 236 : 112), 676, 112, 40, true); if (off) Button(g, "Take off list", BtnOff, right - 116, 676, 116, 40, true); }
            }
            if (Naming != null && !bad && !Kind.Land && Most_()) Words(g, "This is the biggest for now. Bigger maps come in a later version.", l, 676, 540, 40, 15, L.Dim, 0, StringAlignment.Near, StringTrimming.EllipsisWord); else Said_(g, l, 676, (Making != null ? 660 : 540));
        }
        public bool Most_() { MapSize most = MapSize.Biggest(Usual); return Size_ != null && (Size_.W >= most.W || Size_.H >= most.H); } // as wide or as high as a map can be today
        static string Made(Map m) { DateTime d = m.Made(); return d == DateTime.MinValue ? "" : "Created " + d.ToString("d MMM yyyy", System.Globalization.CultureInfo.InvariantCulture); }
        void Glass(Graphics g, string t, int id, float x, float y, float w) { Box(g, x, y, w, 36, 8, Color.FromArgb(over == id ? 240 : 200, over == id ? L.Near : L.Side)); Words(g, t, x, y, w, 36, 14, L.Text, 1, StringAlignment.Center); Hit(x, y, w, 36, id); } // a button on a picture
        void Said_(Graphics g, float x, float y, float w) { Words(g, say, x, y, w, 40, 15, bad ? L.Red : L.Text, 0, StringAlignment.Near, StringTrimming.EllipsisWord); }
        static string Big(string t) { return t.Length > 0 ? char.ToUpperInvariant(t[0]) + t.Substring(1) : t; }
        string Built(Map m) { string of = World_.Of(m).Label, t = Built_(m); return of.Length == 0 ? t : m.Amount() > 0 ? of + ", " + char.ToLowerInvariant(t[0]) + t.Substring(1) : of; } // "Leonida, 3 things"
        string Built_(Map m) { string t = m.Work(); int k = t.IndexOf("   "); return Big(k > 0 ? t.Substring(0, k) : t.Length > 0 ? t : "Ready"); }
        Bitmap Small(Map m) // the map's own picture, 78 x 46 with round corners, or a piece of sea; made once
        {
            Bitmap b; if (small.TryGetValue(m.Folder, out b)) return b; b = new Bitmap((int)(78 * S), (int)(46 * S)); using (var full = new Bitmap(b.Width, b.Height))
            {
                using (Graphics f = Graphics.FromImage(full)) { f.InterpolationMode = InterpolationMode.HighQualityBicubic; bool done = false; try { string p = !m.Good ? "" : m.Picture.Length > 0 ? m.Picture : File.Exists(Overview.Place(m)) ? Overview.Place(m) : ""; if (p.Length > 0) using (var q = new MemoryStream(File.ReadAllBytes(p))) using (var i = Image.FromStream(q)) { RectangleF q_ = m.Picture.Length > 0 ? new RectangleF(0, 0, i.Width, i.Height) : Overview.Islands((Bitmap)i); float k = Math.Max(b.Width / q_.Width, b.Height / q_.Height); f.DrawImage(i, b.Width / 2f - (q_.X + q_.Width / 2) * k, b.Height / 2f - (q_.Y + q_.Height / 2) * k, i.Width * k, i.Height * k); done = true; } } catch (Exception) { } if (!done) { if (m.Good && World_.Of(m).Land) f.DrawImage(View("leonida_small"), -1, -1, b.Width + 2, b.Height + 4); else if (m.Good) using (Bitmap o = OpenSea(b.Width + 1, b.Height + 1)) f.DrawImageUnscaled(o, 0, 0); else f.Clear(L.Field); } }
                using (Graphics g = Graphics.FromImage(b)) { g.SmoothingMode = SmoothingMode.AntiAlias; using (var t = new TextureBrush(full)) using (var r = Round(new RectangleF(.5f, .5f, b.Width - 1, b.Height - 1), 6 * S)) g.FillPath(t, r); }
            }
            small[m.Folder] = b; return b;
        }
        void DrawPaths(Graphics g, bool free)
        {
            string[] n = { "The game", "The port you play with", "Its saves", "Maps folder", "OpenRage" }, v = { P.Game, P.Port, P.Saves, P.MapsFolder, P.Rage }, why = { "The .exe of the game", "AtlasVI reads its settings from here and never changes them", "A map only ever gets a copy of them", "Every map in this folder is in your list by itself", "A free program: makes the Empty Canvas and fills the Library, out of your own game" }; float l = Left_ + 32, right = W - 32; Words(g, "Settings", l, 24, 400, 40, 28, L.Text, 2);
            for (int i = 0; i < 5; ++i) { float y = 92 + i * 96; if (i > 0) using (var p = new Pen(L.Field, S)) g.DrawLine(p, l * S, (y - 8) * S, right * S, (y - 8) * S); bool ok = i == 0 ? File.Exists(v[0]) : i == 4 ? v[4].Length == 0 || File.Exists(Path.Combine(v[4], "openrage-cli.exe")) : Directory.Exists(v[i]); Words(g, n[i], l, y + 2, 500, 26, 17, L.Text, 1); Words(g, v[i].Length == 0 ? "Not chosen yet" : v[i] + (ok ? "" : "   (not there)"), l, y + 29, 536, 22, 14, ok ? L.Accent : L.Red, 0, StringAlignment.Near, StringTrimming.EllipsisPath); Words(g, why[i], l, y + 52, 560, 20, 13.5f, L.Dim, 0); Button(g, "Open folder", FolderBase + i, right - 240, y + 20, 116, 40, v[i].Length > 0 && ok); Button(g, "Change", PathBase + i, right - 116, y + 20, 116, 40, free); }
            Button(g, "Open paths.ini", BtnNote, l, 592, 150, 40, true); Button(g, "Colors: " + L.Name, BtnLook, l + 162, 592, 190, 40, free); Button(g, "Distances: " + (Units.Miles ? "Miles" : "Kilometers"), BtnUnits, l + 364, 592, 190, 40, free); Said_(g, l, 676, right - l);
        }
        void DrawKeys(Graphics g, bool free)
        {
            float l = Left_ + 32, right = W - 32, col = 382, gap = 32, wide = 186; Words(g, "Keybinds", l, 24, 400, 40, 28, L.Text, 2); Words(g, "Click a keybind, then press the new one: one button, or two or three together, like Ctrl + Alt + C.", l, 62, right - l, 20, 14, L.Dim, 0); Words(g, "Backspace clears the keybind, Esc leaves it as it is.", l, 81, right - l, 20, 14, L.Dim, 0);
            for (int c = 0; c < 2; ++c) { float x = l + c * (col + gap), y = 109; foreach (int[] part in Binds.Parts[c]) { foreach (int i in part) { Bind b = Keys_.All[i]; bool on = Catch == i; Words(g, b.Name, x, y, col - wide - 6, 23, 14, L.Text, 0); Box(g, x + col - wide, y, wide, 23, 7, on ? L.Accent : over == KeyBase + i && free ? L.Near : L.Field); Words(g, on ? (catchWith != 0 ? Binds.Held(catchWith) + "..." : "Press...") : Binds.Name(b.Now), x + col - wide + 6, y, wide - 12, 23, 13.5f, on ? L.Ink : b.Now == 0 || !free ? L.Dim : L.Text, 1, StringAlignment.Center); if (free) Hit(x + col - wide, y, wide, 23, KeyBase + i); y += 25; } y += 7; } }
            Button(g, "Back to default", BtnKeysBack, right - 150, 65, 150, 32, free && Keys_.All.Any(b => b.Now != b.Is));
            using (var p = new Pen(L.Field, S)) g.DrawLine(p, l * S, 584 * S, right * S, 584 * S); /* always the same, whatever one sets */ string[] a = { "Look around", "Hold right mouse", "Choose a tool", "1 to 7", "Use the tool", "Left mouse", "Wipe away a square", "Alt + drag", "Save", "Ctrl + S", "Undo", "Ctrl + Z", "Redo", "Ctrl + Shift + Z", "Menu", "Esc" };
            for (int i = 0; i < 8; ++i) { float x = l + (i % 4) * (right - l) / 4, y = 590 + (i / 4) * 41; Words(g, a[2 * i], x, y, 190, 19, 13, L.Dim, 0); Words(g, a[2 * i + 1], x, y + 17, 190, 21, 14, L.Text, 1); }
            Said_(g, l, 676, right - l);
        }
        // ----- mouse and keys
        public int At(float x, float y) { for (int i = zones.Count - 1; i >= 0; --i) if (zones[i].R.Contains(x, y)) return zones[i].Id; return -1; }
        public PointF Middle(int id) { foreach (Zone z in zones) if (z.Id == id) return new PointF(z.R.X + z.R.Width / 2, z.R.Y + z.R.Height / 2); return new PointF(-1, -1); }
        [DllImport("user32.dll")] static extern bool ReleaseCapture(); [DllImport("user32.dll")] static extern IntPtr SendMessage(IntPtr h, int m, IntPtr w, IntPtr l);
        protected override void OnMouseDown(MouseEventArgs e) { if (e.Button == MouseButtons.Left && At(e.X, e.Y) == 0) { ReleaseCapture(); SendMessage(Handle, 0xA1, (IntPtr)2, IntPtr.Zero); } base.OnMouseDown(e); }
        protected override void OnMouseMove(MouseEventArgs e) { int o = At(e.X, e.Y); if (o != over) { over = o; Cursor = o > 0 ? Cursors.Hand : Cursors.Default; Invalidate(); } base.OnMouseMove(e); }
        protected override void OnMouseLeave(EventArgs e) { over = -1; Invalidate(); base.OnMouseLeave(e); }
        protected override void OnMouseClick(MouseEventArgs e) { if (e.Button == MouseButtons.Right) RightClick(e.X, e.Y); if (e.Button == MouseButtons.Left) { int o = At(e.X, e.Y); if (o > 0) Do(o); } base.OnMouseClick(e); }
        protected override void OnMouseDoubleClick(MouseEventArgs e) { if (e.Button == MouseButtons.Left && At(e.X, e.Y) >= CardBase) OpenChosen(); base.OnMouseDoubleClick(e); }
        protected override void OnMouseWheel(MouseEventArgs e) { menu = null; Top_ = Math.Max(0, Math.Min(Maps.Count - Rows, Top_ - Math.Sign(e.Delta))); Invalidate(); base.OnMouseWheel(e); }
        protected override void OnActivated(EventArgs e) { small.Clear(); base.OnActivated(e); } protected override void OnDeactivate(EventArgs e) { menu = null; Invalidate(); base.OnDeactivate(e); }
        protected override bool ProcessCmdKey(ref Message m, Keys k) { return Key(k) || base.ProcessCmdKey(ref m, k); }
        public bool Key(Keys k)
        {
            if (menu != null) { if (k == Keys.Escape) { menu = null; Invalidate(); } return true; } if (ask != null) { if (k == Keys.Enter) Do(BtnYes); else if (k == Keys.Escape) Do(BtnNo); return true; } if (Naming != null) { if (k == Keys.Up || k == Keys.Down) { ChooseWorld(Array.IndexOf(World_.All, Kind) + (k == Keys.Up ? -1 : 1)); return true; } if (k == Keys.Enter) { Do(BtnMake); return true; } if (k == Keys.Escape) { Do(BtnCancel); return true; } return false; }
            if (Tab == TabKeys && Catch >= 0) // Ctrl, Alt and Shift may be held with another key; Shift or Ctrl alone counts when it is let go
            {
                int v = (int)(k & Keys.KeyCode), m = ((k & Keys.Control) != 0 ? Binds.Ctrl : 0) | ((k & Keys.Shift) != 0 ? Binds.Shift : 0) | ((k & Keys.Alt) != 0 ? Binds.Alt : 0); catchAlone = (v == 0x10 && (m & ~Binds.Shift) == 0) || (v == 0x11 && (m & ~Binds.Ctrl) == 0) ? v : 0; catchWith = m; if (v == 0x1B) { Catch = -1; Tell("", false); return true; } if (v >= 0x10 && v <= 0x12) { Invalidate(); return true; } Take(v == 8 && m == 0 ? 0 : v | m); return true;
            }
            if (k == Keys.Tab) { Do(Tab == TabKeys ? TabMaps : Tab + 1); return true; } if (busy) return false; int n = k >= Keys.D1 && k <= Keys.D9 ? k - Keys.D1 : k >= Keys.NumPad1 && k <= Keys.NumPad9 ? k - Keys.NumPad1 : -1; if (n >= 0) { if (n < Maps.Count) { Tab = TabMaps; Choose(n); OpenChosen(); } return true; } if (k == Keys.Enter) { OpenChosen(); return true; } if (k == Keys.Delete && Tab == TabMaps && Chosen >= 0) { Do(BtnDelete); return true; }
            if ((k == Keys.Down || k == Keys.Up) && Maps.Count > 0) { Tab = TabMaps; Choose(Math.Max(0, Math.Min(Maps.Count - 1, Chosen + (k == Keys.Down ? 1 : -1)))); return true; } return false;
        }
        void Take(int k) // the new keybind for the line that waits; 0 clears it
        {
            if ((k & Binds.With) == Binds.With) { Tell("Three buttons at most.", true); return; } if (k != 0 && !Binds.May(k)) { Tell(Binds.Name(k) + " has a fixed use, take another one.", true); return; } int line = Catch; string[] has = Keys_.All[line].Now == k ? new string[0] : Keys_.Others(line, k);
            if (k == 0 && line == 0) { Tell("The editor needs a key, or you can't get back in.", true); return; } Catch = -1; Tell("", false);
            if (has.Length > 0) Ask(Binds.Name(k) + " is already taken", "It is the keybind for \"" + string.Join("\", \"", has.Take(3)) + "\"" + (has.Length > 3 ? " and " + (has.Length - 3) + " more" : "") + ". Use it for \"" + Keys_.All[line].Name + "\" too?", "OK", "Cancel", () => Bind_(line, k)); else Bind_(line, k);
        }
        void Bind_(int line, int k) { if (!Keys_.Set(line, k)) return; Bind b = Keys_.All[line]; int all = Keys_.Others(line, k).Length + 1; string why = Keys_.Write(); Tell(why.Length > 0 ? why : b.Name + (k == 0 ? " has no key now." : " is now " + Binds.Name(k) + "." + (all > 1 ? " It does " + all + " things now." : "")), why.Length > 0); Invalidate(); }
        public void Up(Keys k) { if (Tab != TabKeys || Catch < 0) return; catchWith &= ~(k == Keys.ShiftKey ? Binds.Shift : k == Keys.ControlKey ? Binds.Ctrl : k == Keys.Menu ? Binds.Alt : 0); if (catchAlone != 0 && (int)k == catchAlone) { catchAlone = 0; Take((int)k); } Invalidate(); }
        protected override void OnKeyUp(KeyEventArgs e) { Up(e.KeyCode); base.OnKeyUp(e); }
        public Bitmap Photo() { var b = new Bitmap(ClientSize.Width, ClientSize.Height); using (Graphics g = Graphics.FromImage(b)) OnPaint(new PaintEventArgs(g, new Rectangle(Point.Empty, b.Size))); return b; }
    }
    static class FolderDialog // Windows' own new folder window
    {
        [ComImport, Guid("DC1C5A9C-E88A-4dde-A5A1-60F82A20AEF7")] class Dialog { }
        [ComImport, Guid("42f85136-db7e-439c-85f1-e4075d135fc8"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IFileDialog { [PreserveSig] int Show(IntPtr h); void SetFileTypes(uint n, IntPtr p); void SetFileTypeIndex(uint i); void GetFileTypeIndex(out uint i); void Advise(IntPtr e, out uint c); void Unadvise(uint c); void SetOptions(uint o); void GetOptions(out uint o); void SetDefaultFolder(IShellItem i); void SetFolder(IShellItem i); void GetFolder(out IShellItem i); void GetCurrentSelection(out IShellItem i); void SetFileName([MarshalAs(UnmanagedType.LPWStr)] string s); void GetFileName([MarshalAs(UnmanagedType.LPWStr)] out string s); void SetTitle([MarshalAs(UnmanagedType.LPWStr)] string s); void SetOkButtonLabel([MarshalAs(UnmanagedType.LPWStr)] string s); void SetFileNameLabel([MarshalAs(UnmanagedType.LPWStr)] string s); void GetResult(out IShellItem i); }
        [ComImport, Guid("43826D1E-E718-42EE-BC55-A1E261C37BFE"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IShellItem { void BindToHandler(IntPtr a, IntPtr b, IntPtr c, out IntPtr d); void GetParent(out IShellItem i); void GetDisplayName(uint n, [MarshalAs(UnmanagedType.LPWStr)] out string s); }
        [DllImport("shell32.dll", CharSet = CharSet.Unicode, PreserveSig = false)] static extern void SHCreateItemFromParsingName(string p, IntPtr b, ref Guid g, out IShellItem i);
        public static string Ask(IntPtr owner, string title, string at)
        {
            var d = (IFileDialog)new Dialog(); uint o; d.GetOptions(out o); d.SetOptions(o | 0x20 | 0x40 | 0x800); d.SetTitle(title); try { Guid g = typeof(IShellItem).GUID; IShellItem i; if (Directory.Exists(at)) { SHCreateItemFromParsingName(at, IntPtr.Zero, ref g, out i); d.SetFolder(i); } } catch (Exception) { }
            if (d.Show(owner) != 0) return ""; IShellItem r; d.GetResult(out r); string s; r.GetDisplayName(0x80058000, out s); return s ?? "";
        }
    }
}
