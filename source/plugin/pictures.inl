// pictures.inl: the little pictures of the Library and the names of its things. Both are files beside the lists (Building Kit\Assets), made on this PC from this PC's own game; without them there are empty frames and names of ours
// pictures.pic: "PIC1", how many, then for each (sorted by model): model, where it begins, how long it is; then the pictures themselves (JPEG)
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")
constexpr int kCols = 8, kRows = 6, kCellW = 128, kCellH = 96, kBigW = 536, kBigH = 386; constexpr size_t kCells = kCols * kRows; constexpr int kCardW = 340, kCardH = 255, kCardCols = 3, kCardRows = 4, kSheet = kCardCols * kCardRows, kSheets = 3; constexpr size_t kCards = kSheet * kSheets, kFirstCard = kCells + 1; // the catalog shows bigger ones: twelve on a sheet, three sheets
struct PicAt { uint64_t model, at; uint32_t size, file; }; static_assert(sizeof(PicAt) == 24);
struct { std::mutex lock; std::condition_variable news; std::wstring path[2]; uint64_t stamp[2]{}; std::vector<PicAt> list; bool begun = false; struct Cell { uint64_t model = 0; double used = 0; int state = 0; bool out = false; } cell[kCells + 1 + kCards]; std::vector<uint8_t> sheet[kSheets]; bool sheet_new[kSheets]{}; uint32_t sheet_id[kSheets]{}; std::vector<std::pair<int, uint64_t>> ask; std::vector<uint8_t> small_, big; bool small_new = false, big_new = false; uint32_t small_id = 0, big_id = 0; } Pics; // state: 0 empty, 1 being read, 2 there, 3 there is none. After the small ones comes the big picture, then the cards of the catalog. out: a card is on the graphics card
bool read_pictures(const std::wstring& path, uint32_t file, std::vector<PicAt>& l) // one such file; file: which one, written into each line
{
    FILE* f = _wfopen(path.c_str(), L"rb"); if (!f) return false; char h[4]{}; uint32_t n = 0; bool ok = false;
    if (std::fread(h, 1, 4, f) == 4 && std::memcmp(h, "PIC1", 4) == 0 && std::fread(&n, 4, 1, f) == 1 && n < 400000) { l.resize(n); ok = std::fread(l.data(), sizeof(PicAt), n, f) == n && std::is_sorted(l.begin(), l.end(), [](const PicAt& a, const PicAt& b) { return a.model < b.model; }); } std::fclose(f); if (!ok) l.clear(); for (PicAt& q : l) q.file = file; return ok;
}
std::unordered_set<uint64_t> g_not_shown; // things the game does not show when they stand alone (some grass, weeds and litter, mirrors): photos.pic names them with a photo of no length, and the catalog leaves them out
uint64_t stamp_of(const std::wstring& path) // how long a file is and from when: another one lies there once this is another number
{
    WIN32_FILE_ATTRIBUTE_DATA a{}; if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &a)) return 0; return (static_cast<uint64_t>(a.nFileSizeHigh) << 32 | a.nFileSizeLow) * 0x9E3779B97F4A7C15ull ^ (static_cast<uint64_t>(a.ftLastWriteTime.dwHighDateTime) << 32 | a.ftLastWriteTime.dwLowDateTime);
}
void join_pictures(std::unordered_set<uint64_t>* none) // photos.pic holds real photos out of the game, pictures.pic drawn ones: the photo counts where there is one. The lock is held; none: what photos.pic names without a photo
{
    for (int i = 0; i < 2; ++i) Pics.stamp[i] = stamp_of(Pics.path[i]); Pics.list.clear(); std::vector<PicAt> a, b; read_pictures(Pics.path[0], 0, a); read_pictures(Pics.path[1], 1, b); if (none) for (const PicAt& q : b) if (!q.size) none->insert(q.model); std::erase_if(b, [](const PicAt& q) { return !q.size; });
    std::vector<PicAt>& o = Pics.list; o.reserve(a.size() + b.size()); for (size_t i = 0, k = 0; i < a.size() || k < b.size();) { if (k >= b.size() || (i < a.size() && a[i].model < b[k].model)) o.push_back(a[i++]); else { if (i < a.size() && a[i].model == b[k].model) ++i; o.push_back(b[k++]); } } log("[Sculptor] pictures: %zu, %zu of them photos", o.size(), b.size());
}
void find_pictures(const std::wstring& dir)
{
    std::lock_guard g(Pics.lock); if (Pics.path[0] == dir + L"\\pictures.pic") return; Pics.path[0] = dir + L"\\pictures.pic"; Pics.path[1] = dir + L"\\photos.pic"; g_not_shown.clear(); join_pictures(&g_not_shown);
}
PicAt place_of(uint64_t model, std::wstring& path) // where a picture lies. The lock is held. "Update the Library" may have written new files while the game runs: then the places are read anew
{
    if (stamp_of(Pics.path[0]) != Pics.stamp[0] || stamp_of(Pics.path[1]) != Pics.stamp[1]) join_pictures(nullptr);
    const auto i = std::lower_bound(Pics.list.begin(), Pics.list.end(), model, [](const PicAt& a, uint64_t m) { return a.model < m; }); if (i == Pics.list.end() || i->model != model) return {}; path = Pics.path[i->file & 1]; return *i;
}
void own_names(const std::wstring& path) // what we made ourselves, the stone footbridges and the rock arches, is named in the list of its kind: lines "0x", 16 signs, name. The game's names of those files say nothing
{
    std::string t; if (!read_all(path, t)) return; for (size_t p = 0; p < t.size();) { size_t e = t.find('\n', p); if (e == std::string::npos) e = t.size(); size_t z = e, a = p + 18; if (z > p && t[z - 1] == '\r') --z; if (z > a && t[p] == '0' && t[p + 1] == 'x') { const uint64_t m = std::strtoull(t.substr(p + 2, 16).c_str(), nullptr, 16); while (a < z && t[a] == ' ') ++a; if (a < z && (old_bridge(m) || rock_arch(m))) g_names[m] = t.substr(a, std::min<size_t>(z - a, 80)); } p = e + 1; }
}
void read_names(const std::wstring& path) // lines: model as 16 signs, tab, name
{
    g_names.clear(); std::string t; read_all(path, t); size_t p = 0; while (p < t.size()) { size_t e = t.find('\n', p); if (e == std::string::npos) e = t.size(); size_t z = e; if (z > p && t[z - 1] == '\r') --z; if (z > p + 17 && t[p + 16] == '\t') if (const uint64_t m = std::strtoull(t.substr(p, 16).c_str(), nullptr, 16)) g_names.emplace(m, t.substr(p + 17, std::min<size_t>(z - p - 17, 80))); p = e + 1; } const std::wstring dir = path.substr(0, path.rfind(L'\\') + 1); own_names(dir + L"Roads\\Stone footbridges.txt"); own_names(dir + L"Roads\\Rock arches.txt"); log("[Sculptor] names: %zu", g_names.size());
}
bool unpack_picture(IWICImagingFactory* wic, std::vector<uint8_t>& data, int w, int h, uint8_t* out, int stride)
{
    IWICStream* s = nullptr; IWICBitmapDecoder* d = nullptr; IWICBitmapFrameDecode* f = nullptr; IWICBitmapScaler* z = nullptr; IWICFormatConverter* c = nullptr; bool ok = false;
    if (SUCCEEDED(wic->CreateStream(&s)) && SUCCEEDED(s->InitializeFromMemory(data.data(), static_cast<DWORD>(data.size()))) && SUCCEEDED(wic->CreateDecoderFromStream(s, nullptr, WICDecodeMetadataCacheOnDemand, &d)) && SUCCEEDED(d->GetFrame(0, &f)) && SUCCEEDED(wic->CreateBitmapScaler(&z)) && SUCCEEDED(z->Initialize(f, static_cast<UINT>(w), static_cast<UINT>(h), WICBitmapInterpolationModeFant)) && SUCCEEDED(wic->CreateFormatConverter(&c)) && SUCCEEDED(c->Initialize(z, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)))
        ok = SUCCEEDED(c->CopyPixels(nullptr, static_cast<UINT>(stride), static_cast<UINT>(stride * h), out));
    if (c) c->Release(); if (z) z->Release(); if (f) f->Release(); if (d) d->Release(); if (s) s->Release(); return ok;
}
DWORD WINAPI picture_thread(void*)
{
    if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) return 1; IWICImagingFactory* wic = nullptr; if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic)))) return 1;
    for (;;) {
        std::pair<int, uint64_t> q; PicAt at_{}; std::wstring path; { std::unique_lock g(Pics.lock); Pics.news.wait(g, [] { return !Pics.ask.empty(); }); q = Pics.ask.back(); Pics.ask.pop_back(); at_ = place_of(q.second, path); } // the newest wish first
        const bool big = q.first == static_cast<int>(kCells), card = q.first > static_cast<int>(kCells); const int w = big ? kBigW : card ? kCardW : kCellW, h = big ? kBigH : card ? kCardH : kCellH; std::vector<uint8_t> data, px(static_cast<size_t>(w * h) * 4); bool ok = false;
        if (at_.size && at_.size < 4000000) if (FILE* f = _wfopen(path.c_str(), L"rb")) { data.resize(at_.size); ok = _fseeki64(f, static_cast<int64_t>(at_.at), SEEK_SET) == 0 && std::fread(data.data(), 1, data.size(), f) == data.size(); std::fclose(f); ok = ok && unpack_picture(wic, data, w, h, px.data(), w * 4); }
        std::lock_guard g(Pics.lock); auto& c = Pics.cell[q.first]; if (c.model != q.second) continue; c.state = ok ? 2 : 3; if (!ok) continue;
        if (big) { Pics.big = std::move(px); Pics.big_new = true; } else if (card) { const int n = q.first - static_cast<int>(kFirstCard), at = n % kSheet, cx = at % kCardCols, cy = at / kCardCols; std::vector<uint8_t>& t = Pics.sheet[n / kSheet]; constexpr size_t line = static_cast<size_t>(kCardCols * kCardW) * 4; if (t.empty()) t.resize(line * static_cast<size_t>(kCardRows * kCardH)); for (int r = 0; r < kCardH; ++r) std::memcpy(t.data() + static_cast<size_t>(cy * kCardH + r) * line + static_cast<size_t>(cx * kCardW) * 4, px.data() + static_cast<size_t>(r * kCardW) * 4, kCardW * 4); Pics.sheet_new[n / kSheet] = true; } else { if (Pics.small_.empty()) Pics.small_.resize(static_cast<size_t>(kCols * kCellW * kRows * kCellH) * 4); const int cx = q.first % kCols, cy = q.first / kCols; for (int r = 0; r < kCellH; ++r) std::memcpy(Pics.small_.data() + static_cast<size_t>((cy * kCellH + r) * kCols * kCellW + cx * kCellW) * 4, px.data() + static_cast<size_t>(r * kCellW) * 4, kCellW * 4); Pics.small_new = true; }
    }
}
#include "logo.inl"
void show_logo(const vise_draw_api_v1* d, const Shape& q)
{
    static uint32_t id = 0; static int worn = -1; if (d->size < offsetof(vise_draw_api_v1, destroy_canvas) + sizeof(void*) || !d->create_canvas) return; if (!id) id = d->create_canvas(d->ctx, 64, 64); const int look = std::clamp(q.weight, 0, Dresses - 1); static_assert(std::size(kLogo) == Dresses); // in the colours of the menus
    if (id && worn != look) { worn = look; d->update_canvas(d->ctx, id, reinterpret_cast<const uint8_t*>(kLogo[look]), sizeof kLogo[look], 64 * 4); } if (id) d->draw_canvas(d->ctx, id, q.a, q.b, q.c, q.d, 1, 1, 1, 1);
}
struct { std::mutex lock; std::vector<uint8_t> px; int w = 0, h = 0, cw = 0, ch = 0; bool news = false; uint32_t id = 0; } SeaPic; // the see-through map of the page Water (sea_map() in ui.inl)
void show_sea(const vise_draw_api_v1* d, const Shape& q) // on the overlay's own thread
{
    if (d->size < offsetof(vise_draw_api_v1, destroy_canvas) + sizeof(void*) || !d->create_canvas) return; std::lock_guard g(SeaPic.lock); if (SeaPic.px.empty()) return;
    if (SeaPic.news) { SeaPic.news = false; if (SeaPic.id && (SeaPic.cw != SeaPic.w || SeaPic.ch != SeaPic.h)) { d->destroy_canvas(d->ctx, SeaPic.id); SeaPic.id = 0; } if (!SeaPic.id) { SeaPic.id = d->create_canvas(d->ctx, static_cast<uint32_t>(SeaPic.w), static_cast<uint32_t>(SeaPic.h)); SeaPic.cw = SeaPic.w; SeaPic.ch = SeaPic.h; } if (SeaPic.id) d->update_canvas(d->ctx, SeaPic.id, SeaPic.px.data(), SeaPic.px.size(), static_cast<uint32_t>(SeaPic.w) * 4); }
    if (SeaPic.id) d->draw_canvas(d->ctx, SeaPic.id, q.a, q.b, q.c, q.d, 1, 1, 1, 1);
}
void show_picture(const vise_draw_api_v1* d, const Shape& q) // on the overlay's own thread
{
    if (d->size < offsetof(vise_draw_api_v1, destroy_canvas) + sizeof(void*) || !d->create_canvas) return; const uint64_t m = std::strtoull(q.text.c_str(), nullptr, 16); const bool big = q.c > 160 * std::max(.6f, g_view_h / 1080); std::lock_guard g(Pics.lock); if (Pics.list.empty()) return;
    if (!Pics.begun) { Pics.begun = true; if (const HANDLE t = CreateThread(nullptr, 0, picture_thread, nullptr, 0, nullptr)) CloseHandle(t); }
    int c = -1; if (big) c = static_cast<int>(kCells); else { int old = 0; for (int i = 0; i < static_cast<int>(kCells); ++i) { if (Pics.cell[i].model == m) { c = i; break; } if (Pics.cell[i].used < Pics.cell[old].used) old = i; } if (c < 0) c = old; }
    auto& k = Pics.cell[c]; k.used = now(); static uint64_t shown_big = 0; if (k.model != m) { k.model = m; k.state = 1; std::erase_if(Pics.ask, [&](const auto& a) { return a.first == c; }); Pics.ask.emplace_back(c, m); Pics.news.notify_one(); if (!big) return; }
    if (big) { if (Pics.big_new) { Pics.big_new = false; if (!Pics.big_id) Pics.big_id = d->create_canvas(d->ctx, kBigW, kBigH); if (Pics.big_id) d->update_canvas(d->ctx, Pics.big_id, Pics.big.data(), Pics.big.size(), kBigW * 4); shown_big = k.model; } if (Pics.big_id && shown_big && k.state != 3) d->draw_canvas(d->ctx, Pics.big_id, q.a, q.b, q.c, q.d, 1, 1, 1, 1); return; } // the one before stays until the next is there: no flicker
    if (Pics.small_new) { static double last = 0; if (now() - last > 40) { last = now(); Pics.small_new = false; if (!Pics.small_id) Pics.small_id = d->create_canvas(d->ctx, kCols * kCellW, kRows * kCellH); if (Pics.small_id) d->update_canvas(d->ctx, Pics.small_id, Pics.small_.data(), Pics.small_.size(), kCols * kCellW * 4); } }
    if (k.state != 2 || !Pics.small_id) return; float x0 = q.a, y0 = q.b, x1 = q.a + q.c, y1 = q.b + q.d; if (g_cut_on) { x0 = std::max(x0, g_cut[0]); y0 = std::max(y0, g_cut[1]); x1 = std::min(x1, g_cut[0] + g_cut[2]); y1 = std::min(y1, g_cut[1] + g_cut[3]); } if (x1 <= x0 || y1 <= y0) return; // all small ones are one sheet: only one field of it is let through
    d->push_clip_rect(d->ctx, x0, y0, x1 - x0, y1 - y0); d->draw_canvas(d->ctx, Pics.small_id, q.a - static_cast<float>(c % kCols) * q.c, q.b - static_cast<float>(c / kCols) * q.d, q.c * kCols, q.d * kRows, 1, 1, 1, 1); d->pop_clip_rect(d->ctx);
}
void show_card(const vise_draw_api_v1* d, const Shape& q) // a picture of the catalog, on the overlay's own thread. A sheet goes to the graphics card at most every 30 ms, however many of its pictures are new
{
    if (d->size < offsetof(vise_draw_api_v1, destroy_canvas) + sizeof(void*) || !d->create_canvas) return; const uint64_t m = std::strtoull(q.text.c_str(), nullptr, 16); std::lock_guard g(Pics.lock); if (Pics.list.empty()) return; if (!Pics.begun) { Pics.begun = true; if (const HANDLE t = CreateThread(nullptr, 0, picture_thread, nullptr, 0, nullptr)) CloseHandle(t); }
    int c = -1, old = static_cast<int>(kFirstCard); for (int i = old; i < static_cast<int>(kFirstCard + kCards); ++i) { if (Pics.cell[i].model == m) { c = i; break; } if (Pics.cell[i].used < Pics.cell[old].used) old = i; } if (c < 0) c = old; auto& k = Pics.cell[c]; k.used = now(); if (k.model != m) { k.model = m; k.state = 1; k.out = false; std::erase_if(Pics.ask, [&](const auto& a) { return a.first == c; }); if (q.c > 0) Pics.ask.emplace_back(c, m); else Pics.ask.emplace(Pics.ask.begin(), c, m); /* one of the next page comes after all that are looked at */ Pics.news.notify_one(); return; }
    const int n = (c - static_cast<int>(kFirstCard)) / kSheet, at = (c - static_cast<int>(kFirstCard)) % kSheet; if (Pics.sheet_new[n]) { static double last[kSheets]{}; if (now() - last[n] > 30) { last[n] = now(); Pics.sheet_new[n] = false; if (!Pics.sheet_id[n]) Pics.sheet_id[n] = d->create_canvas(d->ctx, kCardCols * kCardW, kCardRows * kCardH); if (Pics.sheet_id[n]) { d->update_canvas(d->ctx, Pics.sheet_id[n], Pics.sheet[n].data(), Pics.sheet[n].size(), kCardCols * kCardW * 4); for (int i = 0; i < kSheet; ++i) { auto& o = Pics.cell[kFirstCard + static_cast<size_t>(n * kSheet + i)]; if (o.state == 2) o.out = true; } } } }
    if (!k.out || !Pics.sheet_id[n]) return; float x0 = q.a, y0 = q.b, x1 = q.a + q.c, y1 = q.b + q.d; if (g_cut_on) { x0 = std::max(x0, g_cut[0]); y0 = std::max(y0, g_cut[1]); x1 = std::min(x1, g_cut[0] + g_cut[2]); y1 = std::min(y1, g_cut[1] + g_cut[3]); } if (x1 <= x0 || y1 <= y0) return; const float kx = q.c / (kCardW - 2), ky = q.d / (kCardH - 2); // its outermost dots stay hidden: nothing of the neighbor shows at the edge
    d->push_clip_rect(d->ctx, x0, y0, x1 - x0, y1 - y0); d->draw_canvas(d->ctx, Pics.sheet_id[n], q.a - static_cast<float>(at % kCardCols * kCardW + 1) * kx, q.b - static_cast<float>(at / kCardCols * kCardH + 1) * ky, static_cast<float>(kCardCols * kCardW) * kx, static_cast<float>(kCardRows * kCardH) * ky, 1, 1, 1, 1); d->pop_clip_rect(d->ctx);
}
