// switch.inl: on to another map while the game runs. Possible for maps that stand on the same ground (all of "New map" do): a tool beside the builder (map_swap.py) finds what differs, the game takes it as after a build, and the editor
// reads the other map's work. For all others the game starts again, as before.
struct { int step = 0, to = -1; HANDLE process = nullptr; std::wstring out, ini; std::string line; double since = 0, looked = 0; std::atomic<bool> answered{false}; std::string answer; } Go; // step: 0 nothing, 1 building and sea come to an end, 2 the tool works, 3 the game takes the files
bool map_changes() { return Go.step != 0; } bool go_answer(vise_str_view_t t) { if (Go.step != 3 || Go.answered) return false; Go.answer.assign(t.data, t.len); Go.answered = true; return true; }
std::string ini_line(const std::string& t, const char* k) { const std::string q = std::string("\n") + k + "=", s = "\n" + t; const size_t a = s.find(q); if (a == std::string::npos) return {}; const size_t b = a + q.size(), e = s.find_first_of("\r\n", b); return s.substr(b, e == std::string::npos ? e : e - b); }
bool can_switch(int i)
{
    if (i < 0 || i >= static_cast<int>(g_maps.size()) || i == g_map_now || !there(beside_builder(L"map_swap.py")) || !GetEnvironmentVariableW(L"ATLASVI_PYTHON", nullptr, 0)) return false; const std::wstring ini = g_maps[static_cast<size_t>(i)].folder + L"\\map.ini"; std::string t, a, b; if (!read_all(ini, t)) return false;
    const auto same_ = [&](const char* k, const std::wstring& mine) { return _wcsicmp(beside(ini, ini_line(t, k)).c_str(), mine.c_str()) == 0; }; const std::wstring world = beside(ini, ini_line(t, "world"));
    return same_("tiles", g_isle.tiles) && same_("twins", g_isle.twins) && same_("builder", g_isle.builder) && read_all(g_isle.world + L"\\ground.txt", a) && !a.empty() && read_all(world + L"\\ground.txt", b) && a == b;
}
void go_restart() // the old way: the start script begins again with the other map
{
    if (Go.process) { CloseHandle(Go.process); Go.process = nullptr; } Go.step = 0; const std::wstring& f = g_maps[static_cast<size_t>(Go.to)].folder; std::string u(f.size() * 4 + 4, 0); u.resize(static_cast<size_t>(WideCharToMultiByte(CP_UTF8, 0, f.data(), static_cast<int>(f.size()), u.data(), static_cast<int>(u.size()), nullptr, nullptr))); if (!write_all(g_next_file, u.data(), u.size())) { U.map_to = -1; U.leaving = false; say("The map could not be changed", kRed, 6); return; }
    U.leaving = true; Go.line = "The game starts again by itself with the new map."; log("[Sculptor] on to the map %s", g_maps[static_cast<size_t>(Go.to)].name.c_str()); if (const HWND w = game_window()) PostMessageW(w, WM_CLOSE, 0, 0);
}
void test_edits(const std::wstring& ini) // test games keep the work of every map apart: SCULPTOR_EDITS is the folder for the first one
{
    static std::wstring first, begin; wchar_t w[600]; if (first.empty()) { const DWORD n = GetEnvironmentVariableW(L"SCULPTOR_EDITS", w, 600); if (!n || n >= 600) return; first = w; const DWORD m = GetEnvironmentVariableW(L"SCULPTOR_ISLAND", w, 600); begin = m && m < 600 ? w : L""; }
    std::wstring o = first; if (_wcsicmp(ini.c_str(), begin.c_str()) != 0) { const std::wstring d = ini.substr(0, ini.find_last_of(L'\\')); o += L"-" + d.substr(d.find_last_of(L'\\') + 1); } CreateDirectoryW(o.c_str(), nullptr); SetEnvironmentVariableW(L"SCULPTOR_EDITS", o.c_str());
}
bool enter_map(const std::wstring& ini) // the editor forgets this map and reads the other one. false = it cannot be read: then the game starts again with it
{
    std::unordered_set<int64_t> land; const PaintStroke paint[2] = {g_paint, g_built_paint}; const StoneStroke stone[2] = {g_stone, g_built_stone}; const auto all = [&] { for (const Fields* m : {static_cast<const Fields*>(&g_built), static_cast<const Fields*>(&g_change), static_cast<const Fields*>(&g_fit)}) for (const auto& [k, f] : *m) land.insert(k); }; all();
    forest_rest(); drop_road(); clear_picks(); g_stroke.clear(); g_stroke_roads.reset(); g_stroke_things.reset(); g_stroke_paint.reset(); g_stroke_sea.reset(); g_stroke_plants.reset(); g_stroke_stone.reset(); g_stroke_rock.reset(); grow_end(); L.held = -1; Z.burst = 0; g_took.have = false; test_edits(ini); if (!read_island(ini)) return false;
    g_change.clear(); g_dug.clear(); g_fit.clear(); g_fit_mark = 0; g_paint.clear(); g_undo.clear(); g_redo.clear(); g_roads = Roads{}; g_things.clear(); all_plants_new(); g_plants.clear(); g_plant_kinds.clear(); g_plants_n = 0; g_sea = {}; g_rock = {}; g_stone.clear(); read_theme(J{}); g_fog = false; g_border = false; g_border_km = 24; g_scooter = -1; g_saved_text.clear(); g_save_kept = -1e12; skins_reset(); read_built(); if (!load()) return false;
    g_unsaved = false; g_edits_built = g_edits; keep_here(); read_guides(g_isle.guide); g_things_new = g_theme_new = true; g_scooter_asked = true; fit_now(); all(); for (const int64_t k : land) tiles_round(static_cast<float>(static_cast<int>(k >> 32) * 64 + 32), static_cast<float>(static_cast<int>(static_cast<uint32_t>(k)) * 64 + 32), 34, wait_for); for (const PaintStroke* q : {&paint[0], &paint[1], static_cast<const PaintStroke*>(&g_paint), static_cast<const PaintStroke*>(&g_built_paint)}) paint_fields(*q); for (const StoneStroke* q : {&stone[0], &stone[1], static_cast<const StoneStroke*>(&g_stone), static_cast<const StoneStroke*>(&g_built_stone)}) stone_fields(*q);
    double x = 0, y = 0; int n = 0; for (const Fields* m : {static_cast<const Fields*>(&g_built), static_cast<const Fields*>(&g_change)}) for (const auto& [k, f] : *m) if (std::any_of(f.begin(), f.end(), [](float v) { return v != 0; })) { x += static_cast<int>(k >> 32) * 64 + 32; y += static_cast<int>(static_cast<uint32_t>(k)) * 64 + 32; ++n; }
    if (n) { E.x = static_cast<float>(x / n); E.y = static_cast<float>(y / n) - 450; E.z = 260; E.turn = 0; E.tilt = -.5f; } return true; // where something stands on the new map
}
void go_to_map(bool keep)
{
    if (U.map_to < 0 || U.map_to >= static_cast<int>(g_maps.size()) || Go.step) return; done_moving(); end_stroke(); if (!keep) { if (!put_back()) { U.map_to = -1; say("The last Save could not be brought back, so the map stays", kRed, 8); return; } } else if (g_unsaved && !save()) { U.map_to = -1; say("Could not save, so the map stays", kRed, 6); return; }
    Go.to = U.map_to; U.leaving = true; if (!can_switch(Go.to)) { go_restart(); return; } Go.ini = g_maps[static_cast<size_t>(Go.to)].folder + L"\\map.ini"; Live.as_built = true; Go.step = 1; Go.since = now(); Go.line = "Getting ready"; log("[Sculptor] over to the map %s, the game goes on", g_maps[static_cast<size_t>(Go.to)].name.c_str());
}
void go_tick()
{
    if (!Go.step) return; const double t = now();
    if (Go.step == 1) {
        g_build_after = false; if (B.step || sea_live_busy()) return; sea_live_stop(); std::string q; read_all(Go.ini, q); Go.out = fresh_folder(L"-map"); Go.process = start_python(beside_builder(L"map_swap.py"), {g_isle.world, beside(Go.ini, ini_line(q, "world")), Go.out}, Go.out + L"\\steps.txt"); if (!Go.process) { go_restart(); return; } Go.step = 2; Go.since = t; Go.line = "Looking at what is different"; return;
    }
    const auto over = [&] { Go.step = 0; Live.as_built = Live.broken = false; const int to = Go.to; if (!enter_map(Go.ini)) { log("[Sculptor] the other map cannot be read: a new start"); go_restart(); return; } if (g_map_now >= 0) g_map_now = to; U.map_to = -1; U.leaving = false; log("[Sculptor] now on %s after %.1f s: %zu fields built", g_isle.name.c_str(), (now() - Go.since) / 1000, g_built.size()); say("Welcome to " + g_isle.name, kAccent, 5); };
    if (Go.step == 2) {
        if (t - Go.looked < 100) return; Go.looked = t; if (WaitForSingleObject(Go.process, 0) != WAIT_OBJECT_0) { if (t - Go.since > 60000) { TerminateProcess(Go.process, 9); log("[Sculptor] the other map took too long: a new start"); go_restart(); } return; }
        DWORD code = 1; GetExitCodeProcess(Go.process, &code); CloseHandle(Go.process); Go.process = nullptr; std::string s; read_all(Go.out + L"\\steps.txt", s); while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back(); log("[Sculptor] the other map: %s (%lu)", s.substr(s.find_last_of('\n') + 1).c_str(), code); if (code) { go_restart(); return; } if (!there(Go.out + L"\\stream")) { over(); return; }
        Go.answered = false; Go.step = 3; Go.line = "The islands change places"; give_game(Go.out); return;
    }
    if (Go.answered) { Reader r{Go.answer}; const J v = r.read(); log("[Sculptor] the other map, the game says %s", Go.answer.c_str()); if (r.bad || !v["error"].s.empty()) go_restart(); else over(); return; }
    if (t - Go.since > 90000) { log("[Sculptor] no answer from the game: a new start"); go_restart(); }
}
