// sea_view.inl: the Sea page: setting, picking, moving and drawing the places of sea.inl
enum SeaTool { SeaHand, SeaCalm, SeaColour, SeaWaves, SeaAway, SeaTools }; constexpr const char* kSeaTool[SeaTools] = {"Hand", "Calm water", "Wave color", "Waves", "Remove"}; constexpr const char* kSeaName[SeaKinds] = {"Calm water", "Wave color", "Waves"};
constexpr struct { const char* name; int c[3]; } kSeaColour[] = {{"Turquoise", {33, 189, 179}}, {"Emerald", {28, 140, 92}}, {"Bright blue", {38, 128, 224}}, {"Deep blue", {14, 40, 104}}, {"Violet", {122, 84, 190}}, {"Rose", {232, 118, 160}}, {"Gold", {226, 170, 70}}, {"Black", {10, 14, 18}}}; constexpr int SeaColours = static_cast<int>(std::size(kSeaColour));
struct { bool on = false; int tool = SeaCalm, colour = 0, pick = -1; float r[SeaKinds] = {200, 100, 300}, soft[SeaKinds] = {.5f, .5f, .5f}, strength[SeaKinds] = {1, 1, .8f}, hold[2]{}; int beach = 0; bool held = false; double at = 0; } W;
int sea_kind() { return W.tool == SeaHand && W.pick >= 0 ? g_sea.l[static_cast<size_t>(W.pick)].kind : W.tool == SeaColour ? Colour_ : W.tool == SeaWaves ? Waves_ : Calm_; }
float& sea_force() { return W.strength[sea_kind()]; }
void sea_tidy() { if (W.pick >= static_cast<int>(g_sea.l.size())) W.pick = -1; }
void sea_done() { W.held = false; if (g_stroke_sea) end_stroke(); } // a slider or the wheel: all its little moves are one step back
Water* sea_picked() { sea_tidy(); return W.tool == SeaHand && W.pick >= 0 ? &g_sea.l[static_cast<size_t>(W.pick)] : nullptr; }
int sea_under(float x, float y) { int o = -1; float least = 9e9f; for (size_t i = 0; i < g_sea.l.size(); ++i) { const Water& w = g_sea.l[i]; if (std::hypot(x - w.at[0], y - w.at[1]) <= w.r && w.r < least) { least = w.r; o = static_cast<int>(i); } } return o; } // the smallest one, so that one inside another can be reached
float sea_size(float t, int kind) { const float r = kSeaLeast[kind] * std::pow(kSeaMost / kSeaLeast[kind], t); return r < 100 ? std::round(r) : std::round(r / 5) * 5; }
void sea_slider(int id, float t) // 0 size, 1 strength, 2 soft edge
{
    Water* w = sea_picked(); if (w) { touch_sea(); W.at = now(); } const int k = sea_kind(); if (id == 0) (w ? w->r : W.r[k]) = sea_size(t, k); else if (id == 1) (w ? w->strength : sea_force()) = std::max(k == Waves_ ? 0.f : .05f, std::round(t * 20) / 20); else (w ? w->soft : W.soft[k]) = t; if (!w) settings_changed();
}
float sea_slides(int id) { const Water* w = sea_picked(); const int k = sea_kind(); return id == 0 ? std::log((w ? w->r : W.r[k]) / kSeaLeast[k]) / std::log(kSeaMost / kSeaLeast[k]) : id == 1 ? w ? w->strength : sea_force() : w ? w->soft : W.soft[k]; }
void sea_colour(int i) { W.colour = i; if (Water* w = sea_picked(); w && w->kind == Colour_) { sea_done(); touch_sea(); std::memcpy(w->col, kSeaColour[i].c, sizeof w->col); end_stroke(); } }
void sea_beach(int i) { W.beach = i; if (Water* w = sea_picked(); w && w->kind == Waves_) { sea_done(); touch_sea(); w->beach = i; end_stroke(); } }
void sea_remove(int i) { if (i < 0 || i >= static_cast<int>(g_sea.l.size())) return; sea_done(); touch_sea(); say(std::string(kSeaName[g_sea.l[static_cast<size_t>(i)].kind]) + " removed"); g_sea.l.erase(g_sea.l.begin() + i); W.pick = -1; end_stroke(); }
void sea_press(float x, float y, bool first)
{
    if (W.tool == SeaHand) {
        if (first) { sea_done(); W.pick = sea_under(x, y); if (W.pick >= 0) { const Water& w = g_sea.l[static_cast<size_t>(W.pick)]; W.hold[0] = x - w.at[0]; W.hold[1] = y - w.at[1]; W.held = true; } }
        else if (Water* w = W.held ? sea_picked() : nullptr) { const float a = x - W.hold[0], b = y - W.hold[1]; if (std::hypot(a - w->at[0], b - w->at[1]) > .5f) { touch_sea(); w->at[0] = a; w->at[1] = b; } } return;
    }
    if (!first) return; if (W.tool == SeaAway) { const int i = sea_under(x, y); if (i < 0) say("Nothing of the sea is here", kDim); else sea_remove(i); return; }
    if (g_sea.l.size() >= 500) { say("There are 500 places already, no more will fit", kRed); return; } Water w; w.kind = sea_kind(); w.at[0] = x; w.at[1] = y; w.r = W.r[w.kind]; w.soft = W.soft[w.kind]; w.strength = sea_force(); w.beach = w.kind == Waves_ ? W.beach : 0; std::memcpy(w.col, kSeaColour[W.colour].c, sizeof w.col); touch_sea(); g_sea.l.push_back(w); end_stroke(); say(w.kind == Calm_ ? "Calm water here" : w.kind == Waves_ ? "Waves of their own here" : std::string(kSeaColour[W.colour].name) + " waves here", kAccent);
}
