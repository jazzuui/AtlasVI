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
// Those switches leave out what the player can do at a place, such as DANCE where the old land had a party. The game keeps a list of these prompts, and an entry comes and goes with the place. So while the editor is open each entry is hidden by its number; one that comes anew is seen at the next look. When the editor closes, those that are still there show again, but for one
constexpr uint64_t kPromptOne = 0x0F91BE31F8AE2B9E, kPromptList = 0xA9B3E18; std::vector<uint32_t> g_prompts_hidden; // numbers of prompts
constexpr uint32_t kDance = 0xD92ED99E; // DANCE: on a map of one's own there is no party at the old land's places. So this one never shows, whether the editor is open, closed, or the map is only played
void prompt_put(uint32_t name, bool hide) { Call c; c.u(0).u(name).u(0).u(hide ? 1 : 0); c.go(kPromptOne); }
std::vector<uint32_t> prompts_seen() // all that are in the list and not hidden. Only read, and carefully
{
    const auto look = [](void* to, uint64_t from, size_t size) { return from > 0xFFFF && careful(to, reinterpret_cast<const void*>(from), size); };
    std::vector<uint32_t> out; uint64_t list = 0, at[256]; uint32_t n = 0; if (!g_base || !look(&list, g_base + kPromptList, 8) || !look(&n, list + 0xAC, 4) || !n || n > std::size(at) || !look(at, list + 0xB0, 8ull * n)) return out;
    for (uint32_t i = 0; i < n; ++i) { uint32_t name = 0; uint8_t hidden = 1; if (look(&name, at[i] + 0x24, 4) && look(&hidden, at[i] + 0x601, 1) && name && !hidden) out.push_back(name); }
    return out;
}
void prompts_show() { for (const uint32_t name : g_prompts_hidden) if (name != kDance) prompt_put(name, false); g_prompts_hidden.clear(); }
void prompts_tick()
{
    static double last = 0, looked = 0; const bool off = g_open;
    if (off && now() - looked >= 200) { looked = now(); for (const uint32_t name : prompts_seen()) { prompt_put(name, true); if (std::find(g_prompts_hidden.begin(), g_prompts_hidden.end(), name) == g_prompts_hidden.end()) g_prompts_hidden.push_back(name); } } else if (!off && !g_prompts_hidden.empty()) prompts_show();
    if (!off && now() - looked >= 200) { looked = now(); for (const uint32_t name : prompts_seen()) if (name == kDance) prompt_put(name, true); }
    if (off == g_prompts_off && (!off || now() - last < 2000)) return; // a program of the game may switch them on again meanwhile
    last = now(); prompts_put(!off); if (off != g_prompts_off) log("[Sculptor] the game's prompts %s", off ? "stay away while the editor is open" : "show again"); g_prompts_off = off;
}
void prompts_back() { if (g_prompts_off) prompts_put(true); prompts_show(); g_prompts_off = false; }
