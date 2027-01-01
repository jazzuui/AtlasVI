// skins_view.inl: painted arches in the running game. A skin (skins.inl) has a file with nothing in it until somebody needs it. Then the file of the arch is written under the skin's name, the game takes it (the same way as after a build), and the
// arch that stands is exchanged for its copy. From then on the brush writes into the copy's own points in memory. A Save makes the same file (arches.py: painted()), so after the next start the arch comes painted.
struct SkinLive { uint64_t filed = 0; uint32_t slot = UINT32_MAX; uint8_t* model = nullptr; std::vector<Part> part; std::vector<std::array<float, 4>> fine; bool dirty = true; double sent = 0; }; std::array<SkinLive, kSkins + 1> g_skin_live; // filed: the arch whose file the game has under this name. fine: the shares while the brush works, not yet rounded
struct { bool sent = false; std::atomic<bool> answered{false}; std::string answer; double since = 0, wait = 0; std::vector<std::pair<int, uint64_t>> l; HANDLE grows = nullptr; int kind = -1; } Sk; bool skins_busy() { return Sk.sent; } // the game takes files, and may only be asked for one thing at a time
bool skin_ready(int n) { return n > 0 && n <= kSkins && g_skins[static_cast<size_t>(n)].of && g_skin_live[static_cast<size_t>(n)].filed == g_skins[static_cast<size_t>(n)].of; }
void skins_changed() { for (SkinLive& s : g_skin_live) { s.dirty = true; s.fine.clear(); } g_things_new = true; }
void skins_reset() { for (SkinLive& s : g_skin_live) s = {}; } // another map: its own files
void skins_built(const J& q, const std::wstring& dir) { std::string b; auto k = std::make_unique<Skins>(); if (q["n"].a.empty() || !read_all(dir + L"\\skins.bin", b) || !read_skins(b, *k)) return; for (size_t n = 1; n <= kSkins; ++n) if ((*k)[n].of) g_skin_live[n].filed = (*k)[n].of; } // what is built into the map lies in its own files
std::wstring arches_dir() { wchar_t w[600]; const DWORD n = GetEnvironmentVariableW(L"ATLASVI_ARCHES", w, 600); return n && n < 600 ? std::wstring(w) : std::wstring(); } // the arches that were grown on this PC; the start script says where
std::wstring arch_path(uint64_t model) { const std::string f = arch_file(model); return arches_dir() + L"\\" + std::wstring(f.begin(), f.end()) + L".zdr"; }

// ---- what an arch looks like, out of its file ----
struct Form { std::vector<V> at, face; std::vector<std::array<uint16_t, 3>> tri; std::vector<uint32_t> grown; float lo[3]{9e9f, 9e9f, 9e9f}, hi[3]{-9e9f, -9e9f, -9e9f}; }; // its points, the ways they look, its triangles, and the shares of its grounds. All kinds of rock have the same ones
struct ArchFile { size_t name = 0, mix = 0, points = 0, groups = 0, form = 0; uint32_t n = 0; };
bool look_into(const std::string& b, ArchFile& o) // where in the file of an arch things stand, as arches.py: shares()
{
    const auto word = [&](size_t p) { uint32_t v = 0; if (p + 4 <= b.size()) std::memcpy(&v, b.data() + p, 4); return v; }; const auto lead = [&](size_t p) { return 16 + static_cast<size_t>(word(p) & 0xFFFFFFF); };
    if (b.size() < 4096 || std::memcmp(b.data(), "RSC8", 4) != 0) return false; const size_t system = word(8) & 0x7FFFFFF0, model = lead(lead(lead(16 + 0x50))), part = lead(lead(model + 8)), points = lead(part + 8), index = lead(lead(part + 0x40)); o.form = lead(points + 0x40);
    if (o.form + 0x13C > b.size() || static_cast<uint8_t>(b[o.form + 0xD0 + 25]) != 4 || word(points + 24) >> 28 != 6 || word(index + 24) >> 28 != 6) return false; o.n = word(o.form + 0x138) >> 10; o.points = lead(points + 24) + system; o.groups = lead(index + 24) + system; o.mix = o.points + word(o.form + 100);
    o.name = b.find("_hd.#dr", 16); return o.n && o.n < 65536 && o.name != std::string::npos && o.name >= 27 && o.name < 16 + system && (o.name -= 11, true) && o.mix + 4ull * o.n <= b.size() && o.groups + 12 <= b.size();
}
bool read_form(const std::string& b, Form& o)
{
    ArchFile f; if (!look_into(b, f)) return false; const uint8_t* const d = reinterpret_cast<const uint8_t*>(b.data()); Part p; p.n = f.n; p.axes = static_cast<int>(get<uint32_t>(d + f.points, 108)); p.place = static_cast<int>(get<uint32_t>(d + f.form, 0)); const size_t face_ = f.points + get<uint32_t>(d + f.form, 16); if (p.axes > 2 || f.points + static_cast<size_t>(p.place) + 8ull * f.n > b.size() || face_ + 4ull * f.n > b.size()) return false;
    std::vector<uint64_t> q(f.n); std::memcpy(q.data(), d + f.points + p.place, 8ull * f.n); unpack(p, d + f.points, q.data(), o.at); o.face.resize(f.n); for (uint32_t i = 0; i < f.n; ++i) facing(get<uint32_t>(d + face_, 4ull * i), o.face[i].v, false); o.grown.resize(f.n); std::memcpy(o.grown.data(), d + f.mix, 4ull * f.n);
    for (V& v : o.face) { const float l = std::max(1e-6f, std::hypot(v.v[0], v.v[1], v.v[2])); for (float& e : v.v) e /= l; } for (const V& v : o.at) for (int k = 0; k < 3; ++k) { o.lo[k] = std::min(o.lo[k], v.v[k]); o.hi[k] = std::max(o.hi[k], v.v[k]); }
    const uint8_t* const g_ = d + f.groups; const uint32_t groups = get<uint32_t>(g_, 0) & 0x7FFFFFFF, many = get<uint32_t>(g_, 4), refs_n = get<uint32_t>(g_, 8); const size_t words_ = f.groups + 12 + 16ull * groups; if (words_ + 4ull * many + 2ull * refs_n > b.size()) return false; o.tri.reserve(many);
    for (uint32_t i = 0; i < many; ++i) { const uint32_t v = get<uint32_t>(d + words_, 4ull * i), g = v >> 21; if (g >= groups) continue; const uint32_t first = get<uint32_t>(g_ + 12 + 16ull * g, 4) & 0xFFFF; std::array<uint16_t, 3> c{}; bool good = true; for (int k = 0; k < 3; ++k) { const uint32_t r = first + (v >> 7 * k & 127); if (r >= refs_n) { good = false; break; } c[static_cast<size_t>(k)] = get<uint16_t>(d + words_ + 4ull * many, 2ull * r); good = good && c[static_cast<size_t>(k)] < f.n; } if (good) o.tri.push_back(c); }
    return !o.tri.empty();
}
const Form* form_of(uint64_t arch) // kept once it was read; nullptr: its file is not there
{
    static std::unordered_map<int, Form> kept; static std::unordered_map<int, double> missed; const int k = shape_of(arch); if (k < 0) return nullptr; if (const auto f = kept.find(k); f != kept.end()) return &f->second; if (const auto m = missed.find(k); m != missed.end() && now() - m->second < 2000) return nullptr;
    std::string b; Form o; for (int r = -1; r < kArchKinds; ++r) if (!arches_dir().empty() && read_all(arch_path(r < 0 ? arch : arch_in(arch, r)), b) && read_form(b, o)) return &(kept[k] = std::move(o)); missed[k] = now(); return nullptr;
}
int skins_in(const std::wstring& stream) { int k = 0; for (const int n : skins_worn()) { const std::string f = arch_file(skin_model(n)); k += there(stream + L"\\" + std::wstring(f.begin(), f.end()) + L".zdr"); } return k; } // how many painted arches a Save has made anew
bool write_skin(int n, const std::wstring& to) // the file of its arch under its own name, with its paint
{
    const Skin& k = g_skins[static_cast<size_t>(n)]; std::string b; ArchFile f; if (!read_all(arch_path(k.of), b) || !look_into(b, f)) return false; const std::string name = arch_file(skin_model(n)); std::memcpy(b.data() + f.name, name.data(), name.size()); if (k.mix.size() == f.n) std::memcpy(b.data() + f.mix, k.mix.data(), 4ull * f.n);
    return write_all(to + L"\\" + std::wstring(name.begin(), name.end()) + L".zdr", b.data(), b.size());
}

// ---- the copy that stands in the game ----
bool skin_into(int n, uint8_t* d) // its points get the shares that were painted. Apart from skin_dress, so that the tests can do it with a model of their own
{
    SkinLive& s = g_skin_live[static_cast<size_t>(n)]; const Skin& k = g_skins[static_cast<size_t>(n)]; if (s.model != d || s.part.empty() || std::memcmp(s.part[0].points, s.part[0].wrote.data(), 128) != 0) { std::vector<Part> f; s.part.clear(); s.model = nullptr; if (!read_parts(d, f) || f.size() != 1 || f[0].mixed < 0) return false; std::memcpy(f[0].wrote.data(), f[0].points, 128); s.part = std::move(f); s.model = d; s.dirty = true; }
    if (!s.dirty) return true; const Form* const as = form_of(k.of); Part& p = s.part[0]; const std::vector<uint32_t>* const want = !k.mix.empty() ? &k.mix : as ? &as->grown : nullptr; if (!want || want->size() != p.n) return false; uint8_t* const to = p.points + p.mixed; if (std::memcmp(to, want->data(), 4ull * p.n) == 0) { s.dirty = false; return true; }
    if (now() - s.sent < 25) return true; s.sent = now(); { const Writing writing; std::memcpy(to, want->data(), 4ull * p.n); send({{p.points, p.point_bytes, 0, p.points_where}}); } s.dirty = false; return true;
}
void skin_dress(int n) noexcept
{
    __try { [&] { SkinLive& s = g_skin_live[static_cast<size_t>(n)]; if (!s.dirty && s.model && now() - s.sent < 500) return; Tile t{}; t.number = skin_model(n); t.name = short_of(arch_file(t.number)); t.kind = 2; if (s.slot == UINT32_MAX) s.slot = slot_of(t); if (s.slot == UINT32_MAX) return; uint8_t* const d = model_at(s.slot, t); if (!d) { s.model = nullptr; return; } skin_into(n, d); if (!s.dirty) s.sent = now(); }(); } __except (EXCEPTION_EXECUTE_HANDLER) { writing_ends(); }
}
void skins_listen(const std::string& a) { Sk.answer = a; Sk.answered = true; }
bool grow_rock(int kind) // the arches in a kind of rock that no map here had yet: the builder grows them, a few seconds. True: they are on their way
{
    if (Sk.grows) return true; const std::wstring to = arches_dir(), builder = g_isle.builder, kit = to.substr(0, to.find_last_of(L'\\')); if (to.empty() || builder.empty() || kind < 0 || kind >= kArchKinds) return false; const std::string k = kStone[kind];
    Sk.grows = start_python(builder, {L"--arches", to, kit + L"\\Road pieces", g_isle.world, kit.substr(0, kit.find_last_of(L'\\')), g_isle.edits, std::wstring(k.begin(), k.end())}, fresh_folder(L"-arch") + L"\\steps.txt"); Sk.kind = kind; Sk.since = now(); if (Sk.grows) log("[Sculptor] the arches grow in %s rock", k.c_str()); return Sk.grows != nullptr;
}
bool map_changes(); // switch.inl
void skins_tick()
{
    static double last = 0; const double t = now(); if (g_open || t - last > 200) for (const Stood& l : g_stood) if (l.state == 2 && !l.part) if (const int n = skin_no(l.t.model)) skin_dress(n); if (t - last < 100) return; last = t;
    if (Sk.sent) {
        if (!Sk.answered && t - Sk.since < 20000) return; Sk.sent = false; Reader r{Sk.answer}; const J v = r.read(); const bool good = Sk.answered && !r.bad && v["error"].s.empty() && v["files"].i() > 0; log("[Sculptor] arches to paint: %zu copies, the game says %s", Sk.l.size(), Sk.answered ? Sk.answer.c_str() : "nothing");
        if (good) { for (const auto& [n, of] : Sk.l) { SkinLive& s = g_skin_live[static_cast<size_t>(n)]; s.filed = of; s.model = nullptr; s.dirty = true; } g_things_new = true; } else { Sk.wait = t + 8000; if (g_open) say("The arch is not ready for paint yet. It is tried again", kYellow, 5); } return; }
    if (Sk.grows) { if (WaitForSingleObject(Sk.grows, 0) != WAIT_OBJECT_0) { if (t - Sk.since < 60000) return; TerminateProcess(Sk.grows, 9); } CloseHandle(Sk.grows); Sk.grows = nullptr; }
    if (t < Sk.wait || arches_dir().empty() || B.step || Live.sent || map_changes()) return; std::vector<int> l; for (const int n : skins_worn()) if (!skin_ready(n)) { const uint64_t m = skin_model(n); if (std::any_of(g_stood.begin(), g_stood.end(), [m](const Stood& s) { return s.state && s.t.model == m; }) || asked_for(m)) continue; /* the old one still stands and is on its way out */ l.push_back(n); if (l.size() >= 4) break; } if (l.empty()) return;
    for (const int n : l) if (const uint64_t of = g_skins[static_cast<size_t>(n)].of; !there(arch_path(of))) { if (Sk.kind == rock_of(of) || !grow_rock(rock_of(of))) { Sk.wait = t + 30000; Sk.kind = -1; log("[Sculptor] the arch %s is not there", arch_file(of).c_str()); } return; } Sk.kind = -1;
    const std::wstring to = fresh_folder(L"-arch"), stream = to + L"\\stream"; CreateDirectoryW(stream.c_str(), nullptr); std::string lines; Sk.l.clear(); for (const int n : l) { if (!write_skin(n, stream)) continue; const uint64_t m = skin_model(n); const std::string f = arch_file(m); char q[80]; std::snprintf(q, sizeof q, "N 02 %016llx %08x %s.zdr\n", static_cast<unsigned long long>(m), short_of(f), f.c_str()); lines += q; Sk.l.emplace_back(n, g_skins[static_cast<size_t>(n)].of); }
    if (Sk.l.empty() || !write_all(to + L"\\lines.txt", lines.data(), lines.size())) { Sk.wait = t + 8000; log("[Sculptor] a copy of an arch cannot be written"); return; } Sk.answered = false; Sk.answer.clear(); Sk.sent = true; Sk.since = t; give_game(to);
}

// ---- the switch, and another kind of rock ----
bool can_dress() { return !arches_dir().empty(); }
std::vector<int> picked_arches() { std::vector<int> o; if (L.on && L.tool == Shift) for (const int i : Z.things) if (i >= 0 && i < static_cast<int>(g_things.size()) && shape_of(g_things[static_cast<size_t>(i)].model) >= 0) o.push_back(i); return o; }
int free_skin() // one that nothing wears; rather one the game has no file for yet, then a step back finds the old ones as they were
{
    bool used[kSkins + 1]{}; for (const Thing& t : g_things) used[t.skin] = true; int best = 0; for (int n = 1; n <= kSkins; ++n) if (!used[n]) { if (!g_skin_live[static_cast<size_t>(n)].filed && !g_skins[static_cast<size_t>(n)].of) return n; if (!best) best = n; } return best;
}
bool give_skin(Thing& t, uint64_t of, const std::vector<uint32_t>& mix) // (in a step, after touch_things) false: all of them are worn
{
    const int n = free_skin(); if (!n) return false; Skin& k = touch_skin(n); k.of = of; k.mix = mix; t.model = of; t.skin = n; SkinLive& s = g_skin_live[static_cast<size_t>(n)]; s.dirty = true; s.fine.clear(); g_things_new = true; return true;
}
constexpr const char* kSkinsFull = "48 arches can be painted on one map, and you have them all"; static_assert(kSkins == 48);
void skin_switch() // "Can be painted" for the picked arches: on, or off again, which takes their paint away
{
    const std::vector<int> l = picked_arches(); if (l.empty()) return; const bool on = std::any_of(l.begin(), l.end(), [](int i) { return !g_things[static_cast<size_t>(i)].skin; }); done_moving(); end_stroke(); touch_things(); bool full = false; int n = 0;
    for (const int i : l) { Thing& t = g_things[static_cast<size_t>(i)]; if (on && !t.skin) { if (!give_skin(t, t.model, {})) { full = true; break; } ++n; } else if (!on) t.skin = 0, ++n; } if (!n) { g_stroke_things.reset(); say(kSkinsFull, kRed, 5); return; } g_things_new = true; end_stroke(); say(full ? kSkinsFull : on ? "Now take the page Paint and brush over it" : "It looks as it came again", full ? kRed : kAccent, 5);
}
void arch_rock(int kind) // the picked arches in another kind of rock, with the paint they have
{
    const std::vector<int> l = picked_arches(); if (l.empty() || kind < 0 || kind >= kArchKinds || std::all_of(l.begin(), l.end(), [&](int i) { return rock_of(g_things[static_cast<size_t>(i)].model) == kind; })) return; done_moving(); end_stroke(); touch_things(); bool full = false, waits = false;
    for (const int i : l) { Thing& t = g_things[static_cast<size_t>(i)]; const uint64_t to = arch_in(t.model, kind); if (to == t.model) continue; if (!t.skin && yes(kModelOk, Call().u(to))) { t.model = to; continue; } const std::vector<uint32_t> mix = t.skin ? g_skins[static_cast<size_t>(t.skin)].mix : std::vector<uint32_t>{}; if (!give_skin(t, to, mix)) { full = true; break; } waits |= !there(arch_path(to)); }
    g_things_new = true; end_stroke(); if (full) say(kSkinsFull, kRed, 5); else say(waits ? "It grows in this rock, a few seconds" : std::string(kSoil[Stone_ + kind]), kAccent, waits ? 6 : 3);
}

// ---- the brush ----
struct SkinHit { int thing = -1; float at[3]{}, face[3]{}, far_ = 0; }; SkinHit g_skin_hit; bool g_on_skin = false; // what is under the mouse; does this stroke work on arches?
V turned(const float* v, float turn) { const float a = turn * kPi / 180, co = std::cos(a), si = std::sin(a); return {{v[0] * co - v[1] * si, v[0] * si + v[1] * co, v[2]}}; }
bool meets_form(const Form& f, const V& from, const V& way, float* far_, V* face) // where a line of sight meets the arch, both as seen from its zero point
{
    float a = 0, b = *far_; for (int k = 0; k < 3; ++k) { const float d = std::fabs(way.v[k]) < 1e-7f ? 1e-7f : way.v[k], p = (f.lo[k] - from.v[k]) / d, q = (f.hi[k] - from.v[k]) / d; a = std::max(a, std::min(p, q)); b = std::min(b, std::max(p, q)); } if (a > b) return false; bool any = false;
    for (const auto& c : f.tri) {
        const float *const p = f.at[c[0]].v, *const q = f.at[c[1]].v, *const r = f.at[c[2]].v, e1[3] = {q[0] - p[0], q[1] - p[1], q[2] - p[2]}, e2[3] = {r[0] - p[0], r[1] - p[1], r[2] - p[2]}, h[3] = {way.v[1] * e2[2] - way.v[2] * e2[1], way.v[2] * e2[0] - way.v[0] * e2[2], way.v[0] * e2[1] - way.v[1] * e2[0]}, det = e1[0] * h[0] + e1[1] * h[1] + e1[2] * h[2]; if (std::fabs(det) < 1e-9f) continue;
        const float s[3] = {from.v[0] - p[0], from.v[1] - p[1], from.v[2] - p[2]}, u = (s[0] * h[0] + s[1] * h[1] + s[2] * h[2]) / det; if (u < 0 || u > 1) continue; const float g[3] = {s[1] * e1[2] - s[2] * e1[1], s[2] * e1[0] - s[0] * e1[2], s[0] * e1[1] - s[1] * e1[0]}, v = (way.v[0] * g[0] + way.v[1] * g[1] + way.v[2] * g[2]) / det; if (v < 0 || u + v > 1) continue;
        const float t = (e2[0] * g[0] + e2[1] * g[1] + e2[2] * g[2]) / det; if (t < .3f || t >= *far_) continue; *far_ = t; any = true; for (int k = 0; k < 3; ++k) face->v[k] = f.face[c[0]].v[k] * (1 - u - v) + f.face[c[1]].v[k] * u + f.face[c[2]].v[k] * v; }
    return any;
}
void skin_look() // which arch is under the mouse, in front of the land?
{
    g_skin_hit = {}; if (!Paint.on || E.settings || C.on || g_looking || E.over_ || E.mx < 0 || !can_dress() || (E.painting && !g_on_skin)) return; float f[3]; forward(f); const float k = std::tan(kLens / 2) / (g_view_h / 2), a = (E.mx - g_view_w / 2) * k, b = (g_view_h / 2 - E.my) * k, rx = std::cos(E.turn), ry = std::sin(E.turn), ux = ry * f[2], uy = -rx * f[2], uz = rx * f[1] - ry * f[0];
    float d[3] = {f[0] + rx * a + ux * b, f[1] + ry * a + uy * b, f[2] + uz * b}; const float l = std::hypot(d[0], d[1], d[2]); for (float& v : d) v /= l; float best = 2500; if (E.hit) best = std::min(best, std::hypot(E.at[0] - E.x, E.at[1] - E.y, E.at[2] - E.z) + .05f);
    for (size_t i = 0; i < g_things.size(); ++i) { const Thing& t = g_things[i]; if (shape_of(t.model) < 0) continue; const float from[3] = {E.x - t.at[0], E.y - t.at[1], E.z - t.at[2]}; if (std::hypot(from[0], from[1]) > best + 60) continue; const Form* const o = form_of(t.model); if (!o) continue; V face; float far_ = best; if (!meets_form(*o, turned(from, -t.turn), turned(d, -t.turn), &far_, &face)) continue; best = far_; const V w = turned(face.v, t.turn); g_skin_hit.thing = static_cast<int>(i); g_skin_hit.far_ = far_; for (int q = 0; q < 3; ++q) g_skin_hit.face[q] = w.v[q]; }
    if (g_skin_hit.thing < 0) return; const float at_[3] = {E.x, E.y, E.z}; for (int q = 0; q < 3; ++q) g_skin_hit.at[q] = at_[q] + d[q] * best; const float n = std::max(1e-6f, std::hypot(g_skin_hit.face[0], g_skin_hit.face[1], g_skin_hit.face[2])); for (float& v : g_skin_hit.face) v /= n;
}
float skin_touch(const float* face, float d) // how strong the brush is there: d from its middle, 1 = its edge. What looks the other way is the far side of the rock
{
    if (d >= 1) return 0; const float* const n = g_skin_hit.face; float k = ease((1 - d) / std::max(.02f, g_set.soft)) * std::clamp((face[0] * n[0] + face[1] * n[1] + face[2] * n[2] + .35f) / .5f, 0.f, 1.f); if (g_set.steep) { const float s = face[2] <= .05f ? 1.f : ease((std::hypot(face[0], face[1]) / face[2] - .30f) / .20f); k *= g_set.steep == 1 ? s : 1 - s; } return k;
}
void dab_skin(float dt)
{
    Thing& t = g_things[static_cast<size_t>(g_skin_hit.thing)]; const Form* const f = form_of(t.model); if (!f) return; if (!t.skin) { touch_things(); if (!give_skin(t, t.model, {})) { g_stroke_things.reset(); say(kSkinsFull, kRed, 5); return; } say("This arch can be painted now", kAccent, 3); }
    Skin& k = touch_skin(t.skin); SkinLive& s = g_skin_live[static_cast<size_t>(t.skin)]; if (k.mix.size() != f->grown.size()) k.mix = f->grown; if (s.fine.size() != k.mix.size()) { s.fine.resize(k.mix.size()); for (size_t i = 0; i < k.mix.size(); ++i) shares_of(k.mix[i], s.fine[i].data()); }
    const float r = g_set.size, much = g_set.strength * dt * .5f, off[3] = {g_skin_hit.at[0] - t.at[0], g_skin_hit.at[1] - t.at[1], g_skin_hit.at[2] - t.at[2]}; const V c = turned(off, -t.turn); bool any = false;
    for (size_t i = 0; i < f->at.size(); ++i) { const float* const p = f->at[i].v; const float d = std::hypot(p[0] - c.v[0], p[1] - c.v[1], p[2] - c.v[2]) / r; if (d >= 1) continue; const V face = turned(f->face[i].v, t.turn); const float q = std::min(1.f, skin_touch(face.v, d) * much); if (q <= .002f) continue; const V w = turned(p, t.turn); float to[4]; skin_wants(Paint.soil, f->grown[i], f->face[i].v, t.at[0] + w.v[0] + .7f * w.v[2], t.at[1] + w.v[1], Paint.vary, to); for (size_t e = 0; e < 4; ++e) s.fine[i][e] += (to[e] - s.fine[i][e]) * q; const uint32_t m = shares_in(s.fine[i].data()); any |= m != k.mix[i]; k.mix[i] = m; }
    if (any) s.dirty = true;
}
bool skin_press(float dt) // true: this stroke works on an arch, not on the land
{
    if (!Paint.on || W.on || Pl.on) return false; if (!E.painting) { g_on_skin = g_skin_hit.thing >= 0; if (!g_on_skin) return false; E.painting = true; if (!holds_on_rock(Paint.soil)) say("Sand slides off an arch. Grass, leaves and rock hold", kDim, 4); } if (!g_on_skin) return false; if (g_skin_hit.thing >= 0 && holds_on_rock(Paint.soil)) dab_skin(std::min(dt, .25f)); return true;
}
void skin_ring(float s) // where the brush works on an arch: its ring, and dots on the rock, the brighter the more it does there
{
    const SkinHit& h = g_skin_hit; if (h.thing < 0) return; const Thing& t = g_things[static_cast<size_t>(h.thing)]; const float *const n = h.face, r = g_set.size; float a[3] = {n[1], -n[0], 0}; if (std::hypot(a[0], a[1]) < .1f) a[0] = 1, a[1] = 0, a[2] = -n[0] / (std::fabs(n[2]) < .1f ? .1f : n[2]); const float l = std::hypot(a[0], a[1], a[2]); for (float& v : a) v /= l; const float b[3] = {n[1] * a[2] - n[2] * a[1], n[2] * a[0] - n[0] * a[2], n[0] * a[1] - n[1] * a[0]};
    if (const Form* const f = form_of(t.model)) { const float off[3] = {h.at[0] - t.at[0], h.at[1] - t.at[1], h.at[2] - t.at[2]}; const V c = turned(off, -t.turn); static std::vector<std::pair<uint32_t, float>> l_; l_.clear(); for (size_t i = 0; i < f->at.size(); ++i) { const float* const p = f->at[i].v; const float d = std::hypot(p[0] - c.v[0], p[1] - c.v[1], p[2] - c.v[2]) / r; if (d >= 1) continue; const V w = turned(f->face[i].v, t.turn); if (const float q = skin_touch(w.v, d); q > .05f) l_.emplace_back(static_cast<uint32_t>(i), q); }
        const size_t every = 1 + l_.size() / 500; for (size_t i = 0; i < l_.size(); i += every) { const V w = turned(f->at[l_[i].first].v, t.turn), g = turned(f->face[l_[i].first].v, t.turn); const float x = t.at[0] + w.v[0], y = t.at[1] + w.v[1], z = t.at[2] + w.v[2]; if ((x - E.x) * g.v[0] + (y - E.y) * g.v[1] + (z - E.z) * g.v[2] > 0) continue; float px, py; if (on_screen(x, y, z, &px, &py)) box(px - 1.5f * s, py - 1.5f * s, 3 * s, 3 * s, {kAccent.r, kAccent.g, kAccent.b, .25f + .6f * l_[i].second}, 1.5f * s); } }
    for (const bool dark : {true, false}) { float px = 0, py = 0; bool had = false; for (int i = 0; i <= 72; ++i) { const float w = static_cast<float>(i) * kPi / 36, co = std::cos(w) * r, si = std::sin(w) * r; float x, y; const bool ok = on_screen(h.at[0] + a[0] * co + b[0] * si, h.at[1] + a[1] * co + b[1] * si, h.at[2] + a[2] * co + b[2] * si, &x, &y); if (ok && had) line(px, py, x, y, dark ? Colour{0, 0, 0, .45f} : kText, (dark ? 5.f : 2.5f) * s); px = x; py = y; had = ok; } }
    float x, y; if (on_screen(h.at[0], h.at[1], h.at[2], &x, &y)) box(x - 3 * s, y - 3 * s, 6 * s, 6 * s, kText, 3 * s);
}
std::string skin_info() { const Thing& t = g_things[static_cast<size_t>(g_skin_hit.thing)]; return "Rock arch " + std::to_string(shape_of(t.model) + 1) + (t.skin ? skin_ready(t.skin) ? "" : ". A moment, it gets ready for paint" : ". Press to paint it"); }
