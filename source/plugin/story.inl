// story.inl: the settings' pages that reach into the story itself: money, how Jason and Lucia get along, and who is played. Only on the borrowed copy of the save that the start script made for this one game; never on the real one

constexpr uint64_t kCashAdd = 0x5649534543415331, kLove = 0x90E741FD01D39097, kLoveTier = 0x1042FF45EADB37E1, kLoveLocked = 0x7FDE211BF54D8DD8, kLoveSet = 0xE511D254B392363D, kLoveLow = 0x2A5FB5EBF1CD7145, kLoveHigh = 0xB73A05ABFF4ED420, kLoveLowBack = 0x415CCE4D7FD22084, kLoveHighBack = 0x1801667A89FC9FD1,
    kWho = 0x6BB683FC651CCE47, kPartner = 0xD619914E19AA62DD, kPartnerPed = 0xDA47D31E9BE29968, kBecome = 0x0AB768C90340657C, kReady = 0x317FC19343F91A7B, kSwapping = 0xDDDB538E4C474272, kExists = 0xD1F0E9882BD42914, kPersonReady = 0xCD0642905E055F22, kPerson = 0xCFF4391AEED220A9, kPersonPed = 0x9351E011CE38F58E, kFacing = 0x91D0AAF83DCF226A;
constexpr uint32_t kPlaceOf[3] = {0x96F2DE61, 0xA1768710, 0x545AA73A}, kJason = 0x072B3FF4, kLucia = 0xD058819F; // wallet, stash, bank
struct { int64_t cash[3]{-1, -1, -1}; int to = 0; float love = -1; uint32_t tier = 0; bool locked = false; int want = 50; bool touched = false; uint32_t who = 0; double read = 0; int armed = 0; double armed_until = 0; uint32_t swap = 0; int waits = 0; uint64_t other[2]{}; double since = 0; } T;
bool borrowed() { char t[8]{}; return GetEnvironmentVariableA("ATLASVI_BORROWED", t, sizeof t) == 1 && t[0] == '1'; }
bool may_story() { if (borrowed()) return true; say("Only in a game that AtlasVI has started: your real save stays as it is", kRed, 5); return false; }
uint32_t number(uint64_t hash, Call c = {}) { return c.go(hash) ? static_cast<uint32_t>(c.c.returns[0]) : 0; }
void read_story(bool now_ = false)
{
    if (!now_ && now() - T.read < 500) return; T.read = now(); for (int64_t& c : T.cash) c = -1; T.love = -1; T.who = 0; if (!know_me()) return;
    for (int i = 0; i < 3; ++i) { Call c; c.u(kPlaceOf[i]).u(0); if (c.go(kCashAdd)) T.cash[i] = static_cast<int64_t>(c.c.returns[0]); } // adding nothing tells what is there; the game's own "quantity in pathset" gave the limits instead (seen in a test game)
    Call l; if (l.go(kLove) && std::isfinite(l.out(0))) { T.love = std::clamp(l.out(0), 0.f, 100.f); if (!T.touched) T.want = static_cast<int>(std::lround(T.love / 5)) * 5; } T.tier = number(kLoveTier); T.locked = yes(kLoveLocked, {}); T.who = number(kWho, Call().u(0));
}
std::string dollars(int64_t v) { if (v < 0) return "?"; std::string s = std::to_string(v); for (int i = static_cast<int>(s.size()) - 3; i > 0; i -= 3) s.insert(static_cast<size_t>(i), ","); return "$" + s; }
bool sure(int id) { if (T.armed == id && now() < T.armed_until) { T.armed = 0; return true; } T.armed = id; T.armed_until = now() + 4000; return false; } // the second press counts
bool waits_for(int id) { return T.armed == id && now() < T.armed_until; }
void give_cash(int64_t amount) // the wallet holds a million at most: more than that and the game's own phone bank gets into trouble (as in VISE's menu)
{
    read_story(true); const int64_t have = T.cash[T.to], most = T.to == 0 ? 1000000 : 999999999; if (have < 0) { say("The money can't be read right now", kRed, 4); return; }
    const int64_t safe = std::min(have, most), change_ = std::clamp(amount, -safe, most - safe) + safe - have; if (!change_) { say(amount > 0 ? "It is full" : "It is empty", kDim); return; }
    Call c; c.u(kPlaceOf[T.to]).u(static_cast<uint64_t>(change_)); if (c.go(kCashAdd) && static_cast<int64_t>(c.c.returns[0]) >= 0) say(std::string(T.to ? "Stash: " : "Wallet: ") + dollars(static_cast<int64_t>(c.c.returns[0])), kAccent); else say("The game did not take it", kRed, 4); read_story(true);
}
void set_love()
{
    const uint64_t v = static_cast<uint64_t>(std::clamp(T.want, 0, 100)); Call().u(0).go(kLoveLow); Call().u(100).go(kLoveHigh); Call().u(v).u(0).go(kLoveSet); Call().go(kLoveLowBack); Call().go(kLoveHighBack); T.touched = false; read_story(true); // the limits are opened first, else the game pulls it back
    say(std::fabs(T.love - static_cast<float>(v)) < 3 ? "Done" : "The game kept its own value", std::fabs(T.love - static_cast<float>(v)) < 3 ? kAccent : kRed, 4);
}
Call other() { Call c; c.u(T.other[0]).u(T.other[1]); return c; }
void swap_tick() // after the editor has closed: fetch the other one, a few pictures later become them. Never both at once: the game crashes then
{
    if (!T.swap || P.landing || g_open) return; const auto stop = [](const char* t) { log("[Sculptor] change of character: %s", t); T.swap = 0; T.waits = 0; }; if (!know_me() || P.flying) { if (now() - T.since > 15000) stop("not possible now"); return; }
    if (T.waits == 0) {
        if (yes(kSwapping, {})) { if (now() - T.since > 15000) stop("the game is changing already"); return; } if (number(kWho, Call().u(0)) == T.swap) { stop("it is them already"); return; }
        T.other[0] = T.other[1] = 0; if (number(kPartner) == T.swap) { Call c; if (c.go(kPartnerPed)) { T.other[0] = c.c.returns[0]; T.other[1] = c.c.returns[1]; } }
        if (!(T.other[0] | T.other[1]) && yes(kPersonReady, Call().u(T.swap))) { Call c; c.u(T.swap); if (c.go(kPerson)) { Call p; p.u(c.c.returns[0]).u(c.c.returns[1]); if (p.go(kPersonPed)) { T.other[0] = p.c.returns[0]; T.other[1] = p.c.returns[1]; } } }
        if (!(T.other[0] | T.other[1]) || !yes(kExists, other())) { stop("THE OTHER ONE IS NOT AROUND"); return; } if (!yes(kReady, other())) { stop("the other one is not ready"); return; }
        float a[3]; where_am_i(a); Call h = me(); const float turn = h.go(kFacing) ? h.out(0) : 0; other().u(0).go(kFreeze); other().u(1).u(1).u(0).go(kSolid); other().v(a[0], a[1], a[2] + .05f).u(0).u(0).u(0).f(0).go(kPlace); other().f(turn).go(kHeading); T.waits = 1; return;
    }
    if (++T.waits < 6) return; Call c; c.u(0).u(T.other[0]).u(T.other[1]).u(0).u(0).u(0); stop(yes(kBecome, c) ? "done" : "the game said no");
}

// The game's story goes on where the save stands, also on a map of one's own: the opening film of a new game, or a mission whose places are not there (seen: people sitting over the open sea, and a black picture for good).
// In a quiet game only the main script is left once the character has arrived. So on a map that began as open sea every other one is ended: soon when it is in the way (a film, a black picture, the character taken elsewhere),
// else after ten seconds; those of the loading end by themselves. On any other map only the two of the story's beginning. Then the character stands at the starting spot again. All this happens in the borrowed copy of the
// save only: the story itself stays where it is
constexpr uint64_t kFirstScript = 0x232797B2C6C7D147, kNextScript = 0x817C8283C31C04E9, kScriptName = 0xCA4D7C2F8DB34762, kEndScript = 0xBF15E5AD7812AD51, kOwnView = 0xB7CB1BED799F158E, kBlack = 0x20D007B80AB8D37F, kNoTasks = 0x834CDF67555CB075, kViewBack = 0x95941094E5DD8264, kGroundAt = 0x9CE61954D5D63565, kNoBlack = 0x4CEEDCC24AA10604, kAlive = 0x27059BE8B91651C9, kAsked = 0xA9EC928;
constexpr uint32_t kMainScript = 0x5B5EEFFE, kNoScript = 0xB407AF85 /* a free place */, kFilm = 0xF024C932 /* the opening film */, kFirstMission = 0xB5DDD565, kLoading[] = {0x2F44071A, 0x2FC90815, 0x33CD097C, 0x9055121A, 0x9866AF61, 0x4F0275F5, 0xCBC14F15, 0x889F3695};
struct Running { uint32_t id, name; bool operator==(const Running& o) const { return id == o.id && name == o.name; } };
struct { std::vector<Running> list; float start[3]{}; bool looked = false, film = false; double next = 0, bad = 0, back = 0, died = -1e12, lift = 0, dark = 0; int ended = 0, lit = 0, told = 0; } Y;
std::atomic<double> g_bare_at{0}; std::atomic<bool> g_bare_map{false}; vise_handle_t g_bare_event{}; // when the map's script took the character to the starting spot: event "atlasvi:bare"
void VISE_CALL bare_came(void*, vise_str_view_t, vise_str_view_t) { double none = 0; if (g_bare_at.compare_exchange_strong(none, now())) g_bare_map = true; }
bool begins(uint32_t name) { return name == kFilm || name == kFirstMission; }
bool to_end(const Running& q) { return begins(q.name) || (g_bare_map && std::find(std::begin(kLoading), std::end(kLoading), q.name) == std::end(kLoading)); }
bool story_left() { return std::any_of(Y.list.begin(), Y.list.end(), to_end); }
std::vector<Running> story_scripts() { std::vector<Running> o; Call().go(kFirstScript); for (int i = 0; i < 300; ++i) { const uint32_t id = number(kNextScript); if (!id) break; const uint32_t n = number(kScriptName, Call().u(id)); if (n && n != kMainScript && n != kNoScript) o.push_back({id, n}); } return o; }
bool story_busy() // the editor stays shut for this little while. Nearly always there is nothing, and it opens at once
{
    if (g_bare_at <= 0) { g_bare_at = now() - 3000; return true; } const double t = now() - g_bare_at; return t < 30000 && (Y.back > 0 || (Y.ended && P.landing) || (Y.looked ? story_left() : t < 5000));
}
void story_back()
{
    float c[3], g[3]; std::memcpy(c, Y.start, 12); if (height(c[0], c[1]) > 1 && good_place(c[0], c[1], g)) { std::memcpy(c, g, 12); c[2] += 1.05f; } else Y.lift = now() + 20000;
    me().u(1).u(1).go(kNoTasks); P.thread = thread_now(); me().u(1).go(kFreeze); std::memcpy(P.home, c, 12); std::memcpy(P.to, c, 12); place_me(c); Call().v(c[0], c[1], c[2]).v(0, 0, 0).go(kFocus); Call().go(kViewBack); see_me(false); P.landing = true; P.since = now();
    if (Y.film) { Y.film = false; set_hour(S.hour >= 0 ? S.hour : 10); } log("[Sculptor] the story is over here: the character goes to the starting spot, %.1f %.1f %.1f", c[0], c[1], c[2]); // the film plays at three in the night
}
void story_lift() // solid ground that the plan does not know: up on top of it
{
    if (now() > Y.lift) return; float a[3]; where_am_i(a); alignas(16) float z[4]{}, up[4]{}; Call c; c.v(a[0], a[1], 1000).u(reinterpret_cast<uint64_t>(z)).u(reinterpret_cast<uint64_t>(up)); if (!c.go(kGroundAt) || !(c.c.returns[0] & 0xFF) || !(z[0] > 1 && z[0] < 990) || a[2] > z[0] - .3f) return;
    Y.lift = 0; me().v(a[0], a[1], z[0] + 1.05f).u(0).u(0).u(0).f(0).go(kPlace); log("[Sculptor] there is ground at the starting spot, up to %.1f m", z[0]);
}
int take_black_back() // a black picture is there as long as one of the game's scripts asks for it, and only that one can take it back. The main script asks for it when somebody skips the film, and then waits for a mission that does not come here
{
    struct Place { uint32_t thread, id; uint64_t body, count; }; struct Group { int8_t mark[16]; Place at[16]; }; static_assert(sizeof(Group) == 0x190); struct { uint32_t groups, used; uint64_t at; } t{}; uint64_t list = 0; std::vector<uint32_t> ids; // a table: the mark is below 0 where a place is empty
    if (!g_base || !careful(&list, reinterpret_cast<const void*>(g_base + kAsked), 8) || !list || !careful(&t, reinterpret_cast<const void*>(list + 3 * 16), 16) || !t.at || !t.groups || t.groups > 1024) return 0;
    const uint32_t mine = static_cast<uint32_t>(thread_now()); for (uint32_t g = 0; g < t.groups; ++g) {
        Group q; const uint64_t from = t.at + g * sizeof q; if (!careful(&q, reinterpret_cast<const void*>(from), sizeof q)) return 0;
        for (int i = 0; i < 16; ++i) if (const Place& p = q.at[i]; q.mark[i] >= 0 && p.body && p.thread) {
            if (p.thread != mine) { if (number(kScriptName, Call().u(p.thread)) != kMainScript && yes(kAlive, Call().u(p.thread))) continue; if (!careful(reinterpret_cast<void*>(from + offsetof(Group, at) + static_cast<size_t>(i) * sizeof p), &mine, 4)) continue; } // of a script that is gone: ours now
            ids.push_back(p.id); } }
    for (const uint32_t id : ids) Call().u(id).u(500).u(0).go(kNoBlack); return static_cast<int>(ids.size());
}
void story_tick()
{
    if (Y.back > 0) { if (now() >= Y.back && know_me()) { Y.back = 0; story_back(); } return; }
    const double at = g_bare_at, t = now() - at; if (at <= 0 || t > 60000 || now() < Y.next || !g_isle.ok || g_open || P.landing || P.along || P.flying || !borrowed() || !know_me()) return; Y.next = now() + 250;
    if (!Y.looked) { Y.looked = true; if (!map_spot(Y.start)) where_am_i(Y.start); } story_lift(); std::vector<Running> r = story_scripts();
    if (r != Y.list) { std::string s; char w[40]; for (const Running& q : r) { std::snprintf(w, sizeof w, " %u:%08X", q.id, q.name); s += w; } if (++Y.told <= 12) log("[Sculptor] scripts besides the main one, %.1f s after the arrival began:%s", t / 1000, s.empty() ? " none" : s.c_str()); Y.list = std::move(r); for (const Running& q : Y.list) Y.film |= q.name == kFilm; }
    if (yes(kDead, me())) Y.died = now(); if (now() - Y.died < 30000) { Y.bad = Y.dark = 0; return; } // after dying the picture is black for a while, and that is right
    float a[3]; where_am_i(a); const bool away = !g_arrived && std::hypot(a[0] - Y.start[0], a[1] - Y.start[1]) > 500, film = !yes(kOwnView, Call()), black = yes(kBlack, Call()); if (!black) Y.dark = 0; else if (Y.dark <= 0) Y.dark = now();
    if (black && (g_bare_map ? Y.list.empty() : Y.ended > 0) && now() - Y.dark > (Y.ended ? 800 : 2500) && Y.lit < 8) { ++Y.lit; Y.dark = 0; const int n = take_black_back(); log("[Sculptor] the picture was black for good: %d requests for it taken back", n); if (n) Y.film = true; /* the film of the beginning, skipped */ if (n || away) Y.back = now() + 400; return; }
    if (!story_left()) { Y.bad = 0; return; } if (!(away || film || black)) Y.bad = 0; else if (Y.bad <= 0) Y.bad = now();
    const bool soon = t > 3000 && Y.bad > 0 && now() - Y.bad > 1000; int n = 0;
    for (const Running& q : Y.list) if (to_end(q) && (soon || t > 10000 || (begins(q.name) && t > 3000)) && q.id != thread_now() && Y.ended < 20) { Call().u(q.id).go(kEndScript); ++n; ++Y.ended; log("[Sculptor] a script of the story is ended: %08X (%s)", q.name, film ? "a film is running" : black ? "the picture is black" : away ? "it took the character away" : "it has no place here"); }
    if (n) { Y.bad = 0; Y.back = now() + 400; }
}
