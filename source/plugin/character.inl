// character.inl: the settings page's values, and the character: goes along with the camera while the editor is open; what they can do afterwards (noclip and so on)

enum Opt { Noclip, Jump, Float, Stamina, Breath, Drown, Indoors, Areas, Safe, Health, Bullets, Fire, Blasts, Punches, Critical, Falling, Unseen, Calm, Focus, Ignored, Opts };
struct Option { const char *key, *name; };
constexpr Option kOption[Opts] = {{"noclip", "Fly through everything"}, {"super_jump", "Super jump"}, {"no_gravity", "No gravity (Space: up)"}, {"endless_stamina", "Infinite stamina"}, {"endless_breath", "Infinite breath"}, {"never_drown", "Never drown"}, {"sprint_indoors", "Sprint indoors"}, {"no_closed_areas", "No closed areas"},
    {"cannot_be_hurt", "Invincible"}, {"endless_health", "Infinite health"}, {"bulletproof", "Bulletproof"}, {"fireproof", "Fireproof"}, {"blastproof", "Blastproof"}, {"punchproof", "Punchproof"}, {"no_critical_hits", "No critical hits"}, {"no_falling_over", "No falling over"}, {"invisible", "Invisible"}, {"no_police", "No police"}, {"endless_focus", "Infinite focus"}, {"nobody_notices", "Nobody notices you"}};
constexpr int kIdleTimes[] = {0, 30, 60, 120, 300, 600}; constexpr int IdleTimes = 6; // seconds; 0: as the game has it
constexpr const char* kIdleName[IdleTimes] = {"The game's own time", "30 seconds", "1 minute", "2 minutes", "5 minutes", "10 minutes"};
struct Settings { float hour = -1; /* the time of day the user set last; -1: never, the save's own */ bool o[Opts]{}, stop = false, line = true, phone = false, whole = true, eyes = true /* invisible = first person */, idle = true; int idle_after = 3; // the idle view, and after how long (kIdleTimes)
    // whole: a house brings its doors, lamps and rooms along. line: what is written on the screen while the editor is closed
    float speed = 25, run = 1, fly = 1, look = 1, size = 1, clear = 0; };
// Favorites: every toggle and button of the pages Player and Settings can become one, with a click on its left edge; they stand together at the top of Player, in the order they were added
struct Fav { int id; const char *key, *name; }; bool of_player(int part) { return (part >= 1 && part <= 4) || part == 8; }
constexpr Fav kFav[] = {{IdStop, "stop_clock", "Stop the clock"}, {IdLine, "line_while_closed", "Line on the screen while closed"}, {IdPhone, "phone_popups", "Phone popups while building"}, {IdWhole, "whole_houses", "Doors and lamps on houses"}, {IdIdle, "idle_view", "Idle view"}, {IdEyes, "first_person_while_invisible", "First person while invisible"}, {IdBorder, "map_border", "Own map border"}, {IdFog, "map_fog", "Fog on the map"}, {IdScooter, "scooter_boy", "Scooter boy brings the car"}, {IdKm, "kilometers", "Kilometers"}, {IdMiles, "miles", "Miles"}, {IdDress, "lagoon", "Lagoon colors"}, {IdDress + 1, "sunset", "Sunset colors"}, {IdDress + 2, "neon_night", "Neon night colors"},
    {IdHeal, "heal", "Heal, armor"}, {IdClean, "clean", "Clean up"}, {IdCash, "add_1000", "+ $1,000"}, {IdCash + 1, "add_10000", "+ $10,000"}, {IdCash + 2, "add_100000", "+ $100,000"}, {IdCash + 3, "add_1000000", "+ $1,000,000"}, {IdCash + 4, "take_1000", "- $1,000"}, {IdCash + 5, "take_10000", "- $10,000"}, {IdCash + 6, "take_100000", "- $100,000"}, {IdCash + 7, "take_1000000", "- $1,000,000"},
    {IdCarsHide, "hide_cars", "Hide all cars"}, {IdCarsShow, "show_cars", "Show all cars"}, {IdLoveSet, "set_love", "Set the new value"}, {IdSwap, "change_character", "Change character"}, {IdKeysBack, "keys_back", "Put all keys back"}};
const char* fav_key(int id) { if (id >= IdOpt && id < IdOpt + static_cast<int>(Opts)) return kOption[id - IdOpt].key; for (const Fav& f : kFav) if (f.id == id) return f.key; return nullptr; } // nothing: this one can't be a favorite
std::string fav_name(int id) { if (id >= IdOpt && id < IdOpt + static_cast<int>(Opts)) return kOption[id - IdOpt].name; for (const Fav& f : kFav) if (f.id == id) return f.name; return ""; }
std::vector<int> g_fav{IdOpt + int{Noclip}, IdOpt + int{Safe}, IdOpt + int{Ignored}}; bool starred(int id) { return std::find(g_fav.begin(), g_fav.end(), id) != g_fav.end(); }
Settings S; std::wstring g_settings_at; bool g_settings_new = false; double g_settings_since = 0;
void settings_changed() { g_settings_new = true; g_settings_since = now(); }
void star_turn(int id) { if (!fav_key(id)) return; if (starred(id)) g_fav.erase(std::find(g_fav.begin(), g_fav.end(), id)); else g_fav.push_back(id); settings_changed(); }
int g_told_opt = Noclip; // which of them the box on the screen names while the editor is closed
std::string opt_name(int o) { return o == Noclip ? "Noclip" : kOption[o].name; }
void turn_opt(int o); // by its key
bool fav_row(int id) { return (id >= IdOpt && id < IdOpt + static_cast<int>(Opts)) || id == IdStop || id == IdLine || id == IdPhone || id == IdWhole || id == IdIdle || id == IdEyes || id == IdBorder || id == IdFog || id == IdScooter || id == IdKm || id == IdMiles || (id >= IdDress && id < IdDress + Dresses); } // a line with a toggle; the others are buttons, two beside each other
void fav_move(int id, int to) // it takes that one's place, and the ones between move on
{
    const auto a = std::find(g_fav.begin(), g_fav.end(), id), b = std::find(g_fav.begin(), g_fav.end(), to); if (a == b || a == g_fav.end() || b == g_fav.end()) return; if (a < b) std::rotate(a, a + 1, b + 1); else std::rotate(b, a, a + 1); settings_changed();
}
void as_player() { S = Settings{}; } // who only plays has the game as it is, whatever the builder has switched on
std::string tool_lines(); void tools_read(const std::function<std::vector<float>(const char*)>& of); // remember.inl
void write_settings()
{
    g_settings_new = false; if (g_settings_at.empty() || playing()) return; std::string o = "; Settings of AtlasVI Editor, written by the editor. A change made here counts when AtlasVI starts the next time.\r\n"; // the lines above a setting are its help on the Manage Mods page
    const auto put = [&](const char* note, const char* key, float v, int digits) { char t[64]; std::snprintf(t, sizeof t, "=%.*f\r\n", digits, static_cast<double>(v)); if (*note) o += std::string("; ") + note + "\r\n"; o += key; o += t; };
    o += "\r\n[Editor]\r\n"; put("Distances and speeds in miles instead of kilometers.", "miles", g_set.miles, 0); o += "; The colors of the menus, in the launcher too: Lagoon, Sunset or Neon night\r\ncolors=" + std::string(kDress[g_dress].name) + "\r\n"; put("How fast the camera flies: 0.25 to 4.00", "fly_speed", S.fly, 2); put("How fast the camera turns with the mouse: 0.30 to 2.00", "look_speed", S.look, 2); put("The size of the editor's menus: 0.80 to 1.60", "menu_size", S.size, 2); put("How see-through the menus are: 0.00 to 1.00", "menu_see_through", S.clear, 2); put("How much of the other grounds the Paint page mixes in, in patches: 0.00 to 1.00", "paint_variation", Paint.vary, 2);
    put("The clock stands still, so the light stays as it is while you build.", "stop_clock", S.stop, 0); put("Not a setting: the time of day you set last, brought back at the next start. -1: the save's own.", "time_of_day", S.hour, 3); put("The line on the screen that names the editor's keys while it is closed.", "line_while_closed", S.line, 0); put("The phone's popups while you build: messages, fitness reminders and the like.", "phone_popups", S.phone, 0); put("A house from the Library brings its doors, lamps, porches and rooms along.", "whole_houses", S.whole, 0); put("The idle view: the camera that wanders around when you stand still.", "idle_view", S.idle, 0); put("Invisible also switches to first person.", "first_person_while_invisible", S.eyes, 0); put("After how many seconds the idle view starts (0 is the game's own time): 0, 30, 60, 120, 300 or 600", "idle_view_after", static_cast<float>(kIdleTimes[S.idle_after]), 0); put("Not a setting: the part of the settings page that was open last.", "open_part", static_cast<float>(E.tab), 0);
    o += "; Not a setting: where the menus, the tools and the hints stand, and whether one is hidden.\r\nmenu_places=" + places_text() + "\r\n"; o += "; Not a setting: the order of the tabs in the top bar.\r\ntabs=" + tabs_text() + "\r\n"; o += "; Not a setting: the order of the tools in the bar, where you have changed it.\r\ntools=" + bars_text() + "\r\n"; o += "; Not a setting: how big the catalog is. All 0: as it comes.\r\ncatalog_window=" + cat_room_text() + "\r\n"; o += "; Not a setting: what stands under Favorites.\r\nfavorites="; for (size_t i = 0; i < g_fav.size(); ++i) o += std::string(i ? "," : "") + fav_key(g_fav[i]); o += "\r\n";
    o += "\r\n[Character]\r\n"; put("How fast you fly with noclip, in meters a second: 5 to 150", "noclip_speed", S.speed, 0); put("How fast you run: 1.00 to 3.00", "run_speed", S.run, 2); for (int i = 0; i < Opts; ++i) put(i == Noclip ? "Fly through everything." : i == Float ? "Space takes you up." : i == Safe ? "Invincible: nothing can hurt you." : "", kOption[i].key, S.o[i], 0);
    o += "\r\n[Keys]\r\n"; for (int i = 0; i < Binds; ++i) put(kBind[i].name, kBind[i].key, static_cast<float>(K.k[i]), 0); // 0: no key. With Ctrl 256 more, with Shift 512, with Alt 1024
    o += tool_lines();
    if (!write_all(g_settings_at, o.data(), o.size())) log("[Sculptor] the settings could not be written");
}
void read_settings()
{
    std::string t; if (g_settings_at.empty()) return; if (!read_all(g_settings_at, t)) { S.o[Noclip] = true; settings_changed(); return; } t = "\n" + t; if (t.find("\nline_while_closed=") == std::string::npos || t.find("\nfavorites=") == std::string::npos || t.find("\nwhole_houses=") == std::string::npos || t.find("\ncolors=") == std::string::npos) settings_changed(); /* a new, an old or a half file: written whole soon, so that Manage Mods sees every setting */
    const auto num = [&](const char* k, float was, float lo, float hi) { const size_t p = t.find("\n" + std::string(k) + "="); if (p == std::string::npos) return was; const float v = std::strtof(t.c_str() + p + std::strlen(k) + 2, nullptr); return std::isfinite(v) ? std::clamp(v, lo, hi) : was; };
    const auto yes = [&](const char* k, bool was) { return num(k, was ? 1.f : 0.f, 0, 1) > .5f; };
    if (const size_t p = t.find("\ncolors="); p != std::string::npos) { std::string w = t.substr(p + 8, 20); w.resize(std::min(w.find_first_of("\r\n"), w.size())); for (int i = 0; i < Dresses; ++i) if (_stricmp(w.c_str(), kDress[i].name) == 0) wear(i); }
    g_set.miles = yes("miles", g_set.miles); S.fly = num("fly_speed", 1, .25f, 4); S.look = num("look_speed", 1, .3f, 2); Paint.vary = num("paint_variation", .6f, 0, 1); S.stop = yes("stop_clock", false); S.hour = num("time_of_day", -1, -1, 23.99f); if (S.hour < 0) S.hour = -1; S.line = yes("line_while_closed", yes("closed_line", true)); /* its name before */ S.phone = yes("phone_popups", false); S.whole = yes("whole_houses", true); S.idle = yes("idle_view", true); S.eyes = yes("first_person_while_invisible", true); { const float w = num("idle_view_after", 120, 0, 3600); S.idle_after = 0; for (int i = 1; i < IdleTimes; ++i) if (w > 0 && std::fabs(static_cast<float>(kIdleTimes[i]) - w) <= std::fabs(static_cast<float>(kIdleTimes[std::max(1, S.idle_after)]) - w)) S.idle_after = i; } { const int part_ = static_cast<int>(num("open_part", 0, -1, 8)); (of_player(part_) ? E.tab_ : E.tab) = part_; } S.size = num("menu_size", 1, .8f, 1.6f); S.clear = num("menu_see_through", 0, 0, 1); S.speed = num("noclip_speed", 25, 5, 150); S.run = num("run_speed", 1, 1, 3); for (int i = 0; i < Opts; ++i) S.o[i] = yes(kOption[i].key, i == Noclip); /* who builds flies, until they switch it off */ if (t.find("\nfirst_person_while_invisible=") == std::string::npos) { S.o[Noclip] = true; settings_changed(); } /* a file from before 1.14.0: there noclip was off by itself */
    { const size_t p = t.find("\nmenu_places="); places_read(p == std::string::npos ? nullptr : t.c_str() + p + 13); }
    if (const size_t p = t.find("\ntabs="); p != std::string::npos) { const size_t e = t.find_first_of("\r\n", p + 6); tabs_read(t.substr(p + 6, e == std::string::npos ? e : e - p - 6)); } else tabs_read("");
    { const size_t p = t.find("\ncatalog_window="); cat_room_read(p == std::string::npos ? nullptr : t.c_str() + p + 16); }
    if (const size_t p = t.find("\ntools="); p != std::string::npos) { const size_t e = t.find_first_of("\r\n", p + 7); bars_read(t.substr(p + 7, e == std::string::npos ? e : e - p - 7)); } else bars_read("");
    if (const size_t p = t.find("\nfavorites="); p != std::string::npos) { g_fav.clear(); std::string w; for (size_t i = p + 11;; ++i) { const char c = i < t.size() ? t[i] : '\n'; if (c != ',' && c != '\r' && c != '\n') { if (c != ' ') w += c; continue; } if (w == "closed_line") w = "line_while_closed"; for (int id = 1; id < IdRow && !w.empty(); id = id == IdCarsShow ? IdRow : id + 1) if (const char* k = fav_key(id); k && w == k && !starred(id)) g_fav.push_back(id); w.clear(); if (c != ',') break; } }
    Keys q; bool set[Binds]{}; const auto taken = [&](int k) { for (int j = 0; j < Binds; ++j) if (k && set[j] && q.k[j] == k) return true; return false; }; // a key that can't be used, or that another one has: only that one goes back to its usual key, or to a free one
    for (int i = 0; i < Binds; ++i) if (const int k = static_cast<int>(num(kBind[i].key, -1, -1, static_cast<float>(kKeyMost))); k == 0 ? i != BOpen : key_may(k)) { q.k[i] = k; set[i] = true; } // 0: it has no key, and that is how the user wants it
    for (int i = 0; i < Binds; ++i) if (!set[i]) { int k = kBind[i].is; const bool turns_ = i == BTurnLeft || i == BTurnRight, fine_ = turns_ && std::none_of(&q.k[0], &q.k[0] + Binds, [&](const int& o) { const int j = static_cast<int>(&o - &q.k[0]); return set[j] && o == k && j != BUp && j != BDown && j != i; }); /* these two may share a key with flying up and down */ for (const char* w = "HGJKLUZXCVTYNMPI"; *w && !fine_ && taken(k); ++w) k = *w; q.k[i] = k; set[i] = true; } K = q; keys_ready();
    tools_read([&](const char* key_) { std::vector<float> o; if (const size_t p = t.find("\n" + std::string(key_) + "="); p != std::string::npos) for (const char* c = t.c_str() + p + std::strlen(key_) + 2; ; ++c) { char* e = nullptr; const float v = std::strtof(c, &e); if (e == c || !std::isfinite(v)) break; o.push_back(v); c = e; if (*c != ',') break; } return o; });
}

constexpr uint64_t kThread = 0x9410969FAAADA3CB, kControl = 0xACD84A9C13C36472, kHours = 0x3D4E6E6637D30DF7, kMinutes = 0x47DC2440B1E9DDCE, kSetClock = 0x04D21127C5AD3A60, kStopClock = 0x6D40C881B2E5A6F3, kMostStars = 0x11DC91E6D75B42D3, kNoStars = 0x6D738559B1B46693, kRun = 0x80F03F9F84F9BF26, kRunBack = 0x4670BDA1B8A2937B, kDead = 0x18AFB44582A4E077, kHeading = 0xBA3B9AE430D463F9;
// along: goes with the camera; landing: on the way to where they shall stand
struct { bool along = false, landing = false, flying = false, held = false /* a Save's new land goes in, there is no ground just now */, quick = false; float at[3]{}, home[3]{}, to[3]{}, goal[3]{}; double since = 0; uint64_t thread = 0; bool o[Opts]{}, stop = false, run = false, space = false; float rise = 0; double jumped = 0; bool air = false, faces = false; float turn = 0, tilt = 0, eye[5]{}, floor = 0; } P; // air: they stay up there, for noclip; faces: they shall look the way the camera did; eye, floor: the camera and the ground below them when the editor opened
Call me() { Call c; c.u(E.ped[0]).u(E.ped[1]); return c; }
bool yes(uint64_t hash, Call c) { return c.go(hash) && (c.c.returns[0] & 0xFF); }
uint64_t thread_now() { Call c; c.go(kThread); return c.c.returns[0] & 0xFFFFFFFF; } // the game notes which of its scripts froze a character: only the same one can let go
bool know_me() { Call c; if (!c.go(kPed) || !(c.c.returns[0] | c.c.returns[1])) return false; E.ped[0] = c.c.returns[0]; E.ped[1] = c.c.returns[1]; return true; }
void place_me(const float* a) { std::memcpy(P.at, a, 12); me().v(a[0], a[1], a[2]).u(0).u(0).u(0).f(0).go(kPlace); }
void where_am_i(float* a) { Call c = me(); c.u(1).go(kWhere); a[0] = c.out(0); a[1] = c.out(0, 1); a[2] = c.out(1); }
void see_me(bool on) { me().u(on).go(kVisible); me().u(on).u(on).u(on).go(kSolid); me().u(!on).go(kSafe); }
bool glide(const float* a, float dt) // never a jump: scripts that watch over the character take a jump for an accident. True = there
{
    const float dx = a[0] - P.at[0], dy = a[1] - P.at[1], dz = a[2] - P.at[2], l = std::sqrt(dx * dx + dy * dy + dz * dz), most = 1400 * std::clamp(dt, .001f, .1f); if (l < .01f) return true;
    const float k = std::min(1.f, most / l), b[3] = {P.at[0] + dx * k, P.at[1] + dy * k, P.at[2] + dz * k}; place_me(b); return k >= 1;
}
void take_me()
{
    const bool was = P.flying || P.held; P.along = P.landing = P.flying = P.held = false; if (!was) { P.thread = thread_now(); me().u(1).go(kFreeze); } where_am_i(P.home); std::memcpy(P.at, P.home, 12); std::memcpy(P.goal, P.home, 12);
    Call car = me(); car.u(0).u(0).u(0); if (yes(kInCar, car)) return; // in a car: both stay where they are
    P.along = true; see_me(false);
}
void bring_me(float x, float y, float dt) // over the ground the camera looks at, high enough that no shadow falls on it (seen: a black spot beside the brush)
{
    if (!P.along) return; if (std::hypot(x - P.goal[0], y - P.goal[1]) > 8) { P.goal[0] = x; P.goal[1] = y; P.goal[2] = std::max(height(x, y), 0.f) + 40; } if (std::hypot(P.goal[0] - P.at[0], P.goal[1] - P.at[1]) > .5f) glide(P.goal, dt);
}
// the nearest place that can be stood on: land, not steep, and as solid as it looks (new ground is not solid before the island is built)
bool good_place(float x, float y, float* o)
{
    for (int ring = 0; ring < 120; ++ring) for (int i = 0, n = ring ? 8 + ring * 2 : 1; i < n; ++i) {
        const float a = static_cast<float>(i) * 2 * kPi / static_cast<float>(n), px = x + std::cos(a) * static_cast<float>(ring) * 5, py = y + std::sin(a) * static_cast<float>(ring) * 5, h = height(px, py); if (h < 1) continue; bool ok = true;
        for (int k = 0; k < 9 && ok; ++k) { const float qx = px + static_cast<float>(k % 3 - 1) * 2, qy = py + static_cast<float>(k / 3 - 1) * 2; ok = std::fabs(fresh_change(qx, qy)) < .05f && /* what is built already is as solid as the rest */ std::fabs(height(qx, qy) - h) < 1.2f; } if (ok) { o[0] = px; o[1] = py; o[2] = h; return true; }
    } return false;
}
bool land_rose(const float* a) { return height(a[0], a[1]) > 1 && height(a[0], a[1]) - change(a[0], a[1]) < 0; } // open water before, dry land now
bool building(); std::string g_tell; // said on the screen once the editor is closed
constexpr float kEyes = .6f; constexpr uint64_t kViewTo = 0x19A22EB794602C16; // how far the eyes are above the place the game names; the view behind the character: turn and tilt, counted from the way they face
void look_there() { me().f(P.turn).go(kHeading); Call().f(0).f(P.tilt).go(kViewTo); }
bool firm_roads(); // strips.inl: have the road pieces their solid twins?
float floor_of(const float* a) { float r = 0; return under_me(a[0], a[1], a[2], &r) ? r : height(a[0], a[1]); }
void watch_me() { const float e[5] = {E.x, E.y, E.z, E.turn, E.tilt}; std::memcpy(P.eye, e, sizeof e); P.floor = floor_of(P.home); } // open_editor calls it
void leave_me()
{
    if (P.along && std::hypot(E.x - P.eye[0], E.y - P.eye[1], E.z - P.eye[2]) < .05f && std::fabs(floor_of(P.home) - P.floor) < .05f) { // nobody flew away and the ground is as it was: they stay on the spot, instead of going to where the camera behind them is
        P.air = S.o[Noclip]; P.faces = std::fabs(E.turn - P.eye[3]) > .01f || std::fabs(E.tilt - P.eye[4]) > .01f; if (P.faces) { P.turn = E.turn; P.tilt = std::clamp(E.tilt, -1.f, .8f); look_there(); } std::memcpy(P.to, P.home, 12);
    } else if (P.along) {
        float x = E.x, y = E.y, c[3]; P.air = S.o[Noclip]; P.faces = true; P.turn = E.turn; P.tilt = std::clamp(E.tilt, -1.f, .8f); look_there(); // where the camera was, looking the same way: with noclip up in the air, else on the ground below
        float r = 0; const bool road = under_me(x, y, E.z, &r); // in a tunnel or over a bridge: there, not on the hill above it and not in the water below
        if (P.air) { c[0] = x; c[1] = y; c[2] = std::max(E.z - kEyes, (road ? r : std::max(height(x, y), 0.f)) + 1.05f); std::memcpy(P.to, c, 12); } else if (road && firm_roads()) { c[0] = x; c[1] = y; c[2] = r + 1.05f; std::memcpy(P.to, c, 12); } else {
        if (P.home[2] < 1.2f && land_rose(P.home) && std::hypot(P.home[0] - x, P.home[1] - y) < 1000) { x = P.home[0]; y = P.home[1]; if (std::fabs(fresh_change(x, y)) > .05f) { g_tell = g_isle.builder.empty() ? "" : building() ? "Your land is being built, you stand on it in a moment" : "Press Save in AtlasVI, then you stand on your new land"; E.say_until = now() + 7000; } } /* they swam where land is now: up on top of it, on that very spot */
        if (!good_place(x, y, c)) std::memcpy(c, P.home, 12); else c[2] += 1.05f; std::memcpy(P.to, c, 12); }
    } else { std::memcpy(P.to, P.home, 12); P.air = P.faces = false; }
    P.along = false; P.landing = true; P.since = now(); Call().v(P.to[0], P.to[1], P.to[2]).v(0, 0, 0).go(kFocus); log("[Sculptor] the character goes to %.1f %.1f %.1f", P.to[0], P.to[1], P.to[2]);
}
void land_me(float dt, bool at_once = false) // lets go of the character as soon as there is solid ground under them
{
    if (!P.landing) return; if (at_once) place_me(P.to); const bool arrived = glide(P.to, dt); Call().v(P.to[0], P.to[1], P.to[2]).go(kAskSolid);
    const bool there = arrived && (P.air || yes(kSolidThere, me())), mine = thread_now() == P.thread; const double s = (now() - P.since) / 1000; if (!at_once && !(there && mine && s > (P.air || P.quick ? .2 : 1)) && s < 10) return;
    if (P.faces) look_there(); P.air = P.faces = P.quick = false; P.landing = false; see_me(true); Call().go(kNoFocus); me().u(0).go(kFreeze); log("[Sculptor] the character stands again after %.1f s, solid ground %s, the same script %s", s, there ? "is there" : "NOT SEEN", mine ? "yes" : "NO");
}
void lift_me() // land was built while they swim there with the editor closed: up on top
{
    if (!know_me() || P.landing || P.along || P.flying) return; Call car = me(); car.u(0).u(0).u(0); if (yes(kInCar, car)) return; float a[3], c[3]; where_am_i(a); const float h = height(a[0], a[1]); if (!land_rose(a) || a[2] > h + .3f || !good_place(a[0], a[1], c)) return;
    P.thread = thread_now(); me().u(1).go(kFreeze); std::memcpy(P.at, a, 12); std::memcpy(P.home, a, 12); c[2] += 1.05f; std::memcpy(P.to, c, 12); see_me(false); g_tell.clear(); E.say_until = 0; P.landing = true; P.since = now(); log("[Sculptor] land was built where the character swims: up to %.1f %.1f %.1f", c[0], c[1], c[2]);
}
std::atomic<int> g_cover_word{0}; std::atomic<bool> g_arrived{false}; // did a script say that the screen is covered; may the editor open yet
// While a Save's new land goes into the game there is no solid ground for about two seconds. With the editor closed whoever stands on it would fall (the cars are held by ClearAir): so they are held as well,
// and let go as soon as the ground is back, as high as it is then
void hold_me()
{
    if (g_open || P.landing || P.along || P.flying || P.held || !g_arrived || !know_me() || yes(kDead, me())) return; Call car = me(); car.u(0).u(0).u(0); if (yes(kInCar, car)) return;
    P.thread = thread_now(); me().u(1).go(kFreeze); where_am_i(P.home); std::memcpy(P.at, P.home, 12); P.held = true; P.since = now(); log("[Sculptor] the character is held at %.1f %.1f %.1f while the new land goes in", P.home[0], P.home[1], P.home[2]);
}
void let_me_go()
{
    if (!P.held) return; P.held = false; if (land_rose(P.home) && P.home[2] < height(P.home[0], P.home[1]) + .3f) { me().u(0).go(kFreeze); return; } // they swam where land is now: lift_me does the rest
    std::memcpy(P.to, P.home, 12); if (const float f = floor_of(P.home); P.to[2] < f + 1 && f - P.to[2] < 80) P.to[2] = f + 1.05f; P.air = P.faces = false; P.quick = P.landing = true; P.since = now();
}
float control(const char* name) { Call c; c.u(0).u(joaat(name)); if (!c.go(kControl)) return 0; const float v = c.out(0); return std::isfinite(v) ? std::clamp(v, -1.f, 1.f) : 0; }
float key(int k) { DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid); return pid == GetCurrentProcessId() && (GetAsyncKeyState(k) & 0x8000) ? 1.f : 0.f; }
std::atomic<double> g_cover_till{-1e12}; // a map script draws its own picture over everything and says so: event "atlasvi:covered" {"on": true} and {"on": false}
bool covered() // a black picture (on the way to the starting spot, after dying) or a loading screen: nothing of ours over it, and half a second more
{
    static double looked = 0, last = -1e12; if (now() < g_cover_till) last = now(); if (const double t = now(); t - looked > 90) { looked = t; Call clear; const bool dim = clear.go(0x0430B50DC8065BD9) && !(clear.c.returns[0] & 0xFF); if (yes(0x20D007B80AB8D37F, Call()) || dim || yes(0x6F9A64F38E2B40A7, Call()) || yes(0x24BA3073F323F757, Call())) last = t; } return now() - last < 500; // black, not wholly clear, loading, the first loading
}
// the editor opens only once the character has arrived. 0 no word yet, 1 the relocating screen is up, 2 it is over

float g_map_spot[3]{}; bool g_map_spot_ok = false; void note_spot(const std::string& t) { const size_t p = t.find("local MID = { x = "); float q[3]; if (p != std::string::npos && std::sscanf(t.c_str() + p, "local MID = { x = %f, y = %f, z = %f", &q[0], &q[1], &q[2]) == 3) { std::memcpy(g_map_spot, q, 12); g_map_spot_ok = true; } } bool map_spot(float* o) { if (g_map_spot_ok) std::memcpy(o, g_map_spot, 12); return g_map_spot_ok; } // where that script brings them, as it says itself
int map_relocates() // does a script of this map bring the character to its starting spot? 0 no, 1 yes, and it says when its picture comes and goes, 2 it moves somebody, but says nothing (a guide from before)
{
    std::error_code e; if (g_settings_at.empty()) return 0; int o = 0; const std::filesystem::path f = std::filesystem::path(g_settings_at).parent_path().parent_path() / L"scripts";
    for (std::filesystem::directory_iterator i(f, e), end; !e && i != end; i.increment(e)) if (std::string t; i->path().extension() == L".luau" && read_all(i->path().wstring(), t) && (note_spot(t), t.find("atlasvi:covered") != std::string::npos ? o = 1 : t.find("SET_ENTITY_COORDS") != std::string::npos && !o ? o = 2 : o) == 1) return 1;
    return o;
}
bool story_busy(); // story.inl
void arrive_tick()
{
    if (g_arrived) return; static double clear = 0; static const int waits = map_relocates(); if (covered()) { clear = 0; return; } if (clear == 0) clear = now(); const double t = now() - clear;
    if (waits == 1 ? g_cover_word == 2 || t > 90000 : t > (waits ? 60000 : 5000)) { if (story_busy()) return; g_arrived = true; log("[Sculptor] arrived, the editor may open (%s)", !waits ? "this map moves nobody" : waits == 2 ? "its guide says nothing, a minute is over" : g_cover_word == 2 ? "the relocating screen is over" : "no relocating screen came"); } // never shut for good
}
bool in_car() { Call c = me(); c.u(0).u(0).u(0); return yes(kInCar, c); }
void noclip(float dt)
{
    const bool can = S.o[Noclip] && g_arrived && !yes(kDead, me()) && !in_car(); // not while the map still loads: held in the air, the character never lands at the starting spot
    if (!can) { if (P.flying) { if (thread_now() != P.thread && now() - P.since < 10000) return; P.flying = false; me().u(1).u(1).u(1).go(kSolid); me().u(0).go(kFreeze); if (!S.o[Safe]) me().u(0).go(kSafe); log("[Sculptor] noclip ends"); } return; }
    if (!P.flying) { P.flying = true; P.thread = thread_now(); where_am_i(P.at); me().u(1).go(kFreeze); me().u(0).u(0).u(0).go(kSolid); me().u(1).go(kSafe); log("[Sculptor] noclip begins at %.1f %.1f %.1f", P.at[0], P.at[1], P.at[2]); } P.since = now();
    float real[3]; where_am_i(real); if (std::hypot(real[0] - P.at[0], real[1] - P.at[1]) > 3) std::memcpy(P.at, real, 12); // somebody else moved them: from there on
    Call r; r.u(2); if (!r.go(kSeenRot)) return; const float tilt = r.out(0), turn = r.out(1); 
    const float go = -control("INPUT_MOVE_UD"), side = control("INPUT_MOVE_LR"), up = std::max(control("INPUT_JUMP"), key(VK_SPACE)) - std::max(control("INPUT_DUCK"), key(VK_CONTROL)), quick = std::max(control("INPUT_SPRINT"), key(VK_SHIFT)) > .5f ? 3.f : 1.f;
    const float d[3] = {-std::sin(turn) * std::cos(tilt) * go + std::cos(turn) * side, std::cos(turn) * std::cos(tilt) * go + std::sin(turn) * side, std::sin(tilt) * go + up}, l = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]); if (l < .08f) { if (std::fabs(real[2] - P.at[2]) > .3f) place_me(P.at); return; }
    const float v = S.speed * quick * std::min(l, 1.f) / l * std::min(dt, .1f), a[3] = {P.at[0] + d[0] * v, P.at[1] + d[1] * v, std::clamp(P.at[2] + d[2] * v, -60.f, kFlyTop)}; place_me(a); me().f(turn).go(kHeading);
}
constexpr uint64_t kIgnoreAll = 0x76DA47ADCB9CF589, kIgnorePolice = 0x3CDC5451252F7504, kProofs = 0x9076F4470511F663, kSetHealth = 0x742054EA53D89812, kHealth = 0x158C3F087DC97878, kMostHealth = 0x17CDB10CB8FF5BE9, kGravity = 0x5EF7C058F31248D7, kSetPace = 0x91692E90E3664484, kPace = 0x27306B56B7FA2D4E, kFlag = 0x40BE3B9CE6EC01B3, kRagdoll = 0xA95AB1D54ED7C88F, kKnocked = 0x16F545DA2066C11A,
    kStaminaBack = 0x76405DE098A97F2F, kStaminaUse = 0x7A276DB410A5C2DD, kStaminaGain = 0xC5754B5BCBA36066, kBlood = 0x5A5BA7E8701DD98A, kWet = 0x255BC181638DF889, kArmor = 0xD4074D363491668F, kFocusOn = 0xA062B76B21937A68, kFocusNow = 0xCB46515410D66217, kFocusAdd = 0x8C63A2329E25363C,
    kFillBreath = 0x16CA1E254AE061BD, kBlend = 0xBD882D146BFE0D2D, kBlendBack = 0x213B0A1D34B279B2, kSpheres = 0xC450180DA3DD9F1F, kRoom = 0xA89B909E4BE89767, kRoomIs = 0xA6086093FE83E4CE;
constexpr uint64_t kViewMode = 0x45F06CF45EEF51DA, kViewOwn = 0x94C7B901D0D198CD; // 2: first person
void full_health(bool always) { Call m = me(), h = me(); if (!m.go(kMostHealth) || !h.go(kHealth)) return; const int most = std::max(200, static_cast<int>(static_cast<int32_t>(m.c.returns[0]))), have = static_cast<int32_t>(h.c.returns[0]); if (have > 0 && (always || have < most)) me().u(static_cast<uint32_t>(most)).u(0).u(0).u(0).u(0).go(kSetHealth); }
void heal() { if (!know_me()) return; full_health(true); for (uint64_t part = 0; part < 6; ++part) me().f(100).u(part).u(0).go(kArmor); }
void clean() { if (!know_me()) return; me().go(kBlood); me().go(kWet); }
void option(int i, bool on) // said again twice a second while it is on, once when it goes off
{
    switch (i) {
    case Float: me().u(!on).go(kGravity); break;
    case Stamina: me().u(540).u(on).go(kFlag); if (on) me().f(1).go(kStaminaBack); me().f(on ? 0.f : 1.f).go(kStaminaUse); me().f(on ? 10.f : 1.f).go(kStaminaGain); break;
    case Breath: if (on) Call().u(0).f(100).go(kFillBreath); break;
    case Drown: me().u(211).u(!on).go(kFlag); break;
    case Indoors: { Call c = me(); bool in = on && c.go(kRoom); if (in) in = yes(kRoomIs, Call().u(c.c.returns[0] & 0xFFFFFFFF)); if (in) me().f(3).go(kBlend); else me().go(kBlendBack); break; }
    case Areas: if (on) Call().go(kSpheres); break;
    case Safe: if (on || !P.flying) me().u(on).go(kSafe); break;
    case Critical: me().u(209).u(on).go(kFlag); break;
    case Falling: me().u(!on).go(kRagdoll); me().u(!on).go(kKnocked); break;
    case Ignored: me().u(on).go(kIgnoreAll); me().u(on).go(kIgnorePolice); break;
    case Unseen: { me().u(!on).go(kVisible); static bool eyes = false; if (on && S.eyes) { Call().u(2).go(kViewMode); eyes = true; } else if (!on || eyes) { Call().go(kViewOwn); eyes = false; } break; } // unseen = through their own eyes. The game lays this over the view one has chosen, and that one is back afterwards
    case Calm: Call().u(on ? 0 : 6).go(kMostStars); if (on) me().go(kNoStars); break;
    case Focus: if (on && yes(kFocusOn, me().u(0))) { Call c = me(); c.u(0); if (c.go(kFocusNow) && c.out(0) < 99.9f) me().u(0).f(100).u(1).u(0).go(kFocusAdd); } break;
    default: break;
    }
}
// No police while the editor is open: the character flies along unseen, and nobody shall come for them meanwhile. What the game allowed before comes back when the editor closes
constexpr uint64_t kMostStarsNow = 0x1D4867B52FB3052E; int g_most_stars = -1; // what the game allowed; -1: nothing is held back
void no_police(bool on)
{
    static double last = 0; if (!on) { if (g_most_stars < 0) return; me().go(kNoStars); Call().u(static_cast<uint32_t>(g_most_stars)).go(kMostStars); g_most_stars = -1; return; }
    if (g_most_stars < 0) { Call c; g_most_stars = c.go(kMostStarsNow) ? std::clamp(static_cast<int>(static_cast<int32_t>(c.c.returns[0])), 0, 6) : 6; last = 0; } if (last != 0 && now() - last < 500) return; last = now(); Call().u(0).go(kMostStars); me().go(kNoStars); // said again, other scripts change it too
}
void character(float dt) // while the editor is closed. Touches nothing that was not asked for
{
    bool any = P.flying || S.run > 1.01f || P.run; for (int i = 0; i < Opts; ++i) any |= S.o[i] || P.o[i]; if (!any) return; const uint64_t was[2] = {E.ped[0], E.ped[1]}; if (!know_me()) return;
    if ((was[0] | was[1]) && (was[0] != E.ped[0] || was[1] != E.ped[1])) { // somebody else is played now: the one before gets everything back
        const uint64_t is[2] = {E.ped[0], E.ped[1]}; E.ped[0] = was[0]; E.ped[1] = was[1]; if (P.flying) { P.flying = false; me().u(1).u(1).u(1).go(kSolid); me().u(0).go(kFreeze); me().u(0).go(kSafe); } for (int i = 0; i < Opts; ++i) if (P.o[i]) { if (i == Bullets) me().u(0).u(0).go(kProofs); else option(i, false); P.o[i] = false; } E.ped[0] = is[0]; E.ped[1] = is[1]; }
    noclip(dt); const bool foot = !P.flying && !in_car(), space = std::max(control("INPUT_JUMP"), key(VK_SPACE)) > .5f; if (S.o[Health]) full_health(false);
    if (foot && (S.o[Jump] || (S.o[Float] && space))) {
        Call c = me(); c.u(0xFFFFFFFF); if (c.go(kPace)) { float v[3] = {c.out(0), c.out(0, 1), c.out(1)};
            if (S.o[Float] && space) { v[2] = std::clamp(v[2] + 12 * dt, 2.5f, 8.5f); me().v(v[0], v[1], v[2]).go(kSetPace); }
            else if (S.o[Jump]) { if (now() - P.jumped > 650 && ((P.rise < 1.2f && v[2] >= 1.8f) || (space && !P.space && v[2] >= .35f && v[2] < 6))) { me().v(std::clamp(v[0] * 1.35f, -22.f, 22.f), std::clamp(v[1] * 1.35f, -22.f, 22.f), 14.5f).go(kSetPace); P.jumped = now(); } P.rise = v[2]; } }
    } else P.rise = 0; P.space = space;
    static double last = 0; if (now() - last < 500) return; last = now(); // other scripts change these too
    for (int i = 0; i < Opts; ++i) if (i != Noclip && (S.o[i] || P.o[i])) { option(i, S.o[i]); if (i < Bullets || i > Punches) P.o[i] = S.o[i]; }
    const uint64_t proof = (S.o[Bullets] ? 1u : 0u) | (S.o[Fire] ? 2u : 0u) | (S.o[Blasts] ? 4u : 0u) | (S.o[Punches] ? 16u : 0u); if (proof || P.o[Bullets]) { me().u(proof).u(0).go(kProofs); P.o[Bullets] = proof != 0; }
    if (S.run > 1.01f) { Call().f(S.run).u(0).go(kRun); P.run = true; } else if (P.run) { Call().go(kRunBack); P.run = false; }
}
float hour_now(); void set_hour(float h); double g_hour_until = 0, g_hour_next = 0; // until when the start watches over the hour, and its next look
void hour_back() // once the map is there: the time of day from last time. The save and the map's own start set the clock too, now and then a little later, so it is looked after for ten seconds. The clock runs on from there, or stands
{
    if (!g_arrived || S.hour < 0 || g_hour_until < 0) { if (g_arrived) g_hour_until = -1; return; } const double t = now(); if (g_hour_until == 0) { g_hour_until = t + 10000; g_hour_next = 0; } if (t > g_hour_until) { g_hour_until = -1; return; }
    if (t < g_hour_next) return; g_hour_next = t + 1000; if (const float off = std::fabs(hour_now() - S.hour); std::min(off, 24 - off) > .25f) { set_hour(S.hour); log("[Sculptor] the time of day from last time: %.2f", S.hour); }
}
void clock_and_file() // always
{
    hour_back();
    if (S.stop != P.stop) { Call().u(S.stop).go(kStopClock); P.stop = S.stop; } if (g_settings_new && now() - g_settings_since > 800) write_settings();
}
float hour_now() { Call h, m; if (!h.go(kHours) || !m.go(kMinutes)) return 12; return std::clamp(static_cast<float>(static_cast<int32_t>(h.c.returns[0])) + static_cast<float>(static_cast<int32_t>(m.c.returns[0])) / 60, 0.f, 23.99f); }
void set_hour(float h) { const int m = std::clamp(static_cast<int>(std::lround(h * 60)), 0, 1439); Call().u(static_cast<uint64_t>(m / 60)).u(static_cast<uint64_t>(m % 60)).u(0).u(0).go(kSetClock); }
void keep_hour(float h) { S.hour = h; g_hour_until = -1; settings_changed(); set_hour(h); } // the user has picked it // in set_hour the last one, 1, would also tell the game that so much time has gone by: the radio then skips ahead
