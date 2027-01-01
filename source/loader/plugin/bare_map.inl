// bare_map.inl (part of atlasvi_loader.cpp): a map that shows nothing but itself. What the old land brings along by itself is kept away, with the game's own switches where it has any, and
// AtlasVI's Build button exchanges files of the running map.
// All numbers named k... are places in the program, counted from its start. The plugin starts only on the build of the game they belong to, and a hooked place must hold the code it is known for.
namespace bare {
constexpr uint64_t kUpdate = 0x023D6360, kPlaces = 0x0A024230, kSolids = 0x0AAD3DA0, kWhereTable = 0x0ABCC598, kModules = 0x0764AA10, kSetHandle = 0x05561790, kSetResource = 0x055AEC40, kSignIn = 0x0258E220,
                   kObject = 0x04DA2360, kLooseReader = 0x07BC7FC0, kLooseLock = 0x07BC7FA0, kLock = 0x00004B40, kUnlock = 0x04D9DAB0;
constexpr uint8_t kUpdateStart[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x58};
uint64_t g_base = 0; void (*g_update)() = nullptr; vise_handle_t g_hook{}, g_bare_hook{};

template <class T> T& at(uint64_t rva) { return *reinterpret_cast<T*>(static_cast<uintptr_t>(g_base + rva)); }
template <class F> F fn(uint64_t rva) { return reinterpret_cast<F>(static_cast<uintptr_t>(g_base + rva)); }
template <class F> F method(void* self, size_t off) { return *reinterpret_cast<F*>(*reinterpret_cast<uint8_t**>(self) + off); }
template <class T> T field(const void* p, size_t off) { T v; std::memcpy(&v, static_cast<const uint8_t*>(p) + off, sizeof v); return v; }
// The game keeps every kind of file in a module of its own: +8 the first number of its files, +0xC its own number, +0x10 room, +0x38 / +0x40 its objects and their size, +0x48 how many are used.
void* module_of(uint32_t kind) { return (&at<void*>(kModules))[kind]; }
uint8_t* boxes_of(uint8_t kind) { return &at<uint8_t>(kind == kPlacement ? kPlaces + 0xC8 : kSolids + 0xB0); }
uint32_t handle_at(uint32_t file) { return at<const uint32_t*>(kWhereTable)[file]; }
bool there(uint32_t file) { uint32_t f = file; return fn<bool (*)(uint32_t*)>(kObject)(&f); } // is it in memory?
template <class T> T* list_of(uint8_t* b, size_t off) { return field<T*>(b, off); }
struct Key { uint32_t kind, pad; uint64_t number; };
uint32_t slot_for(uint32_t kind, uint64_t number, uint32_t brief) // the place a file has in its module; UINT32_MAX: the game does not know it
{
    void* const m = module_of(kind);
    if (!m) return UINT32_MAX;
    const bool wide = method<bool (*)(void*)>(m, 0xC8)(m); // kept under the long number or the short one
    const Key key{wide ? 4u : 3u, 0, wide ? number : brief};
    uint32_t slot = UINT32_MAX;
    method<void (*)(void*, uint32_t*, const Key*)>(m, 0x10)(m, &slot, &key);
    slot &= 0x3FFFFF;
    return slot == 0x3FFFFF ? UINT32_MAX : slot;
}
const uint8_t* record_of(uint32_t file) // the streamer's record of a file (28 bytes: file, .., holders at +0xE, kind at +0x16); nullptr: none
{
    const uint8_t* const s = at<const uint8_t*>(0x0764B240); const uint8_t* const g = s + 160ull * (file % 503) + 16ull * field<uint32_t>(s, 0x14);
    const uint32_t n = field<uint32_t>(g, 0x24); const uint8_t* const l = field<const uint8_t*>(g, 0x28);
    for (uint32_t i = 0; i < n; ++i) if ((field<uint32_t>(l, 28ull * i) & 0x0FFFFFFF) == file) return l + 28ull * i;
    return nullptr;
}
#ifdef ATLASVI_TRACE
constexpr uint64_t kTouch = 0x04D9EDF0; constexpr uint8_t kTouchIs[] = {0x81, 0xE2, 0xFF, 0xFF, 0xFF, 0x0F, 0x81, 0xFA, 0xFF, 0xFF, 0xFF, 0x0F}; void (*g_touch)(void*, uint32_t) = nullptr; vise_handle_t g_touch_hook{};
std::atomic<uint32_t> g_watch[4]{}; struct Stack { uint32_t file; int n; uint64_t at[14]; std::atomic<uint32_t> times; }; Stack g_stacks[24]; std::atomic<int> g_stack_count{0}; SRWLOCK g_stack_lock = SRWLOCK_INIT; std::vector<std::pair<uint32_t, int>> g_tries;
void on_touch(void* m, uint32_t file)
{
    const uint32_t f = file & 0x0FFFFFFF; for (auto& w : g_watch) if (f && w.load(std::memory_order_relaxed) == f) {
        void* a[14]; const int n = RtlCaptureStackBackTrace(1, 14, a, nullptr); AcquireSRWLockExclusive(&g_stack_lock); const int c = g_stack_count.load(); int k = 0; for (; k < c; ++k) if (g_stacks[k].file == f && g_stacks[k].n == n && std::equal(a, a + n, g_stacks[k].at, [](void* p, uint64_t q) { return reinterpret_cast<uint64_t>(p) - g_base == q; })) break;
        if (k < c) ++g_stacks[k].times; else if (c < 24) { Stack& o = g_stacks[c]; o.file = f; o.n = n; for (int i = 0; i < n; ++i) o.at[i] = reinterpret_cast<uint64_t>(a[i]) - g_base; o.times = 1; g_stack_count = c + 1; } ReleaseSRWLockExclusive(&g_stack_lock); break; }
    g_touch(m, file);
}
void tried(uint32_t file, const char* why) // a list that did not leave when asked to
{
    auto q = std::find_if(g_tries.begin(), g_tries.end(), [&](const auto& t) { return t.first == file; }); if (q == g_tries.end()) { g_tries.push_back({file, 0}); q = g_tries.end() - 1; } ++q->second; if (q->second == 1 || q->second == 10) log(g_plugin.load(std::memory_order_acquire), VISE_LOG_INFO, "TRACE: file %u did not leave, try %d: %s", file, q->second, why);
    if (q->second == 6) for (auto& w : g_watch) if (!w.load()) { w = file; break; }
}
void trace_told()
{
    const int c = g_stack_count.load(); for (int k = 0; k < c; ++k) { char t[400]; int n = std::snprintf(t, sizeof t, "TRACE: file %u marked %u times by", g_stacks[k].file, g_stacks[k].times.load()); for (int i = 0; i < g_stacks[k].n; ++i) n += std::snprintf(t + n, sizeof t - static_cast<size_t>(n), " %llX", static_cast<unsigned long long>(g_stacks[k].at[i])); log(g_plugin.load(std::memory_order_acquire), VISE_LOG_INFO, "%s", t); }
    g_stack_count = 0; g_tries.clear(); for (auto& w : g_watch) w = 0;
}
#endif
// The helpers that draw: 0x43C4370 draws one part of a picture, and [0x9C3BE50] parts still wait for a helper.
std::atomic<int> g_drawing{0}; void (*g_draw_job)(void*, void*, void*) = nullptr; vise_handle_t g_draw_job_hook{}; constexpr uint32_t kPartsWait = 0x09C3BE50;
constexpr uint64_t kDrawJob = 0x043C4370; constexpr uint8_t kDrawJobIs[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x28};
#ifndef ATLASVI_TRACE
void on_draw_job(void* a, void* b, void* c) { g_drawing.fetch_add(1); g_draw_job(a, b, c); g_drawing.fetch_sub(1); }
#endif
bool picture_done() // nobody draws, for a tenth of a millisecond on end. A slow PC may need long for a picture: a quarter of a second at most, then the next picture is asked
{
    LARGE_INTEGER f, t0, t; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0); int64_t since = t0.QuadPart;
    for (;;) {
        const bool busy = g_drawing.load(std::memory_order_acquire) > 0 || at<volatile uint32_t>(kPartsWait) > 0; QueryPerformanceCounter(&t); if (busy) since = t.QuadPart; else if ((t.QuadPart - since) * 10000 >= f.QuadPart) return true;
        if ((t.QuadPart - t0.QuadPart) * 4 > f.QuadPart) return false; if (busy) SwitchToThread(); else YieldProcessor();
    }
}
#ifdef ATLASVI_TRACE
// What was thrown out last and the memory it lay in. When the game draws a thing whose file has gone, the numbers of the fault lead back to it: written to %ATLASVI_TRACE_FILE%.
struct Gone { uint32_t kind, slot; uint64_t when; uint32_t n; struct { uint64_t at, size; } part[9]; }; Gone g_gone[4096]; std::atomic<uint32_t> g_gone_n{0}; uint32_t g_drawn_at[17]{};
struct Named { uint32_t kind, slot; uint64_t number; }; Named g_named[8192]; std::atomic<uint32_t> g_named_n{0};
void line(int what, int more);
std::atomic<int> g_swapping{0}; int slower() { static const int us = [] { char t[20]; return GetEnvironmentVariableA("ATLASVI_TRACE_SLOW", t, 20) ? std::atoi(t) : 0; }(); return us; }
// What each drawing helper has in its hands: 2,048 places for pictures and buffers. After a file has been taken out: which of them did that spoil?
std::atomic<uint8_t*> g_hands[64]{}; void trace_write(const char* t, DWORD n) noexcept; uint64_t name_of(uint32_t kind, uint32_t slot);
void know_hands(void* mine) noexcept { static thread_local void* known = nullptr; if (known == mine) return; if (uint8_t* const h = static_cast<uint8_t*>(mine)) { known = mine; for (auto& g : g_hands) { uint8_t* none = nullptr; if (g.load() == h || g.compare_exchange_strong(none, h)) break; } } }
struct Held1 { uint64_t at, was[8]; uint32_t place, hand; }; Held1 g_held1[20000]; uint32_t g_held1_n = 0;
void hands_before() noexcept
{
    g_held1_n = 0; for (uint32_t h = 0; h < 64; ++h) if (uint8_t* const c = g_hands[h].load()) for (uint32_t i = 0; i < 2048 && g_held1_n < std::size(g_held1); ++i) { __try { const uint64_t v = *reinterpret_cast<const uint64_t*>(c + 0x40 + 8ull * i); if (v < 0x10000 || v >> 47) continue; Held1& q = g_held1[g_held1_n]; q.at = v; q.place = i; q.hand = h; std::memcpy(q.was, reinterpret_cast<const void*>(v), 64); ++g_held1_n; } __except (EXCEPTION_EXECUTE_HANDLER) {} }
}
void hands_after(uint32_t kind, uint32_t slot) noexcept
{
    static int told = 0; char t[900]; for (uint32_t k = 0; k < g_held1_n && told < 60; ++k) { const Held1& q = g_held1[k]; __try { uint64_t is[8]; std::memcpy(is, reinterpret_cast<const void*>(q.at), 64); if (is[3] == q.was[3]) continue; ++told; const int n = std::snprintf(t, sizeof t, "\r\nSPOILT place %X in hand %u, object %llX, by file kind %X place %u number %016llX\r\n  before %llX %llX %llX %llX %llX %llX %llX %llX\r\n  after  %llX %llX %llX %llX %llX %llX %llX %llX\r\n", q.place, q.hand, q.at, kind, slot, name_of(kind, slot), q.was[0], q.was[1], q.was[2], q.was[3], q.was[4], q.was[5], q.was[6], q.was[7], is[0], is[1], is[2], is[3], is[4], is[5], is[6], is[7]); trace_write(t, static_cast<DWORD>(n)); } __except (EXCEPTION_EXECUTE_HANDLER) { ++told; const int n = std::snprintf(t, sizeof t, "\r\nSPOILT place %X in hand %u, object %llX cannot be read any more, by file kind %X place %u\r\n", q.place, q.hand, q.at, kind, slot); trace_write(t, static_cast<DWORD>(n)); } }
}
void on_draw_job(void* a, void* b, void* c) { know_hands(b); g_drawing.fetch_add(1); line(9, 0); if (g_swapping.load() == 2 || g_swapping.load() == 3) if (const int us = slower()) { LARGE_INTEGER f, t0, t; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0); do QueryPerformanceCounter(&t); while ((t.QuadPart - t0.QuadPart) * 1000000 < f.QuadPart * us); } g_draw_job(a, b, c); line(10, 0); g_drawing.fetch_sub(1); }
uint32_t parts_of(uint32_t kind, uint32_t slot, Gone& g) noexcept // the memory a loaded file lies in
{
    g.kind = kind, g.slot = slot, g.n = 0;
    __try {
        uint8_t* const m = static_cast<uint8_t*>(module_of(kind)); uint8_t* const all = m ? field<uint8_t*>(m, 0x38) : nullptr; if (!all || field<uint32_t>(m, 0x40) < 8 || slot >= field<uint32_t>(m, 0x48)) return 0;
        const uint8_t* const object = *reinterpret_cast<uint8_t**>(all + static_cast<size_t>(field<uint32_t>(m, 0x40)) * slot); if (!object || reinterpret_cast<uint64_t>(object) >> 47) return 0;
        const uint8_t* const map = field<const uint8_t*>(object, 8); if (!map || reinterpret_cast<uint64_t>(map) >> 47 || map[8] > 8 || map[9] > 8) return 0;
        for (uint32_t i = 0; i < static_cast<uint32_t>(map[8]) + map[9] && i < 9; ++i) { const uint64_t b = field<uint64_t>(map, 0x10 + 8ull * i); const bool big = b >> 63 != 0; g.part[g.n++] = {big ? b & 0x00007FFFFFFF0000ull : b & 0x0000FFFFFFFFFFFFull, big ? (b & 0xFFFF) << 16 : (b >> 48) * 16}; }
    } __except (EXCEPTION_EXECUTE_HANDLER) { g.n = 0; }
    return g.n;
}
uint64_t name_of(uint32_t kind, uint32_t slot) { const uint32_t n = std::min<uint32_t>(g_named_n.load(), 8192); for (uint32_t i = 0; i < n; ++i) if (g_named[i].kind == kind && g_named[i].slot == slot) return g_named[i].number; return 0; }
void trace_write(const char* t, DWORD n) noexcept { static HANDLE f = INVALID_HANDLE_VALUE; if (f == INVALID_HANDLE_VALUE) { char p[500]; const DWORD c = GetEnvironmentVariableA("ATLASVI_TRACE_FILE", p, 500); if (!c || c >= 500) return; f = CreateFileA(p, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS, 0, nullptr); } DWORD done; WriteFile(f, t, n, &done, nullptr); }
struct Freed { uint64_t at; uint32_t when, who; uint32_t by[7]; }; std::vector<Freed> g_freed; std::atomic<uint64_t> g_freed_n{0}; void (*g_free)(void*) = nullptr; vise_handle_t g_free_hook{}; constexpr uint64_t kFree = 0x3AB0; constexpr uint8_t kFreeIs[] = {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x85, 0xC9};
void on_free(void* p) noexcept
{
    if (p && !g_freed.empty()) { Freed& f = g_freed[g_freed_n.fetch_add(1) % g_freed.size()]; f.at = reinterpret_cast<uint64_t>(p); f.when = GetTickCount(); f.who = GetCurrentThreadId(); void* a[7]{}; const USHORT n = RtlCaptureStackBackTrace(1, 7, a, nullptr); for (USHORT i = 0; i < 7; ++i) f.by[i] = i < n ? static_cast<uint32_t>(std::min<uint64_t>(reinterpret_cast<uint64_t>(a[i]) - g_base, 0xFFFFFFFF)) : 0; }
    g_free(p);
}
void lines_out() noexcept;
LONG CALLBACK on_fault(EXCEPTION_POINTERS* e) noexcept
{
    static std::atomic<int> times{0}; const uint64_t ip = e->ContextRecord->Rip - g_base; if (e->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION || ip != 0x04D9F055 || times.fetch_add(1) > 3) return EXCEPTION_CONTINUE_SEARCH;
    char t[1600]; const auto say = [&](const char* f, auto... v) { const int n = std::snprintf(t, sizeof t, f, v...); trace_write(t, static_cast<DWORD>(n)); };
    __try {
        const uint64_t cb = field<uint64_t>(reinterpret_cast<const void*>(e->ContextRecord->Rbx + e->ContextRecord->R15 * 8 - 0x12740), 0); const uint64_t now = GetTickCount64();
        say("FAULT: settings at %llX, place %llX, drawing helpers at work %d, thrown out so far %u\r\n", cb, e->ContextRecord->R15, g_drawing.load(), g_gone_n.load());
        for (int k = 0; k < 8; ++k) say("  +%02X %016llX\r\n", 8 * k, field<uint64_t>(reinterpret_cast<const void*>(cb), 8ull * k));
        { const CONTEXT& c = *e->ContextRecord; say("  thread %u, context %llX, shader %llX (slots %u, %u, %u) which %llu\r\n  way:", GetCurrentThreadId(), c.Rbx, c.Rdi, field<uint8_t>(reinterpret_cast<const void*>(c.Rdi), 0xB), field<uint8_t>(reinterpret_cast<const void*>(c.Rdi), 0xD), field<uint8_t>(reinterpret_cast<const void*>(c.Rdi), 0xF), c.Rbp);
          CONTEXT w = c; for (int i = 0; i < 24; ++i) { DWORD64 b = 0; const PRUNTIME_FUNCTION f = RtlLookupFunctionEntry(w.Rip, &b, nullptr); if (f) { void* h = nullptr; DWORD64 est = 0; RtlVirtualUnwind(0, b, w.Rip, f, &w, &h, &est, nullptr); } else { w.Rip = *reinterpret_cast<const uint64_t*>(w.Rsp); w.Rsp += 8; } if (!w.Rip) break; say(" %llX", w.Rip - g_base); } say("\r\n");
          { MEMORY_BASIC_INFORMATION m{}; VirtualQuery(reinterpret_cast<const void*>(cb), &m, sizeof m); say("  region %llX of %llX, %llu bytes, kind %lX\r\n", reinterpret_cast<uint64_t>(m.BaseAddress), reinterpret_cast<uint64_t>(m.AllocationBase), static_cast<uint64_t>(m.RegionSize), m.Type); HMODULE h = nullptr; char name[300] = "?"; if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<const char*>(field<uint64_t>(reinterpret_cast<const void*>(cb), 0)), &h)) GetModuleFileNameA(h, name, 300); const char* const last = std::strrchr(name, 0x5C); say("  its first number lies in %s + %llX\r\n", last ? last + 1 : name, h ? field<uint64_t>(reinterpret_cast<const void*>(cb), 0) - reinterpret_cast<uint64_t>(h) : 0ull); }
          { int hands = 0; for (const auto& g : g_hands) hands += g.load() != nullptr; int had = 0; for (uint32_t k = 0; k < g_held1_n; ++k) if (g_held1[k].at == cb) { if (had++ < 3) say("  it was in hand %u at place %X before the last file went: %llX %llX %llX %llX\r\n", g_held1[k].hand, g_held1[k].place, g_held1[k].was[0], g_held1[k].was[1], g_held1[k].was[2], g_held1[k].was[3]); } say("  %d hands known, %u things in them before the last file went, this one %d times\r\n", hands, g_held1_n, had); }
          const uint64_t total = g_freed_n.load(), room = g_freed.size(); int told = 0; const uint32_t t0 = GetTickCount(); say("  given back so far: %llu blocks\r\n", total);
          for (uint64_t i = total; room && i > (total > room ? total - room : 0) && told < 12; --i) { const Freed& f = g_freed[(i - 1) % room]; if (cb - f.at < 0x40) { ++told; say("  GIVEN BACK %llX (it is %llX in), %u ms ago, thread %u, by %X %X %X %X %X %X %X\r\n", f.at, cb - f.at, t0 - f.when, f.who, f.by[0], f.by[1], f.by[2], f.by[3], f.by[4], f.by[5], f.by[6]); } } }
        const uint32_t all = g_gone_n.load(); bool found = false;
        for (uint32_t i = all > 4096 ? all - 4096 : 0; i < all; ++i) { const Gone& g = g_gone[i % 4096]; for (uint32_t k = 0; k < g.n; ++k) if (cb - g.part[k].at < g.part[k].size) { found = true; say("  it lay in file kind %X place %u number %016llX, part %u, thrown out %llu ms ago\r\n", g.kind, g.slot, name_of(g.kind, g.slot), k, now - g.when); } }
        for (uint32_t kind = 0; kind < 0x60; ++kind) { const uint8_t* const m = static_cast<const uint8_t*>(module_of(kind)); if (!m) continue; const uint32_t used = field<uint32_t>(m, 0x48); if (used > 200000) continue; for (uint32_t s = 0; s < used; ++s) { Gone g; if (!parts_of(kind, s, g)) continue; for (uint32_t k = 0; k < g.n; ++k) if (cb - g.part[k].at < g.part[k].size) say("  it lies in the loaded file kind %X place %u number %016llX, part %u (%llX, %llu bytes)\r\n", kind, s, name_of(kind, s), k, g.part[k].at, g.part[k].size); } }
        if (!found) say("  none of the files we threw out\r\n");
        say("  the last ones out:\r\n"); for (uint32_t i = all > 40 ? all - 40 : 0; i < all; ++i) { const Gone& g = g_gone[i % 4096]; say("   kind %X place %u number %016llX, %llu ms ago, %u parts, %llX\r\n", g.kind, g.slot, name_of(g.kind, g.slot), now - g.when, g.n, g.n ? g.part[0].at : 0ull); }
    } __except (EXCEPTION_EXECUTE_HANDLER) { say("  (more could not be read)\r\n"); }
    static std::atomic<int> once{0}; if (!once.fetch_add(1)) lines_out(); return EXCEPTION_CONTINUE_SEARCH;
}
// The frame's order: when the marks "this file was drawn" are wiped and set again, when the game takes files out (one slot of the frame for each kind), when it draws, when our own step runs. Every 20 seconds twelve frames go into the trace file, and forty when files are exchanged.
struct Line { int64_t at; uint16_t what, more; uint32_t who; }; Line g_line[1 << 16]; std::atomic<uint32_t> g_line_n{0}; std::atomic<int> g_line_frames{0};
void line(int what, int more) { if (g_line_frames.load(std::memory_order_relaxed) <= 0) return; const uint32_t i = g_line_n.fetch_add(1); if (i < std::size(g_line)) { LARGE_INTEGER t; QueryPerformanceCounter(&t); g_line[i] = {t.QuadPart, static_cast<uint16_t>(what), static_cast<uint16_t>(more), GetCurrentThreadId()}; } }
void (*g_gather)(void*, void*) = nullptr; int (*g_put_in)(void*, int) = nullptr; vise_handle_t g_line_hooks[4]{};
void on_gather(void* a, void* b) { line(5, 0); g_gather(a, b); line(6, 0); }
int on_put_in(void* a, int type) { line(7, type); const int r = g_put_in(a, type); line(8, type); return r; }
constexpr uint8_t kGatherIs[] = {0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x20}, kPutInIs[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0xB8, 0x48, 0xA0, 0x00, 0x00};
std::atomic<uint32_t> g_line_from{0};
void lines_out() noexcept
{
    __try {
        LARGE_INTEGER f; QueryPerformanceFrequency(&f); const uint32_t all = std::min<uint32_t>(g_line_n.load(), static_cast<uint32_t>(std::size(g_line))), from = g_line_from.exchange(all); const int64_t zero = all > from ? g_line[from].at : 0; char t[200]; int c = std::snprintf(t, sizeof t, "\r\nFRAMES (up to the fault)"); trace_write(t, static_cast<DWORD>(c));
        static const char* const kWhat[] = {"", "out(", "out)", "begin(", "begin)", "gather(", "gather)", "in(", "in)", "draw(", "draw)", "STEP(", "STEP)", "WIPED", "MARKED", "", "THROWN"};
        for (uint32_t i = from; i < all; ++i) { const Line& q = g_line[i]; if (q.what == 15) c = std::snprintf(t, sizeof t, "\r\n%8.2f |", static_cast<double>(q.at - zero) * 1000 / static_cast<double>(f.QuadPart)); else c = std::snprintf(t, sizeof t, " %.2f %s%d@%u", static_cast<double>(q.at - zero) * 1000 / static_cast<double>(f.QuadPart), kWhat[q.what], q.more, q.who % 1000); trace_write(t, static_cast<DWORD>(c)); }
        trace_write("\r\n", 2);
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
DWORD WINAPI line_thread(void*) noexcept
{
    static uint32_t ever[503][128], always[503][128]; LARGE_INTEGER f; QueryPerformanceFrequency(&f);
    for (int round = 0; round < 100000; ++round) {
        for (int i = 0; i < 2000 && !g_line_frames.load(); ++i) Sleep(10); const bool asked = g_line_frames.load() > 0;
        __try {
            const uint8_t* const mgr = at<const uint8_t*>(0x0764B240); if (!mgr || g_line_n.load() > 60000) continue;
            struct Mark { const volatile uint32_t* w; uint32_t bit; }; static Mark m[24]; static int n = 0;
            if (!asked || !n) { // which marks come and go?
                std::memset(ever, 0, sizeof ever); std::memset(always, 0xFF, sizeof always); n = 0;
                for (int k = 0; k < 60; ++k) { for (int b = 0; b < 503; ++b) { const uint32_t* const w = field<const uint32_t*>(mgr, b * 160 + 0x58); if (w) for (int i = 0; i < 128; ++i) { const uint32_t v = w[i]; ever[b][i] |= v; always[b][i] &= v; } } Sleep(1); }
                for (int b = 0; b < 503 && n < 24; b += 1) for (int i = 0; i < 128 && n < 24; ++i) if (const uint32_t v = ever[b][i] & ~always[b][i]) { m[n++] = {field<const uint32_t*>(mgr, b * 160 + 0x58) + i, v & (0u - v)}; break; }
            }
            if (!asked) g_line_frames.store(12); uint32_t frame = at<uint32_t>(0x0764AA00); int had = n; const ULONGLONG end = GetTickCount64() + 3000; line(15, 0);
            while (g_line_frames.load() > 0 && GetTickCount64() < end) { int now = 0; for (int i = 0; i < n; ++i) now += (*m[i].w & m[i].bit) != 0; if (now != had) { if (!now || !had || now == n || had == n) line(now < had ? 13 : 14, now); had = now; } if (const uint32_t fr = at<uint32_t>(0x0764AA00); fr != frame) { frame = fr; g_line_frames.fetch_sub(1); line(15, 0); } }
            g_line_frames.store(0); Sleep(30); const uint32_t all = std::min<uint32_t>(g_line_n.load(), static_cast<uint32_t>(std::size(g_line))); const uint32_t from = g_line_from.exchange(all); int64_t zero = all > from ? g_line[from].at : 0; char t[200]; int c = std::snprintf(t, sizeof t, "\r\nFRAMES (%s, %d marks watched)", asked ? "an exchange" : "quiet", n); trace_write(t, static_cast<DWORD>(c));
            for (uint32_t i = from; i < all; ++i) { const Line& q = g_line[i]; if (q.what == 15) { c = std::snprintf(t, sizeof t, "\r\n%8.2f |", static_cast<double>(q.at - zero) * 1000 / static_cast<double>(f.QuadPart)); trace_write(t, static_cast<DWORD>(c)); static_cast<void>(0); }
                else { static const char* const kWhat[] = {"", "out(", "out)", "begin(", "begin)", "gather(", "gather)", "in(", "in)", "draw(", "draw)", "STEP(", "STEP)", "WIPED", "MARKED", "", "THROWN"}; c = std::snprintf(t, sizeof t, " %.2f %s%d@%u", static_cast<double>(q.at - zero) * 1000 / static_cast<double>(f.QuadPart), kWhat[q.what], q.more, q.who % 1000); trace_write(t, static_cast<DWORD>(c)); } }
        } __except (EXCEPTION_EXECUTE_HANDLER) { g_line_frames.store(0); }
    }
    return 0;
}
bool start_line(const vise_host_api_v1* host)
{
    struct One { uint64_t rva; void* mine; void** was; const uint8_t* is; uint32_t n; } all[] = {{0x009D93F0, reinterpret_cast<void*>(&on_gather), reinterpret_cast<void**>(&g_gather), kGatherIs, sizeof kGatherIs}, {0x009D9750, reinterpret_cast<void*>(&on_put_in), reinterpret_cast<void**>(&g_put_in), kPutInIs, sizeof kPutInIs}};
    bool good = true; for (int i = 0; i < 2; ++i) { vise_hook_desc_v1 d{}; d.size = sizeof d; d.target_rva = all[i].rva; d.detour = all[i].mine; d.original = all[i].was; d.expected = all[i].is; d.expected_len = all[i].n; good &= hook::set(host, kName, d, &g_line_hooks[i]); }
    g_freed.resize(1u << 20); { vise_hook_desc_v1 d{}; d.size = sizeof d; d.target_rva = kFree; d.detour = reinterpret_cast<void*>(&on_free); d.original = reinterpret_cast<void**>(&g_free); d.expected = kFreeIs; d.expected_len = sizeof kFreeIs; log(g_plugin.load(std::memory_order_acquire), VISE_LOG_INFO, "TRACE: blocks given back %s", hook::set(host, kName, d, &g_free_hook) ? "are counted" : "CANNOT BE COUNTED"); }
    if (const HANDLE h = CreateThread(nullptr, 0, line_thread, nullptr, 0, nullptr)) CloseHandle(h); return good;
}
#endif
// Out of memory, if nothing holds it. (0x4D9ED60 is the opposite: its mark counts as one more holder.) Only in the game's own moment for the file: leavers.hpp.
bool g_moments = false; // the game tells when files may go, and when a picture is drawn (hook_moments)
constexpr uint64_t kFiles = 0x0764B240, kPictureNow = 0x0764AA00; // the streamer; the number of the picture
bool drawn_from(uint32_t kind, uint32_t slot) noexcept // the game's own rule (0x503F600), without those who hold it: the record's stamp says "until picture so and so", or the mark of this picture is set
{
    __try {
        const uint32_t file = field<uint32_t>(module_of(kind), 8) + slot; const uint8_t* const e = there(file) ? record_of(file) : nullptr; if (!e) return false;
        const uint32_t until = field<uint32_t>(e, 8); if (!(until >> 31)) { const int32_t left = static_cast<int32_t>((until - at<uint32_t>(kPictureNow)) << 1) >> 1; if (left >= 1 && left <= 3) return true; }
        const uint32_t q = file / 503, bank = file % 503; const uint32_t* const marks = field<const uint32_t*>(at<const uint8_t*>(kFiles), 0x58 + 160ull * bank); return marks && marks[q >> 5] >> (q & 31) & 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
// A list on the stage has no stamp. In the first picture after it left the stage it gets one, "used until three pictures from now", and then again and again as long as anybody sees it: by the game's own rule what shows never
// goes, and a list that missed its very first picture stayed for good. (The game itself lets only lists go that are far away.) What the stamp is good for, that nobody draws from it any more, picture_done() has seen to.
bool held_now(uint32_t kind, uint32_t slot) // held by something; what is no list also when it was drawn in this picture or a moment ago
{
    const uint32_t stamp = g_moments && kind == kPlacement && drawn_from(kind, slot);
    const uint32_t file = field<uint32_t>(module_of(kind), 8) + slot; const uint8_t* const e = there(file) ? record_of(file) : nullptr;
    return !e || field<uint16_t>(e, 0xC) || field<uint16_t>(e, 0xE) || field<uint16_t>(e, 0x14) || e[0x19] & 0xF1 || fn<uint32_t (*)(uint32_t, uint32_t)>(0x0503F4F0)(field<uint32_t>(module_of(kind), 0xC), slot) > stamp;
}
bool take_out(uint32_t kind, uint32_t slot) // true: it has gone
{
    const uint32_t file = field<uint32_t>(module_of(kind), 8) + slot; if (!there(file)) return true;
    if (held_now(kind, slot)) {
#ifdef ATLASVI_TRACE
        tried(file, "held or marked as used");
#endif
        return false;
    }
#ifdef ATLASVI_TRACE
    { Gone& g = g_gone[g_gone_n.load() % 4096]; (void)parts_of(kind, slot, g); g.when = GetTickCount64(); g_gone_n.fetch_add(1); line(16, static_cast<int>(kind)); ++g_drawn_at[std::clamp(g_drawing.load() + static_cast<int>(at<uint32_t>(0x09C3BE50)), 0, 16)]; }
#endif
#ifdef ATLASVI_TRACE
    hands_before(); fn<uint32_t (*)(uint32_t)>(0x04F665E0)(file); hands_after(kind, slot);
#else
    fn<uint32_t (*)(uint32_t)>(0x04F665E0)(file);
#endif
    return !there(file);
}
bool on_the_stage(uint32_t kind, uint32_t slot) { return (kind == kPlacement || kind == 6) && (list_of<uint16_t>(boxes_of(static_cast<uint8_t>(kind)), 0x18)[slot] & 1); }
// The moments: 0x9D94A0 takes out what waits under a number, 0x9DA980 begins the look through the files (the marks of this picture are complete, and not wiped yet), 0x55AEDA0 says whether anything waits under a number: a
// moment nobody waits for is left out of the frame. They run on the game's helpers, one after the other.
atlasvi::Leavers g_leavers; SRWLOCK g_leavers_lock = SRWLOCK_INIT; std::atomic<uint32_t> g_leavers_wait{0}, g_left{0}; int (*g_take_out)(void*, int) = nullptr; void (*g_begin)(void*) = nullptr; bool (*g_waits)(void*, int) = nullptr; vise_handle_t g_moment_hooks[3]{};
constexpr atlasvi::LeaverGame kLeaverGame{&held_now, &on_the_stage, &take_out, &picture_done};
constexpr uint64_t kTakeOut = 0x009D94A0, kBegin = 0x009DA980, kWaits = 0x055AEDA0; constexpr uint8_t kTakeOutIs[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0xB8, 0x48, 0x80, 0x00, 0x00}, kBeginIs[] = {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8D, 0x7C, 0x24, 0x24}, kWaitsIs[] = {0x48, 0x63, 0xC2, 0x48, 0x8B, 0x84, 0xC1, 0xB0, 0x67, 0x01, 0x00, 0x48, 0x85, 0xC0};
void evict(uint32_t kind, uint32_t slot) // this file should go
{
    const uint32_t file = field<uint32_t>(module_of(kind), 8) + slot; const uint8_t* const e = there(file) ? record_of(file) : nullptr; if (!e) return;
    if (!g_moments) { (void)take_out(kind, slot); return; } // the game does not tell its moments: right away, as before 1.2.5
    const uint32_t moment = field<uint16_t>(e, 0x1A) & 0x1F; AcquireSRWLockExclusive(&g_leavers_lock); g_leavers.add(moment, kind, slot); g_leavers_wait.fetch_or(1u << moment); ReleaseSRWLockExclusive(&g_leavers_lock);
}
void moment_of(uint32_t moment) { if (!picture_done()) return; /* waited for before the lock is taken: our own step may want it meanwhile */ AcquireSRWLockExclusive(&g_leavers_lock); const uint32_t n = g_leavers.come(moment, kLeaverGame); if (!g_leavers.any(moment)) g_leavers_wait.fetch_and(~(1u << moment)); ReleaseSRWLockExclusive(&g_leavers_lock); g_left.fetch_add(n); }
void moment_guarded(uint32_t moment) noexcept { __try { if (moment == 99) { AcquireSRWLockExclusive(&g_leavers_lock); g_leavers.look(kLeaverGame); ReleaseSRWLockExclusive(&g_leavers_lock); } else moment_of(moment); } __except (EXCEPTION_EXECUTE_HANDLER) { ReleaseSRWLockExclusive(&g_leavers_lock); } }
int on_take_out(void* files, int moment) noexcept
{
#ifdef ATLASVI_TRACE
    line(1, moment);
#endif
    if (moment >= 0 && moment < 32 && g_leavers_wait.load(std::memory_order_acquire) >> moment & 1) moment_guarded(static_cast<uint32_t>(moment));
    const int r = g_take_out(files, moment);
#ifdef ATLASVI_TRACE
    line(2, moment);
#endif
    return r;
}
void on_begin(void* files) noexcept
{
#ifdef ATLASVI_TRACE
    line(3, 0);
#endif
    if (g_leavers_wait.load(std::memory_order_acquire) >> atlasvi::Leavers::kDrawn & 1) moment_guarded(99);
    g_begin(files);
#ifdef ATLASVI_TRACE
    line(4, 0);
#endif
}
bool on_waits(void* files, int moment) noexcept { return (moment >= 0 && moment < 32 && g_leavers_wait.load(std::memory_order_acquire) >> moment & 1) || g_waits(files, moment); }
bool hook_moments(const vise_host_api_v1* host)
{
    struct One { uint64_t rva; void* mine; void** was; const uint8_t* is; uint32_t n; } all[] = {{kTakeOut, reinterpret_cast<void*>(&on_take_out), reinterpret_cast<void**>(&g_take_out), kTakeOutIs, sizeof kTakeOutIs}, {kBegin, reinterpret_cast<void*>(&on_begin), reinterpret_cast<void**>(&g_begin), kBeginIs, sizeof kBeginIs}, {kWaits, reinterpret_cast<void*>(&on_waits), reinterpret_cast<void**>(&g_waits), kWaitsIs, sizeof kWaitsIs}};
    bool good = true; for (int i = 0; i < 3; ++i) { vise_hook_desc_v1 d{}; d.size = sizeof d; d.target_rva = all[i].rva; d.detour = all[i].mine; d.original = all[i].was; d.expected = all[i].is; d.expected_len = all[i].n; good = hook::set(host, kName, d, &g_moment_hooks[i]) && good; }
    { vise_hook_desc_v1 d{}; d.size = sizeof d; d.target_rva = kDrawJob; d.detour = reinterpret_cast<void*>(&on_draw_job); d.original = reinterpret_cast<void**>(&g_draw_job); d.expected = kDrawJobIs; d.expected_len = sizeof kDrawJobIs; good = hook::set(host, kName, d, &g_draw_job_hook) && good; }
    return g_moments = good;
}

// The sea's pictures. The game's lists of these squares: square_lists.hpp says why they must be made anew. which: only that grid of the game's, -1: all.
atlasvi::SquareList g_square_lists[16];
constexpr uint64_t kSquareLists = 0x01C9E5E0, kNameNumber = 0x04F66800, kPictureGrid = 0x061FFE40; constexpr uint8_t kSquareListsAre[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0x48, 0x01, 0x00, 0x00};
constexpr uint8_t kNameNumberIs[] = {0x89, 0xC8, 0x48, 0x8B, 0x0D};
uint64_t name_number(uint32_t kind, const char* name) { return fn<uint64_t (*)(uint32_t, const char*)>(kNameNumber)(kind, name); }
bool picture_known(uint64_t number) // the store of the pictures finds a number through its remainder
{
    struct Named { uint64_t number; uint32_t slot, next; }; const uint32_t n = at<uint32_t>(0x0AB42F20); const uint32_t* const first = at<const uint32_t*>(0x0AB42F18); const Named* const all = at<const Named*>(0x0AB42F08);
    if (!n || !first || !all) return false;
    for (uint32_t i = first[number % n], hops = 0; i != UINT32_MAX && hops < 4096; i = all[i].next, ++hops) if (all[i].number == number) return (all[i].slot & 0x3FFFFF) != 0x3FFFFF;
    return false;
}
void list_squares(void* grid) { fn<void (*)(void*)>(kSquareLists)(grid); }
constexpr atlasvi::GridGame kGridGame{&name_number, &picture_known, &list_squares};
uint32_t renew_squares(Plugin* p, int32_t which)
{
    struct One { uint8_t* object; uint32_t key, flags; }; const One* const all = &at<const One>(0x076513C0); const int32_t n = at<int32_t>(0x076514C0); uint32_t done = 0;
    if (std::memcmp(&at<uint8_t>(kSquareLists), kSquareListsAre, sizeof kSquareListsAre) || std::memcmp(&at<uint8_t>(kNameNumber), kNameNumberIs, sizeof kNameNumberIs)) return 0;
    for (int32_t i = 0; i < n && i < 16; ++i) {
        const uint8_t* const holder = which < 0 || which == i ? all[i].object : nullptr; uint8_t* const grid = holder && holder[0x11] == 1 ? field<uint8_t*>(holder, 8) : nullptr;
        if (!grid || field<uint64_t>(grid, 0) != reinterpret_cast<uint64_t>(&at<uint8_t>(kPictureGrid))) continue;
        const uint32_t before = atlasvi::SquareList::map(grid).used;
        if (!g_square_lists[i].renew(grid, kGridGame)) continue;
        ++done; log(p, VISE_LOG_INFO, "the sea's pictures %08X: %u squares on the game's list now, %u before", all[i].key, atlasvi::SquareList::map(grid).used, before);
    }
    return done;
}
// Pictures the game holds from its start to its end are painted over in memory, where they lie: the pieces of a loaded file.
struct Piece { uint8_t* at; size_t from, size; }; // where it lies, how far behind the first part of the file, how long
std::vector<Piece> loaded_pieces(uint32_t kind, uint32_t slot, size_t* first)
{
    uint8_t* const m = static_cast<uint8_t*>(module_of(kind)); uint8_t* const all = field<uint8_t*>(m, 0x38); uint8_t* const object = all ? *reinterpret_cast<uint8_t**>(all + static_cast<size_t>(field<uint32_t>(m, 0x40)) * slot) : nullptr;
    const uint8_t* const map = object ? field<const uint8_t*>(object, 8) : nullptr; std::vector<Piece> out; if (!map || map[8] != 1 || map[9] < 1 || map[9] > 8) return out;
    *first = static_cast<size_t>(field<uint64_t>(map, 0x10) >> 48) * 16; size_t from = 0;
    for (uint32_t i = 0; i < map[9]; ++i) { // a big piece: its size in 64 KB below, the mark on top; a small one: its size in 16 bytes on top
        const uint64_t b = field<uint64_t>(map, 0x18 + 8ull * i); const bool big = b >> 63 != 0; const size_t size = big ? static_cast<size_t>(b & 0xFFFF) << 16 : static_cast<size_t>(b >> 48) * 16;
        out.push_back({reinterpret_cast<uint8_t*>(big ? b & 0x00007FFFFFFF0000ull : b & 0x0000FFFFFFFFFFFFull), from, size}); from += size;
    }
    return out;
}
// Painting the memory is not enough: the graphics card got its copy when the picture was loaded. So the game's own function for a loaded picture (0x325060) is called once more on ours; what
// stood in the picture's object before (it names the old copy, which stays on the card) is kept, see OldCopy.
struct Shown { uint8_t* picture; uint8_t before[0x70]; uint8_t* object; uint32_t slot; }; std::vector<Shown> g_shown;
uint8_t* dictionary(uint32_t slot) { uint8_t* const m = static_cast<uint8_t*>(module_of(5)); uint8_t* const all = field<uint8_t*>(m, 0x38); return all ? *reinterpret_cast<uint8_t**>(all + static_cast<size_t>(field<uint32_t>(m, 0x40)) * slot) : nullptr; }
uint32_t show_again(uint32_t slot, const std::vector<char>& file, size_t first, const Piece& piece, const std::vector<char>& before)
{
    uint8_t* const object = dictionary(slot); if (!object) return 0;
    struct Table { uint64_t counts, zero; struct { uint64_t from, to, size; } part[2]; } table{0x0101, 0, {{reinterpret_cast<uint64_t>(object), reinterpret_cast<uint64_t>(object), first}, {reinterpret_cast<uint64_t>(piece.at), reinterpret_cast<uint64_t>(piece.at), piece.size}}};
    Table* where = &table; uint8_t* const* const list = field<uint8_t* const*>(object, 0x30); const uint16_t count = field<uint16_t>(object, 0x38); uint32_t n = 0;
    for (uint16_t i = 0; i < count && i < 256; ++i) {
        uint8_t* const t = list[i]; const size_t off = static_cast<size_t>(t - object); if (t < object || off + 0x70 > first || field<uint8_t*>(t, 0x28) != t + 0x50) continue;
        const uint64_t from = field<uint64_t>(file.data() + 16 + off, 0x18) - 0x60000000ull - piece.from; if (from >= piece.size) continue;
        const uint64_t bytes = std::min<uint64_t>(static_cast<uint64_t>(field<uint16_t>(t, 0xC) & 0xFFF) * field<uint32_t>(t, 8), piece.size - from);
        if (!std::memcmp(before.data() + from, piece.at + from, static_cast<size_t>(bytes))) continue; // nothing new in it
        Shown one{t, {}, object, slot}; std::memcpy(one.before, t, 0x70); g_shown.push_back(one);
        *reinterpret_cast<uint8_t**>(t + 0x18) = piece.at + from; fn<void (*)(uint8_t*, void*)>(0x00325060)(t, &where); ++n;
    }
    return n;
}

// The game's scripts wake when the player comes near their places in the old land, which lie at the same numbers on every map: cars, a bus and people would stand in the sea. All of them are
// started through this one function; once the player stands in the map it answers "no thread". The phone and the menus do not need it.
uint32_t (*g_start_script)(uint32_t, const void*, uint32_t) = nullptr; std::atomic<uint32_t> g_not_started{0}; vise_handle_t g_start_hook{};
std::atomic<uint32_t> g_last_start{0}, g_bare_ticks{0}; // when the last program was started, by the ticks of the bare map
std::atomic<bool> g_empty_world{false}; // the player is in the map, nothing of the old land may wake up any more
// Two scenes that wake wherever the player is, one in the open sea, one that would then hang in the air: never, from the first second.
constexpr uint32_t kNeverHere[] = {0x315C957C, 0x8D822471};
bool never_here(uint32_t name) noexcept { for (const uint32_t n : kNeverHere) if (n == name) return true; return false; }
// The names that were refused, each noted once: so the log can say which ones they were (as numbers), should something of the game's own be missed.
std::atomic<uint32_t> g_refused[48]{};
void note_refused(uint32_t name) noexcept { for (auto& r : g_refused) { uint32_t was = 0; if (r.load(std::memory_order_relaxed) == name || r.compare_exchange_strong(was, name) || was == name) return; } }
uint32_t on_start_script(uint32_t name, const void* args, uint32_t count) noexcept { if (missions::held_back(name)) return 0; if (!missions::let_in(name) && g_bare_map && (g_empty_world.load(std::memory_order_acquire) || never_here(name))) { ++g_not_started; note_refused(name); if (missions::g_clean) missions::g_held.fetch_add(1, std::memory_order_relaxed); return 0; } g_last_start.store(g_bare_ticks.load(std::memory_order_relaxed), std::memory_order_relaxed); return g_start_script(name, args, count); }
void tell_refused(Plugin* p)
{
    static size_t told = 0; char t[640]; int n = 0; size_t k = told;
    for (; k < std::size(g_refused) && g_refused[k].load(std::memory_order_relaxed) && n < 600; ++k) n += std::snprintf(t + n, sizeof t - static_cast<size_t>(n), " %08X", g_refused[k].load(std::memory_order_relaxed));
    if (k > told) { log(p, VISE_LOG_INFO, "scripts of the old land that were not started:%s", t); told = k; }
}
bool hook_starts(const vise_host_api_v1* host)
{
    static constexpr uint8_t start[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x40};
    vise_hook_desc_v1 d{}; d.size = sizeof d; d.target_rva = 0x03DDF4F0; d.detour = reinterpret_cast<void*>(&on_start_script); d.original = reinterpret_cast<void**>(&g_start_script); d.expected = start; d.expected_len = sizeof start;
    return hook::set(host, kName, d, &g_start_hook);
}
// The groups that put people and cars at fixed places (1,492 of them): the ones that are on are switched off.
uint32_t switch_groups_off()
{
    uint32_t n = 0;
    __try {
        const uint32_t count = at<uint16_t>(0x0A951D10); void** const table = at<void**>(0x0A951D08); const auto set = fn<void (*)(int32_t, uint8_t)>(0x011207D0); if (!table) return 0;
        for (uint32_t i = 0; i < count; ++i) if (table[i] && field<uint8_t>(table[i], 0xED)) { set(static_cast<int32_t>(i), 0); ++n; }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return n;
}

// The little shapes of the old shops on the big map: a list of 671 {number of the drawing, box, turn}; the drawing is a dictionary of the same number, the box opens the card under the mouse.
// The drawings are taken out of the game's index and the boxes go 200 km farther east.
constexpr float kFarEast = 200000.f; bool g_shops_away = false;
uint32_t move_shops(float by, std::vector<uint64_t>& numbers)
{
    uint8_t* const map = at<uint8_t*>(0x07BC7EA0); if (!map) return 0; const uint32_t groups = field<uint32_t>(map, 0x98); uint8_t* const t = field<uint8_t*>(map, 0xA0); if (!t || groups > 4096) return 0;
    uint32_t n = 0; constexpr uint32_t kStep = 16 + 16 * 96;
    for (uint32_t g = 0; g < groups; ++g) for (uint32_t i = 0; i < 16; ++i) {
        uint8_t* const b = t + kStep * g; if (b[i] & 0x80) continue; uint8_t* const e = b + 16 + 96 * i;
        *reinterpret_cast<float*>(e + 16) += by; *reinterpret_cast<float*>(e + 32) += by; numbers.push_back(field<uint64_t>(e, 0)); ++n;
    }
    return n;
}
void shops_away(Plugin* p)
{
    void* const m = module_of(0x04); if (!m || g_shops_away) return; std::vector<uint64_t> numbers; const uint32_t moved = move_shops(kFarEast, numbers); if (!moved) return; g_shops_away = true;
    const uint32_t n = field<uint32_t>(m, 0x98), cap = field<uint32_t>(m, 0x10); const bool wide = method<bool (*)(void*)>(m, 0xC8)(m); const uint32_t step = wide ? 4 : 3; uint32_t hidden = 0; // {number (one word or two), slot, next}
    uint32_t* const e = field<uint32_t*>(m, 0x80); const uint32_t* const bucket = field<const uint32_t*>(m, 0x90); if (!e || !bucket || !n) return;
    for (const uint64_t q : numbers) for (uint32_t k = bucket[wide ? static_cast<uint32_t>(q % n) : static_cast<uint32_t>(q) % n]; k < cap; k = e[step * k + step - 1]) {
        uint32_t* const x = e + step * k; if (wide ? field<uint64_t>(x, 0) != q : *x != static_cast<uint32_t>(q)) continue;
        ++hidden; *x ^= 0x5A5A5A5Au; break;
    }
    log(p, VISE_LOG_INFO, "bare map: %u shops of the old land put away (%u drawings)", moved, hidden);
}


// The game's icons. Its mark "hidden" does not last: opening the big map makes many icons anew. So every icon that stands at a fixed place is moved 200 km east, looked after at every tick. A
// waypoint (its own style) stays where it is, and so does an icon of a mod's own (a look VISE made). Icons that hang on an area (story starts, treasure circles, zones) get their place from the area, so moving them does not help: they are made
// size 0 instead. The areas themselves are painted too (see-through shapes with a border and a card under the mouse): the place's area number (+0x20) becomes 0.
uint32_t g_areas_put_away = 0;
bool hangs_on_an_area(uint64_t kind) { return kind == 0x06197590 || kind == 0x061976A0 || kind == 0x066247C0 || (kind >= 0x066248D0 && kind <= 0x06624E20 && (kind - 0x066248D0) % 0x110 == 0); }
// The white line round the district the player is in: a drawing the map keeps until another district is entered; its counts are at +0x58 and +0x64.
void hide_line()
{
    __try { if (uint8_t* const m = at<uint8_t*>(0x07BC7EA8)) *reinterpret_cast<uint32_t*>(m + 0x58) = *reinterpret_cast<uint32_t*>(m + 0x64) = 0; } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
// Icons that hang on a thing (class 0x06197250: the player's arrow, the marker, cars, people) stay, except those of cars the save left in the old land: see own_cars.hpp.
OwnCars g_own_cars; constexpr uint64_t kPlayer = 0x0AB56E38; // the player's figure
struct Spot { float x, y, z; };
Spot spot_of(const uint8_t* thing) // every thing has its place at +0x70: x and y as a rest, z, and then how many times 32 m go to x and to y (the game's own function: 0x4DC3790)
{
    return {field<float>(thing, 0x70) + 32.f * field<int16_t>(thing, 0x7C), field<float>(thing, 0x74) + 32.f * field<int16_t>(thing, 0x7E), field<float>(thing, 0x78)};
}
constexpr uint32_t kOwnCars[] = {0xD5287ECC, 0xAC6A6B7B, 0x030DFBBF, 0x243F1DF5, 0x3965F3EC, 0x41B6ED57, 0x456F5453, 0x4C022F17, 0x7AF2A916, 0x89279A0E, 0x8B2973EB, 0x9EB37F73, 0xA19A6223, 0xA2B3F636, 0xAD487746, 0xAD99477D, 0xF2EDB419, 0xF3FE7884}; // an own car, and the kinds of it in the game's icon book
bool of_the_save(const uint8_t* icon, const uint8_t* place) // a car's icon that hangs on the car itself (+0x4A: 1 = a car, 2 = a person)
{
    const uint32_t looks = field<uint32_t>(icon, 0x44); const uint32_t* const look = field<const uint32_t*>(icon, 0x48);
    if (field<uint8_t>(place, 0x4A) != 1 || !look || looks >= 64) return false; // never a person's: 3EA0A440 on number 1 of the people is the player's own arrow
    for (uint32_t k = 0; k < looks; ++k) for (const uint32_t own : kOwnCars) if (look[k] == own) return true;
    return false;
}
// An icon that is put away still belongs to its kind's row of the big map: the lists at the map's left name every icon of a row's category (+0x110), so the whole old land could be read
// there, shops, stops and the story's places, with a card for each, and choosing one showed its icon. Without a category an icon is in no list, and without a look (+0x44: how many) it is
// drawn on no big map and found under no mouse. The corner map still drew some at its edge, from what else hangs on such an icon (a round mark with a letter for the story's next
// task): so the icon's own "shown" mark goes too (+0x114, the lowest bit; without it the icon is drawn nowhere). The game gives all three anew when it makes an icon again, so this
// is done at every tick like the rest.
void out_of_the_lists(uint8_t* icon)
{
    if (uint32_t* const category = reinterpret_cast<uint32_t*>(icon + 0x110); *category) *category = 0;
    if (uint32_t* const looks = reinterpret_cast<uint32_t*>(icon + 0x44); *looks) *looks = 0;
    if (uint32_t* const shown = reinterpret_cast<uint32_t*>(icon + 0x114); *shown & 1) *shown &= ~1u;
}
// The four points of the compass are icons at fixed places too, 50 km out along the two axes; the corner map draws its "N" from the northern one. They are no part of the old land:
// they stay where they are, as they are. (Put far east with the rest, as it was until 1.0.3, the "N" pointed east-north-east.)
bool compass_point(float x, float y) { return (x == 0.f && (y == 50000.f || y == -50000.f)) || (y == 0.f && (x == 50000.f || x == -50000.f)); }
constexpr uint32_t kWaypointLook = 0x85C4987B, kModLooks = 0x4D53544C, kModLookCount = 64; // BLIP_STYLE_WAYPOINT; the looks VISE gives a mod's own icons
bool own_look(uint32_t look) { return look == kWaypointLook || look - kModLooks < kModLookCount; }
uint32_t g_small_of[8192]; uint64_t g_size[8192]; // the icons of the save's cars that were made small, and how big they were
uint32_t put_icons_away() // how many were put away this time
{
    uint32_t n = 0; hide_line();
    __try {
        if (const uint8_t* const me = at<const uint8_t*>(kPlayer)) { const Spot at_ = spot_of(me); g_own_cars.player(at_.x, at_.y, at_.z); } else g_own_cars.forget();
        const uint8_t* const pool = at<const uint8_t*>(0x07BC6828); if (!pool || field<uint32_t>(pool, 8) != 0x150) return 0; // another build: hands off
        uint8_t* const first = field<uint8_t*>(pool, 0); const uint32_t size = field<uint32_t>(pool, 0xC), used = field<uint32_t>(pool, 0x30); const uint32_t* const marks = field<const uint32_t*>(pool, 0x28); if (!first || !marks || size > 8192) return 0;
        for (uint32_t i = 0; i < size; ++i) {
            const uint32_t mark = marks[i]; if (used & ~mark) continue;
            uint8_t* const icon = first + 0x150ull * i; const uint32_t number = i << 8 | (mark >> 24 & 0x7F); if (field<uint32_t>(icon, 0x140) != number) continue;
            uint8_t* const place = field<uint8_t*>(icon, 0xB0); if (!place) continue; const uint64_t kind = field<uint64_t>(place, 0) - g_base;
            if (hangs_on_an_area(kind)) {
                uint64_t* const size_now = reinterpret_cast<uint64_t*>(icon + 0xE8);
                if (kind == 0x066247C0) { float* const round = reinterpret_cast<float*>(place + 0x20); if (*round < 50000.f) *round += kFarEast; }
                else if (uint32_t* const area = reinterpret_cast<uint32_t*>(place + 0x20); *area) { *area = 0; ++g_areas_put_away; }
                if (*size_now) { *size_now = 0; ++n; }
                out_of_the_lists(icon);
                continue;
            }
            if (kind == 0x06197250 && of_the_save(icon, place)) {
                // When the game makes a saved car near the player, the car's icon slides from its old place to the car within a quarter of a second (+0x10: from where, +8: how much is left). Its old
                // place is the one put far east, and a hidden icon stops in the middle of its slide. So the slide is ended and the true place written down.
                const auto where = method<bool(__fastcall*)(const uint8_t*, float*)>(place, 0x28); // the game's own "where is it": the car, or where it stood last
                if (float* const last = reinterpret_cast<float*>(place + 0x10); last[0] > 50000.f) {
                    *reinterpret_cast<uint32_t*>(place + 8) = 0; alignas(16) float now[4]{}; where(place, now); if (now[0] > 50000.f) now[0] -= kFarEast;
                    if (now[0] != 0 || now[1] != 0) for (int k = 0; k < 3; ++k) last[k] = now[k];
                }
                alignas(16) float spot[4]{}; where(place, spot);
                uint64_t* const size_now = reinterpret_cast<uint64_t*>(icon + 0xE8);
                if (!g_own_cars.shows(spot[0], spot[1], spot[2])) { if (*size_now) { g_small_of[i] = number; g_size[i] = *size_now; *size_now = 0; ++n; } }
                else { if (!*size_now && g_small_of[i] == number) { *size_now = g_size[i]; ++n; } g_small_of[i] = 0; }
                continue;
            }
            if (kind != 0x066E0090) continue; // stands at a fixed place
            float* const x = reinterpret_cast<float*>(place + 0x10); bool stays = false;
            if (compass_point(x[0], x[1])) continue;
            if (compass_point(x[0] - kFarEast, x[1])) { x[0] -= kFarEast; ++n; continue; } // one that was put away: back to its place
            const uint32_t looks = field<uint32_t>(icon, 0x44); const uint32_t* const look = field<const uint32_t*>(icon, 0x48);
            for (uint32_t k = 0; look && looks < 64 && k < looks && !stays; ++k) stays = own_look(look[k]); // the player's own waypoint and marks, and a mod's icons
            if (!stays && *x <= 50000.f) { *x += kFarEast; ++n; }
            else if (stays && *x > 50000.f) { *x -= kFarEast; ++n; }
            if (!stays) out_of_the_lists(icon);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return n;
}

// All vehicles there are, near or far: the handles of the new ones go to the map's script ("atlasvi:cars" {"list":"<32 hex digits>..."}), which puts them away. A script by itself is only told
// about those near the player. The handle comes from the game's own function (the last step of GET_CLOSEST_VEHICLE). One on a road or thing of AtlasVI's stays, also when it leaves later.
struct Handle { uint64_t a, b; }; Handle g_cars_told[4096]{}; uint32_t g_cars_known = 0;
uint32_t new_cars(char* out, uint32_t room)
{
    uint32_t n = 0;
    __try {
        const uint8_t* const pool = at<const uint8_t*>(0x0ABBE8C8); if (!pool) return 0;
        uint8_t* const store = field<uint8_t*>(pool, 0); const uint32_t step = field<uint32_t>(pool, 8), cap = field<uint32_t>(pool, 12), full = field<uint32_t>(pool, 0x30); const uint32_t* const marks = field<const uint32_t*>(pool, 0x28);
        if (!store || !marks || cap > 65536) return 0;
        for (uint32_t i = 0; i < cap && n + 33 < room; ++i) {
            if (full & ~marks[i]) continue;
            alignas(16) Handle h{}; fn<void (*)(void*, Handle*, int32_t)>(0x002A6520)(store + static_cast<size_t>(step) * i, &h, 2);
            if (!h.a) continue;
            bool known = false; const uint32_t have = g_cars_known < 4096 ? g_cars_known : 4096;
            for (uint32_t k = 0; k < have && !known; ++k) known = g_cars_told[k].a == h.a && g_cars_told[k].b == h.b;
            if (known) continue;
            const uint8_t* const body = field<const uint8_t*>(store + static_cast<size_t>(step) * i, 0x80);
            if (!body || (field<float>(body, 0xF0) == 0 && field<float>(body, 0xF4) == 0)) continue; // just being made, it has no place yet: looked at again later
            if (g_allowed.at(field<float>(body, 0xF0), field<float>(body, 0xF4), field<float>(body, 0xF8))) { g_cars_told[g_cars_known++ % 4096] = h; continue; }
            g_cars_told[g_cars_known++ % 4096] = h;
            const uint8_t* const b = reinterpret_cast<const uint8_t*>(&h);
            for (int k = 0; k < 16; ++k) { out[n++] = "0123456789abcdef"[b[k] >> 4]; out[n++] = "0123456789abcdef"[b[k] & 15]; }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    out[n] = 0; return n;
}
void tell_cars(Plugin* p)
{
    static char list[4096], text[4200]; if (!new_cars(list, sizeof list) || !p->host->emit_event) return;
    const int n = std::snprintf(text, sizeof text, "{\"list\":\"%s\"}", list);
    if (n > 0) (void)p->host->emit_event(p->host->ctx, view("atlasvi:cars"), {text, static_cast<size_t>(n)}, VISE_EVENT_EMIT_DEFERRED | VISE_EVENT_EMIT_EXCLUDE_SELF);
}

// A list can stand in memory without a type list it needs: at the start the game fetches the type list out of its pack, then a changed file of the same name is made known and the loaded one is
// thrown away; nobody asks for it again. The colder the start, the more of them (list_healer.hpp).
int lists_without_types(uint32_t* out, int room) noexcept
{
    int n = 0;
    __try {
        void* const m = module_of(kPlacement), * const t = module_of(0x4A); if (!m || !t) return 0;
        const uint8_t* const data = field<const uint8_t*>(m, 0x38), * const types = field<const uint8_t*>(t, 0x38); const uint16_t* const flags = list_of<uint16_t>(boxes_of(kPlacement), 0x18);
        const uint32_t step = field<uint32_t>(m, 0x40), used = std::min(field<uint32_t>(m, 0x48), field<uint32_t>(m, 0x10)), type_step = field<uint32_t>(t, 0x40), type_used = field<uint32_t>(t, 0x48), id = field<uint32_t>(t, 0xC);
        if (!data || !types || !flags || step < 0x20 || type_step < 8) return 0;
        for (uint32_t i = 0; i < used && n < room; ++i) {
            if (!(flags[i] & 1)) continue;
            const uint8_t* const r = data + static_cast<size_t>(step) * i; const uint32_t c = field<uint32_t>(r, 8); const uint32_t* const need = field<const uint32_t*>(r, 0x10); if (!need || c > 64) continue;
            for (uint32_t k = 0; k < c; ++k) if (const uint32_t slot = need[k] & 0x3FFFFF; need[k] >> 22 == id && slot < type_used && !field<uint64_t>(types + static_cast<size_t>(type_step) * slot, 0)) { out[n++] = i; break; }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
    return n;
}
// What the streamer says about such a list and the type list it misses (holders, state), so that a log can tell how it came about.
void tell_missing(Plugin* p, uint32_t slot) noexcept
{
    uint32_t type = UINT32_MAX, words[2][4]{}, file[2]{};
    __try {
        void* const m = module_of(kPlacement), * const t = module_of(0x4A); const uint8_t* const r = field<const uint8_t*>(m, 0x38) + static_cast<size_t>(field<uint32_t>(m, 0x40)) * slot; const uint8_t* const types = field<const uint8_t*>(t, 0x38);
        const uint32_t c = field<uint32_t>(r, 8), id = field<uint32_t>(t, 0xC), step = field<uint32_t>(t, 0x40), used = field<uint32_t>(t, 0x48); const uint32_t* const need = field<const uint32_t*>(r, 0x10);
        for (uint32_t k = 0; k < c && c <= 64; ++k) if (const uint32_t s = need[k] & 0x3FFFFF; need[k] >> 22 == id && s < used && !field<uint64_t>(types + static_cast<size_t>(step) * s, 0)) { type = s; break; }
        file[0] = field<uint32_t>(m, 8) + slot; file[1] = field<uint32_t>(t, 8) + (type == UINT32_MAX ? 0 : type);
        for (int i = 0; i < 2; ++i) if (const uint8_t* const e = record_of(file[i])) { words[i][0] = field<uint16_t>(e, 0xC); words[i][1] = field<uint16_t>(e, 0x14); words[i][2] = field<uint16_t>(e, 0x18); words[i][3] = field<uint16_t>(e, 0x1A); }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    log(p, VISE_LOG_INFO, "place %u stands without type list %u: holders %u %u marks %04X state %04X, the type list: holders %u %u marks %04X state %04X, in memory %d %d; it is taken off the stage and read anew", slot, type,
        words[0][0], words[0][1], words[0][2], words[0][3], words[1][0], words[1][1], words[1][2], words[1][3], file[0] && there(file[0]) ? 1 : 0, file[1] && there(file[1]) ? 1 : 0);
}
constexpr uint64_t kAskFor = 0x04FEFC40; constexpr uint8_t kAskForIs[] = {0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x89, 0xD6, 0xBA, 0x00, 0x00, 0x00, 0x80, 0xF0, 0x0F, 0xC1};
uint32_t list_file(uint32_t slot) { return field<uint32_t>(module_of(kPlacement), 8) + slot; }
bool list_on_stage(uint32_t slot) { return list_of<uint16_t>(boxes_of(kPlacement), 0x18)[slot] & 1; }
bool list_in_memory(uint32_t slot) { return there(list_file(slot)); }
void list_drop(uint32_t slot) { evict(kPlacement, slot); }
float list_reach(uint32_t slot, const float* set) { float& r = list_of<float>(boxes_of(kPlacement), 0x80)[slot]; const float was = r; if (set) r = *set; return was; }
void list_bring(uint32_t slot) // the type lists this list misses are asked for and held for the rest of the game, the way the game holds those of its props
{
    static uint32_t held[128]; static int held_n = 0;
    if (std::memcmp(&at<uint8_t>(kAskFor), kAskForIs, sizeof kAskForIs)) return;
    void* const m = module_of(kPlacement), * const t = module_of(0x4A); const uint8_t* const r = field<const uint8_t*>(m, 0x38) + static_cast<size_t>(field<uint32_t>(m, 0x40)) * slot, * const types = field<const uint8_t*>(t, 0x38);
    const uint32_t c = field<uint32_t>(r, 8), id = field<uint32_t>(t, 0xC), step = field<uint32_t>(t, 0x40), used = field<uint32_t>(t, 0x48); const uint32_t* const need = field<const uint32_t*>(r, 0x10);
    for (uint32_t k = 0; need && c <= 64 && k < c && held_n < 128; ++k)
        if (const uint32_t s = need[k] & 0x3FFFFF; need[k] >> 22 == id && s < used && !field<uint64_t>(types + static_cast<size_t>(step) * s, 0)) { held[held_n] = 0x0FFFFFFF; fn<void (*)(uint32_t*, uint32_t, uint32_t)>(kAskFor)(&held[held_n++], field<uint32_t>(t, 8) + s, 2); }
}
atlasvi::ListHealer g_healer; uint32_t g_healed = 0, g_healing_told = 0;
void heal_lists(Plugin* p)
{
    if (!list_of<float>(boxes_of(kPlacement), 0x80) || !list_of<uint16_t>(boxes_of(kPlacement), 0x18)) return;
    constexpr atlasvi::ListGame game{&lists_without_types, &list_on_stage, &list_in_memory, &list_drop, &list_reach, &list_bring};
    static bool busy = false; static int calm = 0; const auto n = g_healer.look(game, [p](uint32_t slot) { if (++g_healing_told <= 3) tell_missing(p, slot); }); g_healed += n.healed; busy |= n.begun != 0; calm = n.quiet ? calm + 1 : 0;
    if (n.stuck) log(p, VISE_LOG_WARN, "%u lists without a type list could not be let go (place %u)", n.stuck, n.last);
    if (n.given_up) log(p, VISE_LOG_WARN, "%u lists still have no type list after three times, they are left as they are (place %u)", n.given_up, n.last);
    if (busy && calm >= 12) { // told six seconds after the last one was let go: they are being read until then
        busy = false; uint32_t still[64]; const int c = lists_without_types(still, 64);
        log(p, c ? VISE_LOG_WARN : VISE_LOG_INFO, "%u lists had lost their type list, %u read anew, %d still without one%s", g_healing_told, g_healed, c, c == 64 ? " or more" : "");
    }
}

// The townsfolk with a plan for the day (the game's persistent characters) come with their own cars and boats. Their book [0x0A9EC8E8] has a mark at +0x10 "nobody new comes"; the game's own
// setter (0x05EBD4D0, behind PERSCHAR::_PAUSE_ALL_PERSCHAR_SPAWNING) writes nothing else. Who is there already stays until the player is far away. True when the mark had to be set.
constexpr uint64_t kFolk = 0x0A9EC8E8, kFolkSet = 0x05EBD4D0; constexpr uint8_t kFolkSetIs[] = {0x48, 0x8B, 0x05, 0x11, 0xF4, 0xB2, 0x04, 0x38, 0x48, 0x10};
bool hold_folk()
{
    static const bool known = !std::memcmp(&at<uint8_t>(kFolkSet), kFolkSetIs, sizeof kFolkSetIs); uint8_t* const book = known ? at<uint8_t*>(kFolk) : nullptr;
    if (!book || book[0x10] == 1) return false;
    book[0x10] = 1; return true;
}

// The old land's zones with a light mood (area lists: "no sea in here" over cellars and tunnels, "less detail here", "no wind here"; more than 8,000 of them): the game hands every zone the
// camera stands in to 0x05361D00, which takes the zone's moods up. On another map none of them counts: in some places the whole sea would be gone.
constexpr uint64_t kZoneMood = 0x05361D00; constexpr uint8_t kZoneMoodIs[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57, 0x53, 0x48, 0x81, 0xEC, 0x28, 0x01, 0x00, 0x00};
using ZoneMood = uint64_t (*)(void*, void*); ZoneMood g_zone_mood{}; vise_handle_t g_zone_hook{}; std::atomic<bool> g_no_zones{false}; std::atomic<uint32_t> g_zones_out{0};
uint64_t on_zone_mood(void* who, void* zone) noexcept
{
    if (g_no_zones.load(std::memory_order_relaxed)) { g_zones_out.fetch_add(1, std::memory_order_relaxed); return 0; } // 0: the next zone, as the function itself always answers
    return g_zone_mood(who, zone);
}
bool hook_zones(const vise_host_api_v1* host)
{
    vise_hook_desc_v1 d{}; d.size = sizeof d; d.target_rva = kZoneMood; d.detour = reinterpret_cast<void*>(&on_zone_mood); d.original = reinterpret_cast<void**>(&g_zone_mood); d.expected = kZoneMoodIs; d.expected_len = sizeof kZoneMoodIs;
    return hook::set(host, kName, d, &g_zone_hook);
}

// AtlasVI's Build button (live_swap.hpp says how it goes): event "atlasvi:swap" {"folder":"<a folder with new files>","lines":"<what to do with them>"}, both written by AtlasVI's builder; the
// answer is "atlasvi:swapped" {"files":n,"left":n,"lists":n,"ms":n,"error":""} (left: files something still holds, they show their old shape until it lets go).
atlasvi::LiveSwap g_swap; SRWLOCK g_swap_lock = SRWLOCK_INIT; std::string g_swap_folder, g_swap_lines; std::atomic<bool> g_swap_asked{false}; vise_handle_t g_swap_hook{}; uint64_t g_swap_since = 0;
bool text_of(std::string_view t, const char* key, std::string& out) // a text out of the event's {"key":"..."}
{
    char k[32]; std::snprintf(k, sizeof k, "\"%s\"", key); size_t i = t.find(k); if (i == t.npos) return false;
    i = t.find_first_not_of(" \t:", i + std::strlen(k)); if (i == t.npos || t[i] != '"') return false;
    out.clear();
    for (++i; i < t.size() && t[i] != '"'; ++i) {
        if (t[i] != '\\') { out += t[i]; continue; }
        if (++i >= t.size() || (t[i] != '\\' && t[i] != '/' && t[i] != '"')) return false; // no other marks in a path
        out += t[i];
    }
    return i < t.size() && !out.empty() && out.size() < 600;
}
void VISE_CALL on_swap(void*, vise_str_view_t, vise_str_view_t payload)
{
    const std::string_view t(payload.data ? payload.data : "", payload.len); std::string folder, lines; const bool good = text_of(t, "folder", folder) && text_of(t, "lines", lines);
    AcquireSRWLockExclusive(&g_swap_lock); g_swap_folder = good ? folder : ""; g_swap_lines = good ? lines : ""; ReleaseSRWLockExclusive(&g_swap_lock); g_swap_asked.store(true, std::memory_order_release);
}
uint32_t swap_file(uint32_t kind, uint32_t slot) { return field<uint32_t>(module_of(kind), 8) + slot; }
#ifdef ATLASVI_TRACE
uint32_t swap_slot(uint32_t kind, uint64_t number, uint32_t brief) { const uint32_t s = slot_for(kind, number, brief); if (s != UINT32_MAX && !name_of(kind, s) && g_named_n.load() < 8192) { g_named[g_named_n.load()] = {kind, s, number}; g_named_n.fetch_add(1); } return s; }
#else
uint32_t swap_slot(uint32_t kind, uint64_t number, uint32_t brief) { return slot_for(kind, number, brief); }
#endif
atlasvi::LooseBook g_loose; // the numbers of loose files our exchanges used and may use again
uint32_t swap_announce(const char* path)
{
    uint8_t* const reader = at<uint8_t*>(kLooseReader); const uint32_t before = atlasvi::LooseBook::used(reader); const uint16_t raw = method<uint16_t (*)(void*, const char*)>(reader, 0x2A8)(reader, path); if (raw == 0xFFFF) return UINT32_MAX;
    if (raw < before) return raw; // the game knew this path already
    fn<void (*)(void*)>(kLock)(&at<uint8_t>(kLooseLock)); const uint32_t n = g_loose.settle(reader, raw); fn<void (*)(void*)>(kUnlock)(&at<uint8_t>(kLooseLock)); return n;
}
uint32_t swap_room() { return g_loose.room(at<uint8_t*>(kLooseReader)); }
bool swap_there(uint32_t kind, uint32_t slot) { return there(swap_file(kind, slot)); }
bool swap_wanted(uint32_t kind, uint32_t slot) { return list_of<uint16_t>(boxes_of(static_cast<uint8_t>(kind)), 0x18)[slot] & 1; }
float swap_reach(uint32_t kind, uint32_t slot, const float* set) { float& r = list_of<float>(boxes_of(static_cast<uint8_t>(kind)), 0x80)[slot]; const float was = r; if (set) r = *set; return was; }
void swap_drop(uint32_t kind, uint32_t slot) { evict(kind, slot); }
bool swap_put(uint32_t kind, uint32_t slot, uint32_t raw)
{
    const uint32_t file = swap_file(kind, slot), was = handle_at(file); uint32_t f = file; fn<void (*)(uint32_t*, uint32_t)>(kSetHandle)(&f, raw); if (was != raw) g_loose.replaced(was);
    void* const reader = at<void*>(kLooseReader); fn<void (*)(uint32_t, uint8_t)>(kSetResource)(file, method<uint8_t (*)(void*, uint32_t)>(reader, 0x308)(reader, raw)); return handle_at(file) == raw;
}
void swap_box(uint32_t kind, uint32_t slot, const float* middle, const uint32_t* size)
{
    uint8_t* const b = boxes_of(static_cast<uint8_t>(kind)); for (size_t c = 0; c < 3; ++c) list_of<float>(b, 0x50 + 0x10 * c)[slot] = middle[c];
    if (b[0x24]) list_of<uint32_t>(b, 0x30)[slot] = size[0]; else std::memcpy(list_of<uint32_t>(b, 0x40) + 3ull * slot, size, 12);
}
int swap_users(uint32_t kind, uint32_t slot, uint32_t* out, int room) // the lists in memory or on the stage that name this type list, or this list as their parent
{
    void* const m = module_of(kPlacement), * const t = module_of(kind); const uint8_t* const data = field<const uint8_t*>(m, 0x38); const uint32_t step = field<uint32_t>(m, 0x40), used = std::min(field<uint32_t>(m, 0x48), field<uint32_t>(m, 0x10));
    const uint32_t handle = field<uint32_t>(t, 0xC) << 22 | slot; int n = 0; if (!data || step < 0x20) return 0;
    for (uint32_t i = 0; i < used && n < room; ++i) {
        const uint8_t* const r = data + static_cast<size_t>(step) * i; const uint32_t c = field<uint32_t>(r, 8); const uint32_t* const need = field<const uint32_t*>(r, 0x10); if (!need || c > 64) continue;
        for (uint32_t k = 0; k < c; ++k) if (need[k] == handle) { if (swap_there(kPlacement, i) || swap_wanted(kPlacement, i)) out[n++] = i; break; }
    }
    return n;
}
uint32_t swap_sign(uint32_t kind, uint32_t raw)
{
    void* const m = module_of(kind); if (field<uint32_t>(m, 0x48) >= field<uint32_t>(m, 0x10)) return UINT32_MAX;
    uint32_t file = UINT32_MAX; fn<uint32_t* (*)(uint32_t*, uint32_t)>(kSignIn)(&file, raw); file &= 0x0FFFFFFF; return file == 0x0FFFFFFF ? UINT32_MAX : file - field<uint32_t>(m, 8);
}
// The dots of a file over the picture the game has loaded, and a new copy for the graphics card. The old copy is let go of two seconds later, when no picture on its way to the screen can need
// it any more: the game's own function takes what it needs out of the 0x70 bytes that name the copy, so it works on what we kept of them. (The last piece of a file may be filled up to 64 KB.)
struct OldCopy { uint8_t named[0x70]; uint64_t when; }; std::vector<OldCopy> g_old_copies;
bool swap_paint(uint32_t kind, uint32_t slot, const char* path)
{
    size_t first = 0, size = 0; const std::vector<Piece> pieces = loaded_pieces(kind, slot, &first); if (pieces.empty()) return false; for (const Piece& i : pieces) size += i.size;
    wchar_t wide[600]; std::vector<char> file; if (!MultiByteToWideChar(CP_UTF8, 0, path, -1, wide, 600) || !read_file(wide, file) || !size || file.size() < 16 + first + size || file.size() >= 16 + first + size + 0x10000) return false;
    for (const Piece& i : pieces) {
        const std::vector<char> before(i.at, i.at + i.size); std::memcpy(i.at, file.data() + 16 + first + i.from, i.size); const size_t had = g_shown.size(); (void)show_again(slot, file, first, i, before);
        for (size_t k = had; k < g_shown.size(); ++k) { OldCopy o; std::memcpy(o.named, g_shown[k].before, sizeof o.named); o.when = GetTickCount64(); g_old_copies.push_back(o); }
        g_shown.resize(had);
    }
    return true;
}
void drop_old_copies()
{
    if (g_old_copies.empty() || GetTickCount64() - g_old_copies.front().when < 2000) return;
    alignas(16) uint8_t named[0x70]; std::memcpy(named, g_old_copies.front().named, sizeof named); g_old_copies.erase(g_old_copies.begin());
    if (named[0x44] & 0x40 || named[0x45] & 4 || !field<uint64_t>(named, 0x20)) return; // it lies in memory of its own (the game's function stops on that, or gives the memory away) or there was none
    fn<void (*)(uint8_t*)>(0x04FB0460)(named);
}
atlasvi::WaveList g_beaches[2]; int g_beach = 0; // two, so that the game may still look at the old one while the next is read
bool swap_beach(const char* path)
{
    wchar_t wide[600]; std::vector<char> text; atlasvi::WaveList& next = g_beaches[g_beach ^ 1]; if (!MultiByteToWideChar(CP_UTF8, 0, path, -1, wide, 600) || !read_file(wide, text)) return false;
    void** const now = &at<void*>(0x07C84630); (void)next.swap(now, false); if (!next.read(text.data(), text.size())) return false;
    atlasvi::WaveList& last = g_beaches[g_beach]; (void)last.swap(now, false); if (!next.swap(now, true)) return false;
    g_beach ^= 1; return true;
}
int64_t g_swap_frame = 0; uint64_t g_swap_marks[8]{}; // when this frame's work began; when each part of the exchange began
bool swap_time() { LARGE_INTEGER now, per; QueryPerformanceCounter(&now); QueryPerformanceFrequency(&per); return (now.QuadPart - g_swap_frame) * 1000 < 5 * per.QuadPart; } // five thousandths of a second a frame
void swap_squares() { (void)renew_squares(g_plugin.load(std::memory_order_acquire), -1); }
// The big pictures the squares round the viewer are copied into (copied_squares.hpp). The drawing function must be the one we know, else nothing is touched.
atlasvi::CopiedSquares g_copied[16];
constexpr uint64_t kCopySquares = 0x00BDB130; constexpr uint8_t kCopySquaresIs[] = {0x55, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x53, 0x48, 0x81, 0xEC, 0x18, 0x01, 0x00, 0x00};
bool swap_copies(atlasvi::Copies what, const uint32_t* slots, size_t count)
{
    using atlasvi::Copies; struct One { uint8_t* object; uint32_t key, flags; }; const One* const all = &at<const One>(0x076513C0); const int32_t n = at<int32_t>(0x076514C0); bool good = what == Copies::there; uint32_t cells = 0;
    if (std::memcmp(&at<uint8_t>(kCopySquares), kCopySquaresIs, sizeof kCopySquaresIs)) return good;
    std::vector<uint32_t> sorted(slots, slots + count); std::sort(sorted.begin(), sorted.end());
    for (int32_t i = 0; i < n && i < 16; ++i) {
        const uint8_t* const holder = all[i].object; uint8_t* const grid = holder && holder[0x11] == 1 ? field<uint8_t*>(holder, 8) : nullptr;
        if (!grid || field<uint64_t>(grid, 0) != reinterpret_cast<uint64_t>(&at<uint8_t>(kPictureGrid))) continue;
        if (what == Copies::bring || what == Copies::over) { g_copied[i].look(grid, what == Copies::bring); continue; }
        atlasvi::CopiedSquares::each(grid, sorted.data(), sorted.size(), [&](uint32_t* entry) {
            if (what == Copies::there) good &= swap_there(5, *entry & atlasvi::CopiedSquares::kNumber); else { atlasvi::CopiedSquares::strike(entry); good = true; ++cells; }
        });
    }
    if (what == Copies::again) log(g_plugin.load(std::memory_order_acquire), VISE_LOG_INFO, "BUILT GROUND: %u squares of the sea round the viewer are copied again", cells);
    return good;
}
constexpr atlasvi::SwapGame kSwapGame{&swap_slot, &swap_announce, &swap_there, &swap_wanted, &swap_reach, &swap_drop, &swap_put, &swap_box, &swap_users, &swap_room, &swap_sign, &swap_paint, &swap_beach, &swap_squares, &swap_time, &swap_copies};
void swap_told(Plugin* p)
{
    const auto& n = g_swap.news(); const unsigned long long ms = GetTickCount64() - g_swap_since; char t[300]; static_assert(static_cast<int>(atlasvi::LiveSwap::At::opening) == 1 && static_cast<int>(atlasvi::LiveSwap::At::done) == 6);
    const auto part = [](int a, int b) { return g_swap_marks[a] && g_swap_marks[b] >= g_swap_marks[a] ? static_cast<unsigned long long>(g_swap_marks[b] - g_swap_marks[a]) : 0ull; };
    const int c = std::snprintf(t, sizeof t, "{\"files\":%u,\"left\":%u,\"lists\":%u,\"ms\":%llu,\"error\":\"%s\"}", n.files, n.left, n.lists, ms, n.error);
    log(p, n.error[0] ? VISE_LOG_WARN : VISE_LOG_INFO, "BUILT GROUND: %u files exchanged, %u of them still held, %u places taken off and brought back (%u did not go), %u pictures painted over, %u new ones, %llu ms (opened %llu, off %llu, exchanged %llu, painted %llu, back %llu), room for %u more%s%s%s%s", n.files, n.left, n.lists, n.stayed, n.painted, n.fresh, ms, part(1, 2), part(2, 3), part(3, 4), part(4, 5), part(5, 6), swap_room(),
        n.error[0] ? ": " : "", n.error, n.held.empty() ? "" : "; held: ", n.held.c_str());
    (void)p->host->emit_event(p->host->ctx, view("atlasvi:swapped"), {t, static_cast<size_t>(c)}, VISE_EVENT_EMIT_DEFERRED | VISE_EVENT_EMIT_EXCLUDE_SELF);
}
void swap_begin(Plugin* p)
{
    std::string folder, lines; AcquireSRWLockExclusive(&g_swap_lock); folder.swap(g_swap_folder); lines.swap(g_swap_lines); ReleaseSRWLockExclusive(&g_swap_lock);
    if (g_swap.busy()) { log(p, VISE_LOG_WARN, "BUILT GROUND: asked again while the last one is still under way: not taken"); return; }
    g_swap_since = GetTickCount64(); std::fill(std::begin(g_swap_marks), std::end(g_swap_marks), 0); g_swap_marks[1] = g_swap_since; wchar_t path[700]{}; std::vector<char> text;
    if (lines.empty() || !MultiByteToWideChar(CP_UTF8, 0, lines.c_str(), -1, path, 700) || !read_file(path, text)) { g_swap.fail("the list of what to do could not be read"); swap_told(p); return; }
    if (!g_swap.begin(folder, {text.data(), text.size()})) { swap_told(p); return; }
    log(p, VISE_LOG_INFO, "BUILT GROUND: %zu files to exchange", g_swap.files());
}
void swap_step(Plugin* p) { drop_old_copies(); if (g_swap_asked.exchange(false, std::memory_order_acq_rel)) swap_begin(p);
#ifdef ATLASVI_TRACE
    line(11, static_cast<int>(g_swap.at())); if (static_cast<int>(g_swap.at()) == 1 && g_line_frames.load() <= 0) g_line_frames.store(40);
#endif
    LARGE_INTEGER now; QueryPerformanceCounter(&now); g_swap_frame = now.QuadPart; const auto was = g_swap.at(); const bool done = g_swap.step(kSwapGame);
#ifdef ATLASVI_TRACE
    line(12, static_cast<int>(g_swap.at())); g_swapping = static_cast<int>(g_swap.at());
#endif
    if (const auto is = g_swap.at(); is != was) g_swap_marks[static_cast<int>(is)] = GetTickCount64();
    if (done) swap_told(p);
#ifdef ATLASVI_TRACE
    if (done) trace_told();
    if (done) { char t[300]; int n = std::snprintf(t, sizeof t, "TRACE: drawing helpers at work or work waiting when a file went:"); for (int i = 0; i < 17; ++i) if (g_drawn_at[i]) n += std::snprintf(t + n, sizeof t - static_cast<size_t>(n), " %d: %u", i, g_drawn_at[i]); log(p, VISE_LOG_INFO, "%s", t); }
#endif
}
void swap_give_back() noexcept { __try { g_swap.give_back(kSwapGame); } __except (EXCEPTION_EXECUTE_HANDLER) {} }
void swap_guarded(Plugin* p) noexcept // a fault: everything gets its reach back and AtlasVI is told, so that it can start the map anew
{
    __try { swap_step(p); } __except (EXCEPTION_EXECUTE_HANDLER) { swap_give_back(); g_swap.fail("a fault while the files were exchanged"); swap_told(p); }
}

// The places where the old land parks its vehicles. The game has a switch for them by area, looked at for every place that comes into memory (kCarPlace); every place outside of the part that
// stays (OwnMap::keep) and of what AtlasVI allows is switched off the same way (kCarPlaceOff). The ones a script made (mark 17) are left alone, as the game does.
constexpr uint64_t kCarPlace = 0x04F1F5F0, kCarPlaceOff = 0x000919E0;
constexpr uint8_t kCarPlaceIs[] = {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x30, 0xF6, 0x41, 0x12, 0x02}, kCarPlaceOffIs[] = {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x41, 0x10, 0x48, 0x89, 0xCE};
void (*g_car_place)(void*) = nullptr; vise_handle_t g_car_place_hook{}; std::atomic<uint32_t> g_places_off{0}, g_places_kept{0};
void on_car_place(void* place) noexcept
{
    g_car_place(place);
    const Plugin* const p = g_plugin.load(std::memory_order_acquire);
    if (!p || !place || field<uint8_t>(place, 0x12) & 2) return;
    const float x = field<float>(place, 0x590), y = field<float>(place, 0x594), z = field<float>(place, 0x598);
    if (p->own_map.keep.holds(x, y) || g_allowed.at(x, y, z)) { g_places_kept.fetch_add(1, std::memory_order_relaxed); return; }
    fn<void (*)(void*, uint8_t, uint8_t)>(kCarPlaceOff)(place, 1, 0); g_places_off.fetch_add(1, std::memory_order_relaxed);
}
bool hook_car_places(const vise_host_api_v1* host)
{
    if (std::memcmp(&at<uint8_t>(kCarPlaceOff), kCarPlaceOffIs, sizeof kCarPlaceOffIs)) return false;
    vise_hook_desc_v1 d{}; d.size = sizeof d; d.target_rva = kCarPlace; d.detour = reinterpret_cast<void*>(&on_car_place); d.original = reinterpret_cast<void**>(&g_car_place); d.expected = kCarPlaceIs; d.expected_len = sizeof kCarPlaceIs;
    return hook::set(host, kName, d, &g_car_place_hook);
}

// The start of the game is over when the player has stood in a picture that is not dark for five seconds and no program was started in that time: whatever is started by name after that is a
// scene of the old land. ("atlasvi:bare" from a map's script says the same at once.)
constexpr uint64_t kDark = 0x0208DB70; constexpr uint8_t kDarkIs[] = {0xE9, 0x7B, 0x87, 0xEF, 0x02};
constexpr uint32_t kStartOver = 300;
bool in_sight() noexcept { __try { return at<void*>(kPlayer) && !fn<uint8_t (*)()>(kDark)(); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
bool start_is_over(uint32_t ticks)
{
    static const bool known = !std::memcmp(&at<uint8_t>(kDark), kDarkIs, sizeof kDarkIs); static uint32_t clear = 0;
    clear = known && in_sight() ? clear + 1 : 0;
    return clear >= kStartOver && ticks - g_last_start.load(std::memory_order_relaxed) >= kStartOver;
}
// The old land's loose weapons: the balls on its sports grounds and the like. The game's main script lays each one out when the player comes near its old place (the script call
// _CREATE_WEAPON_OBJECT_ASYNC), and that script runs on every map: basketballs hung in the air over the sea. The call cannot simply be refused: the script goes on to ask how far the
// making is, and "nothing" for an answer stops the game. So on a map of one's own, once the player stands in it, the call goes through as always, only with another place: far outside
// the map and high in the air, where nobody comes while the player is near the old place. The script takes its ball back as always when the player walks on.
// Only calls of the game's own program. A hooked native is reached in two ways, and both come to the detour out of VISE itself, from two different places: the game enters the
// native at its start, where VISE's go-between takes over; a mod (a plugin, a Luau script) asks VISE to call the native, and VISE calls the detour from its own "call a native".
// That second place is learned once (learn_mods_way, further down): the Loader asks VISE for a native it has hooked itself and notes where the call came from. A call that comes
// from there is a mod's and is left as it is. (Seen with VISE 0.9.7.)
// Until 1.0.3 the game's script machine was looked for further up the stack instead. What stood there was left over from earlier calls, and it was missing for the calls the game's
// menus make. For the loose weapons that older look still answers as long as the mods' way is not known.
constexpr uint64_t kWeaponThing = 0x04A803B0, kScriptMachine = 0x03DE2250, kScriptMachineEnd = 0x03DE2390; constexpr int kStackLooked = 48;
std::atomic<const void*> g_mods_way{nullptr}; std::atomic<uint32_t> g_asking{0}; // where a mod's call of a native comes from; the thread on which the Loader asks for it right now
bool a_mod_calls(const void* way_back) noexcept { return way_back != nullptr && way_back == g_mods_way.load(std::memory_order_relaxed); }
constexpr uint8_t kWeaponThingStart[] = {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x81, 0xEC, 0xB0, 0x00, 0x00, 0x00, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE};
constexpr size_t kWeaponAsked = 0xA0, kWeaponPlace = 0x40; // what is asked for: 20 places of 8 bytes; in it the place, three numbers of 4 bytes
constexpr float kWeaponsAway[3] = {17000.f, 11950.f, 600.f}; // the first of 40 spots, 10 m apart towards the east
void (*g_weapon_thing)(void**) = nullptr; vise_handle_t g_weapon_hook{}; std::atomic<uint32_t> g_weapon_things_away{0};
bool the_script_machine_is_near(const uint64_t* stack) noexcept { for (int k = 1; k < kStackLooked; ++k) if (stack[k] - g_base - kScriptMachine < kScriptMachineEnd - kScriptMachine) return true; return false; }
bool the_game_asks_for_a_weapon(const void* way_back, const uint64_t* stack) noexcept { return g_mods_way.load(std::memory_order_relaxed) ? !a_mod_calls(way_back) : the_script_machine_is_near(stack); } // stack: where the detour's own way back stands
void lay_out_far_away(uint8_t* asked, uint32_t nth) noexcept { const float place[3] = {kWeaponsAway[0] + 10.f * static_cast<float>(nth % 40), kWeaponsAway[1], kWeaponsAway[2]}; std::memcpy(asked + kWeaponPlace, place, sizeof place); }
void on_weapon_thing(void** call) noexcept // call[0]: what is asked for, call[1]: where the answer goes, call[2]: how many places are asked with
{
    void* const asked = call ? call[0] : nullptr;
    if (!asked || static_cast<int32_t>(reinterpret_cast<intptr_t>(call[2])) != static_cast<int32_t>(kWeaponAsked / 8) || !g_empty_world.load(std::memory_order_acquire)
        || !the_game_asks_for_a_weapon(_ReturnAddress(), static_cast<const uint64_t*>(_AddressOfReturnAddress()))) { g_weapon_thing(call); return; }
    alignas(16) uint8_t mine[kWeaponAsked]; std::memcpy(mine, asked, sizeof mine); lay_out_far_away(mine, g_weapon_things_away.fetch_add(1, std::memory_order_relaxed));
    call[0] = mine; g_weapon_thing(call); call[0] = asked; // the script's own copy stays as it was
}
bool hook_weapon_things(const vise_host_api_v1* host)
{
    vise_hook_desc_v1 d{}; d.size = sizeof d; d.target_rva = kWeaponThing; d.detour = reinterpret_cast<void*>(&on_weapon_thing); d.original = reinterpret_cast<void**>(&g_weapon_thing); d.expected = kWeaponThingStart; d.expected_len = sizeof kWeaponThingStart;
    return hook::set(host, kName, d, &g_weapon_hook);
}
// The old land's forbidden areas (bases, yards, private grounds). Every character has a record of the areas they stand in, and one function of the game enters an area into it
// (record, volume); it answers 0 by itself when it enters nothing, and everybody who calls it can live with that. On a map of one's own it always answers 0: nobody is ever in such an
// area, so nobody gets stars for standing in the open sea where a fence used to be.
constexpr uint64_t kEnterArea = 0x017DC4C0;
constexpr uint8_t kEnterAreaStart[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0x88, 0x00, 0x00, 0x00};
uint64_t (*g_enter_area)(void*, void*) = nullptr; vise_handle_t g_area_hook{}; std::atomic<uint32_t> g_areas_kept_out{0};
uint64_t on_enter_area(void*, void*) noexcept { g_areas_kept_out.fetch_add(1, std::memory_order_relaxed); return 0; }
bool hook_areas(const vise_host_api_v1* host)
{
    vise_hook_desc_v1 d{}; d.size = sizeof d; d.target_rva = kEnterArea; d.detour = reinterpret_cast<void*>(&on_enter_area); d.original = reinterpret_cast<void**>(&g_enter_area); d.expected = kEnterAreaStart; d.expected_len = sizeof kEnterAreaStart;
    return hook::set(host, kName, d, &g_area_hook);
}
// A second watchman of the same kind, for the old land's warned areas (the inner part of an airport and the like). These are not kept with the character but in the player's own
// record of the law: one function of the game (record, volume) puts such an area into it, and only one place of the game goes there. From what it puts in, the regular look into
// that record reports a crime three seconds later: stars over the open sea. On a map of one's own it puts nothing in: the look into an empty record ends by itself, and leaving
// an area finds nothing to take out.
constexpr uint64_t kWarnArea = 0x0301A550;
constexpr uint8_t kWarnAreaStart[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x58, 0xC5, 0xF8, 0x29, 0x74, 0x24, 0x40};
void (*g_warn_area)(void*, void*) = nullptr; vise_handle_t g_warn_hook{}; std::atomic<uint32_t> g_warned_kept_out{0};
void on_warn_area(void*, void*) noexcept { g_warned_kept_out.fetch_add(1, std::memory_order_relaxed); }
bool hook_warned_areas(const vise_host_api_v1* host)
{
    vise_hook_desc_v1 d{}; d.size = sizeof d; d.target_rva = kWarnArea; d.detour = reinterpret_cast<void*>(&on_warn_area); d.original = reinterpret_cast<void**>(&g_warn_area); d.expected = kWarnAreaStart; d.expected_len = sizeof kWarnAreaStart;
    return hook::set(host, kName, d, &g_warn_hook);
}
// The old land's book of places. The lists at the left of the big map (shops and stops by kind, the story's places and tasks, each with its card) are made by the game's main script
// every time the pause menu opens: it asks for the roots of the book, then for the places of each set and the members of each group, and makes a row and an icon for each. The places
// of a set and the members of a group each come from one function that nothing else uses, and each answers "none" by itself when its look-up finds nothing: the script lives with that.
// (Not so for the roots: "none" there stops the game, so they stay.) On a map of one's own, once the player stands in it, both answer "none": the lists stay empty, and whatever
// else the script would do at the old places finds none of them. Until the arrival the game starts as always.
constexpr uint64_t kBookSet = 0x03EAF780, kBookGroup = 0x03EB1990;
constexpr uint8_t kBookListStart[] = {0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x58, 0x48, 0x8D, 0x54, 0x24, 0x20};
uint64_t (*g_book_set)(uint32_t) = nullptr, (*g_book_group)(uint32_t) = nullptr; vise_handle_t g_book_hooks[2]{}; std::atomic<uint32_t> g_book_closed{0};
bool book_closed() noexcept { if (!g_empty_world.load(std::memory_order_acquire)) return false; g_book_closed.fetch_add(1, std::memory_order_relaxed); return true; }
uint64_t on_book_set(uint32_t name) noexcept { return book_closed() ? 0 : g_book_set(name); }
uint64_t on_book_group(uint32_t name) noexcept { return book_closed() ? 0 : g_book_group(name); }
bool hook_book(const vise_host_api_v1* host)
{
    const struct { uint64_t at; void* detour; void** original; } all[2] = {{kBookSet, reinterpret_cast<void*>(&on_book_set), reinterpret_cast<void**>(&g_book_set)}, {kBookGroup, reinterpret_cast<void*>(&on_book_group), reinterpret_cast<void**>(&g_book_group)}};
    bool ok = true;
    for (int i = 0; i < 2; ++i) { vise_hook_desc_v1 d{}; d.size = sizeof d; d.target_rva = all[i].at; d.detour = all[i].detour; d.original = all[i].original; d.expected = kBookListStart; d.expected_len = sizeof kBookListStart; ok = hook::set(host, kName, d, &g_book_hooks[i]) && ok; }
    return ok;
}
// The rows of the big map. What the lists at its left still showed with the book closed (the character's own places, the story's next tasks, a yellow dot for "new") comes from
// natives that the game's main script calls when the pause menu opens (the order of its calls was recorded with VISE's tracer). The roots of the book are the map's rows
// themselves: Personal, Story and six more. For each row the script asks for its entries and whether anything in it is not seen yet. On a map of one's own, once the player stands in
// it, the game's own calls are answered so:
// - the roots: the game's own answer, a list for the script, shortened to the one row "Personal". (A list without any row stops the game: the script reads the first without asking.
//   And an empty "Story" row gets a stand-in line that names the old land: so that row is not there at all.)
// - the entries of a row: none, exactly as the game itself answers for an empty row: no list, 0 entries, and the size of one entry all the same (32 bytes). (With that size 0 too
//   the script takes the answer for a failure and lists every old place it knows another way.)
// - "not seen yet": no;
// - "which icon has this place got": none. (The player's own row is not made of entries: the script knows each character's house, mailbox and car by name and lists those that
//   have an icon. So the one row that is left has no entries.)
// - "this place is discovered now": not done. (The script notes every old place the player comes by, with "Map updated" on the screen and an icon: also into the save.)
// A native is called with one thing: +0x00 its arguments, +0x08 where its answers go, +0x10 how many arguments, +0x14 how many answers. A mod's call is left as it is (a_mod_calls).
struct NativeCall { uint64_t* args; uint64_t* answers; int32_t arg_count, answer_count; };
constexpr uint64_t kRoots = 0x03E87750, kRowEntries = 0x03E92BA0, kUnseen = 0x03E8C600, kDiscovered = 0x03CD6C10, kUnlockNote = 0x044C1C70, kIconOf = 0x03CD0AB0;
constexpr uint32_t kPersonalRow = 0x1458B7E2;
constexpr uint8_t kNativeStart[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE}; // the roots, "not seen yet", "discovered now", "which icon"
constexpr uint8_t kRowEntriesStart[] = {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE};
constexpr uint8_t kUnlockNoteStart[] = {0x56, 0x48, 0x83, 0xEC, 0x30, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE};
void (*g_roots)(NativeCall*) = nullptr; void (*g_row_entries)(NativeCall*) = nullptr; void (*g_unseen)(NativeCall*) = nullptr; void (*g_discovered)(NativeCall*) = nullptr; void (*g_unlock_note)(NativeCall*) = nullptr; void (*g_icon_of)(NativeCall*) = nullptr;
vise_handle_t g_row_hooks[6]{}; std::atomic<uint32_t> g_rows_closed{0}, g_discoveries_kept{0}, g_unlock_notes_kept{0};
// A list of names for the script: +0x08 how many, +0x10 the size of one, +0x28 the first. Only "Personal" stays, as the first; a list without it, or of something else, is left alone.
bool only_personal(uint8_t* list) noexcept
{
    __try {
        uint32_t* const count = reinterpret_cast<uint32_t*>(list + 8); uint32_t* const first = reinterpret_cast<uint32_t*>(list + 0x28);
        if (field<uint32_t>(list, 0x10) != 4 || *count > 64) return false;
        for (uint32_t i = 0; i < *count; ++i) if (first[i] == kPersonalRow) { first[i] = first[0]; first[0] = kPersonalRow; *count = 1; return true; }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return false;
}
bool an_old_row(const void* way_back) noexcept { return g_empty_world.load(std::memory_order_acquire) && !a_mod_calls(way_back); } // way_back: where the detour's call came from
// ours: the game's own call on a map of one's own. Each detour finds that out for itself (where its call came from) and hands it on.
void roots(NativeCall* c, bool ours) noexcept
{
    g_roots(c);
    if (ours && c && c->answers && c->answers[0] > 0x10000 && only_personal(reinterpret_cast<uint8_t*>(c->answers[0]))) g_rows_closed.fetch_add(1, std::memory_order_relaxed);
}
constexpr uint64_t kNoEntries = 0x20ull << 32; // the second half of the answer: how many (0) and the size of one (0x20)
void row_entries(NativeCall* c, bool ours) noexcept { if (!ours || !c || !c->answers) { g_row_entries(c); return; } c->answers[0] = 0; c->answers[1] = kNoEntries; }
void unseen(NativeCall* c, bool ours) noexcept { if (!ours || !c || !c->answers) { g_unseen(c); return; } c->answers[0] = 0; }
void icon_of(NativeCall* c, bool ours) noexcept { if (!ours || !c || !c->answers) { g_icon_of(c); return; } c->answers[0] = 0; }
void discovered(NativeCall* c, bool ours) noexcept { if (!ours) { g_discovered(c); return; } g_discoveries_kept.fetch_add(1, std::memory_order_relaxed); }
// The game's notes about things unlocked ("New ... available": three of them right after the arrival with a finished story) are one kind of message on the screen, played by one
// native that answers with the message's number. On a map of one's own the game's own scripts play none of them, from the start on: the answer is 0, "no message". A mod's call plays.
void unlock_note(NativeCall* c, bool ours) noexcept { if (!ours || !c || !c->answers) { g_unlock_note(c); return; } c->answers[0] = 0; g_unlock_notes_kept.fetch_add(1, std::memory_order_relaxed); }
void on_roots(NativeCall* c) noexcept { roots(c, an_old_row(_ReturnAddress())); }
void on_row_entries(NativeCall* c) noexcept { row_entries(c, an_old_row(_ReturnAddress())); }
void on_unseen(NativeCall* c) noexcept
{
    const void* const way = _ReturnAddress();
    if (g_asking.load(std::memory_order_relaxed) == GetCurrentThreadId()) { // the Loader's own question through VISE: only where it comes from is of interest, the game is not asked
        g_mods_way.store(way, std::memory_order_relaxed); if (c && c->answers) c->answers[0] = 0; return;
    }
    unseen(c, an_old_row(way));
}
void on_icon_of(NativeCall* c) noexcept { icon_of(c, an_old_row(_ReturnAddress())); }
void on_discovered(NativeCall* c) noexcept { discovered(c, an_old_row(_ReturnAddress())); }
void on_unlock_note(NativeCall* c) noexcept { unlock_note(c, !a_mod_calls(_ReturnAddress())); }
// Learns where a mod's call of a native comes from: asks VISE for "not seen yet" with no place at all. That goes through on_unseen, which notes the way and answers itself.
// Only with that hook in (otherwise the question would reach the game), and on a thread where VISE can call natives: the map's "the player is there" comes on one.
constexpr uint64_t kUnseenName = 0xD9CB15D99D119658; // MISC::_IS_UNSEEN_CONTENT_LOCATION, by the number VISE's "call a native" takes
bool learn_mods_way(const vise_host_api_v1* host) noexcept
{
    if (g_mods_way.load(std::memory_order_relaxed)) return true;
    if (!host || !host->invoke_native || !g_unseen) return false;
    vise_native_ctx_v1 c{}; c.size = sizeof c; c.arg_count = 1;
    g_asking.store(GetCurrentThreadId(), std::memory_order_relaxed); (void)host->invoke_native(host->ctx, kUnseenName, &c); g_asking.store(0, std::memory_order_relaxed);
    return g_mods_way.load(std::memory_order_relaxed) != nullptr;
}
uint32_t hook_rows(const vise_host_api_v1* host) // which of the six went in, one bit each
{
    const struct { uint64_t at; void* detour; void** original; const uint8_t* start; uint32_t len; } all[6] = {
        {kRoots, reinterpret_cast<void*>(&on_roots), reinterpret_cast<void**>(&g_roots), kNativeStart, sizeof kNativeStart},
        {kRowEntries, reinterpret_cast<void*>(&on_row_entries), reinterpret_cast<void**>(&g_row_entries), kRowEntriesStart, sizeof kRowEntriesStart},
        {kUnseen, reinterpret_cast<void*>(&on_unseen), reinterpret_cast<void**>(&g_unseen), kNativeStart, sizeof kNativeStart},
        {kDiscovered, reinterpret_cast<void*>(&on_discovered), reinterpret_cast<void**>(&g_discovered), kNativeStart, sizeof kNativeStart},
        {kUnlockNote, reinterpret_cast<void*>(&on_unlock_note), reinterpret_cast<void**>(&g_unlock_note), kUnlockNoteStart, sizeof kUnlockNoteStart},
        {kIconOf, reinterpret_cast<void*>(&on_icon_of), reinterpret_cast<void**>(&g_icon_of), kNativeStart, sizeof kNativeStart}};
    uint32_t in = 0;
    for (int i = 0; i < 6; ++i) { vise_hook_desc_v1 d{}; d.size = sizeof d; d.target_rva = all[i].at; d.detour = all[i].detour; d.original = all[i].original; d.expected = all[i].start; d.expected_len = all[i].len; if (hook::set(host, kName, d, &g_row_hooks[i])) in |= 1u << i; }
    return in;
}
// The old land's ropes: strings of lamps, lines and cables that the game hangs at fixed places of the world, whatever map is there (743 of them in 666 groups, the same
// table everywhere). The thing of each is made as soon as the player comes near: over a map of one's own they hung above the sea, and where many came at once one of the game's stores ran
// full and the game stopped (at +0x20A995E). The game has a switch of its own for them, the one its scripts use (_ROPE_ENABLE_WORLD_ROPE(group, false)): a group that a script has taken over
// and told to stay away is never made, and one that is there goes. It is set for every group of the game's own table, again every two seconds. Ropes that belong to a thing are not in it.
constexpr uint64_t kRopeHolder = 0x0AB6C900, kRopeOwners = 0x08FE0DA8, kRopeSwitch = 0x04480120, kScriptLock = 0x0AAD44E0;
constexpr uint8_t kRopeSwitchIs[] = {0x48, 0x8B, 0x05, 0xD9, 0xC7, 0x6E, 0x06, 0x41, 0x89, 0xD1, 0x89, 0xCA, 0x41, 0xB0, 0x01, 0x48, 0x8B, 0x08, 0xE9, 0x09, 0x00, 0x00, 0x00};
// The names of all groups. The game keeps, for each owner of ropes (here the world itself, kind 0), a table of its groups: 16 marks (0x80: a free place) before 16 places, a name first in each.
uint32_t rope_groups(uint32_t* names, uint32_t room)
{
    uint32_t n = 0; uint8_t* const* const holder = at<uint8_t* const*>(kRopeHolder); const uint8_t* const m = holder ? *holder : nullptr; if (!m) return 0;
    const uint32_t kind = field<uint32_t>(m, 0x18); if (kind > 2) return 0;
    const uint32_t owners = at<uint32_t>(kRopeOwners + 0x40ull * kind); const uint8_t* const top = at<const uint8_t*>(kRopeOwners + 0x40ull * kind + 8); if (!top || owners > 64) return 0;
    for (uint32_t g = 0; g < owners; ++g) for (uint32_t i = 0; i < 16; ++i) {
        const uint8_t* const group = top + 0x210ull * g, * const e = group + 16 + 32ull * i; if (group[i] == 0x80 || field<uint32_t>(e, 0) != kind) continue;
        const uint32_t tables = field<uint32_t>(e, 16); const uint8_t* const table = field<const uint8_t*>(e, 24); if (!table || tables > 4096) continue;
        for (uint32_t a = 0; a < tables; ++a) for (uint32_t b = 0; b < 16; ++b) if (table[0x190ull * a + b] != 0x80 && n < room) names[n++] = field<uint32_t>(table + 0x190ull * a, 16 + 24ull * b);
    }
    return n;
}
void switch_ropes_off(const uint32_t* names, uint32_t n) noexcept // under the lock the game's own script call takes; it is given back whatever happens
{
    void* const lock = &at<uint8_t>(kScriptLock); const auto set = fn<void (*)(uint32_t, uint8_t)>(kRopeSwitch); const auto unlock = fn<void (*)(void*)>(kUnlock);
    fn<void (*)(void*)>(kLock)(lock);
    __try { for (uint32_t i = 0; i < n; ++i) set(names[i], 0); } __finally { unlock(lock); }
}
uint32_t g_ropes_held = 0; // so many groups the last time
bool hold_ropes() // false: nothing done (the game does not begin there as it should, or its table is not there yet)
{
    static const bool known = !std::memcmp(&at<uint8_t>(kRopeSwitch), kRopeSwitchIs, sizeof kRopeSwitchIs); static uint32_t names[4096];
    const uint32_t n = known ? rope_groups(names, static_cast<uint32_t>(std::size(names))) : 0; if (!n) return false;
    switch_ropes_off(names, n); g_ropes_held = n; return true;
}
void bare_map(Plugin* p)
{
    static uint32_t ticks = 0, away = 0; static bool told = false; away += put_icons_away();
    if (++ticks > 300 && ticks % 30 == 19 && !g_swap.busy()) heal_lists(p);
    swap_guarded(p);
    if (!g_shops_away && ticks % 60 == 41 && at<void*>(kPlayer)) shops_away(p);
    static uint32_t played = 0; static bool folk = false; played += at<void*>(kPlayer) != nullptr;
    if (played > 300 && ticks % 30 == 3 && hold_folk() && !folk) { folk = true; log(p, VISE_LOG_INFO, "bare map: the townsfolk of the old land stay away"); }
    static bool balls = false; if (!balls && g_weapon_things_away.load(std::memory_order_relaxed)) { balls = true; log(p, VISE_LOG_INFO, "bare map: the balls and loose weapons of the old land are laid out far outside the map, out of sight"); }
    static bool areas = false; if (!areas && g_areas_kept_out.load(std::memory_order_relaxed)) { areas = true; log(p, VISE_LOG_INFO, "bare map: the forbidden areas of the old land count for nobody"); }
    static bool warned = false; if (!warned && g_warned_kept_out.load(std::memory_order_relaxed)) { warned = true; log(p, VISE_LOG_INFO, "bare map: the warned areas of the old land count for nobody either, no stars for standing there"); }
    static bool book = false; if (!book && g_book_closed.load(std::memory_order_relaxed)) { book = true; log(p, VISE_LOG_INFO, "bare map: the old land's book of places is closed, the lists of the big map stay empty"); }
    static bool rows = false; if (!rows && g_rows_closed.load(std::memory_order_relaxed)) { rows = true; log(p, VISE_LOG_INFO, "bare map: the big map has one row left, the player's own, and nothing of the old land in it"); }
    static bool found = false; if (!found && g_discoveries_kept.load(std::memory_order_relaxed)) { found = true; log(p, VISE_LOG_INFO, "bare map: an old place the player came by was not noted as discovered (and none will be)"); }
    static bool notes = false; if (!notes && g_unlock_notes_kept.load(std::memory_order_relaxed)) { notes = true; log(p, VISE_LOG_INFO, "bare map: the game's notes about things unlocked are not shown"); }
    static bool ropes = false; if (ticks % 120 == 53 && hold_ropes() && !ropes) { ropes = true; log(p, VISE_LOG_INFO, "bare map: the ropes and strings of lamps of the old land stay away (%u groups)", g_ropes_held); }
    if (ticks % 30 == 7) (void)renew_squares(p, static_cast<int32_t>(ticks / 30 % 16)); // loose pictures are made known to the game some time after the world is there
    static bool quiet = false; g_bare_ticks.store(ticks, std::memory_order_relaxed);
    if (!quiet && !g_empty_world.load(std::memory_order_acquire) && start_is_over(ticks)) { g_empty_world.store(true, std::memory_order_release); log(p, VISE_LOG_INFO, "bare map: the start is over, no scene of the old land is started from now on"); }
    if (!quiet && g_empty_world.load(std::memory_order_acquire)) { quiet = true; log(p, VISE_LOG_INFO, "bare map: %u groups of people and cars switched off, no more scripts of the old land", switch_groups_off()); }
    if (quiet && ticks % 15 == 0) tell_cars(p);
    if (ticks % 600 == 0) tell_refused(p);
    if (quiet && ticks % 3600 == 0) if (const uint32_t n = g_not_started.exchange(0)) log(p, VISE_LOG_INFO, "bare map: %u starts of scripts were refused", n);
    if (!told && ticks >= 1800) { told = true; log(p, VISE_LOG_INFO, "bare map: %u icons and %u painted areas put away, %u parking places of the old land switched off, %u stay, old zones kept out %u times", away, g_areas_put_away, g_places_off.load(), g_places_kept.load(), g_zones_out.load()); }
    if (ticks % 7200 == 0) log(p, VISE_LOG_INFO, "bare map: %u parking places of the old land switched off so far, %u stay, old zones kept out %u times", g_places_off.load(), g_places_kept.load(), g_zones_out.load());
}
// This hangs on the game's own update, once a frame, also while the big map is open (a script's or plugin's tick stands still then, and opening the map makes many icons anew).
void on_update() noexcept
{
    if (Plugin* const p = g_plugin.load(std::memory_order_acquire)) {
        static uint32_t faults = 0;
        __try { if (faults < 20) bare_map(p); } __except (EXCEPTION_EXECUTE_HANDLER) { if (++faults == 1 || faults == 20) log(p, VISE_LOG_WARN, "bare map: a fault%s", faults == 20 ? ", for the twentieth time: it is left alone from now on" : ""); }
    }
    g_update();
}
// "atlasvi:bare" from the map's script: the player stands in the map now.
void VISE_CALL on_bare(void* user, vise_str_view_t, vise_str_view_t)
{
    g_empty_world.store(true, std::memory_order_release); missions::g_arrived.store(true, std::memory_order_release);
    static int tried = 0; Plugin* const p = static_cast<Plugin*>(user);
    if (!p || tried > 3 || g_mods_way.load(std::memory_order_relaxed)) return;
    if (learn_mods_way(p->host)) log(p, VISE_LOG_INFO, "bare map: a mod's own call of a native is told from the game's");
    else if (++tried == 3) log(p, VISE_LOG_INFO, "bare map: a mod's own call of a native cannot be told from the game's here, both get the same answers");
}
bool start_bare(Plugin* p, const vise_host_api_v1* host)
{
    g_base = p->base; if (missions::g_clean) g_empty_world.store(true, std::memory_order_release); // a clean map: as if the player stood in it already
    if (!hook_starts(host) || !host->subscribe_event || host->subscribe_event(host->ctx, view("atlasvi:bare"), &on_bare, p, &g_bare_hook) != VISE_OK) log(p, VISE_LOG_WARN, "bare map: THE OLD LAND'S SCENES CANNOT BE HELD BACK");
    if (host->size < offsetof(vise_host_api_v1, emit_event) + sizeof(host->emit_event) || !host->emit_event || !host->subscribe_event || host->subscribe_event(host->ctx, view("atlasvi:swap"), &on_swap, p, &g_swap_hook) != VISE_OK) log(p, VISE_LOG_WARN, "bare map: AtlasVI's built ground cannot be shown while the game runs");
    if (!hook_moments(host)) log(p, VISE_LOG_WARN, "bare map: THE GAME'S OWN MOMENTS FOR TAKING FILES OUT ARE NOT KNOWN: a Save may stop the game");
    if (!hook_car_places(host)) log(p, VISE_LOG_WARN, "bare map: THE OLD PARKING PLACES CANNOT BE SWITCHED OFF");
    if (!hook_areas(host)) log(p, VISE_LOG_WARN, "bare map: THE OLD LAND'S FORBIDDEN AREAS CANNOT BE SWITCHED OFF");
    if (!hook_warned_areas(host)) log(p, VISE_LOG_WARN, "bare map: THE OLD LAND'S WARNED AREAS CANNOT BE SWITCHED OFF (STARS THERE)");
    if (!hook_book(host)) log(p, VISE_LOG_WARN, "bare map: THE OLD LAND'S LISTS ON THE BIG MAP CANNOT BE KEPT EMPTY");
    if (const uint32_t in = hook_rows(host); in != 63) log(p, VISE_LOG_WARN, "bare map: THE BIG MAP KEEPS ROWS OR NOTES OF THE OLD LAND (of the rows, their entries, the yellow dot, discoveries, unlock notes and the places' icons, bits %u went in)", in);
    if (!hook_weapon_things(host)) log(p, VISE_LOG_WARN, "bare map: THE OLD LAND'S BALLS AND LOOSE WEAPONS CANNOT BE KEPT OUT OF SIGHT");
    if (hook_zones(host)) g_no_zones.store(true, std::memory_order_relaxed); else log(p, VISE_LOG_WARN, "bare map: THE OLD ZONES (NO SEA IN HERE) CANNOT BE SWITCHED OFF");
    vise_hook_desc_v1 d{}; d.size = sizeof d; d.target_rva = kUpdate; d.detour = reinterpret_cast<void*>(&on_update); d.original = reinterpret_cast<void**>(&g_update); d.expected = kUpdateStart; d.expected_len = sizeof kUpdateStart;
    return hook::set(host, kName, d, &g_hook);
}
} // namespace bare
