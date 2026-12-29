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
void roads_away(const std::vector<int>& ids) // these roads go. Those that met them lie at their own height again up to where they end, so the land follows
{
    std::vector<int> ends, near_; for (const Way& w : g_roads.ways) if (in_(ids, w.id)) ends.push_back(w.from), ends.push_back(w.to); std::erase_if(g_roads.ways, [&](const Way& w) { return in_(ids, w.id); }); for (const Way& w : g_roads.ways) if (in_(ends, w.from) || in_(ends, w.to)) near_.push_back(w.id); tidy(); if (R.fit) fit_ways(near_, true);
}
void remove_them(std::vector<int> ways, std::vector<int> things) // all of it is one step back
{
    std::erase_if(ways, [](int id) { return !way(id); }); std::erase_if(things, [](int i) { return i < 0 || i >= static_cast<int>(g_things.size()); }); if (ways.empty() && things.empty()) return;
    if (!ways.empty()) { touch_roads(); std::vector<int> rings; for (const Node& n : g_roads.nodes) if (n.ring && arms(n.id)) rings.push_back(n.id); roads_away(ways); for (Node& n : g_roads.nodes) if (in_(rings, n.id) && !arms(n.id)) n.ring = false; tidy(); }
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
    std::vector<int> moved; for (const int id : ids) if (const Way* const w = way(id)) for (const int n : {w->from, w->to}) if (const Node* const q = node(n); q && q->old < 0 && !in_(moved, n)) moved.push_back(n); const auto low = [](float* a) { a[2] = std::max(a[2], floor_at(a)); }; for (const int n : moved) { node(n)->at[2] += up; if (up < 0 && !node(n)->ring) low(node(n)->at); } // a bridge comes down as far as the land
    std::vector<int> touched; for (Way& w : g_roads.ways) { const bool mine = in_(ids, w.id); if (!mine && !in_(moved, w.from) && !in_(moved, w.to)) continue; touched.push_back(w.id); if (mine) for (size_t i = 1; i + 1 < w.p.size(); ++i) { w.p[i].at[2] += up; if (up < 0) low(w.p[i].at); } w.p.front().at[2] = node(w.from)->at[2]; w.p.back().at[2] = node(w.to)->at[2]; find_parts(w); }
    if (R.fit) { for (const int n : moved) if (node(n)->ring) fit_ring(*node(n)); fit_ways({touched.begin(), touched.end()}); }
}
bool can_sink(const Way& w) { return w.look.sits != AsBridge && w.p.size() > 2; }
void sink_roads(const std::vector<int>& ids, float by) // roads on the ground go down between their ends, at most to the straight line from end to end: a hill in their way is dug through, or gets a tunnel
{
    std::vector<int> done_; for (const int id : ids) { Way& w = *way(id); float len = 0, s = 0; for (size_t i = 1; i < w.p.size(); ++i) len += flat(w.p[i - 1].at, w.p[i].at); const float a = w.p.front().at[2], b = w.p.back().at[2]; for (size_t i = 1; i + 1 < w.p.size(); ++i) { s += flat(w.p[i - 1].at, w.p[i].at); float& z = w.p[i].at[2]; z = std::min(z, std::max({z + by, a + (b - a) * s / std::max(1.f, len), .5f})); } settle(w); done_.push_back(id); } if (R.fit) fit_ways(done_);
}
void lift_roads(float d) // bridges go up and down; what lies on the ground can only go down into it, and only its ends follow a bridge up
{
    std::erase_if(Z.ways, [](int id) { return !way(id); }); if (Z.ways.empty()) return; std::vector<int> up, down_, dig; for (const int id : Z.ways) if (rises(0, id)) up.push_back(id); else if (can_sink(*way(id))) down_.push_back(id); else if (covered(*way(id))) dig.push_back(id);
    if (d < 0 && up.empty() && down_.empty() && !dig.empty()) { end_stroke(); touch_roads(); for (const int id : dig) find_parts(*way(id)); if (R.fit) fit_ways(dig); const bool tube_ = std::any_of(dig.begin(), dig.end(), [](int id) { return has_tunnel(*way(id)); }); end_stroke(); say(tube_ ? "Tunnel" : "The land over it is open now", kAccent); return; } // it runs straight from end to end and can't go lower, but a hill was built over it
    if (up.empty() && (down_.empty() || (d > 0 && !Lift.on))) { stays_down(); return; } if (!Lift.on) { end_stroke(); touch_roads(); Lift.base = g_roads; Lift.up = 0; Lift.on = true; } else { land_back(); g_roads = Lift.base; }
    Lift.up = std::clamp(Lift.up + d, -60.f, up.empty() ? 0.f : 120.f); Lift.at = now(); if (Lift.up != 0 && !up.empty()) settle_heights(up, Lift.up); if (Lift.up < 0 && !down_.empty()) sink_roads(down_, Lift.up); const bool tube_ = std::any_of(down_.begin(), down_.end(), [](int id) { const Way& w = *way(id); return std::any_of(w.parts.begin(), w.parts.end(), [](const Stretch& q) { return q.kind == 2; }); }); say(std::string(Lift.up > 0 ? "+" : "") + length(Lift.up) + (tube_ ? "   Tunnel" : ""), kAccent, 2);
}
const Look& tube_now() { const Way* const w = R.tool == Hand && !Z.ways.empty() ? way(Z.ways.front()) : nullptr; return w ? w->look : R.look; } // whose tunnels the panel shows
bool opens_hill(const Way& w, const std::vector<Stretch>& was) // with its new look, does the hill over a tunnel have to go? One of its tunnels is no more, or a place that lay inside lies in a cut now, deeper than one before a mouth
{
    const auto many = [](const std::vector<Stretch>& p) { return std::count_if(p.begin(), p.end(), [](const Stretch& s) { return s.kind == 2; }); }; if (many(w.parts) < many(was)) return true; const std::vector<Dot> d = dots(w.p, 4); const float len = std::max(.1f, d.empty() ? 0.f : d.back().s);
    return std::any_of(d.begin(), d.end(), [&](const Dot& e) { const float at_ = e.s / len; const auto f = std::find_if(was.begin(), was.end(), [&](const Stretch& s) { return at_ <= s.until; }); return f != was.end() && f->kind == 2 && kind_at(w, at_) != 2 && height(e.at[0], e.at[1]) - e.at[2] > w.look.tall + kCover + 3; });
}
void tube_look(int id) // what a tunnel looks like: of the next road, or of the picked ones
{
    Look k = tube_now(); if (id == IdTubeWalk) k.walk = !k.walk; else k.round = id != IdTube; R.look.walk = k.walk; R.look.round = k.round; settings_changed(); if (R.tool != Hand) return;
    lift_done(); std::erase_if(Z.ways, [](int i) { return !way(i); }); if (Z.ways.empty()) return; end_stroke(); touch_roads(); bool narrow = false, any = false; for (const int i : Z.ways) { Way& w = *way(i); const Look was = w.look; const std::vector<Stretch> parts = w.parts; w.look.walk = k.walk; w.look.round = k.round; find_parts(w); if (opens_hill(w, parts)) { w.look = was; w.parts = parts; narrow = true; } else any = true; } if (any) fit_ways(Z.ways), end_stroke(); else g_stroke_roads.reset();
    if (narrow) { R.look.walk = false; say("The hill is too narrow for sidewalks", kRed, 5); } // the tunnel stays as it was: it would have become an open cut, right through the hill
}
bool g_talling = false; const Way* way_before(int id) { if (g_stroke_roads) for (const Way& w : g_stroke_roads->ways) if (w.id == id) return &w; return nullptr; } // this road as it was when the drag began
void tall_done() // one drag of the slider is one step back; none when it ended where it began
{
    if (!g_talling) return; g_talling = false; if (g_stroke_roads && std::all_of(g_stroke_roads->ways.begin(), g_stroke_roads->ways.end(), [](const Way& o) { const Way* const w = way(o.id); return w && w->look.tall == o.look.tall; })) { land_back(); g_roads = *g_stroke_roads; g_stroke_roads.reset(); return; } end_stroke();
}
void tall_to(float v) // how high the tunnels are: of the next road, or of the picked ones
{
    v = std::clamp(std::round(v * 2) / 2, kTube, kTallest); if (v == tube_now().tall) return; R.look.tall = v; settings_changed(); if (R.tool != Hand) return;
    std::erase_if(Z.ways, [](int i) { return !way(i); }); if (Z.ways.empty()) return; if (!g_talling) { lift_done(); end_stroke(); touch_roads(); g_talling = true; } else land_back(); /* each move starts again from the land as it was */ bool low = false; for (const int i : Z.ways) { Way& w = *way(i); const Way* const o = way_before(i); const float was = o ? o->look.tall : w.look.tall; const std::vector<Stretch> parts = o ? o->parts : w.parts; for (w.look.tall = v;; w.look.tall -= .5f) { if (w.look.tall <= was && v > was) { w.look.tall = was; w.parts = parts; break; } find_parts(w); if (v <= was || !opens_hill(w, parts)) break; low = true; } } fit_ways(Z.ways); if (low) { R.look.tall = tube_now().tall; say("The hill is too low for a higher tunnel", kRed, 5); } // as high as the hill allows: any higher and the road would run through an open cut
}
void sit(int how) // the picked roads: on the ground, or as a bridge
{
    lift_done(); std::erase_if(Z.ways, [](int id) { return !way(id); }); if (Z.ways.empty()) return; end_stroke(); touch_roads(); std::vector<int> down; for (const int id : Z.ways) { Way& w = *way(id); if (how == OnGround && w.look.sits == AsBridge) down.push_back(id); w.look.sits = how; }
    const auto land = [](float* a) { a[2] = rest_at(a); }; for (const int id : down) { Way& w = *way(id); for (const int n : {w.from, w.to}) if (Node* const q = node(n); q && q->old < 0 && !q->ring && !rises(n, 0)) land(q->at); for (size_t i = 1; i + 1 < w.p.size(); ++i) land(w.p[i].at); } // a bridge that shall lie on the ground comes down to it: the land isn't piled up to where it was
    for (Way& w : g_roads.ways) { bool near_ = in_(down, w.id); for (const int id : down) { const Way& q = *way(id); for (const int a : {w.from, w.to}) near_ |= a == q.from || a == q.to; } if (near_) settle(w, in_(down, w.id)); } settle_heights(Z.ways, 0); end_stroke();
}
void point_done();
void done_moving() { tall_done(); lift_done(); point_done(); if (Z.burst > 0) { Z.burst = 0; end_stroke(); } } // a row of small moves is one step back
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
