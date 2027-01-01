// crew.inl: several pieces of ground at once, each on a core of its own. The tick waits for them, so for the game nothing is different, only shorter.
// What belongs to the game's own functions (the paint of a piece) stays with the tick: a helper asks, the tick does it between waiting and waiting.
struct Crew
{
    std::mutex lock; std::condition_variable news; uint64_t round = 0; std::atomic<int> next{0}, busy{0}, asked{0}; int n = 0, hands = -1; void (*work)(void*, int) = nullptr; void* of = nullptr;
    struct Ask { void (*f)(void*) = nullptr; void* of = nullptr; std::atomic<bool> done{false}; }; std::mutex asks_lock; std::vector<Ask*> asks;
} g_crew;
thread_local bool g_helper = false; // this is one of the crew
thread_local bool g_crewing = false; // the tick is at such a piece of work already: what is shared out inside of it runs one after the other. A second round would take the first one's pieces away from the helpers
void crew_works() { for (int i; (i = g_crew.next.fetch_add(1)) < g_crew.n;) g_crew.work(g_crew.of, i); }
DWORD WINAPI crew_thread(void*)
{
    g_helper = true; uint64_t seen = 0; for (;;) { { std::unique_lock g(g_crew.lock); g_crew.news.wait(g, [&] { return g_crew.round != seen; }); seen = g_crew.round; } crew_works(); g_crew.busy.fetch_sub(1); }
}
void crew_serves() // the tick: what the helpers ask for
{
    if (!g_crew.asked.load()) return; std::vector<Crew::Ask*> l; { std::lock_guard g(g_crew.asks_lock); l.swap(g_crew.asks); g_crew.asked = 0; } for (Crew::Ask* a : l) { a->f(a->of); a->done = true; }
}
template <class F> auto by_tick(F f) -> decltype(f()) // on a helper: the tick does this and hands back what came out
{
    if (!g_helper) return f(); using Out_ = decltype(f()); struct Box { F* f; Out_ out{}; } b{&f, {}}; Crew::Ask a; a.of = &b; a.f = [](void* p) { Box& q = *static_cast<Box*>(p); q.out = (*q.f)(); }; { std::lock_guard g(g_crew.asks_lock); g_crew.asks.push_back(&a); g_crew.asked = 1; }
    for (int i = 0; !a.done.load(); ++i) if (i < 2000) _mm_pause(); else SwitchToThread(); return b.out;
}
template <class F> void side_by_side(int n, F f) // f(0) to f(n - 1), in any order; back when all are done
{
    if (g_crew.hands < 0) { g_crew.hands = std::clamp(static_cast<int>(std::thread::hardware_concurrency()) / 2 - 1, 0, 7); for (int i = 0; i < g_crew.hands; ++i) if (const HANDLE t = CreateThread(nullptr, 8u << 20, crew_thread, nullptr, STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr)) CloseHandle(t); else { g_crew.hands = i; break; } }
    if (n < 2 || !g_crew.hands || g_helper || g_crewing) { for (int i = 0; i < n; ++i) f(i); return; }
    struct Busy { Busy() { g_crewing = true; } ~Busy() { g_crewing = false; } } busy_;
    { std::lock_guard g(g_crew.lock); g_crew.n = n; g_crew.next = 0; g_crew.busy = g_crew.hands; g_crew.of = &f; g_crew.work = [](void* p, int i) { (*static_cast<F*>(p))(i); }; ++g_crew.round; } g_crew.news.notify_all();
    for (int i; (i = g_crew.next.fetch_add(1)) < n;) { f(i); crew_serves(); } while (g_crew.busy.load()) { crew_serves(); _mm_pause(); } crew_serves();
}
