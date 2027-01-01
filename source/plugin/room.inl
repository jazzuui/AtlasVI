// room.inl: room for more things at once. The game keeps its things in stores of a fixed size, and when one of them is full, it stops on purpose. The stores are made once, while the game starts, and each maker asks
// for its size with one call (the game reads the sizes from its own settings). Before that moment a number of ours takes the place of the call, five bytes for five. Read in game build 1.0.2.1; a maker that looks
// different stays as it is. And because every map and every house uses the stores differently, the editor looks how full they are and brings no more things before one of them is full.
struct RoomPlace { uint32_t name, call, store, size, will; bool must; const char* what; uint32_t inside; }; // the store's number in the game's settings; where its maker asks for the size; where the game keeps the store; how many bytes one place has; how many places we want; is it needed for more things at all? How many when the store has to lie in the game's own memory (0: as many)
constexpr uint32_t kAsksFor = 0x050CEF40;
constexpr RoomPlace kRooms[] = { // behind each: what the game has
    {0xEF7129CB, 0x05B49F90, 0x07BC4FD8, 120, 4000, true, "cards of placed things"},   // 400, one for each thing a script has placed: at the 401st the game stopped (at +0xCB5A5B)
    {0x3EEA2DA9, 0x05B49D37, 0x07445E88, 32, 4000, true, "marks of placed things"},    // 500, one for each
    {0x7311A8D7, 0x05C8FE67, 0x098F84A0, 32, 60000, true, "numbers for scripts"},      // 1,850
    {0xAD91AFEA, 0x05ABA8E7, 0x0999EE98, 24, 1000, true, "extras of things"},          // 100, and 89 were used with 480 things
    {0x6DB663AB, 0x05B6FD87, 0x07BC4CE8, 56, 40000, false, "item sets"},               // 400: a script of the game takes one again and again near furnished rooms and never gives it back; after 20 minutes the game stopped (at +0xD3BA82)
    {0x8CB13B20, 0x05B49F37, 0x09E24D78, 80, 50000, false, "holders for scripts"},     // 2,478, one for each item set too
    // from here on: used by every different kind of thing
    {0x597575D3, 0x05ABA0E7, 0x0999E6B8, 96, 4000, true, "kinds 1"},     // 1,000
    {0x77D0B66F, 0x05ABA267, 0x0999E798, 48, 30000, true, "kinds 2"},    // 8,650
    {0x3A5D9182, 0x05AB97E7, 0x0999ADE8, 96, 8000, true, "kinds 3"},     // 2,000
    {0xA60F2329, 0x05AB99E7, 0x0999B090, 176, 6000, true, "kinds 4"},    // 1,400
    {0x1EFC75E3, 0x05ABB940, 0x098F14D0, 192, 130000, false, "kinds 5", 65000}, // 55 thousand. Two for every kind of ground piece that has been seen: a flight over all of the open sea took 25,000, a map with furnished houses 45,000. The game counts them with 17 bits, so 131,071 is the end
    {0xC4974D3B, 0x05AB9767, 0x0999ADA8, 48, 40000, true, "kinds 6"},    // 12,000
    {0xF051B959, 0x05ABA4E7, 0x099F77F8, 80, 30000, true, "kinds 7"},    // 11,000
    {0x69765D09, 0x05AB9F67, 0x0999E518, 48, 6000, true, "kinds 8"},     // 2,000
    {0x111FD28F, 0x05AB9FE7, 0x0999E558, 48, 6000, true, "kinds 9"},     // 2,000
    {0x19B75682, 0x05ABBC40, 0x0999E9A8, 64, 50000, false, "kinds 10"},  // 24,000
    {0x51A709DB, 0x05AB95E7, 0x0999ACE8, 16, 20000, false, "kinds 11"},  // 7,500
    {0xEB500665, 0x05ABB640, 0x09FD66A8, 304, 65000, false, "kinds 12"}, // 41,000
    {0x6CEB5517, 0x05ABB8C0, 0x092E32D0, 40, 40000, false, "kinds 13"},  // 19,000
    {0xC2B592E7, 0x05ABB6C0, 0x0999F020, 64, 65000, false, "kinds 14"},  // 34,000
    {0xA0B7B8CD, 0x05ABB740, 0x08FE1058, 24, 50000, false, "kinds 15"},  // 24,000
    {0xBA75A666, 0x05AB9667, 0x0999ACA8, 16, 5000, false, "kinds 16"},   // 1,500
    {0x094EE67E, 0x05ABB840, 0x08FE1068, 16, 10000, false, "kinds 17"},  // 2,200
    {0x01DA93C0, 0x05ABA567, 0x0999EA68, 32, 5000, false, "kinds 18"},   // 1,200
    {0x89F23F04, 0x05ABB4C0, 0x08FE1080, 56, 8000, false, "kinds 19"},   // 2,000
    {0x9E39147A, 0x05AB9E67, 0x0999B400, 24, 200000, false, "kinds seen", 40000}}; // 5,500: every kind of ground piece that has been seen takes one for good. After 150 km of flight over a new map the game stopped (at +0x20A995E). The open sea has about 22,000 kinds, a big finished map up to 160,000
struct Store { uint64_t items; uint32_t size, room, used, peak; }; // the beginning of every such store
bool look_at_store(uint32_t rva, Store& s) { __try { const auto* p = *reinterpret_cast<const Store* const*>(g_base + rva); if (!p) return false; s = *p; return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
bool asks_there(const RoomPlace& r) // does the maker of this store still ask at this place? The call itself, and the store's number not far before it
{
    uint8_t b[45]; __try { std::memcpy(b, reinterpret_cast<const void*>(g_base + r.call - 40), sizeof b); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    int32_t far_; std::memcpy(&far_, b + 41, 4); if (b[40] != 0xE8 || static_cast<uint32_t>(static_cast<int64_t>(r.call) + 5 + far_) != kAsksFor) return false;
    for (int i = 0; i + 6 <= 40; ++i) if (b[i] == 0x41 && b[i + 1] == 0xB8 && std::memcmp(b + i + 2, &r.name, 4) == 0) return true; return false;
}
// Memory of their own. All stores of the game lie in one block of its memory (596 MB), and the game's own fill it to the last few MB. With 200,000 places for the kinds seen in it nothing was left for the stores that are made later, and the game stopped
// while it started. So the big ones of ours lie outside. Two functions of the game make every store and two others take them down, and each of the four asks for or gives back two pieces of memory: the places, and four bytes of notes for each place. These
// eight calls lead to us. Asking: for exactly the bytes of one of our big stores a piece lies ready, everything else goes on to the game. Giving back: a few bytes of code of their own see to it, because the game takes its stores down last of all, when
// this plugin may be gone: a piece out of our block gets a mark and stays, everything else goes on to the game.
constexpr uint32_t kTakes = 0x04FAC3C0, kGivesBack = 0x00093420; constexpr size_t kOwnFrom = 256 * 1024, kPage = 0x1000; constexpr uint64_t kGivenBack = 0x9D3B6E51C7A2F84Dull;
struct MemoryCall { uint32_t at; bool takes; uint8_t before[6]; }; // the call itself, and what stands before it
constexpr MemoryCall kMemoryCalls[] = {
    {0x021B94A8, false, {0x48, 0x89, 0xC1, 0x48, 0x89, 0xFA}}, {0x021B94C4, false, {0x48, 0x89, 0xC1, 0x48, 0x89, 0xFA}}, {0x0591EFDE, false, {0x48, 0x89, 0xC1, 0x48, 0x89, 0xFA}}, {0x0591EFFA, false, {0x48, 0x89, 0xC1, 0x48, 0x89, 0xFA}},
    {0x016CBEAD, true, {0x48, 0x89, 0xC1, 0x4C, 0x89, 0xF2}}, {0x016CBEEB, true, {0x48, 0x89, 0xC1, 0x48, 0x89, 0xDA}}, {0x01895F33, true, {0x48, 0x89, 0xC1, 0x4C, 0x89, 0xF2}}, {0x01895F71, true, {0x48, 0x89, 0xC1, 0x48, 0x89, 0xDA}}};
struct OwnPiece { uint8_t* at; size_t bytes; bool out; }; std::vector<OwnPiece> g_own_pieces; std::mutex g_own_lock; uint8_t* g_own = nullptr; size_t g_own_size = 0; uint8_t* g_own_code = nullptr;
using TakeMemory = void* (*)(void* heap, size_t bytes, size_t align); TakeMemory g_take_memory = nullptr;
void* take_for_store(void* heap, size_t bytes, size_t align)
{
    { std::lock_guard g(g_own_lock); for (OwnPiece& p : g_own_pieces) if (p.bytes == bytes) { if (p.out) { uint64_t mark; std::memcpy(&mark, p.at, 8); if (mark != kGivenBack) continue; std::memset(p.at, 0, bytes); } p.out = true; return p.at; } }
    return g_take_memory(heap, bytes, align);
}
uint8_t* memory_near(uint64_t to, size_t size) // close enough to the game's code for its calls of five bytes
{
    constexpr uint64_t step = 0x10000; const uint64_t from = to & ~(step - 1); for (uint64_t i = 1; i < 0x7000 && from > i * step; ++i) if (void* p = VirtualAlloc(reinterpret_cast<void*>(from - i * step), size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE)) return static_cast<uint8_t*>(p);
    return nullptr;
}
uint8_t* memory_low(size_t size) // where the game's own memory lies too: its places are never above 38 bits. Nothing free there: then rather no memory of their own at all
{
    for (uint64_t at = 0x3C00000000; at < 0x4000000000; at += 0x10000000) if (void* p = VirtualAlloc(reinterpret_cast<void*>(at), size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE)) return static_cast<uint8_t*>(p);
    return nullptr;
}
bool own_memory() // all eight calls or none of them
{
    for (const MemoryCall& c : kMemoryCalls) { uint8_t b[11]; __try { std::memcpy(b, reinterpret_cast<const void*>(g_base + c.at - 6), sizeof b); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
        int32_t far_; std::memcpy(&far_, b + 7, 4); if (std::memcmp(b, c.before, 6) != 0 || b[6] != 0xE8 || static_cast<uint32_t>(static_cast<int64_t>(c.at) + 5 + far_) != (c.takes ? kTakes : kGivesBack)) return false; }
    return true;
}
bool lead_calls(bool to_us)
{
    for (const MemoryCall& c : kMemoryCalls) { const int64_t to = to_us ? reinterpret_cast<int64_t>(g_own_code + (c.takes ? 0 : 16)) : static_cast<int64_t>(g_base + (c.takes ? kTakes : kGivesBack)), far_ = to - static_cast<int64_t>(g_base + c.at + 5); const int32_t f = static_cast<int32_t>(far_); if (f != far_ || !put_bytes(reinterpret_cast<uint8_t*>(g_base + c.at + 1), reinterpret_cast<const uint8_t*>(&f), 4)) return false; }
    return true;
}
bool room_outside() // before the first store is made
{
    if (!own_memory()) { log("[Sculptor] room: the game asks for the memory of its stores in another way: they stay in its own"); return false; }
    g_own_pieces.clear(); size_t need = 0; for (const RoomPlace& r : kRooms) for (const size_t n : {static_cast<size_t>(r.will) * r.size, static_cast<size_t>(r.will) * 4}) if (n >= kOwnFrom) { g_own_pieces.push_back({reinterpret_cast<uint8_t*>(need), n, false}); need += (n + kPage - 1) & ~(kPage - 1); }
    g_own = memory_low(need); g_own_size = need; g_own_code = g_own ? memory_near(static_cast<uint64_t>(g_base), 2 * kPage) : nullptr;
    if (g_own_code) { for (OwnPiece& p : g_own_pieces) p.at = g_own + reinterpret_cast<size_t>(p.at); g_take_memory = reinterpret_cast<TakeMemory>(g_base + kTakes);
        uint8_t* c = g_own_code; const auto put = [&](std::initializer_list<uint8_t> b) { for (const uint8_t x : b) *c++ = x; }; const auto put8 = [&](uint64_t v) { std::memcpy(c, &v, 8); c += 8; };
        const uint64_t ours = reinterpret_cast<uint64_t>(&take_for_store); std::memcpy(g_own_code + kPage, &ours, 8); put({0xFF, 0x25, 0xFA, 0x0F, 0, 0}); // asking: jmp [the next page], so that the way can lead to the game again when this plugin goes
        c = g_own_code + 16; put({0x48, 0xB8}); put8(reinterpret_cast<uint64_t>(g_own)); put({0x49, 0x89, 0xD2, 0x49, 0x29, 0xC2, 0x49, 0x81, 0xFA}); const uint32_t size = static_cast<uint32_t>(need); std::memcpy(c, &size, 4); c += 4; // giving back: is rdx - our block below its size? Only rax and r10 are touched, so whatever else the game hands over arrives as it was
        put({0x73, 0x0E, 0x48, 0xB8}); put8(kGivenBack); put({0x48, 0x89, 0x02, 0xC3}); put({0x48, 0xB8}); put8(static_cast<uint64_t>(g_base + kGivesBack)); put({0xFF, 0xE0}); // yes: only a mark. No: on to the game
        DWORD was = 0; if (VirtualProtect(g_own_code, kPage, PAGE_EXECUTE_READ, &was)) { FlushInstructionCache(GetCurrentProcess(), g_own_code, kPage); if (lead_calls(true)) { log("[Sculptor] room: the big stores get memory of their own, %.0f MB in %zu pieces at %p", static_cast<double>(need) / 1048576, g_own_pieces.size(), static_cast<void*>(g_own)); return true; } lead_calls(false); } }
    log("[Sculptor] room: NO MEMORY of their own for the big stores (%.0f MB): they stay in the game's", static_cast<double>(need) / 1048576); if (g_own_code) VirtualFree(g_own_code, 0, MEM_RELEASE); if (g_own) VirtualFree(g_own, 0, MEM_RELEASE); g_own = g_own_code = nullptr; g_own_size = 0; g_own_pieces.clear(); return false;
}
void room_end() { if (g_own_code) { const uint64_t game = static_cast<uint64_t>(g_base + kTakes); std::memcpy(g_own_code + kPage, &game, 8); } } // the plugin goes: who asks now asks the game. The block and the code beside the game stay
// The register of all models the game knows (its "fwArchetypePooledMap"): 60,000 places, and a list that does not fit in whole is turned away in whole, without a word: then none of its models exists. The game's own lists fill most of it. Five
// places ask one small function how many there are, among them the maker of the register and the look whether a new list still fits. So that function gives our number.
constexpr uint32_t kKindsAsk = 0x00962DF0, kKindsBook = 0x076D5C98, kKindsWill = 150000; struct KindsBook { uint64_t items; uint32_t size, room, used, peak; };
bool kinds_book(KindsBook& k) { __try { k = *reinterpret_cast<const KindsBook*>(g_base + kKindsBook); return k.items != 0 && k.size == 8 && k.room >= 1000 && k.room < 0x3FFFFF && k.used <= k.room; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
void more_kinds()
{
    constexpr uint8_t first[] = {0x48, 0x8B, 0x05, 0xF9, 0xC0, 0x25, 0x0A, 0x41, 0xB8, 0x20, 0x4F, 0xBC, 0x76, 0x41, 0xB9, 0x01, 0, 0, 0, 0x48, 0x8B, 0x48, 0x08, 0x8B, 0x50, 0x10, 0xE9}; KindsBook k{}; uint8_t b[sizeof first]{};
    if (kinds_book(k)) { log("[Sculptor] room: the register of models was made before we came, the game keeps its %u", k.room); return; }
    __try { std::memcpy(b, reinterpret_cast<const void*>(g_base + kKindsAsk), sizeof b); } __except (EXCEPTION_EXECUTE_HANDLER) { return; }
    if (b[0] == 0xB8 && b[5] == 0xC3) return; // somebody else has made it bigger
    uint8_t will[6] = {0xB8, 0, 0, 0, 0, 0xC3}; std::memcpy(will + 1, &kKindsWill, 4); if (std::memcmp(b, first, sizeof first) != 0 || !put_bytes(reinterpret_cast<uint8_t*>(g_base + kKindsAsk), will, sizeof will)) log("[Sculptor] room: the register of models keeps the game's size");
}
void more_room() // as early as possible: when the plugin is loaded
{
    more_kinds();
    Store any{}; const bool made = std::any_of(std::begin(kRooms), std::end(kRooms), [&](const RoomPlace& r) { return look_at_store(r.store, any); }), outside = !made && room_outside();
    for (const RoomPlace& r : kRooms) { Store s{}; const uint32_t want = outside || !r.inside ? r.will : r.inside;
        if (look_at_store(r.store, s)) { log("[Sculptor] room: the %s were made before we came, the game keeps its %u", r.what, s.room); continue; }
        if (!asks_there(r)) { log("[Sculptor] room: the maker of the %s is not where it should be, the game keeps its number", r.what); continue; }
        uint8_t will[5] = {0xB8}; std::memcpy(will + 1, &want, 4); if (!put_bytes(reinterpret_cast<uint8_t*>(g_base + r.call), will, sizeof will)) log("[Sculptor] room: the number of the %s cannot be changed", r.what); }
}
void tell(const std::string& t, double seconds); // said on the screen while the editor is closed (build.inl)
constexpr float kFull = .94f, kTooFull = .97f, kFree = .88f;
void room_tick() // are the stores as big as wanted? Then more things are shown at once, as long as none of the stores gets full
{
    static double last = 0; if (now() - last < 200) return; last = now(); static bool told = false, warned = false; bool all = true; float worst = 0, seen = 0; const RoomPlace* where = nullptr; Store at{}; int outside = 0;
    for (const RoomPlace& r : kRooms) { Store s{}; if (!look_at_store(r.store, s) || !s.room) { if (!told) return; continue; } if (r.must && s.room < r.will) all = false; if (g_own && s.items - reinterpret_cast<uint64_t>(g_own) < g_own_size) ++outside; const float f = static_cast<float>(s.used) / static_cast<float>(s.room); if (f > worst) { worst = f; where = &r; at = s; } if (!r.must) seen = std::max(seen, f); }
    if (!told) { told = true; if (KindsBook k{}; kinds_book(k)) log("[Sculptor] room: the game knows %u models, room for %u", k.used, k.room); if (all) { g_most = g_most_wished = kMostWithRoom; g_things_new = true; } log("[Sculptor] room: the game's stores are %s, %d of them lie in memory of their own; %zu things at once", all ? "big enough" : "as small as the game makes them", outside, g_most); }
    if (seen > .9f && !warned) { warned = true; log("[Sculptor] room: a store that only grows is %.0f %% full: the player is told", seen * 100); constexpr char t[] = "The game has little room left for new places. Close it and start it again soon"; if (g_open) say(t, kRed, 60); else tell(t, 60); } if (seen < .5f) warned = false; // the stores of the kinds never get empty again; full, the game would stop
    if (!where) return; static double calm = 0; const size_t stand = static_cast<size_t>(std::count_if(g_stood.begin(), g_stood.end(), [](const Stood& l) { return l.state != 0; }));
    if (!g_full && worst > kFull) { g_full = true; log("[Sculptor] room: CAREFUL, the %s are nearly full (%u of %u) with %zu things: no more of them now", where->what, at.used, at.room, stand); }
    if (worst > kTooFull && stand > 40 && now() - calm > 1500) { calm = now(); g_most = std::max<size_t>(40, stand * 9 / 10); g_things_new = true; log("[Sculptor] room: the %s are too full (%u of %u): only %zu things from now on", where->what, at.used, at.room, g_most); }
    if (worst < kFree) { g_full = false; if (g_most < g_most_wished && now() - calm > 4000) { calm = now(); g_most = std::min(g_most_wished, g_most + std::max<size_t>(10, g_most / 10)); g_things_new = true; } }
}
