// sea.inl: the sea round the island: spots of calm water, places with waves of their own height and places with a colour of their own. Round, with a soft edge. AtlasVI only keeps them; the builder makes them real.
enum SeaKind { Calm_, Colour_, Waves_, SeaKinds }; constexpr const char* kSeaKind[SeaKinds] = {"calm", "colour", "waves"}; constexpr float kSeaLeast[SeaKinds + 1] = {50, 15, 50, 15}, kSeaMost = 2000; // the game knows the waves every 16 m and the colour every 4 m, so smaller ones would be nothing but dots
struct Water { int kind = Calm_; float at[2]{}, r = 150, soft = .5f, strength = 1; int col[3]{33, 189, 179}; int beach = 0; }; // strength of waves: 0 flat like a pond, .35 an open beach, .8 a kilometre out, 1 the open ocean. beach: the waves that roll in on the beaches inside the ring
constexpr int Beaches = 5; constexpr const char* kBeach[Beaches] = {"own", "none", "small", "normal", "big"};
struct Lake { float at[2]{}, level = 0, bottom = 0, spill = 0; std::vector<std::array<int, 4>> l; std::array<int, 4> all{0, 0, -1, -1}; bool operator==(const Lake& o) const { return at[0] == o.at[0] && at[1] == o.at[1] && level == o.level && bottom == o.bottom && spill == o.spill && l == o.l; } }; void lake_box(Lake& w); // all: round all of its rectangles, for a quick no. // water higher up: a place on its floor, how high it stands, how low its floor is, where it would run out, and its rectangles (x, y, x, y). See lakes.inl
constexpr size_t kLakes = 200, kLakeBoxes = 200, kLakePieces = 1000; float water_top(float x, float y); /* how high the water stands here: 0 is the sea */ float waterline(float x, float y); /* the same, and beside it on its shore too */ struct SeaPlan { bool any = false, coast = true; std::vector<Water> l; std::vector<Lake> lakes; } g_sea; // any: has somebody ever set something here? If not, the plan says nothing and the sea stays the map's own, which is calm along the coast
std::optional<SeaPlan> g_stroke_sea;
void touch_sea() { if (!g_stroke_sea) g_stroke_sea = g_sea; g_sea.any = true; }
std::string sea_text()
{
    std::string o = std::string("{\"calm_coast\": ") + (g_sea.coast ? "true" : "false") + ", \"zones\": ["; char t[300]; const char* gap = "";
    for (const Water& w : g_sea.l) { std::snprintf(t, sizeof t, "%s{\"kind\": \"%s\", \"at\": [%.2f, %.2f], \"radius\": %.1f, \"soft\": %.3f, \"strength\": %.3f", gap, kSeaKind[w.kind], w.at[0], w.at[1], w.r, w.soft, w.strength); o += t; if (w.kind == Colour_) { std::snprintf(t, sizeof t, ", \"colour\": [%d, %d, %d]", w.col[0], w.col[1], w.col[2]); o += t; } if (w.kind == Waves_) o += std::string(", \"beach\": \"") + kBeach[w.beach] + "\""; o += "}"; gap = ", "; }
    if (g_sea.lakes.empty()) return o + "]}"; o += "], \"lakes\": ["; gap = "";
    for (const Lake& w : g_sea.lakes) { std::snprintf(t, sizeof t, "%s{\"at\": [%.2f, %.2f], \"level\": %.3f, \"water\": [", gap, w.at[0], w.at[1], w.level); o += t; gap = ""; for (const auto& b : w.l) { std::snprintf(t, sizeof t, "%s[%d, %d, %d, %d]", gap, b[0], b[1], b[2], b[3]); o += t; gap = ", "; } o += "]}"; gap = ", "; }
    return o + "]}";
}
void read_sea(const J& j) // what is not understood is left out: the sea never stops a map from opening
{
    g_sea = {}; if (j.k != '{') return; g_sea.any = true; g_sea.coast = j["calm_coast"].k != 'f';
    for (const J& q : j["zones"].a) {
        Water w; int kind = -1; for (int i = 0; i < SeaKinds; ++i) if (q["kind"].s == kSeaKind[i]) kind = i; if (kind < 0) continue; w.kind = kind; for (int i = 0; i < Beaches; ++i) if (q["beach"].s == kBeach[i]) w.beach = i; if (q["at"].a.size() != 2) continue; for (size_t i = 0; i < 2; ++i) w.at[i] = q["at"].a[i].f();
        w.r = std::clamp(q["radius"].f(150), kSeaLeast[w.kind], kSeaMost); w.soft = std::clamp(q["soft"].f(.5f), 0.f, 1.f); w.strength = std::clamp(q["strength"].f(1), 0.f, 1.f); if (q["colour"].a.size() == 3) for (size_t i = 0; i < 3; ++i) w.col[i] = std::clamp(q["colour"].a[i].i(), 0, 255); g_sea.l.push_back(w);
    }
    for (const J& q : j["lakes"].a) {
        Lake w; if (q["at"].a.size() != 2 || g_sea.lakes.size() >= kLakes) continue; for (size_t i = 0; i < 2; ++i) w.at[i] = q["at"].a[i].f(); w.level = q["level"].f(); if (!(w.level > 0 && w.level < 1500)) continue; for (const J& b : q["water"].a) if (b.a.size() == 4 && w.l.size() < kLakeBoxes) { std::array<int, 4> e; for (size_t i = 0; i < 4; ++i) e[i] = std::clamp(b.a[i].i(), -32000, 32000); if (e[2] > e[0] && e[3] > e[1]) w.l.push_back(e); }
        if (!w.l.empty()) lake_box(w), g_sea.lakes.push_back(std::move(w));
    }
}
