// no_missions.inl (part of atlasvi_loader.cpp): the old land as it is, without its missions (the setting "missions = off"). The second half: their marks, and a start that waits.
// The game keeps every place where something can be done as a "content location": it has a type, and switches the script sets (active, hidden, not available, and a row of
// flags). The types form a tree, and every place where a mission begins is of one type or of a type under it; the game's own script sorts places by asking "is this place of
// that type". (Robberies, activities, things to find, shops and hideouts are of other types. The "special type" number does not tell: 1 is every place with a task.)
// A hidden place has no icon: none on the big map, none on the corner map, no mark in the world. So on such a map every place of the mission type is hidden with the game's own switch, right when the script touches it (it sets each one's flags while the save is read, and again
// whenever the story moves on), and the script cannot show it again. Places the script never touches in a game keep the state the save gave them: so the icons are looked
// over as well, a few hundred a second: the game tells for each icon which place it marks, and a mission's place that still has one is hidden then. Hiding alone does not stop a mission: walking to the spot still starts it, which is what the list of
// names is for (no_missions.hpp).
// The big map loses its "Story" row, the list of those places. The other rows stay.
//
// The same switches serve the setting "clean" on a bare map (a map of one's own that shall be empty for good): there EVERY place of the old land is hidden, from the first
// moment, except the player's own cars (the one kind that belongs to the player and not to the land). Together with bare_map.inl, which then holds every script of the old
// land back from the first moment as well instead of from the arrival on, nothing of the old land comes into being that would have to be put away afterwards.
namespace missions {
using bare::NativeCall;
constexpr uint64_t kSetFlag = 0x03CD8A00, kSetHidden = 0x03CD75F0, kSetActive = 0x03CD63A0, kIsOf = 0x03CD45C0, kKindOf = 0x03CD3380;
constexpr int32_t kOwnCar = 10; // the kind of place that is one of the player's own cars
constexpr uint32_t kMissionType = 0xBD255B9F; // the type every place where a mission begins is of
constexpr uint32_t kStoryRow = 0x4A49FFAF;
void (*g_set_flag)(NativeCall*) = nullptr; void (*g_set_hidden)(NativeCall*) = nullptr; void (*g_set_active)(NativeCall*) = nullptr; void (*g_roots)(NativeCall*) = nullptr; void (*g_is_of)(NativeCall*) = nullptr; void (*g_kind_of)(NativeCall*) = nullptr;
vise_handle_t g_hooks[5]{}; std::atomic<uint32_t> g_hidden{0}, g_rows{0}; std::atomic<bool> g_marks{false};
// is_of and hide ask the game's own natives, the way a script does: one thing with the arguments, where the answers go, and how many of each.
bool is_of(uint64_t place, uint32_t type) noexcept
{
    if (!g_is_of) return false;
    uint64_t a[2] = {place, type}, r[2] = {0, 0}; NativeCall c{a, r, 2, 1};
    __try { g_is_of(&c); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    return (r[0] & 0xFF) != 0;
}
int32_t kind_of(uint64_t place) noexcept
{
    if (!g_kind_of) return kOwnCar; // not known: nothing is touched
    uint64_t a[2] = {place, 0}, r[2] = {0, 0}; NativeCall c{a, r, 1, 1};
    __try { g_kind_of(&c); } __except (EXCEPTION_EXECUTE_HANDLER) { return kOwnCar; }
    return static_cast<int32_t>(r[0]);
}
bool to_hide(uint64_t place) noexcept { return g_clean ? kind_of(place) != kOwnCar : is_of(place, kMissionType); }
bool a_mission_place(const NativeCall* c) noexcept { return g_marks.load(std::memory_order_relaxed) && c && c->args && c->arg_count > 0 && to_hide(c->args[0]); }
void hide(uint64_t place) noexcept
{
    uint64_t a[2] = {place, 1}, r[2] = {0, 0}; NativeCall c{a, r, 2, 0};
    __try { g_set_hidden(&c); g_hidden.fetch_add(1, std::memory_order_relaxed); } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
void on_set_flag(NativeCall* c) noexcept { g_set_flag(c); if (a_mission_place(c)) hide(c->args[0]); }
void on_set_active(NativeCall* c) noexcept { g_set_active(c); if (a_mission_place(c)) hide(c->args[0]); }
void on_set_hidden(NativeCall* c) noexcept { if (c && c->arg_count > 1 && a_mission_place(c)) c->args[1] = 1; g_set_hidden(c); }
// A list of names for the script: +0x08 how many, +0x10 the size of one, +0x28 the first (as in bare_map.inl). One name is taken out, the ones behind it move up.
bool drop_row(uint8_t* list, uint32_t row) noexcept
{
    __try {
        uint32_t* const count = reinterpret_cast<uint32_t*>(list + 8); uint32_t* const first = reinterpret_cast<uint32_t*>(list + 0x28);
        if (bare::field<uint32_t>(list, 0x10) != 4 || *count > 64 || *count < 2) return false; // the last row is never taken: a list without rows stops the game
        for (uint32_t i = 0; i < *count; ++i) if (first[i] == row) { for (uint32_t k = i; k + 1 < *count; ++k) first[k] = first[k + 1]; --*count; return true; }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return false;
}
void on_roots(NativeCall* c) noexcept { g_roots(c); if (c && c->arg_count >= 0 && c->answers && c->answers[0] > 0x10000 && drop_row(reinterpret_cast<uint8_t*>(c->answers[0]), kStoryRow)) g_rows.fetch_add(1, std::memory_order_relaxed); }

// A start that waits. A save from the middle of the story's forced beginning wants its next mission the moment it is read: the game keeps its loading picture up until that
// mission is there, and a black picture after it. With the missions held back both would stay for ever. They are the game's own, asked for by its main script, and the game's
// own natives take them back: "the loading picture can go", and "this black picture is no longer asked for", by the name under which it was asked. Those names stand in a list:
// game+0xA9EC928 -> the lists of what scripts hold; +0x30 the black pictures {u32 groups, u32, the groups}; a group is 16 marks (below 0: free) and 16 x {u32 thread,
// u32 name, two pointers}. A native called through VISE runs as the main script, which is the one that asked.
// Only after a mission was held back, and only once the wait is plainly one: the loading picture 8 seconds with the player's figure there, the black picture 5 seconds.
// A black picture the game asks for and ends by itself (a door, a bed, a ride) is over long before that. On a clean map, where nothing of the old land comes at all and
// the figure stands over open sea until the map's script has moved it, it is 3 and 2 seconds.
constexpr uint64_t kHeld = 0x0A9EC928; constexpr double kWatch = 60.0;
size_t black_pictures(uint32_t* names, size_t room) noexcept
{
    size_t n = 0;
    __try {
        const uint8_t* const lists = bare::at<const uint8_t*>(kHeld); if (!lists) return 0;
        const uint32_t groups = bare::field<uint32_t>(lists, 0x30); const uint8_t* const first = bare::field<const uint8_t*>(lists, 0x38); if (!first || groups > 64) return 0;
        for (uint32_t g = 0; g < groups; ++g) for (int i = 0; i < 16; ++i) {
            const uint8_t* const group = first + size_t{g} * 0x190; if (static_cast<int8_t>(group[i]) < 0) continue;
            if (n < room) names[n++] = bare::field<uint32_t>(group, 16 + size_t(i) * 0x18 + 4);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
    return n;
}
struct Natives { uint64_t loading = 0, shut = 0, black = 0, revoke = 0, place_of = 0, is_of = 0, hide = 0, kind = 0, me = 0, hold = 0; bool known = false, marks = false; } g_natives;
bool ask(const vise_host_api_v1* host, uint64_t name, std::initializer_list<uint64_t> args, uint64_t* answer = nullptr) noexcept
{
    vise_native_ctx_v1 c{}; c.size = sizeof c; for (const uint64_t a : args) c.args[c.arg_count++] = a;
    if (!name || host->invoke_native(host->ctx, name, &c) != VISE_OK) return false;
    if (answer) *answer = c.returns[0]; return true;
}
bool learn_natives(const vise_host_api_v1* host) noexcept
{
    if (host->size < offsetof(vise_host_api_v1, resolve_native_name) + sizeof(host->resolve_native_name) || !host->resolve_native_name || !host->invoke_native) return false;
    const struct { const char* text; uint64_t* name; } all[4] = {{"DLC::GET_IS_LOADING_SCREEN_ACTIVE", &g_natives.loading}, {"SCRIPT::SHUTDOWN_LOADING_SCREEN", &g_natives.shut}, {"CAMERA::IS_SCREEN_FADED_OUT", &g_natives.black}, {"CAMERA::_REVOKE_SCREEN_FADE_OUT", &g_natives.revoke}};
    for (const auto& n : all) if (host->resolve_native_name(host->ctx, view(n.text), n.name) != VISE_OK || !*n.name) return false;
    g_natives.known = true;
    const struct { const char* text; uint64_t* name; } more[4] = {{"MISC::_FIND_BLIP_LOCATION_AND_INDEX", &g_natives.place_of}, {"MISC::_IS_OF_LOCATION_TYPE", &g_natives.is_of}, {"MISC::_SET_HIDDEN_CONTENT_LOCATION", &g_natives.hide}, {"MISC::_GET_SPECIAL_TYPE_OF_CONTENT_LOCATION", &g_natives.kind}};
    g_natives.marks = true; for (const auto& n : more) if (host->resolve_native_name(host->ctx, view(n.text), n.name) != VISE_OK || !*n.name) g_natives.marks = false;
    if (host->resolve_native_name(host->ctx, view("PLAYER::PLAYER_PED_ID"), &g_natives.me) != VISE_OK || host->resolve_native_name(host->ctx, view("ENTITY::FREEZE_ENTITY_POSITION"), &g_natives.hold) != VISE_OK) g_natives.me = g_natives.hold = 0;
    return g_natives.marks;
}
// What to do this second: 0 nothing, 1 let the loading picture go, 2 take the black pictures back. Kept apart from the game so it can be tried without one.
struct Wait { uint32_t loading_wait = 8, black_wait = 5, held_seen = 0, loading = 0, black = 0; double until = -1.0; };
int wait_step(Wait& w, double now, uint32_t held, bool figure, bool loading, bool black) noexcept
{
    if (held != w.held_seen) { w.held_seen = held; w.until = now + kWatch; }
    if (now > w.until) { w.loading = w.black = 0; return 0; }
    if (loading || black) w.until = std::max(w.until, now + 10.0); // a wait that has begun is seen through
    if (!figure) { w.loading = w.black = 0; return 0; }
    if (loading) { w.black = 0; return ++w.loading == w.loading_wait ? 1 : 0; }
    w.loading = 0;
    if (black) return ++w.black % w.black_wait == 0 ? 2 : 0; // and again after the same time, should the script ask anew
    w.black = 0; return 0;
}
// The icons, looked over: the pool of icons is game+0x7BC6828 {the icons, .., +0xC how many places, +0x28 a mark for each, +0x30 which bit says "in use"}, an icon is 0x150 bytes
// and has its number at +0x140 (place << 8 | the upper bits of its mark). `next` is where to go on; never more than there is room for.
size_t icon_numbers(uint32_t* numbers, size_t room, uint32_t& next) noexcept
{
    size_t n = 0;
    __try {
        const uint8_t* const pool = bare::at<const uint8_t*>(0x07BC6828); if (!pool || bare::field<uint32_t>(pool, 8) != 0x150) return 0;
        const uint8_t* const first = bare::field<const uint8_t*>(pool, 0); const uint32_t size = bare::field<uint32_t>(pool, 0xC), used = bare::field<uint32_t>(pool, 0x30); const uint32_t* const marks = bare::field<const uint32_t*>(pool, 0x28);
        if (!first || !marks || !size || size > 8192) return 0;
        for (uint32_t looked = 0; looked < size && n < room; ++looked) {
            const uint32_t i = next % size; next = (i + 1) % size; const uint32_t mark = marks[i]; if (used & ~mark) continue;
            const uint32_t number = i << 8 | (mark >> 24 & 0x7F); if (bare::field<uint32_t>(first + 0x150ull * i, 0x140) == number) numbers[n++] = number;
            if (next == 0) break; // once round at most
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
    return n;
}
uint32_t sweep_marks(const vise_host_api_v1* host, const uint32_t* numbers, size_t n) noexcept // how many places were hidden
{
    uint32_t hidden = 0;
    for (size_t i = 0; i < n; ++i) {
        uint64_t where = 0, yes = 0; if (!ask(host, g_natives.place_of, {numbers[i]}, &where)) continue;
        const uint32_t place = static_cast<uint32_t>(where); if (!place) continue;
        if (g_clean) { if (!ask(host, g_natives.kind, {place}, &yes) || static_cast<int32_t>(yes) == kOwnCar) continue; }
        else if (!ask(host, g_natives.is_of, {place, kMissionType}, &yes) || !(yes & 0xFF)) continue;
        if (ask(host, g_natives.hide, {place, 1})) ++hidden;
    }
    return hidden;
}
// The figure on a clean map. The save says where the player stands, and the game's own start-up scene, which would hold the figure there for its first seconds, never runs
// on a clean map. Where the save's house stood there is thin air: the figure fell, as far as 190 m, and the game woke it up at a hospital's place afterwards. So the figure
// is held still from the moment it is there until the map's script has taken it to the starting spot (it says so with "atlasvi:bare"), 90 seconds at the longest.
// What to do now: 0 nothing, 1 hold it, 2 let it go. Kept apart from the game so it can be tried without one.
struct Hold { int state = 0; double since = 0.0; }; // 0 not held yet, 1 held, 2 let go
int hold_step(Hold& h, double now, bool figure, bool arrived) noexcept
{
    if (h.state == 2) return 0;
    if (h.state == 0) { if (arrived) { h.state = 2; return 0; } if (!figure) return 0; h.state = 1; h.since = now; return 1; }
    if (arrived || now - h.since > 90.0) { h.state = 2; return 2; }
    return 1; // again: the game may let go of it by itself
}
bool hold_the_figure(const vise_host_api_v1* host, bool on) noexcept
{
    vise_native_ctx_v1 c{}; c.size = sizeof c;
    if (!g_natives.me || !g_natives.hold || host->invoke_native(host->ctx, g_natives.me, &c) != VISE_OK || c.return_count < 2 || !(c.returns[0] | c.returns[1])) return false;
    return ask(host, g_natives.hold, {c.returns[0], c.returns[1], on ? 1ull : 0ull});
}
std::atomic<uint32_t> g_figure_held{0};
void the_figure(Plugin* p, double dt) noexcept // every frame, until the figure is let go
{
    static Hold hold; static double clock = 0.0, next = 0.0; if (hold.state == 2) return; clock += dt;
    bool figure = false; __try { figure = bare::at<void*>(bare::kPlayer) != nullptr; } __except (EXCEPTION_EXECUTE_HANDLER) {}
    if (hold.state == 1 && clock < next && !g_arrived.load(std::memory_order_acquire)) return; next = clock + 0.5; // once held, twice a second is enough
    const int step = hold_step(hold, clock, figure, g_arrived.load(std::memory_order_acquire));
    if (step == 1) { if (hold_the_figure(p->host, true)) g_figure_held.fetch_add(1, std::memory_order_relaxed); else if (hold.state == 1 && !g_figure_held.load(std::memory_order_relaxed)) hold.state = 0; } // not there for the natives yet: try again
    if (step == 2) (void)hold_the_figure(p->host, false);
}
std::atomic<uint32_t> g_loading_ended{0}, g_black_ended{0};
void free_the_start(Plugin* p, double dt) noexcept // from the plugin's tick: there VISE can call natives
{
    static double clock = 0.0, next = 0.0; static Wait wait{g_clean ? 3u : 8u, g_clean ? 2u : 5u}; clock += dt; if (clock < next) return; next = clock + 1.0;
    if (g_natives.marks && g_marks.load(std::memory_order_relaxed)) { static uint32_t at_icon = 0; uint32_t numbers[400]; const size_t n = icon_numbers(numbers, 400, at_icon); if (const uint32_t h = sweep_marks(p->host, numbers, n)) g_hidden.fetch_add(h, std::memory_order_relaxed); }
    if (!g_natives.known || !g_held.load(std::memory_order_relaxed)) return;
    uint64_t loading = 0, black = 0; if (!ask(p->host, g_natives.loading, {}, &loading) || !ask(p->host, g_natives.black, {}, &black)) return;
    bool figure = false; __try { figure = bare::at<void*>(bare::kPlayer) != nullptr; } __except (EXCEPTION_EXECUTE_HANDLER) {}
    const int step = wait_step(wait, clock, g_held.load(std::memory_order_relaxed), figure, (loading & 0xFF) != 0, (black & 0xFF) != 0);
    if (step == 1 && ask(p->host, g_natives.shut, {})) g_loading_ended.fetch_add(1, std::memory_order_relaxed);
    if (step == 2) { uint32_t names[32]; const size_t n = black_pictures(names, 32); for (size_t i = 0; i < n; ++i) if (ask(p->host, g_natives.revoke, {names[i], 500, 0})) g_black_ended.fetch_add(1, std::memory_order_relaxed); }
}

// The save's story. Both kinds of map are best used with a save with the story finished (100 %). A save does not tell how far its story is: the file is scrambled. The running game
// does: its main script hands the numbers to STATS::_STATS_UPDATE_COMPLETION_PERCENTAGE (category, per cent), about 25 seconds after the start (before the arrival on a map
// of one's own) and every 30 seconds from then on, on a clean map too. So the native is listened to at its own place. Nothing is decided here: the number is written into
// the log, sent as the event "atlasvi:story" ({"percent":N}) and, when the setting "story_note" names a file, written there ("story=N"), each time it is another one. Whoever
// started the game may read it. Another mod that listens at the same native cannot be beside this: then it is said once.
constexpr uint64_t kPercent = 0x04464B90;
void (*g_percent)(NativeCall*) = nullptr; std::atomic<uint32_t> g_story_bits{0}, g_story_told{0};
void on_percent(NativeCall* c) noexcept
{
    __try { float v = 0.0f; if (c && story_of(c->args, c->arg_count, v)) { uint32_t bits; std::memcpy(&bits, &v, 4); g_story_bits.store(bits, std::memory_order_relaxed); g_story_told.fetch_add(1, std::memory_order_release); } } __except (EXCEPTION_EXECUTE_HANDLER) {}
    g_percent(c);
}
bool note_story(const wchar_t* path, float percent) noexcept
{
    if (!path || !path[0]) return false;
    char t[48]; const int n = std::snprintf(t, sizeof t, "story=%.2f\r\n", static_cast<double>(percent)); if (n <= 0) return false;
    const HANDLE h = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr); if (h == INVALID_HANDLE_VALUE) return false;
    DWORD wrote = 0; const bool ok = WriteFile(h, t, static_cast<DWORD>(n), &wrote, nullptr) && wrote == static_cast<DWORD>(n); CloseHandle(h); return ok;
}
void tell_story(Plugin* p) noexcept // from the plugin's tick
{
    static uint32_t seen = 0, last_bits = 0xFFFFFFFF; const uint32_t told = g_story_told.load(std::memory_order_acquire); if (told == seen) return; seen = told;
    const uint32_t bits = g_story_bits.load(std::memory_order_relaxed); if (bits == last_bits) return; last_bits = bits; float percent; std::memcpy(&percent, &bits, 4);
    const bool noted = note_story(g_story_note, percent);
    log(p, VISE_LOG_INFO, "%s: the save's story stands at %.2f %%%s", g_clean ? "clean map" : "no missions", static_cast<double>(percent), noted ? " (written into the note)" : g_story_note[0] ? " (THE NOTE COULD NOT BE WRITTEN)" : "");
    char t[48]; const int n = std::snprintf(t, sizeof t, "{\"percent\":%.2f}", static_cast<double>(percent));
    if (n > 0 && p->host->emit_event) (void)p->host->emit_event(p->host->ctx, view("atlasvi:story"), {t, static_cast<size_t>(n)}, VISE_EVENT_EMIT_DEFERRED | VISE_EVENT_EMIT_EXCLUDE_SELF);
}

// "The player is playing." The game's own start-up ends by saying so (PLAYER::_SET_PLAYER_STATE_PLAYING, after it has placed the figure); on a clean map its start-up scripts
// never run, so nobody says it, and the figure stays in the state of the loading. Seen in the game: the phone then opens in name only (its hints show, its page is there),
// but the figure does not take it out and nothing is drawn; told "playing", it is taken out and drawn as always. So the Loader says it, once the map's script has taken the
// figure to the starting spot, and once more a little later (the game's waiting start may still write its own state in between). True or false: time to say it now.
struct Playing { int said = 0; double since = -1.0; };
bool playing_step(Playing& s, double now, bool arrived) noexcept
{
    if (!arrived || s.said >= 2) return false;
    if (s.since < 0.0) s.since = now;
    if (now - s.since < (s.said ? 8.0 : 1.0)) return false;
    ++s.said; s.since = now; return true;
}
uint64_t g_playing_native = 0; std::atomic<uint32_t> g_playing_said{0};
void say_playing(Plugin* p, double dt) noexcept // from the plugin's tick, on a clean map
{
    static Playing s; static double clock = 0.0; clock += dt;
    if (g_playing_native && playing_step(s, clock, g_arrived.load(std::memory_order_acquire)) && ask(p->host, g_playing_native, {})) g_playing_said.fetch_add(1, std::memory_order_relaxed);
}

// with_starts: the hook on the starts by name is not in yet (a bare map has put it in already; there everything of the old land is held back anyway)
bool start(Plugin* p, const vise_host_api_v1* host, bool with_starts, bool with_rows)
{
    bool all = true; bare::g_base = p->base;
    if (with_starts && !bare::hook_starts(host)) { all = false; log(p, VISE_LOG_WARN, "no missions: THE MISSIONS CANNOT BE HELD BACK"); }
    const struct { uint64_t at; void* detour; void** original; } marks[3] = {
        {kSetHidden, reinterpret_cast<void*>(&on_set_hidden), reinterpret_cast<void**>(&g_set_hidden)},
        {kSetFlag, reinterpret_cast<void*>(&on_set_flag), reinterpret_cast<void**>(&g_set_flag)},
        {kSetActive, reinterpret_cast<void*>(&on_set_active), reinterpret_cast<void**>(&g_set_active)}};
    g_is_of = reinterpret_cast<void (*)(NativeCall*)>(p->base + kIsOf); g_kind_of = reinterpret_cast<void (*)(NativeCall*)>(p->base + kKindOf); bool in = true; // type and kind are only asked for, at the natives' own places
    for (int i = 0; i < 3 && in; ++i) { vise_hook_desc_v1 d{}; d.size = sizeof d; d.target_rva = marks[i].at; d.detour = marks[i].detour; d.original = marks[i].original; d.expected = bare::kNativeStart; d.expected_len = sizeof bare::kNativeStart; in = hook::set(host, kName, d, &g_hooks[i]); }
    if (in) g_marks.store(true, std::memory_order_relaxed); else { all = false; g_is_of = nullptr; g_kind_of = nullptr; log(p, VISE_LOG_WARN, "no missions: THE MARKS OF THE MISSIONS STAY ON THE MAP"); }
    if (with_rows) { vise_hook_desc_v1 d{}; d.size = sizeof d; d.target_rva = bare::kRoots; d.detour = reinterpret_cast<void*>(&on_roots); d.original = reinterpret_cast<void**>(&g_roots); d.expected = bare::kNativeStart; d.expected_len = sizeof bare::kNativeStart;
        if (!hook::set(host, kName, d, &g_hooks[3])) { all = false; log(p, VISE_LOG_WARN, "no missions: THE BIG MAP KEEPS ITS STORY ROW"); } }
    { vise_hook_desc_v1 d{}; d.size = sizeof d; d.target_rva = kPercent; d.detour = reinterpret_cast<void*>(&on_percent); d.original = reinterpret_cast<void**>(&g_percent); d.expected = bare::kNativeStart; d.expected_len = sizeof bare::kNativeStart;
        if (!hook::set(host, kName, d, &g_hooks[4])) log(p, VISE_LOG_WARN, "%s: HOW FAR THE SAVE'S STORY IS CANNOT BE READ HERE (another mod listens at the same place)", g_clean ? "clean map" : "no missions"); } // not counted as a failure: the map works without it
    if (g_clean && host->resolve_native_name && host->resolve_native_name(host->ctx, view("PLAYER::_SET_PLAYER_STATE_PLAYING"), &g_playing_native) != VISE_OK) g_playing_native = 0;
    if (g_clean && !g_playing_native) log(p, VISE_LOG_WARN, "clean map: THE GAME CANNOT BE TOLD THAT THE PLAYER IS PLAYING: the phone will not show");
    if (!learn_natives(host)) { all = false; log(p, VISE_LOG_WARN, g_natives.known ? "no missions: A MISSION'S PLACE THAT THE SCRIPT NEVER TOUCHES KEEPS ITS MARK" : "no missions: A SAVE THAT WAITS FOR A MISSION AT ITS START STAYS BEHIND THE LOADING PICTURE"); }
    return all;
}
// From the plugin's tick, every frame: the start that waits (once a second), and now and then what was done so far, each said once.
void tick(Plugin* p, double dt) noexcept
{
    if (!g_off && !g_clean) return;
    if (g_clean) the_figure(p, dt);
    if (g_clean) say_playing(p, dt);
    free_the_start(p, dt);
    tell_story(p);
    static double since = 0.0; since += dt; if (since < 2.0) return; since = 0.0;
    static bool held = false, hidden = false, rows = false, loading = false, black = false, figure = false;
    static bool playing = false; if (!playing && g_playing_said.load(std::memory_order_relaxed)) { playing = true; log(p, VISE_LOG_INFO, "clean map: the game is told that the player is playing (its own start-up never gets that far): the phone can be taken out"); }
    static bool scene = false; if (!scene && g_scene_let_in.load(std::memory_order_relaxed)) { scene = true; log(p, VISE_LOG_INFO, "clean map: the game's own scene after loading is let in, so the phone is there at once; nothing else of the old land starts"); }
    if (!figure && g_figure_held.load(std::memory_order_relaxed)) { figure = true; log(p, VISE_LOG_INFO, "clean map: the player's figure is held still until the map's script has taken it to the starting spot"); }
    const char* const who = g_clean ? "clean map" : "no missions";
    if (!held && g_held.load(std::memory_order_relaxed)) { held = true; log(p, VISE_LOG_INFO, g_clean ? "clean map: the first script of the old land that the game wanted to start was held back (and every one will be)" : "no missions: the first mission the game wanted to start was held back (and every one will be)"); }
    if (!hidden && g_hidden.load(std::memory_order_relaxed)) { hidden = true; log(p, VISE_LOG_INFO, g_clean ? "clean map: the places of the old land are hidden as the game makes them known, none gets an icon" : "no missions: the places where missions begin are hidden, no marks of theirs on the maps or in the world"); }
    if (!rows && g_rows.load(std::memory_order_relaxed)) { rows = true; log(p, VISE_LOG_INFO, "no missions: the big map has no story row"); }
    if (!loading && g_loading_ended.load(std::memory_order_relaxed)) { loading = true; log(p, VISE_LOG_INFO, "%s: the game kept its loading picture up for something that does not come: the picture was let go", who); }
    if (!black && g_black_ended.load(std::memory_order_relaxed)) { black = true; log(p, VISE_LOG_INFO, "%s: the game stayed black for something that does not come: the black picture was taken back", who); }
}
} // namespace missions
