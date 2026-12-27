// start.inl: past the game's first screen by itself. It is plain navy with white words at the bottom right and waits for a key. Pressed is the real Enter, then Shift, and after some seconds the controller's A, only pretended;
// only while that screen is really up and the game is the window in front. What happens is told to the launcher through a small file.
void news(const char* what, const std::string& text) // "what|text", read by the launcher's window
{
    wchar_t p[600]; const DWORD n = GetEnvironmentVariableW(L"ATLASVI_STATUS", p, 600); if (!n || n >= 600) return; HANDLE f = CreateFileW(p, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr); if (f == INVALID_HANDLE_VALUE) return;
    const std::string l = std::string(what) + "|" + text + "\r\n"; DWORD o = 0; WriteFile(f, l.data(), static_cast<DWORD>(l.size()), &o, nullptr); CloseHandle(f);
}
bool navy_screen(const uint8_t* bgra, int w, int h) // the middle is one even navy, and there is white at the bottom right
{
    if (!bgra || w < 64 || h < 64) return false; const auto at_ = [&](float x, float y) { return bgra + (static_cast<size_t>(std::min(h - 1, static_cast<int>(y * static_cast<float>(h)))) * static_cast<size_t>(w) + static_cast<size_t>(std::min(w - 1, static_cast<int>(x * static_cast<float>(w))))) * 4; };
    int even = 0, white = 0; for (int j = 0; j < 14; ++j) for (int i = 0; i < 24; ++i) { const uint8_t* p = at_(.2f + .6f * (static_cast<float>(i) + .5f) / 24, .2f + .6f * (static_cast<float>(j) + .5f) / 14); even += std::abs(p[2] - 34) < 9 && std::abs(p[1] - 34) < 9 && std::abs(p[0] - 46) < 11; }
    if (even < 24 * 14 * 95 / 100) return false; for (int j = 0; j < 90; ++j) for (int i = 0; i < 260; ++i) { const uint8_t* p = at_(.6f + .39f * static_cast<float>(i) / 260, .86f + .13f * static_cast<float>(j) / 90); white += p[0] > 185 && p[1] > 185 && p[2] > 185; } return white >= 12;
}
bool sees_navy(HWND game)
{
    RECT r; if (!GetClientRect(game, &r) || r.right < 64 || r.bottom < 64) return false; BITMAPINFO b{}; b.bmiHeader.biSize = sizeof b.bmiHeader; b.bmiHeader.biWidth = r.right; b.bmiHeader.biHeight = -r.bottom; b.bmiHeader.biPlanes = 1; b.bmiHeader.biBitCount = 32;
    void* bits = nullptr; HDC dc = CreateCompatibleDC(nullptr); HBITMAP m = dc ? CreateDIBSection(dc, &b, DIB_RGB_COLORS, &bits, nullptr, 0) : nullptr; bool yes = false; if (m && bits) { HGDIOBJ old = SelectObject(dc, m); if (PrintWindow(game, dc, 3)) { GdiFlush(); yes = navy_screen(static_cast<const uint8_t*>(bits), r.right, r.bottom); } SelectObject(dc, old); } if (m) DeleteObject(m); if (dc) DeleteDC(dc); return yes; // only the game's own window is ever looked at
}
void real_key(WORD vk) { INPUT i{}; i.type = INPUT_KEYBOARD; i.ki.wVk = vk; i.ki.wScan = static_cast<WORD>(MapVirtualKeyW(vk, MAPVK_VK_TO_VSC)); SendInput(1, &i, sizeof i); Sleep(150); i.ki.dwFlags = KEYEVENTF_KEYUP; SendInput(1, &i, sizeof i); }
bool pad_a()
{
    struct Pad { uint16_t buttons; uint8_t lt, rt; int16_t s[4]; }; const HMODULE x = GetModuleHandleW(L"xinput1_4.dll"); const auto set = x ? reinterpret_cast<void(__cdecl*)(const Pad*, int32_t)>(reinterpret_cast<void*>(GetProcAddress(x, "vise_xinput_set_virtual_pad"))) : nullptr; if (!set) return false;
    Pad a{}; set(&a, 1); Sleep(1200); a.buttons = 0x1000; set(&a, 1); Sleep(200); a.buttons = 0; set(&a, 1); Sleep(300); set(&a, 0); return true;
}
// VISE counts the map's files (20 s for a big map with a cold disk) while the game already waits on the navy screen. Whoever leaves that screen before gets the game's old land instead of the map (seen twice): so no key until VISE stands between the game and its files
bool files_ready(const std::string& log_) { return log_.find("hooked strPackfileManager::RegisterStreamingFile") != std::string::npos; } // the last of its two hooks, up to 2 s after "initial stream scan"; the line stood in all of 69 starts
bool files_ready()
{
    static bool yes = false; if (yes) return true; static std::wstring at; if (at.empty()) { wchar_t p[600]; const DWORD n = GetModuleFileNameW(nullptr, p, 600); if (!n || n >= 600) return true; at = p; at.resize(at.find_last_of(L"\\/") + 1); at += L"vise.log"; }
    HANDLE f = CreateFileW(at.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr); if (f == INVALID_HANDLE_VALUE) return false; std::string t(1 << 20, 0); DWORD got = 0; ReadFile(f, t.data(), static_cast<DWORD>(t.size()), &got, nullptr); CloseHandle(f); t.resize(got); return yes = files_ready(t);
}
std::atomic<bool> g_in_world{false}, g_wrong_start{false};
DWORD WINAPI start_thread(void*)
{
    int tries = 0, pads = 0; bool told = false, waited = false; const double began = now(); double last = 0, behind = 0, navy = 0; int gone = 0;
    while (!g_in_world && now() - began < 120 * 60000.0) { // a port that starts for the first time may make its shaders for an hour, and takes no key before that
        Sleep(700); const HWND game = game_window(); if (!game || g_in_world || !sees_navy(game)) { if (waited && game && !files_ready() && ++gone == 4) { waited = false; g_wrong_start = true; log("[Sculptor] A WRONG START: somebody left the navy screen before the map's files were ready, the old land will show"); news("news", "Started too early: please close the game and start again"); } if (tries && now() - last > 9000) { news("news", "Loading your map..."); tries = 0; } continue; }
        gone = 0; if (!navy) navy = now(); if (!files_ready() && now() - navy < 180000) { if (!waited) { waited = true; log("[Sculptor] the navy screen is up, but the map's files are not ready yet: waiting"); news("news", "Reading your map's files. Please don't press anything yet..."); } continue; } if (waited) { Sleep(1500); waited = false; log("[Sculptor] the map's files are ready after %.1f s", (now() - navy) / 1000); }
        if (GetForegroundWindow() != game || GetAsyncKeyState(VK_MENU) < 0 || GetAsyncKeyState(VK_CONTROL) < 0) { // something else is in front: no keys then (they would land there), only the pretended controller, which reaches nothing but the game
            if (!behind) behind = now(); if (now() - behind > 5000 && pads < 4) { behind = now(); ++pads; const bool did = pad_a(); log("[Sculptor] the navy screen is up behind another window: %s", did ? "the controller's A" : "no pretended controller here"); } else if (pads >= 2 && !told) { told = true; news("news", "Click on the game and press Enter there"); } continue; }
        if (now() - last < (tries < 6 ? 3500 : 15000)) continue; last = now(); ++tries; if (tries == 1) { log("[Sculptor] the navy screen is up: pressing Enter"); real_key(VK_RETURN); } else if (tries == 2) { log("[Sculptor] still navy: pressing Shift"); real_key(VK_LSHIFT); }
        else if (tries < 6) { const bool did = pad_a(); log("[Sculptor] still navy: %s", did ? "the controller's A" : "no pretended controller here"); last = now(); } else { if (tries == 6) { news("news", "Press Enter in the game"); log("[Sculptor] still navy: from now on a key every 15 s"); } if (tries % 2) pad_a(); else real_key(VK_RETURN); last = now(); }
    }
    return 0;
}
