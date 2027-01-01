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
        if (d < reach + 4 * s && d < b.d && of_it(n) && !hidden(n.at)) { b = {}; b.node = n.id; b.d = d; std::memcpy(b.at, n.at, 12); }
    }
    if (b.node) return b;
    for (const Way& w : g_roads.ways) {
        if (!of_it(w)) continue; float far_ = 9e9f; for (const Bend& q : w.p) far_ = std::min(far_, std::hypot(q.at[0] - E.x, q.at[1] - E.y)); if (far_ > 2500) continue;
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
void turn_round(Way& w); bool same_road(const Way& a, const Way& b); // upgrade.inl, points.inl
int one_again(int n, const Lay_of& lay) // the road that crossed another one here is gone: the two parts of that one are one road again, with the points and the heights it had before it was cut. Not where somebody drew on from the end of a road: there this point carries the line, and it stays. Which road is it now? 0: none
{
    const Node* const q = node(n); if (!q || q->ring || q->turn > 0 || q->old >= 0 || held_end(*q)) return 0; /* a stone bridge holds this end */ std::vector<int> l; for (const Way& w : g_roads.ways) for (const int e : {w.from, w.to}) if (e == n) l.push_back(w.id); if (l.size() != 2 || l[0] == l[1]) return 0;
    Way a = *way(l[0]), b = *way(l[1]); if (rise::any_dam(a.p) || rise::any_dam(b.p)) return 0; if ((a.to == n) != (b.from == n)) turn_round(b); if (!same_road(a, b) || a.look.foot != b.look.foot || a.look.lamps != b.look.lamps || a.told != b.told) return 0; if (a.to != n) std::swap(a, b); if (a.from == b.to) return 0;
    const std::vector<Way> was = g_roads.ways; const size_t i = a.p.size() - 1; const float at[3] = {q->at[0], q->at[1], q->at[2]};
    const int cut = a.p.back().cut; const bool ours = cut != 0 && b.p.front().cut == cut; // these two were one road, and a third one cut them. If they weren't, they were drawn one after the other and stay two, unless the point between them does nothing at all
    for (const bool out : {true, false}) { // without this point: the crossing made it. Or with it, as one of the road's own: it was there before, or somebody has moved it since
        if (out ? cut < 0 && ours : !ours) continue; Way z = a; for (int k = 0; k < 3; ++k) z.p.back().out[k] = b.p.front().out[k]; z.p.back().cut = 0; z.p.insert(z.p.end(), b.p.begin() + 1, b.p.end()); if (out) rise::take_out(z.p, i); z.to = b.to; z.replaces.insert(z.replaces.end(), b.replaces.begin(), b.replaces.end()); *way(a.id) = std::move(z); std::erase_if(g_roads.ways, [&](const Way& w) { return w.id == b.id; }); settle(*way(a.id));
        if (a.told) { // round a crossing all roads lie level, and the land with them. Where this one lies lower or higher now, it is measured by the land as it was before any road: else it would take what was heaped up for the crossing for a hill, and run through it as a tunnel
            Way& m = *way(a.id); std::vector<Dot> d = dots(m.p, 4); rounded(m, d); const Level lv = level_of(m); const float len = std::max(.1f, d.back().s), r = m.look.width() / 2 + m.look.side() + 3; static Blots free_; free_.clear(); for (const Dot& e : d) if (!lay.there(e.at, lies(m, lv, e, len))) put_blot(free_, {e.at[0], e.at[1], 1, 0, r, r, true}, r); if (!free_.empty()) find_parts(m, [](float x, float y) { return in_blot(free_, x, y) ? plain_land(x, y) : height(x, y); });
        }
        const std::vector<Dot> now_ = dots(way(a.id)->p, .5f); float best = 9e9f, high = 0; for (const Dot& f : now_) if (const float v = flat(f.at, at); v < best) best = v, high = f.at[2]; bool same = ours || std::fabs(high - at[2]) < .25f; const float far_ = out ? .8f : .4f; for (const Way* const w : {&a, &b}) if (same) for (const Dot& e : dots(w->p, 4)) if (std::none_of(now_.begin(), now_.end(), [&](const Dot& f) { return flat(e.at, f.at) < far_; })) { same = false; break; }
        if (same) return a.id; g_roads.ways = was;
    }
    return 0;
}
void roads_away(const std::vector<int>& ids) // these roads go. Those that met them lie at their own height again up to where they end, so the land follows
{
    std::vector<int> ends, near_, one; for (const Way& w : g_roads.ways) if (in_(ids, w.id)) ends.push_back(w.from), ends.push_back(w.to); const auto two = [&](int n) { int k = 0; for (const Way& w : g_roads.ways) if (!in_(ids, w.id)) k += (w.from == n) + (w.to == n); return k == 2; }; const std::unique_ptr<Lay_of> lay(std::any_of(ends.begin(), ends.end(), two) ? new Lay_of : nullptr); std::erase_if(g_roads.ways, [&](const Way& w) { return in_(ids, w.id); }); if (lay) for (const int n : ends) if (const int id = one_again(n, *lay)) one.push_back(id); for (const Way& w : g_roads.ways) if (in_(ends, w.from) || in_(ends, w.to) || in_(one, w.id)) near_.push_back(w.id); tidy(); if (R.fit && g_stroke_roads && rise::reach_of(*g_stroke_roads) > 0) { Roads was = *g_stroke_roads; rise::carry(was, {}); } /* what was raised for them, and sunk, goes with them */ if (R.fit) fit_ways(near_, true);
}
void remove_them(std::vector<int> ways, std::vector<int> things) // all of it is one step back
{
    std::erase_if(ways, [](int id) { return !way(id); }); std::erase_if(things, [](int i) { return i < 0 || i >= static_cast<int>(g_things.size()); }); if (ways.empty() && things.empty()) return;
    if (!ways.empty()) { touch_roads(); std::vector<int> rings; for (const Node& n : g_roads.nodes) if (n.ring && arms(n.id)) rings.push_back(n.id); roads_away(ways); for (Node& n : g_roads.nodes) if (in_(rings, n.id) && !arms(n.id)) n.ring = false; tidy(); }
    if (!things.empty()) { touch_things(); std::sort(things.rbegin(), things.rend()); for (const int i : things) g_things.erase(g_things.begin() + i); }
    end_stroke(); clear_picks(); L.over = L.held = -1; std::string t = "Removed"; if (!ways.empty()) t += " " + std::to_string(ways.size()) + (ways.size() > 1 ? " roads" : " road"); if (!things.empty()) t += (ways.empty() ? " " : " and ") + std::to_string(things.size()) + (things.size() > 1 ? " things" : " thing"); say(t);
}
// ---- raising and lowering the picked roads: the land under them starts again from how it was at each step, so nothing piles up ----
void lift_done() { if (!Lift.on) return; Lift.on = false; if (Lift.up == 0) { if (g_stroke_roads) g_roads = *g_stroke_roads; g_stroke_roads.reset(); g_stroke.clear(); return; } Lift.up = 0; end_stroke(); }
void land_back() // what this stroke did to the land so far is taken away
{
    for (auto& [k, f] : g_stroke) { g_change[k] = f; tiles_round(static_cast<float>(static_cast<int>(k >> 32) * 64 + 32), static_cast<float>(static_cast<int>(static_cast<uint32_t>(k)) * 64 + 32), 34, wait_for); } for (auto& [k, f] : g_stroke.dug) g_dug[k] = f; g_stroke.clear(); g_left.clear();
}
void settle_heights(const std::vector<int>& ids, float up)
{
    std::vector<int> moved; for (const int id : ids) if (const Way* const w = way(id)) for (const int n : {w->from, w->to}) if (const Node* const q = node(n); q && !held_end(*q) && !in_(moved, n)) moved.push_back(n); const auto low = [](float* a) { a[2] = std::max(a[2], floor_at(a)); }; for (const int n : moved) { node(n)->at[2] += up; if (up < 0 && !node(n)->ring) low(node(n)->at); } // a bridge comes down as far as the land
    std::vector<int> touched; for (Way& w : g_roads.ways) { const bool mine = in_(ids, w.id); if (!mine && !in_(moved, w.from) && !in_(moved, w.to)) continue; touched.push_back(w.id); if (mine) for (size_t i = 1; i + 1 < w.p.size(); ++i) { w.p[i].at[2] += up; if (up < 0) low(w.p[i].at); } w.p.front().at[2] = node(w.from)->at[2]; w.p.back().at[2] = node(w.to)->at[2]; if (!rise::any_dam(w.p)) find_parts(w); }
    if (R.fit) { for (const int n : moved) if (pad(*node(n))) fit_ring(*node(n)); fit_ways({touched.begin(), touched.end()}); }
}
void to_ground(); void act(int id); // points.inl, editor.inl
void up_together(const std::vector<int>& up, const std::vector<int>& low, float d, bool moved) // the picked bridges, and the land of the picked roads on the ground (moved: these went up or down already). Where the two meet that point has gone along with the road, so the bridges don't move it once more
{
    if (d == 0 || up.empty()) { if (moved) rise::carry_land(Lift.base, low); return; } const auto bridges_ = [&] { const auto ends = [](const std::vector<int>& l, int n) { return std::any_of(l.begin(), l.end(), [&](int id) { return way(id)->from == n || way(id)->to == n; }); }; for (Node& n : g_roads.nodes) if (!held_end(n) && ends(up, n.id) && ends(low, n.id)) n.at[2] -= d; settle_heights(up, d); };
    if (!moved) { bridges_(); return; } if (d < 0) { rise::carry_land(Lift.base, low); bridges_(); return; } // down: they come down on the land as it lies then. Up: the land under them asks how high they are, so they go first
    const bool fit_ = R.fit; R.fit = false; bridges_(); R.fit = fit_; rise::carry_land(Lift.base, low); if (fit_) { for (const Node& n : g_roads.nodes) if (pad(n) && std::any_of(up.begin(), up.end(), [&](int id) { return way(id)->from == n.id || way(id)->to == n.id; })) fit_ring(n); fit_ways(up); }
}
std::string rise_why(int why, bool tube) // why it goes no farther, in plain words
{
    const char* const t = why == rise::Short ? "This road is too short to go any higher" : why == rise::Top ? "That is as high as it goes" : why == rise::Steep ? tube ? "Any deeper would be too steep" : "This road is too short for a tunnel" : why == rise::Sea ? "Too close to the sea to go any lower" : why == rise::Hill ? "A hill lies over it. Put it on the ground to bring it on top" : why == rise::Beside ? "Another road runs too close beside it" : nullptr; return t ? "   " + std::string(t) : std::string();
}
// ---- straight through the hills ----
float over_line(const Way& w) // how far it rises over the straight line between its two ends, out in the open: so high are the hills it goes over
{
    const std::vector<Dot> d = dots(w.p, 6); const float len = std::max(.1f, d.back().s), a = d.front().at[2], b = d.back().at[2]; float m = 0; for (const Dot& e : d) if (kind_at(w, e.s / len) != 2) m = std::max(m, e.at[2] - a - (b - a) * e.s / len); return m;
}
float g_hill = 3; // metres. Over less than that a road just lies on the land, and goes down into it step by step (tests make it higher)
bool goes_over(const Way& w) { return w.look.sits != Through && !rise::any_dam(w.p) && over_line(w) > g_hill; } // a road on the ground over a hill, never raised or sunk. A thin ridge that it goes through by itself on its way, or a map from before a road knew how it lies, makes no difference
struct { std::vector<int> ids; int edits = -1; } g_through; // the roads that were led through the hills just now, and nothing was changed since: the key for higher takes just that back
void go_through(std::vector<int> ids) // these roads run as evenly as they can from end to end: through the hills as tunnels, over the valleys as bridges. Roads that go on from each other are one line together
{
    lift_done(); std::erase_if(ids, [](int id) { return !way(id); }); if (ids.empty()) return; end_stroke(); touch_roads(); { std::vector<int> low; for (const int id : ids) if (way(id)->look.sits != AsBridge && rise::any_dam(way(id)->p)) low.push_back(id); if (!low.empty()) { rise::start(low); Roads was = g_roads; if (rise::back(low)) rise::carry_land(was, low); } }
    const std::vector<Scar> scars = scars_of(beds_back(ids)); std::vector<int> down_; for (const int id : ids) { Way& w = *way(id); if (w.look.sits == AsBridge) down_.push_back(id); w.look.sits = Through; for (Bend& b : w.p) b.dam = b.ramp = 0, b.made = false; fewer(w.p); }
    for (const int id : down_) for (const int n : {way(id)->from, way(id)->to}) if (Node* const q = node(n); q && !held_end(*q) && !q->ring && !rises(n, 0)) q->at[2] = rest_at(q->at); // a bridge comes down with its ends first
    const auto inner = [&](int n) { const Node* const q = node(n); if (!q || q->ring || q->old >= 0) return false; int k = 0; for (const Way& w : g_roads.ways) for (const int e : {w.from, w.to}) if (e == n) { if (!in_(ids, w.id)) return false; ++k; } return k == 2; }; std::vector<int> had; // a point where just two of them meet comes down, too
    for (const int id : ids) for (const bool end : {false, true}) if (!in_(had, id) && !inner(end ? way(id)->to : way(id)->from)) { std::vector<std::pair<int, float>> l; /* the points on the way, and how far it is to them */ float s = 0; int at_ = id, n = end ? way(id)->to : way(id)->from; const float z0 = node(n)->at[2]; while (true) { had.push_back(at_); const Way& w = *way(at_); s += far_along(w.p).back(); n = w.from == n ? w.to : w.from; if (!inner(n)) break; l.emplace_back(n, s); int next = 0; for (const Way& o : g_roads.ways) if (o.id != at_ && (o.from == n || o.to == n)) next = o.id; if (!next || in_(had, next)) break; at_ = next; } const float z1 = node(n)->at[2]; for (const auto& [k, far_] : l) node(k)->at[2] = z0 + (z1 - z0) * far_ / std::max(1.f, s); }
    std::vector<int> all = ids; for (const Way& w : g_roads.ways) if (!in_(all, w.id)) for (const int id : ids) if (const Way& q = *way(id); w.from == q.from || w.from == q.to || w.to == q.from || w.to == q.to) { all.push_back(w.id); break; } const auto settle_ = [&] { for (const int id : all) if (way(id)) settle(*way(id), in_(ids, id)); }; settle_(); if (heal(scars)) settle_(); /* with the land closed again a tunnel may begin a little earlier */ if (R.fit) fit_ways(ids); end_stroke(); g_through.ids = ids; g_through.edits = static_cast<int>(g_edits);
}
std::string through_text(const std::vector<int>& ids) // what became of it, in plain words
{
    float far_[3]{}; for (const int id : ids) if (const Way* const w = way(id)) { const float len = long_(*w); float was = 0; for (const Stretch& q : w->parts) far_[q.kind] += (std::min(1.f, q.until) - was) * len, was = std::min(1.f, q.until); }
    return far_[2] > 1 ? "Tunnel, " + length(far_[2]) + " long. F goes deeper, R brings it back up" : far_[1] > 1 ? "Straight through, with a bridge" : "Straight through. The hill is too low for a tunnel: F goes deeper";
}
void in_a_row(std::vector<int>& ids) // and those of the picked roads that go on from them in one line: a gully between two ribs is crossed as well
{
    for (bool more = true; more;) { more = false; for (const int id : Z.ways) { const Way* const w = way(id); if (!w || in_(ids, id) || !rise::on_ground(id) || w->look.sits == Through || rise::any_dam(w->p) || (has_tunnel(*w) && !goes_over(*w))) continue; for (const int n : {w->from, w->to}) { const Node* const q = node(n); if (!q || q->ring || q->old >= 0) continue; int all = 0, mine = 0; for (const Way& o : g_roads.ways) for (const int e : {o.from, o.to}) if (e == n) ++all, mine += in_(ids, o.id); if (all == 2 && mine == 1) { ids.push_back(id); more = true; break; } } } }
}
bool through_back(std::vector<int> l) // right after they were led through the hills: all of it as it was before, the land too. A road that only came up again would follow the cuts before the tunnel's mouths. false: something else was done since
{
    std::vector<int> q = g_through.ids; std::sort(q.begin(), q.end()); std::sort(l.begin(), l.end()); if (l.empty() || g_through.edits != static_cast<int>(g_edits) || q != l) return false; const std::vector<int> all = Z.ways; act(IdUndo); g_redo.clear(); std::erase_if(Z.ways = all, [](int id) { return !way(id); }); return true;
}
void lift_roads(float d) // bridges go up and down by themselves; a road on the ground takes the land along with it, or goes down into it between its ends (rise.inl)
{
    std::erase_if(Z.ways, [](int id) { return !way(id); }); if (Z.ways.empty()) { say("Click a road first", kDim); return; } std::vector<int> up, down_, dig; bool old_ = false; for (const int id : Z.ways) if (rises(0, id)) up.push_back(id); else if (rise::on_ground(id)) down_.push_back(id); else old_ = true; if (!Lift.on) { static bool jumped = false; std::vector<int> l; for (const int id : down_) { const Way& w = *way(id); if (d < 0 ? goes_over(w) : w.look.sits == Through && !rise::sunk(w)) l.push_back(id); }
        const bool fresh = fresh_press(); if (l.empty() && jumped && !fresh) return; /* the key is still held */ jumped = false; if (!l.empty()) { if (!fresh) return; jumped = true; if (d < 0) { in_a_row(l); go_through(l); say(through_text(l), kAccent, 6); } else if (through_back(l)) say("On the ground", kAccent); else { const std::vector<int> all = Z.ways; Z.ways = l; sit(OnGround); Z.ways = all; say("On the ground", kAccent); } return; } } /* one press, and it leads through the hills it went over; from there it goes deeper step by step */ if (!Lift.on) for (const int id : down_) if (d > 0 ? rise::in_hill(*way(id)) : rise::hill_over(*way(id)) && !has_tunnel(*way(id))) dig.push_back(id);
    if (up.empty() && down_.empty()) { if (old_) say("Pick On the ground or Bridge for it first", kDim); return; } if (d > 0 && !dig.empty()) { const std::vector<int> all = Z.ways; Z.ways = dig; to_ground(); Z.ways = all; return; } // it lies in a hill, and nobody knows from where it came: it comes out on top of it at once
    if (d < 0 && !dig.empty()) { end_stroke(); touch_roads(); for (const int id : dig) find_parts(*way(id)); if (R.fit) fit_ways(dig); const bool tube_ = std::any_of(dig.begin(), dig.end(), [](int id) { return has_tunnel(*way(id)); }); if (tube_ || std::none_of(dig.begin(), dig.end(), [](int id) { return rise::hill_over(*way(id)); })) { end_stroke(); say(tube_ ? "Tunnel" : "The land over it is open now", kAccent); return; } land_back(); g_roads = *g_stroke_roads; g_stroke_roads.reset(); g_stroke.clear(); } // a hill was built over it: first of all it becomes a tunnel there
    if (!Lift.on) { end_stroke(); touch_roads(); rise::start(down_); Lift.base = g_roads; Lift.up = 0; Lift.on = true; } else { land_back(); g_roads = Lift.base; }
    float sky = 120; for (const int id : up) for (const Bend& b : way(id)->p) sky = std::min(sky, std::max(0.f, kLandTop - b.at[2])); /* no bridge above the highest land there can be */ const bool top_ = sky < 120 && Lift.up + d > sky + .004f; const float want = std::clamp(Lift.up + d, up.empty() ? -400.f : -60.f, sky); int why = 0; float got = up.empty() ? 0 : want; Lift.at = now(); bool moved = false, all = up.empty(); rise::bridges = up; if (want != 0) for (const auto& l : rise::parted(down_)) { const float v = rise::move(l, want, std::any_of(l.begin(), l.end(), [](int id) { return way(id)->look.sits == Through || rise::stays_in(*way(id)); }), &why); moved |= v != 0; all &= std::fabs(v) < std::fabs(want) - .01f; if (std::fabs(v) > std::fabs(got)) got = v; } rise::bridges.clear(); if (!all) why = top_ ? rise::Top : 0; /* some of them still go on */ const bool line_ = why == rise::Hill && std::all_of(down_.begin(), down_.end(), [](int id) { return way(id)->look.sits == Through; }); if (line_) why = 0; /* back on its line, where the hill belongs over it */ up_together(up, down_, want, moved);
    Lift.up = std::fabs(got) < .004f ? 0 : got; const bool tube_ = std::any_of(down_.begin(), down_.end(), [](int id) { const Way& w = *way(id); return std::any_of(w.parts.begin(), w.parts.end(), [](const Stretch& q) { return q.kind == 2; }); }); say(std::string(Lift.up > 0 ? "+" : "") + length(Lift.up) + (tube_ ? "   Tunnel" : "") + (line_ ? "   Press R once more to bring it on top of the hill" : "") + rise_why(why, tube_), why && Lift.up == 0 ? kDim : kAccent, why || line_ ? 4 : 2);
}
float hand_high() // the number beside Height: how far this press has moved the picked roads, and before it how far the first of them was raised or sunk
{
    const Way* const w = Z.ways.empty() ? nullptr : way(Z.ways.front()); if (Lift.on || !w || w->look.sits == AsBridge) return Lift.up; float o = 0; for (const Bend& b : w->p) if (std::fabs(b.dam) > std::fabs(o)) o = b.dam; return o;
}
const Look& tube_now() { const Way* const w = R.tool == Hand && !Z.ways.empty() ? way(Z.ways.front()) : nullptr; return w ? w->look : R.look; } // whose tunnels the panel shows
bool opens_hill(const Way& w, const std::vector<Stretch>& was) // with its new look, does the hill over a tunnel have to go? One of its tunnels is no more, or a place that lay inside lies in a cut now, deeper than one before a mouth
{
    const auto many = [](const std::vector<Stretch>& p) { return std::count_if(p.begin(), p.end(), [](const Stretch& s) { return s.kind == 2; }); }; if (many(w.parts) < many(was)) return true; const std::vector<Dot> d = dots(w.p, 4); const float len = std::max(.1f, d.empty() ? 0.f : d.back().s);
    return std::any_of(d.begin(), d.end(), [&](const Dot& e) { const float at_ = e.s / len; const auto f = std::find_if(was.begin(), was.end(), [&](const Stretch& s) { return at_ <= s.until; }); return f != was.end() && f->kind == 2 && kind_at(w, at_) != 2 && height(e.at[0], e.at[1]) - e.at[2] > w.look.tall + kCover + 3; });
}
std::vector<int> cobbled() // the picked roads of cobblestone
{
    std::vector<int> l; if (R.tool == Hand) for (const int id : Z.ways) if (const Way* const w = way(id); w && !w->look.foot && tile_of(w->look.surface) == kCobbles) l.push_back(id); return l;
}
bool moss_there() { return R.tool == Hand ? !cobbled().empty() : (R.tool == Draw || R.tool == Change || (R.tool == Round && !R.circle)) && !foot_now() && tile_of(shown_top()) == kCobbles; } // is there something moss could grow on?
bool moss_now() { const std::vector<int> l = cobbled(); return R.tool == Hand ? !l.empty() && way(l.front())->look.surface == kMossy : R.look.surface == kMossy; }
void moss_look() // the switch: for the next roads, or for the picked ones
{
    if (!moss_there()) return; const bool to = !moss_now(); if (R.tool == Hand) { end_stroke(); touch_roads(); for (const int id : cobbled()) way(id)->look.surface = to ? kMossy : kCobbles; end_stroke(); say(to ? "Moss grows on it" : "The moss is gone", kAccent); return; }
    R.moss = to; R.look.surface = to ? kMossy : kCobbles; settings_changed();
}
void tube_look(int id) // what a tunnel looks like: of the next road, or of the picked ones
{
    Look k = tube_now(); if (id == IdTubeWalk) k.walk = !k.walk; else k.round = id != IdTube; R.look.walk = k.walk; R.look.round = k.round; settings_changed(); if (R.tool != Hand) return;
    lift_done(); std::erase_if(Z.ways, [](int i) { return !way(i); }); if (Z.ways.empty()) return; end_stroke(); touch_roads(); bool narrow = false, any = false; for (const int i : Z.ways) { Way& w = *way(i); const Look was = w.look; const std::vector<Stretch> parts = w.parts; w.look.walk = k.walk; w.look.round = k.round; find_parts(w); if (opens_hill(w, parts)) { w.look = was; w.parts = parts; narrow = true; } else any = true; } if (any) rise::follow(Z.ways), fit_ways(Z.ways), end_stroke(); else g_stroke_roads.reset();
    if (narrow) { R.look.walk = false; say("The hill is too narrow for sidewalks", kRed, 5); } // the tunnel stays as it was: it would have become an open cut, right through the hill
}
void pier_look(int k) // what the pillars of a bridge look like: of the next road, or of the picked ones
{
    R.look.pier = k; settings_changed(); if (R.tool != Hand) return; lift_done(); std::erase_if(Z.ways, [](int i) { return !way(i); }); if (std::all_of(Z.ways.begin(), Z.ways.end(), [&](int i) { return way(i)->look.pier == k; })) return; end_stroke(); touch_roads(); for (const int i : Z.ways) way(i)->look.pier = k; end_stroke();
}
void lamps_to(int k) // what lights the tunnels: of the next road, or of the picked ones
{
    R.look.lamps = k; settings_changed(); if (R.tool != Hand) return; lift_done(); std::erase_if(Z.ways, [](int i) { return !way(i); }); if (std::all_of(Z.ways.begin(), Z.ways.end(), [&](int i) { return way(i)->look.lamps == k; })) return; end_stroke(); touch_roads(); for (const int i : Z.ways) way(i)->look.lamps = k; end_stroke();
}
float Look::* g_pier = nullptr; // the slider of the pillars that is moving: how big they are, or how far apart
void pier_done() // one drag is one step back, and none when it ended where it began
{
    if (!g_pier) return; const auto what = g_pier; g_pier = nullptr; if (g_stroke_roads && std::all_of(g_stroke_roads->ways.begin(), g_stroke_roads->ways.end(), [&](const Way& o) { const Way* const w = way(o.id); return w && w->look.*what == o.look.*what; })) { g_stroke_roads.reset(); return; } end_stroke();
}
void pier_to(float Look::* what, float v) // of the next road, or of the picked ones
{
    if (v == tube_now().*what) return; R.look.*what = v; settings_changed(); if (R.tool != Hand) return; std::erase_if(Z.ways, [](int i) { return !way(i); }); if (Z.ways.empty()) return; if (g_pier != what) { pier_done(); lift_done(); end_stroke(); touch_roads(); g_pier = what; } for (const int i : Z.ways) way(i)->look.*what = v;
}
void stout_to(float v) { pier_to(&Look::stout, stout_of(v)); }
void apart_to(float v) { pier_to(&Look::apart, apart_of(v)); }
bool g_talling = false; const Way* way_before(int id) { if (g_stroke_roads) for (const Way& w : g_stroke_roads->ways) if (w.id == id) return &w; return nullptr; } // this road as it was when the drag began
void tall_done() // one drag of the slider is one step back; none when it ended where it began
{
    if (!g_talling) return; g_talling = false; if (g_stroke_roads && std::all_of(g_stroke_roads->ways.begin(), g_stroke_roads->ways.end(), [](const Way& o) { const Way* const w = way(o.id); return w && w->look.tall == o.look.tall; })) { land_back(); g_roads = *g_stroke_roads; g_stroke_roads.reset(); return; } end_stroke();
}
void tall_to(float v) // how high the tunnels are: of the next road, or of the picked ones
{
    v = std::clamp(std::round(v * 2) / 2, kTube, kTallest); if (v == tube_now().tall) return; R.look.tall = v; settings_changed(); if (R.tool != Hand) return;
    std::erase_if(Z.ways, [](int i) { return !way(i); }); if (Z.ways.empty()) return; if (!g_talling) { lift_done(); end_stroke(); touch_roads(); g_talling = true; } else land_back(); /* each move starts again from the land as it was */ bool low = false; for (const int i : Z.ways) { Way& w = *way(i); const Way* const o = way_before(i); const float was = o ? o->look.tall : w.look.tall; const std::vector<Stretch> parts = o ? o->parts : w.parts; for (w.look.tall = v;; w.look.tall -= .5f) { if (w.look.tall <= was && v > was) { w.look.tall = was; w.parts = parts; break; } find_parts(w); if (v <= was || !opens_hill(w, parts)) break; low = true; } } rise::follow(Z.ways); fit_ways(Z.ways); if (low) { R.look.tall = tube_now().tall; say("The hill is too low for a higher tunnel", kRed, 5); } // as high as the hill allows: any higher and the road would run through an open cut
}
// ---- the turning circle in the hand (rings.inl): how big it is, live ----
bool circle_fits(int id, float r) // makes it this big, beginning with how everything lay before. false: there is no room for that
{
    land_back(); g_roads = *g_stroke_roads; Node* const q = node(id); if (!q || (r > q->turn && ring_blocked(q->at, r, 0, id, 0, q))) return false; q->turn = r; std::vector<int> at_; for (Way& w : g_roads.ways) if (w.from == id || w.to == id) settle(w), at_.push_back(w.id);
    bool made = false; for (const Way& w : g_roads.ways) made |= (w.from == id && mouth_at(w, false) > 0) || (w.to == id && mouth_at(w, true) > 0); if (!made) return false; if (R.fit) { rise::follow(at_); fit_ring(*node(id)); fit_ways(at_); } return true;
}
void circle_done() // one drag of the slider, or one row of clicks of the wheel, is one step back; none when it ended where it began
{
    if (!Circle.on) return; Circle.on = false; const Node* const q = node(Circle.id); if (g_stroke_roads && (!q || std::fabs(q->turn - Circle.was) < .01f)) { land_back(); g_roads = *g_stroke_roads; g_stroke_roads.reset(); return; } end_stroke();
}
void done_moving();
void circle_to(float r) // of the next one, and of the one in the hand
{
    R.turn = std::clamp(std::round(r * 2) / 2, kTurnLeast, kTurnMost); settings_changed(); const Node* const q = circle_held(); if (!q) return; const int id = q->id; const float want = turn_wide(id, 0), now_ = q->turn; if (std::fabs(want - now_) < .01f) { R.turn = now_; return; } if (!Circle.on) { done_moving(); end_stroke(); touch_roads(); Circle.on = true; Circle.was = now_; }
    float t = want; while (!circle_fits(id, t)) { t -= .5f; if (t > Circle.was + .01f) continue; t = Circle.was; land_back(); g_roads = *g_stroke_roads; break; } R.turn = t; if (t < want - .01f) say("There is no room for a bigger one here", kRed, 3);
}
void circle_wheel(float v) // over another road's end the wheel sets how big the next one gets
{
    const TurnSpot o = E.hit ? turn_spot(R.near_) : TurnSpot{}; if (circle_held() && !((o.node || o.way) && o.node != Circle.id)) { circle_to(circle_now() + v * .5f); Circle.at = now(); return; } R.turn = std::clamp(R.turn + v * .5f, kTurnLeast, kTurnMost); settings_changed();
}
bool circle_away() // Delete takes the one in the hand away. false: there is none
{
    if (!circle_held()) return false; const int id = Circle.id; done_moving(); end_stroke(); touch_roads(); circle_off(id); end_stroke(); Circle.id = 0; say("Turning circle removed"); return true;
}
void circle_look() // once a frame: out of sight, or with another tool in the hand, it is let go. So the slider never changes one that nobody looks at
{
    if (!Circle.id) return; if (Circle.on && E.drag != IdRadius && now() - Circle.at > 1500) circle_done(); if (Circle.on) return; const Node* const q = R.on ? circle_held() : nullptr; float x = 0, y = 0; if (!q || !on_screen(q->at[0], q->at[1], q->at[2], &x, &y) || x < 0 || y < 0 || x > g_view_w || y > g_view_h) Circle.id = 0;
}
void sit(int how) // the picked roads: on the ground, or as a bridge
{
    if (how == OnGround) { std::vector<int> l; for (const int id : Z.ways) if (const Way* const w = way(id); w && w->look.sits == Through) l.push_back(id); if (through_back(l)) { say("On the ground", kAccent); return; } }
    if (how == Through) { const std::vector<int> l = Z.ways; go_through(l); say(through_text(l), kAccent, 6); return; }
    lift_done(); std::erase_if(Z.ways, [](int id) { return !way(id); }); if (Z.ways.empty()) return; end_stroke(); touch_roads(); std::vector<int> down, up_; std::vector<Scar> cuts; if (how == OnGround) { std::vector<int> l; for (const int id : Z.ways) if (way(id)->look.sits == Through) l.push_back(id); cuts = scars_of(beds_back(l)); } for (const int id : Z.ways) { Way& w = *way(id); if (how == OnGround && w.look.sits == Through) { up_.push_back(id); for (Bend& b : w.p) b.at[2] -= b.dam, b.dam = b.ramp = 0, b.made = false; fewer(w.p); /* it follows the land anew, just as when it was drawn: with the points of the even line it cut through a crest */ } if (how == OnGround && w.look.sits != OnGround && w.look.sits != ByHeight) down.push_back(id); if (how == AsBridge) for (Bend& b : w.p) b.dam = b.ramp = 0, b.made = false; /* the land stays as it is */ w.look.sits = how; }
    (void)heal(cuts, true); const auto land = [](float* a) { a[2] = rest_at(a); }; for (const int id : down) { Way& w = *way(id); for (const int n : {w.from, w.to}) if (Node* const q = node(n); q && !held_end(*q) && !q->ring && !rises(n, 0)) land(q->at); for (size_t i = 1; i + 1 < w.p.size(); ++i) land(w.p[i].at); } // a bridge that shall lie on the ground comes down to it: the land isn't piled up to where it was
    for (Way& w : g_roads.ways) { bool near_ = in_(down, w.id); for (const int id : down) { const Way& q = *way(id); for (const int a : {w.from, w.to}) near_ |= a == q.from || a == q.to; } if (near_) settle(w, in_(down, w.id)); } settle_heights(Z.ways, 0); if (R.fit && !up_.empty()) fit_ways(up_); /* out of the hills again, and over them */ end_stroke();
}
void point_done();
void done_moving() { tall_done(); circle_done(); pier_done(); steep_done(); lift_done(); point_done(); if (Z.burst > 0) { Z.burst = 0; end_stroke(); } } // a row of small moves is one step back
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
