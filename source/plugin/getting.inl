// getting.inl: "Get" for the whole buildings of the catalog. A helper (Library tools\get_buildings.py, with catalog.plan) takes them out of the player's own game, with their walls; then the running game takes the few new files in and the Library knows them. No restart.
struct Late { std::string file; double next; int tries; };
struct { HANDLE process = nullptr; std::wstring live, says; double since = 0, looked = 0; std::string line; std::vector<std::string> files; std::vector<Late> late; size_t at = 0, bad = 0; bool again = false, quiet = false, looked_over = false; int step = 0; uint64_t then = 0; } Getting; // step: 0 nothing, 1 the helper works, 2 the game takes the files. then: what goes into the hand afterwards
std::wstring kit_of() { return g_isle.library.substr(0, g_isle.library.find_last_of(L'\\')); }
bool can_get() { return !g_isle.library.empty() && there(kit_of() + L"\\Library tools\\get_buildings.py") && there(kit_of() + L"\\Library tools\\catalog.plan") && GetEnvironmentVariableW(L"ATLASVI_PYTHON", nullptr, 0); }
bool getting() { return Getting.step != 0; }
std::string get_line() { return Getting.line; }
void get_start(bool quiet) // the folder "My buildings" becomes what mine.txt says: what is missing comes, what is not wanted any more goes
{
    if (Getting.step) { Getting.again = true; return; } if (!can_get()) { say("Getting buildings needs the Library tools and Python", kYellow, 6); return; } const std::wstring kit = kit_of(); Getting.live = fresh_folder(L"-get"); Getting.says = Getting.live + L"\\says.txt"; Getting.quiet = quiet; Getting.files.clear(); Getting.at = Getting.bad = 0; Getting.line = "Getting it out of your game";
    std::initializer_list<std::wstring> with = {g_isle.library, kit + L"\\My buildings", L"houses=" + kit + L"\\House pieces", L"live=" + Getting.live}; Getting.process = start_python(kit + L"\\Library tools\\get_buildings.py", with, Getting.says); if (!Getting.process) { say("Getting buildings did not start", kRed, 6); return; } Getting.step = 1; Getting.since = now();
}
void library_again() // what the helper has taken out, or away: the Library is read once more, and what was chosen on its pages stays chosen
{
    struct Name { std::string group, kind; }; const auto name = [](int k) { return k >= 0 && k < static_cast<int>(g_kinds.size()) ? Name{g_groups[g_kinds[static_cast<size_t>(k)].group], g_kinds[static_cast<size_t>(k)].name} : Name{}; };
    std::vector<Name> all; for (int k = 0; k < static_cast<int>(g_kinds.size()); ++k) all.push_back(name(k)); const Name lib = name(L.kind), plant = name(Pl.kind); const std::string group = L.group >= 0 && L.group < static_cast<int>(g_groups.size()) ? g_groups[static_cast<size_t>(L.group)] : ""; const uint64_t hand = L.kind >= 0 && L.kind < static_cast<int>(g_kinds.size()) && L.item >= 0 && L.item < static_cast<int>(g_kinds[static_cast<size_t>(L.kind)].count) ? g_items[g_kinds[static_cast<size_t>(L.kind)].first + static_cast<uint32_t>(L.item)].model : 0;
    read_library(g_isle.library); town_names(); Cat.known = false; Cat.fresh = true; const auto find = [](const Name& n) { for (size_t k = 0; k < g_kinds.size(); ++k) if (n.kind == g_kinds[k].name && n.group == g_groups[g_kinds[k].group]) return static_cast<int>(k); return -1; };
    std::vector<int> now_; for (const Name& n : all) now_.push_back(find(n)); for (Thing& q : g_things) q.kind = q.kind >= 0 && q.kind < static_cast<int>(now_.size()) ? now_[static_cast<size_t>(q.kind)] : -1; for (Thing& q : g_things) if (q.kind < 0) if (const auto i = g_item_of.find(q.model); i != g_item_of.end()) q.kind = kind_of_item(static_cast<int>(i->second));
    if (Pl.kind >= 0) Pl.kind = std::max(0, find(plant)); L.kind = std::max(0, find(lib)); L.item = 0; L.group = 0; for (size_t g = 0; g < g_groups.size(); ++g) if (g_groups[g] == group) L.group = static_cast<int>(g); if (!g_kinds.empty()) for (uint32_t i = 0; i < g_kinds[static_cast<size_t>(L.kind)].count; ++i) if (g_items[g_kinds[static_cast<size_t>(L.kind)].first + i].model == hand) L.item = static_cast<int>(i);
    for (const uint64_t m : g_from_mine) { g_unknown.erase(m); g_absent.erase(m); }
}
void get_done()
{
    CloseHandle(Getting.process); Getting.process = nullptr; std::string t; read_all(Getting.says, t); std::vector<std::string> l; for (size_t p = 0; p < t.size();) { size_t e = t.find('\n', p); if (e == std::string::npos) e = t.size(); std::string q = t.substr(p, e - p); p = e + 1; while (!q.empty() && q.back() == '\r') q.pop_back(); if (!q.empty()) l.push_back(q); }
    for (const std::string& q : l) if (q.rfind("left out", 0) == 0 || q.rfind("failed", 0) == 0 || q.rfind("done", 0) == 0) log("[Sculptor] get: %s", q.c_str()); if (std::string f; read_all(Getting.live + L"\\live.txt", f)) for (size_t p = 0; p < f.size();) { size_t e = f.find('\n', p); if (e == std::string::npos) e = f.size(); std::string q = f.substr(p, e - p); p = e + 1; while (!q.empty() && q.back() == '\r') q.pop_back(); if (!q.empty()) Getting.files.push_back(q); }
    Getting.step = 2; Getting.line = "The game takes it in";
}
void get_tick()
{
    const double t = now(); for (size_t i = 0; i < Getting.late.size();) { Late& q = Getting.late[i]; if (t < q.next) { ++i; continue; } const int bad = kinds::take_in(q.file, true); if (bad == 20 && ++q.tries < 90) { q.next = t + 2000; ++i; continue; } Getting.late.erase(Getting.late.begin() + static_cast<std::ptrdiff_t>(i)); }
    if (!Getting.looked_over && t > 0) { // a map may hold buildings that one does not have (yet): they are gotten by themselves
        Getting.looked_over = true; size_t n = 0; for (const Thing& q : g_things) if (!item_of(q.model) && building_of(q.model) && g_got.insert(q.model).second) ++n; for (const uint64_t m : g_got) n += building_of(m) && !item_of(m) && n == 0; if (n && can_get()) { mine_write(); log("[Sculptor] get: this map needs buildings that are not here yet"); get_start(false); } }
    if (Getting.step == 1) {
        if (t - Getting.looked < 120) return; Getting.looked = t; std::string s; if (read_all(Getting.says, s)) { while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back(); const std::string q = s.substr(s.find_last_of('\n') + 1); if (!q.empty() && std::isdigit(static_cast<unsigned char>(q[0]))) Getting.line = "Getting building " + q.substr(0, 24); }
        if (WaitForSingleObject(Getting.process, 0) == WAIT_OBJECT_0) get_done(); else if (t - Getting.since > 1800000) { TerminateProcess(Getting.process, 9); get_done(); } return;
    }
    if (Getting.step == 2) { for (int n = 0; n < 6 && Getting.at < Getting.files.size(); ++n, ++Getting.at) { const int bad = kinds::take_in(Getting.files[Getting.at]); if (bad == 20) Getting.late.push_back({Getting.files[Getting.at], t + 2000, 0}); else if (bad) ++Getting.bad; } if (Getting.at < Getting.files.size()) return; Getting.step = 3; Getting.since = t; }
    if (Getting.step != 3) return; if (g_base && !Getting.bad) { // the game reads a new list in its own time, a few pictures later: only then does it know the buildings in it
        size_t open_ = 0; for (const uint64_t m : g_got) open_ += building_of(m) && !g_from_mine.count(m) && !item_of(m) && !yes(kModelOk, Call().u(m)); if (open_ && t - Getting.since < 6000) return; if (open_) { ++Getting.bad; log("[Sculptor] get: the game does not know %zu of the new buildings yet", open_); } }
    const std::unordered_set<uint64_t> had = g_from_mine; library_again(); size_t came = 0, lost = 0; for (const uint64_t m : g_from_mine) came += !had.count(m); for (auto i = g_got.begin(); i != g_got.end();) if (building_of(*i) && !item_of(*i)) { ++lost; i = g_got.erase(i); } else ++i; if (lost) mine_write(); Getting.step = 0; Getting.line.clear();
    if (lost) say(lost == 1 ? "One building could not be taken out of your game" : commas(lost) + " buildings could not be taken out of your game", kRed, 8); else if (Getting.bad) say("They are here. They show after the next start of the map", kYellow, 8); else if (came && !Getting.quiet) say(came == 1 ? "The building is in your assets now" : commas(came) + " buildings are in your assets now", kAccent, 5);
    if (const uint64_t m = Getting.then; m) { Getting.then = 0; cat_learn(); if (item_of(m)) for (const CatThing& q : Cat.all) if (q.model == m && q.item >= 0) { cat_take(q); break; } } if (Getting.again) { Getting.again = false; get_start(false); }
}
void get_then(uint64_t m) { Getting.then = m; }
