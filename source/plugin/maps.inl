// maps.inl: the button with the map's name: the maps this PC has, and the way from one to the other. The start script writes the list and starts the game again with the map that was chosen
std::wstring g_next_file;
void read_maps()
{
    wchar_t w[600]{}; std::string t; g_maps.clear(); g_map_now = -1; g_next_file.clear(); if (GetEnvironmentVariableW(L"ATLASVI_NEXT", w, 600)) g_next_file = w; char p[60]{}; if (GetEnvironmentVariableA("ATLASVI_PORT", p, sizeof p) && *p) g_port = p; *w = 0; if (g_next_file.empty() || !GetEnvironmentVariableW(L"ATLASVI_MAPS", w, 600) || !read_all(w, t)) return;
    size_t a = 0; while (a < t.size() && g_maps.size() < 60) { size_t e = t.find('\n', a); if (e == std::string::npos) e = t.size(); std::string l = t.substr(a, e - a); a = e + 1; if (!l.empty() && l.back() == '\r') l.pop_back(); const size_t b = l.find('\t'); if (b == std::string::npos || !b) continue; const std::string f = l.substr(b + 1); const bool here = b && f.size() > 1 && f[0] == '*'; if (here) g_map_now = static_cast<int>(g_maps.size()); g_maps.push_back({l.substr(0, b), std::wstring()}); std::wstring& o = g_maps.back().folder; const std::string q = here ? f.substr(1) : f; o.resize(q.size()); o.resize(static_cast<size_t>(MultiByteToWideChar(CP_UTF8, 0, q.data(), static_cast<int>(q.size()), o.data(), static_cast<int>(o.size())))); }
    log("[Sculptor] maps: %zu, this is number %d, port %s", g_maps.size(), g_map_now + 1, g_port.c_str());
}
bool can_switch(int i);
void map_take(int i) { if (i >= 0 && i < static_cast<int>(g_maps.size()) && i != g_map_now) { done_moving(); drop_road(); U.map_to = i; U.map_here = can_switch(i); } }
