// sea_live.inl: the real water follows the Sea page while the game runs, without a build. A helper beside the builder (sea\sea_live.py, map.ini: builder=) stays open: it is asked through <folder>\ask.json, paints only what changed,
// answers in ready.json, and the game takes the few files by the same event as after a build. Nothing goes into the world: Save and Build do that. The game may only be asked one thing at a time, so building waits for the last answer.
struct { HANDLE process = nullptr; std::wstring dir; int asked = 0, done = 0, missed = 0; std::string shown, asking; bool ready = false, sent = false, broken = false, as_built = false; double since = 0, looked = 0, wait_from = 0; std::atomic<bool> answered{false}; } Live;
std::wstring beside_builder(const wchar_t* name) { return g_isle.builder.empty() ? std::wstring() : g_isle.builder.substr(0, g_isle.builder.find_last_of(L'\\') + 1) + name; }
bool there(const std::wstring& p) { return !p.empty() && GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }
std::wstring fresh_folder(const wchar_t* what) // in the map's own folder "live", which the start script names and empties: pieces made from the game must never lie beside the code
{
    wchar_t at[600]{}; const DWORD n = GetEnvironmentVariableW(L"ATLASVI_LIVE", at, 600); const std::wstring dir = n && n < 600 ? std::wstring(at) : g_isle.edits + L"\\live"; CreateDirectoryW(dir.c_str(), nullptr); SYSTEMTIME l; GetLocalTime(&l); wchar_t t[80]; std::swprintf(t, 80, L"\\%04d-%02d-%02d_%02d-%02d-%02d-%03d%ls", l.wYear, l.wMonth, l.wDay, l.wHour, l.wMinute, l.wSecond, l.wMilliseconds, what); CreateDirectoryW((dir + t).c_str(), nullptr); return dir + t;
}
HANDLE start_python(const std::wstring& script, std::initializer_list<std::wstring> with, const std::wstring& says) // nullptr = it did not start
{
    wchar_t py[600]{}; const DWORD n = GetEnvironmentVariableW(L"ATLASVI_PYTHON", py, 600); if (!n || n >= 600) return nullptr; SECURITY_ATTRIBUTES sa{sizeof sa, nullptr, TRUE}; const HANDLE f = CreateFileW(says.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, CREATE_ALWAYS, 0, nullptr); if (f == INVALID_HANDLE_VALUE) return nullptr;
    std::wstring c = L"\"" + std::wstring(py) + L"\" -u -X utf8 \"" + script + L"\""; for (const std::wstring& w : with) c += L" \"" + w + L"\""; STARTUPINFOW s{}; s.cb = sizeof s; s.dwFlags = STARTF_USESTDHANDLES; s.hStdOutput = s.hStdError = f; PROCESS_INFORMATION p{};
    const BOOL ok = CreateProcessW(nullptr, c.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | BELOW_NORMAL_PRIORITY_CLASS, nullptr, script.substr(0, script.find_last_of(L'\\')).c_str(), &s, &p); CloseHandle(f); if (!ok) return nullptr; CloseHandle(p.hThread); return p.hProcess;
}
void give_game(const std::wstring& folder) // the running game takes these files; its answer is the event "atlasvi:swapped"
{
    const std::string o = slashed(folder), m = "{\"folder\":\"" + o + "\\\\stream\",\"lines\":\"" + o + "\\\\lines.txt\"}"; static constexpr char name[] = "atlasvi:swap"; if (g_host && g_host->size >= offsetof(vise_host_api_v1, emit_event) + sizeof(g_host->emit_event) && g_host->emit_event) g_host->emit_event(g_host->ctx, {name, sizeof name - 1}, {m.data(), m.size()}, 0);
}
bool skins_busy(); bool can_live() { return !Live.broken && there(beside_builder(L"sea\\sea_live.py")) && GetEnvironmentVariableW(L"ATLASVI_PYTHON", nullptr, 0); }
std::string live_want() { return Live.as_built ? "null" : sea_text(); }
HANDLE g_helper_ends = nullptr; double g_helper_told = 0; // it was told to stop, but until it has really ended it holds the land's files, and a build could not write them
bool helper_gone() // one that does not end by itself within five seconds is ended
{
    if (!g_helper_ends) return true; if (WaitForSingleObject(g_helper_ends, 0) != WAIT_OBJECT_0) { if (now() - g_helper_told < 5000) return false; TerminateProcess(g_helper_ends, 9); log("[Sculptor] sea: the helper did not end by itself"); if (WaitForSingleObject(g_helper_ends, 500) != WAIT_OBJECT_0) return false; } CloseHandle(g_helper_ends); g_helper_ends = nullptr; return true;
}
void sea_live_stop() { if (!Live.process) return; write_all(Live.dir + L"\\stop", "", 0); if (g_helper_ends) CloseHandle(g_helper_ends); g_helper_ends = Live.process; g_helper_told = now(); Live.process = nullptr; Live.ready = Live.sent = false; Live.asked = Live.done = 0; Live.shown.clear(); }
bool sea_live_busy() // the game does not show the last word yet; never waits longer than some seconds
{
    if (!Live.process) return false; const bool busy = Live.sent || !Live.ready || Live.done < Live.asked || Live.shown != live_want(); if (!busy) { Live.wait_from = 0; return false; }
    if (Live.wait_from == 0) Live.wait_from = now(); if (now() - Live.wait_from < 8000) return true; Live.wait_from = 0; log("[Sculptor] sea: the helper is too slow, going on without it"); return false;
}
void live_failed(const char* why) { log("[Sculptor] sea: %s", why); sea_live_stop(); Live.broken = true; }
void sea_live_tick(bool page)
{
    const double t = now(); if (!Live.process) {
        if (!page || Live.as_built || !can_live() || !helper_gone()) return; Live.dir = fresh_folder(L"-sea"); Live.process = start_python(beside_builder(L"sea\\sea_live.py"), {g_isle.world, Live.dir}, Live.dir + L"\\steps.txt"); if (!Live.process) { Live.broken = true; log("[Sculptor] sea: the helper did not start"); return; }
        Live.ready = Live.sent = false; Live.asked = Live.done = 0; Live.shown.clear(); Live.since = t; return;
    }
    if (t - Live.looked < 60) return; Live.looked = t;
    if (Live.sent) { if (!Live.answered && t - Live.since < 20000) return; Live.sent = false; Live.shown = Live.asking; }
    if (!Live.ready || Live.done < Live.asked) {
        std::string s; if (read_all(Live.dir + L"\\ready.json", s)) { Reader r{s}; const J v = r.read(); if (!r.bad && v["n"].i(-1) == Live.asked) {
            if (!v["error"].s.empty()) { live_failed(v["error"].s.c_str()); return; } if (!Live.ready) { Live.ready = true; log("[Sculptor] sea: the helper is ready after %.1f s", (t - Live.since) / 1000); return; }
            Live.done = Live.asked; if (v["files"].i() > 0) { if (skins_busy()) { Live.done = Live.asked - 1; return; } Live.answered = false; Live.sent = true; Live.since = t; log("[Sculptor] sea: %d files for the game, made in %d ms", v["files"].i(), v["ms"].i()); give_game(Live.dir + L"\\" + std::to_wstring(Live.done)); } else Live.shown = Live.asking; return; } }
        if (WaitForSingleObject(Live.process, 0) == WAIT_OBJECT_0) { live_failed("the helper has ended"); return; } if (t - Live.since > 25000) live_failed("no answer from the helper"); return;
    }
    if (WaitForSingleObject(Live.process, 0) == WAIT_OBJECT_0) { sea_live_stop(); return; } // nothing was asked for half an hour: it starts again when it is needed
    const std::string want = live_want(); if (want == Live.shown) return; Live.asking = want; ++Live.asked; Live.since = t; const std::string q = "{\"n\": " + std::to_string(Live.asked) + ", \"sea\": " + want + "}";
    if (!write_all(Live.dir + L"\\ask.new", q.data(), q.size()) || !MoveFileExW((Live.dir + L"\\ask.new").c_str(), (Live.dir + L"\\ask.json").c_str(), MOVEFILE_REPLACE_EXISTING)) { // the helper, or a virus scanner, has the file open for a moment: again at the next look
        --Live.asked; if (++Live.missed < 60) return; live_failed("the helper's folder cannot be written"); return; }
    Live.missed = 0;
}
