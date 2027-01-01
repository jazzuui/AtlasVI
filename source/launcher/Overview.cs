// Overview.cs: a map's picture, drawn from its own land: the area to build on as a frame of its own shape with its size in km, and in it every island with beaches, hills and shadows. Kept as overview.jpg beside the saved work and drawn again when that is newer
using System; using System.Collections.Generic; using System.Drawing; using System.Drawing.Drawing2D; using System.Drawing.Imaging; using System.Globalization; using System.IO; using System.Linq; using System.Runtime.InteropServices; using System.Text.RegularExpressions;
namespace AtlasVI
{
    public sealed class Land // the heights of a map: what it began with, and what was shaped since then
    {
        struct Pool { public float level; public int x0, y0, x1, y1; } readonly Dictionary<long, List<Pool>> pools = new Dictionary<long, List<Pool>>(); // the water of the lakes, by the squares of 64 m it lies in
        public int X0, Y0, W, H; float floor; float[] start; int step = 1, sw, sh; readonly Dictionary<long, int> at = new Dictionary<long, int>(); float[] shaped = new float[0]; public bool Any;
        static long Key(int i, int j) { return ((long)i << 32) ^ (uint)j; }
        public static Dictionary<string, string> Ini(string file) { var v = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase); foreach (string l in File.ReadAllLines(file)) { int e = l.IndexOf('='); if (e > 0 && l[0] != ';') v[l.Substring(0, e).Trim()] = l.Substring(e + 1).Trim(); } return v; }
        public static float[] Area(string ini) // the area to build on: west, south, width, height in metres; null = not written there
        {
            try { var v = Ini(ini); float[] o = new[] { "x0", "y0", "width", "height" }.Select(k => float.Parse(v[k], CultureInfo.InvariantCulture)).ToArray(); return o[2] > 0 && o[3] > 0 ? o : null; } catch (Exception) { return null; }
        }
        internal static List<int> Numbers(string t, string part) // the squares of a part of the plan, in the order they lie in its file
        {
            var o = new List<int>(); Match m = Regex.Match(t, "\"" + part + "\"\\s*:\\s*\\{[^{}]*?\"fields\"\\s*:\\s*\\[((?:\\s*\\[[^\\]]*\\]\\s*,?)*)\\s*\\]"); if (m.Success) foreach (Match n in Regex.Matches(m.Groups[1].Value, "-?\\d+")) o.Add(int.Parse(n.Value, CultureInfo.InvariantCulture)); return o;
        }
        void Lakes(string plan) // {"at": [x, y], "level": metres, "water": [[west, south, east, north], ...]}
        {
            foreach (Match m in Regex.Matches(plan, "\"level\"\\s*:\\s*(-?[\\d.]+)\\s*,\\s*\"water\"\\s*:\\s*\\[((?:\\s*\\[[^\\]]*\\]\\s*,?)*)\\s*\\]"))
            {
                float z; if (!float.TryParse(m.Groups[1].Value, NumberStyles.Float, CultureInfo.InvariantCulture, out z)) continue; var n = Regex.Matches(m.Groups[2].Value, "-?\\d+").Cast<Match>().Select(q => int.Parse(q.Value, CultureInfo.InvariantCulture)).ToArray();
                for (int i = 0; i + 3 < n.Length; i += 4) { var p = new Pool { level = z, x0 = n[i], y0 = n[i + 1], x1 = n[i + 2], y1 = n[i + 3] }; if (p.x1 <= p.x0 || p.y1 <= p.y0 || p.x1 - p.x0 > 70000 || p.y1 - p.y0 > 70000) continue; for (int x = p.x0 >> 6; x <= p.x1 >> 6; ++x) for (int y = p.y0 >> 6; y <= p.y1 >> 6; ++y) { List<Pool> l; if (!pools.TryGetValue(Key(x, y), out l)) pools[Key(x, y)] = l = new List<Pool>(); l.Add(p); } }
            }
        }
        public bool Wet(float x, float y, float z) // does a lake stand over land of this height here?
        {
            List<Pool> l; if (pools.Count == 0 || !pools.TryGetValue(Key(Down(x) >> 6, Down(y) >> 6), out l)) return false; foreach (var p in l) if (z < p.level && x >= p.x0 && x < p.x1 && y >= p.y0 && y < p.y1) return true; return false;
        }
        public static Land Read(Map m)
        {
            var v = Ini(m.Ini); float[] a = Area(m.Ini); if (a == null) return null; var l = new Land { X0 = (int)a[0], Y0 = (int)a[1], W = (int)a[2], H = (int)a[3] }; string s; if (l.W > 70000 || l.H > 70000) return null;
            if (v.TryGetValue("heights", out s) && s.Length > 0)
            {
                l.step = 8; l.sw = l.W / 8; l.sh = l.H / 8; l.start = new float[l.sw * l.sh]; var row = new byte[4 * l.W]; using (var f = new FileStream(Path.GetFullPath(Path.Combine(m.Folder, s)), FileMode.Open, FileAccess.Read, FileShare.ReadWrite, 1 << 16)) for (int y = 0; y < l.sh; ++y) { f.Seek(4L * l.W * (y * 8 + 4), SeekOrigin.Begin); for (int n = 0; n < row.Length;) { int k = f.Read(row, n, row.Length - n); if (k <= 0) throw new EndOfStreamException("the heights are too short"); n += k; } for (int x = 0; x < l.sw; ++x) if ((l.start[y * l.sw + x] = BitConverter.ToSingle(row, 4 * (x * 8 + 4))) > 0) l.Any = true; }
            }
            else { l.floor = v.TryGetValue("floor", out s) ? float.Parse(s, CultureInfo.InvariantCulture) : -60; }
            string plan = Path.Combine(m.Edits, "plan.json"), data = Path.Combine(m.Edits, "terrain.bin"); if (File.Exists(plan) && File.Exists(data)) { string text = File.ReadAllText(plan); try { l.Lakes(text); } catch (Exception) { l.pools.Clear(); } var n = Numbers(text, "terrain"); byte[] b = File.ReadAllBytes(data); if (n.Count % 2 == 0 && b.Length == n.Count / 2 * 16384) { l.shaped = new float[b.Length / 4]; Buffer.BlockCopy(b, 0, l.shaped, 0, b.Length); for (int i = 0; i < n.Count; i += 2) l.at[Key(n[i], n[i + 1])] = i / 2 * 4096; } }
            if (!l.Any) foreach (var q in l.at) { for (int i = 0; i < 4096 && !l.Any; i += 5) l.Any = l.shaped[q.Value + i] + l.floor > 0; if (l.Any) break; } return l;
        }
        static int Down(float v) { return (int)Math.Floor(v); }
        float Shaped(int x, int y) { int i = x >> 6, j = y >> 6, p; return at.TryGetValue(Key(i, j), out p) ? shaped[p + (y & 63) * 64 + (x & 63)] : 0; }
        float Began(float x, float y)
        {
            if (start == null) return floor; float u = (x - X0) / step - .5f, w = (y - Y0) / step - .5f; int i = Math.Max(0, Math.Min(sw - 2, Down(u))), j = Math.Max(0, Math.Min(sh - 2, Down(w))); float a = Math.Max(0, Math.Min(1, u - i)), b = Math.Max(0, Math.Min(1, w - j)); int k = j * sw + i;
            return (start[k] * (1 - a) + start[k + 1] * a) * (1 - b) + (start[k + sw] * (1 - a) + start[k + sw + 1] * a) * b;
        }
        public float Height(float x, float y) { if (x < X0 || y < Y0 || x >= X0 + W || y >= Y0 + H) return -60; return Began(x, y) + (at.Count == 0 ? 0 : Shaped(Down(x), Down(y))); }
    }
    public static class Overview
    {
        public const int Wide = 1720, High = 1080; const float Part = .74f; // twice the launcher's own size, so it stays sharp on big screens; the frame takes as much of it at most
        static readonly DateTime since = new DateTime(2026, 12, 27, 4, 25, 0, DateTimeKind.Utc); // pictures that are older were drawn for the frame of before, which was the same for every map: they are drawn again
        public static string Place(Map m) { return Path.Combine(m.Edits, "overview.jpg"); }
        public static bool Fresh(Map m) { try { string p = Place(m), plan = Path.Combine(m.Edits, "plan.json"); return File.Exists(p) && File.GetLastWriteTimeUtc(p) >= since && File.GetLastWriteTimeUtc(p) >= File.GetLastWriteTimeUtc(m.Ini) && (!File.Exists(plan) || File.GetLastWriteTimeUtc(p) >= File.GetLastWriteTimeUtc(plan)); } catch (Exception) { return false; } }
        static float[] Soft(float[] a, int w, int h, int r) // blurred three times, which looks round
        {
            var b = new float[a.Length]; for (int turn = 0; turn < 3; ++turn)
            {
                for (int y = 0; y < h; ++y) { float s = 0; int o = y * w; for (int x = -r; x <= r; ++x) s += a[o + Math.Max(0, Math.Min(w - 1, x))]; for (int x = 0; x < w; ++x) { b[o + x] = s / (2 * r + 1); s += a[o + Math.Min(w - 1, x + r + 1)] - a[o + Math.Max(0, x - r)]; } }
                for (int x = 0; x < w; ++x) { float s = 0; for (int y = -r; y <= r; ++y) s += b[Math.Max(0, Math.Min(h - 1, y)) * w + x]; for (int y = 0; y < h; ++y) { a[y * w + x] = s / (2 * r + 1); s += b[Math.Min(h - 1, y + r + 1) * w + x] - b[Math.Max(0, y - r) * w + x]; } }
            } return a;
        }
        static readonly float[][] Tone = { new float[] { 0, 252, 226, 172 }, new float[] { 2.6f, 238, 208, 148 }, new float[] { 3.6f, 126, 178, 84 }, new float[] { 30, 104, 160, 74 }, new float[] { 95, 62, 120, 64 }, new float[] { 210, 92, 116, 78 }, new float[] { 360, 142, 112, 104 }, new float[] { 700, 178, 158, 150 } };
        // Null = there is no land to draw. sea: the launcher's own open sea, already as large as the picture
        public static Bitmap Draw(Map m, Bitmap sea) { Land l = Land.Read(m); return l == null || !l.Any ? null : Draw(l, sea); }
        // The frame has the shape of the map. Land that lies close to its edge moves in a little, so that there is some sea all round it: land from a to b, the middle and half the width of the frame -> the middle of the picture
        static float Inside(float a, float b, float mid, float half) { float room = half * .16f, left = a - mid + half, right = mid + half - b; return left + right < 2 * room ? (a + b) / 2 : left < room ? mid - room + left : right < room ? mid + room - right : mid; }
        public static void Middle(Land l, ref float mx, ref float my)
        {
            float x0 = float.MaxValue, y0 = x0, x1 = -x0, y1 = -x0, sx = l.W / 200f, sy = l.H / 200f; for (int j = 0; j < 200; ++j) for (int i = 0; i < 200; ++i) { float x = l.X0 + (i + .5f) * sx, y = l.Y0 + (j + .5f) * sy; if (l.Height(x, y) <= 0) continue; x0 = Math.Min(x0, x); x1 = Math.Max(x1, x); y0 = Math.Min(y0, y); y1 = Math.Max(y1, y); }
            if (x1 < x0) return; mx = Inside(x0, x1, mx, l.W / 2f); my = Inside(y0, y1, my, l.H / 2f);
        }
        public static Bitmap Draw(Land l, Bitmap sea)
        {
            int w = sea.Width, h = sea.Height; float k = Math.Max(l.W / (w * Part), l.H / (h * Part)), mx = l.X0 + l.W / 2f, my = l.Y0 + l.H / 2f; Middle(l, ref mx, ref my); var z = new float[w * h]; var wet = new float[w * h]; // k: metres in one point of the picture
            System.Threading.Tasks.Parallel.For(0, h, y => { for (int x = 0; x < w; ++x) { float a = 0, land = 0; for (int q = 0; q < 4; ++q) { float ex = mx + (x + (q % 2) * .5f + .25f - w / 2f) * k, ey = my - (y + (q / 2) * .5f + .25f - h / 2f) * k, t = l.Height(ex, ey); a += t; if (t > 0 && !l.Wet(ex, ey, t)) land += .25f; } z[y * w + x] = a / 4; wet[y * w + x] = land; } });
            var share = (float[])wet.Clone(); var near = Soft((float[])wet.Clone(), w, h, 6); var far = Soft((float[])wet.Clone(), w, h, 20); var lk = sea.LockBits(new Rectangle(0, 0, w, h), ImageLockMode.ReadWrite, PixelFormat.Format32bppRgb); var px = new int[w * h]; Marshal.Copy(lk.Scan0, px, 0, px.Length);
            System.Threading.Tasks.Parallel.For(0, h, y =>
            {
                for (int x = 0; x < w; ++x)
                {
                    int i = y * w + x; float r = px[i] >> 16 & 255, g = px[i] >> 8 & 255, b = px[i] & 255, f = Math.Min(1, far[i] * 2.6f), n = Math.Min(1, near[i] * 2.2f); f = f * f * (3 - 2 * f) * .8f; r += (38 - r) * f; g += (168 - g) * f; b += (188 - b) * f; n *= .85f; r += (112 - r) * n; g += (230 - g) * n; b += (216 - b) * n;
                    if (share[i] > 0)
                    {
                        float t = Math.Max(0, z[i]); int c = 0; while (c < Tone.Length - 2 && Tone[c + 1][0] < t) ++c; float p = Math.Max(0, Math.Min(1, (t - Tone[c][0]) / (Tone[c + 1][0] - Tone[c][0]))); int lx = Math.Max(0, x - 1), rx = Math.Min(w - 1, x + 1), uy = Math.Max(0, y - 1), dy = Math.Min(h - 1, y + 1);
                        float e = (Math.Max(0, z[y * w + rx]) - Math.Max(0, z[y * w + lx])) / (2 * k), o = (Math.Max(0, z[dy * w + x]) - Math.Max(0, z[uy * w + x])) / (2 * k), light = 1 + (e + o) * 1.35f; light = light < 1 ? Math.Max(.42f, light) : Math.Min(1.32f, 1 + (light - 1) * .6f); float s = share[i]; // light from the north-west
                        r += (Math.Min(255, (Tone[c][1] + (Tone[c + 1][1] - Tone[c][1]) * p) * light) - r) * s; g += (Math.Min(255, (Tone[c][2] + (Tone[c + 1][2] - Tone[c][2]) * p) * light) - g) * s; b += (Math.Min(255, (Tone[c][3] + (Tone[c + 1][3] - Tone[c][3]) * p) * light) - b) * s;
                    }
                    px[i] = (int)r << 16 | (int)g << 8 | (int)b;
                }
            });
            Marshal.Copy(px, 0, lk.Scan0, px.Length); sea.UnlockBits(lk); return sea;
        }
        public static RectangleF Islands(Bitmap b) // where the land is in a drawn picture, with some sea round it: the small pictures show that part
        {
            int x0 = b.Width, y0 = b.Height, x1 = 0, y1 = 0; for (int y = 3; y < b.Height; y += 6) for (int x = 3; x < b.Width; x += 6) { Color c = b.GetPixel(x, y); if (c.R + c.G > 2 * c.B + 30 && c.R > 50) { x0 = Math.Min(x0, x); x1 = Math.Max(x1, x); y0 = Math.Min(y0, y); y1 = Math.Max(y1, y); } } if (x1 < x0) return new RectangleF(0, 0, b.Width, b.Height);
            float w = Math.Max(150, (x1 - x0) * 1.2f), h = Math.Max(90, (y1 - y0) * 1.2f); w = Math.Max(w, h * 1.7f); h = w / 1.7f; if (w > b.Width || h > b.Height) return new RectangleF(0, 0, b.Width, b.Height); return new RectangleF(Math.Max(0, Math.Min(b.Width - w, (x0 + x1 - w) / 2)), Math.Max(0, Math.Min(b.Height - h, (y0 + y1 - h) / 2)), w, h);
        }
        public static void Frame(Graphics g, RectangleF r, float kmw, float kmh, float s, Font f, bool net) // the box round a map: always its own shape, as large as fits. Its size stands below; net: squares of 2 km or 1 mile, and width and height at their sides (where one chooses the size)
        {
            if (kmw < .5f || kmh < .5f) return; float k = Math.Min(r.Width * Part / kmw, r.Height * Part / kmh), w = kmw * k, h = kmh * k, x0 = r.X + (r.Width - w) / 2, y0 = r.Y + (r.Height - h) / 2; w = (float)Math.Round(w); h = (float)Math.Round(h); x0 = (float)Math.Round(x0); y0 = (float)Math.Round(y0); /* whole dots: sharp lines, and never one beside the other */ g.TextRenderingHint = System.Drawing.Text.TextRenderingHint.AntiAliasGridFit;
            using (var thin = new Pen(Color.FromArgb(40, 255, 255, 255), s)) using (var edge = new SolidBrush(Color.FromArgb(210, 250, 240, 217))) using (var ink = new SolidBrush(Color.FromArgb(235, 250, 240, 217)))
            { float sq = Units.Miles ? 1.609344f : 2; if (net) { for (float x = sq; x < kmw; x += sq) g.DrawLine(thin, x0 + x * k, y0, x0 + x * k, y0 + h); for (float y = sq; y < kmh; y += sq) g.DrawLine(thin, x0, y0 + y * k, x0 + w, y0 + y * k); } SmoothingMode soft = g.SmoothingMode; g.SmoothingMode = SmoothingMode.None; float e = Math.Max(1, (float)Math.Round(1.8f * s)); g.FillRectangle(edge, x0, y0, w, e); g.FillRectangle(edge, x0, y0 + h - e, w, e); g.FillRectangle(edge, x0, y0 + e, e, h - 2 * e); g.FillRectangle(edge, x0 + w - e, y0 + e, e, h - 2 * e); g.SmoothingMode = soft; string t = net ? Km(kmw) + " " + Units.Name : Km(kmw) + " x " + Km(kmh) + " " + Units.Name; g.DrawString(t, f, ink, r.X + r.Width / 2 - g.MeasureString(t, f).Width / 2, y0 + h + 6 * s); if (net) g.DrawString(Km(kmh) + " " + Units.Name, f, ink, x0 + w + 8 * s, r.Y + r.Height / 2 - 10 * s); }
        }
        public static string Km(float km) { return Units.Of(km * 1000, "0.#"); }
        static void Jpg(Image b, string to) { string half = to + ".new"; using (var p = new EncoderParameters(1)) { p.Param[0] = new EncoderParameter(System.Drawing.Imaging.Encoder.Quality, 92L); b.Save(half, ImageCodecInfo.GetImageEncoders().First(c => c.FormatID == ImageFormat.Jpeg.Guid), p); } if (File.Exists(to)) File.Replace(half, to, null); else File.Move(half, to); }
        public static void Keep(Map m, Bitmap b) { try { Directory.CreateDirectory(m.Edits); Jpg(b, Place(m)); } catch (Exception) { } }
        // Somebody's own picture: a clean copy of it goes into the map's folder as picture.jpg (nothing that phones and cameras write into theirs). One that was there before is kept once more beside it
        public static string Own(Map m, string file)
        {
            try
            {
                byte[] raw = File.ReadAllBytes(file); if (raw.Length > 100000000) return "That picture is too large, 100 MB at most."; using (var s = new MemoryStream(raw)) using (Image i = Image.FromStream(s))
                {
                    foreach (int id in i.PropertyIdList) if (id == 0x112) { int turn = i.GetPropertyItem(id).Value[0]; if (turn == 3) i.RotateFlip(RotateFlipType.Rotate180FlipNone); else if (turn == 6) i.RotateFlip(RotateFlipType.Rotate90FlipNone); else if (turn == 8) i.RotateFlip(RotateFlipType.Rotate270FlipNone); break; } // phones lay their pictures down
                    float k = Math.Min(1, Math.Min(3440f / i.Width, 2160f / i.Height)); using (var b = new Bitmap(Math.Max(1, (int)(i.Width * k)), Math.Max(1, (int)(i.Height * k)), PixelFormat.Format24bppRgb)) { using (Graphics g = Graphics.FromImage(b)) { g.Clear(Color.FromArgb(16, 58, 112)); g.InterpolationMode = InterpolationMode.HighQualityBicubic; g.PixelOffsetMode = PixelOffsetMode.HighQuality; g.DrawImage(i, 0, 0, b.Width, b.Height); } Aside(m); Jpg(b, Path.Combine(m.Folder, "picture.jpg")); }
                } return "";
            }
            catch (ArgumentException) { return "This is not a picture that can be read. Take a .png or .jpg."; } catch (OutOfMemoryException) { return "This is not a picture that can be read. Take a .png or .jpg."; } catch (Exception e) { return "It did not work: " + e.Message; }
        }
        public static void Aside(Map m) { string p = Path.Combine(m.Folder, "picture.jpg"), b = Path.Combine(m.Folder, "picture before.jpg"); if (!File.Exists(p)) return; if (File.Exists(b)) File.Delete(b); File.Move(p, b); }
    }
}
