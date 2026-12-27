// places.inl: the settings of AtlasVI Travel and the maps it knows. Nothing of the game in here, so it can be tested without it.
struct Place { std::wstring name, folder; bool on = true; };
struct Travel { std::wstring home; std::vector<Place> places; std::wstring start_in = L"Ask"; int start = -1; }; // start: -1 ask, 0 Leonida, else the number of a place
std::wstring wide(const std::string& s) { const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0); std::wstring o(static_cast<size_t>(n), 0); MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), o.data(), n); return o; }
std::string narrow(const std::wstring& s) { const int n = WideCharToMultiByte(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0, nullptr, nullptr); std::string o(static_cast<size_t>(n), 0); WideCharToMultiByte(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), o.data(), n, nullptr, nullptr); return o; }
std::wstring trim(std::wstring s) { const wchar_t* k = L" \t\r\n"; const size_t a = s.find_first_not_of(k); return a == std::wstring::npos ? L"" : s.substr(a, s.find_last_not_of(k) - a + 1); }
std::wstring low(std::wstring s) { if (!s.empty()) CharLowerBuffW(s.data(), static_cast<DWORD>(s.size())); return s; }
struct Line { std::wstring part, key, value; };
std::vector<Line> ini(const std::wstring& file) // [part], key=value; lines that begin with ; are words
{
    std::ifstream f(std::filesystem::path(file), std::ios::binary); std::string t{std::istreambuf_iterator<char>(f), {}}; if (t.rfind("\xEF\xBB\xBF", 0) == 0) t.erase(0, 3); std::vector<Line> o; std::wstring part; const std::wstring w = wide(t) + L"\n";
    for (size_t a = 0, e; (e = w.find(L'\n', a)) != std::wstring::npos; a = e + 1) { const std::wstring l = trim(w.substr(a, e - a)); if (l.empty() || l[0] == L';') continue; if (l[0] == L'[') { part = low(trim(l.substr(1, l.find(L']') - 1))); continue; } const size_t q = l.find(L'='); if (q != std::wstring::npos && q) o.push_back({part, trim(l.substr(0, q)), trim(l.substr(q + 1))}); } return o;
}
std::wstring full(const std::wstring& base, std::wstring p) { std::replace(p.begin(), p.end(), L'/', L'\\'); if (p.size() > 1 && p.front() == L'"') p = p.substr(1, p.find(L'"', 1) - 1); std::error_code c; return std::filesystem::weakly_canonical(std::filesystem::path(base) / p, c).wstring(); }
bool is_map(const std::wstring& folder, std::wstring& name) // the start script looks closely; here it only has to be one
{
    std::error_code c; const std::filesystem::path p(folder); if (low(folder).find(L"\\building kit") != std::wstring::npos || folder.find(L'"') != std::wstring::npos || !std::filesystem::exists(p / L"map.ini", c)) return false; name = p.filename().wstring(); for (const Line& l : ini((p / L"map.ini").wstring())) if (low(l.key) == L"name" && !l.value.empty()) name = l.value; return true;
}
std::vector<Place> maps_of(const std::wstring& home) // the maps folder, then those from other places: the same list as the launcher's
{
    std::wstring folder; std::vector<std::wstring> all, more; for (const Line& l : ini(home + L"\\paths.ini")) if (l.part == L"maps" && !l.value.empty()) { const std::wstring k = low(l.key); if (k == L"folder") folder = full(home, l.value); else if (!k.empty() && k.find_first_not_of(L"0123456789") == std::wstring::npos) more.push_back(full(home, l.value)); } if (folder.empty()) folder = home + L"\\maps";
    std::error_code c; for (const auto& e : std::filesystem::directory_iterator(folder, c)) if (e.is_directory(c)) all.push_back(e.path().wstring()); std::sort(all.begin(), all.end(), [](const auto& a, const auto& b) { return low(a) < low(b); }); all.insert(all.end(), more.begin(), more.end());
    std::vector<Place> o; for (const std::wstring& f : all) { Place p; p.folder = f; if (o.size() < 20 && is_map(f, p.name) && std::none_of(o.begin(), o.end(), [&](const Place& q) { return low(q.folder) == low(f); })) o.push_back(p); } return o;
}
void choose(Travel& t) { const std::wstring w = low(t.start_in); t.start = w == L"leonida" ? 0 : -1; for (size_t i = 0; i < t.places.size(); ++i) if (w == low(t.places[i].name) && t.places[i].on) t.start = static_cast<int>(i + 1); if (t.home.empty() || (!t.places.empty() && std::none_of(t.places.begin(), t.places.end(), [](const Place& p) { return p.on; }))) t.start = 0; } // a name that is gone: it asks
// The launcher's screen can add maps: they stand behind the first `known` lines of the list it was given. Each becomes a place, or is switched on again. `which` then has the place of every line.
bool take_added(const std::string& list, Travel& t, std::vector<int>& which)
{
    const size_t known = which.size(); size_t n = 0; bool any = false; std::string l = list; if (l.rfind("\xEF\xBB\xBF", 0) == 0) l.erase(0, 3);
    for (size_t a = 0, e; (e = l.find('\n', a)) != std::string::npos; a = e + 1) { std::wstring f = trim(wide(l.substr(a, e - a))); if (f.empty() || n++ < known) continue; f = full(t.home, f); size_t k = 0; while (k < t.places.size() && low(t.places[k].folder) != low(f)) ++k; if (k == t.places.size()) { Place p; p.folder = f; if (!is_map(f, p.name)) { which.push_back(0); continue; } t.places.push_back(p); } t.places[k].on = true; which.push_back(static_cast<int>(k + 1)); any = true; } return any;
}
void read_travel(const std::wstring& file, Travel& t)
{
    const auto l = ini(file); for (const Line& q : l) if (q.part == L"travel") { if (low(q.key) == L"atlasvi" && !q.value.empty()) t.home = q.value; if (low(q.key) == L"start_in" && !q.value.empty()) t.start_in = q.value; }
    while (!t.home.empty() && t.home.back() == L'\\') t.home.pop_back(); if (!t.home.empty()) t.places = maps_of(t.home); for (Place& p : t.places) for (const Line& q : l) if (q.part == L"islands" && low(q.key) == low(p.name)) p.on = q.value != L"0"; choose(t);
}
std::string travel_text(const Travel& t)
{
    std::wstring o = L"; Settings of AtlasVI Travel. They are read when the game starts.\r\n\r\n[Travel]\r\n; Where the game starts: Ask, Leonida, or the name of an island from the list below.\r\nstart_in=" + t.start_in + L"\r\n; The folder of AtlasVI.\r\natlasvi=" + t.home + L"\r\n\r\n[Islands]\r\n; The islands you can travel to: 1 yes, 0 no.\r\n"; for (const Place& p : t.places) o += p.name + (p.on ? L"=1\r\n" : L"=0\r\n"); return narrow(o);
}
void write_travel(const std::wstring& file, const Travel& t) // only when something is new, so that the player's own words are not touched for nothing
{
    std::ifstream f(std::filesystem::path(file), std::ios::binary); const std::string was{std::istreambuf_iterator<char>(f), {}}, now = travel_text(t); f.close(); if (was == now) return; std::ofstream(std::filesystem::path(file), std::ios::binary | std::ios::trunc) << now;
}
