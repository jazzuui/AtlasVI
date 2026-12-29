// Worlds.cs: what a new map can begin with. Every one is a folder of the Building Kit; the page "Choose where to build" lists them and says what has been done to each
using System; using System.Collections.Generic; using System.IO; using System.Linq; using System.Text; using System.Text.RegularExpressions;
namespace AtlasVI
{
    public sealed class World_
    {
        public string Id, Name, Line, Title, Picture, Label; public string Save; public bool Land; public string[] Facts; // Save: which save it wants, a note only: nobody is refused; Land: the game's own land, so no size; a fact begins with + (it is there), - (taken away) or ! (good to know)
        public static bool Pick = false; // may one choose where to build? Off until the other two worlds are ready for everybody: "New map" is the empty sea then, as always
        public static readonly World_[] All = {
            new World_ { Id = "sea", Name = "Empty sea", Line = "Nothing but water", Title = "Empty sea", Picture = "sea", Label = "", Save = "Works with every save", Facts = new[] { "+Open sea in every direction", "+You choose how big the map is", "-No cars, buses or people from Leonida", "!Shops, places and icons of Leonida are only hidden" } },
            new World_ { Id = "clean", Name = "Truly empty sea", Line = "Nothing of Leonida left", Title = "Truly empty sea", Picture = "sea", Label = "Truly empty", Save = "Best with a fully finished story", Facts = new[] { "+Open sea with a sea bed to build on", "-Shops, rooms and houses are really gone", "-None of Leonida's places has an icon", "-Nothing of the story runs in the background", "!The phone works about a minute after you arrive" } },
            new World_ { Id = "leonida", Name = "Leonida", Line = "Without missions", Title = "Leonida without missions", Picture = "leonida", Label = "Leonida", Save = "Best with a fully finished story", Land = true, Facts = new[] { "+All of Leonida, just as you know it", "+Shops, activities, people and traffic stay", "-No mission ever starts", "-No mission marks, no Story on the big map", "!Terrain and roads are not ready for its land yet" } } };
        public static string CleanIni(string home) { return Path.Combine(home, @"Building Kit\Empty Map Standalone\ground.ini"); }
        public static string LeonidaPlace(string home) { return Path.Combine(home, @"Building Kit\Leonida Canvas"); }
        // "" = a map can be made of it here. Both new ones need the map loader that knows them (1.1.0): an older one would let the missions in
        public string Lacks(string home)
        {
            if (Id == "sea") return Canvas.There(home) ? "" : "You need an Empty Canvas first."; if (!Knows(home)) return "This one needs a newer AtlasVI Loader (1.1.0).";
            if (Id == "clean") return File.Exists(CleanIni(home)) ? "" : "Its canvas is not on this PC yet."; return File.Exists(Path.Combine(LeonidaPlace(home), @"world\heights.txt")) ? "" : "Its canvas is not on this PC yet.";
        }
        static string known = ""; static bool knows;
        public static bool Knows(string home) // the loader that knows "S missions off" and "S clean 1" has this word in it, older ones have not
        {
            try { var f = new FileInfo(Path.Combine(home, @"door\plugins\AtlasVILoader.asi")); if (!f.Exists) return false; string k = f.FullName + f.Length + f.LastWriteTimeUtc.Ticks; if (k != known) { knows = Encoding.ASCII.GetString(File.ReadAllBytes(f.FullName)).Contains("story_note"); known = k; } return knows; } catch (Exception) { return false; }
        }
        static readonly Dictionary<string, KeyValuePair<long, World_>> seen = new Dictionary<string, KeyValuePair<long, World_>>(StringComparer.OrdinalIgnoreCase);
        public static World_ Of(Map m) // what a map was made of: its settings list says it, the same line the loader goes by
        {
            try
            {
                string f = Path.Combine(m.World, "heights.txt"); long at = File.GetLastWriteTimeUtc(f).Ticks; KeyValuePair<long, World_> had; if (seen.TryGetValue(f, out had) && had.Key == at) return had.Value;
                string t = File.ReadAllText(f); World_ w = Regex.IsMatch(t, @"^S +missions +off\s*$", RegexOptions.Multiline) ? All[2] : Regex.IsMatch(t, @"^S +clean +1\s*$", RegexOptions.Multiline) ? All[1] : All[0]; seen[f] = new KeyValuePair<long, World_>(at, w); return w;
            }
            catch (Exception) { return All[0]; }
        }
    }
}
