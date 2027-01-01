// quit.inl: Close the game asks first: changes since the last Save? "Save and quit", "Quit without saving", "Cancel"; none? "Quit", "Cancel".
// The editor also saves by itself every minute, so that a crash takes little. That is no Save of the user's: the plan as they saved it last is kept in <edits>\kept and comes back with "Quit without saving"; what is left out then lies in <edits>\left out until the next time.
constexpr const wchar_t* kPlanFiles[] = {L"plan.json", L"terrain.bin", L"paint.bin", L"plants.bin", L"rock.bin", L"steps.bin", L"own.bin", L"dug.bin", L"skins.bin"};
uint32_t g_touched_kept = 0;
bool loose() { return g_touched != g_touched_kept; }
bool copy_plan(const std::wstring& from, const std::wstring& to) // a file that is not there is not there afterwards either
{
    CreateDirectoryW(to.c_str(), nullptr); bool ok = true; for (const wchar_t* n : kPlanFiles) { const std::wstring a = from + L"\\" + n, b = to + L"\\" + n; if (GetFileAttributesW(a.c_str()) == INVALID_FILE_ATTRIBUTES) { DeleteFileW(b.c_str()); continue; } const std::wstring half = b + L".new"; ok = CopyFileW(a.c_str(), half.c_str(), FALSE) && MoveFileExW(half.c_str(), b.c_str(), MOVEFILE_REPLACE_EXISTING) && ok; } return ok;
}
void keep_here() // the plan stands as the user wants it: after Save, Build, leaving the editor, and when a map comes. Copied behind the picture, after what is still being written
{
    g_touched_kept = g_touched; behind([dir = g_isle.edits] { if (GetFileAttributesW(dir.c_str()) != INVALID_FILE_ATTRIBUTES && !copy_plan(dir, dir + L"\\kept")) log("[Sculptor] the plan of the last Save could not be kept"); return true; });
}
bool put_back() // everything since the last Save goes
{
    save_wait(); if (!loose()) { g_unsaved = false; return true; } if (GetFileAttributesW(g_isle.edits.c_str()) == INVALID_FILE_ATTRIBUTES) { g_unsaved = false; g_touched_kept = g_touched; return true; } // never saved, not even by itself
    if (GetFileAttributesW((g_isle.edits + L"\\kept").c_str()) == INVALID_FILE_ATTRIBUTES) CreateDirectoryW((g_isle.edits + L"\\kept").c_str(), nullptr); if (g_unsaved) save(); /* so that the newest is in "left out" */ if (!copy_plan(g_isle.edits, g_isle.edits + L"\\left out") || !copy_plan(g_isle.edits + L"\\kept", g_isle.edits)) return false;
    g_unsaved = false; g_disk.any = false; /* older work lies there now */ g_touched_kept = g_touched; log("[Sculptor] back to the plan of the last Save; what was left out lies in the folder \"left out\""); return true;
}
void quit_ask() { U.esc = false; drop_road(); done_moving(); end_stroke(); U.quit = 1; }
void quit_now() { if (close_game()) U.quit = 3; else { U.quit = 0; say("Could not save, so the game stays open", kRed, 6); } }
void quit_save()
{
    if (U.quit != 1) return; B.failed = false; if (g_edits != g_edits_built && can_build()) { if (B.step) g_build_after = true; else build_now(); if (B.step || g_build_after) { U.quit = 2; return; } if (g_unsaved) { U.quit = 0; return; } } quit_now(); // build_now has said why nothing was built
}
void quit_drop() { if (U.quit != 1) return; if (!put_back()) { U.quit = 0; say("The last Save could not be brought back, so the game stays open", kRed, 8); return; } g_dropped = true; quit_now(); }
void quit_tick() { if (U.quit != 2 || B.step || g_build_after) return; if (B.failed) { U.quit = 0; return; } quit_now(); } // the builder is done; when it failed, its words stay on the screen
void quit_box(float s)
{
    box(0, 0, g_view_w, g_view_h, {0, 0, 0, .45f}, 0); hit(0, 0, g_view_w, g_view_h, IdPanel); Page p(s, g_view_w / 2 - 190 * s, g_view_h / 2 - 130 * s, 380); const bool ask = U.quit == 1, new_ = loose();
    words(p.x + p.w / 2, p.y, !ask ? "Closing the game" : new_ ? "Save before you quit?" : "Close the game?", 20 * s, kText, VISE_TEXT_WEIGHT_BOLD, VISE_TEXT_ALIGN_CENTER); p.y += 40 * s;
    if (!ask) { p.note(U.quit == 2 ? "Your work is saved. Your changes are being built, then the game closes." : "One moment..."); p.end(); return; }
    p.note(new_ ? "You have changed " + g_isle.name + " since your last Save." : "Everything is saved."); p.y += 4 * s; if (new_) { p.button("Save and quit", IdQuitSave, true); p.button("Quit without saving", IdQuitDrop); } else p.button("Quit", IdQuitSave, true); p.button("Cancel", IdQuitStay); p.end();
}
