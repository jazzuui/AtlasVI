// plants.inl: what the page Plants grows: many thousands of plants, far too many to be things of their own. They lie in fields of 64 m, like the land. The builder turns them into the game's own lists of plants; until then the nearest ones stand there as objects (plants_view.inl)
struct Plant { float at[3]; uint16_t kind; uint8_t turn, size; uint32_t tint; }; static_assert(sizeof(Plant) == 20); // as in plants.bin: kind: its place in the plan's list of kinds; turn: 256 are a full one; size: 100 is as the game has it; tint: its shade, white as it is
using PlantFields = std::unordered_map<int64_t, std::vector<Plant>>; constexpr size_t kPlantsMost = 1000000, kPlantsField = 3000; // of a whole map, of one field
std::string many(size_t n) { std::string t = std::to_string(n); for (int i = static_cast<int>(t.size()) - 3; i > 0; i -= 3) t.insert(static_cast<size_t>(i), ","); return t; } // 1,000,000
PlantFields g_plants, g_built_plants; std::vector<uint64_t> g_plant_kinds, g_built_kinds; // the kinds only become more while the game runs: the steps for Undo count on their places
size_t g_plants_n = 0; std::optional<PlantFields> g_stroke_plants; std::unordered_set<int64_t> g_plants_new; // fields to look at again: what of them is not built yet
int64_t plant_field(float x, float y) { return key(static_cast<int>(std::floor(x / 64)), static_cast<int>(std::floor(y / 64))); }
bool same(const Plant& a, const Plant& b) { return a.at[0] == b.at[0] && a.at[1] == b.at[1] && a.turn == b.turn && a.size == b.size; } // in lists of the same field; the kind is compared by its number
void plants_changed(int64_t k) { g_plants_new.insert(k); g_things_new = true; }
std::vector<Plant>& touch_plants(int64_t k) { if (!g_stroke_plants) g_stroke_plants.emplace(); std::vector<Plant>& l = g_plants[k]; g_stroke_plants->try_emplace(k, l); plants_changed(k); return l; }
void forest_rest(); // forest.inl: a forest that is still growing is finished before anything else happens
void count_plants() { g_plants_n = 0; for (const auto& [k, l] : g_plants) g_plants_n += l.size(); }
int plant_kind(uint64_t model) // its place in the list, a new one at the end. -1: the list is full
{
    for (size_t i = 0; i < g_plant_kinds.size(); ++i) if (g_plant_kinds[i] == model) return static_cast<int>(i); if (g_plant_kinds.size() >= 65535) return -1; g_plant_kinds.push_back(model); return static_cast<int>(g_plant_kinds.size()) - 1;
}
std::string plants_text(std::string* bin) // the plan's part; the plants themselves go into plants.bin
{
    std::vector<int64_t> keys; for (const auto& [k, l] : g_plants) if (!l.empty()) keys.push_back(k); std::sort(keys.begin(), keys.end()); size_t n = 0; for (const int64_t k : keys) n += g_plants[k].size(); bin->reserve(n * sizeof(Plant));
    for (const int64_t k : keys) { std::vector<Plant>& l = g_plants[k]; for (Plant& p : l) p.at[2] = height(p.at[0], p.at[1]); /* the land may have changed under them */ bin->append(reinterpret_cast<const char*>(l.data()), l.size() * sizeof(Plant)); }
    if (g_plant_kinds.empty()) return ""; std::string o = "{\"file\": \"plants.bin\", \"kinds\": ["; char t[24]; for (size_t i = 0; i < g_plant_kinds.size(); ++i) { std::snprintf(t, sizeof t, "%s\"%016llX\"", i ? ", " : "", static_cast<unsigned long long>(g_plant_kinds[i])); o += t; } return o + "]}";
}
bool read_plants(const J& p, const std::wstring& dir, PlantFields& to, std::vector<uint64_t>& kinds) // false: the plan names plants that cannot be read
{
    to.clear(); kinds.clear(); if (p["file"].s.empty()) return true; for (const J& k : p["kinds"].a) kinds.push_back(std::strtoull(k.s.c_str(), nullptr, 16)); std::string b; if (!read_all(dir + L"\\plants.bin", b) || b.size() % sizeof(Plant)) return false;
    for (size_t i = 0; i < b.size(); i += sizeof(Plant)) { Plant q; std::memcpy(&q, b.data() + i, sizeof q); if (q.kind >= kinds.size() || !(std::fabs(q.at[0]) < 20000) || !(std::fabs(q.at[1]) < 20000) || !(std::fabs(q.at[2]) < 5000)) return false; to[plant_field(q.at[0], q.at[1])].push_back(q); } return true;
}

// ---- where nothing may grow: roads and what stands there ----
struct Blot { float x, y, co, si, u, v; bool round; }; using Blots = std::unordered_map<int64_t, std::vector<Blot>>; constexpr float kBlotCell = 16;
void put_blot(Blots& to, const Blot& b, float r) { const auto c = [](float w) { return static_cast<int>(std::floor(w / kBlotCell)); }; for (int j = c(b.y - r); j <= c(b.y + r); ++j) for (int i = c(b.x - r); i <= c(b.x + r); ++i) to[key(i, j)].push_back(b); }
bool in_blot(const Blots& all, float x, float y, float more = 0)
{
    const auto f = all.find(key(static_cast<int>(std::floor(x / kBlotCell)), static_cast<int>(std::floor(y / kBlotCell)))); if (f == all.end()) return false;
    for (const Blot& b : f->second) { const float dx = x - b.x, dy = y - b.y; if (b.round) { const float r = b.u + more; if (dx * dx + dy * dy < r * r) return true; } else if (std::fabs(dx * b.co + dy * b.si) < b.u + more && std::fabs(dy * b.co - dx * b.si) < b.v + more) return true; } return false;
}
bool is_plant(uint64_t model); // a thing of the Library's group Plants
Blots blots_now(bool open_too = true) // the roads that lie on the ground or low over it, and everything big that was placed. open_too: also the old stone bridges, that have air under them
{
    Blots o; std::vector<std::array<float, 3>> corners_; for (const Node& n : g_roads.nodes) corner_spots(n, corners_); for (const auto& q : corners_) if (q[2] - height(q[0], q[1]) < 9) put_blot(o, {q[0], q[1], 1, 0, 2.1f, 2.1f, true}, 2.1f);
    for (const Node& n : g_roads.nodes) if (n.turn > 0 && std::fabs(n.at[2] - height(n.at[0], n.at[1])) < 9) { const float r = pad_half(n) + .2f; put_blot(o, {n.at[0], n.at[1], 1, 0, r, r, true}, r); }
    for (const Node& n : g_roads.nodes) if (n.ring) { const float r = pad_half(n) - n.radius + .2f; const int many = std::max(8, static_cast<int>(n.radius * 3.2f)); for (int i = 0; i < many; ++i) { const float a = 2 * 3.14159265f * static_cast<float>(i) / static_cast<float>(many); put_blot(o, {n.at[0] + std::cos(a) * n.radius, n.at[1] + std::sin(a) * n.radius, 1, 0, r, r, true}, r); } } // the island in the middle of a roundabout keeps its trees
    for (const Way& w : g_roads.ways) { std::vector<Dot> d = dots(w.p, 2); if (d.size() < 2) continue; rounded(w, d); const float len = std::max(.1f, d.back().s); const Taper t0 = taper_at(w, false, len), t1 = taper_at(w, true, len);
        for (const Dot& q : d) { const int part = kind_at(w, q.s / len); if (part == 2 || (part == 1 && q.at[2] - height(q.at[0], q.at[1]) > 9)) continue; float half, mid; width_at(w.look, t0, t1, q.s, len, &half, &mid); const float r = half + 1.3f + walk_out(w.look); /* the pale strip beside it, and half a trunk */ put_blot(o, {q.at[0], q.at[1], 1, 0, r, r, true}, r); } }
    for (const Thing& t : g_things) { const Item* m = item_of(t.model); if (!m || is_plant(t.model) || (!open_too && old_bridge(t.model))) continue; const float u = (m->hi[0] - m->lo[0]) / 2, v = (m->hi[1] - m->lo[1]) / 2; if (std::max(u, v) < .7f) continue; const float a = t.turn * 3.14159265f / 180, co = std::cos(a), si = std::sin(a), cx = (m->hi[0] + m->lo[0]) / 2, cy = (m->hi[1] + m->lo[1]) / 2; put_blot(o, {t.at[0] + cx * co - cy * si, t.at[1] + cx * si + cy * co, co, si, u, v, false}, std::hypot(u, v)); }
    return o;
}
size_t plants_make_way() // a new road or house goes through a wood: what stands in its way goes, in the same step
{
    if (!g_plants_n) return 0; const Blots b = blots_now(); if (b.empty()) return 0; size_t n = 0; std::vector<int64_t> hit_; for (const auto& [k, l] : g_plants) if (std::any_of(l.begin(), l.end(), [&](const Plant& p) { return in_blot(b, p.at[0], p.at[1]); })) hit_.push_back(k);
    for (const int64_t k : hit_) n += std::erase_if(touch_plants(k), [&](const Plant& p) { return in_blot(b, p.at[0], p.at[1]); }); if (n) { count_plants(); log("[Sculptor] %zu plants made way", n); } return n;
}

// Raise, Lower and the Mountain tool: where they move the land, what grows there goes in the same step, and comes back with it
constexpr float kUproots = .5f; bool g_uproots = false; size_t g_uprooted = 0; // metres up or down; this stroke does it; so many so far
void uproot(int64_t k, const Field& was)
{
    const auto l = g_plants.find(k); const auto is = g_change.find(k); if (l == g_plants.end() || l->second.empty() || is == g_change.end()) return; const int x0 = static_cast<int>(k >> 32) * 64, y0 = static_cast<int>(static_cast<uint32_t>(k)) * 64; const Field& f = is->second;
    const auto moved = [&](const Plant& p) { const int i = std::clamp(static_cast<int>(std::floor(p.at[0])) - x0, 0, 63), j = std::clamp(static_cast<int>(std::floor(p.at[1])) - y0, 0, 63); for (const int b : {j, std::min(j + 1, 63)}) for (const int a : {i, std::min(i + 1, 63)}) if (const size_t n = static_cast<size_t>(b * 64 + a); std::fabs(f[n] - was[n]) >= kUproots) return true; return false; }; // one of the four points it stands between
    if (std::none_of(l->second.begin(), l->second.end(), moved)) return; const size_t n = std::erase_if(touch_plants(k), moved); g_plants_n -= n; g_uprooted += n;
}
void uproot_near(float x, float y, float r) // while the mouse is down: only the fields under the brush
{
    if (!g_plants_n) return; const auto c = [](float w) { return static_cast<int>(std::floor(w / 64)); }; for (int j = c(y - r); j <= c(y + r); ++j) for (int i = c(x - r); i <= c(x + r); ++i) if (const auto f = g_stroke.find(key(i, j)); f != g_stroke.end()) uproot(f->first, f->second);
}
void uproot_end() { if (g_uproots && g_plants_n) for (const auto& [k, was] : g_stroke) uproot(k, was); if (g_uprooted) { count_plants(); log("[Sculptor] %zu plants went with the land that moved", g_uprooted); } g_uproots = false; g_uprooted = 0; }

// ---- how far apart they grow ----
struct Room { int layer = 0; float gap = 1; }; // layer 2: trees, 1: bushes, 0: what covers the ground. Small ones may stand under big ones
Room room_of(uint64_t model) { const Item* m = item_of(model); if (!m) return {}; const float w = std::max(m->hi[0] - m->lo[0], m->hi[1] - m->lo[1]) / 2, tall = m->hi[2]; if (tall >= 4) return {2, std::clamp(w * .9f, 1.6f, 9.f)}; if (tall >= 1.2f) return {1, std::clamp(w * 1.1f, .8f, 5.f)}; return {0, std::clamp(w * 1.3f, .35f, 3.f)}; }
