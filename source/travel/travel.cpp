// travel.cpp: AtlasVI Travel, the small plugin that lies in the port one plays with. When the game starts it asks where to go: on with the story in Leonida, or to a map made with AtlasVI.
//
// A map is a whole world of its own, so the game has to start anew for it. Travel hands the map to AtlasVI's start script (door\atlas.ps1 -Play) and ends this game, which stands at its first screen then:
// nothing of the story is loaded yet. The map runs in AtlasVI's own copy of the game with a copy of the save, without the editor. Nothing in the port or in the real save is changed.
// Settings: AtlasVITravel.ini beside this file, written with all its lines at the first start.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define ISOLATION_AWARE_ENABLED 1
#include <windows.h>
#include <commctrl.h>

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdarg>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../include/vise.h"
#include "places.inl"

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='amd64' publicKeyToken='6595b64144ccf1df' language='*'\"")

namespace {
constexpr char kVersion[] = "1.0.0"; constexpr uint32_t kTitleStamp = 0x6AF783D4; // game build 1.0.2.1
const vise_host_api_v1* g_host = nullptr; std::wstring g_ini; Travel g_travel; vise_handle_t g_tick{}; std::atomic<HWND> g_box{nullptr}; std::atomic<bool> g_playing{false};
void log(const char* format, ...)
{
    char t[600]; va_list a; va_start(a, format); const int n = std::vsnprintf(t, sizeof t, format, a); va_end(a);
    if (n > 0 && g_host) g_host->log(g_host->ctx, VISE_LOG_INFO, {t, static_cast<uint64_t>(std::min(n, static_cast<int>(sizeof t) - 1))});
}
uint64_t g_base = 0; template <class T> T& at(uint64_t rva) { return *reinterpret_cast<T*>(g_base + rva); }
double now() { return static_cast<double>(GetTickCount64()); }
#define LIMITS_NAME "[Travel]"
#include "../plugin/limits.inl" // Open Horizon: also on the way round Leonida there is no end of the map
void VISE_CALL horizon_tick(void*, double) { limits_tick(); }
bool go(const Place& p) // AtlasVI's start script takes over; it waits until this game is gone
{
    std::wstring c = L"powershell.exe -NoProfile -ExecutionPolicy Bypass -File \"" + g_travel.home + L"\\door\\atlas.ps1\" -Play -After " + std::to_wstring(GetCurrentProcessId()) + L" -Map \"" + p.folder + L"\"";
    STARTUPINFOW s{}; s.cb = sizeof s; PROCESS_INFORMATION i{}; const std::wstring at = g_travel.home + L"\\door";
    if (!CreateProcessW(nullptr, c.data(), nullptr, nullptr, FALSE, CREATE_NEW_CONSOLE, nullptr, at.c_str(), &s, &i)) { log("[Travel] the start script did not start (%lu)", GetLastError()); return false; }
    CloseHandle(i.hThread); CloseHandle(i.hProcess); return true;
}
HRESULT CALLBACK box(HWND w, UINT what, WPARAM, LPARAM, LONG_PTR)
{
    if (what == TDN_CREATED) { g_box = w; SetWindowPos(w, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE); SetForegroundWindow(w); }
    if (what == TDN_TIMER && g_playing) SendMessageW(w, TDM_CLICK_BUTTON, IDCANCEL, 0); // somebody went on in the game itself: the story it is
    if (what == TDN_DESTROYED) g_box = nullptr; return S_OK;
}
int ask_nicely() // the launcher's own screen for it (source\launcher\Travel.cs): 0 = Leonida, else the number of the place, -1 = it could not be shown
{
    const std::wstring exe = g_travel.home + L"\\AtlasVI Launcher.exe"; std::error_code e; if (!std::filesystem::exists(exe, e)) return -1; wchar_t t[MAX_PATH + 1]; if (!GetTempPathW(MAX_PATH, t)) return -1; const std::wstring list = std::wstring(t) + L"AtlasVI Travel " + std::to_wstring(GetCurrentProcessId()) + L".txt";
    std::vector<int> which; { std::string l = "\xEF\xBB\xBF"; for (size_t i = 0; i < g_travel.places.size(); ++i) if (g_travel.places[i].on) { which.push_back(static_cast<int>(i + 1)); l += narrow(g_travel.places[i].folder) + "\r\n"; } std::ofstream(std::filesystem::path(list), std::ios::binary) << l; }
    std::wstring c = L"\"" + exe + L"\" --travel \"" + list + L"\""; STARTUPINFOW s{}; s.cb = sizeof s; PROCESS_INFORMATION i{}; DWORD code = 1000; if (!CreateProcessW(exe.c_str(), c.data(), nullptr, nullptr, FALSE, 0, nullptr, g_travel.home.c_str(), &s, &i)) { std::filesystem::remove(list, e); return -1; }
    AllowSetForegroundWindow(i.dwProcessId); while (WaitForSingleObject(i.hProcess, 200) == WAIT_TIMEOUT) if (g_playing) { TerminateProcess(i.hProcess, 0); break; } // somebody went on in the game itself: the story it is
    if (!g_playing) GetExitCodeProcess(i.hProcess, &code); else code = 0; CloseHandle(i.hThread); CloseHandle(i.hProcess); { std::ifstream f(std::filesystem::path(list), std::ios::binary); const std::string now{std::istreambuf_iterator<char>(f), {}}; if (take_added(now, g_travel, which)) { write_travel(g_ini, g_travel); log("[Travel] a map was added"); } } std::filesystem::remove(list, e); return code == 0 ? 0 : code <= which.size() ? which[code - 1] : -1;
}
int ask_plainly() // Windows' own box, should the launcher be missing
{
    if (g_travel.places.empty()) return 0; std::vector<std::wstring> words; words.push_back(L"Leonida\nGo on with your story"); for (const Place& p : g_travel.places) if (p.on) words.push_back(p.name + L"\nA map made with AtlasVI");
    std::vector<TASKDIALOG_BUTTON> b; int id = 100; b.push_back({id, words[0].c_str()}); for (size_t i = 0, k = 1; i < g_travel.places.size(); ++i) if (g_travel.places[i].on) b.push_back({static_cast<int>(101 + i), words[k++].c_str()});
    TASKDIALOGCONFIG c{}; c.cbSize = sizeof c; c.dwFlags = TDF_USE_COMMAND_LINKS | TDF_ALLOW_DIALOG_CANCELLATION | TDF_CALLBACK_TIMER | TDF_SIZE_TO_CONTENT; c.pszWindowTitle = L"AtlasVI Travel"; c.pszMainInstruction = L"Where do you want to go?";
    c.pszContent = L"On a map you play with a copy of your save. Your story stays as it is."; c.pButtons = b.data(); c.cButtons = static_cast<UINT>(b.size()); c.nDefaultButton = 100; c.pfCallback = box;
    int chosen = 0; if (FAILED(TaskDialogIndirect(&c, &chosen, nullptr, nullptr))) { log("[Travel] the question could not be shown"); return 0; } return chosen > 100 ? chosen - 100 : 0;
}
DWORD WINAPI travel(void*)
{
    const int start = g_travel.start; int to = start >= 0 ? start : ask_nicely(); if (to < 0) to = ask_plainly(); if (!to) { log("[Travel] staying in Leonida"); return 0; }
    const Place& p = g_travel.places[static_cast<size_t>(to - 1)]; if (g_playing) { log("[Travel] the story is running already, so nothing is closed"); return 0; }
    log("[Travel] off to a map"); if (go(p)) { Sleep(300); TerminateProcess(GetCurrentProcess(), 0); } return 0;
}
void VISE_CALL tick(void*, double) // once the story has a character, nothing may close the game any more
{
    static int wait = 0; if (g_playing || ++wait % 30) return; vise_native_ctx_v1 c{}; c.size = sizeof c; if (g_host->invoke_native(g_host->ctx, 0x6471F11FF69D8A77 /* the player's character */, &c) == VISE_OK && c.returns[0]) g_playing = true;
}
} // namespace

VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info)
{
    if (!host || !info || host->size < offsetof(vise_host_api_v1, resolve_native_name) || host->abi_major != VISE_ABI_MAJOR) return VISE_ERR_ABI_MISMATCH;
    static constexpr char name[] = "AtlasVI Travel", author[] = "jazzuui"; info->size = sizeof(*info); info->abi_major = VISE_ABI_MAJOR; info->abi_minor = 0; info->name = {name, sizeof name - 1}; info->version = {kVersion, sizeof kVersion - 1}; info->author = {author, sizeof author - 1}; g_host = host;
    if (GetEnvironmentVariableW(L"SCULPTOR_ISLAND", nullptr, 0)) { log("[Travel] this game is on a map already: asleep"); return VISE_OK; }
    static vise_handle_t horizon{}; vise_target_image_info_v1 image{}; image.size = sizeof image; if (host->target_image(host->ctx, &image) == VISE_OK && image.base_address && image.coff_timestamp == kTitleStamp) { g_base = image.base_address; host->register_tick(host->ctx, horizon_tick, nullptr, &horizon); } else log("[Travel] another build of the game: it keeps its limits");
    HMODULE m = nullptr; wchar_t w[600]; GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, reinterpret_cast<LPCWSTR>(&tick), &m); const DWORD n = GetModuleFileNameW(m, w, 600); if (!n || n >= 600) return VISE_OK; g_ini = w; g_ini.resize(g_ini.find_last_of(L'\\') + 1); g_ini += L"AtlasVITravel.ini";
    read_travel(g_ini, g_travel); write_travel(g_ini, g_travel); std::error_code c; if (g_travel.home.empty() || !std::filesystem::exists(std::filesystem::path(g_travel.home) / L"door" / L"atlas.ps1", c)) { log("[Travel] AtlasVI was not found: write its folder behind atlasvi= in AtlasVITravel.ini"); return VISE_OK; }
    log("[Travel] v%s: %d map(s), start_in=%s", kVersion, static_cast<int>(g_travel.places.size()), g_travel.start < 0 ? "Ask" : g_travel.start == 0 ? "Leonida" : "a map"); if (g_travel.start == 0) return VISE_OK;
    host->register_tick(host->ctx, tick, nullptr, &g_tick); if (HANDLE t = CreateThread(nullptr, 0, travel, nullptr, 0, nullptr)) CloseHandle(t); return VISE_OK;
}
VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1*) { limits_end(); g_playing = true; for (int i = 0; g_box && i < 40; ++i) Sleep(50); }
