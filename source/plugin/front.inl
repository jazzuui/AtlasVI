// front.inl: while the editor is open, or a page of ours lies over the game's pause menu, the game hears no key and no mouse button: no pause menu by Esc, no gun by a number or the wheel
// The port hands every key to the game as long as the window in front belongs to the game's own program, and the window that takes our keys does. So its question "which window is in front?"
// is answered with "none" meanwhile. Only the port's own table of borrowed Windows functions is changed, in memory, and only for this one question.
using FrontWindow = HWND(WINAPI*)(); FrontWindow g_front = nullptr; std::atomic<bool> g_front_held{false}; std::atomic<ULONGLONG> g_front_since{0}; std::atomic<int> g_aside{0}; // the port's own menu has the word (aside.inl): 1 it is on its way, 2 it is open
HWND WINAPI front_window() { return (g_open && !g_aside) || g_over || g_front_held ? nullptr : g_front(); }
int swap_borrowed(const char* name, void* now_, void** was) // every place where the program that runs us borrows this function. Says how many there were
{
    int n = 0;
    __try {
        uint8_t* const b = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr)); const auto* const nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(b + reinterpret_cast<const IMAGE_DOS_HEADER*>(b)->e_lfanew); const IMAGE_DATA_DIRECTORY& at = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT]; if (!at.VirtualAddress) return 0;
        for (const auto* d = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(b + at.VirtualAddress); d->Name; ++d) {
            if (!d->OriginalFirstThunk || !d->FirstThunk) continue; const auto* names = reinterpret_cast<const IMAGE_THUNK_DATA64*>(b + d->OriginalFirstThunk); void** to = reinterpret_cast<void**>(b + d->FirstThunk);
            for (; names->u1.AddressOfData; ++names, ++to) { if (IMAGE_SNAP_BY_ORDINAL64(names->u1.Ordinal) || std::strcmp(reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(b + names->u1.AddressOfData)->Name, name)) continue; DWORD old = 0; if (*to == now_ || !VirtualProtect(to, sizeof *to, PAGE_READWRITE, &old)) continue; if (!*was) *was = *to; *to = now_; VirtualProtect(to, sizeof *to, old, &old); ++n; }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { return n; }
    return n;
}
void front_take() { g_front = &GetForegroundWindow; void* was = nullptr; const int n = swap_borrowed("GetForegroundWindow", reinterpret_cast<void*>(&front_window), &was); if (was) g_front = reinterpret_cast<FrontWindow>(was); if (n) log("[Sculptor] the game hears no keys while the editor is open (%d place%s)", n, n == 1 ? "" : "s"); else log("[Sculptor] NO PLACE for keeping keys from the game: Esc and the numbers reach it while the editor is open"); }
void front_give() { void* was = nullptr; if (g_front) swap_borrowed("GetForegroundWindow", reinterpret_cast<void*>(g_front), &was); } // before this plugin goes
void front_hold() { g_front_since = GetTickCount64(); g_front_held = true; } // what closed the editor is still pressed: the game gets its keys back when that is let go
void front_free()
{
    if (!g_front_held || g_open || g_over) return; const ULONGLONG t = GetTickCount64() - g_front_since; if (t < 60) return; bool any = false; for (const int k : {VK_LBUTTON, VK_RBUTTON, VK_MBUTTON, VK_ESCAPE, VK_RETURN, VK_BACK, g_close_key & 255}) any = any || (k && (GetAsyncKeyState(k) & 0x8000)); if (!any || t > 2500) g_front_held = false;
}
