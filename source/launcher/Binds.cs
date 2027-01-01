// Binds.cs: the editor's keys, read from and written into the editor's own settings file (IslandSculptor.ini beside the plugin). The list is the one in plugin\keys.inl
using System; using System.Collections.Generic; using System.IO; using System.Linq; using System.Runtime.InteropServices; using System.Text; using System.Windows.Forms;
namespace AtlasVI
{
    public static class Units // what the launcher and the editor share, kept in the editor's own settings file: kilometres or miles (miles=0 or 1), and the colours of the menus (colors=Lagoon, Sunset or Neon night)
    {
        public static bool Miles; public const double Mile = 1609.344; public static double One { get { return Miles ? Mile : 1000; } } public static string Name { get { return Miles ? "mi" : "km"; } }
        static string At(string home) { return Path.Combine(home, @"door\plugins\IslandSculptor.ini"); }
        public static string Of(double metres, string form) { return (metres / One).ToString(form, System.Globalization.CultureInfo.InvariantCulture); }
        public static void Read(string home) { try { string f = At(home); Miles = File.Exists(f) && File.ReadAllLines(f).Any(q => q.Replace(" ", "") == "miles=1"); } catch (Exception) { } }
        public static string Look(string home) { try { string f = At(home), l = File.Exists(f) ? File.ReadAllLines(f).FirstOrDefault(q => q.StartsWith("colors=", StringComparison.OrdinalIgnoreCase)) : null; return l == null ? "" : l.Substring(7).Trim(); } catch (Exception) { return ""; } }
        public static string Wear(string home, string look) { return Put(home, "colors", look); }
        public static string Write(string home, bool miles) { string why = Put(home, "miles", miles ? "1" : "0"); if (why.Length == 0) Miles = miles; return why; }
        static string Put(string home, string key, string value) // "" = kept. All the other lines of the file stay as they are
        {
            try { string f = At(home), t = f + ".new"; var l = File.Exists(f) ? File.ReadAllLines(f).ToList() : new List<string> { "; written by AtlasVI" }; int i = l.FindIndex(q => q.Replace(" ", "").StartsWith(key + "=", StringComparison.OrdinalIgnoreCase)); string now = key + "=" + value; if (i < 0) l.Add(now); else l[i] = now; Directory.CreateDirectory(Path.GetDirectoryName(f)); File.WriteAllLines(t, l.ToArray(), new UTF8Encoding(false)); if (File.Exists(f)) File.Replace(t, f, null); else File.Move(t, f); return ""; } catch (Exception e) { return "The choice could not be kept: " + e.Message; }
        }
    }
    public sealed class Bind { public string Name, Key; public int Is, Now; }
    public sealed class Binds // a keybind is one, two or three buttons, kept as one number: the key, and with it Ctrl (256), Shift (512) or Alt (1024). 0 is no key
    {
        public const int Ctrl = 0x100, Shift = 0x200, Alt = 0x400, With = 0x700; static Bind B(string name, string key, int k) { return new Bind { Name = name, Key = key, Is = k, Now = k }; }
        public readonly List<Bind> All = new List<Bind> { B("Open and close the editor", "key_open", 'B'), B("Noclip on and off", "key_noclip", 'O'), B("Fly forward", "key_forward", 'W'), B("Fly back", "key_back", 'S'), B("Fly left", "key_left", 'A'), B("Fly right", "key_right", 'D'), B("Fly up", "key_up", 'E'), B("Fly down", "key_down", 'Q'), B("Fly faster", "key_faster", 0x10),
            B("Road or thing higher", "key_higher", 'R'), B("Road or thing lower", "key_lower", 'F'), B("Next page", "key_page", 9), B("Library: one back", "key_previous", 0x25), B("Library: next one", "key_next", 0x27), B("Hide or show called cars", "key_cars", 'H'), B("Invisible on and off", "key_invisible", 0), B("Invincible on and off", "key_invincible", 0),
            B("Go to Terrain", "key_terrain", 0), B("Go to Paint", "key_paint", 0), B("Go to Water", "key_sea", 0), B("Go to Roads", "key_roads", 0), B("Go to Library", "key_library", 0), B("Go to Theme", "key_theme", 0), B("Go to Player", "key_player", 0), B("Go to Settings", "key_settings", 0), B("Favorite under the mouse", "key_favorite", 0),
            B("Roads: Asphalt", "key_folder_road_asphalt", 0), B("Roads: Stone", "key_folder_road_stone", 0), B("Roads: Natural", "key_folder_road_natural", 0), B("Paint: Sand", "key_folder_paint_sand", 0), B("Paint: Grass", "key_folder_paint_grass", 0), B("Put on the ground", "key_ground", 'F' | Ctrl), B("Go to Plants", "key_plants", 0), B("Paint: Rock", "key_folder_paint_rock", 0),
            B("Turn a thing left", "key_turn_left", 'Q'), B("Turn a thing right", "key_turn_right", 'E') };
        public static readonly int[][][] Parts = { new[] { new[] { 0, 14, 25 }, new[] { 1, 15, 16 }, new[] { 2, 3, 4, 5, 6, 7, 8 }, new[] { 9, 10, 31, 34, 35 } }, new[] { new[] { 11, 17, 18, 32, 19, 20, 21, 22, 23, 24 }, new[] { 12, 13 }, new[] { 26, 27, 28, 29, 30, 33 } } }; // how they stand on the page: two rows side by side, what belongs together close to each other
        readonly string file; public Binds(string home) { file = Path.Combine(home, @"door\plugins\IslandSculptor.ini"); Read(); }
        public void Read() // as the editor reads it: a key that can't be used goes back to the usual one or to a free one. 0 stays: that is how the user wants it
        {
            foreach (Bind b in All) b.Now = b.Is; try { if (!File.Exists(file)) return; var set = new HashSet<Bind>(); string[] l = File.ReadAllLines(file); Func<int, bool> taken = k => k != 0 && set.Any(q => q.Now == k);
                foreach (Bind b in All) { string t = l.FirstOrDefault(q => q.StartsWith(b.Key + "=")); int v; if (t != null && int.TryParse(t.Substring(b.Key.Length + 1), out v) && (v == 0 ? b != All[0] : May(v))) { b.Now = v; set.Add(b); } }
                foreach (Bind b in All) if (!set.Contains(b)) { int k = b.Is; bool fine = b.Key.StartsWith("key_turn_") && !set.Any(q => q.Now == k && q.Key != "key_up" && q.Key != "key_down"); /* these two may share a key with flying up and down */ foreach (char w in "HGJKLUZXCVTYNMPI") { if (fine || !taken(k)) break; k = w; } b.Now = k; set.Add(b); } } catch (IOException) { }
        }
        public string Write() // "" = kept. All the other lines of the file stay as they are
        {
            try { var l = File.Exists(file) ? File.ReadAllLines(file).ToList() : new List<string> { "; written by AtlasVI" }; foreach (Bind b in All) { int i = l.FindIndex(q => q.StartsWith(b.Key + "=")); if (i >= 0) { l[i] = b.Key + "=" + b.Now; continue; } i = l.FindLastIndex(q => q.StartsWith("key_")); l.Insert(i < 0 ? l.Count : i + 1, b.Key + "=" + b.Now); } Directory.CreateDirectory(Path.GetDirectoryName(file)); string t = file + ".new"; File.WriteAllLines(t, l.ToArray(), new UTF8Encoding(false)); if (File.Exists(file)) File.Replace(t, file, null); else File.Move(t, file); return ""; } catch (Exception e) { return "The keybinds could not be kept: " + e.Message; }
        }
        public static bool May(int k) // the others have a fixed use, in the editor or in Windows. The same rules as key_may in plugin\keys.inl
        {
            int v = k & 255, m = k & With; if (k < 0 || k > 0x7FF || m == With || v <= 8 || v == 255 || v == 0x1B || v == 0x0D || v == 0x12 || v == 0x5B || v == 0x5C || v == 0x5D || (v >= 0xA0 && v <= 0xA5)) return false; if (v == 0x10 || v == 0x11) return m == 0;
            if (v >= '1' && v <= '9') return m != 0 && m != Ctrl && m != Shift; if (m == Ctrl && (v == 'Z' || v == 'Y' || v == 'S')) return false; if (m == (Ctrl | Shift) && v == 'Z') return false;
            if ((m & Alt) != 0 && (v == 9 || v == 0x73 || v == 0x20 || v == 0x2E)) return false; return m != 0 || v != 0x2E;
        }
        public string[] Others(int i, int k) { return k == 0 ? new string[0] : All.Where(b => b != All[i] && b.Now == k).Select(b => b.Name).ToArray(); } // what this key does already
        public bool Set(int i, int k) // one key may do several things. false: the editor would have no key that opens it, so nothing changes
        {
            if (k == 0 && i == 0) return false; All[i].Now = k; return true;
        }
        public string Of(string key) { return Name(All.First(b => b.Key == key).Now); }
        [DllImport("user32.dll")] static extern uint MapVirtualKeyW(uint k, uint how);
        public static string Held(int m) { return ((m & Ctrl) != 0 ? "Ctrl + " : "") + ((m & Alt) != 0 ? "Alt + " : "") + ((m & Shift) != 0 ? "Shift + " : ""); }
        public static string Name(int k) { return (k & 255) == 0 ? "No key" : Held(k) + One(k & 255); }
        static string One(int k) // one button
        {
            switch (k) { case 0x10: return "Shift"; case 0x11: return "Ctrl"; case 0x12: return "Alt"; case 8: return "Backspace"; case 0x0D: return "Enter"; case 0x1B: return "Esc"; case 0x5B: case 0x5C: return "The Windows key"; case 9: return "Tab"; case 0x20: return "Space"; case 0x25: return "Left"; case 0x27: return "Right"; case 0x26: return "Up"; case 0x28: return "Down"; case 0x2D: return "Insert"; case 0x2E: return "Delete"; case 0x24: return "Home"; case 0x23: return "End"; case 0x21: return "Page Up"; case 0x22: return "Page Down"; case 0x13: return "Pause"; case 0x91: return "Scroll Lock"; case 0x14: return "Caps Lock"; case 0x90: return "Num Lock"; case 0x2C: return "Print Screen"; case 0x6A: return "Num *"; case 0x6B: return "Num +"; case 0x6D: return "Num -"; case 0x6E: return "Num ."; case 0x6F: return "Num /"; }
            if ((k >= 'A' && k <= 'Z') || (k >= '0' && k <= '9')) return ((char)k).ToString(); if (k >= 0x70 && k <= 0x87) return "F" + (k - 0x6F); if (k >= 0x60 && k <= 0x69) return "Num " + (k - 0x60); uint c = MapVirtualKeyW((uint)k, 2) & 0x7FFF; return c > 32 && c < 127 ? ((char)c).ToString() : "Key " + k;
        }
    }
}
