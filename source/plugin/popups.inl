// popups.inl: the game's phone popups (a round picture, a title and a line, bottom right) stay away while a map is open in AtlasVI
// Every message of the game goes into one queue with its kind. The game itself can refuse one there: the message is thrown away and its number is 0. The same is done here.
constexpr uint64_t kQueue = 0x01CA1CD0, kToastFrom = 0x05A5088B, kToastCall = 0x044C1CF1, kCardFrom = 0x044F2371, kCardCall = 0x044C1DB1; constexpr uint8_t kQueueStart[] = {0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x38, 0x4C, 0x89, 0xC6, 0x45, 0x8B, 0x40, 0x34, 0x89, 0xD3};
enum : uint32_t { MsgMap = 4, MsgToast = 11, MsgCard = 12 }; struct Message { void* (**table)(Message*, uint32_t); }; using Queue_t = uint32_t (*)(void*, uint32_t, Message*); Queue_t g_queue = nullptr; std::atomic<int> g_popups_hidden{0}, g_popups_seen{0};
// from[0]: who called the queue; from[6]: who called that; from[14]: who asked for the message. A map's own guide asks through VISE, so from outside the game
bool popup_hidden(uint32_t kind, const uint64_t* from, uint64_t base, uint64_t size)
{
    if (kind == MsgMap) return true; /* "Map updated": a place of the old land was found, which is not on this map */ if (kind != MsgToast && kind != MsgCard) return false; const bool by_script = (from[0] == base + kToastFrom && from[6] == base + kToastCall) || (from[0] == base + kCardFrom && from[6] == base + kCardCall);
    return !by_script || (from[14] >= base && from[14] < base + size);
}
uint32_t queue_message(void* queue, uint32_t kind, Message* m)
{
    const auto* from = static_cast<const uint64_t*>(_AddressOfReturnAddress()); const bool hide = m && popup_hidden(kind, from, g_base, 0x10000000);
    if (g_popups_seen.fetch_add(1) < 60) log("[Sculptor] a message of kind %u: %s", kind, hide ? "hidden" : "shown"); if (!hide) return g_queue(queue, kind, m);
    g_popups_hidden.fetch_add(1); m->table[0](m, 1); return 0;
}
// While a program's thread ends in just that moment, VISE can't hold them all still and refuses the hook. So it is tried again for a fifth of a second
vise_status_t hook_on(const vise_host_api_v1* host, const vise_hook_desc_v1& d, vise_handle_t& at)
{
    vise_status_t how = VISE_ERR_INTERNAL; for (int i = 0; i < 20; ++i) { how = host->register_hook(host->ctx, &d, &at); if (how != VISE_ERR_UNAVAILABLE) { // its answer for "the threads could not be held"; the others stay the same however often one asks
        if (i) log("[Sculptor] a hook held at try %d", i + 1); return how; } Sleep(10); }
    return how;
}
void hide_popups(const vise_host_api_v1* host)
{
    static vise_handle_t at{}; vise_hook_desc_v1 d{}; d.size = sizeof d; d.target_rva = kQueue; d.detour = reinterpret_cast<void*>(&queue_message); d.original = reinterpret_cast<void**>(&g_queue); d.expected = kQueueStart; d.expected_len = sizeof kQueueStart;
    const auto how = hook_on(host, d, at); if (how != VISE_OK) log("[Sculptor] the phone popups cannot be hidden (%d)", static_cast<int>(how));
}
// The phone's own notices (fitness, deliveries and so on) go another way: a program of the game shows them, and it stops while a "goal context" that has its number among its children is active. Any number may be such a context, so the editor has its own (read in the game's program). What comes meanwhile waits there
constexpr uint64_t kAddChild = 0xB08642659114809D, kActivate = 0xA2BD4F18E965537B, kDeactivate = 0xEB6E2CA502645108; constexpr uint32_t kNotices = 0x78DA420A; bool g_notices_off = false;
void notices_tick()
{
    const bool off = !S.phone && !playing() && (g_open || g_arrived); if (off == g_notices_off) return; /* all the time while one builds, not only with the editor open: what had waited came all at once when it closed. Who only plays on the map has a phone as usual */ const uint32_t ours = joaat("atlasvi_editor"); bool ok = true;
    if (off) { Call c; c.u(ours).u(kNotices).u(1); ok = c.go(kAddChild); Call d; d.u(ours); ok = d.go(kActivate) && ok; } else { Call d; d.u(ours); ok = d.go(kDeactivate); }
    g_notices_off = off; log("[Sculptor] the phone's notices %s%s", off ? "stay away" : "come", ok ? "" : ": the game did not take it");
}
// The game's own prompts ("Dance" and the like) would show over the open editor. The game keeps two switches for them, one for each kind of prompt, and they stay as they are set
constexpr uint64_t kPromptKind = 0x81B7D300CAD6E34D; bool g_prompts_off = false;
void prompts_put(bool show) { for (const uint32_t kind : {0u, 1u}) { Call c; c.u(kind).u(show ? 1 : 0); if (!c.go(kPromptKind)) { static bool told = false; if (!told) log("[Sculptor] the game's prompts have no switch here"); told = true; } } }
void prompts_tick()
{
    static double last = 0; const bool off = g_open; if (off == g_prompts_off && (!off || now() - last < 2000)) return; // a program of the game may switch them on again meanwhile
    last = now(); prompts_put(!off); if (off != g_prompts_off) log("[Sculptor] the game's prompts %s", off ? "stay away while the editor is open" : "show again"); g_prompts_off = off;
}
void prompts_back() { if (g_prompts_off) prompts_put(true); g_prompts_off = false; }
