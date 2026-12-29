// layout.inl: where the editor's menus stand. In Settings, "Move the menus" opens a mode in which one drags them about, hides one with a right click, and then keeps it or not
// A place is kept as two shares of the room there is, so it fits every screen and every size of the menus: 0 is left or top, .5 the middle, 1 right or bottom.
enum Piece { PMenus, PTools, PHints, Pieces }; constexpr const char* kPiece[Pieces] = {"Menus", "Tools", "Hints"};
struct Place { float x = 0, y = 0; bool off = false; }; constexpr Place kUsualPlace[Pieces] = {{0, 0}, {0, 1}, {1, 0}};
Place g_place[Pieces] = {kUsualPlace[0], kUsualPlace[1], kUsualPlace[2]};
struct { bool on = false, hints = false, player = false, menus = false; int tab = 0; Place was[Pieces]; float r[Pieces][4]{}, gx = 0, gy = 0; bool mark_x = false, mark_y = false; } Lay; // r: where each one was drawn last: left, top, width, height
float place_top(float s) { return (kBar + 14) * s; }
float place_x(int i, float w, float s) { return 24 * s + g_place[i].x * std::max(0.f, g_view_w - 48 * s - w); }
float place_y(int i, float h, float s) { return place_top(s) + g_place[i].y * std::max(0.f, g_view_h - 24 * s - h - place_top(s)); }
bool piece_shown(int i) { return Lay.on || !g_place[i].off; }
bool menus_shown() { return piece_shown(PMenus) || E.settings; } // Settings and Player always show: there one gets the others back
void menus_room(float s, float w, float* top, float* room) // the menus and the tool bar never lie over each other: the menus begin under it, or end above it
{
    *top = place_y(PMenus, 300 * s, s); float low = g_view_h - 14 * s; if (Lay.menus) { const float h = 98 * s, y = place_y(PTools, h, s), x0 = place_x(PMenus, w, s), bw = std::max(Lay.r[PTools][2], 1.f), x1 = place_x(PTools, bw, s); if (x1 < x0 + w && x0 < x1 + bw) { if (y > *top + 200 * s) low = y - 10 * s; else *top = std::max(*top, y + std::max(h, Lay.r[PTools][3]) + 10 * s); } } *room = std::max(120 * s, low - *top);
}
void lay_drag() // the piece in hand goes with the mouse and holds on to the edges and the middle
{
    const int i = E.drag - IdPlace; if (i < 0 || i >= Pieces) return; const float s = ui_size(), near_ = 14 * s; Place& p = g_place[i]; const auto go = [&](float at_, float from, float room, bool& mark) { mark = false; if (room < 1) return 0.f; const float d = at_ - from; if (std::fabs(d) < near_) return 0.f; if (std::fabs(d - room) < near_) return 1.f; if (std::fabs(d - room / 2) < near_) { mark = true; return .5f; } return std::clamp(d / room, 0.f, 1.f); };
    const float w = Lay.r[i][2], h = i == PMenus ? 300 * s : i == PTools ? 98 * s : Lay.r[i][3]; p.x = go(E.mx - Lay.gx, 24 * s, g_view_w - 48 * s - w, Lay.mark_x); p.y = go(E.my - Lay.gy, place_top(s), g_view_h - 24 * s - h - place_top(s), Lay.mark_y);
}
void lay_hide(int i) { if (i >= 0 && i < Pieces) g_place[i].off = !g_place[i].off; }
void lay_back() { for (int i = 0; i < Pieces; ++i) g_place[i] = kUsualPlace[i]; }
void lay_start() { if (Lay.on) return; std::copy(g_place, g_place + Pieces, Lay.was); Lay.hints = E.hints; Lay.player = E.player; Lay.tab = E.tab; if (C.on) act(IdGround); E.settings = E.shut = false; E.hints = Lay.on = true; E.drag = 0; Lay.mark_x = Lay.mark_y = false; U.menu = -1; }
void lay_end(bool keep) { if (!Lay.on) return; if (!keep) std::copy(Lay.was, Lay.was + Pieces, g_place); Lay.on = false; E.drag = 0; E.hints = Lay.hints; E.settings = true; E.player = Lay.player; E.tab = Lay.tab; if (keep) settings_changed(); say(keep ? "The menus stay like this" : "The menus are where they were", kAccent); }
std::string places_text() { std::string o; char t[60]; for (const Place& p : g_place) { std::snprintf(t, sizeof t, "%s%.4f,%.4f,%d", o.empty() ? "" : ",", p.x, p.y, p.off ? 1 : 0); o += t; } return o; }
void places_read(const char* c) // anything odd: that piece stands where it always did
{
    lay_back(); for (int i = 0; i < Pieces && c; ++i) { float v[3]; for (float& q : v) { char* e = nullptr; q = std::strtof(c, &e); if (e == c || !std::isfinite(q)) return; c = *e == ',' ? e + 1 : e; } if (v[0] >= 0 && v[0] <= 1 && v[1] >= 0 && v[1] <= 1) g_place[i] = {v[0], v[1], v[2] != 0}; }
}
