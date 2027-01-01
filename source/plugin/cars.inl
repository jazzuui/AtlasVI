// cars.inl: the cars called with the phone, hidden one by one or all at once while the map is worked on. The plugin ClearAir knows them and does the hiding: it tells of them with the event "clearair:cars", hears "clearair:list" and "clearair:hide" {"id", "hidden"}, id 0 = all. They are never moved from here
struct Called { int id = 0; std::string name; bool hidden = false; float at[3]{}; }; struct { std::vector<Called> l; bool known = false; double asked = -1e12; std::mutex lock; std::string text; vise_handle_t event{}; } Park;
constexpr size_t kCarsMost = 12; std::atomic<bool> g_scooter_asked{true}; // g_scooter: does somebody bring a called car on a scooter? 1 yes, 0 no: it just stands there, -1 nobody has chosen yet (then not while building, but when the finished map is played). Kept with the map, told to ClearAir
void VISE_CALL cars_came(void*, vise_str_view_t, vise_str_view_t t) { if (!t.data || t.len > 20000) return; std::lock_guard g(Park.lock); Park.text.assign(t.data, t.len); }
void cars_send(const char* name, const std::string& t) { if (g_host->size < offsetof(vise_host_api_v1, emit_event) + sizeof(g_host->emit_event) || !g_host->emit_event) return; g_host->emit_event(g_host->ctx, {name, std::strlen(name)}, {t.data(), t.size()}, 0); }
void cars_ask() { Park.asked = now(); cars_send("clearair:list", "{}"); }
bool read_cars(const std::string& t)
{
    Reader r{t}; const J v = r.read(); if (r.bad || v["cars"].k != '[') return false; std::vector<Called> l;
    for (const J& j : v["cars"].a) { Called c; c.id = j["id"].i(); if (c.id <= 0) continue; c.name = j["name"].s; for (char& q : c.name) if (static_cast<unsigned char>(q) < 32) q = ' '; if (c.name.empty()) c.name = "Car " + std::to_string(c.id); c.hidden = j["hidden"].k == 't'; c.at[0] = j["x"].f(); c.at[1] = j["y"].f(); c.at[2] = j["z"].f(); l.push_back(std::move(c)); if (l.size() >= kCarsMost) break; } Park.l = std::move(l); Park.known = true; return true;
}
void scooter_tick() { static int told = -2; if (!g_scooter_asked.exchange(false) && told == g_scooter) return; told = g_scooter; cars_send("clearair:scooter", g_scooter == 1 ? "{\"on\":true}" : "{\"on\":false}"); }
void VISE_CALL scooter_asked(void*, vise_str_view_t, vise_str_view_t) { g_scooter_asked = true; }
void cars_tick() { scooter_tick(); std::string t; { std::lock_guard g(Park.lock); t.swap(Park.text); } if (!t.empty() && !read_cars(t)) log("[Sculptor] the list of called cars cannot be read"); if (g_open && now() - Park.asked > (E.settings && !E.player && E.tab.has(7) ? 2000 : 20000)) cars_ask(); }
bool cars_shown() { return std::any_of(Park.l.begin(), Park.l.end(), [](const Called& c) { return !c.hidden; }); }
void cars_hide(int id, bool on) // 0 = all. The switch moves at once; what ClearAir answers counts
{
    char t[60]; std::snprintf(t, sizeof t, "{\"id\":%d,\"hidden\":%s}", id, on ? "true" : "false"); cars_send("clearair:hide", t); for (Called& c : Park.l) if (!id || c.id == id) c.hidden = on; Park.asked = now() - 1200;
}
void cars_key() { if (Park.l.empty()) { say("No car has been called"); return; } const bool on = cars_shown(); cars_hide(0, on); say(on ? "The called cars are hidden" : "The called cars are back", kAccent); }
void cars_listen(const vise_host_api_v1* host) { static constexpr char name[] = "clearair:cars"; if (host->subscribe_event(host->ctx, {name, sizeof name - 1}, &cars_came, nullptr, &Park.event) != VISE_OK) log("[Sculptor] no list of the called cars possible"); static vise_handle_t asked{}; static constexpr char q[] = "clearair:scooter?"; host->subscribe_event(host->ctx, {q, sizeof q - 1}, &scooter_asked, nullptr, &asked); }
