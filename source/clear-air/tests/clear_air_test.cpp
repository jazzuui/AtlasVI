// a pretend host: takes ClearAir's source directly and asks its detour
#include "../plugin/clear_air.cpp"
#include <string>
#include <vector>
static int hooks, ticks, events, bad; static bool refuse; static int busy, asks; static std::string logs; static std::vector<uint64_t> asked;
static vise_event_fn set_fn;
static void real(uint32_t* o, uint32_t n) { *o = n; }
#define CHECK(x) do { if (!(x)) { ++bad; std::printf("WRONG line %d: %s\n", __LINE__, #x); } } while (0)
static void VISE_CALL t_log(void*, vise_log_level_t, vise_str_view_t m) { logs.append(m.data, m.len); logs += '\n'; }
static vise_status_t VISE_CALL t_hook(void*, const vise_hook_desc_v1* d, vise_handle_t*) { ++asks; if (refuse) return VISE_ERR_NOT_FOUND; if (busy) { --busy; return VISE_ERR_UNAVAILABLE; } ++hooks; CHECK(d->target_rva == 0x02983D10 && d->expected_len == 17); *d->original = reinterpret_cast<void*>(&real); return VISE_OK; }
static vise_status_t VISE_CALL t_unhook(void*, vise_handle_t) { --hooks; return VISE_OK; }
static vise_status_t VISE_CALL t_tick(void*, vise_tick_fn, void*, vise_handle_t*) { ++ticks; return VISE_OK; }
static vise_status_t VISE_CALL t_untick(void*, vise_handle_t) { --ticks; return VISE_OK; }
static vise_status_t VISE_CALL t_sub(void*, vise_str_view_t n, vise_event_fn f, void*, vise_handle_t*) { ++events; CHECK(std::string_view(n.data, n.len) == "clearair:set"); set_fn = f; return VISE_OK; }
static vise_status_t VISE_CALL t_unsub(void*, vise_handle_t) { --events; return VISE_OK; }
static vise_status_t VISE_CALL t_name(void*, vise_str_view_t n, uint64_t* h) { *h = n.data[10] == 'D' ? 77 : 88; return VISE_OK; }
static vise_status_t VISE_CALL t_native(void*, uint64_t h, vise_native_ctx_v1* c) { asked.push_back(h * 10 + (h == 77 ? c->args[0] : c->arg_count)); return VISE_OK; }
static uint32_t name_for(uint32_t n) { uint32_t o = 5; on_name(&o, n); return o; }
static void pass(int s) { for (int k = 0; k < s * 10; ++k) tick(nullptr, 0.1001); }
static size_t count(uint64_t w) { size_t n = 0; for (auto a : asked) n += a == w; return n; }
static void turn(bool on) { const std::string t = on ? "{\"on\":true}" : "{\"on\":false}"; set_fn(nullptr, {}, {t.data(), t.size()}); }
int main()
{
    constexpr uint32_t smoke = 0x03204A75, flies = 0x9180F824, flame = 0x2EF70754;
    vise_host_api_v1 h{}; h.size = sizeof h; h.abi_major = VISE_ABI_MAJOR; h.log = t_log; h.register_hook = t_hook; h.unregister_hook = t_unhook; h.register_tick = t_tick; h.unregister_tick = t_untick; h.resolve_native_name = t_name; h.invoke_native = t_native; h.subscribe_event = t_sub; h.unsubscribe_event = t_unsub;
    vise_plugin_info_v1 i{};
    // an ordinary game: nothing is touched until the world changes
    SetEnvironmentVariableW(L"ATLASVI_LOADER_BARE_MAP", nullptr); CHECK(vise_plugin_init(&h, &i) == VISE_OK); CHECK(hooks == 1 && ticks == 1 && events == 1);
    pass(5); CHECK(asked.empty()); CHECK(name_for(smoke) == smoke && name_for(flies) == flies && name_for(flame) == flame);
    turn(false); CHECK(name_for(smoke) == smoke);
    turn(true); CHECK(name_for(smoke) == 0 && name_for(flies) == 0 && name_for(flame) == flame);
    pass(30); CHECK(count(884) == 4); CHECK(count(771) >= 28); CHECK(count(770) == 0);
    turn(false); CHECK(name_for(smoke) == smoke); asked.clear(); pass(10); CHECK(count(770) == 1 && asked.size() == 1);
    turn(true); asked.clear(); pass(30); CHECK(count(884) == 4); turn(false); CHECK(name_for(flies) == flies); // a second time
    vise_plugin_shutdown(&h); CHECK(hooks == 0 && ticks == 0 && events == 0);
    // a map with its own door: on from the first moment, whatever is said
    g_set_on = g_hooked = g_ticking = false; pass(2);
    SetEnvironmentVariableW(L"ATLASVI_LOADER_BARE_MAP", L"2"); CHECK(vise_plugin_init(&h, &i) == VISE_OK); CHECK(hooks == 1 && ticks == 1 && events == 0); CHECK(name_for(smoke) == 0 && name_for(flame) == flame);
    pass(2); CHECK(logs.find("first flies") != std::string::npos);
    vise_plugin_shutdown(&h); CHECK(hooks == 0 && ticks == 0 && events == 0);
    // a hook that cannot be written just now: asked again
    g_hooked = false; busy = 1; asks = 0; logs.clear(); CHECK(vise_plugin_init(&h, &i) == VISE_OK); CHECK(g_hooked && hooks == 1 && asks == 2); CHECK(logs.find("went in at try 2") != std::string::npos && logs.find("another version") == std::string::npos); CHECK(name_for(smoke) == 0);
    vise_plugin_shutdown(&h); CHECK(hooks == 0);
    g_hooked = false; busy = 1000; asks = 0; logs.clear(); CHECK(vise_plugin_init(&h, &i) == VISE_OK); CHECK(!g_hooked && hooks == 0 && asks == 20); CHECK(logs.find("did not go in, 20 tries") != std::string::npos);
    vise_plugin_shutdown(&h); CHECK(hooks == 0); busy = 0;
    g_hooked = false; asks = 0; refuse = true; logs.clear(); CHECK(vise_plugin_init(&h, &i) == VISE_OK); CHECK(logs.find("another version") != std::string::npos); CHECK(asks == 1 && logs.find("tries") == std::string::npos); // final: asked once
    std::printf("%s", bad ? "FAILED\n" : "all right\n"); return bad;
}
