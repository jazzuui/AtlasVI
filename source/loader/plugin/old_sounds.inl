// old_sounds.inl (part of atlasvi_loader.cpp): the old land's own sounds stay away on a bare map.
// The game's sound rules lay about eleven thousand "ambient zones" over the old land: boxes with a place and a size, from a shop's doorway to a strip along a motorway and
// regions many kilometres wide. Standing in one, the game plays what belongs there: far traffic, motors, sirens, voices, machines. The land is gone on a bare map, the boxes
// are not: a motor drones over an empty beach. So every one of them (old_sound_areas.hpp) is switched off with the game's own switch, AUDIO::SET_AMBIENT_ZONE_STATE(name,
// off, at once), a few hundred a frame, and once more after the arrival (the game's start-up scripts may have switched some on). The far police sirens the game mixes in by
// itself are switched off too (AUDIO::DISTANT_COP_CAR_SIRENS), again every few seconds. The two areas as big as the world stay: the sky's and the sea's own sounds.
// Nothing else is touched: a car, a weapon, a thing somebody puts on the map later sounds as always. The setting "old_sounds = on" keeps the old land's sounds.
namespace sounds {
inline bool g_keep = false;
inline void read(std::wstring_view t) { g_keep = t == L"on" || t == L"1" || t == L"yes"; }
uint64_t g_zone = 0, g_sirens = 0; std::atomic<uint32_t> g_switched{0};
// The old land's shore lines. The sound rules also hold 588 "shore lines" (kinds 8E, 8F and 90: 234, 91 and 263 of them), each a box with points along a pool or lake, a river
// or the sea's coast; inside a box the game plays water there: lapping, a stream, surf. The boxes stay where the old land was, so on a bare map water is heard on dry land.
// The game loads them once a start, image+0x1291AB0(sound world, list, part, late), from the list rule of kind 91. On a bare map that loader is given no list: it then makes
// nothing and only marks the loading as done (its own way for a part that has no list). Like the sound areas this is decided at the start and "old_sounds = on" keeps them.
constexpr uint64_t kShoreLoad = 0x01291AB0;
constexpr uint8_t kShoreLoadStart[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0x18, 0x01, 0x00, 0x00};
using ShoreLoad = void (*)(void*, void*, void*, uint8_t);
ShoreLoad g_shore_load = nullptr; std::atomic<uint32_t> g_shores_held{0}; bool g_shores = false; // g_shores: the hook is in
constexpr bool hold_shores(bool bare, bool keep, bool list) noexcept { return bare && !keep && list; }
void on_shore_load(void* world, void* list, void* part, uint8_t late)
{
    const bool hold = hold_shores(g_bare_map, g_keep, list != nullptr);
    if (hold) g_shores_held.fetch_add(1, std::memory_order_relaxed);
    g_shore_load(world, hold ? nullptr : list, part, late);
}
// How far one frame goes: from `next`, `many` more, never past `all`.
constexpr size_t step(size_t next, size_t many, size_t all) noexcept { return next >= all ? all : (all - next < many ? all : next + many); }
bool start(const vise_host_api_v1* host) noexcept
{
    if (host->size < offsetof(vise_host_api_v1, resolve_native_name) + sizeof(host->resolve_native_name) || !host->resolve_native_name || !host->invoke_native) return false;
    if (host->resolve_native_name(host->ctx, view("AUDIO::SET_AMBIENT_ZONE_STATE"), &g_zone) != VISE_OK) g_zone = 0;
    if (host->resolve_native_name(host->ctx, view("AUDIO::DISTANT_COP_CAR_SIRENS"), &g_sirens) != VISE_OK) g_sirens = 0;
    return g_zone != 0;
}
void tick(Plugin* p, double dt) noexcept // from the plugin's tick, every frame
{
    if (!g_bare_map || g_keep || !g_zone) return;
    static size_t next = 0; static int round = 0; static double clock = 0.0, sirens_at = 0.0; static bool told = false; clock += dt;
    bool figure = false; __try { figure = bare::at<void*>(bare::kPlayer) != nullptr; } __except (EXCEPTION_EXECUTE_HANDLER) {}
    if (!figure) return;                                             // the natives need a game that runs
    if (round == 1 && missions::g_arrived.load(std::memory_order_acquire)) { round = 2; next = 0; } // once more after the arrival
    if (g_sirens && clock >= sirens_at) { sirens_at = clock + 5.0; (void)missions::ask(p->host, g_sirens, {0}); }
    const size_t all = std::size(kAreas); if (next >= all) return;
    const size_t end = step(next, 300, all);
    for (; next < end; ++next) if (missions::ask(p->host, g_zone, {kAreas[next], 0, 1})) g_switched.fetch_add(1, std::memory_order_relaxed);
    if (next >= all) { if (round == 0) round = missions::g_arrived.load(std::memory_order_acquire) ? 2 : 1;
        if (!told) { told = true; log(p, VISE_LOG_INFO, "bare map: the old land's own sounds are switched off (%u sound areas%s); shore lines: %s (%u lists held back)", g_switched.load(std::memory_order_relaxed), g_sirens ? ", and the far sirens" : "",
            g_shores ? "not loaded" : "NOT HELD BACK", g_shores_held.load(std::memory_order_relaxed)); } }
}
} // namespace sounds
