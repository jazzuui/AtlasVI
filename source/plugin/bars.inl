// bars.inl: the buttons of the bar with the tools, in the order the user likes: one drags a button to another place, and the number keys go by the places.
// Saved by names, a row for each bar: a name nobody knows is left out, a new tool comes where it would stand without all this, so nothing can get lost
enum Bar { BarLand, BarRoad, BarStyle, BarSurface, BarThing, BarSea, BarColour, BarPlant, BarPaint, Bars };
struct Named_ { int id; const char* name; };
std::string bar_key(int bar) // materials: a row for each of their folders
{
    constexpr const char* k[Bars] = {"terrain", "roads", "kinds", "", "library", "water", "colors", "plants", ""}; return bar == BarSurface ? kRoadFolder[folder(0)].name : bar == BarPaint ? std::string("Paint ") + kSoilFolder[folder(1)].name : k[bar];
}
void bar_usual(int bar, std::vector<Named_>& o) // as they come
{
    o.clear(); if (bar == BarLand) for (int i = 0; i < Tools; ++i) o.push_back({IdTool + i, kTool[i]}); else if (bar == BarRoad) for (const int i : kRoadBar) o.push_back({IdRoad + i, kRoadTool[i]}); else if (bar == BarStyle) for (int i = 0; i < Styles; ++i) o.push_back({IdStyle + i, kStyle[i].name});
    else if (bar == BarSurface) { const Folder& f = kRoadFolder[folder(0)]; for (int i = 0; i < f.n; ++i) o.push_back({IdSurface + f.l[i], kSurface[f.l[i]].name}); } else if (bar == BarThing) for (int i = 0; i < ThingTools; ++i) o.push_back({IdThingTool + i, kThingTool[i]});
    else if (bar == BarSea) for (int i = 0; i < SeaTools; ++i) o.push_back({IdSeaTool + i, kSeaTool[i]}); else if (bar == BarColour) for (int i = 0; i < SeaColours; ++i) o.push_back({IdSeaColour + i, kSeaColour[i].name}); else if (bar == BarPlant) for (int i = 0; i < PlantTools; ++i) o.push_back({IdPlantTool + i, kPlantTool[i]});
    else if (bar == BarPaint) { const Folder& f = kSoilFolder[folder(1)]; for (int i = 0; i <= f.n; ++i) { const int k = i < f.n ? f.l[i] : static_cast<int>(Before_); o.push_back({soil_id(k), kSoil[k]}); } }
}
std::vector<std::pair<std::string, std::vector<std::string>>> g_bars; // only the bars somebody has moved something in
struct { int id = 0, bar = -1; float from = 0; bool moved = false; } Hold; // the button in the hand
std::vector<int> bar_places(int bar) // place after place: which of bar_usual() stands there
{
    std::vector<Named_> l; bar_usual(bar, l); std::vector<int> o; const std::string key = bar_key(bar); for (const auto& b : g_bars) if (b.first == key) { std::vector<uint8_t> had(l.size()); for (const std::string& w : b.second) for (size_t i = 0; i < l.size(); ++i) if (!had[i] && w == l[i].name) { had[i] = 1; o.push_back(static_cast<int>(i)); break; } for (size_t i = 0; i < l.size(); ++i) if (!had[i]) o.insert(o.begin() + static_cast<std::ptrdiff_t>(std::min(i, o.size())), static_cast<int>(i)); return o; }
    for (size_t i = 0; i < l.size(); ++i) o.push_back(static_cast<int>(i)); return o;
}
int bar_at(int bar, int place) { std::vector<Named_> l; bar_usual(bar, l); const std::vector<int> o = bar_places(bar); return place >= 0 && place < static_cast<int>(o.size()) ? l[static_cast<size_t>(o[static_cast<size_t>(place)])].id : 0; } // the button at a place: what its number key presses. 0: none
int bar_of(int id) // which bar a button belongs to, -1: none of them
{
    if (E.settings || C.on) return -1; const auto has = [&](int bar) { std::vector<Named_> l; bar_usual(bar, l); return std::any_of(l.begin(), l.end(), [&](const Named_& q) { return q.id == id; }); };
    if (L.on) return has(BarThing) ? BarThing : -1; if (R.on) return has(BarRoad) ? BarRoad : has(BarStyle) ? BarStyle : has(BarSurface) ? BarSurface : -1; if (W.on) return has(BarSea) ? BarSea : W.tool == SeaColour && has(BarColour) ? BarColour : -1; if (Paint.on) return has(BarPaint) ? BarPaint : -1; if (Pl.on) return has(BarPlant) ? BarPlant : -1; return has(BarLand) ? BarLand : -1;
}
bool bars_moved() { return !g_bars.empty(); }
void bars_back() { g_bars.clear(); settings_changed(); say("The tools are back in their old order", kAccent); }
std::string bars_text() { std::string o; for (const auto& b : g_bars) { o += (o.empty() ? "" : ";") + b.first + ":"; for (size_t i = 0; i < b.second.size(); ++i) o += (i ? "," : "") + b.second[i]; } return o; }
void bars_read(const std::string& t) // name:tool,tool;name:tool,tool. Anything odd is left out
{
    g_bars.clear(); size_t p = 0; while (p < t.size() && g_bars.size() < 40) { const size_t e = std::min(t.find(';', p), t.size()), c = t.find(':', p); if (c != std::string::npos && c < e && c > p && c - p < 40) { std::vector<std::string> l; size_t q = c + 1; while (q < e && l.size() < 40) { const size_t n = std::min(t.find(',', q), e); if (n > q && n - q < 40) l.push_back(t.substr(q, n - q)); q = n + 1; } if (!l.empty()) g_bars.push_back({t.substr(p, c - p), l}); } p = e + 1; }
}
void bar_grab(int id) { Hold = {id, bar_of(id), E.mx, false}; if (Hold.bar < 0) Hold.id = 0; }
void bar_drag() // the button in the hand goes to the place the mouse is over
{
    if (std::fabs(E.mx - Hold.from) > 8 * ui_size()) Hold.moved = true; if (!Hold.moved) return; std::vector<Named_> l; bar_usual(Hold.bar, l); std::vector<int> o = bar_places(Hold.bar);
    std::vector<size_t> seen; std::vector<float> x; for (size_t i = 0; i < o.size(); ++i) for (const Hit& h : g_hits) if (h.id == l[static_cast<size_t>(o[i])].id && h.w > 0) { seen.push_back(i); x.push_back(h.x + h.w); break; } // the buttons there are to see, by their places, and where each one ends
    size_t me = seen.size(); for (size_t i = 0; i < seen.size(); ++i) if (l[static_cast<size_t>(o[seen[i]])].id == Hold.id) me = i; if (me == seen.size() || seen.size() < 2) return;
    size_t to = 0; while (to + 1 < seen.size() && E.mx > x[to] + 3 * ui_size()) ++to; if (to == me) return; std::vector<int> v; for (const size_t i : seen) v.push_back(o[i]); const int mine = v[me]; v.erase(v.begin() + static_cast<std::ptrdiff_t>(me)); v.insert(v.begin() + static_cast<std::ptrdiff_t>(to), mine); for (size_t i = 0; i < seen.size(); ++i) o[seen[i]] = v[i];
    std::vector<std::string> names; bool usual = true; for (size_t i = 0; i < o.size(); ++i) { names.push_back(l[static_cast<size_t>(o[i])].name); usual = usual && o[i] == static_cast<int>(i); }
    const std::string key = bar_key(Hold.bar); std::erase_if(g_bars, [&](const auto& b) { return b.first == key; }); if (!usual) g_bars.push_back({key, names});
}
int bar_drop() { const int id = Hold.moved ? 0 : Hold.id; if (Hold.id && Hold.moved) settings_changed(); Hold = {}; return id; } // the button that was only clicked: it works when it is let go, so dragging one never changes the tool
