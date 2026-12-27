// Travel.cs: the screen of AtlasVI Travel, "Where do you want to go?". The plugin in the port starts the launcher with  --travel <list>  (a line for every map: its folder) and reads the answer from the exit code:
// 0 = stay in Leonida, n = the map in line n. A card with a picture for every place; mouse, arrow keys, Enter and Esc. The last card adds a finished map: its folder is picked, checked, kept in paths.ini and written as a new line at the end of the list.
using System; using System.Collections.Generic; using System.Drawing; using System.Drawing.Drawing2D; using System.Drawing.Imaging; using System.IO; using System.Linq; using System.Runtime.InteropServices; using System.Threading; using System.Windows.Forms;
namespace AtlasVI
{
    public sealed class TravelWindow : Form
    {
        sealed class Card { public string Name, Under; public Bitmap Picture; public float Up; public bool Plus; public int Line; }
        [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr h);
        public const int W = 1180, H = 664; const float CardW = 252, CardH = 336, Gap = 18, Row_ = 206; // the window and the cards, in points at 100 %
        readonly MainWindow.Dress L; readonly Image icon; // the same colours, letters and buttons as the launcher, in the theme that is picked there
        readonly List<Card> cards = new List<Card>(); readonly float S; readonly Dictionary<string, Font> fonts = new Dictionary<string, Font>(); readonly System.Windows.Forms.Timer clock = new System.Windows.Forms.Timer { Interval = 15 };
        public int Chosen, First, Answer; public Func<string, string> Pick; public string Trouble = ""; readonly List<string> places = new List<string>(); readonly Paths P; readonly string list; bool picking; int over = -1; // over: a card, -2 the arrow to the left, -3 to the right, -4 the button, -5 the cross
        public int Count { get { return cards.Count; } }
        static Image Res(string n) { using (Stream s = typeof(TravelWindow).Assembly.GetManifestResourceStream(n)) return new Bitmap(s); }
        static GraphicsPath Round(RectangleF r, float d) { var p = new GraphicsPath(); d *= 2; p.AddArc(r.X, r.Y, d, d, 180, 90); p.AddArc(r.Right - d, r.Y, d, d, 270, 90); p.AddArc(r.Right - d, r.Bottom - d, d, d, 0, 90); p.AddArc(r.X, r.Bottom - d, d, d, 90, 90); p.CloseFigure(); return p; }
        static void Good(Graphics g) { g.SmoothingMode = SmoothingMode.AntiAlias; g.InterpolationMode = InterpolationMode.HighQualityBicubic; g.PixelOffsetMode = PixelOffsetMode.HighQuality; g.TextRenderingHint = System.Drawing.Text.TextRenderingHint.AntiAliasGridFit; }
        public TravelWindow(IEnumerable<string> folders, string look = "", Paths paths = null, string file = "")
        {
            P = paths; list = file; Pick = at => FolderDialog.Ask(Handle, "Choose the folder of a finished map", at);
            L = MainWindow.Dress.All.FirstOrDefault(x => string.Equals(x.Name, look, StringComparison.OrdinalIgnoreCase)) ?? MainWindow.Dress.All[0]; icon = L.Logo();
            using (Graphics g = Graphics.FromHwnd(IntPtr.Zero)) S = Math.Max(g.DpiX / 96f, Math.Min(2.4f, Screen.PrimaryScreen.WorkingArea.Height * .62f / H)); AutoScaleMode = AutoScaleMode.None; Text = "AtlasVI Travel"; FormBorderStyle = FormBorderStyle.None; StartPosition = FormStartPosition.CenterScreen; ClientSize = new Size((int)(W * S), (int)(H * S)); DoubleBuffered = true; KeyPreview = true; TopMost = true; BackColor = L.Side;
            Icon = L.Window(); using (var p = Round(new RectangleF(0, 0, ClientSize.Width, ClientSize.Height), 12 * S)) Region = new Region(p);
            cards.Add(new Card { Name = "Leonida", Under = "Go on with your story" }); // no picture: the words say whose it is
            var maps = new List<Map>(); foreach (string f in folders) { Map m; places.Add(f); Card n = CardOf(f, out m); n.Line = places.Count; cards.Add(n); maps.Add(m); } cards.Add(new Card { Name = "Another map", Under = "Opens your maps folder", Plus = true });
            clock.Tick += (s, e) => Move_(); clock.Start(); Shown_(); base.Shown += (s, e) => { Activate(); SetForegroundWindow(Handle); for (int i = 0; i < maps.Count; ++i) Land_(maps[i], cards.Find(x => x.Line == i + 1)); };
        }
        Card CardOf(string f, out Map m) { try { m = Map.Read(f); } catch (Exception) { m = null; } return new Card { Name = m != null && m.Name.Length > 0 ? m.Name : Path.GetFileName(f.TrimEnd('\\')), Under = Empty(m) ? "Open sea, nothing built yet" : "Play on this map", Picture = Of(m) }; }
        void Last_() { Card p = cards.Find(x => x.Plus); cards.Remove(p); cards.Add(p); } // the plus is always the last card
        void Add_() // the plus: the maps folder opens, and the map that is picked there gets a card of its own
        {
            if (picking) return; picking = true; try
            {
                string f = Pick(P != null ? P.MapsFolder : ""); if (string.IsNullOrEmpty(f)) return; Map m = Map.Read(f); if (!m.Good) { Trouble = Directory.Exists(f) && !File.Exists(Path.Combine(f, "map.ini")) ? "There is no map in this folder. Pick the one that has the file map.ini in it." : m.Wrong; return; }
                int at = places.FindIndex(x => string.Equals(x.TrimEnd('\\'), m.Folder, StringComparison.OrdinalIgnoreCase)); if (at < 0)
                {
                    if (P != null) { Trouble = P.Add(m.Folder); if (Trouble.Length > 0) return; P.Write(); } if (list.Length > 0) File.AppendAllText(list, m.Folder + "\r\n");
                    at = places.Count; places.Add(m.Folder); Card c = CardOf(m.Folder, out m); c.Line = at + 1; cards.Add(c); Last_(); Land_(m, c);
                }
                Trouble = ""; Chosen = cards.FindIndex(x => x.Line == at + 1); Shown_();
            }
            catch (Exception e) { Trouble = "That did not work: " + e.Message; } finally { picking = false; Invalidate(); }
        }
        void Go_on() { if (cards[Chosen].Plus) Add_(); else Off(cards[Chosen].Line); }
        void Shown_() { First = Math.Max(0, Math.Min(First, cards.Count - Shown_n)); if (Chosen < First) First = Chosen; if (Chosen >= First + Shown_n) First = Chosen - Shown_n + 1; Invalidate(); }
        int Shown_n { get { return Math.Min(Shown_max, cards.Count); } } const int Shown_max = 4;
        Bitmap Make(Image i, RectangleF part, float down) // the picture of a card, cut to its size once
        {
            var b = new Bitmap((int)Math.Ceiling(CardW * S), (int)Math.Ceiling(232 * S), PixelFormat.Format32bppPArgb); using (Graphics g = Graphics.FromImage(b)) { Good(g); g.Clear(Color.FromArgb(16, 58, 112)); if (i != null) { float k = Math.Max(b.Width / part.Width, b.Height / part.Height); g.DrawImage(i, b.Width / 2f - (part.X + part.Width / 2) * k, (b.Height - part.Height * k) * down - part.Y * k, i.Width * k, i.Height * k); } } return b;
        }
        Bitmap Of(Map m) // the map's own picture, else the one the launcher has drawn from its land
        {
            if (m != null) try { string p = m.Picture.Length > 0 ? m.Picture : File.Exists(Overview.Place(m)) ? Overview.Place(m) : ""; if (p.Length > 0) using (var s = new MemoryStream(File.ReadAllBytes(p))) using (Image i = Image.FromStream(s)) return Make(i, m.Picture.Length > 0 ? new RectangleF(0, 0, i.Width, i.Height) : Overview.Islands((Bitmap)i), .5f); } catch (Exception) { }
            using (Bitmap sea = MainWindow.OpenSea((int)(860 * S), (int)(540 * S))) // nothing drawn yet: open sea like on a chart, with a compass
            {
                Bitmap b = Make(sea, new RectangleF(0, 0, sea.Width, sea.Height), .5f); using (Graphics g = Graphics.FromImage(b)) { Good(g); using (var p = new Pen(Color.FromArgb(34, 250, 240, 217), S)) { float d = b.Width / 4f; for (int i = 1; i < 4; ++i) g.DrawLine(p, i * d, 0, i * d, b.Height); for (float y = (b.Height % d) / 2 + d; y < b.Height; y += d) g.DrawLine(p, 0, y, b.Width, y); } Compass(g, b.Width / 2f, b.Height / 2f, 46 * S); } return b;
            }
        }
        static bool Empty(Map m) { try { return m != null && m.Good && m.Picture.Length == 0 && m.Work() == "Nothing built on it yet"; } catch (Exception) { return false; } }
        public string Line_ { get { return Trouble.Length > 0 ? Trouble : cards[Chosen].Plus ? "Pick the folder of a finished map. It stays in this list after that." : Chosen == 0 ? "This is your own save. What you do here counts for your story." : "You play here with a copy of your save. Your story stays as it is."; } } // about the card that is chosen
        void Compass(Graphics g, float x, float y, float r)
        {
            Color c = Color.FromArgb(235, 250, 240, 217), d = Color.FromArgb(120, 250, 240, 217); using (var p = new Pen(Color.FromArgb(130, c), 1.4f * S)) g.DrawEllipse(p, x - r * .72f, y - r * .72f, r * 1.44f, r * 1.44f);
            for (int k = 0; k < 8; ++k) { int i = (k % 4) * 2 + (k < 4 ? 1 : 0); double a = i * Math.PI / 4; float l = i % 2 == 0 ? r : r * .56f, w = r * .15f; var tip = new PointF(x + (float)Math.Sin(a) * l, y - (float)Math.Cos(a) * l); for (int q = -1; q < 2; q += 2) { double e = a + q * Math.PI / 4; var side = new PointF(x + (float)Math.Sin(e) * w, y - (float)Math.Cos(e) * w); using (var b = new SolidBrush(q < 0 ? c : d)) g.FillPolygon(b, new[] { new PointF(x, y), side, tip }); } }
        }
        void Land_(Map m, Card c) // a map with land, but without a picture yet: drawn from above, in the background, and kept for the launcher too
        {
            if (m == null || !m.Good || m.Picture.Length > 0 || Overview.Fresh(m) || !File.Exists(Path.Combine(m.Edits, "plan.json"))) return;
            var t = new Thread(() => { Bitmap b = null; try { b = Overview.Draw(m, MainWindow.OpenSea(Overview.Wide, Overview.High)); if (b == null) return; Overview.Keep(m, b); Bitmap n = Make(b, Overview.Islands(b), .5f); if (IsHandleCreated) BeginInvoke(new Action(() => { c.Picture = n; c.Under = "Play on this map"; Invalidate(); })); } catch (Exception) { } finally { if (b != null) b.Dispose(); } }) { IsBackground = true }; t.Start();
        }
        protected override CreateParams CreateParams { get { var c = base.CreateParams; c.ClassStyle |= 0x20000; return c; } } // a shadow
        Font F(float size, int kind) { string k = size + "/" + kind; Font f; if (!fonts.TryGetValue(k, out f)) { string n = kind == 2 ? "Bahnschrift SemiBold" : kind == 1 ? "Segoe UI Semibold" : "Segoe UI"; f = new Font(n, size * S, GraphicsUnit.Pixel); if (kind == 2 && f.Name != n) f = new Font("Segoe UI Semibold", size * S, GraphicsUnit.Pixel); fonts[k] = f; } return f; }
        RectangleF Q(float x, float y, float w, float h) { return new RectangleF(x * S, y * S, w * S, h * S); }
        float Left_ { get { int n = Shown_n; return (W - n * CardW - (n - 1) * Gap) / 2; } }
        RectangleF At(int i) { return new RectangleF(Left_ + (i - First) * (CardW + Gap), Row_ - cards[i].Up * 8, CardW, CardH); }
        static readonly RectangleF Go_ = new RectangleF(W / 2f - 130, 586, 260, 50), Cross = new RectangleF(W - 60, 20, 40, 40); RectangleF Arrow(bool right) { return new RectangleF(right ? W - 52 : 12, Row_ + CardH / 2 - 26, 40, 52); }
        void Words(Graphics g, string t, RectangleF r, float size, Color c, int kind, StringAlignment al) // every line of one size stands on the same height, whatever its letters are
        {
            Font n = F(size, kind); RectangleF q = Q(r.X, r.Y, r.Width, r.Height); float high = n.GetHeight(g); q = new RectangleF(q.X, (float)Math.Round(q.Y + (q.Height - high) / 2), q.Width, high * 1.4f);
            using (var b = new SolidBrush(c)) using (var f = new StringFormat(StringFormat.GenericTypographic) { Alignment = al, LineAlignment = StringAlignment.Near, Trimming = StringTrimming.EllipsisCharacter, FormatFlags = StringFormatFlags.NoWrap }) g.DrawString(t, n, b, q, f);
        }
        void Box(Graphics g, RectangleF r, float d, Color c) { using (var b = new SolidBrush(c)) using (var p = Round(Q(r.X, r.Y, r.Width, r.Height), d * S)) g.FillPath(b, p); }
        protected override void OnPaint(PaintEventArgs e)
        {
            Graphics g = e.Graphics; g.Clear(L.Side); Good(g); g.DrawImage(icon, Q(24, 22, 44, 44)); Words(g, "Atlas", new RectangleF(80, 24, 200, 40), 30, L.Text, 2, StringAlignment.Near); float w = Wide(g, "Atlas", 30); Words(g, "VI", new RectangleF(81 + w, 24, 60, 40), 30, L.Accent, 2, StringAlignment.Near); Words(g, "Travel", new RectangleF(92 + w + Wide(g, "VI", 30), 24, 200, 40), 30, L.Dim, 2, StringAlignment.Near);
            Words(g, "First version, a better one comes later", new RectangleF(112 + w + Wide(g, "VI", 30) + Wide(g, "Travel", 30), 23, 500, 40), 15.5f, L.Dim, 0, StringAlignment.Near);
            Words(g, "Where do you want to go?", new RectangleF(60, 92, W - 120, 56), 42, L.Text, 2, StringAlignment.Center); Words(g, Line_, new RectangleF(60, 148, W - 120, 26), 15.5f, Trouble.Length > 0 ? L.Red : L.Dim, 0, StringAlignment.Center);
            for (int i = First; i < First + Shown_n; ++i)
            {
                Card c = cards[i]; RectangleF r = At(i); bool on = i == Chosen; if (on) Box(g, new RectangleF(r.X - 3, r.Y - 3, r.Width + 6, r.Height + 6), 13, L.Accent); Box(g, r, 10, on ? L.Field : over == i ? L.Field : L.Row);
                GraphicsState st = g.Save(); using (var p = Round(Q(r.X, r.Y, r.Width, r.Height), 10 * S)) g.SetClip(p); g.SetClip(Q(r.X, r.Y, r.Width, 231), CombineMode.Intersect); if (c.Picture != null) g.DrawImage(c.Picture, Q(r.X, r.Y, CardW, 232)); else using (var b = new SolidBrush(on || over == i ? L.Near : L.Field)) g.FillRectangle(b, Q(r.X, r.Y, CardW, 232)); g.Restore(st);
                if (c.Plus) using (var p = new GraphicsPath(FillMode.Winding)) using (var ink = new SolidBrush(Color.FromArgb(64, 214, 196))) { using (var u = Round(Q(r.X + CardW / 2 - 24, r.Y + 112.2f, 48, 7.6f), 1.6f * S)) p.AddPath(u, false); using (var u = Round(Q(r.X + CardW / 2 - 3.8f, r.Y + 92, 7.6f, 48), 1.6f * S)) p.AddPath(u, false); g.FillPath(ink, p); } // turquoise in every theme
                else if (c.Picture == null) { Words(g, "Your own", new RectangleF(r.X + 16, r.Y + 78, r.Width - 32, 40), 32, L.Text, 2, StringAlignment.Center); Words(g, "save", new RectangleF(r.X + 16, r.Y + 116, r.Width - 32, 40), 32, L.Text, 2, StringAlignment.Center); }
                Words(g, c.Name, new RectangleF(r.X + 16, r.Y + 246, r.Width - 32, 40), 26, L.Text, 2, StringAlignment.Near); Words(g, c.Under, new RectangleF(r.X + 16, r.Y + 286, r.Width - 32, 26), 15, on ? L.Accent : L.Dim, 0, StringAlignment.Near);
            }
            if (First > 0) { Box(g, Arrow(false), 8, over == -2 ? L.Near : L.Field); Words(g, "\u2039", Arrow(false), 30, L.Text, 1, StringAlignment.Center); } if (First + Shown_n < cards.Count) { Box(g, Arrow(true), 8, over == -3 ? L.Near : L.Field); Words(g, "\u203A", Arrow(true), 30, L.Text, 1, StringAlignment.Center); }
            Box(g, Go_, 10, over == -4 ? L.AccentNear : L.Accent); Words(g, cards[Chosen].Plus ? "Choose a map" : Chosen == 0 ? "Stay in Leonida" : "Go to " + cards[Chosen].Name, new RectangleF(Go_.X + 12, Go_.Y, Go_.Width - 24, Go_.Height), 19, L.Ink, 1, StringAlignment.Center);
            if (over == -5) Box(g, Cross, 8, L.Field); Words(g, "\u2715", Cross, 15, L.Text, 1, StringAlignment.Center);
        }
        float Wide(Graphics g, string t, float size) { using (var f = new StringFormat(StringFormat.GenericTypographic)) return g.MeasureString(t, F(size, 2), 4000, f).Width / S; }
        int Under(Point p) { float x = p.X / S, y = p.Y / S; if (Cross.Contains(x, y)) return -5; if (Go_.Contains(x, y)) return -4; if (First > 0 && Arrow(false).Contains(x, y)) return -2; if (First + Shown_n < cards.Count && Arrow(true).Contains(x, y)) return -3; for (int i = First; i < First + Shown_n; ++i) if (new RectangleF(At(i).X, Row_ - 8, CardW, CardH + 8).Contains(x, y)) return i; return -1; }
        void Move_() { bool any = false; for (int i = 0; i < cards.Count; ++i) { float to = i == over || i == Chosen ? 1 : 0, d = to - cards[i].Up; if (Math.Abs(d) < .01f) { if (cards[i].Up != to) { cards[i].Up = to; any = true; } continue; } cards[i].Up += d * .22f; any = true; } if (any) Invalidate(); } // cards rise softly
        public void Press(int what) { if (what != -1) Trouble = ""; if (what == -5) Off(0); else if (what == -4) Go_on(); else if (what == -2) { First--; Chosen = Math.Min(Chosen, First + Shown_n - 1); Shown_(); } else if (what == -3) { First++; Chosen = Math.Max(Chosen, First); Shown_(); } else if (what >= 0) { Chosen = what; Shown_(); if (cards[what].Plus) Add_(); } }
        void Off(int n) { Answer = n; Close(); }
        protected override void OnMouseMove(MouseEventArgs e) { int o = Under(e.Location); if (o == over) return; over = o; Cursor = o == -1 ? Cursors.Default : Cursors.Hand; Invalidate(); } protected override void OnMouseLeave(EventArgs e) { over = -1; Invalidate(); }
        protected override void OnMouseDown(MouseEventArgs e) { int o = Under(e.Location); if (e.Button == MouseButtons.Left) BeginInvoke(new Action(() => Press(o))); } protected override void OnMouseDoubleClick(MouseEventArgs e) { int o = Under(e.Location); if (e.Button == MouseButtons.Left && o >= 0 && o < cards.Count && !cards[o].Plus) { Chosen = o; Off(cards[o].Line); } }
        protected override void OnMouseWheel(MouseEventArgs e) { Step(e.Delta < 0 ? 1 : -1); } void Step(int d) { Trouble = ""; Chosen = Math.Max(0, Math.Min(cards.Count - 1, Chosen + d)); Shown_(); }
        protected override bool ProcessCmdKey(ref Message m, Keys k) { if (k == Keys.Escape) Off(0); else if (k == Keys.Enter || k == Keys.Space) Go_on(); else if (k == Keys.Left || k == Keys.A) Step(-1); else if (k == Keys.Right || k == Keys.D) Step(1); else return base.ProcessCmdKey(ref m, k); return true; }
        public void Photo(string file) { for (int i = 0; i < 60; ++i) Move_(); using (var b = new Bitmap(ClientSize.Width, ClientSize.Height)) { DrawToBitmap(b, new Rectangle(Point.Empty, ClientSize)); b.Save(file); } }
        protected override void Dispose(bool all) { if (all) { clock.Dispose(); icon.Dispose(); foreach (Card c in cards) if (c.Picture != null) c.Picture.Dispose(); foreach (Font f in fonts.Values) f.Dispose(); } base.Dispose(all); }
    }
}
