// pick.inl: what the mouse points at in the picture (not on the ground behind it), what is picked with the hand, the square, and wiping things away

struct { bool on = false; float up = 0; double at = 0; Roads base; } Lift; // roads that are being raised: every step starts again from how they lay before
void clear_picks() { Z.ways.clear(); Z.things.clear(); }
bool hidden(const float* a);
int thing_seen(float sx, float sy);
float per_metre(const float* a) { const float d = std::hypot(a[0] - E.x, a[1] - E.y, a[2] - E.z); return g_view_h / 2 / std::tan(kLens / 2) / std::max(1.f, d); } // so many dots of the picture is one metre there

Near near_seen(float sx, float sy, float reach, bool ends = true) // the road one sees under the mouse: a bridge high up as well as a street
{
    Near b; const float s = std::max(.6f, g_view_h / 1080); float x, y;
    if (ends) for (const Node& n : g_roads.nodes) {
        if (std::hypot(n.at[0] - E.x, n.at[1] - E.y) > 1500) continue; float d = 9e9f;
        if (n.ring) for (int i = 0; i < 72; ++i) { const float a = static_cast<float>(i) * kPi / 36; if (on_screen(n.at[0] + std::cos(a) * n.radius, n.at[1] + std::sin(a) * n.radius, n.at[2], &x, &y)) d = std::min(d, std::hypot(x - sx, y - sy) - per_metre(n.at) * static_cast<float>(n.lanes) * 2); }
        else if (on_screen(n.at[0], n.at[1], n.at[2], &x, &y)) d = std::hypot(x - sx, y - sy);
        if (d < reach + 4 * s && d < b.d && !hidden(n.at)) { b = {}; b.node = n.id; b.d = d; std::memcpy(b.at, n.at, 12); }
    }
    if (b.node) return b;
    for (const Way& w : g_roads.ways) {
        float far_ = 9e9f; for (const Bend& q : w.p) far_ = std::min(far_, std::hypot(q.at[0] - E.x, q.at[1] - E.y)); if (far_ > 2500) continue;
        const std::vector<Dot> d = dots(w.p, 4); float px = 0, py = 0; bool had = false;
        for (size_t i = 0; i < d.size(); ++i) {
            const bool ok = on_screen(d[i].at[0], d[i].at[1], d[i].at[2], &x, &y);
            if (ok && had) { const float dx = x - px, dy = y - py, u = std::clamp(((sx - px) * dx + (sy - py) * dy) / std::max(1e-3f, dx * dx + dy * dy), 0.f, 1.f), l = std::max(0.f, std::hypot(px + dx * u - sx, py + dy * u - sy) - w.look.width() / 2 * per_metre(d[i].at)), rank = l + std::hypot(d[i].at[0] - E.x, d[i].at[1] - E.y, d[i].at[2] - E.z) * .001f;
                if (l < reach && rank < b.d) { Near n; n.way = w.id; n.d = rank; float along = 0; place(d, i - 1, u, n.at, &along, &n.seg, &n.t); n.share = along / std::max(.1f, d.back().s); if (kind_at(w, n.share) == 2 || !hidden(n.at)) b = n; } }
            had = ok; px = x; py = y;
        }
    }
    if (b.way) { const Way& w = *way(b.way); for (size_t i = 1; i + 1 < w.p.size(); ++i) if (on_screen(w.p[i].at[0], w.p[i].at[1], w.p[i].at[2], &x, &y) && std::hypot(x - sx, y - sy) < reach + 6 * s) b.point = static_cast<int>(i); }
    return b;
}
void frame_take(float x0, float y0, float x1, float y1, bool roads, bool things) // what lies in the square, as far as one sees it
{
    if (x0 > x1) std::swap(x0, x1); if (y0 > y1) std::swap(y0, y1); Z.ways_.clear(); Z.things_.clear(); float x, y; const auto inside = [&](const float* a) { return on_screen(a[0], a[1], a[2] + .1f, &x, &y) && x >= x0 && x <= x1 && y >= y0 && y <= y1 && !hidden(a); };
    if (roads) for (const Way& w : g_roads.ways) { float far_ = 9e9f; for (const Bend& q : w.p) far_ = std::min(far_, std::hypot(q.at[0] - E.x, q.at[1] - E.y)); if (far_ > 2500) continue; const std::vector<Dot> d = dots(w.p, 8); bool in = false; for (size_t i = 0; i + 1 < d.size() && !in; ++i) for (int k = 0; k < 8 && !in; ++k) { const float u = static_cast<float>(k) / 8, q[3] = {d[i].at[0] + (d[i + 1].at[0] - d[i].at[0]) * u, d[i].at[1] + (d[i + 1].at[1] - d[i].at[1]) * u, d[i].at[2] + (d[i + 1].at[2] - d[i].at[2]) * u}; in = inside(q); } if (in) Z.ways_.push_back(w.id); }
    if (things) for (size_t i = 0; i < g_things.size(); ++i) if (std::hypot(g_things[i].at[0] - E.x, g_things[i].at[1] - E.y) < 1200 && inside(g_things[i].at)) Z.things_.push_back(static_cast<int>(i));
}
void wipe_here() // Alt held: whatever the pointer touches
{
    const float s = std::max(.6f, g_view_h / 1080); const Near n = near_seen(E.mx, E.my, 6 * s, false); if (n.way && !in_(Z.ways_, n.way)) Z.ways_.push_back(n.way); const int t = thing_seen(E.mx, E.my); if (t >= 0 && !in_(Z.things_, t)) Z.things_.push_back(t);
}
void remove_them(std::vector<int> ways, std::vector<int> things) // all of it is one step back
{
    std::erase_if(ways, [](int id) { return !way(id); }); std::erase_if(things, [](int i) { return i < 0 || i >= static_cast<int>(g_things.size()); }); if (ways.empty() && things.empty()) return;
    if (!ways.empty()) { touch_roads(); std::vector<int> rings; for (const Node& n : g_roads.nodes) if (n.ring && arms(n.id)) rings.push_back(n.id); std::erase_if(g_roads.ways, [&](const Way& w) { return in_(ways, w.id); }); for (Node& n : g_roads.nodes) if (in_(rings, n.id) && !arms(n.id)) n.ring = false; tidy(); }
    if (!things.empty()) { touch_things(); std::sort(things.rbegin(), things.rend()); for (const int i : things) g_things.erase(g_things.begin() + i); }
    end_stroke(); clear_picks(); L.over = L.held = -1; std::string t = "Removed"; if (!ways.empty()) t += " " + std::to_string(ways.size()) + (ways.size() > 1 ? " roads" : " road"); if (!things.empty()) t += (ways.empty() ? " " : " and ") + std::to_string(things.size()) + (things.size() > 1 ? " things" : " thing"); say(t);
}
// ---- raising and lowering the picked roads: the land under them starts again from how it was at each step, so nothing piles up ----
void lift_done() { if (!Lift.on) return; Lift.on = false; if (Lift.up == 0) { g_stroke_roads.reset(); g_stroke.clear(); return; } Lift.up = 0; end_stroke(); }
void land_back() // what this stroke did to the land so far is taken away
{
    for (auto& [k, f] : g_stroke) { g_change[k] = f; tiles_round(static_cast<float>(static_cast<int>(k >> 32) * 64 + 32), static_cast<float>(static_cast<int>(static_cast<uint32_t>(k)) * 64 + 32), 34, wait_for); } g_stroke.clear();
}
void settle_heights(const std::vector<int>& ids, float up)
{
    std::vector<int> moved; for (const int id : ids) if (const Way* const w = way(id)) for (const int n : {w->from, w->to}) if (const Node* const q = node(n); q && q->old < 0 && !in_(moved, n)) moved.push_back(n); for (const int n : moved) node(n)->at[2] += up;
    std::vector<int> touched; for (Way& w : g_roads.ways) { const bool mine = in_(ids, w.id); if (!mine && !in_(moved, w.from) && !in_(moved, w.to)) continue; touched.push_back(w.id); if (mine) for (size_t i = 1; i + 1 < w.p.size(); ++i) w.p[i].at[2] += up; w.p.front().at[2] = node(w.from)->at[2]; w.p.back().at[2] = node(w.to)->at[2]; find_parts(w); }
    if (R.fit) { for (const int n : moved) if (node(n)->ring) fit_ring(*node(n)); fit_ways({touched.begin(), touched.end()}); }
}
void lift_roads(float d)
{
    std::erase_if(Z.ways, [](int id) { return !way(id); }); if (Z.ways.empty()) return; if (!Lift.on) { end_stroke(); touch_roads(); Lift.base = g_roads; Lift.up = 0; Lift.on = true; } else { land_back(); g_roads = Lift.base; }
    Lift.up = std::clamp(Lift.up + d, -60.f, 120.f); Lift.at = now(); if (Lift.up != 0) settle_heights(Z.ways, Lift.up); say(std::string(Lift.up > 0 ? "+" : "") + length(Lift.up), kAccent, 2);
}
void sit(int how) // the picked roads: on the ground, or as a bridge
{
    lift_done(); std::erase_if(Z.ways, [](int id) { return !way(id); }); if (Z.ways.empty()) return; end_stroke(); touch_roads(); for (const int id : Z.ways) way(id)->look.sits = how; settle_heights(Z.ways, 0); end_stroke();
}
void done_moving() { lift_done(); if (Z.burst > 0) { Z.burst = 0; end_stroke(); } } // a row of small moves is one step back
bool picking() { return (R.on && (R.tool == Hand || R.tool == Erase)) || (L.on && (L.tool == Shift || L.tool == Away)); }
void things_click(); void things_drag(); void things_let_go();
void pick_press() // while the left button is down with the hand or with Remove
{
    const float s = std::max(.6f, g_view_h / 1080); const bool away = R.on ? R.tool == Erase : L.tool == Away;
    if (!E.painting) {
        E.painting = true; done_moving(); Z.pressed = true; Z.x = E.mx; Z.y = E.my; Z.frame = Z.moved = false; Z.ways_.clear(); Z.things_.clear(); Z.wipe = away && E.held[VK_MENU]; L.held = -1;
        if (L.on && !away) if (const int t = thing_seen(E.mx, E.my); t >= 0) { if (E.held[VK_SHIFT] && in_(Z.things, t)) std::erase(Z.things, t); else { if (!E.held[VK_SHIFT] && !in_(Z.things, t)) Z.things.clear(); if (!in_(Z.things, t)) Z.things.push_back(t); L.held = t; std::memcpy(Z.from, E.at, 12); Z.was = g_things; } Z.moved = L.held < 0; }
    }
    if (Z.wipe) wipe_here(); else if (L.held >= 0) things_drag(); else if (!(L.on && Z.moved)) { if (!Z.frame && std::hypot(E.mx - Z.x, E.my - Z.y) > 6 * s) Z.frame = true; if (Z.frame) frame_take(Z.x, Z.y, E.mx, E.my, R.on, L.on); }
}
void pick_release()
{
    const bool away = R.on ? R.tool == Erase : L.tool == Away, more = E.held[VK_SHIFT]; const auto ways = Z.ways_, things = Z.things_; Z.ways_.clear(); Z.things_.clear(); const bool frame = Z.frame, wipe = Z.wipe, was = Z.pressed; Z.frame = Z.wipe = Z.pressed = false; if (!was) return;
    if (L.held >= 0) { things_let_go(); return; } if (wipe || (frame && away)) { remove_them(ways, things); return; }
    if (frame) { if (!more) clear_picks(); for (const int w : ways) if (!in_(Z.ways, w)) Z.ways.push_back(w); for (const int t : things) if (!in_(Z.things, t)) Z.things.push_back(t); return; }
    if (away) { if (R.on) road_click(); else { things_click(); end_stroke(); } return; } if (L.on) { if (!more && !Z.moved) clear_picks(); return; }
    const Near n = snap_road(); if (!more) clear_picks(); if (n.way) { if (in_(Z.ways, n.way)) std::erase(Z.ways, n.way); else Z.ways.push_back(n.way); }
}
void pick_lost() { Z.ways_.clear(); Z.things_.clear(); Z.frame = Z.wipe = Z.pressed = false; if (L.held >= 0) things_let_go(); done_moving(); }
void draw_picks(float s) // the square
{
    if (!Z.frame) return; const bool away = R.on ? R.tool == Erase : L.tool == Away; const Colour c = away ? kWrong : kMark; const float x = std::min(Z.x, E.mx), y = std::min(Z.y, E.my), w = std::fabs(E.mx - Z.x), h = std::fabs(E.my - Z.y); box(x, y, w, h, {c.r, c.g, c.b, .12f}, 2 * s); frame(x, y, w, h, c, 2 * s, 2 * s);
}
