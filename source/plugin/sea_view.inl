// sea_view.inl: the Sea page: calm water, colours and waves are painted on the sea with a brush, and wiped off again.
// What the brush leaves behind are the places of sea.inl: many round ones that lie over each other. Nobody sees them as such, and the builder makes one water of them.
enum SeaTool { SeaCalm, SeaColour, SeaWaves, SeaLake, SeaAway, SeaTools }; constexpr const char* kSeaTool[SeaTools] = {"Calm water", "Wave color", "Waves", "Lake", "As it was"}; void lake_press(float x, float y); void lake_slider(int id, float t); float lake_slides(int id);
constexpr struct { const char* name; int c[3]; } kSeaColour[] = {{"Turquoise", {33, 189, 179}}, {"Emerald", {28, 140, 92}}, {"Bright blue", {38, 128, 224}}, {"Deep blue", {14, 40, 104}}, {"Violet", {122, 84, 190}}, {"Rose", {232, 118, 160}}, {"Gold", {226, 170, 70}}, {"Black", {10, 14, 18}}}; constexpr int SeaColours = static_cast<int>(std::size(kSeaColour));
struct { bool on = false; int tool = SeaCalm, colour = 0, wipe = 0; float r[SeaKinds + 1] = {200, 100, 300, 150}, soft[SeaKinds + 1] = {.5f, .5f, .5f, 0}, strength[SeaKinds + 1] = {1, 1, .8f, 1}, last[2]{}; int beach = 0; bool full = false, view = false; double at = 0; } W; // wipe: 0 all of it, else one kind + 1; view: the overlay
constexpr size_t kSeaPlaces = 500; // the builder takes no more
int sea_kind() { return W.tool == SeaColour ? Colour_ : W.tool == SeaWaves ? Waves_ : W.tool == SeaAway ? SeaKinds : Calm_; }
float& sea_force() { return W.strength[sea_kind()]; }
void sea_done() { if (g_stroke_sea) end_stroke(); }
float sea_size(float t, int kind) { const float r = kSeaLeast[kind] * std::pow(kSeaMost / kSeaLeast[kind], t); return r < 100 ? std::round(r) : std::round(r / 5) * 5; }
void sea_slider(int id, float t) // 0 size, 1 strength, 2 soft edge
{
    if (W.tool == SeaLake) { lake_slider(id, t); return; } const int k = sea_kind(); if (id == 0) W.r[k] = sea_size(t, k); else if (k == SeaKinds) return; else if (id == 1) W.strength[k] = std::max(k == Waves_ ? 0.f : .05f, std::round(t * 20) / 20); else W.soft[k] = t; settings_changed();
}
float sea_slides(int id) { if (W.tool == SeaLake) return lake_slides(id); const int k = sea_kind(); return id == 0 ? std::log(W.r[k] / kSeaLeast[k]) / std::log(kSeaMost / kSeaLeast[k]) : id == 1 ? W.strength[k] : W.soft[k]; }
void sea_colour(int i) { W.colour = i; }
void sea_beach(int i) { W.beach = i; }
bool sea_same(const Water& a, const Water& b) { return a.kind == b.kind && a.r == b.r && a.soft == b.soft && a.strength == b.strength && a.beach == b.beach && (a.kind != Colour_ || std::memcmp(a.col, b.col, sizeof a.col) == 0); }
void lay_sea(float x, float y) // one touch of the brush
{
    Water w; w.kind = sea_kind(); w.at[0] = x; w.at[1] = y; w.r = W.r[w.kind]; w.soft = W.soft[w.kind]; w.strength = W.strength[w.kind]; w.beach = w.kind == Waves_ ? W.beach : 0; std::memcpy(w.col, kSeaColour[W.colour].c, sizeof w.col);
    if (w.kind != Waves_ && w.strength < 1) w.strength = 1 - std::cbrt(1 - w.strength); // about three touches lie over each other everywhere, and together they are to be what the bar says
    for (size_t i = g_sea.l.size(); i-- > 0;) { const Water& q = g_sea.l[i]; if (q.kind != w.kind) continue; const float d = std::hypot(q.at[0] - x, q.at[1] - y); if (sea_same(q, w)) { if (d < w.r * .35f) return; } else if (d < q.r + w.r) break; } // painted here already, and nothing else over it
    std::vector<Water> keep; for (const Water& q : g_sea.l) if (q.kind != w.kind || W.strength[w.kind] < 1 || std::hypot(q.at[0] - x, q.at[1] - y) + q.r > w.r * (1 - .5f * w.soft)) keep.push_back(q); // what lies under it whole is gone
    if (keep.size() >= kSeaPlaces) { if (!W.full) say("The sea is full of paint. A bigger brush needs less of it", kRed); W.full = true; return; } touch_sea(); g_sea.l.swap(keep); g_sea.l.push_back(w);
}
void wipe_sea(float x, float y, float r) // takes the paint away under the brush. A big place that is only touched falls into smaller ones, and those under the brush go
{
    std::vector<Water> todo(g_sea.l.rbegin(), g_sea.l.rend()), keep; bool any = false;
    while (!todo.empty()) {
        const Water w = todo.back(); todo.pop_back(); if (std::any_of(keep.begin(), keep.end(), [&](const Water& q) { return q.kind == w.kind && q.strength == w.strength && q.beach == w.beach && std::memcmp(q.col, w.col, sizeof w.col) == 0 && w.r < q.r * 1.001f && std::hypot(q.at[0] - w.at[0], q.at[1] - w.at[1]) + w.r <= q.r + w.r * .3f && w.r < 1000 && any; })) continue; /* the pieces of two big places often meet */ const float d = std::hypot(w.at[0] - x, w.at[1] - y); if ((W.wipe && w.kind != W.wipe - 1) || d >= r + w.r * .8f) { keep.push_back(w); continue; }
        const bool small = w.r <= r * .6f || w.r < 2 * kSeaLeast[w.kind]; if (small || d + w.r <= r || keep.size() + todo.size() + 7 > kSeaPlaces) { if (d < r + w.r * .2f) any = true; else keep.push_back(w); continue; }
        any = true; Water q = w; q.r = w.r / 2; q.soft = w.soft * .7f; for (int i = 6; i-- > 0;) { const float a = static_cast<float>(i) * kPi / 3; q.at[0] = w.at[0] + std::cos(a) * q.r; q.at[1] = w.at[1] + std::sin(a) * q.r; todo.push_back(q); } q.at[0] = w.at[0]; q.at[1] = w.at[1]; todo.push_back(q);
    }
    if (any) { touch_sea(); g_sea.l.swap(keep); }
}
void sea_press(float x, float y, bool first) // held down: along the mouse's way, as close together as the brush needs
{
    if (W.tool == SeaLake) { if (first) lake_press(x, y); return; } const float r = W.r[sea_kind()], gap = r * (W.tool == SeaAway ? .3f : .5f); if (first) { sea_done(); W.full = false; } else if (std::hypot(x - W.last[0], y - W.last[1]) < gap) return;
    const auto one = [&](float a, float b) { if (W.tool == SeaAway) wipe_sea(a, b, r); else lay_sea(a, b); }; if (first) { one(x, y); W.last[0] = x; W.last[1] = y; return; }
    const float dx = x - W.last[0], dy = y - W.last[1], l = std::hypot(dx, dy); const int n = std::min(static_cast<int>(l / gap), 60); for (int i = 1; i <= n; ++i) one(W.last[0] + dx / l * gap * static_cast<float>(i), W.last[1] + dy / l * gap * static_cast<float>(i)); W.last[0] += dx / l * gap * static_cast<float>(n); W.last[1] += dy / l * gap * static_cast<float>(n);
}
