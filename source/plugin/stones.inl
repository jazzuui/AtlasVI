// stones.inl: rock in a map's plan, and rock painted by hand. How it gets onto the land: rock.inl
// "rock": {"steep": 42, "kind": "grey"} = land steeper than this is rock by itself; without "steep" only what was painted is. Painted: "file", "mark" and "fields", in rock.bin 64 x 64 numbers a field, two bytes each: which rock (and, four bits higher, which one the place has by itself: rock.hpp), how much. No such line: a map without rock.
int kind_of_stone(const std::string& s) { for (int i = 0; i < rock::kKinds; ++i) if (s == kStone[i]) return i; return 0; }
bool read_rock(const J& j, const std::wstring& from, Rock& r, StoneStroke& hand) // false: what was painted cannot be read
{
    r = {}; hand.clear(); if (j["steep"].k == '0') { r.on = true; r.steep = std::clamp(j["steep"].i(42), kSteepLeast, kSteepMost); } if (r.on || !j["kind"].s.empty()) r.kind = kind_of_stone(j["kind"].s); /* a map without any word about rock begins with the brown one */ const auto& f = j["fields"].a; if (f.empty()) return true;
    std::array<uint8_t, 16> is{}; const auto& names = j["kinds"].a; for (size_t i = 0; i < names.size() && i < 14; ++i) is[i + 1] = static_cast<uint8_t>(kind_of_stone(names[i].s) + 1); std::array<uint8_t, 16> own = is; is[rock::kNoRock] = rock::kNoRock; own[15] = 0; /* 255 is "no rock" in plans from before 2026-12-31: the same */ // the kinds may stand in another order in a plan from another version
    std::string b; if (!read_all(from + L"\\rock.bin", b) || b.size() != f.size() * sizeof(StoneField)) return false; for (size_t i = 0; i < f.size(); ++i) { if (f[i].a.size() != 2) return false; StoneField& s = hand[key(f[i].a[0].i(), f[i].a[1].i())]; std::memcpy(s.data(), b.data() + i * sizeof(StoneField), sizeof(StoneField)); for (uint16_t& v : s) v = static_cast<uint16_t>((is[v & 15] ? (v & 0xFF00) | is[v & 15] : 0) | own[v >> 4 & 15] << 4); } return true;
}
bool stone_told(uint16_t v) { return (v & 15 && v >> 8) || v & 0xF0; }
std::string rock_text(std::string* bin) // empty: no rock
{
    std::vector<int64_t> keys; for (const auto& [k, f] : g_stone) if (std::any_of(f.begin(), f.end(), stone_told)) keys.push_back(k); std::sort(keys.begin(), keys.end()); if (!g_rock.on && keys.empty()) return {};
    std::string o = "{"; if (g_rock.on) o += "\"steep\": " + std::to_string(g_rock.steep) + ", "; o += "\"kind\": \"" + std::string(kStone[g_rock.kind]) + "\""; if (keys.empty()) return o + "}"; std::string l; for (const int64_t k : keys) { bin->append(reinterpret_cast<const char*>(g_stone[k].data()), sizeof(StoneField)); char t[60]; std::snprintf(t, sizeof t, "%s[%d, %d]", l.empty() ? "" : ", ", static_cast<int>(k >> 32), static_cast<int>(static_cast<uint32_t>(k))); l += t; }
    o += ", \"kinds\": ["; for (int i = 0; i < rock::kKinds; ++i) o += (i ? ", \"" : "\"") + std::string(kStone[i]) + "\""; return o + "], \"file\": \"rock.bin\", \"mark\": \"" + std::to_string(mark_of({bin})) + "\", \"fields\": [" + l + "]}";
}
constexpr const char* kStonePicture[rock::kKinds] = {"060e4f9e406374c4", "9ad9ed3146ad5f54", "3556549b17268ae7", "2c7f55e9f7a8e734", "0d9e09c4f29bd130", "193f17c9eb6b7839"}; // the colour pictures of the rocks, as rock.py knows them: the map has to name them, else the game draws them pale
void read_ground_look() // what the paint of this map's ground does, out of the shell its pieces are made from (<world>\ground). A map without one can't have rock
{
    g_ground_look = {}; g_looks.clear(); const size_t e = g_isle.built.find_last_of(L'\\'); if (e == std::wstring::npos) return; const std::wstring d = g_isle.built.substr(0, e) + L"\\ground\\"; std::string b, j; if (!read_all(d + L"piece.bin", b) || b.size() < 1024) return;
    const auto lead = [&](size_t o) { uint64_t v = 0; if (o + 8 <= b.size()) std::memcpy(&v, b.data() + o, 8); return v >= 0x50000000 && v - 0x50000000 < b.size() ? static_cast<size_t>(v - 0x50000000) : b.size(); }; const size_t block = lead(lead(lead(lead(0x10) + 0x10)) + 8) + 16; if (block + 736 > b.size()) return;
    float f[184]; std::memcpy(f, b.data() + block, 736); for (int i = 0; i < 4; ++i) { const int v = static_cast<int>(f[36 + i]); if (v != 1 && v != 2) return; g_ground_look.layout[i] = v; } g_ground_look.counts = f[124] > .5f; g_ground_look.often = g_ground_look.counts ? f[116] : 1; if (!(g_ground_look.often > .1)) return;
    if (read_all(d + L"piece.json", j)) { Reader r{j}; const J q = r.read(); const auto& s = q["soft"].a; if (!r.bad && s.size() > 2) for (size_t i = 0; i < 2; ++i) g_ground_look.small[i] = s[s.size() - 2 + i].f(1); constexpr size_t many = sizeof(shade::Numbers) / 4; if (!r.bad && s.size() == many) { float v[many]; for (size_t i = 0; i < many; ++i) v[i] = s[i].f(1); std::memcpy(&g_ground_look.shade, v, sizeof v); g_ground_look.soft = v[0] > .1f; } } j.clear(); // the light of the ground: also for a map that can't have rock
    g_ground_look.ready = false; if (read_all(g_isle.built.substr(0, e) + L"\\heights.txt", j)) { std::transform(j.begin(), j.end(), j.begin(), [](char c) { return static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }); g_ground_look.ready = std::all_of(std::begin(kStonePicture), std::end(kStonePicture), [&](const char* n) { return j.find("u " + std::string(n)) != std::string::npos; }); } j.clear(); if (char no[4]{}; !g_ground_look.ready && GetEnvironmentVariableA("ATLASVI_ROCK", no, sizeof no) == 1 && no[0] == '0') return; // the start script has tried: this map can't
    j.clear(); if (read_all(d + L"no-rock.txt", j)) { g_ground_look.moved = true; for (size_t i = 0; i + 16 <= j.size(); ++i) { const std::string s = j.substr(i, 16); char* end_ = nullptr; const uint64_t n = std::strtoull(s.c_str(), &end_, 16); if (end_ == s.c_str() + 16) g_ground_look.bare.push_back(n); while (i < j.size() && j[i] != '\n') ++i; } std::sort(g_ground_look.bare.begin(), g_ground_look.bare.end()); } // only a map that began with land of its own has this list
    g_ground_look.known = true; if (!read_looks(d + L"rocks.bin")) log("[Sculptor] no list of the rocks' paints: new rock shows only its color until the map is saved");
}
std::optional<StoneStroke> g_stroke_stone; std::optional<Rock> g_stroke_rock; // as they were before this stroke
std::unordered_map<int64_t, std::array<uint8_t, 64 * 64>> g_stone_over; // how much of this stroke has gone over a place
StoneField& touch_stone(int fi, int fj)
{
    const int64_t k = key(fi, fj); const auto [f, fresh] = g_stone.try_emplace(k); if (fresh) f->second.fill(0); if (!g_stroke_stone) { g_stroke_stone.emplace(); g_stone_over.clear(); } if (!g_stroke_stone->count(k)) g_stroke_stone->emplace(k, f->second); return f->second;
}
std::array<uint8_t, 64 * 64>& over_stone(int fi, int fj) { const auto [f, fresh] = g_stone_over.try_emplace(key(fi, fj)); if (fresh) f->second.fill(0); return f->second; }
void touch_rock() { if (!g_stroke_rock) g_stroke_rock = g_rock; }
void stone_fields(const StoneStroke& s) { for (const auto& [k, f] : s) tiles_round(static_cast<float>(static_cast<int>(k >> 32) * 64 + 32), static_cast<float>(static_cast<int>(static_cast<uint32_t>(k)) * 64 + 32), 34, wait_for); }
void rock_again() // another steepness or another rock: every piece with land looks again
{
    for (const Fields* m : {static_cast<const Fields*>(&g_change), static_cast<const Fields*>(&g_fit)}) for (const auto& [k, f] : *m) tiles_round(static_cast<float>(static_cast<int>(k >> 32) * 64 + 32), static_cast<float>(static_cast<int>(static_cast<uint32_t>(k)) * 64 + 32), 34, wait_for);
}
bool g_steeping = false; // the lever is being dragged
// Where rock is by itself, and the land 8 m round it: a slope that gets a little wider later shall not get a rim of another rock. Reads only, so several cores may ask at once
using Marks = std::array<uint64_t, 64>;
bool rock_round(int64_t k, Marks& out)
{
    constexpr int R = 8, N = 64 + 2 * R; static thread_local uint8_t s[N][N]; static thread_local Whole up; up = {}; const int x0 = static_cast<int>(k >> 32) * 64 - R, y0 = static_cast<int>(static_cast<uint32_t>(k)) * 64 - R; bool any = false; out.fill(0);
    for (int y = 0; y < N; ++y) for (int x = 0; x < N; ++x) { s[y][x] = rock_itself(up, x0 + x, y0 + y, 1, nullptr) > 0; any = any || s[y][x]; } if (!any) return false;
    static thread_local uint8_t w[N][64]; for (int y = 0; y < N; ++y) { int n = 0; for (int x = 0; x < 2 * R; ++x) n += s[y][x]; for (int x = 0; x < 64; ++x) { n += s[y][x + 2 * R]; w[y][x] = n > 0; n -= s[y][x]; } }
    any = false; for (int x = 0; x < 64; ++x) { int n = 0; for (int y = 0; y < 2 * R; ++y) n += w[y][x]; for (int y = 0; y < 64; ++y) { n += w[y + 2 * R][x]; if (n > 0) out[static_cast<size_t>(y)] |= 1ull << x, any = true; n -= w[y][x]; } } return any;
}
void remember_rock() // before another rock is picked for steep land: every place that is rock now writes down which one
{
    if (!g_rock.on) return; std::unordered_set<int64_t> near_; for (const Fields* m : {static_cast<const Fields*>(&g_change), static_cast<const Fields*>(&g_fit)}) for (const auto& [k, f] : *m) for (int b = -1; b < 2; ++b) for (int a = -1; a < 2; ++a) near_.insert(key(static_cast<int>(k >> 32) + a, static_cast<int>(static_cast<uint32_t>(k)) + b));
    const std::vector<int64_t> l(near_.begin(), near_.end()); std::vector<Marks> m(l.size()); std::vector<uint8_t> any(l.size()); side_by_side(static_cast<int>(l.size()), [&](int i) { any[static_cast<size_t>(i)] = rock_round(l[static_cast<size_t>(i)], m[static_cast<size_t>(i)]); });
    const auto own = static_cast<uint16_t>((g_rock.kind + 1) << 4); for (size_t i = 0; i < l.size(); ++i) if (any[i]) { const auto f = g_stone.find(l[i]); StoneField* t = nullptr; for (size_t n = 0; n < 4096; ++n) if (m[i][n >> 6] >> (n & 63) & 1 && !(f != g_stone.end() && (t ? *t : f->second)[n] & 0xF0)) { if (!t) t = &touch_stone(static_cast<int>(l[i] >> 32), static_cast<int>(static_cast<uint32_t>(l[i]))); if (!((*t)[n] & 0xF0)) (*t)[n] |= own; } }
}
void forget_rock(const std::unordered_map<int64_t, Field>& land) // land was changed: where no rock is any more, nothing is remembered. What is raised there later is new land
{
    if (g_stone.empty()) return; std::vector<int64_t> near_, l; near_.reserve(9 * land.size()); for (const auto& [k, f] : land) for (int b = -1; b < 2; ++b) for (int a = -1; a < 2; ++a) near_.push_back(key(static_cast<int>(k >> 32) + a, static_cast<int>(static_cast<uint32_t>(k)) + b));
    std::sort(near_.begin(), near_.end()); near_.erase(std::unique(near_.begin(), near_.end()), near_.end()); std::vector<const StoneField*> at_(near_.size()); std::vector<uint8_t> has(near_.size()); for (size_t i = 0; i < near_.size(); ++i) if (const auto s = g_stone.find(near_[i]); s != g_stone.end()) at_[i] = &s->second;
    side_by_side(static_cast<int>(near_.size()), [&](int i) { if (const StoneField* const f = at_[static_cast<size_t>(i)]) { uint16_t all = 0; for (const uint16_t v : *f) all |= v; has[static_cast<size_t>(i)] = (all & 0xF0) != 0; } }); for (size_t i = 0; i < near_.size(); ++i) if (has[i]) l.push_back(near_[i]);
    std::vector<Marks> m(l.size()); side_by_side(static_cast<int>(l.size()), [&](int i) { rock_round(l[static_cast<size_t>(i)], m[static_cast<size_t>(i)]); }); for (size_t i = 0; i < l.size(); ++i) { StoneField* t = nullptr; const StoneField& f = g_stone[l[i]]; for (size_t n = 0; n < 4096; ++n) if (f[n] & 0xF0 && !(m[i][n >> 6] >> (n & 63) & 1)) { if (!t) t = &touch_stone(static_cast<int>(l[i] >> 32), static_cast<int>(static_cast<uint32_t>(l[i]))); (*t)[n] &= 0xFF0F; } }
}
void loose_rock() { g_rock_loose = g_rock.on && g_rock_built.on && g_rock.kind != g_rock_built.kind && std::none_of(g_stone.begin(), g_stone.end(), [](const auto& f) { return std::any_of(f.second.begin(), f.second.end(), [](uint16_t v) { return v & 0xF0; }); }); }
bool same_stone(const StoneField* a, const StoneField* b) // does a field show the same rock as the built one, however it is written down?
{
    const auto hand = [](uint16_t v) { return v & 15 && v >> 8 ? v & 0xFF0F : 0; }; const auto own = [](uint16_t v, const Rock& r) { return rock::own_of(static_cast<uint8_t>(v & 255), r.kind); }; // where nothing is written down there is no rock by itself, or the land is new: then it counts as another one anyway
    for (size_t i = 0; i < 4096; ++i) { const uint16_t v = a ? (*a)[i] : uint16_t{0}, w = b ? (*b)[i] : uint16_t{0}; if (v != w && (hand(v) != hand(w) || (v & 0xF0 && own(v, g_rock) != own(w, g_rock_built)))) return false; } return true;
}
void rock_set(const Rock& r) { if (r == g_rock && r.kind == g_rock.kind) return; touch_rock(); if (r.kind != g_rock.kind) { remember_rock(); g_rock_loose = false; } g_rock = r; rock_again(); }
void steep_to(float t) { Rock r = g_rock; r.steep = std::clamp(static_cast<int>(std::lround(kSteepLeast + t * (kSteepMost - kSteepLeast))), kSteepLeast, kSteepMost); if (r == g_rock) return; g_steeping = true; rock_set(r); }
void steep_done() // one drag of the lever is one step back; none when it ended where it began
{
    if (!g_steeping) return; g_steeping = false; if (g_stroke_rock && *g_stroke_rock == g_rock) { g_stroke_rock.reset(); return; } end_stroke();
}
bool rocky(float x, float y) { if (!rock_wanted() || !g_ground_look.known) return false; Whole up; Stones hand; return rock_at(up, hand, static_cast<int>(std::lround(x)), static_cast<int>(std::lround(y)), 1, nullptr).much > 127; } // does one see more rock than ground here?
struct RockHere // the same for many places close together, only for as long as nothing changes
{
    const bool on = rock_wanted() && g_ground_look.known; Whole up; Stones hand;
    bool at(float x, float y) { return on && rock_at(up, hand, static_cast<int>(std::lround(x)), static_cast<int>(std::lround(y)), 1, nullptr).much > 127; }
    bool under(float x, float y, float r) { if (!on) return false; if (at(x, y)) return true; int n = 0; if (r > 0) for (const float d : {-r, r}) n += at(x + d, y) + at(x, y + d); return n > 1; } // a trunk needs ground round it, too: a ledge a metre wide is none
};
constexpr float kTrunk = 1.5f;
constexpr uint16_t stone_of(int hand, int much) { return static_cast<uint16_t>(hand | much << 8); }
// One place after the brush went over it with force k (0..1). A place knows one rock and how much of it, so a change from one to the other needs care
uint16_t stone_part(int h, float m) { const int v = std::clamp(static_cast<int>(m * 255 + .5f), 0, 255); return v ? stone_of(h, v) : uint16_t{0}; }
uint16_t stoned_(uint16_t was, int kind, float k, uint8_t& over) // this rock is painted there (1 and up). over: how much of this stroke has gone over the place so far; by that one rock turns into another, and no ground shows in between: as soon as more of it is new than old. At full strength that is after half a stroke; at the soft edge of an older stroke soon, else a thin rim of the old rock stayed round the new one
{
    const int is = was & 255; const float much = is ? static_cast<float>(was >> 8) / 255 : 0; if (is == rock::kNoRock) { const float rest = much * (1 - k) - .004f; return rest >= .5f ? stone_part(is, rest) : stone_part(kind, 1 - rest); }
    const auto more = [k](float m) { return std::min(1.f, m + (1 - m) * k + .003f); }; const uint16_t all = stone_part(is ? is : kind, more(much)); if (!is || is == kind) return all; over = static_cast<uint8_t>(stone_part(1, more(static_cast<float>(over) / 255)) >> 8); return 2 * over >= all >> 8 ? stone_of(kind, all >> 8) : all;
}
uint16_t unstoned_(uint16_t was, float k) { return was & 255 ? stone_part(was & 255, static_cast<float>(was >> 8) / 255 * (1 - k) - .004f) : uint16_t{0}; } // "As it was": what was painted goes
uint16_t grounded_(uint16_t was, int itself, float k) // ground is painted there: the rock one sees gets less. itself (0..255): how much rock the place has without anybody's painting
{
    const int is = was & 255; const float hand = is ? static_cast<float>(was >> 8) / 255 : 0, own = static_cast<float>(itself) / 255, seen = is == rock::kNoRock ? own * (1 - hand) : hand + own * (1 - hand), to = std::max(0.f, seen * (1 - k) - .004f); if (seen <= 0) return was;
    if (is && is != rock::kNoRock && own < 1 && to >= own) return stone_part(is, (to - own) / (1 - own)); return own > 0 ? stone_part(rock::kNoRock, 1 - to / own) : uint16_t{0};
}
// The same for a place's whole number: which rock it has by itself stays written down
template <class F> uint16_t by_hand(uint16_t was, F f) { return static_cast<uint16_t>(f(static_cast<uint16_t>(was & 0xFF0F)) | (was & 0xF0)); }
uint16_t stoned(uint16_t was, int kind, float k, uint8_t& over) { return by_hand(was, [&](uint16_t v) { return stoned_(v, kind, k, over); }); }
uint16_t unstoned(uint16_t was, float k) { return by_hand(was, [&](uint16_t v) { return unstoned_(v, k); }); }
uint16_t grounded(uint16_t was, int itself, float k) { return by_hand(was, [&](uint16_t v) { return grounded_(v, itself, k); }); }
