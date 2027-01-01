// editor.inl: the editor one opens inside the game. One key opens it: the player stands still, the camera flies free, the mouse works the tools.
//
// Three threads, and what each may do:
//  - the window's own thread: an all but invisible window lies over the game while the editor is open and takes mouse and keys, so the game gets none. It only notes what happened.
//  - the game's script tick: does all the work (camera, brush, ground, panel) and writes the picture as a list of plain shapes.
//  - the overlay's drawing thread: draws that list, nothing else.

// ---- the island pack: where the land's heights are, what may be changed ----
struct Island {
    std::string name = "My island", base, grid, crc; int x0 = 0, y0 = 0, w = 0, h = 0, aw = 0, ah = 0;
    const float* heights = nullptr; const uint8_t* allow = nullptr; std::wstring edits, tiles, guide, twins, library, built, world, builder; float map[5]{}, floor = -70; bool map_ok = false; bool ok = false;
} g_isle;
std::wstring wide(const std::string& s) { const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0); std::wstring w(static_cast<size_t>(n), L'\0'); MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n); return w; }
const void* map_file(const std::wstring& path, uint64_t want)
{
    HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr); if (f == INVALID_HANDLE_VALUE) return nullptr;
    LARGE_INTEGER n{}; GetFileSizeEx(f, &n); HANDLE m = static_cast<uint64_t>(n.QuadPart) == want ? CreateFileMappingW(f, nullptr, PAGE_READONLY, 0, 0, nullptr) : nullptr; CloseHandle(f);
    if (!m) return nullptr;
    const void* const p = MapViewOfFile(m, FILE_MAP_READ, 0, 0, 0); CloseHandle(m); return p;
}
bool read_all(const std::wstring& path, std::string& out)
{
    HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr); if (f == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER n{}; GetFileSizeEx(f, &n); if (n.QuadPart > (1ll << 30)) { CloseHandle(f); return false; }
    out.resize(static_cast<size_t>(n.QuadPart)); DWORD got = 0; const bool ok = out.empty() || (ReadFile(f, out.data(), static_cast<DWORD>(out.size()), &got, nullptr) && got == out.size()); CloseHandle(f); return ok;
}
bool write_all(const std::wstring& path, const void* p, size_t n)
{
    HANDLE f = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); if (f == INVALID_HANDLE_VALUE) return false;
    DWORD put_ = 0; const bool ok = WriteFile(f, p, static_cast<DWORD>(n), &put_, nullptr) && put_ == n && FlushFileBuffers(f); CloseHandle(f); return ok;
}
std::wstring beside(const std::wstring& ini, const std::string& p) // a path without a drive letter counts from the map's own folder
{
    std::wstring w = wide(p); if (w.empty() || w.find(L':') != std::wstring::npos || w[0] == L'\\' || w[0] == L'/') return w;
    const size_t a = ini.find_last_of(L"\\/"); if (a != std::wstring::npos) w = ini.substr(0, a + 1) + w; wchar_t full[1024]; const DWORD n = GetFullPathNameW(w.c_str(), 1024, full, nullptr); return n && n < 1024 ? std::wstring(full, n) : w;
}
bool g_own_look = false; // the map brings light and colours of its own: one of its scripts names the game's settings for them. Without one the map looks as the game does, so "Map's own" and "Game default" would be the same
bool brings_look(const std::wstring& scripts)
{
    std::error_code e; std::string t; if (scripts.empty()) return false;
    for (std::filesystem::directory_iterator i(scripts, e), end; !e && i != end; i.increment(e)) if (_wcsicmp(i->path().extension().c_str(), L".luau") == 0 && read_all(i->path().wstring(), t)) for (const char* const k : {"postfx_color_grading", "gbuffer_override_albedo", "sky_new_intensity"}) if (t.find(k) != std::string::npos) return true;
    return false;
}
bool read_island(const std::wstring& ini)
{
    std::string t; if (!read_all(ini, t)) return false;
    std::unordered_map<std::string, std::string> v;
    for (size_t a = 0; a < t.size();) { size_t b = t.find('\n', a); if (b == std::string::npos) b = t.size(); std::string l = t.substr(a, b - a); a = b + 1; while (!l.empty() && (l.back() == '\r' || l.back() == ' ')) l.pop_back(); const size_t e = l.find('='); if (e != std::string::npos) v[l.substr(0, e)] = l.substr(e + 1); }
    Island& i = g_isle; if (v.count("name")) i.name = v["name"]; i.base = v["base"]; i.grid = v["grid"]; i.crc = v["crc32"]; i.x0 = std::atoi(v["x0"].c_str()); i.y0 = std::atoi(v["y0"].c_str()); i.w = std::atoi(v["width"].c_str()); i.h = std::atoi(v["height"].c_str());
    if (i.w < 64 || i.h < 64 || i.w > 65536 || i.h > 65536) return false;
    i.aw = i.w / 4; i.ah = i.h / 4; i.edits = beside(ini, v["edits"]); i.tiles = beside(ini, v["tiles"]); wchar_t own[600]; if (const DWORD k = GetEnvironmentVariableW(L"SCULPTOR_EDITS", own, 600); k && k < 600) i.edits = own; // test games keep their work apart
    const bool sea = v["heights"].empty(); if (sea && (std::sscanf(v["floor"].c_str(), "%f", &i.floor) != 1 || !(i.floor < -1 && i.floor >= -500))) return false; // no height file: nothing but sea, this deep
    i.heights = sea ? nullptr : static_cast<const float*>(map_file(beside(ini, v["heights"]), 4ull * static_cast<uint64_t>(i.w) * static_cast<uint64_t>(i.h)));
    if (v.count("allow")) { i.allow = static_cast<const uint8_t*>(map_file(beside(ini, v["allow"]), static_cast<uint64_t>(i.aw) * static_cast<uint64_t>(i.ah))); if (!i.allow) return false; } else i.allow = nullptr; // named but not there: better no editor than an open coastline
    i.world = v["world"].empty() ? L"" : beside(ini, v["world"]); i.built = i.world.empty() ? L"" : i.world + L"\\built"; i.builder = v["builder"].empty() ? L"" : beside(ini, v["builder"]); i.guide = beside(ini, v["guide"]); i.twins = beside(ini, v["twins"]); i.library = beside(ini, v["library"]); if (wchar_t kit[600]; i.library.empty()) for (const wchar_t* n_ : {L"SCULPTOR_ASSETS" /* a test's own */, L"ATLASVI_ASSETS"}) if (const DWORD k = GetEnvironmentVariableW(n_, kit, 600); k && k < 600) { i.library = kit; break; } // the building kit's assets, for every map
    g_own_look = !v["scripts"].empty() && brings_look(beside(ini, v["scripts"]));
    i.map_ok = std::sscanf(v["map"].c_str(), "%f %f %f %f %f", i.map, i.map + 1, i.map + 2, i.map + 3, i.map + 4) == 5; return i.ok = (sea || i.heights) && !i.edits.empty();
}
float base_at(int x, int y) { const Island& i = g_isle; x -= i.x0; y -= i.y0; return x < 0 || y < 0 || x >= i.w || y >= i.h || !i.heights ? i.floor : i.heights[static_cast<size_t>(y) * static_cast<size_t>(i.w) + static_cast<size_t>(x)]; }
float allow_at(int x, int y) // 0..1: how much of a brush gets through here
{
    const Island& i = g_isle; x -= i.x0; y -= i.y0; if (x < 0 || y < 0 || x >= i.w || y >= i.h) return 0; if (!i.allow) return 1;
    const auto c = [&](int a, int b) { a = std::clamp(a, 0, i.aw - 1); b = std::clamp(b, 0, i.ah - 1); return static_cast<float>(i.allow[static_cast<size_t>(b) * static_cast<size_t>(i.aw) + static_cast<size_t>(a)]); };
    if (c(x / 4, y / 4) == 0) return 0; // a shut place stays shut to its very edge
    const float u = (static_cast<float>(x) - 1.5f) / 4, v = (static_cast<float>(y) - 1.5f) / 4, a = std::floor(u), b = std::floor(v); const int p = static_cast<int>(a), q = static_cast<int>(b);
    return ((c(p, q) * (1 - (u - a)) + c(p + 1, q) * (u - a)) * (1 - (v - b)) + (c(p, q + 1) * (1 - (u - a)) + c(p + 1, q + 1) * (u - a)) * (v - b)) / 255;
}
float height(float x, float y)
{
    const float a = std::floor(x), b = std::floor(y), u = x - a, v = y - b; const int i = static_cast<int>(a), j = static_cast<int>(b);
    return (base_at(i, j) * (1 - u) + base_at(i + 1, j) * u) * (1 - v) + (base_at(i, j + 1) * (1 - u) + base_at(i + 1, j + 1) * u) * v + change(x, y);
}

// ---- what the user did, one stroke at a time ----
struct Stroke : std::unordered_map<int64_t, Field> { Fields dug; void clear() { std::unordered_map<int64_t, Field>::clear(); dug.clear(); } }; // the touched fields as they were before. dug: and how much of that roads had done there
Stroke g_stroke; bool g_unsaved = false; double g_unsaved_since = 0; uint32_t g_edits = 0, g_edits_built = 0, g_touched = 0; bool g_dropped = false; // edits: how often the plan has changed, and up to where it went to the builder
std::vector<uint32_t> g_wait, g_wait_far; std::vector<uint8_t> g_waits; // tiles that still have to follow; the big far ones after the others
float g_worked[3]{}; // where the last change was (x, y, 1 = there was one)
std::vector<uint32_t> g_box_news; std::vector<uint8_t> g_box_new; // the small pieces whose land has changed since boxes.inl looked
void wait_for(uint32_t t) { if (g_waits.size() != g_tiles.size()) g_waits.assign(g_tiles.size(), 0); if (g_tiles[t].half <= 64) { if (g_box_new.size() != g_tiles.size()) g_box_new.assign(g_tiles.size(), 0); if (!g_box_new[t]) { g_box_new[t] = 1; g_box_news.push_back(t); } } if (!g_waits[t]) { g_waits[t] = 1; (g_tiles[t].half > (g_far_only ? 80 : 40) ? g_wait_far : g_wait).push_back(t); } }
Field& touch(int fi, int fj)
{
    const int64_t k = key(fi, fj); const auto [f, fresh] = g_change.try_emplace(k); if (fresh) f->second.fill(0);
    if (!g_stroke.count(k)) g_stroke.emplace(k, f->second);
    return f->second;
}
Fields g_dug; /* how far roads have raised or lowered the land so far, all of them together: dug.inl */ bool g_digs = false; /* what changes the land now is a road */ float g_levels = 0; // a tool that brings the land to a height, 0 to 1 at this place: so much less counts what roads did there
struct Digs { const bool was = std::exchange(g_digs, true); Digs() = default; ~Digs() { g_digs = was; } Digs(const Digs&) = delete; Digs& operator=(const Digs&) = delete; };
struct Mask { std::unordered_map<int64_t, std::array<uint8_t, 64 * 64>> f; float x0 = 9e9f, y0 = 9e9f, x1 = -9e9f, y1 = -9e9f; }; const Mask* g_within = nullptr; // for a moment only these places can be changed, 0 to 255: how much
Field& touch_dug(int fi, int fj, bool fresh_) // fresh_: nothing was changed in this field yet, so no road can have been there either
{
    const int64_t k = key(fi, fj); const auto [f, fresh] = g_dug.try_emplace(k); if (fresh) f->second.fill(0); if (!g_stroke.dug.count(k)) g_stroke.dug.emplace(k, f->second); if (fresh_) f->second.fill(0); return f->second;
}
// ---- the brushes ----
enum Tool { Raise, Lower, Smooth, Flatten, Slope, Roughen, Isle, Mountain }; constexpr int Tools = 8;
constexpr float kBrushMost = 400; // metres from the middle of the biggest brush to its edge
constexpr float kFlyTop = 7500; /* as high as camera and character go */ constexpr float kLandTop = 4500, kForceLeast = .5f, kForce = 40, kForceLand = 60, kForceBend = 2.5f; // the highest land there can be, for every tool: the builder has the same number (tall.py, HIGHEST). By itself the game's world ends at 2,700 m (limits.inl); the brush's strength: the least, the most, and the most for Raise, Lower and Roughen, where it is metres a second: a big mountain shall not take minutes (2026-12-31)
constexpr const char* kTool[Tools] = {"Raise", "Lower", "Smooth", "Flatten", "Slope", "Roughen", "New island", "Mountain"};
struct { int tool = Raise, flat = 0, steep = 0; float size = 40, strength = 8, soft = .7f; bool miles = false; } g_set; // flat: 0 both, 1 only fill, 2 only cut; steep: 0 everywhere, 1 only steep, 2 only flat ground
constexpr float force_most(int tool) { return tool == Raise || tool == Lower || tool == Roughen ? kForceLand : kForce; } // of a tool of the page Terrain; every other page has kForce
uint32_t g_seed = 7;
float hashed(int x, int y) { uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u + g_seed * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return static_cast<float>((h ^ (h >> 16)) & 0xFFFF) / 32767.5f - 1; }
float bumps(float x, float y)
{
    float s = 0, a = .55f, f = 1.f / 24;
    for (int k = 0; k < 4; ++k, a *= .55f, f *= 2.1f) { const float u = x * f + 17.f * static_cast<float>(k), v = y * f, i = std::floor(u), j = std::floor(v), p = u - i, q = v - j, m = p * p * (3 - 2 * p), n = q * q * (3 - 2 * q); const int c = static_cast<int>(i), d = static_cast<int>(j); s += a * ((hashed(c, d) * (1 - m) + hashed(c + 1, d) * m) * (1 - n) + (hashed(c, d + 1) * (1 - m) + hashed(c + 1, d + 1) * m) * n); }
    return s;
}
std::vector<float> g_now; // the land as it is, in a square, with an edge of 4 m around it
void grab(int x0, int y0, int w, int h)
{
    g_now.resize(static_cast<size_t>(w) * static_cast<size_t>(h));
    for (int j = 0; j < h; ++j) for (int i = 0; i < w;) {
        const int x = x0 + i, y = y0 + j, n = std::min(w - i, 64 - (x & 63)); const auto f = g_change.find(key(down(x), down(y))); float* const o = &g_now[static_cast<size_t>(j) * static_cast<size_t>(w) + static_cast<size_t>(i)];
        for (int k = 0; k < n; ++k) o[k] = base_at(x + k, y) + (f == g_change.end() ? 0.f : f->second[static_cast<size_t>((y & 63) * 64 + ((x + k) & 63))]);
        i += n;
    }
}
float ease(float t) { t = std::clamp(t, 0.f, 1.f); return t * t * (3 - 2 * t); }
// Raise with the lever "Raise turns grass to stone": what goes up is rock all over, also where it is flat, so no patches of grass are left in it. It is painted as if by hand and in the same stroke:
// it stays rock when the lever is off again, what was raised without the lever stays as it was, and one step back takes both away
bool g_stone_up = false, g_stony = false; constexpr float kStoneRise = 2; // the lever; this very dab does it; after so many metres up a place is two thirds rock, after three times as many all of it
StoneField& touch_stone(int fi, int fj); std::array<uint8_t, 64 * 64>& over_stone(int fi, int fj); uint16_t stoned(uint16_t was, int kind, float k, uint8_t& over); // stones.inl
// goes over every metre of the box and moves it by what `f` says: f(x, y, height now, where in g_now) -> metres
template <class F> void over(float bx0, float by0, float bx1, float by1, F f)
{
    const int x0 = static_cast<int>(std::floor(bx0)), y0 = static_cast<int>(std::floor(by0)), x1 = static_cast<int>(std::ceil(bx1)), y1 = static_cast<int>(std::ceil(by1)), w = x1 - x0 + 9, h = y1 - y0 + 9; grab(x0 - 4, y0 - 4, w, h);
    for (int fj = down(y0); fj <= down(y1); ++fj) for (int fi = down(x0); fi <= down(x1); ++fi) {
        Field *field = nullptr, *dug = nullptr; bool looked = false; StoneField* stone = nullptr; std::array<uint8_t, 64 * 64>* gone = nullptr; const std::array<uint8_t, 64 * 64>* only = nullptr; if (g_within) { const auto o = g_within->f.find(key(fi, fj)); if (o == g_within->f.end()) continue; only = &o->second; }
        for (int y = std::max(y0, fj * 64); y <= std::min(y1, fj * 64 + 63); ++y) for (int x = std::max(x0, fi * 64); x <= std::min(x1, fi * 64 + 63); ++x) {
            if (only && !(*only)[static_cast<size_t>((y & 63) * 64 + (x & 63))]) continue; const size_t at_ = static_cast<size_t>(y - y0 + 4) * static_cast<size_t>(w) + static_cast<size_t>(x - x0 + 4); float d = f(x, y, g_now[at_], &g_now[at_], w); if (d == 0) continue;
            if (g_set.steep) { const float gx = (g_now[at_ + 2] - g_now[at_ - 2]) / 4, gy = (g_now[at_ + 2 * static_cast<size_t>(w)] - g_now[at_ - 2 * static_cast<size_t>(w)]) / 4, s = ease((std::hypot(gx, gy) - .30f) / .20f); d *= g_set.steep == 1 ? s : 1 - s; } // from 17 to 27 degrees
            d *= allow_at(x, y); if (d == 0) continue;
            d = std::clamp(g_now[at_] + d, std::min(-60.f, g_now[at_]), std::max(kLandTop, g_now[at_])) - g_now[at_]; if (d == 0) continue; if (!field) { const bool fresh = !g_change.count(key(fi, fj)); field = &touch(fi, fj); if (g_digs || (fresh && g_dug.count(key(fi, fj)))) dug = &touch_dug(fi, fj, fresh), looked = true; }
            const size_t n_ = static_cast<size_t>((y & 63) * 64 + (x & 63)); (*field)[n_] += d; if (g_digs) (*dug)[n_] += d; else if (g_levels > 0) { if (!looked) looked = true, dug = g_dug.count(key(fi, fj)) ? &touch_dug(fi, fj, false) : nullptr; if (dug) (*dug)[n_] *= 1 - g_levels; } if (g_stony && d > 0) { if (!stone) stone = &touch_stone(fi, fj), gone = &over_stone(fi, fj); uint16_t& s = (*stone)[n_]; s = stoned(s, g_rock.kind + 1, 1 - std::exp(-d / kStoneRise), (*gone)[n_]); }
        }
    }
    g_worked[0] = (bx0 + bx1) / 2; g_worked[1] = (by0 + by1) / 2; g_worked[2] = 1;
    tiles_round((bx0 + bx1) / 2, (by0 + by1) / 2, std::max(bx1 - bx0, by1 - by0) / 2 + 2, wait_for);
}
float g_level = 0; // what Flatten flattens to: the height where the stroke began
struct { bool have = false, only = false; float at[3]{}; } g_took; // with Alt held: the first click takes a height (only = this press did that), the next strokes flatten to it; letting go of Alt forgets it
void dab(float x, float y, float dt)
{
    const float r = g_set.size, soft = std::max(.02f, g_set.soft), v = g_set.strength; g_stony = g_set.tool == Raise && g_stone_up && g_ground_look.known;
    over(x - r, y - r, x + r, y + r, [&](int i, int j, float z, const float* n, int w) -> float {
        const float d = std::hypot(static_cast<float>(i) - x, static_cast<float>(j) - y) / r; if (d >= 1) return 0; const float k = ease((1 - d) / soft);
        switch (g_set.tool) {
        case Raise: return v * dt * k;
        case Lower: return -v * dt * k;
        case Smooth: { float s = 0; for (const int a : {1, 2, 4}) s += n[a] + n[-a] + n[a * w] + n[-a * w] + (a < 4 ? n[a * w + a] + n[a * w - a] + n[-a * w + a] + n[-a * w - a] : 0); g_levels = std::min(1.f, v * dt * 1.5f) * k; return (s / 20 - z) * g_levels; }
        case Flatten: { const float m = g_level - z; if ((g_set.flat == 1 && m < 0) || (g_set.flat == 2 && m > 0)) return 0; g_levels = std::min(1.f, v * dt * .6f) * k; return m * g_levels; }
        case Roughen: return bumps(static_cast<float>(i), static_cast<float>(j)) * v * dt * .5f * k;
        default: return 0;
        }
    });
    g_stony = false; g_levels = 0;
}
void ramp(const float* a, const float* b) // Slope: from the first point to the second, soft at both ends
{
    const float r = g_set.size, soft = std::max(.05f, g_set.soft), dx = b[0] - a[0], dy = b[1] - a[1], l2 = dx * dx + dy * dy; if (l2 < 1) return;
    over(std::min(a[0], b[0]) - r, std::min(a[1], b[1]) - r, std::max(a[0], b[0]) + r, std::max(a[1], b[1]) + r, [&](int i, int j, float z, const float*, int) -> float {
        const float t = std::clamp(((static_cast<float>(i) - a[0]) * dx + (static_cast<float>(j) - a[1]) * dy) / l2, 0.f, 1.f), d = std::hypot(static_cast<float>(i) - a[0] - dx * t, static_cast<float>(j) - a[1] - dy * t) / r; if (d >= 1) return 0;
        g_levels = ease((1 - d) / soft); return (a[2] + (b[2] - a[2]) * (t * .4f + ease(t) * .6f) - z) * g_levels;
    }); g_levels = 0;
}

#include "paint.inl"
#include "roads.inl"
#include "arches.inl"
#include "things.inl"
#include "skins.inl"
#include "theme.inl"
#include "sea.inl"
extern bool g_things_new;
#include "plants.inl"

// ---- back and forth: one step holds the land and the roads as they were ----
extern bool g_fog; extern std::atomic<bool> g_border; extern float g_border_km; std::string map_text();
struct Step { Stroke land; std::optional<Roads> roads; std::optional<std::vector<Thing>> things{}; std::optional<PaintStroke> paint{}; std::optional<SeaPlan> sea{}; std::optional<PlantFields> plants{}; std::optional<StoneStroke> stone{}; std::optional<Rock> rock{}; std::optional<SkinStroke> skins{}; };
std::optional<Roads> g_stroke_roads; std::optional<std::vector<Thing>> g_stroke_things; extern bool g_things_new; std::vector<Step> g_undo, g_redo; const bool g_steps_room = (g_undo.reserve(202), g_redo.reserve(202), true); /* a list that grows copies every step in it, and a big mountain is 36 MB: so they get all their room at once */
extern std::optional<StoneStroke> g_stroke_stone; extern std::optional<Rock> g_stroke_rock; void stone_fields(const StoneStroke& s); void rock_again(); // stones.inl
void touch_roads() { if (!g_stroke_roads) g_stroke_roads = g_roads; }
Roads* roads_before() { return g_stroke_roads ? &*g_stroke_roads : nullptr; }
void bridges_up(); void strips_back(); /* dug.inl */ void give_back(); void parts_again(); // points.inl
void lakes_fit(); void plants_drown(); void roads_rise(); void bridges_due(bool done); // way_ends.inl: the roads at the ends of the old bridges that were moved in this step
void end_stroke()
{
    bridges_due(true);     if (!g_stroke.empty()) forget_rock(g_stroke); if (g_stroke_roads) bridges_up(), strips_back(), give_back(); if (!g_stroke.empty()) parts_again(), lakes_fit(); if (g_stroke_sea) roads_rise(); uproot_end(); if (g_stroke_sea || !g_stroke.empty()) plants_drown(); if (g_stroke_roads || g_stroke_things) plants_make_way(); if (g_stroke_plants && g_stroke_plants->empty()) g_stroke_plants.reset(); if (g_stroke.empty() && !g_stroke_roads && !g_stroke_things && !g_stroke_paint && !g_stroke_sea && !g_stroke_plants && !g_stroke_stone && !g_stroke_rock && !g_stroke_skins) return;
    g_undo.push_back({std::move(g_stroke), std::move(g_stroke_roads), std::move(g_stroke_things), std::move(g_stroke_paint), std::move(g_stroke_sea), std::move(g_stroke_plants), std::move(g_stroke_stone), std::move(g_stroke_rock), std::move(g_stroke_skins)}); g_stroke_skins.reset(); g_stroke_stone.reset(); g_stroke_rock.reset(); g_stroke_sea.reset(); if (g_stroke_plants) count_plants(); g_stroke_plants.reset(); g_stroke_things.reset(); g_stroke_paint.reset(); g_stroke.clear(); g_stroke_roads.reset(); g_redo.clear(); if (g_undo.size() > 200) g_undo.erase(g_undo.begin());
    if (!g_unsaved) g_unsaved_since = now(); g_unsaved = true; ++g_edits; ++g_touched;
}
template <class M> void fields_swap(M& l, Fields& m) { std::vector<int64_t> all; all.reserve(l.size()); for (const auto& [k, f] : l) all.push_back(k); for (const int64_t k : all) { auto was = l.extract(k), is = m.extract(k); if (is.empty()) l.try_emplace(k); else l.insert(std::move(is)); m.insert(std::move(was)); } }
void land_swap(Stroke& l) { fields_swap(static_cast<std::unordered_map<int64_t, Field>&>(l), g_change); fields_swap(l.dug, g_dug); } // the land as it was and as it is change places, whole fields and not number by number: a big mountain is two thousand of them
bool step(std::vector<Step>& from, std::vector<Step>& to)
{
    if (from.empty()) return false;
    Step s = std::move(from.back()); from.pop_back(); if (s.roads) std::swap(*s.roads, g_roads); if (s.sea) std::swap(*s.sea, g_sea); if (s.things) { std::swap(*s.things, g_things); g_things_new = true; } if (s.skins) { for (auto& [n, k] : *s.skins) std::swap(g_skins[static_cast<size_t>(n)], k); skins_changed(); }
    land_swap(s.land); for (const auto& [k, f] : s.land) { const float x = static_cast<float>(static_cast<int>(k >> 32) * 64 + 32), y = static_cast<float>(static_cast<int>(static_cast<uint32_t>(k)) * 64 + 32); tiles_round(x, y, 34, wait_for); }
    if (s.paint) for (auto& [k, f] : *s.paint) { PaintField& c = g_paint.try_emplace(k).first->second; std::swap(c, f); } if (s.paint) paint_fields(*s.paint); if (s.stone) { for (auto& [k, f] : *s.stone) { StoneField& c = g_stone.try_emplace(k).first->second; std::swap(c, f); } stone_fields(*s.stone); } if (s.rock) { std::swap(*s.rock, g_rock); rock_again(); } if (s.plants) { for (auto& [k, l] : *s.plants) { std::swap(g_plants[k], l); plants_changed(k); } count_plants(); }
    to.push_back(std::move(s)); if (!g_unsaved) g_unsaved_since = now(); g_unsaved = true; ++g_edits; ++g_touched; return true;
}

// ---- saving: plan.json and terrain.bin, as FORMAT says ----
#include "steps.inl"
#include "stones.inl"
bool fit_now(); Field seen_field(int64_t k);
struct { std::wstring dir; uint32_t edits = 0; bool any = false; } g_disk; /* what the last save of this game wrote */ bool on_disk(); std::string g_saved_text; double g_save_kept = -1e12;
#include "saver.inl"
void keep_save(const std::wstring& dir); void tell(const std::string& t, double seconds); extern std::atomic<bool> g_open;
bool shut_near(int fi, int fj) // is any place of this field shut? Asking the 81 cells round it is a hundred times quicker than asking for its 4096 points
{
    const Island& i = g_isle; const int x = fi * 64 - i.x0, y = fj * 64 - i.y0; if (x < 0 || y < 0 || x + 64 > i.w || y + 64 > i.h) return true; if (!i.allow) return false;
    for (int b = (y - 2) / 4 - 1; b <= (y + 64) / 4 + 1; ++b) for (int a = (x - 2) / 4 - 1; a <= (x + 64) / 4 + 1; ++a) if (!i.allow[static_cast<size_t>(std::clamp(b, 0, i.ah - 1)) * static_cast<size_t>(i.aw) + static_cast<size_t>(std::clamp(a, 0, i.aw - 1))]) return true; return false;
}
struct SaveJob { std::wstring dir; std::string bin, own, dug, paint, plants, stone, skins, plan; StepTexts steps; bool keep = false, planted = false; }; // all of one save, with nothing in it that belongs to the editor
bool write_job(const SaveJob& s)
{
    for (size_t a = s.dir.find(L'\\', 3); a != std::wstring::npos; a = s.dir.find(L'\\', a + 1)) CreateDirectoryW(s.dir.substr(0, a).c_str(), nullptr);
    CreateDirectoryW(s.dir.c_str(), nullptr); const std::wstring d = s.dir + L"\\";
    if (!s.own.empty() && !write_all(d + L"own.new", s.own.data(), s.own.size())) return false;
    if (!s.dug.empty() && !write_all(d + L"dug.new", s.dug.data(), s.dug.size())) return false;
    if (!s.stone.empty() && !write_all(d + L"rock.new", s.stone.data(), s.stone.size())) return false;
    if (!s.skins.empty() && !write_all(d + L"skins.new", s.skins.data(), s.skins.size())) return false;
    if (s.planted && !write_all(d + L"plants.new", s.plants.data(), s.plants.size())) return false;
    if (!write_all(d + L"terrain.new", s.bin.data(), s.bin.size()) || !write_all(d + L"paint.new", s.paint.data(), s.paint.size()) || !write_all(d + L"plan.new", s.plan.data(), s.plan.size())) return false; // the last good save stays until both are written
    CopyFileW((d + L"terrain.bin").c_str(), (d + L"terrain.bak").c_str(), FALSE); CopyFileW((d + L"plan.json").c_str(), (d + L"plan.bak").c_str(), FALSE); CopyFileW((d + L"paint.bin").c_str(), (d + L"paint.bak").c_str(), FALSE);
    if (!s.own.empty()) { CopyFileW((d + L"own.bin").c_str(), (d + L"own.bak").c_str(), FALSE); if (!MoveFileExW((d + L"own.new").c_str(), (d + L"own.bin").c_str(), MOVEFILE_REPLACE_EXISTING)) return false; }
    if (!s.dug.empty()) { CopyFileW((d + L"dug.bin").c_str(), (d + L"dug.bak").c_str(), FALSE); if (!MoveFileExW((d + L"dug.new").c_str(), (d + L"dug.bin").c_str(), MOVEFILE_REPLACE_EXISTING)) return false; }
    if (!s.stone.empty()) { CopyFileW((d + L"rock.bin").c_str(), (d + L"rock.bak").c_str(), FALSE); if (!MoveFileExW((d + L"rock.new").c_str(), (d + L"rock.bin").c_str(), MOVEFILE_REPLACE_EXISTING)) return false; }
    if (!s.skins.empty()) { CopyFileW((d + L"skins.bin").c_str(), (d + L"skins.bak").c_str(), FALSE); if (!MoveFileExW((d + L"skins.new").c_str(), (d + L"skins.bin").c_str(), MOVEFILE_REPLACE_EXISTING)) return false; }
    if (s.planted) { CopyFileW((d + L"plants.bin").c_str(), (d + L"plants.bak").c_str(), FALSE); if (!MoveFileExW((d + L"plants.new").c_str(), (d + L"plants.bin").c_str(), MOVEFILE_REPLACE_EXISTING)) return false; }
    if (!MoveFileExW((d + L"terrain.new").c_str(), (d + L"terrain.bin").c_str(), MOVEFILE_REPLACE_EXISTING) || !MoveFileExW((d + L"paint.new").c_str(), (d + L"paint.bin").c_str(), MOVEFILE_REPLACE_EXISTING) || !MoveFileExW((d + L"plan.new").c_str(), (d + L"plan.json").c_str(), MOVEFILE_REPLACE_EXISTING)) return false;
    if (s.keep) keep_save(s.dir); write_steps(s.dir, mark_of({&s.plan, &s.bin, &s.paint}), s.steps); return true;
}
std::string over_text(); // lakes.inl
void gather(SaveJob& o) // the whole plan as it is now, in memory
{
    fit_now(); std::vector<int64_t> keys; for (const auto& [k, f] : g_change) if (g_fit.count(k) || std::any_of(f.begin(), f.end(), [](float v) { return v != 0; })) keys.push_back(k); for (const auto& [k, f] : g_fit) if (!g_change.count(k)) keys.push_back(k);
    std::sort(keys.begin(), keys.end()); std::string bin, list; char t[400]; bin.reserve(keys.size() * sizeof(Field)); /* all its room at once: grown bit by bit, a big mountain was copied three times */
    std::string own, owns; for (const int64_t k : keys) if (g_fit.count(k)) { Field f; const auto a = g_change.find(k); if (a != g_change.end()) f = a->second; else f.fill(0); own.append(reinterpret_cast<const char*>(f.data()), sizeof f); std::snprintf(t, sizeof t, "%s[%d, %d]", owns.empty() ? "" : ", ", static_cast<int>(k >> 32), static_cast<int>(static_cast<uint32_t>(k))); owns += t; }
    std::string dug, dugs; { std::vector<int64_t> l; for (const auto& [k, f] : g_dug) if (g_change.count(k) && std::any_of(f.begin(), f.end(), [](float v) { return v != 0; })) l.push_back(k); std::sort(l.begin(), l.end()); dug.reserve(l.size() * sizeof(Field)); for (const int64_t k : l) { dug.append(reinterpret_cast<const char*>(g_dug.at(k).data()), sizeof(Field)); std::snprintf(t, sizeof t, "%s[%d, %d]", dugs.empty() ? "" : ", ", static_cast<int>(k >> 32), static_cast<int>(static_cast<uint32_t>(k))); dugs += t; } } // what roads did to it
    for (const int64_t k : keys) { Field f = seen_field(k); const int fi = static_cast<int>(k >> 32), fj = static_cast<int>(static_cast<uint32_t>(k)); if (shut_near(fi, fj)) for (int j = 0; j < 64; ++j) for (int i = 0; i < 64; ++i) if (allow_at(fi * 64 + i, fj * 64 + j) == 0) f[static_cast<size_t>(j * 64 + i)] = 0;
        bin.append(reinterpret_cast<const char*>(f.data()), sizeof f); std::snprintf(t, sizeof t, "%s[%d, %d]", list.empty() ? "" : ", ", fi, fj); list += t; }
    SYSTEMTIME s; GetSystemTime(&s); std::string j = "{\n  \"format\": \"island-edit\", \"version\": 1, \"stand\": 3, "; std::snprintf(t, sizeof t, "\"saved\": \"%04d-%02d-%02dT%02d:%02d:%02d+00:00\",\n", s.wYear, s.wMonth, s.wDay, s.wHour, s.wMinute, s.wSecond); j += t;
    std::snprintf(t, sizeof t, "  \"base\": {\"name\": \"%s\", \"grid\": \"%s\", \"crc32\": \"%s\", \"window\": [%d, %d, %d, %d]},\n", g_isle.base.c_str(), g_isle.grid.c_str(), g_isle.crc.c_str(), g_isle.x0, g_isle.y0, g_isle.x0 + g_isle.w, g_isle.y0 + g_isle.h); j += t;
    std::string colours, grown, stones; const std::string paint_ = paint_text(&colours), plants_ = plants_text(&grown), rock_ = rock_text(&stones), skins_ = skins_text(&o.skins); o.planted = !plants_.empty(); j += "  \"terrain\": {\"file\": \"terrain.bin\", \"fields\": [" + list + "]},\n" + (own.empty() ? std::string() : "  \"own\": {\"file\": \"own.bin\", \"mark\": \"" + std::to_string(mark_of({&own})) + "\", \"fields\": [" + owns + "]},\n") + (dug.empty() ? std::string() : "  \"dug\": {\"file\": \"dug.bin\", \"mark\": \"" + std::to_string(mark_of({&dug})) + "\", \"fields\": [" + dugs + "]},\n") + "  \"paint\": " + paint_ + ",\n  \"roads\": " + roads_text() + (mouths_text().empty() ? std::string() : ",\n  \"mouths\": [" + mouths_text() + "]") + ",\n  \"things\": " + things_text() + (skins_.empty() ? std::string() : ",\n  \"skins\": " + skins_) + (plants_.empty() ? std::string() : ",\n  \"plants\": " + plants_) + ",\n  \"theme\": " + theme_text() + (g_sea.any ? ",\n  \"sea\": " + sea_text() + (over_text().empty() ? std::string() : ",\n  \"over\": [" + over_text() + "]") : std::string()) + (rock_.empty() ? std::string() : ",\n  \"rock\": " + rock_) + ",\n  \"map\": " + map_text() + ",\n  \"islands\": []\n}\n";
    o.dir = g_isle.edits; o.bin = std::move(bin); o.own = std::move(own); o.dug = std::move(dug); o.paint = std::move(colours); o.plants = std::move(grown); o.stone = std::move(stones); o.plan = std::move(j); o.steps = steps_now(); if (now() - g_save_kept > 600000) { o.keep = true; g_save_kept = now(); }
    log("[Sculptor] saved: %zu fields, %zu roads, %zu things", keys.size(), g_roads.ways.size(), g_things.size()); if (g_plants_n) log("[Sculptor] saved: %zu plants of %zu kinds", g_plants_n, g_plant_kinds.size());
}
void saved_now() { char t[60]; SYSTEMTIME l; GetLocalTime(&l); std::snprintf(t, sizeof t, "Saved %02d:%02d", l.wHour, l.wMinute); g_saved_text = t; g_unsaved = false; g_disk.dir = g_isle.edits; g_disk.edits = g_edits; g_disk.any = true; }
bool save() // now, and it is on the disk afterwards
{
    forest_rest(); save_wait(); Saver.failed = false; SaveJob s; gather(s); if (!write_job(s)) return false; saved_now(); return true;
}
void save_behind() // the same, while the picture goes on. When it could not be written, saver_tick says so and the work counts as not saved
{
    forest_rest(); auto s = std::make_shared<SaveJob>(); const double t0 = now(); gather(*s); saved_now(); behind([s] { return write_job(*s); }); if (const double t = now() - t0; t > 30) log("[Sculptor] gathering what is to be saved took %.0f ms", t);
}
bool on_disk() { return !g_unsaved && !Saver.failed && g_disk.any && g_disk.edits == g_edits && g_disk.dir == g_isle.edits && (Saver.busy || GetFileAttributesW((g_isle.edits + L"\\plan.json").c_str()) != INVALID_FILE_ATTRIBUTES); } // or on its way there: the very same work lies there already: closing the editor saves, and the build right after it must not write all of it a second time (a stop of 50 ms, half of it for nothing)
void all_plants_new();
void skins_built(const J& q, const std::wstring& dir); void skins_reset(); // skins_view.inl
void read_built(bool ground = true, bool plants = true) // what is built into the map already: copies of the plan and its numbers in <world>\\built. Both at once, or only the ground, or only the plants (taken.inl)
{
    if (plants) { all_plants_new(); g_built_plants.clear(); g_built_kinds.clear(); } if (ground) { g_built.clear(); g_built_paint.clear(); g_rock_built = {}; g_built_stone.clear(); read_ground_look(); } std::string j, b, c; if (g_isle.built.empty() || !read_all(g_isle.built + L"\\plan.json", j)) return; Reader r{j}; const J plan = r.read(); if (r.bad || plan["format"].s != "island-edit") { log("[Sculptor] the plan of what is built cannot be read"); return; }
    if (ground) {
    const auto keys = [](const J& l) { std::vector<int64_t> o; for (const J& f : l.a) if (f.a.size() == 2) o.push_back(key(f.a[0].i(), f.a[1].i())); return o; }; const std::vector<int64_t> land = keys(plan["terrain"]["fields"]), paint = keys(plan["paint"]["fields"]);
    if (read_all(g_isle.built + L"\\terrain.bin", b) && b.size() == land.size() * sizeof(Field)) for (size_t i = 0; i < land.size(); ++i) std::memcpy(g_built[land[i]].data(), b.data() + i * sizeof(Field), sizeof(Field)); else if (!land.empty()) log("[Sculptor] the land that is built cannot be read");
    if (!paint.empty() && read_all(g_isle.built + L"\\paint.bin", c) && c.size() == paint.size() * sizeof(PaintField)) for (size_t i = 0; i < paint.size(); ++i) std::memcpy(g_built_paint[paint[i]].data(), c.data() + i * sizeof(PaintField), sizeof(PaintField));
    if (!read_rock(plan["rock"], g_isle.built, g_rock_built, g_built_stone)) log("[Sculptor] the painted rock that is built cannot be read"); loose_rock(); skins_built(plan["skins"], g_isle.built); }
    if (plants) { if (!read_plants(plan["plants"], g_isle.built, g_built_plants, g_built_kinds)) { g_built_plants.clear(); log("[Sculptor] the plants that are built cannot be read"); } all_plants_new(); } if (ground) log("[Sculptor] built already: %zu fields of land, %zu of paint", g_built.size(), g_built_paint.size());
}
int g_scooter = -1; // cars.inl tells what it means
bool load() // true also when there is nothing to load yet
{
    save_wait();     std::string j, b; std::wstring from = g_isle.edits; if (!read_all(from + L"\\plan.json", j)) { // the work is gone, but the map was built once: that is what one goes on with. Without it all that is built would count as taken away again, and one would stand on land that cannot be seen
        from = g_isle.built; if (from.empty() || !read_all(from + L"\\plan.json", j)) { g_rock = {g_ground_look.known, Rock{}.steep, kFirstStone}; return true; } /* a new map: steep land is rock from the start */ log("[Sculptor] there is no saved work: going on from what was built last"); }
    if (!read_all(from + L"\\terrain.bin", b)) return false;
    Reader r{j}; const J plan = r.read(); if (r.bad || plan["format"].s != "island-edit" || plan["version"].i() != 1 || !read_roads(plan["roads"]) || !read_things(plan["things"])) return false; load_skins(plan["skins"], from); read_theme(plan["theme"]); read_sea(plan["sea"]); if (!read_rock(plan["rock"], from, g_rock, g_stone)) return false; loose_rock(); g_fog = plan["map"]["map_fog"].k == 't'; /* plans from before 0.9 said "fog": true without anybody asking for it */ g_scooter = plan["map"]["scooter"].k == 't' ? 1 : plan["map"]["scooter"].k == 'f' ? 0 : -1; g_border = plan["map"]["border"].k == 't'; g_border_km = std::clamp(plan["map"]["border_km"].f(24), 8.f, 40.f);
    std::vector<int64_t> keys; for (const J& f : plan["terrain"]["fields"].a) { if (f.a.size() != 2) return false; keys.push_back(key(f.a[0].i(), f.a[1].i())); }
    if (b.size() != keys.size() * sizeof(Field)) return false;
    for (size_t i = 0; i < keys.size(); ++i) std::memcpy(g_change[keys[i]].data(), b.data() + i * sizeof(Field), sizeof(Field));
    if (const J& q = plan["own"]; !q["fields"].a.empty()) { std::string c; if (read_all(from + L"\\own.bin", c) && c.size() == q["fields"].a.size() * sizeof(Field) && std::to_string(mark_of({&c})) == q["mark"].s) { size_t i = 0; for (const J& f : q["fields"].a) { if (f.a.size() == 2) std::memcpy(g_change[key(f.a[0].i(), f.a[1].i())].data(), c.data() + i * sizeof(Field), sizeof(Field)); ++i; } } else log("[Sculptor] the user's own land under the houses cannot be read: what one sees counts as it"); } // see fitted.inl
    g_dug.clear(); if (const J& q = plan["dug"]; !q["fields"].a.empty()) { std::string c; if (read_all(from + L"\\dug.bin", c) && c.size() == q["fields"].a.size() * sizeof(Field) && std::to_string(mark_of({&c})) == q["mark"].s) { size_t i = 0; for (const J& f : q["fields"].a) { if (f.a.size() == 2) std::memcpy(g_dug[key(f.a[0].i(), f.a[1].i())].data(), c.data() + i * sizeof(Field), sizeof(Field)); ++i; } } else { for (Way& w : g_roads.ways) w.told = false; log("[Sculptor] what the roads did to the land cannot be read: it counts as the land's own"); } } // see dug.inl
    if (const J& q = plan["paint"]; !q["fields"].a.empty()) { std::string c; std::vector<int64_t> of; for (const J& f : q["fields"].a) { if (f.a.size() != 2) return false; of.push_back(key(f.a[0].i(), f.a[1].i())); } if (!read_all(from + L"\\paint.bin", c) || c.size() != of.size() * sizeof(PaintField)) return false; for (size_t i = 0; i < of.size(); ++i) std::memcpy(g_paint[of[i]].data(), c.data() + i * sizeof(PaintField), sizeof(PaintField)); }
    if (!read_plants(plan["plants"], from, g_plants, g_plant_kinds)) return false; count_plants(); all_plants_new();
    for (Way& w : g_roads.ways) if (w.look.sits == AsBridge && !w.parts.empty()) find_parts(w); // plans from before 2026-12-29: a bridge was cut into bits wherever it touched the land
    { std::string c; read_all(from + L"\\paint.bin", c); read_steps(mark_of({&j, &b, &c})); }
    log("[Sculptor] loaded: %zu fields, %zu roads, %zu things", keys.size(), g_roads.ways.size(), g_things.size()); if (const size_t n = corners_fit()) log("[Sculptor] the land follows %zu ends of roads round their corners now", n); if (g_plants_n) log("[Sculptor] loaded: %zu plants of %zu kinds", g_plants_n, g_plant_kinds.size()); if (plan["stand"].i() < 3) if (const size_t n = stand_right()) log("[Sculptor] %zu buildings of this older plan stood too high or too low and stand on the ground now", n); if (plan["stand"].i() < 2) if (const size_t n = stand_deeper()) log("[Sculptor] %zu things stood too high in this older plan and stand on the ground now", n); return true;
}

// ---- the window that takes mouse and keys ----
enum class Did { Move, LeftDown, LeftUp, RightDown, RightUp, MiddleDown, Wheel, KeyDown, KeyUp, Lost };
struct Event { Did what; int x, y, v; bool ctrl, shift, alt = false; };
bool playing() { static const bool yes = GetEnvironmentVariableW(L"ATLASVI_PLAY", nullptr, 0) != 0; return yes; } // somebody only plays on the map (AtlasVI Travel): no editor, no noclip, no line on the screen, and nothing of the builder's own settings
std::mutex g_events_lock; std::vector<Event> g_events; std::atomic<bool> g_open{false}, g_note{false}, g_toggle{false}, g_looking{false}; std::atomic<int> g_client_w{0}, g_client_h{0}, g_over{0}; /* a page of ours over the game's pause menu: 1 Keybinds, 2 Quit */ HWND g_window = nullptr;
bool g_ctrl = false, g_shift = false, g_alt = false; // as our own window heard it
void did(Did what, int x, int y, int v) { const bool c = g_ctrl, s = g_shift, l = g_alt; std::lock_guard g(g_events_lock); if (!g_events.empty() && what == Did::Move && g_events.back().what == Did::Move && !g_looking) g_events.pop_back(); if (g_events.size() < 4000) g_events.push_back({what, x, y, v, c, s, l}); }
// Looking round: the pointer is put back to where it was now and then, else it would leave the window. A move that was on its way just then still comes with a place near the old one: counted from the new place it would
// throw the view round by a third of a circle (seen when the game had to stop for a moment, 2026-12-31)
struct Around { POINT last{}, anchor{}, from{}; DWORD at = 0; bool back = false; } g_look; // back: put back, and nothing has come from there yet; from: the last place before that, at: when
POINT look_by(Around& l, int x, int y, DWORD when) // how far the hand went
{
    if (l.back) { const auto far_ = [&](const POINT& p) { return std::abs(x - p.x) + std::abs(y - p.y); }; if (static_cast<int>(when - l.at) <= 16 && far_(l.from) < far_(l.anchor)) { const POINT o{x - l.from.x, y - l.from.y}; l.from = {x, y}; return o; } l.back = false; l.last = l.anchor; }
    const POINT o{x - l.last.x, y - l.last.y}; l.last = {x, y}; return o;
}
void look_back(Around& l, int x, int y, DWORD when) { l.from = {x, y}; l.at = when; l.back = true; }
bool aside_key(int vk); void aside_begin(int vk); // aside.inl
std::atomic<bool> g_only_poked{false}; // test games: only the pretend mouse counts, not the real one that happens to lie there
LRESULT CALLBACK window_proc(HWND w, UINT m, WPARAM a, LPARAM b)
{
    if (g_only_poked && m == WM_MOUSEMOVE && !(a & 0x8000)) return 0;
    const int x = static_cast<short>(LOWORD(b)), y = static_cast<short>(HIWORD(b)); const auto with = [&](bool on) { if (a == VK_CONTROL) g_ctrl = on; if (a == VK_SHIFT) g_shift = on; if (a == VK_MENU) g_alt = on; };
    switch (m) {
    case WM_MOUSEMOVE:
        if (g_looking) { const POINT q = look_by(g_look, x, y, static_cast<DWORD>(GetMessageTime())); if (q.x || q.y) did(Did::Move, q.x, q.y, 1); if (GetForegroundWindow() == w && !g_look.back && (std::abs(x - g_look.anchor.x) > 200 || std::abs(y - g_look.anchor.y) > 200)) { POINT p = g_look.anchor; ClientToScreen(w, &p); if (SetCursorPos(p.x, p.y)) look_back(g_look, x, y, GetTickCount()); } }
        else did(Did::Move, x, y, 0);
        return 0;
    case WM_LBUTTONDOWN: SetCapture(w); did(Did::LeftDown, x, y, 0); return 0;
    case WM_LBUTTONUP: if (!g_looking) ReleaseCapture(); did(Did::LeftUp, x, y, 0); return 0;
    case WM_RBUTTONDOWN: SetCapture(w); g_look = {}; g_look.last = g_look.anchor = {x, y}; g_looking = true; SetCursor(nullptr); did(Did::RightDown, x, y, 0); return 0;
    case WM_RBUTTONUP: if (g_looking) { g_looking = false; ReleaseCapture(); if (GetForegroundWindow() == w) { POINT p = g_look.anchor; ClientToScreen(w, &p); SetCursorPos(p.x, p.y); } did(Did::RightUp, x, y, 0); } return 0;
    case WM_MBUTTONDOWN: did(Did::MiddleDown, x, y, 0); return 0; case WM_MBUTTONUP: return 0;
    case WM_MOUSEWHEEL: did(Did::Wheel, 0, 0, static_cast<short>(HIWORD(a)) / WHEEL_DELTA); return 0;
    case WM_KEYDOWN: if (!(b & (1 << 30)) && aside_key(static_cast<int>(a))) { aside_begin(static_cast<int>(a)); return 0; } with(true); if (!(b & (1 << 30))) did(Did::KeyDown, 0, 0, static_cast<int>(a)); return 0;
    case WM_KEYUP: with(false); did(Did::KeyUp, 0, 0, static_cast<int>(a)); return 0;
    case WM_SYSKEYDOWN: if (!(b & (1 << 30)) && !(b & (1 << 29)) && aside_key(static_cast<int>(a))) { aside_begin(static_cast<int>(a)); return 0; } if (a == VK_F4 && (b & (1 << 29))) break; with(true); if (!(b & (1 << 30))) did(Did::KeyDown, 0, 0, static_cast<int>(a)); return 0; // the same keys while Alt is held, so that one can still fly
    case WM_SYSKEYUP: with(false); did(Did::KeyUp, 0, 0, static_cast<int>(a)); return 0;
    case WM_SYSCHAR: return 0; case WM_SYSCOMMAND: if ((a & 0xFFF0) == SC_KEYMENU) return 0; break; // no beep, no window menu
    case WM_SETCURSOR: if (g_looking) { SetCursor(nullptr); return TRUE; } break;
    case WM_KILLFOCUS: g_looking = g_ctrl = g_shift = g_alt = false; did(Did::Lost, 0, 0, 0); return 0;
    case WM_CLOSE: if (g_open) g_toggle = true; else if (g_over) did(Did::KeyDown, 0, 0, VK_ESCAPE); return 0; // Alt+F4 here closes the editor, never the game
    default: break;
    }
    return DefWindowProcW(w, m, a, b);
}
HWND game_window()
{
    struct S { HWND best; long size; } s{nullptr, 0};
    EnumWindows([](HWND w, LPARAM p) -> BOOL { S& q = *reinterpret_cast<S*>(p); DWORD id = 0; GetWindowThreadProcessId(w, &id); RECT r; if (id == GetCurrentProcessId() && w != g_window && IsWindowVisible(w) && !GetWindow(w, GW_OWNER) && GetClientRect(w, &r) && r.right * r.bottom > q.size) q = {w, r.right * r.bottom}; return TRUE; }, reinterpret_cast<LPARAM>(&s));
    return s.best;
}
std::atomic<int> g_close_key{'B'};
#include "front.inl"
bool bound_or_asked(int vk); // keys_test.inl knows it too: one of the editor's own keybinds, or a line of the page Keybinds waits for its key
#include "aside.inl"
DWORD WINAPI window_thread(void*)
{
    WNDCLASSW c{}; c.lpfnWndProc = window_proc; c.hInstance = GetModuleHandleW(nullptr); c.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512)); c.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)); c.lpszClassName = L"IslandSculptorInput"; RegisterClassW(&c);
    g_window = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_TOPMOST, c.lpszClassName, L"Island editor", WS_POPUP, 0, 0, 100, 100, nullptr, nullptr, c.hInstance, nullptr);
    if (!g_window) return 1;
    SetLayeredWindowAttributes(g_window, 0, 1, LWA_ALPHA); SetTimer(g_window, 1, 50, nullptr); bool shown = false; HWND game = nullptr; MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) {
        if (m.message != WM_TIMER) { TranslateMessage(&m); DispatchMessageW(&m); continue; }
        if (g_aside) { if (!game || !IsWindow(game)) game = game_window(); if (g_open && !g_over && !aside_over(game)) { shown = false; continue; } g_aside = 0; if (g_open) log("[Sculptor] back in the editor"); }
        front_free(); if (!g_open && !g_over) { if (shown) { shown = false; const bool front = GetForegroundWindow() == g_window; ShowWindow(g_window, SW_HIDE); if (front && game) SetForegroundWindow(game); } game = nullptr; continue; }
        if (!game || !IsWindow(game)) game = game_window();
        if (!game) continue;
        const HWND front = GetForegroundWindow(); RECT r; GetClientRect(game, &r); POINT p{0, 0}; ClientToScreen(game, &p); g_client_w = r.right; g_client_h = r.bottom;
        if (front == game || front == g_window) { SetWindowPos(g_window, HWND_TOPMOST, p.x, p.y, r.right, r.bottom, SWP_SHOWWINDOW | SWP_NOACTIVATE); shown = true; if (front == game) SetForegroundWindow(g_window); }
        else if (shown) { ShowWindow(g_window, SW_HIDE); shown = false; } // another program is in front: out of its way, back when the game is
    }
    return 0;
}

#include "start.inl"

// ---- the picture: plain shapes, written by the tick, drawn by the overlay ----
struct Colour { float r, g, b, a; };
// The colours of the menus: the same three sets as in the launcher (launcher\Window.cs, Dress), and one choice for both, the line colors= in the settings file. The accent is kept for the tool in the hand, what is switched on and
// the one button that matters; tide is the quiet one, for what is only set. What is drawn on the land itself looks the same in every set, so that teal is always yes and red is always no
struct Dress { const char* name; Colour panel, field, near_, row, accent, tide, text, dim, faint, red, ink; };
constexpr Dress kDress[] = {
    {"Lagoon", {.045f, .085f, .11f, .94f}, {.15f, .23f, .27f, 1}, {.20f, .30f, .34f, 1}, {.09f, .15f, .18f, 1}, {.13f, .74f, .70f, 1}, {.29f, .47f, .49f, 1}, {.98f, .94f, .85f, 1}, {.62f, .70f, .71f, 1}, {.42f, .50f, .52f, 1}, {1, .48f, .38f, 1}, {.02f, .10f, .11f, 1}},
    {"Sunset", {.11f, .055f, .16f, .94f}, {.28f, .165f, .36f, 1}, {.36f, .22f, .45f, 1}, {.20f, .115f, .27f, 1}, {1, .57f, .36f, 1}, {.62f, .42f, .40f, 1}, {1, .965f, .925f, 1}, {.80f, .71f, .84f, 1}, {.57f, .48f, .63f, 1}, {1, .43f, .47f, 1}, {.19f, .06f, .08f, 1}},
    {"Neon night", {.027f, .05f, .13f, .94f}, {.105f, .19f, .35f, 1}, {.15f, .25f, .45f, 1}, {.067f, .125f, .26f, 1}, {1, .42f, .72f, 1}, {.58f, .36f, .52f, 1}, {.95f, .98f, 1, 1}, {.635f, .74f, .855f, 1}, {.42f, .52f, .65f, 1}, {1, .52f, .40f, 1}, {.19f, .024f, .13f, 1}}};
constexpr int Dresses = static_cast<int>(std::size(kDress)); constexpr float kBar = 46; constexpr Colour kMark = kDress[0].accent, kWrong = kDress[0].red; // on the land
int g_dress = 0; Colour kPanel = kDress[0].panel, kField = kDress[0].field, kFieldNear = kDress[0].near_, kRow = kDress[0].row, kAccent = kDress[0].accent, kTide = kDress[0].tide, kText = kDress[0].text, kDim = kDress[0].dim, kFaint = kDress[0].faint, kRed = kDress[0].red, kInk = kDress[0].ink;
void wear(int i) { g_dress = std::clamp(i, 0, Dresses - 1); const Dress& d = kDress[g_dress]; kPanel = d.panel; kField = d.field; kFieldNear = d.near_; kRow = d.row; kAccent = d.accent; kTide = d.tide; kText = d.text; kDim = d.dim; kFaint = d.faint; kRed = d.red; kInk = d.ink; }
struct Shape { char kind; float a, b, c, d, round, thick; Colour col; std::string text; int weight, align; };
std::vector<Shape> g_make, g_shown; std::mutex g_shown_lock; std::atomic<double> g_ticked{0}; std::atomic<float> g_view_w{0}, g_view_h{0};
struct Hit { float x, y, w, h; int id; }; std::vector<Hit> g_hits;
void box(float x, float y, float w, float h, Colour c, float round = 8) { g_make.push_back({'r', x, y, w, h, round, 0, c, {}, 0, 0}); }
void frame(float x, float y, float w, float h, Colour c, float round = 8, float thick = 2) { g_make.push_back({'o', x, y, w, h, round, thick, c, {}, 0, 0}); }
void line(float x, float y, float u, float v, Colour c, float thick = 2) { g_make.push_back({'l', x, y, u, v, 0, thick, c, {}, 0, 0}); }
void words(float x, float y, std::string t, float size, Colour c = kText, int weight = VISE_TEXT_WEIGHT_REGULAR, int align = VISE_TEXT_ALIGN_LEFT) { g_make.push_back({'t', x, y, size, 0, 0, 0, c, std::move(t), weight, align}); }
float g_cut[4]{}; bool g_cut_on = false; // the part of the screen that is let through just now
void show_picture(const vise_draw_api_v1* d, const Shape& q); void show_card(const vise_draw_api_v1* d, const Shape& q); void show_logo(const vise_draw_api_v1* d, const Shape& q); void show_sea(const vise_draw_api_v1* d, const Shape& q);
void pause_picture(); void fault_said(uint32_t code); SRWLOCK g_frame = SRWLOCK_INIT; bool g_framing = false; // a tick and a page over the pause menu never work at the same time
void frame_takes() { AcquireSRWLockExclusive(&g_frame); g_framing = true; }
void frame_ends() { if (g_framing) { g_framing = false; ReleaseSRWLockExclusive(&g_frame); } }
void pause_safe() { if (!TryAcquireSRWLockExclusive(&g_frame)) return; __try { pause_picture(); } __except (EXCEPTION_EXECUTE_HANDLER) { fault_said(GetExceptionCode()); g_over = 0; } ReleaseSRWLockExclusive(&g_frame); }
void aside_line(const vise_draw_api_v1* d) // our menus are gone while the port's own menu is open; this small line says how one comes back
{
    const float s = std::max(.6f, d->viewport_height / 1080), w = 470 * s, h = 30 * s, x = (d->viewport_width - w) / 2, y = d->viewport_height - 44 * s; const std::string_view t = "AtlasVI is waiting. Close this menu and you are back in the editor."; const float size_ = 14 * s; d->draw_rect(d->ctx, x, y, w, h, kPanel.r, kPanel.g, kPanel.b, .8f, 10 * s);
    if (d->size >= offsetof(vise_draw_api_v1, measure_text_px) + sizeof(void*)) d->draw_text_px(d->ctx, x + w / 2, y + 7 * s - .09f * size_, {t.data(), t.size()}, size_ * 1.18f, VISE_TEXT_WEIGHT_REGULAR, kText.r, kText.g, kText.b, 1, VISE_TEXT_ALIGN_CENTER); else d->draw_text(d->ctx, x + w / 2, y + 7 * s, {t.data(), t.size()}, size_ / 16, kText.r, kText.g, kText.b, 1, VISE_TEXT_ALIGN_CENTER);
}
void VISE_CALL draw(void*, const vise_draw_api_v1* d)
{
    g_view_w = d->viewport_width; g_view_h = d->viewport_height; if (g_over) pause_safe(); if (!g_open && !g_note && !g_over) return; if (g_open && g_aside && !g_over) { if (g_aside == 2) aside_line(d); return; }
    if (!g_open && !g_over && now() - g_ticked > 400) return; // the game stands still: its own menu or map is open, and our line would lie on it
    static std::vector<Shape> s; { std::lock_guard g(g_shown_lock); s = g_shown; }
    const bool px = d->size >= offsetof(vise_draw_api_v1, measure_text_px) + sizeof(void*);
    for (const Shape& q : s) {
        const Colour& c = q.col;
        if (q.kind == 'r') d->draw_rect(d->ctx, q.a, q.b, q.c, q.d, c.r, c.g, c.b, c.a, q.round);
        else if (q.kind == 'o') d->draw_rect_outline(d->ctx, q.a, q.b, q.c, q.d, c.r, c.g, c.b, c.a, q.round, q.thick);
        else if (q.kind == 'l') d->draw_line(d->ctx, q.a, q.b, q.c, q.d, c.r, c.g, c.b, c.a, q.thick);
        else if (q.kind == 'p') show_picture(d, q); else if (q.kind == 'k') show_card(d, q); else if (q.kind == 'i') show_logo(d, q); else if (q.kind == 'm') show_sea(d, q); else if (q.kind == 'c' || q.kind == 'C') { if (d->size >= offsetof(vise_draw_api_v1, pop_clip_rect) + sizeof(void*)) { g_cut_on = q.kind == 'c'; if (g_cut_on) { g_cut[0] = q.a; g_cut[1] = q.b; g_cut[2] = q.c; g_cut[3] = q.d; d->push_clip_rect(d->ctx, q.a, q.b, q.c, q.d); } else d->pop_clip_rect(d->ctx); } }
        else if (px) /* its letters come out a sixth smaller than their size says: seen in the game, 2560 and 3840 wide */ d->draw_text_px(d->ctx, q.a, q.b - .09f * q.c, {q.text.data(), q.text.size()}, q.c * 1.18f, q.weight, c.r, c.g, c.b, c.a, q.align);
        else d->draw_text(d->ctx, q.a, q.b, {q.text.data(), q.text.size()}, q.c / 16, c.r, c.g, c.b, c.a, q.align);
    }
}

// ---- the game's own calls ----
struct Call {
    vise_native_ctx_v1 c{}; Call() { c.size = sizeof c; }
    Call& u(uint64_t v) { c.args[c.arg_count++] = v; return *this; }
    Call& f(float v) { uint32_t b; std::memcpy(&b, &v, 4); return u(b); }
    Call& v(float x, float y, float z) { uint32_t a, b; std::memcpy(&a, &x, 4); std::memcpy(&b, &y, 4); return u(a | static_cast<uint64_t>(b) << 32).f(z); }
    bool go(uint64_t hash) { return g_host->invoke_native(g_host->ctx, hash, &c) == VISE_OK; }
    float out(int slot, int half = 0) const { const uint32_t b = static_cast<uint32_t>(c.returns[slot] >> (32 * half)); float v; std::memcpy(&v, &b, 4); return v; }
};
float g_wide_sight = 5; /* at most, see sight.inl */ bool g_bare = false; /* only for pictures: the editor draws nothing of its own */ constexpr uint64_t kSight = 0x903D65451CCA559A, kCreateCam = 0xD81D29F467466460, kDestroyCam = 0x2802AEBAB1981F49, kCamActive = 0x9EC7FF3778D6A435, kRenderCams = 0x1B6BD1B0CCD7EE98, kCamCoord = 0x611B6219061182BE, kCamRot = 0xF52878E69C20597E, kSeenCoord = 0x13D4BE90ACAD1FDA, kSeenRot = 0x7A22D9359FD97A42,
    kPed = 0x6471F11FF69D8A77, kFreeze = 0x294E68AB82610485, kFocus = 0x99BABF1DDA091077, kNoFocus = 0x1B6C104179335083,
    kPlace = 0x53E25C7ADC65CCAE, kWhere = 0x6C660BB25792A0F9, kVisible = 0x37B27ED0E86B4B03, kSolid = 0xF6BAC47309907DF6, kSafe = 0x3BD903475A3C78C9, kSolidThere = 0xAD4630A3414E9FF6, kAskSolid = 0x9D5FCC36F5C8DF0E, kInCar = 0xE2DA35F466854298;
uint32_t joaat(const char* s) { uint32_t h = 0; for (; *s; ++s) { h += static_cast<uint8_t>(*s >= 'A' && *s <= 'Z' ? *s + 32 : *s); h += h << 10; h ^= h >> 6; } h += h << 3; h ^= h >> 11; return h + (h << 15); }

// ---- the editor ----
constexpr float kPi = 3.14159265f, kLens = 55.f * kPi / 180;
struct OpenPart { int is = 0; unsigned on = 1; OpenPart(int v = 0) { *this = v; } OpenPart& operator=(int v) { is = v; on = v < 0 ? 0 : 1u << v; return *this; } operator int() const { return is; } bool has(int v) const { return on >> v & 1; } void turn(int v) { *this = has(v) ? -1 : v; } }; // the part that is open on the page Settings or Player (-1: none). Its lines show below all headings, so no heading ever moves; another heading takes its place
struct {
    float x = 0, y = 0, z = 0, turn = 0, tilt = -.5f; uint32_t cam = 0; uint64_t ped[2]{}; bool held[256]{}; float mx = -1, my = -1; // the camera; what is held; the mouse, in points of the picture
    bool pressing = false, painting = false, release = false, hit = false; int drag = 0, over_ = 0; float at[3]{}, from[3]{}; bool has_from = false, settings = false, player = false, hints = false, shut = false; /* no menu open, no tool in the hand; "settings" is on then too, so nothing works on the land */ float looked = 0, hour = 12; double turn_from = 0, rise_from = 0; int rise_key = 0, rise_way = 0; /* the key that raises or lowers a thing of the Library, while it is held */ OpenPart tab, tab_ = 8; /* of this page, and of the other one (Settings, Player) */ std::string say; double say_until = 0; Colour say_colour = kText;
} E;
void say(std::string t, Colour c = kText, double seconds = 3) { E.say = std::move(t); E.say_until = now() + seconds * 1000; E.say_colour = c; }
void forward(float* o) { o[0] = -std::sin(E.turn) * std::cos(E.tilt); o[1] = std::cos(E.turn) * std::cos(E.tilt); o[2] = std::sin(E.tilt); }
struct View { float x, y, z, turn, tilt; }; View g_views[2]{}; uint32_t g_views_cam = 0; // the camera of the last two pictures, the older one first
bool on_screen(float x, float y, float z, float* sx, float* sy)
{
    float f[3]; forward(f); const float rx = std::cos(E.turn), ry = std::sin(E.turn), ux = ry * f[2], uy = -rx * f[2], uz = rx * f[1] - ry * f[0], dx = x - E.x, dy = y - E.y, dz = z - E.z; // right = (rx, ry, 0), up = right x forward
    const float depth = dx * f[0] + dy * f[1] + dz * f[2]; if (depth < .5f) return false;
    const float k = g_view_h / 2 / std::tan(kLens / 2) / depth; *sx = g_view_w / 2 + (dx * rx + dy * ry) * k; *sy = g_view_h / 2 - (dx * ux + dy * uy + dz * uz) * k; return true;
}
// while a stroke is being made the mouse points at the ground as it was before it: else a growing hill would pull the brush towards the camera
float before(float x, float y)
{
    if (g_stroke.empty()) return height(x, y);
    const auto was = [](int i, int j) { const auto f = g_stroke.find(key(down(i), down(j))); return base_at(i, j) + (f == g_stroke.end() ? change_at(i, j) : f->second[static_cast<size_t>((j & 63) * 64 + (i & 63))]); };
    const float a = std::floor(x), b = std::floor(y), u = x - a, v = y - b; const int i = static_cast<int>(a), j = static_cast<int>(b); return (was(i, j) * (1 - u) + was(i + 1, j) * u) * (1 - v) + (was(i, j + 1) * (1 - u) + was(i + 1, j + 1) * u) * v;
}
extern bool g_on_water;
bool ground_under(float sx, float sy, float* o, float lift = 0) // lift: the place whose air so high over the land is under the mouse, for what floats there
{
    if (lift < .5f || E.z <= before(E.x, E.y) + lift + 1) lift = 0; 
    float f[3]; forward(f); const float k = std::tan(kLens / 2) / (g_view_h / 2), a = (sx - g_view_w / 2) * k, b = (g_view_h / 2 - sy) * k, rx = std::cos(E.turn), ry = std::sin(E.turn), ux = ry * f[2], uy = -rx * f[2], uz = rx * f[1] - ry * f[0];
    float d[3] = {f[0] + rx * a + ux * b, f[1] + ry * a + uy * b, f[2] + uz * b}; const float n = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]); for (float& v : d) v /= n;
    float t = .5f, was = 0;
    for (int i = 0; i < 2000 && t < 6000; ++i) {
        const float z = E.z - lift + d[2] * t, h = std::max(before(E.x + d[0] * t, E.y + d[1] * t), g_on_water ? water_top(E.x + d[0] * t, E.y + d[1] * t) : -1e9f);
        if (z <= h) { float lo = was, hi = t; for (int q = 0; q < 14; ++q) { const float m = (lo + hi) / 2; (E.z - lift + d[2] * m <= std::max(before(E.x + d[0] * m, E.y + d[1] * m), g_on_water ? water_top(E.x + d[0] * m, E.y + d[1] * m) : -1e9f) ? hi : lo) = m; } o[0] = E.x + d[0] * hi; o[1] = E.y + d[1] * hi; o[2] = std::max(height(o[0], o[1]), g_on_water ? water_top(o[0], o[1]) : -1e9f); return true; }
        was = t; t += std::clamp((z - h) * .5f, .5f, 60.f);
    }
    return false;
}
std::string length(float m)
{
    char t[40]; if (!g_set.miles) std::snprintf(t, sizeof t, std::fabs(m) < 1000 ? (std::fabs(m) < 10 ? "%.1f m" : "%.0f m") : "%.2f km", std::fabs(m) < 1000 ? m : m / 1000);
    else { const float ft = m / .3048f; std::snprintf(t, sizeof t, std::fabs(ft) < 1000 ? "%.0f ft" : "%.2f mi", std::fabs(ft) < 1000 ? ft : m / 1609.344f); } return t;
}
enum Id { IdTool = 1, IdRoad = 10, IdSize = 20, IdStrength, IdSoft, IdLanes, IdMid, IdRadius, IdFly, IdLook, IdHour, IdSpeed, IdRun, IdLove, IdGap, IdTurn, IdBorderKm, IdIsle, IdHigh, IdVary, IdClear, IdTall, IdLight, IdLightEnd = IdLight + static_cast<int>(ThSliders) - 1, IdFlat = 50, IdSteep = 54, IdUndo = 60, IdRedo, IdSave, IdClose, IdGround, IdRoads, IdSettings, IdUp, IdDown, IdFit, IdOld, IdTraffic, IdKm, IdMiles, IdStop, IdHeal, IdClean, IdLoveSet, IdSwap, IdFog, IdBorder, IdHints, IdPaint, IdSoil, IdStyle = 90, IdSurface = 100, IdOpt = 110, IdTab = 140, IdCash = 150, IdKeysBack = 180, IdPlayer = 190 /* the page Player */, IdPurse = 192, IdDress = 194, IdPanel = 199, IdThings, IdBack, IdNext, IdSide = 204, IdThingTool = 210, IdKind = 40000 /* + which kind of the Library */, IdTheme = 430, IdPreset = 431, IdWeather = 440, IdGroup = 460, IdMenu = 500, IdScroll = 510, IdLine, IdEscBack, IdEscExit, IdEscQuit, IdMenuSize, IdMapSave, IdMapDrop, IdMapStay, IdTurning = 590 /* a roundabout, or the turning circle at the end of a street */, IdQuitSave = 593, IdQuitDrop, IdQuitStay, IdOverBack, IdBind = 700 /* + the line of the page Keybinds */, IdSits = 520, IdBuild = 523, IdSea, IdSeaCoast, IdGreen, IdSeaTool = 530, IdSeaBeach = 535, IdSeaColour = 540, IdPhone = 548, IdScooter = 549, IdWhole = 598, IdArrange = 599, IdWalkDraw = 604, IdMoss = 605, IdWalkSide = 600 /* both sides, one side */, IdWalkWide = 602, IdPathWide = 606 /* of a path */, IdSkin = 607 /* the picked arch can be painted */, IdArchRock = 610 /* + which rock the picked arch gets */, IdLamps = 616 /* + what lights the tunnels: nothing, warm or white lamps under the roof, lamps on the walls */, IdWalks = 603 /* new streets have them */, IdTabsBack = 680, IdIdle = 681, IdEyes = 689, IdSeaWipe = 690 /* + all, or one kind */, IdSeaView = 695, IdTubeWalk = 696, IdTube = 697 /* square, half oval */, IdRoadFolder = 800, IdPaintFolder = 810, IdKeyYes = 820, IdKeyNo, IdLayout = 825, IdLayDone, IdLayBack, IdLayStop, IdPlace = 830 /* + which piece */, IdMapPage = 840, IdSoonOk, IdPier = 842 /* a bridge's pillars: square, rounded, columns */, IdPierSize = 845, IdLakeDig = 846, IdLakeAway, IdPierGap = 848, IdPlants = 850, IdPlantTool /* two of them */, IdPlantNew = 854, IdPlantName, IdPlantCopy, IdPlantBin, IdPlantOnly, IdForest, IdPlantLess = 860 /* + which plant of the brush */, IdPlantMore = 890, IdPlantOut = 920, IdIdleTime = 682 /* + which time, 6 of them */, IdCarsHide = 550, IdCarsShow, IdCar, IdStone = 570 /* + which rock: a material of the page Paint */, IdRockOn = 580, IdRockSteep, IdStoneUp /* Raise turns grass to stone */, IdRockKind = 584 /* + which rock steep land turns into */, IdGrip = 80000 /* + the number of a favorite: the six dots it is dragged by */, IdStar = 90000 /* + the number of what becomes a favorite */, IdRow = 100000 }; static_assert(IdKind + static_cast<int>(kKinds) <= IdGrip); static_assert(IdLightEnd < IdFlat); static_assert(IdSoil + Soils <= IdStyle); static_assert(IdStone + rock::kKinds <= IdRockOn); static_assert(IdRockKind + rock::kKinds <= IdQuitSave); constexpr int soil_id(int i) { return i < Soils ? static_cast<int>(IdSoil) + i : static_cast<int>(IdStone) + i - Soils; }
// the tabs of the top bar, in the order the user likes; a right click on the bar offers to move them, then they are dragged to another place
struct TabOf { int id; const char *name, *key; }; constexpr TabOf kTabs[] = {{IdGround, "Terrain", "terrain"}, {IdPaint, "Paint", "paint"}, {IdPlants, "Plants", "plants"}, {IdSea, "Water", "sea"}, {IdRoads, "Roads", "roads"}, {IdThings, "Library", "library"}, {IdTheme, "Theme", "theme"}, {IdMapPage, "Map", "map"}, {IdPlayer, "Player", "player"}, {IdSettings, "Settings", "settings"}}; constexpr int kTabCount = 10;
int g_tabs[kTabCount] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9}; struct { bool on = false, moved = false; float from = 0; } Arr; // on: they can be moved; moved: the one in the hand has been dragged, so letting go of it opens no page
int tab_place(int id) { for (int i = 0; i < kTabCount; ++i) if (kTabs[g_tabs[i]].id == id) return i; return -1; }
bool tabs_moved() { for (int i = 0; i < kTabCount; ++i) if (g_tabs[i] != i) return true; return false; }
std::string tabs_text() { std::string o; for (const int i : g_tabs) o += std::string(o.empty() ? "" : ",") + kTabs[i].key; return o; }
void tabs_read(const std::string& t) // a name nobody knows is left out, one that is missing comes behind the others: no page can get lost
{
    int o[kTabCount]{}, n = 0; bool had[kTabCount]{}; std::string w; for (size_t i = 0; i <= t.size(); ++i) { const char c = i < t.size() ? t[i] : ','; if (c != ',') { if (c != ' ') w += static_cast<char>(std::tolower(static_cast<unsigned char>(c))); continue; } for (int k = 0; k < kTabCount; ++k) if (!had[k] && w == kTabs[k].key) { had[k] = true; o[n++] = k; } w.clear(); } for (int k = 0; k < kTabCount; ++k) if (!had[k]) o[n++] = k; std::memcpy(g_tabs, o, sizeof o);
}
void settings_changed();
void tab_drag(float gap) // the tab in the hand goes where the mouse is: behind all the others whose middle lies left of it. Counted without the one in the hand, so nothing jumps to and fro
{
    const int me_ = tab_place(E.drag); if (me_ < 0) return; if (std::fabs(E.mx - Arr.from) > 6) Arr.moved = true; if (!Arr.moved) return; float at_ = 9e9f, wide_[kTabCount]{}; for (const Hit& h : g_hits) if (const int k = tab_place(h.id); k >= 0) { wide_[k] = h.w; at_ = std::min(at_, h.x); }
    const int mine = g_tabs[me_]; int o[kTabCount]{}, n = 0, to = 0; for (int i = 0; i < kTabCount; ++i) if (i != me_) { if (E.mx > at_ + wide_[i] / 2) to = n + 1; at_ += wide_[i] + gap; o[n++] = g_tabs[i]; } if (to == me_) return; for (int i = n; i > to; --i) o[i] = o[i - 1]; o[to] = mine; std::memcpy(g_tabs, o, sizeof o); settings_changed();
}
#include "keys.inl"
std::string places_text(); void places_read(const char* c); // layout.inl
std::string bars_text(); void bars_read(const std::string& t); // bars.inl
std::string cat_room_text(); void cat_room_read(const char* c); bool cat_edge(int id); void cat_grab(), cat_pull(int id), cat_pulled(), cat_usual(); // catalog.inl: how big the catalog is
#include "character.inl"
#include "story.inl"
#include "cars.inl"
#include "junctions.inl"
#include "upgrade.inl"
#include "tools.inl"
struct { std::string head, text; } g_why; // a small window with an OK: why the last Save could not be built. It waits until the editor is open
struct { bool soon = false; /* the page Map was picked: it is still to come */ int menu = -1; float scroll = 0, most = 0, mx = 0, my = 0, mw = 0, mh = 0, ax = 0, ay = 0, aw = 0, ah = 0; int near_item = -1, mark = -1, arrow = 0; bool follow = false; double arrow_at = 0; /* mark: the line the arrow keys are on; arrow: one of them is held */ std::unordered_map<int, float> heat; double last = 0, saved_at = 0, click_at = 0; int click_id = 0; bool esc = false; int quit = 0; /* 1 asking, 2 the last build runs, 3 the game closes */ int map_to = -1; bool leaving = false, map_here = false; std::string find; std::vector<std::pair<int, int>> found; int near_kind = 0; float page = 0, page_most = 0, page_x = 0, page_l = 0, page_t = 0, page_y = 0; int tip = 0; float tip_x = 0, size_at = 0; } U;
float ui_size() { return std::max(.6f, g_view_h / 1080) * S.size; } // everything of the editor's own boxes is as big as this says // what is open on the screen. menu: the open drop-down; a..: the field it belongs to; heat: how long the mouse has been on something
float turn_now(); void turn_to(float a); bool close_game();
struct MapName { std::string name; std::wstring folder; }; std::vector<MapName> g_maps; int g_map_now = -1; void map_take(int i); // the maps one can change to
std::string g_port = "the port you play with"; // the port's own program, as the start script found it
float g_see = 165; // so many metres around the camera the game shows its fine ground, the one that follows the brush
#include "roads_view.inl"
#include "rise.inl"
#include "heal.inl"
#include "dug.inl"
#include "pick.inl"
#include "points.inl"
#include "fitted.inl"
#include "way_ends.inl"
#include "kinds.inl"
#include "things_view.inl"
#include "plants_view.inl"
#include "strips.inl"
#include "lamps.inl"
#include "map.inl"
#include "popups.inl"
#include "limits.inl"
#include "idle.inl"
#include "wind.inl"
#include "room.inl"
#include "theme_view.inl"
#include "isles.inl"
#include "sea_view.inl"
#include "lakes.inl"
#include "mountains.inl"
#include "remember.inl"
void act(int id);
enum { IdCat = 2000, IdCatTab /* the catalog, my assets */, IdCatClose = IdCatTab + 2, IdCatWipe, IdCatSort, IdCatSize /* any, small, big, huge */, IdCatClear = IdCatSize + 4, IdCatGet, IdCatPlace, IdCatScroll, IdCatAll, IdCatSeek, IdCatGroup = 2100, IdCatKind = 2200, IdCatPage = 2900 /* back, seven pages, on */, IdCatEdge = 2920 /* + which edges: 1 left, 2 right, 4 top, 8 bottom */, IdCatCard = 3000 /* + its place on the screen */, IdCatPut = 3200, IdCatEnd = 3400 }; // the catalog, see catalog.inl
void cat_act(int id); void cat_open(bool on); bool cat_on(); bool getting(); std::string get_line(); void get_start(bool quiet); bool can_get(); bool get_for(uint64_t model); void get_tick(); void get_then(uint64_t model); void catalog_window(float s); void mine_read(const std::wstring& dir);
#include "layout.inl"
void keep_save(const std::wstring& dir) // (the helper of saver.inl runs this) the last ten saves stay in edits\saves, each in a folder named after its time
{
    const std::wstring d = dir + L"\\", all = d + L"saves"; CreateDirectoryW(all.c_str(), nullptr); SYSTEMTIME l; GetLocalTime(&l); wchar_t n[40]; std::swprintf(n, 40, L"%04d-%02d-%02d %02d.%02d.%02d", l.wYear, l.wMonth, l.wDay, l.wHour, l.wMinute, l.wSecond); const std::wstring to = all + L"\\" + n + L"\\"; if (!CreateDirectoryW(to.c_str(), nullptr)) return; if (!CopyFileW((d + L"plan.json").c_str(), (to + L"plan.json").c_str(), TRUE) || !CopyFileW((d + L"terrain.bin").c_str(), (to + L"terrain.bin").c_str(), TRUE)) return; CopyFileW((d + L"paint.bin").c_str(), (to + L"paint.bin").c_str(), TRUE); CopyFileW((d + L"own.bin").c_str(), (to + L"own.bin").c_str(), TRUE); CopyFileW((d + L"dug.bin").c_str(), (to + L"dug.bin").c_str(), TRUE); CopyFileW((d + L"plants.bin").c_str(), (to + L"plants.bin").c_str(), TRUE); CopyFileW((d + L"rock.bin").c_str(), (to + L"rock.bin").c_str(), TRUE); CopyFileW((d + L"skins.bin").c_str(), (to + L"skins.bin").c_str(), TRUE);
    std::vector<std::wstring> old; WIN32_FIND_DATAW f; const HANDLE h = FindFirstFileW((all + L"\\????-??-?? ??.??.??").c_str(), &f); if (h == INVALID_HANDLE_VALUE) return; do { if ((f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && !(f.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) old.push_back(f.cFileName); } while (FindNextFileW(h, &f)); FindClose(h); std::sort(old.begin(), old.end());
    for (size_t i = 0; i + 10 < old.size(); ++i) { const std::wstring o = all + L"\\" + old[i]; DeleteFileW((o + L"\\plan.json").c_str()); DeleteFileW((o + L"\\terrain.bin").c_str()); DeleteFileW((o + L"\\paint.bin").c_str()); DeleteFileW((o + L"\\own.bin").c_str()); DeleteFileW((o + L"\\dug.bin").c_str()); DeleteFileW((o + L"\\plants.bin").c_str()); DeleteFileW((o + L"\\rock.bin").c_str()); DeleteFileW((o + L"\\skins.bin").c_str()); RemoveDirectoryW(o.c_str()); } // only the files we wrote; a folder with anything else in it stays
}
void saver_tick()
{
    if (Saver.busy || !Saver.failed) return; saver_join(); Saver.failed = false; g_disk.any = false; if (!g_unsaved) ++g_touched; g_unsaved = true; g_unsaved_since = now(); log("[Sculptor] what was to be saved could not be written"); if (g_open) say("Could not save! Is the disk full?", kRed, 6); else tell("Could not save! Is the disk full? Press B and try again", 10);
}
bool close_game() // the work is saved, then the game's own window is asked to close, as with its X
{
    drop_road(); done_moving(); end_stroke(); if (!save_wait()) { Saver.failed = false; g_unsaved = !g_dropped; } if (g_unsaved && !g_dropped && !save()) return false; if (const HWND w = game_window()) PostMessageW(w, WM_CLOSE, 0, 0); log("[Sculptor] the game is asked to close"); return true;
}
uint32_t g_cut_cam = 0; // the camera that has had its first picture
float over_ground(float x, float y, float z, float least) // a camera at this height does not look from under the land or the water of a lake; in a tunnel it stays in the tunnel
{
    const float land = std::max(height(x, y), water_top(x, y)) + least; float r = 0, tall = kTube; return z < land && in_tube(x, y, z, &r, &tall) ? std::clamp(z, r + 1.f, r + tall - .4f) : std::max(z, land);
}
bool open_editor()
{
    if (!g_isle.ok || g_open) return false;
    Call ped; if (!ped.go(kPed) || !(ped.c.returns[0] | ped.c.returns[1])) return false;
    land_me(0, true); Call p, r; r.u(2); if (!p.go(kSeenCoord) || !r.go(kSeenRot)) return false;
    E.ped[0] = ped.c.returns[0]; E.ped[1] = ped.c.returns[1]; E.x = p.out(0); E.y = p.out(0, 1); E.turn = r.out(1); E.tilt = std::clamp(r.out(0), -1.5f, 1.2f); E.z = over_ground(E.x, E.y, p.out(1), 1); // it begins with just what one saw, and leaves the character where it ends
    Call c; c.u(joaat("DEFAULT_SCRIPTED_CAMERA")).v(E.x, E.y, E.z).v(E.tilt, 0, E.turn).f(kLens * 180 / kPi).u(1).u(2); if (!c.go(kCreateCam)) return false;
    E.cam = static_cast<uint32_t>(c.c.returns[0]); if (!E.cam) return false; g_cut_cam = 0;
    take_me(); watch_me(); Call().u(E.cam).u(1).go(kCamActive); Call().u(1).u(0).u(0).u(1).u(0).u(0).go(kRenderCams);
    L.held = -1; g_things_new = true; std::memset(E.held, 0, sizeof E.held); E.pressing = E.painting = E.release = E.has_from = false; E.drag = 0; Arr.on = false; lay_end(false); { std::lock_guard g(g_events_lock); g_events.clear(); } AskKey.to = -1; g_looking = false; U.esc = U.leaving = U.soon = false; U.menu = U.map_to = -1; if (E.shut) E.shut = E.settings = false; g_open = true;
    if (g_wrong_start) say("This start went wrong, the old land is showing. Close the game and start again", kRed, 60); else say("Welcome to AtlasVI!", kAccent, 5); log("[Sculptor] editor open at %.0f %.0f %.0f", E.x, E.y, E.z); return true;
}
void close_editor()
{
    if (!g_open && !g_note) return;
    forest_rest(); drop_road(); pick_lost(); road_let_go(); end_stroke(); clear_picks(); name_end(true); grow_end(); keep_brushes(); if (g_unsaved) save_behind();
    Call().u(0).u(0).u(0).u(1).u(0).u(0).go(kRenderCams); Call().u(E.cam).u(0).go(kDestroyCam); E.say_until = 0; g_tell.clear(); no_police(false); leave_me(); E.cam = 0; front_hold(); g_open = false; g_catch = -1; g_looking = false; log("[Sculptor] editor closed");
}
void go_to_map(bool keep);
float force_now() { return Paint.on || Pl.on || W.on ? kForce : force_most(g_set.tool); } // how strong the brush in the hand can be at most
float force_at(float t) { return kForceLeast + (force_now() - kForceLeast) * std::pow(t, kForceBend); } // the strength at a place of its bar: Raise has 11 m a second in the middle and 60 at the end, and each step of the bar adds only a little more than the one before
float force_place(float v) { return std::pow(std::clamp((v - kForceLeast) / (force_now() - kForceLeast), 0.f, 1.f), 1 / kForceBend); }
bool soft_edge() { return W.on ? W.tool < SeaLake : Pl.on ? Pl.tool != 2 : Paint.on || (g_set.tool != Isle && g_set.tool != Mountain); } // has the tool in the hand a soft edge?
void set_slider(int id, float t)
{
    t = std::clamp(t, 0.f, 1.f); tool_touched(id); if (mount_slide(id, t)) return; if (id == IdRockSteep) steep_to(t); else if (W.on && id >= IdSize && id <= IdSoft) sea_slider(id - IdSize, t); else if (id == IdSize) g_set.size = std::round(3 * std::pow(kBrushMost / 3, t)); else if (id == IdStrength) g_set.strength = force_at(t); else if (id == IdSoft) g_set.soft = t; else if (id == IdVary && Pl.on) { if (PlantBrush* b = brush_now()) b->vary = std::round(t * 20) / 20; brushes_changed(); } else if (id == IdVary) { Paint.vary = std::round(t * 20) / 20; settings_changed(); } else if (id == IdClear) { S.clear = std::round(t * 20) / 20; settings_changed(); }
    else if (id >= IdLight && id <= IdLightEnd) { const auto& q = kThemeSlider[id - IdLight]; if (!g_theme.pick) g_theme = kTheme[kOwnTheme].look; g_theme.v[id - IdLight] = std::round((q.lo + (q.hi - q.lo) * t) * 50) / 50; theme_changed(false); }
    else if (id == IdLanes) { const int n = 1 + static_cast<int>(std::lround(t * 3)); R.look.there = n; if (R.look.back) R.look.back = n; } else if (id == IdMid) R.look.mid = std::round(t * 40) / 2; else if (id == IdWalkWide) walk_to(kWalkLeast + t * (kWalkMost - kWalkLeast)); else if (id == IdPathWide) path_to(kPathLeast + t * (kPathMost - kPathLeast)); else if (id == IdRadius && R.circle) circle_to(kTurnLeast + t * (kTurnMost - kTurnLeast)); else if (id == IdRadius) R.radius = std::round(10 + t * 70); else if (id == IdTall) tall_to(kTube + (kTallest - kTube) * t); else if (id == IdPierSize) stout_to(t < .5f ? kSlim + (1 - kSlim) * t * 2 : 1 + (kStout - 1) * (t * 2 - 1)); else if (id == IdPierGap) apart_to(t < .5f ? kPierLeast + (kPierGap - kPierLeast) * t * 2 : kPierGap + (kPierMost - kPierGap) * (t * 2 - 1)); else if (id == IdGap) L.gap = std::round(3 + t * 97); else if (id == IdIsle) g_isle_look.size = std::round(40 * std::pow(15.f, t) / 5) * 5; else if (id == IdHigh) g_isle_look.high = std::round(3 + t * 147); else if (id == IdBorderKm) { g_border_km = std::round(8 + t * 32); map_changed(); } else if (id == IdTurn) turn_to(std::round(t * 72) * 5);
    else { if (id == IdFly) S.fly = .25f * std::pow(16.f, t); else if (id == IdLook) S.look = .3f + 1.7f * t; else if (id == IdLove) { T.want = static_cast<int>(std::lround(t * 20)) * 5; T.touched = true; return; } else if (id == IdHour) { E.hour = std::round(t * 1435 / 5) * 5 / 60; g_hour_before = -1; keep_hour(E.hour); return; } else if (id == IdSpeed) S.speed = std::round(5 + 145 * t * t); else S.run = 1 + std::round(t * 20) / 10; settings_changed(); }
    if (Pl.on && id >= IdSize && id <= IdSoft) brush_feels();
}
float slider(int id) { return id == IdRockSteep ? static_cast<float>(g_rock.steep - kSteepLeast) / (kSteepMost - kSteepLeast) : id == IdVary ? Pl.on && brush_now() ? brush_now()->vary : Paint.vary : id == IdClear ? S.clear : id == IdTall ? (tube_now().tall - kTube) / (kTallest - kTube) : id == IdPierGap ? (tube_now().apart < kPierGap ? (tube_now().apart - kPierLeast) / (kPierGap - kPierLeast) / 2 : .5f + (tube_now().apart - kPierGap) / (kPierMost - kPierGap) / 2) : id == IdPierSize ? (tube_now().stout < 1 ? (tube_now().stout - kSlim) / (1 - kSlim) / 2 : .5f + (tube_now().stout - 1) / (kStout - 1) / 2) : W.on && id >= IdSize && id <= IdSoft ? sea_slides(id - IdSize) : id == IdMenuSize ? E.drag == id ? U.size_at : (S.size - .8f) / .8f : id >= IdLight && id <= IdLightEnd ? (g_theme.v[id - IdLight] - kThemeSlider[id - IdLight].lo) / (kThemeSlider[id - IdLight].hi - kThemeSlider[id - IdLight].lo) : id == IdGap ? (L.gap - 3) / 97 : id == IdTurn ? std::fmod(turn_now() + 720, 360.f) / 360 : id == IdBorderKm ? (g_border_km - 8) / 32 : id == IdIsle ? std::log(g_isle_look.size / 40) / std::log(15.f) : id == IdHigh ? (g_isle_look.high - 3) / 147 : id == IdSize ? std::log(g_set.size / 3) / std::log(kBrushMost / 3) : id == IdStrength ? force_place(g_set.strength) : id == IdSoft ? g_set.soft : id == IdLanes ? static_cast<float>(R.look.there - 1) / 3 : id == IdMid ? R.look.mid / 20 : id == IdPathWide ? (R.path_wide - kPathLeast) / (kPathMost - kPathLeast) : id == IdWalkWide ? (R.walk_wide - kWalkLeast) / (kWalkMost - kWalkLeast) : id == IdRadius ? R.circle ? (circle_now() - kTurnLeast) / (kTurnMost - kTurnLeast) : (R.radius - 10) / 70 : id == IdFly ? std::log(S.fly / .25f) / std::log(16.f) : id == IdLook ? (S.look - .3f) / 1.7f : id == IdHour ? E.hour / 23.92f : id == IdSpeed ? std::sqrt((S.speed - 5) / 145) : id == IdRun ? (S.run - 1) / 2 : static_cast<float>(T.want) / 100; }
void go_to_map(bool keep); void build_now(); void save_pressed(); void leave_editor(); bool loose(); void quit_ask(); void quit_save(); void quit_drop(); void quit_tick(); void keep_here(); bool put_back(); void quit_box(float s); void menu_take(int row); void menu_open(int m); void menu_close(); void menu_step(int by); bool list_key(int k);
bool slider_home(int id) // a double click brings a slider back to where it began
{
    tool_touched(id);
    if (mount_home(id)) return true; if (id == IdRockSteep) { steep_to(static_cast<float>(Rock{}.steep - kSteepLeast) / (kSteepMost - kSteepLeast)); steep_done(); } else if (id == IdTurn) turn_to(0); else if (id == IdMenuSize) { S.size = 1; settings_changed(); } else if (W.on && id >= IdSize && id <= IdSoft) sea_slider(id - IdSize, W.tool == SeaLake ? id == IdSize ? .515f : id == IdStrength ? .358f : 1.f : id == IdSize ? .37f : id == IdStrength ? sea_kind() == Waves_ ? .8f : 1.f : .5f); else if (id == IdSize) g_set.size = 40; else if (id == IdStrength) g_set.strength = 8; else if (id == IdSoft) g_set.soft = .7f; else if (id == IdVary && Pl.on) set_slider(id, .5f); else if (id == IdVary) { Paint.vary = .6f; settings_changed(); } else if (id == IdClear) { S.clear = 0; settings_changed(); } else if (id == IdLanes || id == IdMid) { R.look.there = kStyle[R.style].look.there; R.look.back = kStyle[R.style].look.back; R.look.mid = kStyle[R.style].look.mid; } else if (id == IdTall) { tall_to(kTube); tall_done(); } else if (id == IdPierSize) { stout_to(1); pier_done(); } else if (id == IdPierGap) { apart_to(kPierGap); pier_done(); } else if (id == IdWalkWide) walk_to(2); else if (id == IdPathWide) path_to(kPathUsual); else if (id == IdRadius && R.circle) { circle_to(kTurnUsual); circle_done(); } else if (id == IdRadius) R.radius = 22; else if (id == IdFly) { S.fly = 1; settings_changed(); } else if (id == IdLook) { S.look = 1; settings_changed(); } else if (id == IdSpeed) { S.speed = 25; settings_changed(); } else if (id == IdRun) { S.run = 1; settings_changed(); } else if (id == IdGap) L.gap = 30;
    else if (id == IdBorderKm) { g_border_km = 24; map_changed(); } else if (id >= IdLight && id <= IdLightEnd) { g_theme.v[id - IdLight] = kTheme[std::clamp(g_theme.pick, 0, Themes - 1)].look.v[id - IdLight]; theme_changed(false); } else return false; if (Pl.on && id >= IdSize && id <= IdSoft) brush_feels(); return true;
}
void fav_drag() // the favorite in the hand goes where the mouse is: a line among the lines, a button among the buttons
{
    const int id = E.drag - IdGrip; int to = 0; float least = 9e9f; for (const Hit& h : g_hits) if (h.h > 0 && starred(h.id) && fav_row(h.id) == fav_row(id)) if (const float d = std::hypot(fav_row(id) ? 0 : E.mx - h.x - h.w / 2, E.my - h.y - h.h / 2); d < least) { least = d; to = h.id; } if (to && to != id) fav_move(id, to);
}
void bar_menu(), tools_menu(); // ui.inl: the small menus a right click on the top bar and on the tools opens
void star_here(int id) // the scroll wheel is pressed, or its key: what the mouse is on becomes a favorite, or is none any more
{
    if (!E.settings || U.esc || U.quit || U.map_to >= 0) return; if (id >= IdStar && id < IdRow) id -= IdStar; else if (id >= IdGrip && id < IdStar) id -= IdGrip; if (!fav_key(id)) { say(id ? "This one can't be a favorite" : "Point at a toggle or a button", kDim); return; } star_turn(id); say(fav_name(id) + (starred(id) ? " is a favorite now" : " is no favorite any more"), kAccent);
}
int g_folder[2] = {0, 0}, g_folder_of[2] = {-1, -1}; // which material folder is open: roads, paint; and for which material it was opened
int folder(int page) // it follows the material when that is changed somewhere else (another kind of road, a bridge)
{
    const int is = page ? Paint.soil : shown_top(); if (is != g_folder_of[page]) { g_folder_of[page] = is; for (int i = 0; i < (page ? SoilFolders : RoadFolders); ++i) { const Folder& f = page ? kSoilFolder[i] : kRoadFolder[i]; for (int k = 0; k < f.n; ++k) if (f.l[k] == (page ? is : tile_of(is))) g_folder[page] = i; } } return g_folder[page];
}
bool has_material(int page) { return page ? Paint.on : R.on && (R.tool == Draw || R.tool == Change || (R.tool == Round && !R.circle)); }
void act(int id); void skin_switch(); void arch_rock(int kind); void skin_look(); bool skin_press(float dt); // skins_view.inl
void open_folder(int bind) // by key, from wherever one is in the editor
{
    const int paint = bind == BPaintRock || bind >= BPaintSand ? 1 : 0; if (E.settings || !(paint ? Paint.on : R.on)) act(paint ? static_cast<int>(IdPaint) : static_cast<int>(IdRoads)); if (!paint && !has_material(0)) act(static_cast<int>(IdRoad) + static_cast<int>(Draw)); folder(paint); act(paint ? static_cast<int>(IdPaintFolder) + (bind == BPaintRock ? SoilFolders - 1 : bind - static_cast<int>(BPaintSand)) : static_cast<int>(IdRoadFolder) + bind - static_cast<int>(BRoadAsphalt));
}
#include "bars.inl"
void press_tab(int id) // a name in the top bar, by mouse or key: the one that is open closes its menu, any other one opens
{
    if (tab_place(id) < 0 || Arr.on) { act(id); return; } const int now_ = E.settings ? E.player ? IdPlayer : IdSettings : W.on ? IdSea : C.on ? IdTheme : L.on ? IdThings : R.on ? IdRoads : Paint.on ? IdPaint : Pl.on ? IdPlants : IdGround;
    if (E.shut || id != now_) { act(id); return; } act(IdPanel); drop_road(); if (R.on || L.on) clear_picks(); E.has_from = false; E.settings = E.shut = true;
}
void page_of(bool player) { if (E.player != player) std::swap(E.tab, E.tab_); E.player = player; } // the page Player or Settings: each keeps its open parts
void act(int id)
{
    if (id >= IdCat && id < IdCatEnd) { cat_act(id); return; } if (mount_act(id)) return; if (id != IdPanel && id != IdScroll && id != IdForest) forest_rest(); if (tab_place(id) >= 0) { E.shut = false; cat_open(false); } if (id == IdGround || id == IdPaint || id == IdRoads || id == IdThings || id == IdTheme || id == IdSea) plants_page(false); if (Pl.typing && id != IdPlantName && id != IdPanel) name_end(true); sea_done(); if (id != IdUp && id != IdDown) done_moving(); if (id >= IdRow) { menu_take(id - IdRow); return; } if (id >= IdMenu && id < IdScroll) { menu_open(id - IdMenu); return; } if (id != IdPanel && id != IdScroll) menu_close();
    if (id == IdMapSave || id == IdMapDrop) go_to_map(id == IdMapSave); else if (id == IdMapStay) U.map_to = -1; else if (id == IdEscBack) U.esc = false; else if (id == IdEscExit) { U.esc = false; g_toggle = true; } else if (id == IdEscQuit) quit_ask(); else if (id == IdQuitSave) quit_save(); else if (id == IdQuitDrop) quit_drop(); else if (id == IdQuitStay) { if (U.quit == 1) U.quit = 0; }
    else if (id >= IdLamps && id < IdLamps + 4) lamps_to(id - IdLamps); else if (id == IdWalkSide || id == IdWalkSide + 1) { R.walk_both = id == IdWalkSide; settings_changed(); } else if (id == IdWalks) { R.look.walks = R.look.walks ? 0 : 3; R.look.walk_wide = R.walk_wide; settings_changed(); } else if (id == IdTurning || id == IdTurning + 1) { R.circle = id != IdTurning; settings_changed(); } else if (id == IdArrange) { Arr.on = !Arr.on; if (Arr.on) say("Drag the tabs into the order you like", kAccent, 6); } else if (id == IdTabsBack) { tabs_read(""); settings_changed(); } else if (id == IdLine) { S.line = !S.line; settings_changed(); } else if (id == IdPhone) { S.phone = !S.phone; settings_changed(); } else if (id == IdIdle) { S.idle = !S.idle; settings_changed(); } else if (id == IdEyes) { S.eyes = !S.eyes; settings_changed(); } else if (id >= IdIdleTime && id < IdIdleTime + IdleTimes) { S.idle_after = id - IdIdleTime; settings_changed(); } else if (id == IdWhole) { S.whole = !S.whole; g_things_new = true; settings_changed(); } else if (id >= IdSits && id <= IdSits + 2) { R.bridge = id == IdSits + 1; R.through = id == IdSits + 2; R.lift = R.deep = 0; if (R.tool == Hand && !Z.ways.empty()) sit(sits_now()); } else if (id == IdTubeWalk || id == IdTube || id == IdTube + 1) tube_look(id); else if (id >= IdPier && id < IdPier + 3) pier_look(id - IdPier); else if (id == IdLakeDig) { Lk.dig = !Lk.dig; settings_changed(); } else if (id == IdLakeAway) lake_away();
    else if (id >= IdTool && id < IdTool + Tools) { g_set.tool = id - IdTool; E.has_from = false; feel_follow(); }
    else if (id >= IdRoad && id < IdRoad + RoadTools) { drop_road(); R.tool = id - IdRoad; if (R.tool == Draw || R.tool == Curve || R.tool == Spline) { R.shape = R.tool == Curve ? 1 : R.tool == Spline ? 2 : 0; R.tool = Draw; } if ((R.tool == Change || R.tool == Round) && kStyle[R.style].look.foot) road_style(R.road); /* a street does not become a sidewalk */ } else if (id >= IdStyle && id < IdStyle + Styles) { if (kStyle[id - IdStyle].look.foot && R.tool != Draw) { R.tool = Draw; R.shape = 0; } road_style(id - IdStyle); } else if (id == IdWalkDraw) { drop_road(); R.tool = Draw; R.shape = 0; road_style(Styles - 1); } else if (id >= IdSurface && id < IdSurface + Surfaces) { if (foot_now()) say("A sidewalk is made of its slabs", kDim); else if (on_bridge() && no_deck(id - IdSurface)) say("Not on a bridge: its deck is asphalt, concrete or brick"); else if (paved_style(R.style) && loose(id - IdSurface)) say("Not for a highway: it is asphalt, concrete, brick or cobblestone"); else { R.look.surface = id - IdSurface == kCobbles && R.moss ? kMossy : id - IdSurface; settings_changed(); } } else if (id == IdMoss) moss_look();
    else if (id == IdStoneUp) { g_stone_up = !g_stone_up; settings_changed(); } else if (id >= IdSoil && id < IdSoil + Soils) Paint.soil = id - IdSoil; else if (id >= IdStone && id < IdStone + rock::kKinds) Paint.soil = Stone_ + id - IdStone; else if (id == IdRockOn || (id >= IdRockKind && id < IdRockKind + rock::kKinds)) { Rock r = g_rock; if (id == IdRockOn) r.on = !r.on; else r.kind = id - IdRockKind; rock_set(r); end_stroke(); } else if (id >= IdSeaTool && id < IdSeaTool + static_cast<int>(SeaTools)) W.tool = id - IdSeaTool; else if (id >= IdSeaWipe && id < IdSeaWipe + 1 + static_cast<int>(SeaKinds)) W.wipe = id - IdSeaWipe; else if (id == IdSeaView) W.view = !W.view; else if (id == IdKeyYes || id == IdKeyNo) ask_done(id == IdKeyYes); else if (id == IdMapPage) U.soon = true; else if (id == IdSoonOk) { U.soon = false; g_why.head.clear(); } else if (id == IdLayout) lay_start(); else if (id == IdLayDone || id == IdLayStop) lay_end(id == IdLayDone); else if (id == IdLayBack) lay_back(); else if (id >= IdRoadFolder && id < IdRoadFolder + RoadFolders) g_folder[0] = id - IdRoadFolder; else if (id >= IdPaintFolder && id < IdPaintFolder + SoilFolders) g_folder[1] = id - IdPaintFolder; else if (id >= IdSeaBeach && id < IdSeaBeach + Beaches) sea_beach(id - IdSeaBeach); else if (id >= IdSeaColour && id < IdSeaColour + SeaColours) sea_colour(id - IdSeaColour); else if (id == IdGreen) { g_isle_look.green = !g_isle_look.green; settings_changed(); } else if (id == IdSeaCoast) { touch_sea(); g_sea.coast = !g_sea.coast; end_stroke(); } else if (id == IdSea) { drop_road(); clear_picks(); W.on = true; Paint.on = R.on = L.on = C.on = E.has_from = E.settings = false; } else if (id == IdPlants) { drop_road(); clear_picks(); W.on = Paint.on = R.on = L.on = C.on = E.has_from = E.settings = false; plants_page(true); feel_follow(); feel_brush(); } else if (id > IdPlants && id < IdPlantOut + static_cast<int>(kBrushPlants)) plants_act(id); else if (id == IdGround || id == IdPaint || id == IdRoads) { W.on = false; drop_road(); clear_picks(); Paint.on = id == IdPaint; R.on = id == IdRoads; L.on = C.on = E.has_from = E.settings = false; } else if (id == IdThings) { drop_road(); clear_picks(); L.on = true; W.on = Paint.on = R.on = C.on = E.has_from = E.settings = false; choose(0); } else if (id == IdTheme) { drop_road(); clear_picks(); C.on = true; W.on = Paint.on = R.on = L.on = E.has_from = E.settings = false; } if (id == IdGround || id == IdPaint) feel_follow();
    else if (id >= IdPreset && id < IdPreset + Themes) theme_take(id - IdPreset); else if (id >= IdWeather && id < IdWeather + Weathers) { if (!g_theme.pick) g_theme = kTheme[kOwnTheme].look; g_theme.weather = id - IdWeather; theme_changed(true); }
    else if (id == IdSkin) skin_switch(); else if (id >= IdArchRock && id < IdArchRock + kArchKinds) arch_rock(id - IdArchRock); else if (id >= IdThingTool && id < IdThingTool + ThingTools) L.tool = id - IdThingTool; else if (id >= IdSide && id < IdSide + 4) L.side = id - IdSide; else if (id == IdBack || id == IdNext) { L.tried = 0; choose(id == IdNext ? 1 : -1); }
    else if (id >= IdGroup && id < IdGroup + static_cast<int>(g_groups.size())) { L.group = id - IdGroup; for (size_t i = 0; i < g_kinds.size(); ++i) if (static_cast<int>(g_kinds[i].group) == L.group) { act(static_cast<int>(IdKind) + static_cast<int>(i)); break; } } else if (id >= IdKind && id < IdKind + static_cast<int>(g_kinds.size())) { L.kind = id - IdKind; L.item = L.tried = 0; choose(0); }
    else if (id == IdSettings || id == IdPlayer) { drop_road(); E.has_from = false; E.settings = true; page_of(id == IdPlayer); if (E.player) read_story(true); } else if ((id == IdUp || id == IdDown) && R.tool == Hand) lift_roads(id == IdUp ? 1.f : -1.f); else if ((id == IdUp || id == IdDown) && R.tool == Move) point_lift(id == IdUp ? .5f : -.5f); else if (id == IdUp || id == IdDown) road_height(id == IdUp); else if (id == IdFit) R.fit = !R.fit; else if (id == IdTraffic) { R.look.traffic = !R.look.traffic; settings_changed(); } else if (id == IdOld) { R.old = !R.old; settings_changed(); }
    else if (id >= IdFlat && id < IdFlat + 3) { g_set.flat = id - IdFlat; settings_changed(); } else if (id >= IdSteep && id < IdSteep + 3) { g_set.steep = id - IdSteep; if (Pl.on) brush_feels(); settings_changed(); }
    else if (id == IdUndo) { clear_picks(); if (!R.now.empty()) { drop_road(); say("Undone"); } else if (step(g_undo, g_redo)) say("Undone"); else say("Nothing to undo", kDim); }
    else if (id == IdRedo) { clear_picks(); if (step(g_redo, g_undo)) say("Done again"); else say("Nothing to redo", kDim); }
    else if (id == IdBuild) build_now(); else if (id == IdSave) save_pressed();
    else if (id == IdHints) { if (g_place[PHints].off) { g_place[PHints].off = false; E.hints = true; settings_changed(); } else E.hints = !E.hints; } // hidden ones come back by their button
    else if (id == IdClose) g_toggle = true;
    else if (id == IdHeal) { heal(); say("Healthy again, with full armor", kAccent); } else if (id == IdClean) { clean(); say("Clean and dry", kAccent); }
    else if (id == IdScooter) { g_scooter = g_scooter == 1 ? 0 : 1; map_changed(); } else if (id == IdCarsHide || id == IdCarsShow) cars_hide(0, id == IdCarsHide); else if (id >= IdCar && id < IdCar + static_cast<int>(kCarsMost)) { if (const size_t i = static_cast<size_t>(id - IdCar); i < Park.l.size()) cars_hide(Park.l[i].id, !Park.l[i].hidden); }
    else if (id >= IdStar && id < IdRow) star_turn(id - IdStar); else if (id >= IdTab && id < IdTab + 9) { g_catch = -1; if (id != IdTab + 8) page_of(of_player(id - IdTab)); /* the favorites are on both pages */ E.tab.turn(id - IdTab); U.page = 0; settings_changed(); T.touched = false; T.armed = 0; read_story(true); } else if (id == IdPurse || id == IdPurse + 1) T.to = id - IdPurse;
    else if (id >= IdCash && id < IdCash + 8) { constexpr int64_t much[4] = {1000, 10000, 100000, 1000000}; if (may_story()) give_cash(id < IdCash + 4 ? much[id - IdCash] : -much[id - IdCash - 4]); } else if (id >= IdBind && id < IdBind + static_cast<int>(Binds)) catch_line(id - IdBind); else if (id == IdKeysBack) keys_back(); else if (id == IdFog) { g_fog = !g_fog; map_changed(); } else if (id == IdBorder) { g_border = !g_border; map_changed(); } else if (id == IdLoveSet) { if (may_story() && sure(id)) set_love(); }
    else if (id == IdSwap) { if ((T.who == kJason || T.who == kLucia) && may_story() && sure(id)) { T.swap = T.who == kJason ? kLucia : kJason; T.waits = 0; T.since = now(); g_toggle = true; } }
    else if (id >= IdOpt && id < IdOpt + static_cast<int>(Opts)) { bool& b = S.o[id - IdOpt]; b = !b; settings_changed(); } else if (id >= IdDress && id < IdDress + Dresses) { wear(id - IdDress); settings_changed(); } else if (id == IdKm || id == IdMiles || id == IdStop) { if (id == IdStop) S.stop = !S.stop; else g_set.miles = id == IdMiles; settings_changed(); }
}
#include "maps.inl"
#include "build.inl"
#include "skins_view.inl"
#include "switch.inl"
#include "sight.inl"
#include "pictures.inl"
#include "icons.inl"
#include "ui.inl"
#include "catalog.inl"
#include "getting.inl"
#include "quit.inl"
#include "pause.inl"
void follow_up() // the tiles that still wait, 5 ms at a time, the ones under the brush first. They go to the card when all of them are done, so that no picture shows a step between two of them
{
    const double a = now(); Cost c; g_hold = true; if (g_wait.size() > 12) std::sort(g_wait.begin(), g_wait.end(), [](uint32_t p, uint32_t q) { const auto d = [](uint32_t t) { return std::hypot(g_tiles[t].x - E.at[0], g_tiles[t].y - E.at[1]); }; return d(p) > d(q); });
    static std::vector<Next> some; const auto take_some = [&](std::vector<uint32_t>& l) { some.clear(); while (!l.empty() && some.size() < 8) { const uint32_t t = l.back(); l.pop_back(); g_waits[t] = 0; if (const Next n = in_memory(t); n.d) some.push_back(n); } reshape_all(some, c, true); };
    while (!g_wait.empty() && now() - a < 5) take_some(g_wait);
    static double last = 0; if (g_wait.empty() && !g_wait_far.empty() && (!E.pressing || a - last > 150)) { last = a; while (!g_wait_far.empty() && now() - a < 5) take_some(g_wait_far); }
    g_hold = false; if (g_wait.empty()) let_go();
}
bool typed(int k) // letters for the search in the Library's third menu
{
    if (k == VK_ESCAPE) return false; if (k == VK_BACK) { if (!U.find.empty()) U.find.pop_back(); } else if (k == VK_SPACE || k == VK_OEM_MINUS) { if (!U.find.empty()) U.find += k == VK_SPACE ? ' ' : '_'; } else if (k == VK_RETURN) { if (!U.find.empty() && !U.found.empty()) menu_take(0); return true; } else if (((k >= 'A' && k <= 'Z') || (k >= '0' && k <= '9')) && U.find.size() < 40) U.find += static_cast<char>(std::tolower(k)); else return false; search(); U.scroll = 0; U.near_item = U.mark = -1; return true;
}
void edit(float dt)
{
    const float calm_ = dt > .09f ? std::max(.2f, .09f / dt) : 1; // after a picture that took long: the hand went on meanwhile, and all of it at once would throw the view round
    dt = std::min(dt, .1f); std::vector<Event> ev; { std::lock_guard g(g_events_lock); ev.swap(g_events); }
    const float sx = g_client_w > 0 ? g_view_w / static_cast<float>(g_client_w) : 1, sy = g_client_h > 0 ? g_view_h / static_cast<float>(g_client_h) : 1;
    const auto under = [&] { int id = 0; for (const Hit& h : g_hits) if (E.mx >= h.x && E.mx < h.x + h.w && E.my >= h.y && E.my < h.y + h.h) id = h.id; return id; };
    const auto slide = [&] { if (cat_edge(E.drag)) { cat_pull(E.drag); return; } if (E.drag >= IdPlace && E.drag < IdPlace + static_cast<int>(Pieces)) { lay_drag(); return; } if (E.drag >= IdGrip) { fav_drag(); return; } if (Arr.on && tab_place(E.drag) >= 0) { tab_drag(4 * ui_size()); return; } if (E.drag == IdMenuSize) { for (const Hit& h : g_hits) if (h.id == E.drag) { const float s = ui_size(); U.size_at = std::clamp((E.mx - h.x - 8 * s) / (h.w - 16 * s), 0.f, 1.f); } return; } if (E.drag == IdScroll) { U.scroll = U.mh > 0 ? (E.my - U.my) / U.mh * (U.most + U.mh) - U.mh / 2 : 0; return; } for (const Hit& h : g_hits) if (h.id == E.drag) { const float s = ui_size(); set_slider(E.drag, (E.mx - h.x - 8 * s) / (h.w - 16 * s)); } };
    lay_tick(); for (const Event& e : ev) switch (e.what) {
    case Did::Move: if (e.v) { E.looked += static_cast<float>(std::abs(e.x) + std::abs(e.y)); E.turn -= static_cast<float>(e.x) * .0028f * S.look * calm_; E.tilt = std::clamp(E.tilt - static_cast<float>(e.y) * .0028f * S.look * calm_, -1.5f, 1.2f); } else { const float x_ = static_cast<float>(e.x) * sx, y_ = static_cast<float>(e.y) * sy; if (U.mark >= 0 && U.menu >= 0 && std::hypot(x_ - E.mx, y_ - E.my) > 3) U.mark = -1; /* the mouse chooses again */ E.mx = x_; E.my = y_; if (Hold.id) bar_drag(); if (E.drag) slide(); } break;
    case Did::LeftDown: { E.mx = static_cast<float>(e.x) * sx; E.my = static_cast<float>(e.y) * sy; const int id = under(); if ((id >= IdSize && id <= IdLightEnd) || id == IdScroll || id == IdMenuSize || id == IdRockSteep || mount_bar(id)) { const double t = now(); if (U.click_id == id && t - U.click_at < 400 && slider_home(id)) {} else { E.drag = id; slide(); } U.click_id = id; U.click_at = t; } else if (cat_edge(id)) { const double t = now(); if (U.click_id == id && t - U.click_at < 400) { cat_usual(); U.click_id = 0; } else { cat_grab(); E.drag = id; U.click_id = id; U.click_at = t; } } else if (id >= IdPlace && id < IdPlace + static_cast<int>(Pieces)) { E.drag = id; Lay.pick = id - IdPlace; Lay.gx = E.mx - Lay.r[id - IdPlace][0]; Lay.gy = E.my - Lay.r[id - IdPlace][1]; } else if (id >= IdGrip && id < IdStar) E.drag = id; else if (Arr.on && tab_place(id) >= 0) { E.drag = id; Arr.moved = false; Arr.from = E.mx; } else if (!id && U.menu >= 0) menu_close(); else if (id) { if (g_catch >= 0 && (id < IdBind || id >= IdBind + static_cast<int>(Binds))) g_catch = -1; bar_grab(id); if (!Hold.id) press_tab(id); } else if (!g_looking) { E.pressing = true; E.painting = E.release = false; } } break;
    case Did::LeftUp: if (const int id_ = bar_drop(); id_) press_tab(id_); if (Arr.on && tab_place(E.drag) >= 0 && !Arr.moved) { const int id = E.drag; E.drag = 0; act(id); } if (cat_edge(E.drag)) cat_pulled(); if (E.drag == IdTall) tall_done(); if (E.drag == IdRadius) circle_done(); if (E.drag == IdPierSize || E.drag == IdPierGap) pier_done(); if (E.drag == IdRockSteep) steep_done(); if (E.drag == IdMenuSize) { S.size = std::round((.8f + U.size_at * .8f) * 20) / 20; settings_changed(); } E.drag = 0; E.release = E.pressing; break; // seen to below, so that a quick click counts too
    case Did::RightDown: E.looked = 0; break; case Did::RightUp: if (Lay.on) { if (E.looked < 8) lay_hide(under() - IdPlace); break; } if (E.looked < 8 && bar_of(under()) >= 0) { if (bars_moved()) tools_menu(); else say("Drag a tool to another place in the bar", kAccent); break; } if (E.looked < 8 && E.my >= 0 && E.my < kBar * ui_size()) { if (!U.esc && !U.quit && U.map_to < 0 && !Go.step) bar_menu(); } else if (E.looked < 8 && R.on && !R.now.empty()) road_enough(); break;
    case Did::MiddleDown: E.mx = static_cast<float>(e.x) * sx; E.my = static_cast<float>(e.y) * sy; star_here(under()); break;
    case Did::Wheel: if (AskKey.to >= 0 || Lay.on || U.soon) break; if (Cat.on && !(U.esc || U.quit || U.map_to >= 0)) { cat_wheel(static_cast<float>(e.v)); break; } if (U.menu >= 0) { U.scroll -= static_cast<float>(e.v) * 3 * row_high() * ui_size(); break; } if (U.page_most > 0 && E.mx < U.page_x && E.my < U.page_y && E.mx > U.page_l && E.my > U.page_t) { U.page -= static_cast<float>(e.v) * 60 * ui_size(); break; } if (E.settings || C.on || U.esc || U.quit || U.map_to >= 0) break; if (L.on) { if (e.shift) turn_things(static_cast<float>(e.v)); else push_things(static_cast<float>(e.v)); } else if (R.on) { if (R.grab_node || R.grab_way) { if (rises(R.grab_node, R.grab_way)) R.grab_up += static_cast<float>(e.v) * .5f; else point_lift(static_cast<float>(e.v) * .5f); } else if (R.tool == Hand && !Z.ways.empty()) lift_roads(static_cast<float>(e.v) * .5f); else if (R.tool == Move) { if (point_at()) point_lift(static_cast<float>(e.v) * .5f); } else if (R.tool == PaveWalk || foot_now()) walk_to(R.walk_wide + static_cast<float>(e.v) * .25f); else if (R.tool == Draw && !R.style) path_to(R.path_wide + static_cast<float>(e.v) * .25f); else if (R.tool == Round && R.circle) circle_wheel(static_cast<float>(e.v)); else if (R.tool == Round) R.radius = std::clamp(R.radius + static_cast<float>(e.v) * 2, 10.f, 80.f); } else if (mount_on()) mount_wheel(static_cast<float>(e.v), e.ctrl, e.alt, e.shift); else if (e.alt) { if (soft_edge()) set_slider(IdSoft, slider(IdSoft) + static_cast<float>(e.v) * .05f); } else if (e.ctrl) set_slider(IdStrength, slider(IdStrength) + static_cast<float>(e.v) * .04f); else if (g_set.tool == Isle && !Paint.on && !W.on && !Pl.on) set_slider(IdIsle, slider(IdIsle) + static_cast<float>(e.v) * .04f); else set_slider(IdSize, slider(IdSize) + static_cast<float>(e.v) * .04f); break;
    case Did::KeyDown: {
        if (e.v <= 0 || e.v > 255) break; if (U.soon) { if (e.v == VK_ESCAPE || e.v == VK_RETURN) { U.soon = false; g_why.head.clear(); } break; } if (Lay.on) { if (e.v == VK_ESCAPE || e.v == VK_RETURN) lay_end(e.v == VK_RETURN); else lay_key(e.v, e.shift); break; } if (AskKey.to >= 0) { if (e.v == VK_ESCAPE || e.v == VK_RETURN) ask_done(e.v == VK_RETURN); break; } if (g_catch >= 0) { catch_down(e.v, held_with(e)); break; } if (Cat.on && !(U.esc || U.quit || U.map_to >= 0) && !e.ctrl && !e.alt && cat_key(e.v)) break; if (U.menu >= 0 && !(U.esc || U.quit || U.map_to >= 0) && !e.ctrl && !e.alt && list_key(e.v)) break; if (U.menu == MItem && !e.ctrl && !e.alt && typed(e.v)) break; if (Pl.typing && !e.ctrl && !e.alt && !(U.esc || U.quit || U.map_to >= 0) && name_key(e.v, e.shift)) break;
        const std::vector<int> lines_ = bounds(e.v, held_with(e)); if (!e.ctrl || lines_[0] >= 0 || e.v == VK_CONTROL) E.held[e.v] = true; for (const int b : lines_) { const int up_ = higher(e.v, b), n = b < 0 && e.v >= '1' && e.v <= '9' ? e.v - '1' : 99; // b: the line of the page Keybinds; n: a number picks a tool
        if (b == BOpen) g_toggle = true; else if (b == BCars) cars_key(); else if (b == BNoclip) turn_opt(Noclip); else if (b == BUnseen) turn_opt(Unseen); else if (b == BSafe) turn_opt(Safe);
        else if (b < 0 && e.ctrl) { if (e.v == 'Z') act(e.shift ? IdRedo : IdUndo); else if (e.v == 'Y') act(IdRedo); else if (e.v == 'S') act(IdSave); else if (const int id_ = !E.settings && has_material(0) ? bar_at(BarSurface, n) : 0; id_ && may_be(id_ - IdSurface)) act(id_); }
        else if (e.v == VK_ESCAPE) { if (U.quit) { if (U.quit == 1) U.quit = 0; } else if (U.map_to >= 0) U.map_to = -1; else if (U.esc) U.esc = false; else if (U.menu >= 0) menu_close(); else if (Arr.on) Arr.on = false; else if (E.hints) E.hints = false; else if (!R.now.empty()) drop_road(); else if (!Z.ways.empty() || !Z.things.empty()) { done_moving(); clear_picks(); } else if (point_at()) { point_done(); point_drop(); } else if (E.has_from) E.has_from = false; else U.esc = true; }
        else if (U.esc || U.quit || U.map_to >= 0) { if (e.v == VK_RETURN && U.esc) U.esc = false; }
        else if (b == BPage) { const int now_ = W.on ? IdSea : C.on ? IdTheme : L.on ? IdThings : R.on ? IdRoads : Paint.on ? IdPaint : Pl.on ? IdPlants : IdGround; int k = tab_place(now_); if (!E.settings) do k = (k + 1) % kTabCount; while (kTabs[g_tabs[k]].id == IdPlayer || kTabs[g_tabs[k]].id == IdSettings || kTabs[g_tabs[k]].id == IdMapPage); act(kTabs[g_tabs[k]].id); } // the next page of the top bar; from Player and Settings back to where one was
        else if (b >= BTerrain && b <= BSettings) { constexpr int page_[] = {IdGround, IdPaint, IdSea, IdRoads, IdThings, IdTheme, IdPlayer, IdSettings}; press_tab(page_[b - BTerrain]); } else if (b == BPlants) press_tab(IdPlants);
        else if (b >= BRoadAsphalt && b <= BPaintGrass) open_folder(b); else if (b == BStar) star_here(under());
        else if (E.settings || C.on) {}
        else if (b == BGround) to_ground();
        else if (b < 0 && e.v == VK_DELETE && R.on && R.tool == Move) point_remove(); else if (R.on && R.tool == Move && up_) point_lift(static_cast<float>(up_) * (e.shift ? .1f : .5f));
        else if (b < 0 && e.v == VK_DELETE && (R.on || L.on)) { if (R.on && circle_away()) break; done_moving(); remove_them(R.on ? Z.ways : std::vector<int>{}, L.on ? Z.things : std::vector<int>{}); }
        else if (mount_on() && !g_looking && mount_key(b)) E.turn_from = now();
        else if (L.on && in_hand() && !g_looking && (b == BTurnLeft || b == BTurnRight)) { turn_things(b == BTurnLeft ? 5.f : -5.f); E.turn_from = now(); }
        else if (R.on && R.tool == Hand && up_) lift_roads(static_cast<float>(up_) * (e.shift ? .25f : 1.f));
        else if (L.on) { if (b == BPrev || b == BNext) act(b == BNext ? IdNext : IdBack); else if (b < 0 && (e.v == VK_UP || e.v == VK_DOWN)) act(e.v == VK_DOWN ? IdNext : IdBack); else if (up_) { raise_things(static_cast<float>(up_) * (e.shift ? .05f : .25f), e.alt); E.rise_key = e.v; E.rise_way = up_; E.rise_from = now(); } else if (const int id_ = bar_at(BarThing, n)) act(id_); }
        else if (R.on && up_) act(up_ > 0 ? IdUp : IdDown); else if (R.on && b < 0 && e.v == VK_RETURN) { if (!R.now.empty()) road_enough(); }
        else if (R.on) { if (const int id_ = bar_at(e.shift && n < Styles ? BarStyle : BarRoad, n)) act(id_); }
        else if (W.on && W.tool == SeaLake && lake_now() && (up_ || (b < 0 && e.v == VK_DELETE))) { if (up_) lake_stand(lake_now()->level + static_cast<float>(up_) * (e.shift ? .1f : .5f)); else lake_away(); }
        else if (W.on) { if (e.shift && n < SeaColours) { W.tool = SeaColour; act(bar_at(BarColour, n)); } else if (const int id_ = bar_at(BarSea, n)) act(id_); }
        else if (const int id_ = bar_at(Paint.on ? BarPaint : Pl.on ? BarPlant : BarLand, n)) act(id_); }
    } break;
    case Did::KeyUp: if (e.v == VK_UP || e.v == VK_DOWN) U.arrow = 0; if (e.v == Lay.key) Lay.key = 0; if (e.v == E.rise_key) E.rise_key = 0; if (e.v > 0 && e.v < 256) { E.held[e.v] = false; if (g_catch >= 0) catch_up(e.v, held_with(e)); } break;
    case Did::Lost: std::memset(E.held, 0, sizeof E.held); Lay.key = E.rise_key = 0; bar_drop(); tall_done(); circle_done(); pier_done(); steep_done(); E.drag = 0; U.arrow = 0; if (E.pressing) { if (picking()) pick_lost(); else if (R.on) road_let_go(); else if (L.on) things_let_go(); else { grow_end(); end_stroke(); } E.pressing = E.painting = false; } break;
    default: break;
    }
    if (U.menu < 0) U.arrow = 0; else if (U.arrow && now() > U.arrow_at) { U.arrow_at = now() + 55; menu_step(U.arrow); } // held: on and on
    if (!E.held[VK_MENU] || g_set.tool != Flatten || W.on || R.on || L.on || C.on || Pl.on) g_took.have = false;
    // flying: the higher, the faster
    const auto way = [&](int a, int b) { return static_cast<float>(held_down(a)) - static_cast<float>(held_down(b)); };
    const float a = way(BFore, BBack), b = way(BRight, BLeft), turn_ = turns_now() && !g_looking ? way(BTurnRight, BTurnLeft) : 0; const auto turns = [](int b) { return turns_now() && !g_looking && K.k[b] && (K.k[b] == K.k[BTurnLeft] || K.k[b] == K.k[BTurnRight]); }; /* a key that turns the thing in the hand does not fly */ const float c = static_cast<float>(held_down(BUp) && !turns(BUp)) - static_cast<float>(held_down(BDown) && !turns(BDown)); if (turn_ != 0 && now() - E.turn_from > 300) turn_it(-turn_ * 90 * dt); if (E.rise_key && (in_hand() || (L.on && !E.settings && L.tool == Row)) && now() - E.rise_from > 300) raise_things(static_cast<float>(E.rise_way) * (E.held[VK_SHIFT] ? .5f : 4.f) * dt, E.held[VK_MENU], true); float ground = height(E.x, E.y);
    if (a != 0 || b != 0 || c != 0) { float f[3]; forward(f); const float v = S.fly * std::clamp((E.z - ground) * .9f, 10.f, 400.f) * (held_down(BFast) ? 3.5f : 1.f) * dt; E.x += (f[0] * a + std::cos(E.turn) * b) * v; E.y += (f[1] * a + std::sin(E.turn) * b) * v; E.z += (f[2] * a + c) * v; ground = height(E.x, E.y); }
    E.z = std::min(over_ground(E.x, E.y, E.z, 1.7f), kFlyTop); // one can fly through a tunnel
    if (g_stroke_sea && !E.drag && !E.pressing && now() - W.at > 700) sea_done(); g_on_water = W.on || R.on || (!L.on && !C.on && !Paint.on && !Pl.on && (g_set.tool == Isle || g_set.tool == Mountain)); E.over_ = E.drag ? E.drag : under(); E.hit = !E.settings && !C.on && !g_looking && !E.over_ && E.mx >= 0 && ground_under(E.mx, E.my, E.at, !R.on ? 0 : R.grab_node || R.grab_way ? R.grab_up : R.tool == Draw ? lift_now() : 0);
    if (R.on && !E.hit && !E.settings && !g_looking && !E.over_ && E.mx >= 0) if (const Near n = near_seen(E.mx, E.my, 14 * std::max(.6f, g_view_h / 1080)); n.any()) { E.hit = true; std::memcpy(E.at, n.at, 12); E.at[2] = height(n.at[0], n.at[1]); } // a bridge in front of the sky
    skin_look(); circle_look(); R.near_ = {}; if (R.on && E.hit && !(R.grab_node || R.grab_way)) R.near_ = snap_road(); if ((Lift.on && now() - Lift.at > 1500) || (Pt.on && now() - Pt.at > 1500) || (Z.burst > 0 && now() - Z.burst > 900)) done_moving();
    if (E.pressing && !E.painting && hand_tool()) hand_press();
    if (picking()) { if (E.pressing) pick_press(); }
    else if (L.on) { if (E.pressing && E.hit) { if (!E.painting) { E.painting = true; things_click(); } else things_drag(); } }
    else if (R.on) { if (E.pressing && E.hit) { if (!E.painting) { E.painting = true; road_click(); } else road_drag(); } }
    else if (E.pressing && skin_press(dt)) {}
    else if (E.pressing && E.hit) {
        const bool first = !E.painting; E.painting = true;
        if (W.on) sea_press(E.at[0], E.at[1], first); else if (Pl.on) plants_press(E.at[0], E.at[1], dt, first); else
        if (Paint.on) { static float saved = 0; saved = first ? dt : saved + dt; const float every = g_set.size > 250 ? .06f : g_set.size > 100 ? .03f : 0; if (first || (saved >= every && g_wait.empty())) { dab_paint(E.at[0], E.at[1], std::min(saved, .25f)); saved = 0; } }
        else if (g_set.tool == Slope) { if (first) { if (!E.has_from) { std::memcpy(E.from, E.at, sizeof E.at); E.has_from = true; say("Now click where the slope should end"); } else if (std::hypot(E.at[0] - E.from[0], E.at[1] - E.from[1]) > 600) say("That is too long: 600 m at most", kRed); else { ramp(E.from, E.at); E.has_from = false; say("There is your slope!"); } } }
        else if (g_set.tool == Mountain) { if (first) mount_click(E.at[0], E.at[1]); }
        else if (g_set.tool == Isle) { if (first) { if (!isle_fits(E.at[0], E.at[1])) say("It needs open sea all around, away from land", kRed); else { grow_isle(E.at[0], E.at[1]); g_seed = g_seed * 48271u % 2147483647u; say("Land ahoy!", kAccent); } } }
        else {
            if (first) { g_took.only = false; g_level = E.at[2]; if (g_set.tool == Roughen) g_seed = g_seed * 48271u % 2147483647u; if (g_set.tool == Flatten && E.held[VK_MENU]) { if (g_took.have) g_level = g_took.at[2]; else { std::memcpy(g_took.at, E.at, sizeof E.at); g_took.have = g_took.only = true; say("Got it: " + length(E.at[2]) + ". Keep Alt held and flatten anywhere", kAccent, 4); } } }
            if (!g_took.only) { static float saved = 0; saved = first ? dt : saved + dt; const float every = g_set.size > 250 ? .05f : g_set.size > 150 ? .03f : 0; if (first || (saved >= every && g_wait.empty())) { dab(E.at[0], E.at[1], std::min(saved, .25f)); saved = 0; if (g_set.tool == Raise || g_set.tool == Lower) { g_uproots = true; static double at = 0; if (now() - at > 120) { at = now(); uproot_near(E.at[0], E.at[1], g_set.size); } } } } // a huge brush works a little less often, and as much more each time; the next touch waits until all tiles have the last one
        }
    }
    if (E.release) { if (picking()) pick_release(); else if (R.on) { road_let_go(); if (R.tool == Move) hand_let_go(); } else if (L.on) things_let_go(); else { grow_end(); end_stroke(); } E.pressing = E.painting = E.release = false; }
    { const float want = sight_now(dt); if (want > 1 && Call().f(want).go(kSight)) g_see = std::min(165 * want, 800.f); else g_see = 165; } // the game shows its fine ground farther out while the editor is open
    { // the last value of both calls says "a cut, as in a film: forget the pictures before". Said at every picture, it made the sea grainy and flicker between two blues while one flew. So it is said only for a real jump
        static float at[3]{}, look[2]{}; const float far_ = std::hypot(E.x - at[0], E.y - at[1], E.z - at[2]), turned = std::max(std::fabs(std::remainder(E.turn - look[0], 2 * kPi)), std::fabs(E.tilt - look[1])); const uint32_t cut = g_cut_cam != E.cam || far_ > 150 || turned > 1.2f;
        g_cut_cam = E.cam; at[0] = E.x; at[1] = E.y; at[2] = E.z; look[0] = E.turn; look[1] = E.tilt; Call().u(E.cam).v(E.x, E.y, E.z).u(cut).go(kCamCoord); Call().u(E.cam).v(E.tilt, 0, E.turn).u(2).u(cut).go(kCamRot);
    }
    { float f[3]; forward(f); const float reach = std::clamp(E.z - ground, 20.f, 90.f); Call().v(E.x + f[0] * reach, E.y + f[1] * reach, ground + 2).v(0, 0, 0).go(kFocus); bring_me(E.x + f[0] * reach, E.y + f[1] * reach, dt); }
    if (g_unsaved && U.quit != 3 && !E.pressing && now() - g_unsaved_since > 60000 && !Saver.busy) save_behind();
    if (E.settings) { if (E.drag != IdHour) E.hour = hour_now(); if (E.tab.has(2) || E.tab.has(3) || E.tab.has(4) || E.tab.has(8)) read_story(); }
    { // the game shows its picture two ticks after its camera was set (measured: 24 to 34 ms), ours comes at once: so what lies over the world is drawn as that camera saw it. Else points and rings run ahead while one moves
        const View v{E.x, E.y, E.z, E.turn, E.tilt}; if (g_views_cam != E.cam) { g_views_cam = E.cam; for (View& q : g_views) q = v; } const View seen = g_views[0]; g_views[0] = g_views[1]; g_views[1] = v;
        E.x = seen.x; E.y = seen.y; E.z = seen.z; E.turn = seen.turn; E.tilt = seen.tilt; picture(); E.x = v.x; E.y = v.y; E.z = v.z; E.turn = v.turn; E.tilt = v.tilt; } { std::lock_guard g(g_shown_lock); if (g_bare) g_make.clear(); g_shown = g_make; }
}
void VISE_CALL key_pressed(void*, uint32_t vk, int32_t is_down, uint32_t mods) // the editor is closed: its own window hears them otherwise
{
    if (!is_down || playing() || (mods & VISE_KEY_MOD_REPEAT) || g_open || g_over) return; const int v = static_cast<int>(vk), m = (mods & VISE_KEY_MOD_CTRL ? kCtrl : 0) | (mods & VISE_KEY_MOD_ALT ? kAlt : 0) | (mods & VISE_KEY_MOD_SHIFT ? kShift : 0), key_[] = {g_open_key, g_noclip_key, g_unseen_key, g_safe_key}; bool any = false;
    for (const int want : {v | m, !(m & ~kShift) ? v : 0}) /* Shift alone: one runs meanwhile */ { if (any || !want) continue; for (int i = 0; i < 4; ++i) if (key_[i] == want) { any = true; if (i == 0) g_toggle = true; else g_opt_pressed |= 1u << (i == 1 ? Noclip : i == 2 ? Unseen : Safe); } }
}
void turn_opt(int o)
{
    S.o[o] = !S.o[o]; settings_changed(); if (g_open) { say(opt_name(o) + (S.o[o] ? " is on when you close the editor" : " is off"), kAccent); return; } g_told_opt = o; g_tell.clear(); E.say_until = now() + 2500; log("[Sculptor] %s by key: %s", kOption[o].key, S.o[o] ? "on" : "off");
}
void editor_tick(float dt)
{ g_ticked = now();
    { static int ticks = 0; if (ticks < 240 && ++ticks == 240) g_in_world = true; static bool told = false; if (g_arrived && !told) { told = true; news("here", "ready"); } } // the launcher says "Have fun" once the character is there, not while the game still brings them to the map
    story_tick(); arrive_tick(); pause_tick(); if (g_toggle.exchange(false) && !playing()) { if (g_open) leave_editor(); else { int32_t menu = 0; g_host->is_menu_open(g_host->ctx, &menu); if (!menu && g_arrived && !covered()) open_editor(); } } // not over a loading screen
    if (const uint32_t o = g_opt_pressed.exchange(0); o && !g_open && g_arrived && !P.landing) { int32_t menu = 0; g_host->is_menu_open(g_host->ctx, &menu); for (const int i : {int{Noclip}, int{Unseen}, int{Safe}}) if (!menu && (o >> i & 1)) turn_opt(i); }
    static bool note = false; if (!g_open) { // noclip has just changed; and, if one wants it, how to get into the editor and out of all this
        const bool news = now() < E.say_until, line_ = S.line && !playing() && g_isle.ok && g_arrived && !covered(); if (note || news || line_) {
            g_make.clear(); if (g_view_h > 100) { const float s = std::max(.6f, g_view_h / 1080); if (news && !g_tell.empty()) { const float w = wide(g_tell, 18 * s) + 40 * s; box(g_view_w / 2 - w / 2, 78 * s, w, 44 * s, kPanel, 14 * s); words(g_view_w / 2, 89 * s, g_tell, 18 * s, kText, VISE_TEXT_WEIGHT_SEMIBOLD, VISE_TEXT_ALIGN_CENTER); } else if (news) { const float w = 250 * s; box(g_view_w / 2 - w / 2, 78 * s, w, 44 * s, kPanel, 14 * s); words(g_view_w / 2, 89 * s, opt_name(g_told_opt) + (S.o[g_told_opt] ? " on" : " off"), 18 * s, S.o[g_told_opt] ? kAccent : kText, VISE_TEXT_WEIGHT_SEMIBOLD, VISE_TEXT_ALIGN_CENTER); }
                if (line_) { const std::string a = key_name(K.k[BOpen]), b = "Opens the editor.  To play without it, close the game and start the save using " + g_port + "."; const float x = 24 * s, z = 20 * s, wa = std::max(32 * s, wide(a, z) + 16 * s), w = 8 * s + wa + 12 * s + wide(b, z) * .87f + 14 * s; /* seen in the game: its letters are that much narrower */ box(x, 20 * s, w, 46 * s, {kPanel.r, kPanel.g, kPanel.b, .72f}, 11 * s); box(x + 8 * s, 27 * s, wa, 32 * s, {kFieldNear.r, kFieldNear.g, kFieldNear.b, .9f}, 7 * s); words(x + 8 * s + wa / 2, 30 * s, a, z, kText, VISE_TEXT_WEIGHT_SEMIBOLD, VISE_TEXT_ALIGN_CENTER); words(x + wa + 20 * s, 30 * s, b, z, kText); } }
            note = news || line_; std::lock_guard g(g_shown_lock); g_shown = g_make; g_note = note; } }
    if (g_open) { no_police(true); edit(dt); } else if (P.landing) land_me(dt); else if (!P.held) { character(dt); swap_tick(); }
    limits_tick(); room_tick(); notices_tick(); idle_tick(); wind_tick(); prompts_tick(); gates_tick(); mount_tick(); plants_tick(); tend_things(); strips_tick(); lamps_tick(); shine_tick(); lakes_tick(); lake_look(); sea_live_tick(g_open && W.on && !E.settings && !B.step && !Go.step); saver_tick(); /* also with the editor closed: closing it saves */ build_tick(); get_tick(); quit_tick(); go_tick(); word_tick(); cars_tick(); map_tick(); theme_tick(); trees_tick(); clock_and_file();
    follow_up();
}
