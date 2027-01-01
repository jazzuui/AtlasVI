// aside.inl: the port's own menu over the editor (Vodka's settings, F10 or what its settings file says). Its key goes to the game, our menus step aside, and when that menu is closed one is back in the editor, just where one was.
// The port reads its keys only while the game's own window is in front, and it says nowhere that its menu is open. One sees it by the window it lays over the game for the mouse, or by the mouse's arrow, which the game itself never shows
struct Eyes { bool child, arrow, front, key, leave; }; // that window is there; the arrow is seen; the game's window is in front; the menu's key is still held; the editor's own key was pressed
struct Aside { int is = 0; double since = 0, seen = 0, gone = 0; bool sent = false; }; // is: 0 no, 1 waiting for the menu, 2 it is open
enum class Turn { Wait, Send, Back };
Turn aside_step(Aside& a, double t, const Eyes& e)
{
    if (!a.is) return Turn::Back; if (e.leave && t - a.since > 250) return Turn::Back; const bool open = e.child || (e.arrow && e.front);
    if (a.is == 1) {
        if (!open) a.seen = 0; else if (t - a.since > 100) { if (a.seen == 0) a.seen = t; if (e.child || t - a.seen > 150) { a.is = 2; a.gone = 0; } return Turn::Wait; }
        if (!open && !a.sent && !e.key && t - a.since > 250) { a.sent = true; return Turn::Send; } // a short tap was over before the port looked: once more for it
        return !open && t - a.since > 1200 ? Turn::Back : Turn::Wait;                              // no menu came
    }
    if (open || !e.front) { a.gone = 0; return Turn::Wait; } if (a.gone == 0) a.gone = t; return t - a.gone > 120 ? Turn::Back : Turn::Wait; // another program in front says nothing about the menu
}
int vodka_key_in(const std::wstring& dir, int deep) // menu_key = f1 to f4, or f10. 0: no such file, or nothing in it
{
    std::string t; if (read_all(dir + L"\\settings.ini", t)) for (size_t p = 0; p < t.size();) {
        size_t e = t.find('\n', p); if (e == std::string::npos) e = t.size(); std::string l; for (size_t i = p; i < e; ++i) if (!std::isspace(static_cast<unsigned char>(t[i]))) l += static_cast<char>(std::tolower(static_cast<unsigned char>(t[i]))); p = e + 1;
        if (l.rfind("menu_key=", 0) == 0) { const std::string v = l.substr(9); if (v == "f10") return VK_F10; if (v.size() == 2 && v[0] == 'f' && v[1] >= '1' && v[1] <= '4') return VK_F1 + v[1] - '1'; } }
    if (deep <= 0) return 0; int o = 0; WIN32_FIND_DATAW f; const HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &f); if (h == INVALID_HANDLE_VALUE) return 0;
    do if ((f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && f.cFileName[0] != L'.') o = vodka_key_in(dir + L"\\" + f.cFileName, deep - 1); while (!o && FindNextFileW(h, &f)); FindClose(h); return o;
}
int vodka_key() { wchar_t b[600]{}; const DWORD n = GetEnvironmentVariableW(L"LARP_DATA_DIR", b, 600); const int k = n && n < 600 ? vodka_key_in(b, 3) : 0; return k ? k : VK_F10; }
bool aside_key(int vk) // this press is for the port's menu, not for the editor
{
    if (!g_open || g_over || g_aside || !(vk == VK_F10 || (vk >= VK_F1 && vk <= VK_F4)) || g_alt || g_ctrl || g_shift || bound_or_asked(vk)) return false; return vodka_key() == vk;
}
Aside g_aside_is; int g_aside_key = 0; double g_aside_up = 0;
void aside_begin(int vk)
{
    const HWND game = game_window(); if (!game) return; g_front_held = false; g_aside_key = vk; g_aside_is = {}; g_aside_is.is = 1; g_aside_is.since = static_cast<double>(GetTickCount64()); g_aside_up = 0; g_aside = 1; ReleaseCapture(); ShowWindow(g_window, SW_HIDE); SetForegroundWindow(game); log("[Sculptor] the port's own menu: the editor steps aside");
}
void aside_press(bool down) { INPUT i{}; i.type = INPUT_KEYBOARD; i.ki.wVk = static_cast<WORD>(g_aside_key); i.ki.wScan = static_cast<WORD>(MapVirtualKeyW(static_cast<UINT>(g_aside_key), MAPVK_VK_TO_VSC)); i.ki.dwFlags = down ? 0 : KEYEVENTF_KEYUP; SendInput(1, &i, sizeof i); }
bool aside_over(HWND game) // each 50 ms while aside: is it time to come back?
{
    const double t = static_cast<double>(GetTickCount64()); static bool was = true; CURSORINFO c{}; c.cbSize = sizeof c; Eyes e{}; e.child = game && FindWindowExW(game, nullptr, L"VodkaSettingsInput", nullptr); e.front = game && GetForegroundWindow() == game; e.arrow = GetCursorInfo(&c) && (c.flags & CURSOR_SHOWING) && c.hCursor; e.key = (GetAsyncKeyState(g_aside_key) & 0x8000) != 0;
    const bool open_ = e.front && (GetAsyncKeyState(g_close_key & 255) & 0x8000); e.leave = open_ && !was; was = open_; if (g_aside_up > 0 && t >= g_aside_up) { g_aside_up = 0; aside_press(false); }
    const Turn q = aside_step(g_aside_is, t, e); g_aside = std::max(1, g_aside_is.is); if (q == Turn::Send && e.front) { aside_press(true); g_aside_up = t + 80; } return q == Turn::Back && g_aside_up == 0;
}
