// remember.inl: every tool keeps what it was set to: its own size, strength, soft edge and so on, also until the next time
struct Feel { float size = 40, strength = 8, soft = .7f; int steep = 0; }; Feel g_feel[Tools + 1]; int g_feel_now = Raise; // the last one is the page Paint's
constexpr const char* kFeelKey[Tools + 1] = {"tool_raise", "tool_lower", "tool_smooth", "tool_flatten", "tool_slope", "tool_roughen", nullptr, "tool_paint"}; constexpr const char* kSeaKey[SeaKinds] = {"tool_calm_water", "tool_wave_colour", "tool_waves"}; constexpr const char* kRoadKey[Styles] = {"road_path", "road_street", "road_main", "road_highway", "road_one_way", "road_exit_ramp"};
void feel_keep() { g_feel[g_feel_now] = {g_set.size, g_set.strength, g_set.soft, g_set.steep}; }
void feel_take(int i) { g_feel_now = i; const Feel& f = g_feel[i]; g_set.size = f.size; g_set.strength = f.strength; g_set.soft = f.soft; g_set.steep = f.steep; }
void feel_follow() { const int i = Paint.on ? Tools : g_set.tool; if (i != g_feel_now) { feel_keep(); feel_take(i); } } // another tool is in the hand now
void tool_touched(int id) { if ((id >= IdSize && id <= IdRadius) || id == IdIsle || id == IdHigh || id == IdGap || id == IdGreen || (id >= IdSteep && id < IdSteep + 3) || (id >= IdFlat && id < IdFlat + 3)) settings_changed(); }
std::string tool_lines()
{
    feel_keep(); R.looks[R.style] = R.look; std::string o = "\r\n[Tools]\r\n"; char t[160]; const auto line = [&](const char* key_, const char* what) { o += "; Not a setting: how this tool was set when it was used last.\r\n"; o += key_; o += "="; o += what; o += "\r\n"; };
    for (int i = 0; i <= Tools; ++i) if (kFeelKey[i]) { const Feel& f = g_feel[i]; std::snprintf(t, sizeof t, "%.0f,%.2f,%.2f,%d", f.size, f.strength, f.soft, f.steep); line(kFeelKey[i], t); } std::snprintf(t, sizeof t, "%d", g_set.flat); line("tool_flatten_what", t);
    std::snprintf(t, sizeof t, "%.0f,%.0f,%d", g_isle_look.size, g_isle_look.high, g_isle_look.green); line("tool_new_island", t); for (int i = 0; i < SeaKinds; ++i) { std::snprintf(t, sizeof t, "%.0f,%.2f,%.2f", W.r[i], W.strength[i], W.soft[i]); line(kSeaKey[i], t); }
    for (int i = 0; i < Styles; ++i) { std::snprintf(t, sizeof t, "%d,%d,%.1f", R.looks[i].there, R.looks[i].back, R.looks[i].mid); line(kRoadKey[i], t); } std::snprintf(t, sizeof t, "%d,%d,%d,%.0f,%d,%d,%d,%.1f", R.style, R.look.surface, R.look.traffic, R.radius, R.old, R.look.round, R.look.walk, R.look.tall); line("roads", t); std::snprintf(t, sizeof t, "%.0f", L.gap); line("tool_along_road", t); return o;
}
void tools_read(const std::function<std::vector<float>(const char*)>& of) // what is missing or makes no sense stays as it is at the start
{
    const auto in = [](float v, float lo, float hi) { return std::clamp(v, lo, hi); };
    for (int i = 0; i <= Tools; ++i) { g_feel[i] = {}; if (!kFeelKey[i]) continue; if (const auto q = of(kFeelKey[i]); q.size() == 4) g_feel[i] = {in(q[0], 3, kBrushMost), in(q[1], .5f, 40), in(q[2], 0, 1), static_cast<int>(in(q[3], 0, 2))}; } feel_take(g_feel_now); if (const auto q = of("tool_flatten_what"); q.size() == 1) g_set.flat = static_cast<int>(in(q[0], 0, 2));
    if (const auto q = of("tool_new_island"); q.size() == 3) { g_isle_look.size = in(q[0], 40, 600); g_isle_look.high = in(q[1], 3, 150); g_isle_look.green = q[2] > .5f; } for (int i = 0; i < SeaKinds; ++i) if (const auto q = of(kSeaKey[i]); q.size() == 3) { W.r[i] = in(q[0], kSeaLeast[i], kSeaMost); W.strength[i] = in(q[1], i == Waves_ ? 0.f : .05f, 1); W.soft[i] = in(q[2], 0, 1); }
    for (int i = 0; i < Styles; ++i) { R.looks[i] = kStyle[i].look; if (const auto q = of(kRoadKey[i]); q.size() == 3) { R.looks[i].there = static_cast<int>(in(q[0], 1, 4)); R.looks[i].back = kStyle[i].look.back ? static_cast<int>(in(q[1], 1, 4)) : 0; R.looks[i].mid = in(q[2], 0, 20); } }
    if (const auto q = of("roads"); q.size() == 5 || q.size() == 7 || q.size() == 8) { R.style = static_cast<int>(in(q[0], 0, Styles - 1)); R.look = R.looks[R.style]; R.look.surface = static_cast<int>(in(q[1], 0, Surfaces - 1)); R.look.traffic = q[2] > .5f; R.radius = in(q[3], 10, 80); R.old = q[4] > .5f; if (q.size() == 8) R.look.tall = std::round(in(q[7], kTube, kTallest) * 2) / 2; if (q.size() >= 7) { R.look.round = q[5] > .5f; R.look.walk = q[6] > .5f; } } else R.look = R.looks[R.style]; if (const auto q = of("tool_along_road"); q.size() == 1) L.gap = in(q[0], 3, 100);
}
void road_style(int i) // each kind of road keeps its own lanes and middle strip; what it is made of and the traffic go along from one to the next
{
    R.looks[R.style] = R.look; const Look was = R.look; R.style = i; R.look = R.looks[i]; R.look.surface = was.surface; R.look.traffic = was.traffic; R.look.sits = was.sits; R.look.round = was.round; R.look.walk = was.walk; R.look.tall = was.tall; settings_changed();
}
