// pause.inl: AtlasVI's own rows in the game's pause menu: "AtlasVI Keybinds" and "Quit"
// The game stands still while its pause menu is open and no tick comes, so these two pages live in the overlay's pictures. Mouse and keys come through the editor's own window; the game gets none of them until the page is closed (front.inl).
constexpr uint64_t kFrameCount = 0x030EFF3E882056A7;
struct { vise_handle_t row[2]{}, from{}; bool asked = false, leaving = false, closing = false; uint32_t frame = 0; std::atomic<double> ran{-1e12}; std::atomic<int> moved{0}; double since = 0, up = 0; float tall = 600; } M;
void pause_end(bool back) // the pause menu has its keys and buttons again; back: the row stays picked, else the menu is gone already
{
    if (g_settings_new) write_settings(); g_catch = -1; front_hold(); g_over = 0; { std::lock_guard g(g_shown_lock); g_shown.clear(); }
    if (const auto how = back ? g_host->return_to_pause_entry(g_host->ctx, M.from) : g_host->set_pause_page_active(g_host->ctx, M.from, 0); how != VISE_OK) log("[Sculptor] the pause menu did not take its buttons back (%d)", static_cast<int>(how));
}
void pause_act(int id)
{
    if (id == IdOverBack) M.leaving = true; else if (id >= IdBind && id < IdBind + static_cast<int>(Binds)) catch_line(id - IdBind); else if (id == IdKeysBack) keys_back(); else if (id == IdKeyYes || id == IdKeyNo) ask_done(id == IdKeyYes);
    else if (id == IdQuitSave && !M.closing) { if (g_unsaved && !g_dropped && !save()) { say("Could not save, so the game stays open", kRed, 6); return; } if (g_settings_new) write_settings(); M.closing = true; M.since = now(); if (const HWND w = game_window()) PostMessageW(w, WM_CLOSE, 0, 0); log("[Sculptor] Quit in the pause menu: the game is asked to close"); }
}
void pause_said(Page& p) { if (now() < E.say_until) words(p.x + p.in, p.y, cut(E.say, 15 * p.s, p.full), 15 * p.s, E.say_colour, VISE_TEXT_WEIGHT_SEMIBOLD); p.y += 25 * p.s; }
void pause_keys(float s)
{
    Page p(s, g_view_w / 2 - 390 * s, std::max(16 * s, (g_view_h - M.tall) / 2), 780); p.title("AtlasVI Keybinds"); icon(kIconClose, p.x + p.w - 38 * s, p.top + 13 * s, 22 * s, mix(kDim, kText, warm(IdOverBack)), 2 * s); hit(p.x + p.w - 44 * s, p.top + 8 * s, 34 * s, 32 * s, IdOverBack); p.note(kBindHint);
    const float y = p.y, w = (p.full - 32 * s) / 2; for (const int q : {0, 1, 2, 4}) bind_lines(p, q, p.x + p.in, w); const float low = p.y; p.y = y; for (const int q : {3, 5}) bind_lines(p, q, p.x + p.in + w + 32 * s, w); p.y = std::max(low, p.y);
    p.note("A key can do several things: AtlasVI asks first. F2 to F11 and Insert are often used by other mods."); pause_said(p); p.pair("Put all keys back", IdKeysBack, false, "Back to the pause menu", IdOverBack, false); p.end(); M.tall = p.y - p.top + 8 * s; key_box(s);
}
void pause_quit(float s)
{
    Page p(s, g_view_w / 2 - 190 * s, g_view_h / 2 - 120 * s, 380); words(p.x + p.w / 2, p.y, M.closing ? "Closing the game" : "Close the game?", 20 * s, kText, VISE_TEXT_WEIGHT_BOLD, VISE_TEXT_ALIGN_CENTER); p.y += 40 * s; if (M.closing) { p.note("One moment..."); p.end(); return; }
    p.note(playing() ? "Your real save stays as it was." : building() ? "Your work is saved. What is still being built gets finished by itself." : "Everything is saved."); p.y += 4 * s; if (now() < E.say_until) pause_said(p); p.button("Quit", IdQuitSave, true); p.button("Cancel", IdOverBack); p.end();
}
void pause_picture()
{
    std::vector<Event> ev; { std::lock_guard g(g_events_lock); ev.swap(g_events); } if (M.moved > 8) { log("[Sculptor] the pause menu closed behind our page"); pause_end(false); return; }
    const float sx = g_client_w > 0 ? g_view_w / static_cast<float>(g_client_w) : 1, sy = g_client_h > 0 ? g_view_h / static_cast<float>(g_client_h) : 1; const auto under = [&] { int id = 0; for (const Hit& h : g_hits) if (E.mx >= h.x && E.mx < h.x + h.w && E.my >= h.y && E.my < h.y + h.h) id = h.id; return id; };
    for (const Event& e : ev) {
        if (M.leaving || M.closing) break; if (e.what == Did::Move && !e.v) { E.mx = static_cast<float>(e.x) * sx; E.my = static_cast<float>(e.y) * sy; } else if (e.what == Did::LeftDown) { E.mx = static_cast<float>(e.x) * sx; E.my = static_cast<float>(e.y) * sy; const int id = under(); if (g_catch >= 0 && (id < IdBind || id >= IdBind + static_cast<int>(Binds))) g_catch = -1; pause_act(id); }
        else if (e.what == Did::KeyDown && e.v > 0 && e.v < 256) { if (AskKey.to >= 0) { if (e.v == VK_ESCAPE || e.v == VK_RETURN) ask_done(e.v == VK_RETURN); } else if (g_catch >= 0) catch_down(e.v, held_with(e)); else if (e.v == VK_ESCAPE || e.v == VK_BACK) M.leaving = true; else if (e.v == VK_RETURN && g_over == 2) pause_act(IdQuitSave); } else if (e.what == Did::KeyUp && g_catch >= 0) catch_up(e.v, held_with(e));
    }
    if (g_settings_new && g_catch < 0) write_settings(); // no tick comes that would do it
    if (M.closing && now() - M.since > 15000) { M.closing = false; say("The game did not close. Alt + F4 does it too", kRed, 10); }
    g_make.clear();
    if (M.leaving) { bool any = false; for (const int k : {VK_LBUTTON, VK_ESCAPE, VK_BACK, VK_RETURN}) any = any || (GetAsyncKeyState(k) & 0x8000); if (any) M.up = 0; else if (M.up == 0) M.up = now(); else if (now() - M.up > 120) { pause_end(true); return; } } // the same press must not work in the pause menu too
    else if (g_view_w > 100 && g_view_h > 100) { E.over_ = under(); g_hits.clear(); warm_tick(); const float s = std::min(ui_size(), g_view_h / 740); box(0, 0, g_view_w, g_view_h, {0, 0, 0, .55f}, 0); if (g_over == 1) pause_keys(s); else pause_quit(s); }
    std::lock_guard g(g_shown_lock); g_shown = g_make;
}
int32_t VISE_CALL pause_picked(void* which, vise_handle_t entry)
{
    if (g_open || g_over) return 1; if (now() - M.ran < 300) return 0; // the game runs: a press for the phone or another screen, which VISE still gives to the row that was picked last
    { std::lock_guard g(g_events_lock); g_events.clear(); } M.from = entry; M.moved = 0; M.leaving = M.closing = false; M.up = 0; M.since = now(); g_catch = AskKey.to = -1; E.mx = E.my = -1; E.say_until = 0; g_hits.clear(); const int page = static_cast<int>(reinterpret_cast<intptr_t>(which));
    if (const auto how = g_host->set_pause_page_active(g_host->ctx, entry, 1); how != VISE_OK) { log("[Sculptor] our page in the pause menu got no buttons (%d), it stays closed", static_cast<int>(how)); return 1; } g_over = page; log("[Sculptor] pause menu: %s", page == 1 ? "Keybinds" : "Quit"); return 1;
}
int32_t VISE_CALL pause_command(void*, vise_handle_t, const vise_pause_command_v1*) { return g_over ? 1 : 0; } // the menu behind our page does nothing meanwhile
void pause_tick() // the game runs
{
    { Call c; if (c.go(kFrameCount)) { const uint32_t f = static_cast<uint32_t>(c.c.returns[0]); if (f != M.frame) { M.frame = f; M.ran = now(); if (g_over) ++M.moved; } } }
    if (M.asked || !g_arrived) return; M.asked = true; // once the map is there
    if (g_host->size < offsetof(vise_host_api_v1, return_to_pause_entry) + sizeof(g_host->return_to_pause_entry) || !g_host->register_pause_entry || !g_host->set_pause_page_active || !g_host->return_to_pause_entry) { log("[Sculptor] this VISE has no rows for the pause menu"); return; }
    constexpr const char* name[2] = {"AtlasVI Keybinds", "Quit"};
    for (int i = playing() ? 1 : 0; i < 2; ++i) { // who only plays on the map has no use for the editor's keys
        vise_pause_entry_desc_v1 d{}; d.size = sizeof d; d.flags = 1; /* in the menu itself; VISE before 0.9.8 has only that and refuses the flag */ d.label = {name[i], std::strlen(name[i])}; d.on_select = &pause_picked; d.on_command = &pause_command; d.user = reinterpret_cast<void*>(static_cast<intptr_t>(i + 1));
        auto how = g_host->register_pause_entry(g_host->ctx, &d, &M.row[i]); if (how == VISE_ERR_INVALID_ARG) { d.flags = 0; how = g_host->register_pause_entry(g_host->ctx, &d, &M.row[i]); } if (how == VISE_OK) log("[Sculptor] \"%s\" is in the pause menu", name[i]); else log("[Sculptor] VISE REFUSED the pause menu's row \"%s\" (%d)", name[i], static_cast<int>(how));
    }
}
