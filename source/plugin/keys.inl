// keys.inl: which key does what. Every one can be changed: on the settings' page "Keybinds", in the game's pause menu and in AtlasVI's launcher. Kept in the settings file
// A keybind is one, two or three buttons, kept as one number: the key, and with it Ctrl (256), Shift (512) or Alt (1024). 0 is no key.
enum Bind { BOpen, BNoclip, BFore, BBack, BLeft, BRight, BUp, BDown, BFast, BHigher, BLower, BPage, BPrev, BNext, BCars, BUnseen, BSafe, BTerrain, BPaint, BSea, BRoads, BLibrary, BTheme, BPlayer, BSettings, BStar, BRoadAsphalt, BRoadStone, BRoadNatural, BPaintSand, BPaintGrass, BGround, BPlants, BPaintRock, BTurnLeft, BTurnRight, Binds };
constexpr int kCtrl = 0x100, kShift = 0x200, kAlt = 0x400, kWith = 0x700, kKeyMost = 0x7FF;
constexpr struct { const char* name; const char* key; int is; } kBind[Binds] = {{"Open and close the editor", "key_open", 'B'}, {"Noclip on and off", "key_noclip", 'O'}, {"Fly forward", "key_forward", 'W'}, {"Fly back", "key_back", 'S'}, {"Fly left", "key_left", 'A'}, {"Fly right", "key_right", 'D'}, {"Fly up", "key_up", 'E'}, {"Fly down", "key_down", 'Q'}, {"Fly faster", "key_faster", VK_SHIFT},
    {"Road or thing higher", "key_higher", 'R'}, {"Road or thing lower", "key_lower", 'F'}, {"Next page", "key_page", VK_TAB}, {"Library: one back", "key_previous", VK_LEFT}, {"Library: next one", "key_next", VK_RIGHT}, {"Hide or show called cars", "key_cars", 'H'}, {"Invisible on and off", "key_invisible", 0}, {"Invincible on and off", "key_invincible", 0},
    {"Go to Terrain", "key_terrain", 0}, {"Go to Paint", "key_paint", 0}, {"Go to Water", "key_sea", 0}, {"Go to Roads", "key_roads", 0}, {"Go to Library", "key_library", 0}, {"Go to Theme", "key_theme", 0}, {"Go to Player", "key_player", 0}, {"Go to Settings", "key_settings", 0}, {"Favorite under the mouse", "key_favorite", 0}, {"Roads: Asphalt", "key_folder_road_asphalt", 0}, {"Roads: Stone", "key_folder_road_stone", 0}, {"Roads: Natural", "key_folder_road_natural", 0}, {"Paint: Sand", "key_folder_paint_sand", 0}, {"Paint: Grass", "key_folder_paint_grass", 0}, {"Put on the ground", "key_ground", 'F' | kCtrl}, {"Go to Plants", "key_plants", 0}, {"Paint: Rock", "key_folder_paint_rock", 0},
    {"Turn a thing left", "key_turn_left", 'Q'}, {"Turn a thing right", "key_turn_right", 'E'}}; // the same keys as flying down and up: with something in the hand they turn it
struct BindPart { const char* name; int n, l[10]; }; constexpr BindPart kBindPart[] = {{"AtlasVI", 3, {BOpen, BCars, BStar}}, {"Character", 3, {BNoclip, BUnseen, BSafe}}, {"Flying", 7, {BFore, BBack, BLeft, BRight, BUp, BDown, BFast}}, {"Pages", 10, {BPage, BTerrain, BPaint, BPlants, BSea, BRoads, BLibrary, BTheme, BPlayer, BSettings}}, {"Roads and things", 7, {BHigher, BLower, BGround, BTurnLeft, BTurnRight, BPrev, BNext}}, {"Material folders", 6, {BRoadAsphalt, BRoadStone, BRoadNatural, BPaintSand, BPaintGrass, BPaintRock}}}; // how they stand on the page
struct Keys { int k[Binds]; Keys() { for (int i = 0; i < Binds; ++i) k[i] = kBind[i].is; } } K; std::atomic<int> g_open_key{'B'}, g_noclip_key{'O'}, g_unseen_key{0}, g_safe_key{0}; std::atomic<uint32_t> g_opt_pressed{0}; // these four work while the editor is closed too
int g_catch = -1, g_catch_with = 0, g_catch_alone = 0; // the line that waits for its new key; what is held already; Shift or Ctrl went down and nothing after it
std::string key_word(int k) // one button
{
    switch (k) { case VK_SHIFT: return "Shift"; case VK_CONTROL: return "Ctrl"; case VK_MENU: return "Alt"; case VK_TAB: return "Tab"; case VK_SPACE: return "Space"; case VK_LEFT: return "Left"; case VK_RIGHT: return "Right"; case VK_UP: return "Up"; case VK_DOWN: return "Down"; case VK_INSERT: return "Insert"; case VK_DELETE: return "Delete"; case VK_HOME: return "Home"; case VK_END: return "End"; case VK_PRIOR: return "Page Up"; case VK_NEXT: return "Page Down"; case VK_PAUSE: return "Pause"; case VK_SCROLL: return "Scroll Lock"; case VK_CAPITAL: return "Caps Lock"; case VK_NUMLOCK: return "Num Lock"; case VK_SNAPSHOT: return "Print Screen"; case VK_ESCAPE: return "Esc"; case VK_RETURN: return "Enter"; case VK_BACK: return "Backspace"; case VK_LWIN: case VK_RWIN: return "The Windows key"; case VK_MULTIPLY: return "Num *"; case VK_ADD: return "Num +"; case VK_SUBTRACT: return "Num -"; case VK_DECIMAL: return "Num ."; case VK_DIVIDE: return "Num /"; default: break; }
    if ((k >= 'A' && k <= 'Z') || (k >= '0' && k <= '9')) return std::string(1, static_cast<char>(k)); if (k >= VK_F1 && k <= VK_F24) return "F" + std::to_string(k - VK_F1 + 1); if (k >= VK_NUMPAD0 && k <= VK_NUMPAD9) return "Num " + std::to_string(k - VK_NUMPAD0);
    const UINT c = MapVirtualKeyW(static_cast<UINT>(k), MAPVK_VK_TO_CHAR) & 0x7FFF; if (c > 32 && c < 127) return std::string(1, static_cast<char>(c)); return "Key " + std::to_string(k);
}
std::string key_with(int k) { return std::string(k & kCtrl ? "Ctrl + " : "") + (k & kAlt ? "Alt + " : "") + (k & kShift ? "Shift + " : ""); }
std::string key_name(int k) { return k & 255 ? key_with(k) + key_word(k & 255) : "No key"; }
bool key_may(int k) // the others have a fixed use, here or in Windows
{
    const int v = k & 255, m = k & kWith; if (k < 0 || k > kKeyMost || m == kWith || v <= VK_BACK || v == 255 || v == VK_ESCAPE || v == VK_RETURN || v == VK_MENU || v == VK_LWIN || v == VK_RWIN || v == VK_APPS || (v >= VK_LSHIFT && v <= VK_RMENU)) return false; if (v == VK_SHIFT || v == VK_CONTROL) return !m;
    if (v >= '1' && v <= '9') return m != 0 && m != kCtrl && m != kShift; if (m == kCtrl && (v == 'Z' || v == 'Y' || v == 'S')) return false; if (m == (kCtrl | kShift) && v == 'Z') return false;
    if ((m & kAlt) && (v == VK_TAB || v == VK_F4 || v == VK_SPACE || v == VK_DELETE)) return false; return m || v != VK_DELETE;
}
bool bound_or_asked(int vk) { return g_catch >= 0 || std::any_of(std::begin(K.k), std::end(K.k), [vk](int k) { return k == vk; }); }
void keys_ready() { g_close_key = g_open_key = K.k[BOpen]; g_noclip_key = K.k[BNoclip]; g_unseen_key = K.k[BUnseen]; g_safe_key = K.k[BSafe]; }
int bind_key(int i, int k) // one key may do several things. -2: the editor would have no key that opens it, so nothing changes
{
    if (!k && i == BOpen) return -2; K.k[i] = k; keys_ready(); return -1;
}
struct { int to = -1, key = 0; } AskKey; // a key that already does something was pressed for another line: nothing changes until somebody says yes
std::vector<int> users_of(int k, int but) { std::vector<int> o; for (int j = 0; j < Binds && k; ++j) if (j != but && K.k[j] == k) o.push_back(j); return o; }
int held_with(const Event& e) { return (e.ctrl ? kCtrl : 0) | (e.shift ? kShift : 0) | (e.alt ? kAlt : 0); }
bool ctrl_flies() { for (const int i : {BFore, BBack, BLeft, BRight, BUp, BDown, BFast}) if (K.k[i] == VK_CONTROL) return true; return false; }
std::vector<int> bounds(int v, int m) // the lines this press belongs to: exactly these buttons, else the key alone while Shift or Alt is held for something else, such as flying faster. {-1}: none
{
    std::vector<int> o; if (v == VK_CONTROL) m &= ~kCtrl; const auto all_ = [&](int k) { for (int i = 0; i < Binds && v; ++i) if (K.k[i] == k) o.push_back(i); return !o.empty(); }; if (all_(v | m)) return o; if (!(m & kCtrl) && all_(v)) return o;
    if ((m & kCtrl) && ctrl_flies()) for (const int i : {BFore, BBack, BLeft, BRight, BUp, BDown, BFast}) if (v && K.k[i] == v) o.push_back(i); /* flying down and back at once is not "save" */ if (o.empty()) o.push_back(-1); return o;
}
bool held_down(int b) { const int k = K.k[b], v = k & 255; return v && E.held[v] && (!(k & kCtrl) || E.held[VK_CONTROL]) && (!(k & kShift) || E.held[VK_SHIFT]) && (!(k & kAlt) || E.held[VK_MENU]); } // held: flying
int higher(int v, int b) { return b == BHigher || (b < 0 && v == VK_PRIOR) ? 1 : b == BLower || (b < 0 && v == VK_NEXT) ? -1 : 0; } // Page Up and Page Down always do it too, unless they were given another use
std::string keys_of(std::initializer_list<int> l, const char* between = ", ") { std::string a; for (const int i : l) if (K.k[i]) a += (a.empty() ? "" : between) + key_name(K.k[i]); return a; }
std::string into_key() { const int k = K.k[BLower], v = k & 255; return k && k == v && std::none_of(std::begin(K.k), std::end(K.k), [&](int q) { return q == (v | kAlt); }) ? "Alt + " + key_name(k) : "Alt + Page Down"; } // a thing goes into the ground
std::string keys_fly() { const std::string a = keys_of({BFore, BLeft, BBack, BRight}, " "), b = keys_of({BDown, BUp}); return a.empty() && b.empty() ? "No key" : a + (a.empty() || b.empty() ? "" : ", ") + b; }
// ---- a line of the page Keybinds waits for its new key ----
void settings_changed();
std::string catch_word() { return g_catch_with ? key_with(g_catch_with) + "..." : "Press..."; }
void catch_line(int i) { g_catch = g_catch == i ? -1 : i; g_catch_with = 0; g_catch_alone = 0; }
void keys_back() { K = {}; keys_ready(); g_catch = -1; settings_changed(); say("All keys as they were", kAccent); }
void catch_take(int k)
{
    const int i = g_catch; if (k && (k & kWith) == kWith) { say("Three buttons at most", kRed, 4); return; } if (k && !key_may(k)) { say(key_name(k) + " has a fixed use, take another one", kRed, 4); return; }
    if (k && K.k[i] != k && !users_of(k, i).empty()) { AskKey.to = i; AskKey.key = k; g_catch = -1; E.held[k & 255] = false; return; } if (bind_key(i, k) == -2) { say("The editor needs a key, or you can't get back in", kRed, 5); return; } g_catch = -1; settings_changed(); E.held[k & 255] = false;
    const bool flies_ = k == VK_CONTROL && ctrl_flies() && K.k[BBack] == 'S'; say(!k ? std::string(kBind[i].name) + " has no key now" : flies_ ? "Ctrl it is. Ctrl + S flies now, so save with the button" : key_name(k) + " it is", kAccent, 5);
}
void ask_done(bool yes) { const int i = AskKey.to, k = AskKey.key; AskKey.to = -1; if (i < 0) return; if (!yes) { say("Everything stays as it was", kDim, 3); return; } const std::vector<int> u = users_of(k, i); bind_key(i, k); settings_changed(); say(key_name(k) + " does " + std::to_string(u.size() + 1) + " things now", kAccent, 5); }
void catch_down(int v, int m) // Ctrl, Alt and Shift may be held with another key; Shift or Ctrl alone counts when it is let go
{
    g_catch_alone = (v == VK_SHIFT && !(m & ~kShift)) || (v == VK_CONTROL && !(m & ~kCtrl)) ? v : 0; g_catch_with = m; if (v == VK_ESCAPE) { g_catch = -1; return; } if (v == VK_CONTROL || v == VK_MENU || v == VK_SHIFT) return; catch_take(v == VK_BACK && !m ? 0 : v | m);
}
void catch_up(int v, int m) { g_catch_with = m; if (v == g_catch_alone && v) { g_catch_alone = 0; catch_take(v); } }
