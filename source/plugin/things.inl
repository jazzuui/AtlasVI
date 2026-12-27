// things.inl: the library's list and the things that were placed (only numbers and places: the objects themselves are the game's own)
struct Thing { uint64_t model = 0; float at[3]{}, turn = 0, up = 0; bool free = false; int kind = -1; }; // at: the model's own middle point; up: how high that is over the land, which it follows, unless it is free (on a bridge)
bool same(const Thing& a, const Thing& b) { return a.model == b.model && std::memcmp(a.at, b.at, 12) == 0 && a.turn == b.turn; }
// a door, a lamp, a porch, the other half of a house, a room's floor: a house brings its parts along by itself. Only the house is saved, moved and counted.
// at, turn: as seen from the house (metres; radians: pitch, roll, heading). size: its longest side. marks: 1 it is inside a room; from bit 8 on: how far its lowest point lies under its own middle, in cm
struct HousePart { uint64_t model; float at[3], turn[3], size; uint32_t marks; }; static_assert(sizeof(HousePart) == 40);
std::vector<HousePart> g_parts; std::unordered_map<uint64_t, std::pair<uint32_t, uint32_t>> g_parts_of; // of a house: its first part, and how many
std::unordered_map<uint64_t, float> g_stands; // of a house: the height it stands on, as seen from its zero point. Its lowest point may be one drain pipe that goes deep into the ground
std::vector<Thing> g_things;
struct Kind { char name[28]; uint32_t group, first, count; }; struct Item { uint64_t model; float lo[3], hi[3]; }; static_assert(sizeof(Kind) == 40 && sizeof(Item) == 32);
std::vector<std::string> g_groups; std::vector<Kind> g_kinds; std::vector<Item> g_items; std::unordered_map<uint64_t, uint32_t> g_item_of; std::unordered_map<uint64_t, std::string> g_names;
constexpr size_t kGroups = 15, kKinds = 200; // as many buttons as the page and its numbers have room for
struct Pack { std::vector<std::string> groups; std::vector<Kind> kinds; std::vector<Item> items; };
bool read_pack(const std::wstring& path, Pack& k) // one list of things
{
    std::string b; if (path.empty() || !read_all(path, b) || b.size() < 16 || std::memcmp(b.data(), "THG1", 4) != 0) return false;
    uint32_t n[3]; std::memcpy(n, b.data() + 4, 12); if (n[0] > kGroups || n[1] > kKinds || n[2] > 200000 || b.size() != 16 + n[0] * 24ull + n[1] * sizeof(Kind) + n[2] * sizeof(Item)) return false;
    const char* p = b.data() + 16; for (uint32_t i = 0; i < n[0]; ++i, p += 24) k.groups.emplace_back(p, strnlen(p, 24));
    k.kinds.resize(n[1]); if (n[1]) std::memcpy(k.kinds.data(), p, n[1] * sizeof(Kind)); p += n[1] * sizeof(Kind); k.items.resize(n[2]); if (n[2]) std::memcpy(k.items.data(), p, n[2] * sizeof(Item));
    for (Kind& q : k.kinds) { q.name[27] = 0; if (q.group >= n[0] || !q.count || static_cast<uint64_t>(q.first) + q.count > n[2]) return false; } return true;
}
bool read_house_parts(const std::string& b) // a *.parts file: "THP1", how many houses, how many parts, 1; a line for each house (its number, its first part, how many); the parts; for each house the height it stands on (lists from before 1.13 say 0 and end before that)
{
    uint32_t n[3]; if (b.size() < 16 || std::memcmp(b.data(), "THP1", 4) != 0) return false; std::memcpy(n, b.data() + 4, 12); if (n[0] > 5000 || n[1] > 400000 || n[2] > 1 || b.size() != 16 + n[0] * (16ull + n[2] * 4) + n[1] * sizeof(HousePart)) return false;
    const char* p = b.data() + 16; std::vector<HousePart> l(n[1]); if (n[1]) std::memcpy(l.data(), p + n[0] * 16ull, n[1] * sizeof(HousePart)); for (const HousePart& q : l) for (const float v : {q.at[0], q.at[1], q.at[2], q.turn[0], q.turn[1], q.turn[2], q.size}) if (!(std::fabs(v) < 500)) return false;
    std::vector<std::pair<uint64_t, std::pair<uint32_t, uint32_t>>> h(n[0]); for (auto& [m, a] : h) { std::memcpy(&m, p, 8); std::memcpy(&a.first, p + 8, 4); std::memcpy(&a.second, p + 12, 4); p += 16; if (static_cast<uint64_t>(a.first) + a.second > n[1]) return false; }
    const uint32_t first = static_cast<uint32_t>(g_parts.size()); g_parts.insert(g_parts.end(), l.begin(), l.end()); for (const auto& [m, a] : h) g_parts_of[m] = {first + a.first, a.second};
    if (n[2]) for (size_t i = 0; i < h.size(); ++i) { float z; std::memcpy(&z, b.data() + 16 + n[0] * 16ull + n[1] * sizeof(HousePart) + i * 4, 4); if (std::fabs(z) < 500) g_stands[h[i].first] = z; } return true;
}
struct Along { uint32_t all = 0, inside = 0; }; Along along(uint64_t model) // what a house brings: how many parts, and how many of them stand in its rooms
{
    Along a; if (const auto f = g_parts_of.find(model); f != g_parts_of.end()) { a.all = f->second.second; for (uint32_t i = 0; i < f->second.second; ++i) { const uint32_t k = g_parts[f->second.first + i].marks; a.inside += k & 1; a.all -= k >> 1 & 1; } /* the insides of its walls are the house itself */ if (a.inside < 4) a.inside = 0; } return a; // a closed garage is no room to walk into
}
void find_lists(const std::wstring& dir, int deep, std::vector<std::wstring>& files, const std::wstring& end = L".bin") // every such file in a folder and its subfolders (never through a link)
{
    WIN32_FIND_DATAW f; const HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &f); if (h == INVALID_HANDLE_VALUE) return;
    do { const std::wstring n = f.cFileName; if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) { if (deep > 0 && n != L"." && n != L".." && !(f.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) find_lists(dir + L"\\" + n, deep - 1, files, end); }
        else if (n.size() > end.size() && _wcsicmp(n.c_str() + n.size() - end.size(), end.c_str()) == 0) files.push_back(dir + L"\\" + n); } while (FindNextFileW(h, &f)); FindClose(h);
}
bool read_library(const std::wstring& path) // one list, or a folder with subfolders: every list in it, by name; kinds of the same name in the same group become one
{
    g_groups.clear(); g_kinds.clear(); g_items.clear(); g_item_of.clear(); g_parts.clear(); g_parts_of.clear(); g_stands.clear(); if (path.empty()) return false; std::vector<std::wstring> files; const DWORD a = GetFileAttributesW(path.c_str());
    if (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY)) { std::vector<std::wstring> whole; find_lists(path, 3, whole, L".parts"); std::sort(whole.begin(), whole.end()); std::string b; for (const std::wstring& f : whole) if (!read_all(f, b) || !read_house_parts(b)) log("[Sculptor] a list of the parts of houses cannot be read"); find_lists(path, 3, files); std::sort(files.begin(), files.end()); } else files.push_back(path);
    std::vector<std::vector<Item>> of; std::vector<std::unordered_set<uint64_t>> in_; int bad = 0, good = 0;
    for (const std::wstring& f : files) {
        Pack k; if (!read_pack(f, k)) { ++bad; continue; } ++good; // a broken list never takes the others with it
        for (const Kind& q : k.kinds) {
            size_t n = 0; while (n < g_kinds.size() && (std::strcmp(g_kinds[n].name, q.name) != 0 || g_groups[g_kinds[n].group] != k.groups[q.group])) ++n;
            if (n == g_kinds.size()) { if (n >= kKinds) break; const std::string& name = k.groups[q.group]; size_t g = 0; while (g < g_groups.size() && g_groups[g] != name) ++g; if (g == g_groups.size()) { if (g < kGroups) g_groups.push_back(name); else g = kGroups - 1; } Kind o = q; o.group = static_cast<uint32_t>(g); g_kinds.push_back(o); of.emplace_back(); in_.emplace_back(); }
            for (uint32_t i = 0; i < q.count; ++i) { const Item& m = k.items[q.first + i]; if (in_[n].insert(m.model).second) of[n].push_back(m); } // a thing may stand in several kinds, once in each
        }
    }
    std::vector<Kind> kinds; for (size_t n = 0; n < g_kinds.size(); ++n) if (!of[n].empty()) { Kind q = g_kinds[n]; q.first = static_cast<uint32_t>(g_items.size()); q.count = static_cast<uint32_t>(of[n].size()); for (const Item& m : of[n]) { g_item_of.emplace(m.model, static_cast<uint32_t>(g_items.size())); g_items.push_back(m); } kinds.push_back(q); } g_kinds = std::move(kinds);
    if (g_kinds.empty()) g_groups.clear(); log("[Sculptor] assets: %zu things of %zu kinds from %d list(s)%s; %zu houses bring %zu parts along", g_items.size(), g_kinds.size(), good, bad ? ", some lists cannot be read" : "", g_parts_of.size(), g_parts.size()); return !g_kinds.empty();
}
std::string group_name(size_t i) { return g_groups[i] == "Roads" ? "Road props" : g_groups[i]; } // "Roads" is a page already
const Item* item_of(uint64_t model) { const auto i = g_item_of.find(model); return i == g_item_of.end() ? nullptr : &g_items[i->second]; }
float bottom_of(const Item& i) // where a thing touches the ground, as seen from its zero point. Posts, roots and pipes reach deeper: the game's own things have their zero point on the ground then. One whose zero point is about its middle stands on its lowest point
{
    if (const auto s = g_stands.find(i.model); s != g_stands.end()) return s->second; return i.lo[2] < 0 && -i.lo[2] < .3f * (i.hi[2] - i.lo[2]) ? 0 : i.lo[2];
}
size_t stand_deeper() // a plan from before 1.13: everything stood on its very lowest point, so houses, palms and signs hovered a little. What was moved up or down by hand stays as it is
{
    size_t n = 0; for (Thing& t : g_things) if (const Item* i = item_of(t.model); i && !t.free && std::fabs(t.up + i->lo[2]) < .0015f) { const float d = i->lo[2] - bottom_of(*i); if (d > -.002f) continue; t.up += d; t.at[2] += d; ++n; } return n;
}
std::string things_text()
{
    std::string o = "["; char t[260]; for (const Thing& a : g_things) { std::snprintf(t, sizeof t, "%s\n    {\"model\": \"0x%016llX\", \"at\": [%.3f, %.3f, %.3f], \"heading\": %.2f, \"up\": %.3f, \"free\": %d, \"group\": %s}", o.size() > 1 ? "," : "", static_cast<unsigned long long>(a.model), a.at[0], a.at[1], a.at[2], a.turn, a.up, a.free ? 1 : 0, quoted(a.kind >= 0 && a.kind < static_cast<int>(g_kinds.size()) ? g_kinds[static_cast<size_t>(a.kind)].name : "").c_str()); o += t; }
    return o + (g_things.empty() ? "]" : "\n  ]");
}
bool read_things(const J& r)
{
    g_things.clear(); for (const J& j : r.a) { Thing t; t.model = std::strtoull(j["model"].s.c_str(), nullptr, 16); if (!t.model || j["at"].a.size() != 3) return false; for (size_t i = 0; i < 3; ++i) t.at[i] = j["at"].a[i].f(); t.turn = j["heading"].f(); t.up = j["up"].f(); t.free = j["free"].i() != 0; for (size_t k = 0; k < g_kinds.size(); ++k) if (j["group"].s == g_kinds[k].name) t.kind = static_cast<int>(k); g_things.push_back(t); }
    return true;
}
