// plants_view.inl: the brushes of the page Plants, what they do, and how the plants that are not built yet are shown
struct PlantBrush { std::string name; std::vector<std::pair<uint64_t, int>> l; float size = 25, dense = 1, soft = .5f, vary = .5f; int steep = 0; }; std::vector<PlantBrush> g_brushes; // l: which plants, and how many of each beside the others
struct { bool on = false; int tool = 0, now = 0; bool only = false, typing = false, fresh = false; double since = 0, armed = 0; std::string name; int kind = -1, item = 0; } Pl; // tool: 0 plant, 1 take away, 2 a whole forest (forest.inl); only: takes away nothing but the brush's own; kind, item: what the Library page had open
constexpr size_t kBrushPlants = 30, kBrushes = 60; constexpr int PlantTools = 3; constexpr const char* kPlantTool[PlantTools] = {"Plant", "Remove", "Forest"};
int plants_group() { for (size_t i = 0; i < g_groups.size(); ++i) if (g_groups[i] == "Plants") return static_cast<int>(i); return -1; }
const Kind* plant_kind_of(uint64_t model) // which kind of plant it is on the Library's lists. nullptr: it is none
{
    static std::unordered_map<uint64_t, const Kind*> l; static const Item* of = nullptr; if (of != g_items.data()) { of = g_items.data(); l.clear(); for (const Kind& k : g_kinds) if (static_cast<int>(k.group) == plants_group()) for (uint32_t i = 0; i < k.count; ++i) l.emplace(g_items[k.first + i].model, &k); } const auto f = l.find(model); return f == l.end() ? nullptr : f->second;
}
bool is_plant(uint64_t model) { return plant_kind_of(model) != nullptr; }
std::string plant_name(uint64_t model)
{
    std::string n; if (const auto f = g_names.find(model); f != g_names.end()) n = f->second; else if (const Kind* k = plant_kind_of(model)) for (uint32_t i = 0; i < k->count; ++i) if (g_items[k->first + i].model == model) n = std::string(k->name) + " " + std::to_string(i + 1); for (const char* w : {"veg_", "tree_", "bush_", "debris_"}) if (n.rfind(w, 0) == 0) n.erase(0, std::strlen(w)); if (n.rfind("trash_cloth", 0) == 0 || n.rfind("trash_plastic", 0) == 0) n.erase(0, 6); /* the kind says that already, and the names were too long for the list */ for (char& c : n) if (c == '_') c = ' '; if (!n.empty()) n[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(n[0]))); return n.empty() ? "Plant" : n;
}
PlantBrush* brush_now() { return g_brushes.empty() ? nullptr : &g_brushes[static_cast<size_t>(Pl.now = std::clamp(Pl.now, 0, static_cast<int>(g_brushes.size()) - 1))]; }

// ---- the file of brushes: a text anybody can read, change and hand on ----
std::wstring brushes_file() { return g_settings_at.empty() ? L"" : g_settings_at.substr(0, g_settings_at.find_last_of(L"\\/") + 1) + L"Plant brushes.txt"; }
std::vector<PlantBrush> brushes_of(const std::string& t)
{
    std::vector<PlantBrush> o; size_t p = 0; while (p < t.size()) { size_t e = t.find('\n', p); if (e == std::string::npos) e = t.size(); std::string l = t.substr(p, e - p); p = e + 1; while (!l.empty() && (l.back() == '\r' || l.back() == ' ')) l.pop_back(); if (l.empty() || l[0] == ';') continue;
        if (l[0] == '[' && l.back() == ']') { if (o.size() >= kBrushes) break; o.emplace_back(); o.back().name = l.substr(1, std::min<size_t>(l.size() - 2, 30)); continue; } if (o.empty()) continue; PlantBrush& b = o.back();
        if (l.rfind("0x", 0) == 0) { char* q = nullptr; const uint64_t m = std::strtoull(l.c_str() + 2, &q, 16); if (m && b.l.size() < kBrushPlants && std::none_of(b.l.begin(), b.l.end(), [&](const auto& a) { return a.first == m; })) b.l.emplace_back(m, std::clamp(std::atoi(q), 1, 20)); continue; }
        const auto num = [&](const char* k, float& v, float lo, float hi) { if (const size_t a = l.find(k); a != std::string::npos) if (const float w = std::strtof(l.c_str() + a + std::strlen(k), nullptr); std::isfinite(w)) v = std::clamp(w, lo, hi); }; num("size=", b.size, 3, kBrushMost); num("density=", b.dense, .0625f, 5); num("soft=", b.soft, 0, 1); num("variation=", b.vary, 0, 1); float s = static_cast<float>(b.steep); num("steep=", s, 0, 2); b.steep = static_cast<int>(s); }
    return o;
}
std::vector<std::string> g_met; constexpr char kMet[] = "; Ready brushes this list has met: "; constexpr const char* kLater[] = {"Rainforest"}; // what came after the first fourteen; a list from before says nothing about them
std::string brushes_text(const std::vector<PlantBrush>& l)
{
    std::string o = "; The brushes of AtlasVI's page Plants. A line for each plant: its number in the game, how many of it beside the others (1 to 20), its name.\r\n"; char t[200]; for (size_t i = 0; i < g_met.size(); ++i) o += (i ? "|" : kMet) + g_met[i]; if (!g_met.empty()) o += "\r\n";
    for (const PlantBrush& b : l) { o += "\r\n[" + b.name + "]\r\n"; std::snprintf(t, sizeof t, "size=%.0f density=%.2f soft=%.2f variation=%.2f steep=%d\r\n", b.size, b.dense, b.soft, b.vary, b.steep); o += t; for (const auto& [m, n] : b.l) { std::snprintf(t, sizeof t, "0x%016llX %d  ", static_cast<unsigned long long>(m), n); o += t + plant_name(m) + "\r\n"; } } return o;
}
void brushes_changed() { Pl.fresh = true; Pl.since = now(); }
void keep_brushes() { if (!Pl.fresh) return; Pl.fresh = false; const std::wstring f = brushes_file(); if (f.empty() || playing()) return; const std::string t = brushes_text(g_brushes); if (!write_all(f + L".new", t.data(), t.size()) || !MoveFileExW((f + L".new").c_str(), f.c_str(), MOVEFILE_REPLACE_EXISTING)) log("[Sculptor] the brushes could not be written"); }
std::vector<PlantBrush> ready_brushes() { std::string t; return g_isle.library.empty() || !read_all(g_isle.library + L"\\Plants\\Brushes.txt", t) ? std::vector<PlantBrush>{} : brushes_of(t); } // they come with the Library
bool join_ready(const std::string& t) // new ready brushes that come with an update join one's own list at its end, once; one that was deleted stays away. True: something to write down
{
    const size_t at = t.find(kMet); const bool old = at == std::string::npos; bool more = old; g_met.clear(); if (!old) { std::string l = t.substr(at + sizeof kMet - 1); l.resize(std::min(l.size(), l.find_first_of("\r\n"))); for (size_t p = 0; p <= l.size();) { const size_t e = std::min(l.find('|', p), l.size()); if (e > p) g_met.push_back(l.substr(p, e - p)); p = e + 1; } }
    for (const PlantBrush& b : ready_brushes()) { if (std::count(g_met.begin(), g_met.end(), b.name)) continue; g_met.push_back(b.name); more = true; const bool later = std::any_of(std::begin(kLater), std::end(kLater), [&](const char* q) { return b.name == q; }); if ((old && !later) || g_brushes.size() >= kBrushes || std::any_of(g_brushes.begin(), g_brushes.end(), [&](const PlantBrush& q) { return q.name == b.name; })) continue; g_brushes.push_back(b); log("[Sculptor] a new ready brush: %s", b.name.c_str()); }
    return more;
}
void feel_brush() // the brush's own settings go into the hand
{
    const PlantBrush* const b = brush_now(); if (!b) return; g_set.size = b->size; g_set.strength = std::clamp(b->dense * 8, .5f, 40.f); g_set.soft = b->soft; g_set.steep = b->steep;
}
void brush_feels() { PlantBrush* const b = brush_now(); if (!b || !Pl.on) return; b->size = g_set.size; b->dense = g_set.strength / 8; b->soft = g_set.soft; b->steep = g_set.steep; brushes_changed(); } // and what one sets belongs to it
void read_brushes()
{
    static bool done = false; if (done) return; done = true; std::string t; const std::wstring f = brushes_file(); if (!f.empty() && read_all(f, t)) g_brushes = brushes_of(t); if (g_brushes.empty()) { g_brushes = ready_brushes(); for (const PlantBrush& b : g_brushes) g_met.push_back(b.name); if (!g_brushes.empty()) brushes_changed(); } else if (join_ready(t)) brushes_changed(); if (g_brushes.empty()) { g_brushes.emplace_back(); g_brushes.back().name = "My brush"; } log("[Sculptor] plant brushes: %zu", g_brushes.size());
}
std::string free_name(std::string n) { const auto taken = [](const std::string& q) { return std::any_of(g_brushes.begin(), g_brushes.end(), [&](const PlantBrush& b) { return b.name == q; }); }; if (!taken(n)) return n; for (int i = 2;; ++i) if (const std::string q = n + " " + std::to_string(i); !taken(q)) return q; }
void take_brush(int i) { Pl.now = i; feel_brush(); settings_changed(); }
void name_end(bool keep) { if (!Pl.typing) return; Pl.typing = false; while (!Pl.name.empty() && Pl.name.back() == ' ') Pl.name.pop_back(); if (PlantBrush* b = brush_now(); keep && b && !Pl.name.empty() && Pl.name != b->name) { b->name.clear(); b->name = free_name(Pl.name); brushes_changed(); } }
bool name_key(int k, bool shift) // the name of a brush is being typed
{
    if (!Pl.typing) return false; if (k == VK_ESCAPE) name_end(false); else if (k == VK_RETURN) name_end(true); else if (k == VK_BACK) { if (!Pl.name.empty()) Pl.name.pop_back(); } else if (Pl.name.size() < 24) { if (k == VK_SPACE) { if (!Pl.name.empty()) Pl.name += ' '; } else if (k == VK_OEM_MINUS) Pl.name += '-'; else if (k >= 'A' && k <= 'Z') Pl.name += static_cast<char>(shift || Pl.name.empty() ? k : std::tolower(k)); else if (k >= '0' && k <= '9') Pl.name += static_cast<char>(k); } return true; // no other key does anything meanwhile
}
bool in_brush(uint64_t m) { const PlantBrush* b = brush_now(); return b && std::any_of(b->l.begin(), b->l.end(), [&](const auto& q) { return q.first == m; }); }
void brush_plant(uint64_t m) // into the brush, or out of it again
{
    PlantBrush* const b = brush_now(); if (!b) return; if (std::erase_if(b->l, [&](const auto& q) { return q.first == m; })) { brushes_changed(); return; } if (b->l.size() >= kBrushPlants) { say("A brush holds " + std::to_string(kBrushPlants) + " kinds at most", kYellow); return; } b->l.emplace_back(m, 3); brushes_changed();
}
void plants_page(bool on) // the Library's menus show the plants while this page is open, and what they showed before afterwards
{
    if (Pl.on == on) return; if (!on) { name_end(true); brush_feels(); keep_brushes(); Pl.on = false; if (Pl.kind >= 0) { L.kind = Pl.kind; L.item = Pl.item; L.group = Pl.kind < static_cast<int>(g_kinds.size()) ? static_cast<int>(g_kinds[static_cast<size_t>(Pl.kind)].group) : 0; } Pl.kind = -1; return; }
    read_brushes(); Pl.on = true; Pl.kind = L.kind; Pl.item = L.item; const int g = plants_group(); if (g >= 0) { L.group = g; L.item = 0; for (size_t i = 0; i < g_kinds.size(); ++i) if (static_cast<int>(g_kinds[i].group) == g) { L.kind = static_cast<int>(i); break; } }
}
void forest_press();
void plants_act(int id)
{
    PlantBrush* const b = brush_now(); if (!b) return; const bool sure = id == IdPlantBin && now() < Pl.armed; Pl.armed = 0; if (id != IdPlantName) name_end(true); const auto new_one = [&](PlantBrush n) { if (g_brushes.size() >= kBrushes) { say("That's a lot of brushes: " + std::to_string(kBrushes) + " at most", kYellow); return; } g_brushes.push_back(std::move(n)); Pl.now = static_cast<int>(g_brushes.size()) - 1; feel_brush(); brushes_changed(); Pl.name = g_brushes.back().name; Pl.typing = true; };
    if (id >= IdPlantTool && id < IdPlantTool + PlantTools) Pl.tool = id - IdPlantTool; else if (id == IdPlantNew) { PlantBrush n; n.name = free_name("New brush"); n.size = b->size; new_one(n); } else if (id == IdPlantCopy) { PlantBrush n = *b; n.name = free_name(b->name + " copy"); new_one(n); }
    else if (id == IdPlantName) { if (Pl.typing) name_end(true); else { Pl.name = b->name; Pl.typing = true; } } else if (id == IdPlantOnly) Pl.only = !Pl.only; else if (id == IdForest) forest_press();
    else if (id == IdPlantBin) { if (!sure) { Pl.armed = now() + 4000; return; } g_brushes.erase(g_brushes.begin() + Pl.now); if (g_brushes.empty()) g_brushes = ready_brushes(); if (g_brushes.empty()) { g_brushes.emplace_back(); g_brushes.back().name = "My brush"; } brush_now(); feel_brush(); brushes_changed(); }
    else for (const auto& [first, by] : {std::pair{static_cast<int>(IdPlantLess), -1}, std::pair{static_cast<int>(IdPlantMore), 1}, std::pair{static_cast<int>(IdPlantOut), 0}}) if (id >= first && id < first + static_cast<int>(kBrushPlants)) { const size_t i = static_cast<size_t>(id - first); if (i >= b->l.size()) return; if (by) b->l[i].second = std::clamp(b->l[i].second + by, 1, 20); else b->l.erase(b->l.begin() + static_cast<std::ptrdiff_t>(i)); brushes_changed(); return; }
}

// ---- planting ----
struct Rooted { float x, y; Room r; }; struct { bool on = false; Blots blots; std::unordered_map<int64_t, std::vector<Rooted>> near_; std::unordered_set<int64_t> have; size_t put = 0, gone = 0, bare = 0; /* spots that are rock */ bool full = false; std::unordered_map<uint64_t, Room> rooms; } Grow; constexpr float kRootCell = 4;
Room room_kept(uint64_t m) { const auto f = Grow.rooms.find(m); return f != Grow.rooms.end() ? f->second : Grow.rooms[m] = room_of(m); }
int64_t root_cell(float x, float y) { return key(static_cast<int>(std::floor(x / kRootCell)), static_cast<int>(std::floor(y / kRootCell))); }
void grow_begin() { if (Grow.on) return; Grow.near_.clear(); Grow.have.clear(); Grow.blots = blots_now(); Grow.put = Grow.gone = Grow.bare = 0; Grow.full = false; Grow.on = true; }
void grow_know(int64_t k) // the plants of a field, as neighbours of new ones
{
    if (!Grow.have.insert(k).second) return; if (const auto f = g_plants.find(k); f != g_plants.end()) for (const Plant& p : f->second) Grow.near_[root_cell(p.at[0], p.at[1])].push_back({p.at[0], p.at[1], room_kept(g_plant_kinds[p.kind])});
}
bool grow_free(float x, float y, const Room& r, float tight) // tight: 1 over the root of the density
{
    const float reach = std::max(r.gap, 9.f) * tight; const int n = static_cast<int>(std::ceil(reach / kRootCell)), cx = static_cast<int>(std::floor(x / kRootCell)), cy = static_cast<int>(std::floor(y / kRootCell));
    for (int j = cy - n; j <= cy + n; ++j) for (int i = cx - n; i <= cx + n; ++i) if (const auto f = Grow.near_.find(key(i, j)); f != Grow.near_.end()) for (const Rooted& q : f->second) { const float need = q.r.layer == r.layer ? (q.r.gap + r.gap) / 2 * tight : std::max(q.r.layer, r.layer) == 2 ? .9f : .4f, dx = q.x - x, dy = q.y - y; if (dx * dx + dy * dy < need * need) return false; }
    return true;
}
uint32_t g_dice = 0x9E3779B9; float dice() { g_dice ^= g_dice << 13; g_dice ^= g_dice >> 17; g_dice ^= g_dice << 5; return static_cast<float>(g_dice >> 8) / 16777216.f; } // 0 to 1
float spot_luck(float x, float y) { uint32_t h = static_cast<uint32_t>(static_cast<int>(std::floor(x * 1.5f))) * 374761393u + static_cast<uint32_t>(static_cast<int>(std::floor(y * 1.5f))) * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return static_cast<float>((h ^ (h >> 16)) & 0xFFFF) / 65535.f; } // a place always has the same: a soft edge stays thin, however long one paints
int wet_of(uint64_t m) // 0 on land, 1 in shallow water too, 2 only in the sea
{
    const Kind* const k = plant_kind_of(m); return !k ? 0 : std::strcmp(k->name, "Sea plants") == 0 ? 2 : std::strcmp(k->name, "Mangroves") == 0 || std::strcmp(k->name, "Cypresses") == 0 ? 1 : 0;
}
bool grow_at(float x, float y, uint64_t m, float tight, RockHere& rock) // one plant, if there is room and the place is right
{
    if (allow_at(static_cast<int>(std::floor(x)), static_cast<int>(std::floor(y))) < .5f || in_blot(Grow.blots, x, y, room_kept(m).layer == 2 ? .6f : 0)) return false; const float z = height(x, y), dry = z - water_top(x, y); const int wet = wet_of(m); if (wet == 0 ? dry < .25f : wet == 1 ? dry < -1.3f : dry > -1.2f) return false;
    if (g_set.steep) { const float gx = (height(x + 2, y) - height(x - 2, y)) / 4, gy = (height(x, y + 2) - height(x, y - 2)) / 4; if ((std::hypot(gx, gy) > .4f) != (g_set.steep == 1)) return false; }
    const Room r = room_kept(m); if (!grow_free(x, y, r, tight)) return false; if (wet != 2 && rock.under(x, y, r.layer == 2 ? kTrunk : 0)) { ++Grow.bare; return false; } /* nothing grows out of bare rock */ const int64_t k = plant_field(x, y); if (g_plants_n >= kPlantsMost || (g_plants.count(k) && g_plants[k].size() >= kPlantsField)) { Grow.full = true; return false; } const int kind = plant_kind(m); if (kind < 0) return false;
    Plant p{{x, y, z}, static_cast<uint16_t>(kind), static_cast<uint8_t>(dice() * 255.99f), static_cast<uint8_t>(std::lround(100 * (1 + (dice() * 2 - 1) * .4f * brush_now()->vary))), 0xFFFFFFFFu}; touch_plants(k).push_back(p); ++g_plants_n; ++Grow.put; Grow.near_[root_cell(x, y)].push_back({x, y, r}); return true;
}
void dab_plants(float x, float y, float dt, bool first)
{
    PlantBrush* const b = brush_now(); if (!b) return; const float r = g_set.size, soft = std::max(.02f, g_set.soft); grow_begin(); const auto fields = [&](const auto& use) { for (int j = static_cast<int>(std::floor((y - r) / 64)); j <= static_cast<int>(std::floor((y + r) / 64)); ++j) for (int i = static_cast<int>(std::floor((x - r) / 64)); i <= static_cast<int>(std::floor((x + r) / 64)); ++i) use(key(i, j)); };
    const auto inside = [&](float px, float py) { const float d = std::hypot(px - x, py - y) / r; return d < 1 && spot_luck(px, py) <= ease((1 - d) / soft); };
    if (Pl.tool == 1) { size_t n = 0; std::vector<uint8_t> mine(g_plant_kinds.size(), 1); if (Pl.only) for (size_t i = 0; i < mine.size(); ++i) mine[i] = in_brush(g_plant_kinds[i]); const auto out = [&](const Plant& p) { return mine[p.kind] && inside(p.at[0], p.at[1]); }; fields([&](int64_t k) { const auto f = g_plants.find(k); if (f == g_plants.end() || std::none_of(f->second.begin(), f->second.end(), out)) return; n += std::erase_if(touch_plants(k), out); }); g_plants_n -= n; Grow.gone += n; return; }
    if (b->l.empty()) return; const float tight = 1 / std::sqrt(std::max(.06f, g_set.strength / 8)); fields(grow_know); for (const float ox : {-9.f, 9.f}) for (const float oy : {-9.f, 9.f}) grow_know(plant_field(x + (ox > 0 ? r : -r) + ox, y + (oy > 0 ? r : -r) + oy)); float all = 0, least = 9; for (const auto& [m, n] : b->l) { all += static_cast<float>(n); least = std::min(least, room_kept(m).gap); }
    const float gap = std::max(.35f, least * tight); const int tries = static_cast<int>(std::clamp(kPi * r * r / (gap * gap) * 3 * (first ? .2f : dt), first ? 6.f : 1.f, 1500.f)); const double t0 = now(); RockHere rock;
    for (int i = 0; i < tries && !Grow.full; ++i) { if (i % 64 == 63 && now() - t0 > 6) break; const float a = dice() * 2 * kPi, d = std::sqrt(dice()) * r, px = x + std::cos(a) * d, py = y + std::sin(a) * d; if (!inside(px, py)) continue; float w = dice() * all; uint64_t m = b->l.back().first; for (const auto& [q, n] : b->l) { w -= static_cast<float>(n); if (w < 0) { m = q; break; } } if (!g_absent.count(m)) grow_at(px, py, m, tight, rock); }
}
void grow_end() // the mouse is let go
{
    if (!Grow.on) return; Grow.on = false; Grow.near_.clear(); Grow.have.clear(); Grow.blots.clear(); if (Grow.bare && !Grow.put && !Grow.gone && !Grow.full) say("Nothing grows on bare rock", kYellow, 4); if (Grow.full) say(g_plants_n >= kPlantsMost ? "The map is full: " + many(kPlantsMost) + " plants at most" : "It can't get any denser here", kYellow, 5);
}
const char* plants_why() // why this map takes no plants: the start script knows it (atlas.ps1). Nothing: it takes them
{
    static const std::string why = [] { char t[8]{}; const DWORD n = GetEnvironmentVariableA("ATLASVI_PLANTS", t, sizeof t); return n != 1 || t[0] == '1' ? "" : t[0] == '2' ? "Close the game and press \"Fill the Library\" (or \"Update the Library\") in the launcher once. After that you can plant here." : "This map was made in an older way, so it can't take plants. A new map can."; }(); return why.empty() ? nullptr : why.c_str();
}
void plants_press(float x, float y, float dt, bool first)
{
    if (plants_why()) { if (first) say("This map can't take plants yet, see the page at the left", kYellow, 5); return; } if (first) { const PlantBrush* b = brush_now(); if (Pl.tool == 0 && b && b->l.empty()) { say("This brush has no plants yet. Pick some at the left", kYellow, 5); return; } } if (Pl.tool == 2) { if (first) say("Press \"Grow forests\" at the left", kText, 4); return; } static float saved = 0; saved = first ? dt : saved + dt; if (!first && saved < .03f) return; dab_plants(x, y, std::min(saved, .2f), first); saved = 0;
}

// ---- what is not built yet: the nearest ones stand there as objects, the others are dots; and what was built and is taken away has a red one until the next Save ----
constexpr Colour kGrowing{.45f, .85f, .4f, 1};
struct Unbuilt { std::vector<Plant> l, gone; }; std::unordered_map<int64_t, Unbuilt> g_unbuilt;
bool plants_waiting() { return !g_unbuilt.empty() || !g_plants_new.empty(); }
void look_unbuilt()
{
    if (g_plants_new.empty()) return; for (const int64_t k : g_plants_new) { static const std::vector<Plant> none; const auto a = g_plants.find(k), b = g_built_plants.find(k); const std::vector<Plant>&is = a == g_plants.end() ? none : a->second, &was = b == g_built_plants.end() ? none : b->second; if (is.size() == was.size() && (is.empty() || std::memcmp(is.data(), was.data(), is.size() * sizeof(Plant)) == 0) && std::all_of(is.begin(), is.end(), [](const Plant& p) { return p.kind < g_built_kinds.size() && g_plant_kinds[p.kind] == g_built_kinds[p.kind]; })) { g_unbuilt.erase(k); continue; } /* the usual case after a build */ Unbuilt u; const auto of = [](const Plant& p, uint64_t m) { uint64_t h = m; for (const uint32_t v : {std::bit_cast<uint32_t>(p.at[0]), std::bit_cast<uint32_t>(p.at[1]), static_cast<uint32_t>(p.turn) << 8 | p.size}) h = (h ^ v) * 0x100000001B3ull; return h; };
        std::unordered_set<uint64_t> in_was, in_is; for (const Plant& p : was) in_was.insert(of(p, g_built_kinds[p.kind])); for (const Plant& p : is) { const uint64_t h = of(p, g_plant_kinds[p.kind]); in_is.insert(h); if (!in_was.count(h)) u.l.push_back(p); } for (const Plant& p : was) if (!in_is.count(of(p, g_built_kinds[p.kind]))) u.gone.push_back(p); if (u.l.empty() && u.gone.empty()) g_unbuilt.erase(k); else g_unbuilt[k] = std::move(u); }
    g_plants_new.clear();
}
void all_plants_new() { for (const auto& [k, l] : g_plants) g_plants_new.insert(k); for (const auto& [k, l] : g_built_plants) g_plants_new.insert(k); for (const auto& [k, u] : g_unbuilt) g_plants_new.insert(k); g_things_new = true; }
// Which of them stand there as objects: not simply the nearest, or the ferns round one's feet take all the room and the wood one looks at stays dots. What looks biggest from here goes first, and what is in the
// picture before what is beside or behind it. One that stands already stays a little longer, so that nothing comes and goes on the edge
float g_plants_live = 1500; size_t g_live_most = 0; std::unordered_set<uint64_t> g_live_now; // how far out they may stand; so many had room the last time; those that stand, or are on their way
constexpr float kTiny = .0016f; // a plant that would look smaller than this (its height for each metre away, a pixel and a half) needs no object
uint64_t spot_of(const Plant& p) { return static_cast<uint64_t>(std::bit_cast<uint32_t>(p.at[0])) << 32 | std::bit_cast<uint32_t>(p.at[1]); }
struct Tall { float high = 1, wide = 1; }; std::vector<Tall> talls() { std::vector<Tall> o(g_plant_kinds.size()); for (size_t i = 0; i < o.size(); ++i) if (const Item* m = item_of(g_plant_kinds[i])) o[i] = {std::max(.2f, m->hi[2]), std::max(.2f, std::max(m->hi[0] - m->lo[0], m->hi[1] - m->lo[1]))}; return o; }
struct Eye { float at[3]{}, way[3]{}; bool looks = false; }; // looks: the way it looks is known, too (in the editor)
Eye eye_now(float x, float y) { Eye o; if (g_open) { o.at[0] = E.x; o.at[1] = E.y; o.at[2] = E.z; forward(o.way); o.looks = true; } else { o.at[0] = x; o.at[1] = y; o.at[2] = height(x, y) + 2; } return o; }
float seen_as(const Eye& e, float x, float y, float z, float high) // how big it looks: metres high for each metre away
{
    const float dx = x - e.at[0], dy = y - e.at[1], dz = z + high * .5f - e.at[2], d = std::max(8.f, std::sqrt(dx * dx + dy * dy + dz * dz)); float v = high / d; if (e.looks && d > 45 && dx * e.way[0] + dy * e.way[1] + dz * e.way[2] < d * .62f) v *= .2f; /* outside the picture and its edges */ return v;
}
void live_plants(float x, float y, size_t room, std::vector<Want>& out)
{
    look_unbuilt(); g_live_most = 0; if (g_unbuilt.empty() || !room) { g_live_now.clear(); return; } const Eye e = eye_now(x, y); const std::vector<Tall> t_ = talls(); struct One { float v; const Plant* p; }; static std::vector<One> l; l.clear(); std::vector<uint8_t> no(g_plant_kinds.size()); for (size_t i = 0; i < no.size(); ++i) no[i] = g_unknown.count(g_plant_kinds[i]) != 0;
    for (const auto& [k, u] : g_unbuilt) { const float fx = static_cast<float>(static_cast<int>(k >> 32) * 64 + 32), fy = static_cast<float>(static_cast<int>(static_cast<uint32_t>(k)) * 64 + 32); if (std::hypot(fx - x, fy - y) > g_plants_live + 46) continue;
        for (const Plant& p : u.l) { if (no[p.kind]) continue; float v = seen_as(e, p.at[0], p.at[1], p.at[2], t_[p.kind].high * static_cast<float>(p.size) * .01f); if (v < kTiny * .8f) continue; if (g_live_now.count(spot_of(p))) v *= 1.3f; if (v >= kTiny) l.push_back({v, &p}); } }
    if (l.size() > room) { std::nth_element(l.begin(), l.begin() + static_cast<std::ptrdiff_t>(room), l.end(), [](const One& a, const One& b) { return a.v > b.v; }); l.resize(room); } std::sort(l.begin(), l.end(), [](const One& a, const One& b) { return a.v > b.v; }); // the biggest is made first
    g_live_most = l.size(); g_live_now.clear(); for (const One& q : l) { const Plant* const p = q.p; g_live_now.insert(spot_of(*p)); Thing t; t.model = g_plant_kinds[p->kind]; t.at[0] = p->at[0]; t.at[1] = p->at[1]; t.at[2] = height(p->at[0], p->at[1]); t.turn = std::remainder(static_cast<float>(p->turn) * 360 / 256, 360.f); t.free = true; Want w = want_of(t); w.seen = static_cast<uint32_t>(g_plants_live) + 150; out.push_back(w); }
}
bool plants_look_again() // has the eye moved or turned so far that others are to stand there?
{
    static float was[5]{}; if (!g_open || g_unbuilt.empty()) return false; const float up = std::max(10.f, E.z - std::max(0.f, height(E.x, E.y))), step = std::clamp(up * .12f, 6.f, 60.f); if (std::hypot(E.x - was[0], E.y - was[1], E.z - was[2]) < step && std::fabs(std::remainder(E.turn - was[3], 2 * kPi)) < .22f && std::fabs(E.tilt - was[4]) < .22f) return false;
    was[0] = E.x; was[1] = E.y; was[2] = E.z; was[3] = E.turn; was[4] = E.tilt; return true;
}
// The dots: chosen two or three times a second, as many everywhere as the eye can use, and none behind a hill. A forest of a whole island has far more plants than dots
struct Seed { float at[3]; bool gone, known; float high = 1, wide = 1; uint64_t spot = 0; }; std::vector<Seed> g_dots; constexpr size_t kDotsMost = 5000; double g_dots_at = -1e9;
float rough(float x, float y) { const int i = static_cast<int>(std::floor(x)), j = static_cast<int>(std::floor(y)); return base_at(i, j) + change_at(i, j); } // the height without the finest
bool behind_land(float x, float y, float z)
{
    const float dx = x - E.x, dy = y - E.y, dz = z - E.z; const int n = std::clamp(static_cast<int>(std::hypot(dx, dy) / 70), 1, 20); for (int i = 1; i < n; ++i) { const float t = static_cast<float>(i) / static_cast<float>(n); if (rough(E.x + dx * t, E.y + dy * t) > E.z + dz * t + 4) return true; } return false;
}
void choose_dots()
{
    g_dots_at = now(); g_dots.clear(); struct In { const Unbuilt* u; float each; }; static std::vector<In> in_; in_.clear(); double all = 0; const float away = std::clamp((E.z - std::max(rough(E.x, E.y), 0.f)) * 8, 500.f, 4000.f); float f[3]; forward(f); const float fl = std::hypot(f[0], f[1]);
    for (const auto& [k, u] : g_unbuilt) {
        const float x = static_cast<float>(static_cast<int>(k >> 32) * 64 + 32), y = static_cast<float>(static_cast<int>(static_cast<uint32_t>(k)) * 64 + 32), d = std::hypot(x - E.x, y - E.y); if (d > away) continue;
        if (d > 150) { if (fl > .5f && ((x - E.x) * f[0] + (y - E.y) * f[1]) / fl < d * .45f) continue; /* beside or behind the picture */ if (behind_land(x, y, rough(x, y) + 9)) continue; }
        const float each = 1 + d / 250; in_.push_back({&u, each}); all += static_cast<double>(u.l.size() + (Pl.on ? u.gone.size() : 0)) / each; // far away not every one
    }
    const std::vector<Tall> t_is = talls(); std::vector<Tall> t_was(g_built_kinds.size()); for (size_t i = 0; i < t_was.size(); ++i) if (const Item* m = item_of(g_built_kinds[i])) t_was[i] = {std::max(.2f, m->hi[2]), std::max(.2f, m->hi[0] - m->lo[0])};
    const float thin = std::max(1.f, static_cast<float>(all / static_cast<double>(kDotsMost - 100))); float rest = .5f; // of the way to the next one; it goes on from field to field, so that thin places get their share too
    for (const In& q : in_) for (int g = 0; g < (Pl.on ? 2 : 1); ++g) { const std::vector<Plant>& l = g ? q.u->gone : q.u->l; const float step = q.each * thin, n = static_cast<float>(l.size()); float i = rest * step; for (; i < n && g_dots.size() < kDotsMost; i += step) { const Plant& p = l[static_cast<size_t>(i)]; { const float big = static_cast<float>(p.size) * .01f; const Tall& t = g ? t_was[p.kind] : t_is[p.kind]; g_dots.push_back({{p.at[0], p.at[1], rough(p.at[0], p.at[1])}, g != 0, g != 0 || !g_unknown.count(g_plant_kinds[p.kind]), t.high * big, t.wide * big, spot_of(p)}); } } rest = std::max(0.f, (i - n) / step); }
}
void paint_plant(float x, float y, float high, float wide, float s) // one that has no room as an object: a small tree in the colours of the land, no green dot. high, wide: in the picture
{
    if (high < 5 * s) { const float z = std::clamp(high, 1.6f, 3.f) * s; box(x - z / 2, y - z, z, z, {.17f, .27f, .11f, .8f}, z / 2); return; } const float top = high * (high > 9 * s && high > wide ? .62f : 1.f), w = std::clamp(wide, high * .3f, high * 1.3f); // its crown, over a trunk when it is a tree
    if (top < high) box(x - high * .03f - .5f * s, y - high * .55f, high * .06f + 1 * s, high * .55f, {.20f, .16f, .11f, .9f}, 0); box(x - w / 2, y - high, w, top, {.10f, .17f, .07f, .92f}, std::min(w, top) / 2); box(x - w * .34f, y - high + top * .04f, w * .55f, top * .5f, {.20f, .30f, .12f, .85f}, std::min(w * .55f, top * .5f) / 2);
}
void draw_plants(float s)
{
    const bool more = !g_plants_new.empty(); look_unbuilt(); if (E.settings || g_unbuilt.empty()) { g_dots.clear(); g_dots_at = -1e9; return; } static float was[5]{}; static bool page = false; const float is[5]{E.x, E.y, E.z, E.turn, E.tilt}; bool moved = page != Pl.on; for (int i = 0; i < 5; ++i) moved = moved || std::fabs(is[i] - was[i]) > (i < 3 ? 3.f : .03f);
    if ((more && now() - g_dots_at > 60) || (moved && now() - g_dots_at > 350) || now() - g_dots_at > 3000) { std::memcpy(was, is, sizeof was); page = Pl.on; choose_dots(); }
    static std::vector<std::pair<float, const Seed*>> far_; far_.clear(); for (const Seed& q : g_dots) if (q.gone || !q.known || !g_live_now.count(q.spot)) far_.emplace_back(std::hypot(q.at[0] - E.x, q.at[1] - E.y, q.at[2] - E.z), &q); std::sort(far_.begin(), far_.end(), [](const auto& a, const auto& b) { return a.first > b.first; }); // the far ones first, so that the near ones cover them
    const float lens = g_view_h / 2 / std::tan(kLens / 2); for (const auto& [e, d] : far_) { const Seed& q = *d; float px, py; if (!on_screen(q.at[0], q.at[1], q.at[2], &px, &py) || px < 0 || py < 0 || px > g_view_w || py > g_view_h + 40) continue;
        if (q.gone) { const float z = std::clamp(700 / std::max(e, 1.f), 2.5f, 6.f) * s; box(px - z / 2, py - z / 2, z, z, {kWrong.r, kWrong.g, kWrong.b, .85f}, z / 2); continue; }
        paint_plant(px, py, q.high * lens / std::max(e, 1.f), q.wide * lens / std::max(e, 1.f), s); }
}
#include "forest.inl"
void plants_tick() { if (Fo.on) forest_go(8); if (Pl.fresh && now() - Pl.since > 1500 && !E.drag) keep_brushes(); }
