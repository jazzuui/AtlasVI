// sea.inl: the sea round the island: spots of calm water, places with waves of their own height and places with a colour of their own. Round, with a soft edge. AtlasVI only keeps them; the builder makes them real.
enum SeaKind { Calm_, Colour_, Waves_, SeaKinds }; constexpr const char* kSeaKind[SeaKinds] = {"calm", "colour", "waves"}; constexpr float kSeaLeast[SeaKinds + 1] = {50, 15, 50, 15}, kSeaMost = 2000; // the game knows the waves every 16 m and the colour every 4 m, so smaller ones would be nothing but dots
struct Water { int kind = Calm_; float at[2]{}, r = 150, soft = .5f, strength = 1; int col[3]{33, 189, 179}; int beach = 0; }; // strength of waves: 0 flat like a pond, .35 an open beach, .8 a kilometre out, 1 the open ocean. beach: the waves that roll in on the beaches inside the ring
constexpr int Beaches = 5; constexpr const char* kBeach[Beaches] = {"own", "none", "small", "normal", "big"};
struct SeaPlan { bool any = false, coast = true; std::vector<Water> l; } g_sea; // any: has somebody ever set something here? If not, the plan says nothing and the sea stays the map's own, which is calm along the coast
std::optional<SeaPlan> g_stroke_sea;
void touch_sea() { if (!g_stroke_sea) g_stroke_sea = g_sea; g_sea.any = true; }
std::string sea_text()
{
    std::string o = std::string("{\"calm_coast\": ") + (g_sea.coast ? "true" : "false") + ", \"zones\": ["; char t[300]; const char* gap = "";
    for (const Water& w : g_sea.l) { std::snprintf(t, sizeof t, "%s{\"kind\": \"%s\", \"at\": [%.2f, %.2f], \"radius\": %.1f, \"soft\": %.3f, \"strength\": %.3f", gap, kSeaKind[w.kind], w.at[0], w.at[1], w.r, w.soft, w.strength); o += t; if (w.kind == Colour_) { std::snprintf(t, sizeof t, ", \"colour\": [%d, %d, %d]", w.col[0], w.col[1], w.col[2]); o += t; } if (w.kind == Waves_) o += std::string(", \"beach\": \"") + kBeach[w.beach] + "\""; o += "}"; gap = ", "; }
    return o + "]}";
}
void read_sea(const J& j) // what is not understood is left out: the sea never stops a map from opening
{
    g_sea = {}; if (j.k != '{') return; g_sea.any = true; g_sea.coast = j["calm_coast"].k != 'f';
    for (const J& q : j["zones"].a) {
        Water w; int kind = -1; for (int i = 0; i < SeaKinds; ++i) if (q["kind"].s == kSeaKind[i]) kind = i; if (kind < 0) continue; w.kind = kind; for (int i = 0; i < Beaches; ++i) if (q["beach"].s == kBeach[i]) w.beach = i; if (q["at"].a.size() != 2) continue; for (size_t i = 0; i < 2; ++i) w.at[i] = q["at"].a[i].f();
        w.r = std::clamp(q["radius"].f(150), kSeaLeast[w.kind], kSeaMost); w.soft = std::clamp(q["soft"].f(.5f), 0.f, 1.f); w.strength = std::clamp(q["strength"].f(1), 0.f, 1.f); if (q["colour"].a.size() == 3) for (size_t i = 0; i < 3; ++i) w.col[i] = std::clamp(q["colour"].a[i].i(), 0, 255); g_sea.l.push_back(w);
    }
}
