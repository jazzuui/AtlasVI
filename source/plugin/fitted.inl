// fitted.inl: the ground fits itself to the houses that stand on it. It is a layer of its own over the user's land (g_fit): the land itself stays as it was shaped, so where a house is moved, turned or taken away, the hill is back.
// Saved is what one sees (terrain.bin: the builder and the overview need nothing new), and beside it the user's own land of those fields (own.bin). Without own.bin the seen land simply counts as the user's own.
float own_at(int x, int y) { return base_at(x, y) + field_at(g_change, x, y); }
float own_height(float x, float y)
{
    const float a = std::floor(x), b = std::floor(y), u = x - a, v = y - b; const int i = static_cast<int>(a), j = static_cast<int>(b);
    return (own_at(i, j) * (1 - u) + own_at(i + 1, j) * u) * (1 - v) + (own_at(i, j + 1) * (1 - u) + own_at(i + 1, j + 1) * u) * v;
}
constexpr float kPadEdge = 1, kPadLow = .06f, kPadMost = 8; // so far the level ground goes beyond the walls; so little under the floor it lies, that no grass comes through; a house raised or sunk by more than that stands without
bool is_house(uint64_t model) { const Item* const m = item_of(model); return m && (g_stands.count(model) || g_parts_of.count(model)) && m->hi[0] - m->lo[0] >= 3 && m->hi[1] - m->lo[1] >= 3; }
bool with_land(uint64_t model) { return is_house(model) || old_bridge(model); } // the land comes up to these, and goes down with them
float lift_of(const Thing& t) { const Item* const i = item_of(t.model); return t.up + (i ? bottom_of(*i) : 0); } // how high a thing stands over the land. Below 0: so deep in the ground
struct Pad { float x, y, co, si, lo[2], hi[2], z, bank, fast[2] = {1, 1}; }; // fast: how much sooner than elsewhere its slope is over behind and ahead of it
bool pad_of(const Thing& t, Pad& p)
{
    if (t.free || t.loose || !is_house(t.model)) return false; const Item& m = *item_of(t.model); const float under = own_height(t.at[0], t.at[1]), lift = t.up + bottom_of(m); if (under < .3f || std::fabs(lift) > kPadMost) return false;
    const float a = t.turn * 3.14159265f / 180; p.x = t.at[0]; p.y = t.at[1]; p.co = std::cos(a); p.si = std::sin(a); for (int k = 0; k < 2; ++k) { p.lo[k] = m.lo[k] - kPadEdge; p.hi[k] = m.hi[k] + kPadEdge; } p.z = under + lift - kPadLow;
    float most = 0; for (int i = 0; i <= 4; ++i) for (int j = 0; j <= 4; ++j) { if (i % 4 && j % 4) continue; const float u = p.lo[0] + (p.hi[0] - p.lo[0]) * static_cast<float>(i) / 4, v = p.lo[1] + (p.hi[1] - p.lo[1]) * static_cast<float>(j) / 4; most = std::max(most, std::fabs(own_height(p.x + u * p.co - v * p.si, p.y + u * p.si + v * p.co) - p.z)); }
    p.bank = std::clamp(most * 2, 3.f, 24.f); p.fast[0] = p.fast[1] = 1; return true; // the slope around it: about 1 to 2, as wide as it has to be
}
bool way_road(const Thing& t, const Item& m, bool ahead, float x, float y, float own, float* z) // does a road come up to this end of an old bridge? z: how high the bridge lies then. One that only runs by counts when it lies about as high as the land there (own)
{
    const float a = t.turn * 3.14159265f / 180, co = std::cos(a), si = std::sin(a), u = ahead ? m.hi[0] + .5f : m.lo[0] - .5f; const Near r = near_road(x + u * co, y + u * si, 3, 0, false); const Way* const w = way(r.way); if (!w || kind_at(*w, r.share) != 0) return false; const float len = long_(*w), s = r.share * len; *z = r.at[2] + (w->look.foot ? kFootOver : 0.f) - kWayUp; return s < 3.5f || len - s < 3.5f || std::fabs(*z - own) < 1.5f;
}
float bridge_land(const Thing& t, const Item& m, float x, float y) // the height an old bridge stands on: that of a road that comes up to one of its ends (of two the higher one: the other comes up to it), without a road that of the land there, halfway between them when one is higher. An end over water does not count
{
    const float a = t.turn * 3.14159265f / 180, co = std::cos(a), si = std::sin(a); float sum = 0, road = -1e9f; int n = 0;
    for (const bool ahead : {false, true}) {
        const float u = ahead ? m.hi[0] + .5f : m.lo[0] - .5f, px = x + u * co, py = y + u * si; float own = 0, z; for (const float v : {m.lo[1], 0.f, m.hi[1]}) own += own_height(px - v * si, py + v * co) / 3;
        if (way_road(t, m, ahead, x, y, own, &z)) road = std::max(road, z); if (own >= .3f) { sum += own; ++n; } }
    return road >= .3f ? road : n ? sum / static_cast<float>(n) : .8f;
}
void bridge_pads(const Thing& t, std::vector<Pad>& l) // the land comes up, or goes down, to both ends of its way. Towards what it leads over the slope is over at once, away from it it is a gentle one: one drives there
{
    const Item& m = *item_of(t.model); if (t.loose || std::fabs(t.up) > kPadMost) return; const float a = t.turn * 3.14159265f / 180, z = bridge_land(t, m, t.at[0], t.at[1]) + t.up;
    for (const bool ahead : {false, true}) {
        Pad p{}; p.x = t.at[0]; p.y = t.at[1]; p.co = std::cos(a); p.si = std::sin(a); p.z = z - .01f; const float end = (ahead ? m.hi[0] : -m.lo[0]) - kWayEnds, in_ = end - 1.5f, out = end + 2.5f; p.lo[0] = ahead ? in_ : -out; p.hi[0] = ahead ? out : -in_; p.lo[1] = m.lo[1] - .4f; p.hi[1] = m.hi[1] + .4f;
        float most = 0; bool dry = false; for (const float o : {end + .6f, out}) for (const float v : {p.lo[1], 0.f, p.hi[1]}) { const float u = ahead ? o : -o, h = own_height(p.x + u * p.co - v * p.si, p.y + u * p.si + v * p.co); dry |= h >= .3f; most = std::max(most, std::fabs(h - p.z)); }
        if (float road_; way_road(t, m, ahead, t.at[0], t.at[1], z, &road_)) { p.z = z + kWayUp - .12f; dry = true; } /* as deep as the bed of the road that comes up to it */ if (!dry) continue; p.bank = std::clamp(most * 2.5f, 3.f, 24.f); p.fast[ahead ? 0 : 1] = p.bank / 1.2f; p.fast[ahead ? 1 : 0] = .35f; l.push_back(p); }
}
float land_for(const Thing& t, float x, float y) { if (old_bridge(t.model)) if (const Item* const m = item_of(t.model)) return bridge_land(t, *m, x, y); return is_house(t.model) ? own_height(x, y) : height(x, y); } // a house stands on the user's own land: the ground under it follows the house, not the other way round
uint64_t g_fit_mark = 0; double g_fit_at = -1e9; bool g_no_pads = false; // for a moment the land at the old bridges lies as the user shaped it: while their roads are laid (way_ends.inl)
uint64_t fit_mark() // what the layer depends on
{
    uint64_t h = 1469598103934665603ull; const auto in = [&](const void* p, size_t n) { const uint8_t* b = static_cast<const uint8_t*>(p); for (size_t i = 0; i < n; ++i) h = (h ^ b[i]) * 0x100000001B3ull; }; bool any = false;
    for (const Thing& t : g_things) if (!t.free && (is_house(t.model) || old_bridge(t.model))) { any = true; in(&t.model, 8); in(t.at, 8); in(&t.turn, 4); in(&t.up, 4); in(&t.loose, 1); } if (any) { in(&g_edits, 4); in(&g_touched, 4); const size_t n[3] = {g_undo.size(), g_redo.size(), g_roads.ways.size()}; in(n, sizeof n); } else h = 1; return h;
}
bool fit_now() // works the layer out afresh; only the fields that come out differently go to the game's ground
{
    g_fit_mark = fit_mark(); g_fit_at = now(); std::vector<Pad> pads; Pad q; for (const Thing& t : g_things) if (old_bridge(t.model)) { if (!g_no_pads && !t.free && item_of(t.model)) bridge_pads(t, pads); } else if (pad_of(t, q)) pads.push_back(q); if (pads.empty() && g_fit.empty()) return false;
    struct Sum { std::array<float, 64 * 64> move{}, weight{}, most{}; }; std::unordered_map<int64_t, std::unique_ptr<Sum>> all;
    for (const Pad& p : pads) {
        const float r = std::hypot(std::max(-p.lo[0], p.hi[0]), std::max(-p.lo[1], p.hi[1])) + p.bank / std::min({p.fast[0], p.fast[1], 1.f}) + 1; const int x0 = static_cast<int>(std::floor(p.x - r)), x1 = static_cast<int>(std::ceil(p.x + r)), y0 = static_cast<int>(std::floor(p.y - r)), y1 = static_cast<int>(std::ceil(p.y + r));
        const std::vector<Beside> roads = other_beds(0, 0, static_cast<float>(x0), static_cast<float>(y0), static_cast<float>(x1), static_cast<float>(y1)); Sum* s = nullptr; int64_t of = 0;
        for (int j = y0; j <= y1; ++j) for (int i = x0; i <= x1; ++i) {
            const float x = static_cast<float>(i) - p.x, y = static_cast<float>(j) - p.y, u = x * p.co + y * p.si, v = y * p.co - x * p.si, dx = std::max({(p.lo[0] - u) * p.fast[0], (u - p.hi[0]) * p.fast[1], 0.f}), dy = std::max({p.lo[1] - v, v - p.hi[1], 0.f}), d = std::hypot(dx, dy); if (d >= p.bank) continue; float w = 1 - ease(d / p.bank);
            for (const Beside& r_ : roads) { if (r_.cut) continue; const Bed &a = r_.a, &b = r_.b; const float ex = b.x - a.x, ey = b.y - a.y, t = std::clamp(((static_cast<float>(i) - a.x) * ex + (static_cast<float>(j) - a.y) * ey) / std::max(1e-3f, ex * ex + ey * ey), 0.f, 1.f), away = std::hypot(static_cast<float>(i) - a.x - ex * t, static_cast<float>(j) - a.y - ey * t) - r_.core; w *= ease(away / 3); if (w <= 0) break; } // a road's bed stays the road's
            if (w <= 0) continue; const int64_t k = key(down(i), down(j)); if (!s || k != of) { auto& e = all[k]; if (!e) e = std::make_unique<Sum>(); s = e.get(); of = k; }
            const size_t c = static_cast<size_t>((j & 63) * 64 + (i & 63)); const float g = w / (1.001f - w); s->move[c] += g * (p.z - own_at(i, j)); s->weight[c] += g; s->most[c] = std::max(s->most[c], w); // where two houses reach, the nearer one counts far more
        }
    }
    Fields next; for (const auto& [k, s] : all) { Field f; bool some = false; const int fx = static_cast<int>(k >> 32) * 64, fy = static_cast<int>(static_cast<uint32_t>(k)) * 64; for (size_t c = 0; c < f.size(); ++c) { f[c] = s->weight[c] > 0 ? s->move[c] / s->weight[c] * s->most[c] * allow_at(fx + static_cast<int>(c & 63), fy + static_cast<int>(c >> 6)) : 0; if (std::fabs(f[c]) < .002f) f[c] = 0; some |= f[c] != 0; } if (some) next.emplace(k, f); }
    std::vector<int64_t> moved; for (const auto& [k, f] : next) { const auto o = g_fit.find(k); if (o == g_fit.end() || std::memcmp(o->second.data(), f.data(), sizeof f) != 0) moved.push_back(k); } for (const auto& [k, f] : g_fit) if (!next.count(k)) moved.push_back(k); if (moved.empty()) return false;
    g_fit = std::move(next); for (const int64_t k : moved) tiles_round(static_cast<float>(static_cast<int>(k >> 32) * 64 + 32), static_cast<float>(static_cast<int>(static_cast<uint32_t>(k)) * 64 + 32), 34, wait_for); return true;
}
void fit_tick() // while a house is pulled the ground follows a few times a second, else at once
{
    if (E.painting && !L.on) return; if (now() - g_fit_at < (E.painting ? 150 : 40)) return; if (fit_mark() != g_fit_mark) fit_now();
}
Field seen_field(int64_t k) { Field f; const auto a = g_change.find(k); if (a != g_change.end()) f = a->second; else f.fill(0); if (const auto b = g_fit.find(k); b != g_fit.end()) for (size_t i = 0; i < f.size(); ++i) f[i] += b->second[i]; return f; }
