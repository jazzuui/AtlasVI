// build.inl: the Build button. The saved plan is made into real ground by the map's own builder (a program beside the map, map.ini: builder=), then the running game takes the new files:
//   1. save()  2. the builder: <python> -u <builder> <plan folder> <world> <out folder>; each line it writes is a step, exit code 0 = good; it puts the result into the world, and into <out>\stream every file that is another one now, with the new lines of the list in <out>\lines.txt
//   3. event "atlasvi:swap" {"folder":"<out>\\stream","lines":"<out>\\lines.txt"}  4. the answer "atlasvi:swapped" {"files":n,"left":n,"error":""}  5. <world>\built is read again, so what is built counts once
struct { int step = 0; HANDLE process = nullptr; std::wstring out, log_; double since = 0, looked = 0; std::string line; std::atomic<bool> answered{false}; std::string answer, careful; vise_handle_t event{}; bool failed = false, second = false; } B; // step: 0 nothing, 1 the builder works, 2 the game takes the files, 3 another build on this PC is waited for, 4 it starts as soon as the sea's helper has ended, 5 it did not work and starts once more
std::string slashed(const std::wstring& w) { std::string u(w.size() * 4 + 4, 0), o; u.resize(static_cast<size_t>(WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), u.data(), static_cast<int>(u.size()), nullptr, nullptr))); for (const char c : u) { if (c == '\\' || c == '"') o += '\\'; o += c; } return o; }
#include "sea_live.inl"
bool go_answer(vise_str_view_t t); void tell(const std::string& t, double seconds) { g_tell = t; E.say_until = now() + seconds * 1000; } // said on the screen while the editor is closed
void build_end(const std::string& t, Colour c, double s) { if (B.process) { CloseHandle(B.process); B.process = nullptr; } B.step = 0; B.line.clear(); B.failed = c.r == kRed.r; if (g_open) say(t, c, s); else tell(t, s); log("[Sculptor] build: %s", t.c_str()); }
std::string plain_reason(const std::string& t) // the builder's last line, "It could not be built: your land is ...", as a sentence. Empty when it is not one of these
{
    const size_t a = t.find_last_of('\n'); std::string l = a == std::string::npos ? t : t.substr(a + 1); const size_t b = l.find(": "); if (l.rfind("It could not be ", 0) != 0 || b == std::string::npos) return ""; l.erase(0, b + 2); while (!l.empty() && (l.back() == '\r' || l.back() == ' ')) l.pop_back(); if (l.empty()) return "";
    l[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(l[0]))); if (l.back() != '.') l += '.'; return l;
}
void careful_lines(const std::string& t) // what the builder wants the user to know, lines that begin with CAREFUL: said once more when everything is done
{
    B.careful.clear(); int n = 0; for (size_t p = 0; p < t.size();) { size_t e = t.find('\n', p); if (e == std::string::npos) e = t.size(); std::string l = t.substr(p, e - p); p = e + 1; while (!l.empty() && (l.back() == '\r' || l.back() == ' ')) l.pop_back(); if (l.rfind("CAREFUL", 0) != 0) continue; log("[Sculptor] build: %s", l.c_str()); if (++n > 1) continue; size_t a = 7; while (a < l.size() && (l[a] == ',' || l[a] == ':' || l[a] == ' ')) ++a; l.erase(0, a); if (l.size() > 140) l = l.substr(0, 137) + "..."; B.careful = l; }
    if (n > 1) B.careful += " (and " + std::to_string(n - 1) + " more, in the build's notes)";
}
void build_done(const std::string& t, Colour c, double s) { if (B.careful.empty()) { build_end(t, c, s); return; } const std::string w = "Built, but careful: " + B.careful; B.careful.clear(); build_end(w, kYellow, 14); }
bool skins_busy(); void skins_listen(const std::string& a); int skins_in(const std::wstring& stream); // skins_view.inl: painted arches go into the game the same way, one thing at a time
void VISE_CALL build_answer(void*, vise_str_view_t, vise_str_view_t t) { if (go_answer(t)) return; if (skins_busy()) { skins_listen(std::string(t.data, t.len)); return; } if (Live.sent && !Live.answered) { Live.answered = true; return; } if (B.step == 2 && !B.answered) { B.answer.assign(t.data, t.len); B.answered = true; } }
#include "taken.inl"
void built_again() // the pieces in the game are new ones: what they hold already does not count a second time
{
    const bool over = Tk.over; /* the ground is known already */ forget_pieces(); const Fields was = std::move(over ? Tk.land : g_built); const PaintStroke wasp = std::move(over ? Tk.paint : g_built_paint); /* over 1 GB on a map that is drawn everywhere: not copied */ const StoneStroke wass = std::move(over ? Tk.stone : g_built_stone); Tk = {}; read_built(!over, true); std::unordered_set<int64_t> land; for (const Fields* m : {&was, static_cast<const Fields*>(&g_built), static_cast<const Fields*>(&g_change), static_cast<const Fields*>(&g_fit)}) for (const auto& [k, f] : *m) land.insert(k);
    for (const int64_t k : land) tiles_round(static_cast<float>(static_cast<int>(k >> 32) * 64 + 32), static_cast<float>(static_cast<int>(static_cast<uint32_t>(k)) * 64 + 32), 34, wait_for); paint_fields(wasp); paint_fields(g_built_paint); paint_fields(g_paint); stone_fields(wass); stone_fields(g_built_stone); stone_fields(g_stone);
}
bool g_build_after = false; // saved while a build was running: one more after it
bool g_build_again = false; int g_build_tries = 0; // another build on this PC, of another map, is waited for
int helpers() // how many programs may work on the ground at once: each may take more than 2 GB, and a PC without any left would take the game down too
{
    MEMORYSTATUSEX m{}; m.dwLength = sizeof m; if (!GlobalMemoryStatusEx(&m)) return 4; return std::clamp(static_cast<int>((static_cast<double>(m.ullAvailPageFile) / 1073741824.0 - 10) / 2.4), 2, 16);
}
void build_start();
bool test_copy() { return GetEnvironmentVariableW(L"SCULPTOR_EDITS", nullptr, 0) && !GetEnvironmentVariableW(L"SCULPTOR_BUILDS", nullptr, 0); } // a test game works on a borrowed copy of the plan: that one is never built into the map's own world, unless the test says that the whole map is its own
void build_now()
{
    if (test_copy()) { log("[Sculptor] build: a borrowed plan, nothing is built"); if (g_unsaved) save(); return; } if (B.step) return; if (sea_live_busy()) { g_build_after = true; return; } sea_live_stop(); if (!g_build_again) g_build_tries = 0; g_build_again = false; wchar_t py[600]{}; const DWORD n = GetEnvironmentVariableW(L"ATLASVI_PYTHON", py, 600);
    if (g_isle.builder.empty() || GetFileAttributesW(g_isle.builder.c_str()) == INVALID_FILE_ATTRIBUTES) { say("This map has no builder yet. Your work is safe with Save", kYellow, 6); return; } if (!n || n >= 600) { say("Building needs Python on this PC", kYellow, 6); return; }
    end_stroke(); if (!on_disk()) save_behind(); keep_here(); B.second = false; g_edits_built = g_edits; B.line = "Getting ready"; if (Saver.busy || Saver.failed || !helper_gone()) { B.step = 4; B.since = now(); return; } build_start();
}
void build_start() // the saved plan goes to the builder
{
    wchar_t py[600]{}; GetEnvironmentVariableW(L"ATLASVI_PYTHON", py, 600); const std::wstring dir = g_isle.builder.substr(0, g_isle.builder.find_last_of(L'\\')); B.out = fresh_folder(L""); B.log_ = B.out + L"\\steps.txt";
    SECURITY_ATTRIBUTES sa{sizeof sa, nullptr, TRUE}; const HANDLE f = CreateFileW(B.log_.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, CREATE_ALWAYS, 0, nullptr); if (f == INVALID_HANDLE_VALUE) { build_end("The builder's folder cannot be written", kRed, 6); return; }
    std::wstring c = L"\"" + std::wstring(py) + L"\" -u -X utf8 \"" + g_isle.builder + L"\" \"" + g_isle.edits + L"\" \"" + g_isle.world + L"\" \"" + B.out + L"\""; STARTUPINFOW s{}; s.cb = sizeof s; s.dwFlags = STARTF_USESTDHANDLES; s.hStdOutput = s.hStdError = f; PROCESS_INFORMATION p{};
    const int many = B.second ? 2 : helpers(); wchar_t had[40]{}; const DWORD had_n = GetEnvironmentVariableW(L"PROCS", had, 40); SetEnvironmentVariableW(L"PROCS", std::to_wstring(many).c_str()); const BOOL ok = CreateProcessW(nullptr, c.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | BELOW_NORMAL_PRIORITY_CLASS, nullptr, dir.c_str(), &s, &p); SetEnvironmentVariableW(L"PROCS", had_n && had_n < 40 ? had : nullptr); CloseHandle(f); if (!ok) { build_end("The builder did not start", kRed, 6); return; } CloseHandle(p.hThread);
    B.process = p.hProcess; B.step = 1; B.since = now(); B.line = "Getting ready"; log("[Sculptor] build: the builder works, with %d helpers at most", many);
}
bool can_build() { return !test_copy() && !g_isle.builder.empty() && GetFileAttributesW(g_isle.builder.c_str()) != INVALID_FILE_ATTRIBUTES && GetEnvironmentVariableW(L"ATLASVI_PYTHON", nullptr, 0); }
void save_pressed() // Save builds too, where that is possible
{
    if (can_build() && !B.step) { build_now(); if (g_build_after) { save_behind(); keep_here(); } if (B.step || g_build_after) say("Saved", kAccent, 2); return; } save_behind(); keep_here(); if (Saver.failed) return;
    if (B.step) { g_build_after = true; say("Saved. It goes into the next build", kAccent); } else say("Saved", kAccent);
}
void leave_editor() // out of the editor: the same as Save, and it says so
{
    const bool had = g_unsaved; const uint32_t before = g_edits; close_editor(); /* what was still in the hand is put down there */ const bool fresh = had || g_edits != before, plan = g_edits != g_edits_built; if (g_unsaved) { tell("Could not save! Is the disk full? Press B and try again", 10); return; } if (loose()) keep_here(); if (!fresh && !plan) return;
    if (plan && B.step) g_build_after = true; else if (plan && can_build()) build_now(); if (!g_open && !g_unsaved) tell(plan && (B.step || g_build_after) ? "Saved. Your changes are being built, that takes a moment" : "Saved", plan ? 5 : 2.5);
}
void build_tick()
{
    if (!B.step && g_build_after) { g_build_after = false; build_now(); return; }
    if (!B.step) return; const double t0 = now();
    if (B.step == 3) { if (t0 - B.since > 2000) { B.step = 0; g_build_again = true; build_now(); } return; } if (B.step == 4) { if (Saver.busy) return; if (!save_wait() || !g_disk.any) { g_edits_built = g_edits - 1; build_end(g_open ? "Could not save, so nothing was built" : "Could not save! Is the disk full? Press B and try again", kRed, 10); return; } /* saver_tick was here first and marked the work as not saved */ if (helper_gone()) build_start(); return; } if (B.step == 5) { if (t0 - B.since > 2500) build_start(); return; }
    if (B.step == 1) {
        if (t0 - B.looked < 200) return; B.looked = t0; std::string t; if (read_all(B.log_, t)) { while (!t.empty() && (t.back() == '\n' || t.back() == '\r')) t.pop_back(); const size_t a = t.find_last_of('\n'); std::string q = a == std::string::npos ? t : t.substr(a + 1); if (q.size() > 60) q.resize(60); if (!q.empty()) B.line = q; }
        DWORD code = STILL_ACTIVE; if (WaitForSingleObject(B.process, 0) != WAIT_OBJECT_0) { if (t0 - B.since > 600000) { TerminateProcess(B.process, 9); build_end("The builder took too long and was stopped", kRed, 8); } return; }
        if (skins_busy()) return; GetExitCodeProcess(B.process, &code); read_all(B.log_, t); /* its last words may have come after the look above */ while (!t.empty() && (t.back() == '\n' || t.back() == '\r')) t.pop_back(); careful_lines(code ? std::string() : t); if (code && B.line.find("still running") != std::string::npos && ++g_build_tries < 60) { CloseHandle(B.process); B.process = nullptr; B.step = 3; B.since = t0; B.line = "Waiting for another build"; if (g_build_tries == 1) log("[Sculptor] build: another one is running, waiting"); return; }
        if (code == 2) if (const std::string why = plain_reason(t); !why.empty()) { log("[Sculptor] the builder's last words: %s", why.c_str()); build_end(g_open ? "This could not be built" : "This could not be built. Open the editor to see why", kRed, 8); g_why = {"Not built", why + " Your work is saved, and the map is as it was."}; return; } // it would not work the second time either
        if (code) { // a file that was still held, or no memory left at that moment: once more, with fewer helpers, before the user hears of it
            log("[Sculptor] the builder's last words: %s", t.substr(t.find_last_of('\n') + 1, 300).c_str()); CloseHandle(B.process); B.process = nullptr; if (!B.second) { B.second = true; B.step = 5; B.since = t0; B.line = "Once more"; log("[Sculptor] build: it did not work, once more"); return; }
            build_end(t.find("WinError 1455") != std::string::npos || t.find("MemoryError") != std::string::npos ? "Not enough memory to build. Your work is saved. Close some programs and press Save" : "Building did not work. Your work is saved, the map is as it was", kRed, 8); return; }
        CloseHandle(B.process); B.process = nullptr; log("[Sculptor] build: made in %.1f s", (t0 - B.since) / 1000); if (GetFileAttributesW((B.out + L"\\stream").c_str()) == INVALID_FILE_ATTRIBUTES) { built_again(); build_done(g_open ? "Everything was built already" : "Saved", kAccent, g_open ? 5 : 2.5); return; }
        hold_me(); if (P.held) tell("Your new land goes in, hold on a moment", 3); taking_begins(); B.answered = false; B.step = 2; B.since = t0; B.line = "The game takes the new ground"; const std::string o = slashed(B.out), m = "{\"folder\":\"" + o + "\\\\stream\",\"lines\":\"" + o + "\\\\lines.txt\"}"; static constexpr char name[] = "atlasvi:swap"; if (g_host->size >= offsetof(vise_host_api_v1, emit_event) + sizeof(g_host->emit_event) && g_host->emit_event) g_host->emit_event(g_host->ctx, {name, sizeof name - 1}, {m.data(), m.size()}, 0); return;
    }
    if (P.held && (B.answered || t0 - B.since > 15000)) let_me_go(); // more than that nobody is held
    if (B.answered) {
        const std::string a = B.answer; Reader r{a}; const J v = r.read(); log("[Sculptor] build: the game says %s", a.c_str()); if ((r.bad || !v["error"].s.empty()) && !Tk.over) build_done("Built. It shows the next time the map starts", kYellow, 8); /* the old pieces stand, so the old count stays */ else { built_again(); char t[90]; const int own = skins_in(B.out + L"\\stream"), all = v["files"].i() - own, late = std::max(0, v["left"].i() - own), here = all - late; /* painted arches show their paint already, and as long as they stand the game keeps their old file */ /* late: the game keeps the old copy of a few for a while. Nothing is missing on the screen then (the editor has bent that copy already), and whoever comes back later sees the new one: so nobody is told to start again */ if (here > 0) std::snprintf(t, sizeof t, here == 1 ? "Built! %d piece is real ground now" : "Built! %d pieces are real ground now", here); else std::snprintf(t, sizeof t, "%s", late > 0 ? "Built! It shows a little later" : "Built!"); build_done(t, kAccent, 6); if (!g_open) lift_me(); } return;
    }
    if (t0 - B.since > 60000 && Tk.over) { built_again(); build_done("Built!", kAccent, 6); return; } if (t0 - B.since > 60000) build_done("Built. It shows the next time the map starts", kYellow, 8); // nobody in the game answered: the pieces that stand are the old ones, and so is what counts
}
bool building() { return B.step != 0; }
// other plugins and map scripts may say something to the player: event "atlasvi:say" {"text": "...", "seconds": 5}. It shows with the editor closed too
struct { std::mutex lock; std::string text; vise_handle_t event{}; } g_word;
void VISE_CALL word_came(void*, vise_str_view_t, vise_str_view_t t) { if (!t.data || t.len > 2000) return; std::lock_guard g(g_word.lock); g_word.text.assign(t.data, t.len); }
void word_tick()
{
    std::string t; { std::lock_guard g(g_word.lock); t.swap(g_word.text); } if (t.empty()) return; Reader r{t}; J v = r.read(); std::string w = v["text"].s; if (!r.bad && v.k == '"') { w = v.s; Reader again{v.s}; const J in = again.read(); if (!again.bad && in.k == '{') { v = in; w = v["text"].s; } } /* a script that sends plain words arrives as words in quotes */ if (r.bad || w.empty()) return; for (char& c : w) if (static_cast<unsigned char>(c) < 32) c = ' '; if (w.size() > 110) { w.resize(107); w += "..."; }
    const double s = std::clamp(static_cast<double>(v["seconds"].f(5)), 1., 15.); log("[Sculptor] said for another plugin: %s", w.c_str()); if (g_open) say(w, kText, s); else { g_tell = w; E.say_until = now() + s * 1000; }
}
vise_handle_t g_cover_event{};
void VISE_CALL cover_came(void*, vise_str_view_t, vise_str_view_t t) { if (!t.data || t.len > 200) return; const std::string s(t.data, t.len); Reader r{s}; const J v = r.read(); if (!r.bad && v.k == '{') { const bool on = v["on"].k == 't'; g_cover_till = on ? now() + 90000 : -1e12; if (on && g_cover_word == 0) g_cover_word = 1; else if (!on && g_cover_word == 1) g_cover_word = 2; } } // forgotten to say when it ends: after a minute and a half
void build_listen(const vise_host_api_v1* host) { { static constexpr char cover[] = "atlasvi:covered"; if (host->subscribe_event(host->ctx, {cover, sizeof cover - 1}, &cover_came, nullptr, &g_cover_event) != VISE_OK) log("[Sculptor] no word from scripts that cover the screen possible"); } { static constexpr char bare[] = "atlasvi:bare"; if (host->subscribe_event(host->ctx, {bare, sizeof bare - 1}, &bare_came, nullptr, &g_bare_event) != VISE_OK) log("[Sculptor] no word from the map's script about the arrival possible"); } cars_listen(host); { static constexpr char word[] = "atlasvi:say"; if (host->subscribe_event(host->ctx, {word, sizeof word - 1}, &word_came, nullptr, &g_word.event) != VISE_OK) log("[Sculptor] no words from other plugins possible"); } static constexpr char name[] = "atlasvi:swapped"; if (host->subscribe_event(host->ctx, {name, sizeof name - 1}, &build_answer, nullptr, &B.event) != VISE_OK) log("[Sculptor] build: no answers from the game possible"); }
std::string build_line() { return B.step ? "Building: " + B.line : std::string(); }
