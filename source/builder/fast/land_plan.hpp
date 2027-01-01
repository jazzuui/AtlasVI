// land_plan.hpp: puts a land out of land_maker.hpp into a new map: writes the plan as the editor saves it (plan.json, terrain.bin, paint.bin, rock.bin, plants.bin), so the editor opens it and the builder builds it like any other work.
//   const land_maker::Where w{-6144, -5120, 16384, 12288, 2048, 1024};    // the map's area (west, south, width, height) and where one arrives, from map.ini and ground.ini
//   land_maker::put(land, w, folder, brushes, 4, nullptr, &told);          // brushes: Building Kit\Assets\Plants\Brushes.txt, or empty: then the land has its leaves but no trees yet
// The land is moved so that its arrival spot lies where one arrives on every map. A folder with a plan in it is left alone.
#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <initializer_list>
#include <string>
#include <system_error>
#include <utility>
#include "land_arches.hpp"

namespace land_maker
{
struct Where { int x0 = 0, y0 = 0, w = 0, h = 0, sx = 0, sy = 0; }; // metres
struct Put { int mx = 0, my = 0, ax = 0, ay = 0, fields = 0, trees = 0, plants = 0; float az = 0; int arches = 0; }; // the land's middle in the world; where one arrives on it, seen from its middle; how much was written
enum Answer { Good, Stopped, TooSmall, CannotWrite, HasPlan };  // what put gives back. TooSmall: this map has no room for a land of this size
constexpr const char* kRock[6] = {"grey", "brown", "sandstone", "slate", "massive", "craggy"}; // as rock.hpp and rock.py call them
inline bool fits(int size, int w, int h) { const int all = 2 * kHalf[std::clamp(size, 0, Sizes - 1)]; return all <= w && all <= h; }

inline bool place(const Land& l, const Where& m, Put& o) // where on the map the land comes to lie
{
    if (!fits(l.w.size, m.w, m.h)) return false; const auto even = [](int v) { return v >= 0 ? v / 2 * 2 : -((1 - v) / 2 * 2); }; // whole steps of 2 m: then the finest ground has its points where the land has its own
    const int x0 = even(m.x0 + 1) + l.half, x1 = even(m.x0 + m.w) - l.half, y0 = even(m.y0 + 1) + l.half, y1 = even(m.y0 + m.h) - l.half; o.ax = l.ax; o.ay = l.ay; o.mx = even(m.sx - l.ax); o.my = even(m.sy - l.ay); if (o.mx >= x0 && o.mx <= x1 && o.my >= y0 && o.my <= y1) { o.az = l.metre(o.ax, o.ay); return true; }
    const Recipe r = recipe(l.w); float best = -1e9f; for (int j = 8; j + 8 < l.n; j += 4) for (int i = 8; i + 8 < l.n; i += 4) { // a small map: the best spot among those that can lie where one arrives
        const int x = 2 * i - l.half, y = 2 * j - l.half, X = even(m.sx - x), Y = even(m.sy - y); if (X < x0 || X > x1 || Y < y0 || Y > y1) continue; const float z = l.at(i, j); if (z < 1 || l.lake(static_cast<float>(x), static_cast<float>(y))) continue; float steep = 0; for (int b = -6; b <= 6; b += 3) for (int a = -6; a <= 6; a += 3) steep = std::max(steep, l.slope(i + a, j + b));
        const Look& q = l.look[static_cast<size_t>(j) * static_cast<size_t>(l.n) + static_cast<size_t>(i)]; const float v = -500 * steep - .4f * std::fabs(static_cast<float>(q.shore) - r.beach - 55) - .3f * z - .2f * q.wood; if (v > best) best = v, o.ax = x, o.ay = y, o.mx = X, o.my = Y; }
    if (best < -1e8f) o.mx = std::clamp(o.mx, x0, x1), o.my = std::clamp(o.my, y0, y1), o.ax = m.sx - o.mx, o.ay = m.sy - o.my; o.az = l.metre(o.ax, o.ay); return true; // nothing of it can lie there: one arrives in the sea, as on a map without land
}

// ---- plants ----
struct Plant_ { float x, y, z; uint16_t kind; uint8_t turn, size; uint32_t tint; }; static_assert(sizeof(Plant_) == 20); // the same in plants.bin
struct Brush { std::vector<std::pair<uint16_t, int>> tree, low; int trees = 0, lows = 0; float vary = .5f; uint16_t pick(const std::vector<std::pair<uint16_t, int>>& l, int all, float luck) const { int n = static_cast<int>(luck * static_cast<float>(all)); for (const auto& [k, c] : l) if ((n -= c) < 0) return k; return l.back().first; } }; // its trees and what grows between them, each with how often it comes
struct Brushes { std::vector<uint64_t> kinds; Brush of[3]; }; // for the forest, the beaches and the oasis (Tree::kind)
constexpr const char* kForest[Styles][3] = { // names of brushes in Brushes.txt
    {"Rainforest", "Palm beach", "Palm beach"}, {"Oak wood", "Palm beach", "Palm beach"}, {"Rainforest", "Palm beach", "Palm beach"}, {"Rainforest", "Palm beach", "Palm beach"}, {"Rainforest", "Palm beach", "Palm beach"}, {"Oak wood", "Palm beach", "Palm beach"}, {"Sabal grove", "Palm beach", "Sabal grove"}, {"Pine forest", "Pine forest", "Pine forest"}};
inline bool read_brushes(const std::filesystem::path& file, int style, Brushes& o) // false: there is no such file, or a brush is missing in it
{
    std::FILE* f = nullptr;
#if defined(_MSC_VER)
    if (_wfopen_s(&f, file.c_str(), L"rb")) f = nullptr;
#else
    f = std::fopen(file.c_str(), "rb");
#endif
    if (!f) return false; std::string all; char b[4096]; for (size_t n; (n = std::fread(b, 1, sizeof b, f)) > 0;) all.append(b, n); std::fclose(f); std::string now; for (size_t a = 0; a < all.size();) {
        size_t e = all.find('\n', a); if (e == std::string::npos) e = all.size(); std::string l = all.substr(a, e - a); a = e + 1; while (!l.empty() && static_cast<unsigned char>(l.back()) <= ' ') l.pop_back(); if (l.empty() || l[0] == ';') continue; if (l[0] == '[') { now = l.substr(1, l.find(']') - 1); continue; }
        for (int k = 0; k < 3; ++k) { if (now != kForest[style][k]) continue; Brush& u = o.of[k]; if (l.rfind("0x", 0) == 0) { // 0x<16 digits> <how often>  <what>, <n> m high
                char* end = nullptr; const uint64_t m = std::strtoull(l.c_str(), &end, 16); const int often = end ? static_cast<int>(std::strtol(end, &end, 10)) : 0; const size_t c = l.rfind(", "); const float high = c == std::string::npos ? 0 : static_cast<float>(std::atof(l.c_str() + c + 2)); if (!m || often < 1) continue; size_t i = 0; while (i < o.kinds.size() && o.kinds[i] != m) ++i; if (i == o.kinds.size()) o.kinds.push_back(m);
                if (high >= 4.5f) u.tree.emplace_back(static_cast<uint16_t>(i), often), u.trees += often; else u.low.emplace_back(static_cast<uint16_t>(i), often), u.lows += often; }
            else if (const size_t v = l.find("variation="); v != std::string::npos) u.vary = std::clamp(static_cast<float>(std::atof(l.c_str() + v + 10)), 0.f, 1.f); } }
    return !o.of[0].tree.empty() && !o.of[1].tree.empty() && !o.of[2].tree.empty();
}
inline float level(const Land& l, float x, float y) { const int i = down(x), j = down(y); const float u = x - static_cast<float>(i), v = y - static_cast<float>(j); return (l.metre(i, j) * (1 - u) + l.metre(i + 1, j) * u) * (1 - v) + (l.metre(i, j + 1) * (1 - u) + l.metre(i + 1, j + 1) * u) * v; } // the ground as the editor sees it
inline std::vector<Plant_> planted(const Land& l, const Put& at, const Brushes& b, int* trees) // the trees of grow() with real plants, and what grows between them, as the Forest tool does it
{
    std::vector<Plant_> o; const uint32_t seed = lot(static_cast<int>(l.w.seed), l.w.style, 4321u); const auto ground = [&](float x, float y) { return level(l, x, y); };
    const auto put = [&](uint16_t kind, float x, float y, int i, uint32_t s, float vary, float size) { o.push_back({x + static_cast<float>(at.mx), y + static_cast<float>(at.my), ground(x, y), kind, static_cast<uint8_t>(lot(i, 1, s) >> 24), static_cast<uint8_t>(std::clamp(static_cast<int>(100 * size * (1 + (2 * chance(i, 2, s) - 1) * .4f * vary) + .5f), 40, 250)), 0xFFFFFFFFu}); };
    const std::vector<Tree> all = grow(l); int many = 0; for (size_t t = 0; t < all.size(); ++t) { const Tree& q = all[t]; if (l.on_rock(q.x, q.y, 1.5f)) continue; ++many; const Brush& u = b.of[q.kind]; const int i = static_cast<int>(t); put(u.pick(u.tree, u.trees, chance(i, 3, seed)), q.x, q.y, i, seed, u.vary, 1);
        if (u.low.empty()) continue; const float few = std::min(q.kind == 0 ? 2.f : 1.2f, static_cast<float>(u.lows) / static_cast<float>(u.trees)); const int n = static_cast<int>(few + chance(i, 4, seed)); for (int e = 0; e < n; ++e) { const float a = chance(i, 10 + e, seed), d = 1.3f + 5 * chance(i, 20 + e, seed), x = q.x + d * swing4(a), y = q.y + d * swing(a), z = l.height(x, y); if (z < 1.2f) continue; if (const Lake* const w = l.lake(x, y); w && z < w->level + .2f) continue; if (l.on_rock(x, y, 0)) continue; put(u.pick(u.low, u.lows, chance(i, 30 + e, seed)), x, y, i, seed + 7 + static_cast<uint32_t>(e), u.vary, 1); } }
    constexpr size_t kAll = 900000; if (o.size() > kAll) { const float keep = static_cast<float>(kAll) / static_cast<float>(o.size()); size_t n = 0; for (size_t i = 0; i < o.size(); ++i) if (chance(static_cast<int>(i), 5, seed + 99) < keep) o[n++] = o[i]; o.resize(std::min(n, kAll)); } if (trees) *trees = many; return o; // a map holds a million: a very big island has its woods a little thinner everywhere
}

// ---- the arches of rock ----
inline uint64_t named(const char* name) // the number of a file's name of up to 15 small letters, as the game counts it: MurmurHash3, 128 bits, the first half
{
    const auto turn = [](uint64_t v, int r) { return v << r | v >> (64 - r); }; const auto last = [](uint64_t v) { v = (v ^ v >> 33) * 0xFF51AFD7ED558CCDull; v = (v ^ v >> 33) * 0xC4CEB9FE1A85EC53ull; return v ^ v >> 33; }; constexpr uint64_t a = 0x87C37B91114253D5ull, b = 0x4CF5AD432745937Full; uint64_t k[2]{}; uint64_t n = 0; for (; name[n] && n < 16; ++n) k[n / 8] |= static_cast<uint64_t>(static_cast<unsigned char>(name[n])) << (8 * (n % 8));
    uint64_t h = turn(k[0] * a, 31) * b ^ n, g = turn(k[1] * b, 33) * a ^ n; h += g; g += h; return last(h) + last(g);
}
inline uint64_t arch_model(int form, int rock) { static constexpr const char* kCell[] = {"n16_w05", "n15_w06", "n16_w06"}; const int i = form + 32 * rock; char t[24]; std::snprintf(t, sizeof t, "%s_%03d_hd", kCell[i / 64], i % 64 + 1); return named(t); } // the arch in this kind of rock (arches.py: name)
inline bool in_arch(const Arch& a, float x, float y, float z) // nothing grows out of its rock, nor in the way under it. x, y: from the land's middle; z: the ground there
{
    const Form& f = kForm[a.form]; const float c = swing4(a.turn / 360), s = swing(a.turn / 360), dx = x - a.x, dy = y - a.y, u = dx * c + dy * s, v = dy * c - dx * s, out = 3; if (u > f.l + 1 && u < std::min(f.r, 14.f) - 1 && std::fabs(v) < 30) return true; /* one can look and walk through */ return z < a.z + .7f * static_cast<float>(f.top) && u > static_cast<float>(f.a.x0) - out && u < static_cast<float>(f.b.x1 < 0 ? 11 /* the roof hangs over */ : f.b.x1) + out && v > static_cast<float>(std::min(f.a.y0, f.b.y0)) - out && v < static_cast<float>(std::max(f.a.y1, f.b.y1)) + out;
}
// ---- the files ----
inline uint64_t marked(std::initializer_list<const std::vector<uint8_t>*> l) // the mark the editor gives such files (steps.inl)
{
    uint64_t h = 0xCBF29CE484222325ull; for (const auto* s : l) { size_t i = 0; for (; i + 8 <= s->size(); i += 8) { uint64_t v; std::memcpy(&v, s->data() + i, 8); h = (h ^ v) * 0x100000001B3ull; h ^= h >> 29; } for (; i < s->size(); ++i) h = (h ^ (*s)[i]) * 0x100000001B3ull; h = (h ^ s->size()) * 0x100000001B3ull; } return h;
}
inline bool save_(const std::filesystem::path& to, const void* d, size_t n) // a new file first, then its name: nobody ever finds half of one
{
    std::filesystem::path t = to; t += ".new"; std::FILE* f = nullptr;
#if defined(_MSC_VER)
    if (_wfopen_s(&f, t.c_str(), L"wb")) f = nullptr;
#else
    f = std::fopen(t.c_str(), "wb");
#endif
    if (!f) return false; const bool good = std::fwrite(d, 1, n, f) == n; if (std::fclose(f) || !good) return false; std::error_code e; std::filesystem::rename(t, to, e); return !e;
}
template <class T> struct Fields { std::vector<std::array<int, 2>> at; std::vector<uint8_t> bytes; }; // the fields in which something is, and what lies in them
template <class T, class F> Fields<T> fields(const Land& l, const Put& p, int threads, const F& f) // f(x, y): what belongs to this metre, seen from the land's middle; 0: nothing
{
    const auto field = [](int v) { return v >= 0 ? v / 64 : -((63 - v) / 64); }; const int i0 = field(p.mx - l.half), i1 = field(p.mx + l.half - 1), j0 = field(p.my - l.half), j1 = field(p.my + l.half - 1), w = i1 - i0 + 1, h = j1 - j0 + 1, all = w * h, south = std::clamp(-j0, 0, h); const auto row = [&](int k) { const int n = k % h; return j0 + (n < h - south ? south + n : n - (h - south)); }; /* the editor's own order: in each column those south of 0 come last */ std::vector<std::vector<T>> d(static_cast<size_t>(all)); std::atomic<int> next{0};
    const auto work = [&] { std::vector<T> v(4096); for (int k; (k = next++) < all;) { const int fi = i0 + k / h, fj = row(k); bool some = false; for (int b = 0; b < 64; ++b) for (int a = 0; a < 64; ++a) { const int x = fi * 64 + a - p.mx, y = fj * 64 + b - p.my; const T t = x < -l.half || y < -l.half || x >= l.half || y >= l.half ? T(0) : f(x, y); v[static_cast<size_t>(b * 64 + a)] = t; some = some || t != T(0); } if (some) d[static_cast<size_t>(k)] = v; } };
    std::vector<std::thread> t; try { for (int i = 1; i < threads; ++i) t.emplace_back(work); } catch (...) {} work(); for (std::thread& q : t) q.join(); Fields<T> o; for (int k = 0; k < all; ++k) if (const auto& v = d[static_cast<size_t>(k)]; !v.empty()) { o.at.push_back({i0 + k / h, row(k)}); const size_t n = o.bytes.size(); o.bytes.resize(n + 4096 * sizeof(T)); std::memcpy(o.bytes.data() + n, v.data(), 4096 * sizeof(T)); } return o;
}
inline Answer put(const Land& l, const Where& m, const std::filesystem::path& folder, const std::filesystem::path& brushes, int threads = 4, const std::atomic<bool>* stop = nullptr, Put* told = nullptr, const std::string& now = "")
{
    Put p; if (l.z.empty()) return Stopped; if (!place(l, m, p)) return TooSmall; std::error_code e; std::filesystem::create_directories(folder, e); if (std::filesystem::exists(folder / "plan.json", e)) return HasPlan; const auto over_ = [&] { return stop && stop->load(); }; char t[400];
    const Fields<float> land = fields<float>(l, p, threads, [&](int x, int y) { const float z = l.metre(x, y) - kFloor; return z > 1e-3f ? z : 0.f; }); if (over_()) return Stopped; const Fields<uint32_t> soil = fields<uint32_t>(l, p, threads, [&](int x, int y) { return l.soil(x, y); }); if (over_()) return Stopped;
    Fields<uint16_t> rock; if (recipe(l.w).crater > 0) rock = fields<uint16_t>(l, p, threads, [&](int x, int y) { const uint32_t much = l.stone(x, y); return static_cast<uint16_t>(much ? much << 8 | static_cast<uint32_t>(l.rock + 1) : 0u); }); if (over_()) return Stopped;
    Brushes b; std::vector<Plant_> plants; if (!brushes.empty() && read_brushes(brushes, l.w.style, b)) plants = planted(l, p, b, &p.trees); const std::vector<Arch> stones = arches(l, static_cast<float>(p.ax), static_cast<float>(p.ay)); p.arches = static_cast<int>(stones.size()); std::erase_if(plants, [&](const Plant_& q) { return std::any_of(stones.begin(), stones.end(), [&](const Arch& a) { return in_arch(a, q.x - static_cast<float>(p.mx), q.y - static_cast<float>(p.my), q.z); }); }); p.plants = static_cast<int>(plants.size()); p.fields = static_cast<int>(land.at.size()); if (over_()) return Stopped;
    const auto list = [&](const std::vector<std::array<int, 2>>& a) { std::string s; for (const auto& q : a) { std::snprintf(t, sizeof t, "%s[%d, %d]", s.empty() ? "" : ", ", q[0], q[1]); s += t; } return s; }; std::string saved = now; if (saved.empty()) { const std::time_t c = std::time(nullptr); std::tm g{};
#if defined(_MSC_VER)
        gmtime_s(&g, &c);
#else
        gmtime_r(&c, &g);
#endif
        std::strftime(t, sizeof t, "%Y-%m-%dT%H:%M:%S+00:00", &g); saved = t; }
    std::string j = "{\n  \"format\": \"island-edit\", \"version\": 1, \"stand\": 3, \"saved\": \"" + saved + "\",\n"; std::snprintf(t, sizeof t, "  \"base\": {\"name\": \"empty\", \"grid\": \"flat\", \"crc32\": \"0\", \"window\": [%d, %d, %d, %d]},\n", m.x0, m.y0, m.x0 + m.w, m.y0 + m.h); j += t;
    j += "  \"terrain\": {\"file\": \"terrain.bin\", \"fields\": [" + list(land.at) + "]},\n  \"paint\": {\"file\": \"paint.bin\", \"kinds\": [\"golden sand\", \"mossy sand\", \"fresh grass\", \"jungle leaves\"], \"fields\": [" + list(soil.at) + "]},\n  \"roads\": {\n    \"removed\": [],\n    \"nodes\": [],\n    \"ways\": []\n  },\n  \"things\": ["; for (const Arch& a : stones) { std::snprintf(t, sizeof t, "%s\n    {\"model\": \"0x%016llX\", \"at\": [%.3f, %.3f, %.3f], \"heading\": %.2f, \"up\": %.3f, \"free\": 0, \"group\": \"\"}", &a == &stones[0] ? "" : ",", static_cast<unsigned long long>(arch_model(a.form, l.rock)), static_cast<double>(a.x) + p.mx, static_cast<double>(a.y) + p.my, static_cast<double>(a.z), static_cast<double>(a.turn), static_cast<double>(a.z - level(l, a.x, a.y))); j += t; } j += stones.empty() ? "],\n" : "\n  ],\n";
    if (!plants.empty()) { j += "  \"plants\": {\"file\": \"plants.bin\", \"kinds\": ["; for (size_t i = 0; i < b.kinds.size(); ++i) { std::snprintf(t, sizeof t, "%s\"%016llX\"", i ? ", " : "", static_cast<unsigned long long>(b.kinds[i])); j += t; } j += "]},\n"; }
    j += "  \"theme\": null,\n  \"sea\": {\"calm_coast\": true, \"zones\": []"; if (!l.lakes.empty()) { j += ", \"lakes\": ["; const char* gap = ""; for (const Lake& q : l.lakes) { std::snprintf(t, sizeof t, "%s{\"at\": [%.2f, %.2f], \"level\": %.3f, \"water\": [", gap, static_cast<double>(q.x) + p.mx, static_cast<double>(q.y) + p.my, static_cast<double>(q.level)); j += t; gap = ""; for (const auto& w : q.water) { std::snprintf(t, sizeof t, "%s[%d, %d, %d, %d]", gap, w[0] + p.mx, w[1] + p.my, w[2] + p.mx, w[3] + p.my); j += t; gap = ", "; } j += "]}"; gap = ", "; } j += "]"; } j += "},\n";
    std::snprintf(t, sizeof t, "  \"rock\": {\"steep\": %d, \"kind\": \"%s\"", l.degrees, kRock[l.rock]); j += t; if (!rock.at.empty()) { j += ", \"kinds\": ["; for (int i = 0; i < 6; ++i) j += std::string(i ? ", \"" : "\"") + kRock[i] + "\""; j += "], \"file\": \"rock.bin\", \"mark\": \"" + std::to_string(marked({&rock.bytes})) + "\", \"fields\": [" + list(rock.at) + "]"; }
    std::snprintf(t, sizeof t, "},\n  \"land\": {\"seed\": %u, \"style\": \"%s\", \"size\": \"%s\", \"high\": %.2f, \"ragged\": %.2f, \"wood\": %.2f},\n  \"islands\": []\n}\n", l.w.seed, kStyle[l.w.style], kSize[l.w.size], static_cast<double>(l.w.high), static_cast<double>(l.w.ragged), static_cast<double>(l.w.wood)); j += t; // "land" is only a note: the editor and the builder do not ask for it. The map's own settings (fog, border) are not named: they are the editor's, and it begins with its usual ones
    const bool good = save_(folder / "terrain.bin", land.bytes.data(), land.bytes.size()) && save_(folder / "paint.bin", soil.bytes.data(), soil.bytes.size()) && (rock.at.empty() || save_(folder / "rock.bin", rock.bytes.data(), rock.bytes.size())) && (plants.empty() || save_(folder / "plants.bin", plants.data(), plants.size() * sizeof(Plant_))) && save_(folder / "plan.json", j.data(), j.size()); if (told) *told = p; return good ? Good : CannotWrite;
}
} // namespace land_maker
