// steps.inl: Undo and Redo outlive the game: the steps lie beside the save, in edits\steps.bin. They only fit to exactly that save, so its mark is kept with them; with any other plan (an older save put back, a plan from somewhere else) they are left alone and the list starts empty.
constexpr uint32_t kStepsMark = 0x31535641; constexpr size_t kStepsMost = 48u << 20; size_t g_steps_most = kStepsMost; // 48 MB, the newest ones first
uint64_t mark_of(std::initializer_list<const std::string*> l)
{
    uint64_t h = 0xCBF29CE484222325; for (const std::string* s : l) { size_t i = 0; for (; i + 8 <= s->size(); i += 8) { uint64_t v; std::memcpy(&v, s->data() + i, 8); h = (h ^ v) * 0x100000001B3; h ^= h >> 29; } for (; i < s->size(); ++i) h = (h ^ static_cast<uint8_t>((*s)[i])) * 0x100000001B3; h = (h ^ s->size()) * 0x100000001B3; } return h;
}
template <class T> void put(std::string& o, const T& v) { o.append(reinterpret_cast<const char*>(&v), sizeof v); }
void put_text(std::string& o, const std::string& t) { put(o, static_cast<uint32_t>(t.size())); o += t; }
struct Taker { const std::string& s; size_t p = 0; bool bad = false; template <class T> T get() { T v{}; if (s.size() - p < sizeof v) { bad = true; p = s.size(); return v; } std::memcpy(&v, s.data() + p, sizeof v); p += sizeof v; return v; } std::string text() { const uint32_t n = get<uint32_t>(); if (bad || s.size() - p < n) { bad = true; return {}; } p += n; return s.substr(p - n, n); } };
template <class M> void put_fields(std::string& o, const M& m) { put(o, static_cast<uint32_t>(m.size())); for (const auto& [k, f] : m) { put(o, k); put(o, f); } }
template <class M> void take_fields(Taker& t, M& m) { const uint32_t n = t.get<uint32_t>(); for (uint32_t i = 0; i < n && !t.bad; ++i) { const int64_t k = t.get<int64_t>(); auto& f = m[k]; f = t.get<typename M::mapped_type>(); } }
std::string step_text(Step& s) // the roads, things and sea are written by the plan's own hands: they stand in for the present ones for a moment
{
    std::string o; o.reserve(s.land.size() * (sizeof(Field) + 8) + (s.paint ? s.paint->size() * (sizeof(PaintField) + 8) : 0) + 4096); put_fields(o, s.land); put(o, static_cast<uint8_t>((s.roads ? 1 : 0) | (s.things ? 2 : 0) | (s.paint ? 4 : 0) | (s.sea ? 8 : 0) | (s.plants ? 16 : 0) | (s.stone ? 32 : 0) | (s.rock ? 64 : 0) | (s.skins ? 128 : 0)));
    if (s.roads) { std::swap(*s.roads, g_roads); put_text(o, roads_text()); std::swap(*s.roads, g_roads); } if (s.things) { std::swap(*s.things, g_things); put_text(o, things_text()); std::swap(*s.things, g_things); }
    if (s.paint) put_fields(o, *s.paint); if (s.sea) { std::swap(*s.sea, g_sea); put(o, static_cast<uint8_t>(g_sea.any)); put_text(o, sea_text()); std::swap(*s.sea, g_sea); }
    if (s.plants) { put(o, static_cast<uint32_t>(s.plants->size())); for (const auto& [k, l] : *s.plants) { put(o, k); put_text(o, std::string(reinterpret_cast<const char*>(l.data()), l.size() * sizeof(Plant))); } } if (s.stone) put_fields(o, *s.stone); if (s.rock) { put(o, static_cast<uint8_t>(s.rock->on)); put(o, static_cast<uint8_t>(s.rock->steep)); put(o, static_cast<uint8_t>(s.rock->kind)); } if (s.skins) { put(o, static_cast<uint32_t>(s.skins->size())); for (const auto& [n, k] : *s.skins) { put(o, n); put(o, k.of); put_text(o, std::string(reinterpret_cast<const char*>(k.mix.data()), k.mix.size() * 4)); } } if (!s.land.dug.empty()) put_fields(o, s.land.dug); return o; // what roads had done there: only where there is any, so older steps are read as ever
}
bool read_step(const std::string& b, Step& s)
{
    Taker t{b}; take_fields(t, s.land); const uint8_t has = t.get<uint8_t>(); bool fine = !t.bad; const auto json = [&](const auto& use) { const std::string q = t.text(); if (t.bad) { fine = false; return; } Reader r{q}; const J j = r.read(); fine = fine && !r.bad && use(j); };
    if (has & 1) { s.roads.emplace(); std::swap(*s.roads, g_roads); json([](const J& j) { return read_roads(j); }); std::swap(*s.roads, g_roads); } if (has & 2) { s.things.emplace(); std::swap(*s.things, g_things); json([](const J& j) { return read_things(j); }); std::swap(*s.things, g_things); }
    if (has & 4) { s.paint.emplace(); take_fields(t, *s.paint); } if (has & 8) { s.sea.emplace(); const bool any = t.get<uint8_t>() != 0; std::swap(*s.sea, g_sea); json([](const J& j) { read_sea(j); return true; }); g_sea.any = any; std::swap(*s.sea, g_sea); }
    if (has & 16) { s.plants.emplace(); const uint32_t n = t.get<uint32_t>(); for (uint32_t i = 0; i < n && !t.bad; ++i) { const int64_t k = t.get<int64_t>(); const std::string q = t.text(); std::vector<Plant>& l = (*s.plants)[k]; fine = fine && q.size() % sizeof(Plant) == 0; l.resize(q.size() / sizeof(Plant)); if (!l.empty()) std::memcpy(l.data(), q.data(), l.size() * sizeof(Plant)); for (const Plant& p : l) fine = fine && p.kind < g_plant_kinds.size(); } }
    if (has & 32) { s.stone.emplace(); take_fields(t, *s.stone); } if (has & 64) { s.rock.emplace(); s.rock->on = t.get<uint8_t>() != 0; s.rock->steep = std::clamp<int>(t.get<uint8_t>(), kSteepLeast, kSteepMost); s.rock->kind = std::min<int>(t.get<uint8_t>(), rock::kKinds - 1); }
    if (has & 128) { s.skins.emplace(); const uint32_t n = t.get<uint32_t>(); for (uint32_t i = 0; i < n && !t.bad; ++i) { const int k = t.get<int>(); Skin q; q.of = t.get<uint64_t>(); const std::string m = t.text(); fine = fine && k > 0 && k <= kSkins && m.size() % 4 == 0; q.mix.resize(m.size() / 4); if (!q.mix.empty()) std::memcpy(q.mix.data(), m.data(), q.mix.size() * 4); if (fine) (*s.skins)[k] = std::move(q); } }
    if (fine && !t.bad && t.p < b.size()) take_fields(t, s.land.dug); return fine && !t.bad && t.p == b.size();
}
struct StepTexts { std::vector<std::string> l[2]; }; // all steps as text: made in one go, written later
StepTexts steps_now()
{
    StepTexts o; size_t room = g_steps_most; auto& l = o.l; for (int q = 0; q < 2; ++q) { std::vector<Step>& v = q ? g_redo : g_undo; for (size_t i = v.size(); i-- > 0;) { size_t rough = (v[i].land.size() + v[i].land.dug.size() + (v[i].paint ? v[i].paint->size() : 0)) * (sizeof(Field) + 8) + (v[i].stone ? v[i].stone->size() * (sizeof(StoneField) + 8) : 0); if (rough > room) break; std::string t = step_text(v[i]); if (t.size() + 4 > room) break; room -= t.size() + 4; l[q].push_back(std::move(t)); } } return o;
}
void write_steps(const std::wstring& dir, uint64_t mark, const StepTexts& s) // called right after a save, by the helper of saver.inl
{
    const auto& l = s.l; std::string all; { size_t n = 64; for (const auto& v : l) for (const std::string& t : v) n += t.size() + 4; all.reserve(n); }
    put(all, kStepsMark); put(all, mark); for (const auto& v : l) { put(all, static_cast<uint32_t>(v.size())); for (size_t i = v.size(); i-- > 0;) put_text(all, v[i]); }
    const std::wstring d = dir + L"\\"; if (!write_all(d + L"steps.new", all.data(), all.size()) || !MoveFileExW((d + L"steps.new").c_str(), (d + L"steps.bin").c_str(), MOVEFILE_REPLACE_EXISTING)) log("[Sculptor] the steps for Undo could not be written");
}
void read_steps(uint64_t mark)
{
    g_undo.clear(); g_redo.clear(); std::string b; if (!read_all(g_isle.edits + L"\\steps.bin", b)) return; Taker t{b}; if (t.get<uint32_t>() != kStepsMark || t.get<uint64_t>() != mark) { log("[Sculptor] the steps for Undo belong to another save"); return; }
    for (std::vector<Step>* v : {&g_undo, &g_redo}) { const uint32_t n = t.get<uint32_t>(); for (uint32_t i = 0; i < n && !t.bad; ++i) { const std::string q = t.text(); Step s; if (t.bad || !read_step(q, s)) { log("[Sculptor] the steps for Undo cannot be read"); g_undo.clear(); g_redo.clear(); return; } v->push_back(std::move(s)); } } if (t.bad) { g_undo.clear(); g_redo.clear(); return; }
    log("[Sculptor] steps from last time: %zu to undo, %zu to do again", g_undo.size(), g_redo.size());
}
