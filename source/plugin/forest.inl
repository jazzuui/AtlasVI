// forest.inl: the tool "Forest" of the page Plants. One press, and the trees of the brush stand wherever jungle leaves are painted. What grows where follows from the place alone: the same land always gets the same forest.
// The spots lie on a net whose knots are pushed about, so no two trunks stand in one place and no rows are to be seen. Big crowns keep away from sand and roads; the slimmest tree of the brush may stand closer
struct
{
    bool on = false, wide = false, known = false; std::vector<int64_t> fields; size_t at = 0, put = 0; std::vector<std::pair<uint64_t, int>> tree, low; int trees = 0, lows = 0, steep = 0; float step = 13, few = 0, vary = .5f; uint64_t thin = 0;
} Fo; // tree, low: the brush's trees and its other plants, trees, lows: their numbers together; step: metres from tree to tree; few: small plants for each tree; thin: the tree that needs the least room; known: there were plants before
constexpr int kLeaves = 150; constexpr float kForestShore = 1.2f, kForestSteep = 1.3f, kLowest = 7; // from how much jungle leaves on (of 255), how high above the sea, how steep; metres between trees at least, at 100 %
uint32_t lot(int x, int y, int k) { uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u + static_cast<uint32_t>(k) * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; h *= 2654435769u; return h ^ (h >> 15); } // always the same for a place
float lot_part(uint32_t h, int from) { return static_cast<float>((h >> from) & 1023) / 1024; } // 0 to 1
uint32_t paint_at(float x, float y) // the paint of this metre, 0: none
{
    const int i = static_cast<int>(std::floor(x)), j = static_cast<int>(std::floor(y)); const auto f = g_paint.find(key(down(i), down(j))); return f == g_paint.end() ? 0 : f->second[static_cast<size_t>((j & 63) * 64 + (i & 63))];
}
int leaves_of(uint32_t v) { return v >> 24 < 128 ? 0 : std::max(0, 255 - static_cast<int>((v & 255) + (v >> 8 & 255) + (v >> 16 & 255))); }
bool sand_of(uint32_t v) { return v >> 24 >= 128 && (v & 255) > 145; }
bool forest_free(float x, float y, const Room& r) // may such a tree stand here?
{
    const float z = height(x, y); if (z - water_top(x, y) < kForestShore || allow_at(static_cast<int>(std::floor(x)), static_cast<int>(std::floor(y))) < .5f || in_blot(Grow.blots, x, y, r.gap)) return false;
    const float gx = (height(x + 3, y) - height(x - 3, y)) / 6, gy = (height(x, y + 3) - height(x, y - 3)) / 6, s = std::hypot(gx, gy); if (s > kForestSteep || (Fo.steep && (s > .4f) != (Fo.steep == 1)) || RockHere().under(x, y, kTrunk)) return false; // and no forest on bare rock
    const float wide = std::min(11.f, r.gap * 1.3f + .8f); for (const float d : {wide, wide * .68f, wide * .36f}) for (int i = 0; i < 12; ++i) if (const float a = static_cast<float>(i) * kPi / 6; sand_of(paint_at(x + d * std::cos(a), y + d * std::sin(a)))) return false;
    return !Fo.known || grow_free(x, y, r, 1);
}
bool forest_put(uint64_t m, float x, float y, uint32_t h)
{
    const int64_t k = plant_field(x, y); const int kind = plant_kind(m); if (kind < 0 || g_plants_n >= kPlantsMost) return false; if (const auto f = g_plants.find(k); f != g_plants.end() && f->second.size() >= kPlantsField) return false;
    touch_plants(k).push_back({{x, y, height(x, y)}, static_cast<uint16_t>(kind), static_cast<uint8_t>(h >> 24), static_cast<uint8_t>(std::lround(100 * (1 + (lot_part(h, 0) * 2 - 1) * .4f * Fo.vary))), 0xFFFFFFFFu}); ++g_plants_n; ++Fo.put; return true;
}
uint64_t forest_pick(const std::vector<std::pair<uint64_t, int>>& l, int all, float w) { int n = static_cast<int>(w * static_cast<float>(all)); for (const auto& [m, c] : l) if ((n -= c) < 0) return m; return l.back().first; }
void forest_field(int64_t k)
{
    const float x0 = static_cast<float>(static_cast<int>(k >> 32) * 64), y0 = static_cast<float>(static_cast<int>(static_cast<uint32_t>(k)) * 64), step = Fo.step; const auto cell = [&](float v) { return static_cast<int>(std::floor(v / step)); };
    for (int j = cell(y0) - 1; j <= cell(y0 + 64); ++j) for (int i = cell(x0) - 1; i <= cell(x0 + 64); ++i) {
        const uint32_t h = lot(i, j, 1), q = lot(i, j, 2); const float x = (static_cast<float>(i) + .15f + .7f * lot_part(h, 0)) * step, y = (static_cast<float>(j) + .15f + .7f * lot_part(h, 10)) * step; if (x < x0 || y < y0 || x >= x0 + 64 || y >= y0 + 64 || leaves_of(paint_at(x, y)) < kLeaves) continue; // each knot belongs to one field
        uint64_t m = forest_pick(Fo.tree, Fo.trees, lot_part(q, 0)); if (!forest_free(x, y, room_kept(m))) { if (q >> 31 || m == Fo.thin) continue; m = Fo.thin; if (!forest_free(x, y, room_kept(m))) continue; } // at the edges a slim one, at every second place
        if (!forest_put(m, x, y, lot(i, j, 3)) || Fo.low.empty()) continue; const int n = static_cast<int>(Fo.few + lot_part(q, 10));
        for (int e = 0; e < n; ++e) { const uint32_t u = lot(i, j, 10 + e); const float a = lot_part(u, 0) * 2 * kPi, d = 1.3f + lot_part(u, 10) * step * .75f, px = x + d * std::cos(a), py = y + d * std::sin(a); const uint64_t w = forest_pick(Fo.low, Fo.lows, lot_part(u, 20)); if (leaves_of(paint_at(px, py)) < 90 || height(px, py) < .6f || rocky(px, py) || in_blot(Grow.blots, px, py, .3f) || (Fo.known && !grow_free(px, py, room_kept(w), 1))) continue; forest_put(w, px, py, lot(i, j, 50 + e)); }
    }
}
void forest_end() // all of it stands there, or it was stopped: one step for Undo
{
    if (!Fo.on) return; Fo.on = false; const bool all = Fo.at >= Fo.fields.size(); const size_t n = Fo.put; Grow.full = false; grow_end(); end_stroke(); log("[Sculptor] forest: %zu plants, a tree every %.1f m%s", n, Fo.step, all ? "" : ", stopped"); Fo.fields.clear();
    say(!n ? "Nothing new can grow there: there's a tree everywhere already" : many(n) + " plants are growing" + (Fo.wide ? ", as many as this map can hold" : "") + ". Save plants them for real", n ? kAccent : kYellow, 6);
}
void forest_go(double ms) { const double t0 = now(); while (Fo.on) { if (Fo.at >= Fo.fields.size()) { forest_end(); return; } forest_field(Fo.fields[Fo.at++]); if (now() - t0 > ms) return; } }
void mount_rest(); void forest_rest() { mount_rest(); forest_go(1e12); } // something else is about to happen: the rest of it at once
void forest_begin()
{
    const PlantBrush* const b = brush_now(); if (!b || Fo.on) return; Fo = {}; Fo.steep = g_set.steep; Fo.vary = b->vary; float gap = 0, least = 1e9f;
    for (const auto& [m, n] : b->l) { if (g_absent.count(m) || wet_of(m)) continue; const Room r = room_kept(m); if (r.layer != 2) { Fo.low.emplace_back(m, n); Fo.lows += n; continue; } Fo.tree.emplace_back(m, n); Fo.trees += n; gap += r.gap * static_cast<float>(n); if (r.gap < least) { least = r.gap; Fo.thin = m; } }
    if (Fo.tree.empty()) { say("This brush has no trees. Pick one that has, like Rainforest", kYellow, 5); return; }
    size_t spots = 0; for (const auto& [k, f] : g_paint) { size_t n = 0; for (size_t j = 4; j < 64; j += 8) for (size_t i = 4; i < 64; i += 8) n += leaves_of(f[j * 64 + i]) >= kLeaves; if (n) { Fo.fields.push_back(k); spots += n; } }
    if (Fo.fields.empty()) { say("Forests grow on jungle leaves. Paint some first, on the page Paint", kYellow, 6); return; } std::sort(Fo.fields.begin(), Fo.fields.end());
    const float area = static_cast<float>(spots) * 64, dense = std::max(.0625f, g_set.strength / 8), room = std::max(1.f, static_cast<float>(kPlantsMost - std::min(g_plants_n, kPlantsMost)) * .97f); if (room < 100) { say("The map is full: " + many(kPlantsMost) + " plants at most", kYellow, 5); return; }
    Fo.step = std::clamp(std::max(kLowest, gap / static_cast<float>(Fo.trees) * 1.9f) / std::sqrt(dense), 4.f, 60.f); Fo.few = std::min(4.f, static_cast<float>(Fo.lows) / static_cast<float>(Fo.trees)); float n = area / (Fo.step * Fo.step);
    if (n > room) { Fo.step = std::sqrt(area / room); Fo.few = 0; Fo.wide = true; } else if (n * (1 + Fo.few) > room) Fo.few = (room - n) / n; // trees first, then what grows between them
    Fo.known = g_plants_n > 0; Fo.on = true; grow_begin(); if (Fo.known) for (const auto& [k, l] : g_plants) grow_know(k);
}
void forest_press() { if (Fo.on) forest_end(); else forest_begin(); } // the button: a second click stops it
float forest_part() { return Fo.fields.empty() ? 0 : static_cast<float>(Fo.at) / static_cast<float>(Fo.fields.size()); }
