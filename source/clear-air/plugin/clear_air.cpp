// ClearAir: on a map of one's own, two leftovers of the old land never show: the pink smoke that marks places of the story, and the black flies of the swamps.
// The game asks one small function under which name an effect shall really start (0 = not at all). For these two names the answer is 0; everything else goes its usual way.
// The game's own switch for the litter and leaves of the old areas is held as well.
// When: always on a map of one's own (ATLASVI_LOADER_BARE_MAP is 1 or 2, as for AtlasVI Loader). In an ordinary game nothing is touched, for the story needs its smoke. Whoever changes the
// world while the game runs says so with "clearair:set" {"on":true}, and {"on":false} on the way back: then everything is as before.
// The cars of the save: see own_car.hpp.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string_view>
#include "vise.h"
#include "hook.hpp"
#include "own_car.hpp"

namespace {
constexpr uint32_t joaat(const char* s)
{
    uint32_t h = 0;
    for (; *s; ++s) { h += static_cast<uint8_t>(*s); h += h << 10; h ^= h >> 6; }
    h += h << 3; h ^= h >> 11; return h + (h << 15);
}
struct Old { uint32_t name; const char* words; std::atomic<uint32_t> count; };
Old g_old[] = {{joaat("scr_cont_deal_tip_sll_smoke"), "pink smoke", 0}, {joaat("region_swamp_flies"), "flies", 0}};
constexpr uint64_t kPlace = 0x02983D10;      // the function, in version 1.0.2.1 of the game
constexpr uint8_t kStart[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x8B, 0x05};

const vise_host_api_v1* g_host = nullptr;
vise_handle_t g_hook{}, g_tick{};
vise_handle_t g_set{};
bool g_hooked = false, g_ticking = false, g_set_on = false;
std::atomic<bool> g_on{false}; // the old things are held back
uint64_t g_region = 0, g_clear = 0;
double g_next = 0.0;
int g_failed = 0;
void (*g_name_for)(uint32_t*, uint32_t) = nullptr;

void say(vise_log_level_t level, const char* text) { g_host->log(g_host->ctx, level, {text, std::strlen(text)}); }

// called from several threads of the game at once: nothing here waits or writes a log
void on_name(uint32_t* out, uint32_t name) noexcept
{
    if (g_on.load(std::memory_order_relaxed)) for (Old& o : g_old)
        if (o.name == name) { *out = 0; o.count.fetch_add(1, std::memory_order_relaxed); return; }
    g_name_for(out, name);
}

bool ask(uint64_t name, std::initializer_list<uint64_t> args)
{
    vise_native_ctx_v1 c{};
    c.size = sizeof c;
    for (const uint64_t a : args) c.args[c.arg_count++] = a;
    return g_host->invoke_native(g_host->ctx, name, &c) == VISE_OK;
}
uint64_t bits(float f) { uint32_t u; std::memcpy(&u, &f, 4); return u; }

void VISE_CALL tick(void*, double dt)
{
    own_car::tick(g_on.load(std::memory_order_relaxed), dt);
    static bool told[2] = {}, was = false;
    static int seconds = 0;
    g_next -= dt;
    if (g_next > 0.0) return;
    g_next = 1.0;
    for (int i = 0; i < 2; ++i)
        if (!told[i] && g_old[i].count.load(std::memory_order_relaxed)) {
            told[i] = true;
            char t[96]; std::snprintf(t, sizeof t, "ClearAir: the first %s was held back", g_old[i].words); say(VISE_LOG_INFO, t);
        }
    const bool on = g_on.load(std::memory_order_relaxed);
    if (on != was) {
        was = on; seconds = 0; g_failed = 0;
        say(VISE_LOG_INFO, on ? "ClearAir: on" : "ClearAir: off, the old land has its smoke and flies again");
        if (!on && g_region) (void)ask(g_region, {0});
    }
    if (!on) return;
    ++seconds;
    // what rose before the change has to be taken away, wherever it is; some of it is still on its way
    if (g_clear && (seconds == 1 || seconds == 3 || seconds == 8 || seconds == 20)) (void)ask(g_clear, {bits(0.f), bits(0.f), bits(0.f), bits(40000.f)});
    if (!g_region || g_failed >= 30) return;
    if (ask(g_region, {1})) g_failed = 0; // true: switched off
    else if (++g_failed == 30) say(VISE_LOG_WARN, "ClearAir: the switch for litter and leaves does not answer");
}

bool has(vise_str_view_t text, std::string_view word) { return text.data && std::string_view(text.data, text.len).find(word) != std::string_view::npos; }
void VISE_CALL on_set(void*, vise_str_view_t, vise_str_view_t text)
{
    if (has(text, "true")) g_on = true;
    else if (has(text, "false")) g_on = false;
}
}

VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info)
{
    if (!host || !info || host->abi_major != VISE_ABI_MAJOR || host->size < offsetof(vise_host_api_v1, unregister_hook) + sizeof(host->unregister_hook)) return VISE_ERR_ABI_MISMATCH;
    static constexpr char n[] = "ClearAir", v[] = "1.7.3", a[] = "AtlasVI";
    info->size = sizeof(*info); info->abi_major = VISE_ABI_MAJOR; info->abi_minor = 0;
    info->name = {n, sizeof n - 1}; info->version = {v, sizeof v - 1}; info->author = {a, sizeof a - 1};
    g_host = host;
    wchar_t bare[8]{};
    const DWORD len = GetEnvironmentVariableW(L"ATLASVI_LOADER_BARE_MAP", bare, 8);
    const bool own_door = len == 1 && (bare[0] == L'1' || bare[0] == L'2');
    g_on = own_door;
    vise_hook_desc_v1 d{};
    d.size = sizeof d; d.target_rva = kPlace; d.detour = reinterpret_cast<void*>(&on_name); d.original = reinterpret_cast<void**>(&g_name_for);
    d.expected = kStart; d.expected_len = sizeof kStart;
    g_hooked = hook::set(host, "ClearAir", d, &g_hook);
    own_car::begin(host);
    static constexpr char region[] = "GRAPHICS::DISABLE_REGION_VFX";
    if (!host->resolve_native_name || !host->invoke_native || host->resolve_native_name(host->ctx, {region, sizeof region - 1}, &g_region) != VISE_OK) g_region = 0;
    static constexpr char clear[] = "GRAPHICS::REMOVE_PARTICLE_FX_IN_RANGE";
    if (!g_region || host->resolve_native_name(host->ctx, {clear, sizeof clear - 1}, &g_clear) != VISE_OK) g_clear = 0;
    g_ticking = host->register_tick && host->register_tick(host->ctx, &tick, nullptr, &g_tick) == VISE_OK;
    if (!own_door && host->subscribe_event) { // on a map with its own door it always stays on
        static constexpr char set[] = "clearair:set";
        g_set_on = host->subscribe_event(host->ctx, {set, sizeof set - 1}, &on_set, nullptr, &g_set) == VISE_OK;
    }
    if (!g_hooked) say(VISE_LOG_WARN, "ClearAir: this game is another version than 1.0.2.1, or another plugin sits there: pink smoke and flies may show");
    else say(VISE_LOG_INFO, own_door ? "ClearAir: pink smoke and flies are held back" : "ClearAir: ready, waits for a change of the world");
    return VISE_OK;
}

VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* host)
{
    own_car::end();
    if (g_ticking) (void)host->unregister_tick(host->ctx, g_tick);
    if (g_set_on) (void)host->unsubscribe_event(host->ctx, g_set);
    if (g_hooked) (void)host->unregister_hook(host->ctx, g_hook);
}
