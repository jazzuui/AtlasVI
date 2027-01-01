// layout.inl: where the editor's menus stand. In Settings, "Move the menus" opens a mode in which one drags them about, hides one with a right click, and then keeps it or not
// A place is kept as two shares of the room there is, so it fits every screen and every size of the menus: 0 is left or top, .5 the middle, 1 right or bottom.
// Beyond them it goes on into the margin that is left free as a rule: at -1 and at 2 a piece touches the edge of the screen.
enum Piece { PMenus, PTools, PHints, Pieces }; constexpr const char* kPiece[Pieces] = {"Menus", "Tools", "Hints"};
struct Place { float x = 0, y = 0; bool off = false; }; constexpr Place kUsualPlace[Pieces] = {{0, 0}, {0, 1}, {1, 0}};
Place g_place[Pieces] = {kUsualPlace[0], kUsualPlace[1], kUsualPlace[2]};
struct { bool on = false, hints = false, player = false, menus = false; OpenPart tab; Place was[Pieces]; int pick = -1, key = 0; bool fast = false; double key_at = 0; /* the one the arrow keys move, and the arrow that is held */ float r[Pieces][4]{}, gx = 0, gy = 0; bool mark_x = false, mark_y = false; } Lay; // r: where each one was drawn last: left, top, width, height
float place_top(float s) { return (kBar + 14) * s; }
struct Side_ { float from, size, before, behind; }; // where a piece can stand along one side: from its first usual place on, and the margins before and behind
Side_ room_x(float w, float s) { return {24 * s, std::max(0.f, g_view_w - 48 * s - w), 24 * s, 24 * s}; }
Side_ room_y(float h, float s) { return {place_top(s), std::max(0.f, g_view_h - 24 * s - h - place_top(s)), 14 * s, 24 * s}; }
float to_dots(float v, const Side_& r) { return v < 0 ? r.from + std::max(v, -1.f) * r.before : v > 1 ? r.from + r.size + std::min(v - 1, 1.f) * r.behind : r.from + v * r.size; }
float to_share(float at_, const Side_& r) { const float d = at_ - r.from; return d < 0 ? std::max(d / r.before, -1.f) : d > r.size ? 1 + std::min((d - r.size) / r.behind, 1.f) : r.size < 1 ? 0 : d / r.size; }
float place_x(int i, float w, float s) { return to_dots(g_place[i].x, room_x(w, s)); }
float place_y(int i, float h, float s) { return to_dots(g_place[i].y, room_y(h, s)); }
float tall_for(int i, float s) { return i == PMenus ? 300 * s : i == PTools ? 98 * s : Lay.r[i][3]; } // the height a piece is placed by
bool piece_shown(int i) { return Lay.on || !g_place[i].off; }
bool menus_shown() { return piece_shown(PMenus) || E.settings; } // Settings and Player always show: there one gets the others back
void menus_room(float s, float w, float* top, float* room) // the menus and the tool bar never lie over each other: the menus begin under it, or end above it
{
    *top = place_y(PMenus, 300 * s, s); float low = g_view_h - 14 * s; if (Lay.menus) { const float h = 98 * s, y = place_y(PTools, h, s), x0 = place_x(PMenus, w, s), bw = std::max(Lay.r[PTools][2], 1.f), x1 = place_x(PTools, bw, s); if (x1 < x0 + w && x0 < x1 + bw) { if (y > *top + 200 * s) low = y - 10 * s; else *top = std::max(*top, y + std::max(h, Lay.r[PTools][3]) + 10 * s); } } *room = std::max(120 * s, low - *top);
}
void lay_drag() // the piece in hand goes with the mouse and holds on to its usual places at the sides, the middle and the edges
{
    const int i = E.drag - IdPlace; if (i < 0 || i >= Pieces) return; const float s = ui_size(), near_ = 7 * s; Place& p = g_place[i]; const auto go = [&](float at_, const Side_& r, bool& mark) { mark = false; const float d = at_ - r.from; if (std::fabs(d) < near_ || r.size < 1) return 0.f; if (std::fabs(d - r.size) < near_) return 1.f; if (std::fabs(d - r.size / 2) < 14 * s) { mark = true; return .5f; } if (d < near_ - r.before) return -1.f; if (d > r.size + r.behind - near_) return 2.f; return to_share(at_, r); };
    p.x = go(E.mx - Lay.gx, room_x(Lay.r[i][2], s), Lay.mark_x); p.y = go(E.my - Lay.gy, room_y(tall_for(i, s), s), Lay.mark_y);
}
void lay_step() // an arrow key: the piece that was clicked goes on by a dot of the screen, with Shift by ten
{
    const int i = Lay.pick; if (i < 0 || i >= Pieces) return; const float s = ui_size(), d = Lay.fast ? 10.f : 1.f; const Side_ x = room_x(Lay.r[i][2], s), y = room_y(tall_for(i, s), s); Place& p = g_place[i];
    if (Lay.key == VK_LEFT || Lay.key == VK_RIGHT) p.x = to_share(to_dots(p.x, x) + (Lay.key == VK_LEFT ? -d : d), x); else p.y = to_share(to_dots(p.y, y) + (Lay.key == VK_UP ? -d : d), y);
}
void lay_key(int v, bool shift)
{
    if (v == VK_TAB) { Lay.pick = (Lay.pick + 1) % Pieces; return; } if (v != VK_LEFT && v != VK_RIGHT && v != VK_UP && v != VK_DOWN) return; if (Lay.pick < 0) { say("Click a menu first, then the arrow keys move it", kYellow); return; }
    Lay.key = v; Lay.fast = shift; Lay.key_at = now() + 350; lay_step();
}
void lay_tick() { for (int n = 0; Lay.on && Lay.key && now() >= Lay.key_at && n < 12; ++n) { lay_step(); Lay.key_at += 8; } if (Lay.key && now() > Lay.key_at + 100) Lay.key_at = now(); } // held: it keeps going
void lay_hide(int i) { if (i >= 0 && i < Pieces) g_place[i].off = !g_place[i].off; }
void lay_back() { for (int i = 0; i < Pieces; ++i) g_place[i] = kUsualPlace[i]; }
void lay_start() { if (Lay.on) return; std::copy(g_place, g_place + Pieces, Lay.was); Lay.hints = E.hints; Lay.player = E.player; Lay.tab = E.tab; if (C.on) act(IdGround); E.settings = E.shut = false; E.hints = Lay.on = true; Lay.pick = -1; Lay.key = 0; E.drag = 0; Lay.mark_x = Lay.mark_y = false; U.menu = -1; }
void lay_end(bool keep) { if (!Lay.on) return; if (!keep) std::copy(Lay.was, Lay.was + Pieces, g_place); Lay.on = false; Lay.key = 0; E.drag = 0; E.hints = Lay.hints; E.settings = true; E.player = Lay.player; E.tab = Lay.tab; if (keep) settings_changed(); say(keep ? "The menus stay like this" : "The menus are where they were", kAccent); }
std::string places_text() { std::string o; char t[60]; for (const Place& p : g_place) { std::snprintf(t, sizeof t, "%s%.4f,%.4f,%d", o.empty() ? "" : ",", p.x, p.y, p.off ? 1 : 0); o += t; } return o; }
void places_read(const char* c) // anything odd: that piece stands where it always did
{
    lay_back(); for (int i = 0; i < Pieces && c; ++i) { float v[3]; for (float& q : v) { char* e = nullptr; q = std::strtof(c, &e); if (e == c || !std::isfinite(q)) return; c = *e == ',' ? e + 1 : e; } if (v[0] >= -1 && v[0] <= 2 && v[1] >= -1 && v[1] <= 2) g_place[i] = {v[0], v[1], v[2] != 0}; }
}
