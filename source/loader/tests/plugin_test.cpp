// Runs the plugin's own functions against a made-up game: tables of functions, a pack with files, loose files. Needs no game.
#include "../plugin/atlasvi_loader.cpp"
#include <tlhelp32.h>
#include <iterator>

#include <string>

static int failed = 0;
#define CHECK(x) ((x) ? (void)0 : (void)(++failed, std::printf("FAILED line %d: %s\n", __LINE__, #x)))

struct File { uint32_t kind; uint64_t number; const char* name; };
static const File files[] = {{0x49, 0x93359518368b8708, ""}, {0x49, 0x1111111111111111, ""}, {0x06, 0x93359518368b8708, ""}, {0x06, 0x2222222222222222, ""}, {0x05, 0x93359518368b8708, ""}, {0xFF, 1, ""}};
static const char* const loose[] = {"hash_93359518368b8708.zmap", "HASH_93359518368B8708.zbn", "tw10_01_hd_1_2_3.zmap", "hash_93359518368b870.zmap", "hash_93359518368b87080.zmap", "hash_93359518368b8708", "hash_93359518368b8708x.zmap", "hash_0000000000000000.zmap", "",
    "hash_93359518368b8708_f131914b.zmt", "HASH_93359518368B8708_F131914B", "hash_93359518368b8708_f131914.zmt", "hash_93359518368b8708_f131914b0.zmt", "hash_93359518368b8708_00000000.zmt", "hash_93359518368b8708x.zmt"};
static uint32_t fake_kind(void*, uint32_t h) { return files[h & 0xFFFF].kind; }
static uint64_t fake_number(void*, uint32_t h) { return files[h & 0xFFFF].number; }
static uint64_t fake_loose_number(void*, uint32_t) { return 0xABCDEF; }
static uint32_t fake_loose_short(void*, uint32_t) { return 0x5A5A; }
static const char* fake_loose_name(void*, uint32_t h, char* t, uint32_t size, uint32_t) { strcpy_s(t, size, loose[h & 0xFFFF]); return t; } // like the game: the low 16 bits of a file's number

static SolidRow pack_rows[] = {{{0, 1, 2}, {3, 4, 5}, 1}, {{0, 1, 2}, {3, 4, 5}, 1}, {{0, 1, 2}, {3, 4, 5}, 1}, {{10, 11, 12}, {13, 14, 15}, 77}, {{0, 1, 2}, {3, 4, 5}, 1}};
static const void* fake_row(void*, uint64_t, uint32_t h) { return (h & 0xFFFF) < 5 ? &pack_rows[h & 0xFFFF] : nullptr; }
// the game's side of the pictures: what it was told, and its table of where every file is
struct Told { uint32_t file, handle; void* reader; };
static std::vector<Told> told;
static void fake_note(uint32_t file, uint32_t handle, void* reader) { told.push_back({file, handle, reader}); }
static uint32_t places[64];
static uint32_t* fake_where(uint32_t* out, uint32_t file) { *out = places[file & 63]; return out; }
static uint32_t fake_loose_kind(void*, uint32_t h) { return (h & 0xFFFF) == 1 ? 0x06 : 0x05; }
// the game's map: which names have a file, and what a square does when it is told its name or wanted
static std::vector<uint64_t> signed_in;
static bool fake_square_name(void* square, uint64_t name)
{
    auto* const q = static_cast<Square*>(square);
    const auto at = std::find(signed_in.begin(), signed_in.end(), name);
    q->file = 5u << 22 | (at == signed_in.end() ? kNoFile : static_cast<uint32_t>(at - signed_in.begin()));
    q->more[0] = 0; // wiped
    return at != signed_in.end();
}
static uint64_t fake_square_want(void* square, bool want, uint32_t who)
{
    auto* const q = static_cast<Square*>(square);
    if (want && (q->file & kNoFile) != kNoFile)
        q->more[0] += who;
    return 0x1122334455667788;
}
// does what the game does when a square asks for its file: nothing while it is here, "not yet" while it is still being read, and the places of the layers only when it knows none
static const std::vector<uint32_t>* square_file = nullptr; // the names of the layers in the file that is in memory; none: still being read
static uint64_t fake_square_come(void* square, const void* layers)
{
    auto* const q = static_cast<Square*>(square);
    const auto& want = *static_cast<const std::vector<uint32_t>*>(layers);
    if (q->here)
        return 0;
    if (!square_file)
        return 1;
    q->models = reinterpret_cast<uintptr_t>(square_file);
    if (!q->known) {
        q->known = static_cast<uint32_t>(square_file->size());
        for (size_t i = 0; i < want.size(); ++i) {
            const auto at = std::find(square_file->begin(), square_file->end(), want[i]);
            q->place[i] = at == square_file->end() ? -1 : static_cast<int32_t>(at - square_file->begin());
        }
    }
    q->here = 1;
    return 0;
}
static void VISE_CALL no_log(void*, vise_log_level_t, vise_str_view_t) {}
static vise_host_api_v1 quiet{};

std::wstring g_last_file, g_last_open;
HANDLE WINAPI fake_create_file(LPCWSTR path, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE)
{
    g_last_file = path;
    return g_last_file.find(L"missing") != std::wstring::npos ? INVALID_HANDLE_VALUE : reinterpret_cast<HANDLE>(uintptr_t{0x77});
}
HRESULT fake_open(void*, const wchar_t* path, const GUID*, void** out)
{
    g_last_open = path;
    *out = &g_last_open;
    return g_last_open.find(L"missing") != std::wstring::npos ? E_FAIL : S_OK;
}

void own_pictures()
{
    g_own.push_back({L"ttdb_terrain_0_7.ttpf", L"C:\\Ours\\ttdb_terrain_0_7.ttpf"});
    g_own.push_back({L"gone.ttpf", L"C:\\Ours\\missing.ttpf"});
    CHECK(own_path(nullptr) == nullptr && own_path(L"") == nullptr && own_path(L"E:\\data\\ttdb\\terrain\\") == nullptr);
    CHECK(own_path(L"E:\\data\\ttdb\\terrain\\TTDB_Terrain_0_7.ttpf") == g_own[0].path && own_path(L"data/ttdb/terrain/ttdb_terrain_0_7.ttpf") == g_own[0].path);
    CHECK(own_path(L"ttdb_terrain_0_7.ttpf") == g_own[0].path && own_path(L"E:\\ttdb_terrain_0_7.ttpf.bak") == nullptr && own_path(L"E:\\xttdb_terrain_0_7.ttpf") == nullptr);
    CHECK(own_path(L"c:\\ours\\TTDB_terrain_0_7.ttpf") == nullptr); // ours already
    g_create_file = &fake_create_file;
    g_open = &fake_open;
    CHECK(on_create_file(L"E:\\ttdb_terrain_0_7.ttpf", GENERIC_READ, 1, nullptr, OPEN_EXISTING, 0, nullptr) == reinterpret_cast<HANDLE>(uintptr_t{0x77}) && g_last_file == g_own[0].path);
    CHECK(on_create_file(L"E:\\ttdb_terrain_1_7.ttpf", GENERIC_READ, 1, nullptr, OPEN_EXISTING, 0, nullptr) != INVALID_HANDLE_VALUE && g_last_file == L"E:\\ttdb_terrain_1_7.ttpf");
    CHECK(on_create_file(L"E:\\ttdb_terrain_0_7.ttpf", GENERIC_WRITE, 1, nullptr, OPEN_EXISTING, 0, nullptr) != INVALID_HANDLE_VALUE && g_last_file == L"E:\\ttdb_terrain_0_7.ttpf"); // never for writing
    CHECK(on_create_file(L"E:\\gone.ttpf", GENERIC_READ, 1, nullptr, OPEN_EXISTING, 0, nullptr) != INVALID_HANDLE_VALUE && g_last_file == L"E:\\gone.ttpf"); // ours is missing: the game's own
    CHECK(g_own_files == 1);
    void* out = nullptr;
    CHECK(on_open(nullptr, L"E:\\data\\ttdb_terrain_0_7.ttpf", nullptr, &out) == S_OK && g_last_open == g_own[0].path && out);
    CHECK(on_open(nullptr, L"E:\\gone.ttpf", nullptr, &out) == S_OK && g_last_open == L"E:\\gone.ttpf" && g_own_streams == 1);
    void* slot = reinterpret_cast<void*>(&fake_open);
    CHECK(swap_slot(&slot, &out) == reinterpret_cast<void*>(&fake_open) && slot == &out);
    void* empty = nullptr;
    CHECK(swap_slot(&empty, &out) == nullptr && swap_slot(nullptr, &out) == nullptr && factory_of(&empty) == nullptr);
    g_own.clear();
}

// A little game for the live exchange: two lists (0 near, 1 far) on one type list, models 0 and 1 in them, a solid; whatever nothing holds leaves memory when asked to.
namespace swap_test {
using G = atlasvi::SwapGame;
struct Thing { uint32_t kind; uint64_t number; uint32_t brief; std::vector<uint32_t> holds; bool in = true, stuck = false, far_ = false, drawn = false; /* far trees: drawn as soon as no near list is there */ int late = 0, off = 0, stamp = 0; bool seen = true; /* a list: for how many pictures it stays on the stage when it is wanted no more; since how many nobody wants it; the game's stamp "used until", which it gets anew in every picture as long as anybody sees it, but only when it is off the stage */ float reach = 1e4f; uint32_t raw = 1; float middle[3]{}; uint32_t size[3]{}; };
uint32_t left = 1000; uint32_t room_left() { return left; }
std::vector<Thing> all; uint32_t raws = 100; bool refuse = false, drawing = false, by_the_book = false /* the game's own rule: what is stamped does not go */, stopped = false; /* a list went while the helpers still drew: the game stops */ int loads = 0, slow = 0; /* pictures for which they take too long */
bool held(uint32_t i) { for (const Thing& t : all) if (t.in) for (const uint32_t h : t.holds) if (h == i) return true; return false; }
uint32_t slot(uint32_t kind, uint64_t number, uint32_t) { for (uint32_t i = 0; i < all.size(); ++i) if (all[i].kind == kind && all[i].number == number) return i; return G::kNone; }
uint32_t announce(const char* path) { return refuse || !std::strstr(path, "C:\\new\\") ? G::kNone : ++raws; }
bool in_memory(uint32_t, uint32_t s) { return all[s].in; }
bool on_stage(uint32_t, uint32_t s) { return all[s].reach > 0 || all[s].off < all[s].late; }
float reach(uint32_t, uint32_t s, const float* set) { const float was = all[s].reach; if (set) all[s].reach = *set; return was; }
atlasvi::Leavers leavers; uint32_t moment_of(uint32_t kind) { return kind == 0x49 ? 7u : kind == 0x4A ? 6u : kind == 6 ? 14u : 0u; } // as the game has them
void drop(uint32_t kind, uint32_t s) { leavers.add(moment_of(kind), kind, s); }
bool used(uint32_t kind, uint32_t s) { return !all[s].in || all[s].stuck || held(s) || ((kind != 0x49 || by_the_book) && (all[s].drawn || all[s].stamp > 0)); }
bool wanted(uint32_t kind, uint32_t s) { return kind == 0x49 ? on_stage(kind, s) : kind == 6 && all[s].reach > 0; }
bool take(uint32_t kind, uint32_t s) { if (all[s].in && !used(kind, s)) { all[s].in = false; stopped |= drawing; } return !all[s].in; }
bool quiet() { if (slow > 0) return --slow, false; drawing = false; return true; } // the wait
constexpr atlasvi::LeaverGame leaver_game{&used, &wanted, &take, &quiet};
bool put(uint32_t, uint32_t s, uint32_t raw) { all[s].raw = raw; return true; }
void box(uint32_t, uint32_t s, const float* m, const uint32_t* n) { std::copy_n(m, 3, all[s].middle); std::copy_n(n, 3, all[s].size); }
int users(uint32_t, uint32_t which, uint32_t* out, int room) { int n = 0; for (uint32_t i = 0; i < all.size() && n < room; ++i) if (all[i].kind == 0x49 && all[i].in && std::find(all[i].holds.begin(), all[i].holds.end(), which) != all[i].holds.end()) out[n++] = i; return n; }
bool full = false, blind = false; int painted = 0, listed = 0; std::string beach_file;
uint32_t sign(uint32_t kind, uint32_t raw) { if (full) return G::kNone; Thing t{kind, 0, 0, {}}; t.in = false; t.raw = raw; all.push_back(t); return static_cast<uint32_t>(all.size() - 1); }
bool paint(uint32_t kind, uint32_t s, const char* path) { CHECK(kind == 5 && all[s].in && std::strstr(path, "C:\\new\\")); if (blind) return false; ++painted; return true; }
bool beach(const char* path) { beach_file = path; return !blind; }
void squares() { ++listed; }
std::string copying; bool copies(atlasvi::Copies what, const uint32_t* s, size_t n) // b: brought, ? asked, (the numbers) copied again, o: over
{
    using atlasvi::Copies; if (what == Copies::bring) copying += 'b'; else if (what == Copies::over) copying += 'o';
    else if (what == Copies::again) { copying += '('; for (size_t i = 0; i < n; ++i) { CHECK(all[s[i]].kind == 5); copying += std::to_string(s[i]); } copying += ')'; }
    else { copying += '?'; for (size_t i = 0; i < n; ++i) if (!all[s[i]].in) return false; }
    return true;
}
int spare = 0; bool time_left() { return spare > 0 && spare-- > 0; }
constexpr G game{&slot, &announce, &in_memory, &on_stage, &reach, &drop, &put, &box, &users, &room_left, &sign, &paint, &beach, &squares, &time_left, &copies};
void live() { drawing = true; for (Thing& t : all) if (t.kind == 0x49) { if (t.reach > 0) t.off = t.stamp = 0; else if (++t.off > std::max(1, t.late) && t.in && t.seen) t.stamp = 3; /* not in its first picture off the stage */ else if (t.stamp) --t.stamp; } for (uint32_t i = 0; i < all.size(); ++i) if (all[i].far_) all[i].drawn = all[i].in && !held(i); for (uint32_t i = 0; i < all.size(); ++i) if ((all[i].kind == 0x49 || all[i].kind == 6) && all[i].reach > 0 && !all[i].in) { all[i].in = true; ++loads; for (const uint32_t h : all[i].holds) all[h].in = true; } } // the game brings what is wanted
void fresh() { all = {{0x4A, 0x10, 1, {}}, {2, 0x20, 2, {}}, {2, 0x21, 3, {}}, {0x49, 0x30, 4, {0, 1}}, {0x49, 0x31, 5, {0, 2}}, {6, 0x40, 6, {}}, {0x49, 0x32, 7, {}}}; raws = 100; refuse = full = blind = by_the_book = false; loads = painted = listed = 0; beach_file.clear(); copying.clear(); }
int run(atlasvi::LiveSwap& s) // frame by frame: the picture is drawn, the game reads the marks and takes models out, our step, then the moments of the solids, the type lists and the lists
{
    for (int i = 1; i < 3000; ++i) { live(); leavers.look(leaver_game); (void)leavers.come(0, leaver_game); const bool done = s.step(game); for (const uint32_t m : {14u, 6u, 7u}) (void)leavers.come(m, leaver_game); if (done) { CHECK(!stopped); stopped = false; return i; } } return 0;
}
}
// VISE's "call a native" as the Loader meets it for a native it has hooked itself: the detour is called from in here, with the call in the game's own form
static int fake_native_calls = 0;
__declspec(noinline) static vise_status_t VISE_CALL fake_invoke_native(void*, uint64_t name, vise_native_ctx_v1* c)
{
    ++fake_native_calls; uint64_t answers[2]{9, 9}; bare::NativeCall call{c->args, answers, static_cast<int32_t>(c->arg_count), 1};
    void (*volatile detour)(bare::NativeCall*) = &bare::on_unseen; // through a pointer, as VISE has it: one place in this function that every such call comes from
    if (name == 0xD9CB15D99D119658) detour(&call);
    c->returns[0] = answers[0]; c->return_count = 1; return VISE_OK;
}

int main()
{
    own_pictures();
    const std::string text = "# a remark\r\nm 93359518368b8708\r\n\r\nb 2222222222222222\nm 93359518368b8708\nx 1111111111111111\nm 111111111111111\nm 11111111111111111\nb 000000000000000G\nm AAAAAAAAAAAAAAAA";
    quiet.log = &no_log;
    auto* p = new Plugin();
    CHECK(parse(text.data(), text.size(), p->placements, p->solids, p->solid_boxes, p->placement_boxes, p->pictured.numbers) == 4);
    CHECK(p->placements.size() == 2 && p->solids.size() == 1);
    CHECK(p->placements[0] == 0x93359518368b8708 && p->placements[1] == 0xAAAAAAAAAAAAAAAA && p->solids[0] == 0x2222222222222222);
    CHECK(parse("", 0, p->placements, p->solids, p->solid_boxes, p->placement_boxes, p->pictured.numbers) == 0);
    CHECK(p->solid_boxes.empty() && p->placement_boxes.empty());
    // new heights
    const std::string boxes = "B 2222222222222222 -3.25 401.5\r\nB 93359518368b8708 1 2\nB 2222222222222222 9 10\nM 1111111111111111 -100 500.5 -13 435.75\n"
                              "B 2222222222222223 5\nB 2222222222222224 6 5\nB 2222222222222225 1 2 3\nB 2222222222222226 a b\nM 1111111111111112 1 2 3\nB 2222222222222227 1 99999\nB 222222222222222 1 2\nB 2222222222222228 1 2x\n";
    CHECK(parse(boxes.data(), boxes.size(), p->placements, p->solids, p->solid_boxes, p->placement_boxes, p->pictured.numbers) == 8);
    CHECK(p->solid_boxes.size() == 2 && p->placement_boxes.size() == 1 && p->placements.size() == 2 && p->solids.size() == 1);
    CHECK(find_box(p->solid_boxes, 0x2222222222222222) && find_box(p->solid_boxes, 0x2222222222222222)->low == -3.25f && find_box(p->solid_boxes, 0x2222222222222222)->high == 401.5f);
    CHECK(!find_box(p->solid_boxes, 0x2222222222222223) && !find_box(p->solid_boxes, 1) && !find_box(p->solid_boxes, ~0ull));
    { // a solid that stands somewhere else now brings its whole box
        std::vector<uint64_t> one, two, three;
        std::vector<SolidBox> sb;
        std::vector<PlacementBox> pb;
        const std::string moved = "Q 3333333333333333 -5100 2060 1.5 -5050 2110 9\nQ 3333333333333334 1 2 3 4 5\nQ 3333333333333335 5 2 3 4 5 6\nB 3333333333333336 1 2\nQ 3333333333333337 1 2 3 4 5 6 7\n";
        CHECK(parse(moved.data(), moved.size(), one, two, sb, pb, three) == 3);
        CHECK(sb.size() == 2 && sb[0].moved && sb[0].whole[0] == -5100.0f && sb[0].whole[4] == 2110.0f && sb[0].low == 1.5f && sb[0].high == 9.0f && !sb[1].moved && sb[1].low == 1.0f);
    }

    g_kind = &fake_kind;
    g_number = &fake_number;
    g_loose_number = &fake_loose_number;
    g_loose_short = &fake_loose_short;
    g_loose_name = &fake_loose_name;
    CHECK(on_kind(nullptr, 0x30000) == 0x49); // before the list is there nothing is left out
    g_plugin = p;
    CHECK(on_kind(nullptr, 0x30000) == 0xFF); // in the list
    CHECK(on_kind(nullptr, 0x30001) == 0x49); // not in the list
    CHECK(on_kind(nullptr, 0x30002) == 0x06); // the same number as a solid is another file
    CHECK(on_kind(nullptr, 0x30003) == 0xFF);
    CHECK(on_kind(nullptr, 0x30004) == 0x05); // another kind is never touched
    CHECK(on_kind(nullptr, 0x30005) == 0xFF); // no kind before, none after
    CHECK(g_left_placements == 1 && g_left_solids == 1 && g_kept_placements == 1 && g_kept_solids == 1);
    p->others = {files[4].number}; // a file of another kind that is on its own list
    CHECK(on_kind(nullptr, 0x30004) == 0xFF && g_left_others == 1 && g_other_kind == 0x05 && on_kind(nullptr, 0x30001) == 0x49 && on_kind(nullptr, 0x30003) == 0xFF);
    p->others.clear();
    CHECK(on_kind(nullptr, 0x30004) == 0x05);
    g_left_solids = 1; g_kept_placements = 1;

    // the row of a solid: ours for the ones in the list, untouched for everything else
    p->host = &quiet;
    g_row = &fake_row;
    const auto* row = static_cast<const SolidRow*>(on_row(nullptr, kSolidBoxes, 0x30003));
    CHECK(row != &pack_rows[3] && row->low[0] == 10 && row->low[1] == 11 && row->low[2] == -3.25f && row->high[0] == 13 && row->high[1] == 14 && row->high[2] == 401.5f && row->kind == 77);
    CHECK(pack_rows[3].low[2] == 12 && pack_rows[3].high[2] == 15);          // the pack's own table stays as it was
    CHECK(on_row(nullptr, kSolidBoxes, 0x30003) == row);                     // asked again: the same place
    CHECK(on_row(nullptr, kSolidBoxes, 0x30001) == &pack_rows[1]);           // not in the list
    CHECK(on_row(nullptr, kSolidBoxes ^ 1, 0x30003) == &pack_rows[3]);       // another table
    CHECK(on_row(nullptr, kSolidBoxes, 0x30005) == nullptr);                 // no row before, none after
    CHECK(g_solid_boxes == 2);
    {
        SolidBox* const box = find_box(p->solid_boxes, 0x2222222222222222);
        const float whole[6] = {-5100, 2060, -3.25f, -5050, 2110, 401.5f};
        std::memcpy(box->whole, whole, sizeof whole);
        box->moved = true;
        const auto* there = static_cast<const SolidRow*>(on_row(nullptr, kSolidBoxes, 0x30003));
        CHECK(there->low[0] == -5100 && there->low[1] == 2060 && there->low[2] == -3.25f && there->high[0] == -5050 && there->high[1] == 2110 && there->high[2] == 401.5f && there->kind == 77);
        CHECK(pack_rows[3].low[0] == 10 && pack_rows[3].high[0] == 13); // the pack's own table stays as it was
        box->moved = false;
        g_solid_boxes = 2;
    }
    // what is known about a placement file
    {
        std::vector<uint64_t> none;
        std::vector<SolidBox> no_solids;
        std::vector<PlacementBox> spots;
        const std::string lines = "P 1111111111111113 -10 -20 -30 10 20 30 -1.5 -2.5 -3.5 1.5 2.5 3.5\nP 1111111111111114 5 0 0 4 1 1 0 0 0 1 1 1\nP 1111111111111115 1 2 3 4\nM 1111111111111111 1 2 3 4\n";
        CHECK(parse(lines.data(), lines.size(), none, none, no_solids, spots, none) == 2);
        CHECK(spots.size() == 2 && !spots[0].moved && spots[1].moved && spots[1].whole[0] == -10 && spots[1].whole[11] == 3.5f);
        const auto fresh = [](uint64_t number) {
            PlaceNote note{};
            note.number = number;
            std::memset(note.unused, 0x5A, sizeof note.unused);
            for (int k = 0; k < 12; ++k)
                note.corner[k / 3][k % 3] = static_cast<float>(100 + k);
            return note;
        };
        PlaceNote lifted = fresh(0x1111111111111111), moved = fresh(0x1111111111111113), other = fresh(0x1111111111111119);
        CHECK(right_place(lifted, spots) && right_place(moved, spots) && !right_place(other, spots));
        const float heights[] = {100, 101, 1, 103, 104, 2, 106, 107, 3, 109, 110, 4}, whole[] = {-10, -20, -30, 10, 20, 30, -1.5f, -2.5f, -3.5f, 1.5f, 2.5f, 3.5f};
        for (int k = 0; k < 12; ++k)
            CHECK(lifted.corner[k / 3][k % 3] == heights[k] && moved.corner[k / 3][k % 3] == whole[k] && other.corner[k / 3][k % 3] == 100 + k);
        for (const PlaceNote* n : {&lifted, &moved, &other})
            for (uint64_t u : n->unused)
                CHECK(u == 0x5A5A5A5A5A5A5A5A);
        // through the hook: the game's own function first, all five things it is given handed on, then ours
        p->placement_boxes = spots;
        static uint64_t handed[4];
        g_note_place = [](void* note, uint64_t number, void* values, const void* row, const void* row_too) -> void* {
            auto* n = static_cast<PlaceNote*>(note);
            n->number = number;
            for (int k = 0; k < 12; ++k)
                n->corner[k / 3][k % 3] = 7;
            handed[0] = number, handed[1] = reinterpret_cast<uint64_t>(values), handed[2] = reinterpret_cast<uint64_t>(row), handed[3] = reinterpret_cast<uint64_t>(row_too);
            return note;
        };
        PlaceNote note{};
        const uint32_t before = g_placement_boxes, seen = g_places;
        CHECK(on_note_place(&note, 0x1111111111111113, reinterpret_cast<void*>(21), reinterpret_cast<void*>(22), reinterpret_cast<void*>(23)) == &note);
        CHECK(handed[0] == 0x1111111111111113 && handed[1] == 21 && handed[2] == 22 && handed[3] == 23 && note.corner[0][0] == -10 && note.corner[3][2] == 3.5f);
        CHECK(on_note_place(&note, 0x1111111111111119, nullptr, nullptr, nullptr) == &note && note.corner[0][0] == 7 && note.corner[3][2] == 7);
        CHECK(g_placement_boxes == before + 1 && g_places == seen + 2);
        // the land of the map: what stands wholly outside of it is never wanted, what is on the list or touches it stays
        {
            OwnMap own_map;
            const std::string border = "K -5000 -3000 3000 6000\nK 5 5 1 9\nK 1 2 3\n";
            std::vector<PlacementBox> no_spots;
            CHECK(parse(border.data(), border.size(), none, none, no_solids, no_spots, none, &own_map) == 2 && own_map.known && own_map.side[0] == -5000 && own_map.side[3] == 6000);
            CHECK(parse(border.data(), border.size(), none, none, no_solids, no_spots, none) == 3); // nobody asks for it
            { // where the squares of the sea lie: whole numbers from -20 to 20, kept when the land's line comes later
                const std::string lines = "W 8\nK -5000 -3000 3000 6000\nW 0.5\nW 21\nW x\nW\n"; std::vector<uint64_t> a1, a2, a3; std::vector<SolidBox> b1; std::vector<PlacementBox> b2; OwnMap own_map;
                CHECK(parse(lines.data(), lines.size(), a1, a2, b1, b2, a3, &own_map) == 4 && own_map.sea == 8 && own_map.known); const std::string back = "W -3\n"; CHECK(parse(back.data(), back.size(), a1, a2, b1, b2, a3, &own_map) == 0 && own_map.sea == -3);
            }
            {
                OwnMap wide;
                const std::string lines = "Z 0.06\nK -5000 -3000 3000 6000\nZ 0.9\nZ 0\nZ x\n";
                CHECK(parse(lines.data(), lines.size(), none, none, no_solids, no_spots, none, &wide) == 3 && wide.known && wide.zoom == 0.06f && own_map.zoom == 0);
                alignas(16) uint8_t code[16];
                std::memcpy(code, kZoomLineIs, sizeof kZoomLineIs);
                float now = 0;
                CHECK(set_zoom(reinterpret_cast<uintptr_t>(code), 0.06f) && std::memcmp(code, kZoomLineIs, 6) == 0);
                std::memcpy(&now, code + 6, sizeof now);
                CHECK(now == 0.06f && !set_zoom(reinterpret_cast<uintptr_t>(code), 0.04f) && !set_zoom(16, 0.04f)); // changed already, or no such place
                float reach = 8192.0f;
                std::memcpy(code, kReachLineIs, sizeof kReachLineIs);
                const auto line = reinterpret_cast<uintptr_t>(code), number = reinterpret_cast<uintptr_t>(&reach);
                CHECK(set_reach(line, number, 0.05f) && reach == 8192.0f); // the game's own number is enough there
                CHECK(set_reach(line, number, 0.025f) && reach > 10750.0f && reach < 10850.0f);
                CHECK(!set_reach(line, number, 0.025f) && !set_reach(16, number, 0.025f) && !set_reach(line, 16, 0.025f)); // changed already, or no such place
                reach = 8192.0f;
                code[0] = 0;
                CHECK(!set_reach(line, number, 0.025f) && reach == 8192.0f);
                std::memcpy(code, kSightLineIs, sizeof kSightLineIs);
                float sees = 0;
                CHECK(set_sight(line, 120000.0f));
                std::memcpy(&sees, code + 4, 4);
                CHECK(sees == 120000.0f && !set_sight(line, 120000.0f) && !set_sight(16, 120000.0f)); // changed already, or no such place
            }
            const auto stands = [](uint64_t number, float x0, float y0, float x1, float y1) {
                PlaceNote n{};
                n.number = number;
                const float c[4][3] = {{x0 - 500, y0 - 500, -500}, {x1 + 500, y1 + 500, 500}, {x0, y0, 0}, {x1, y1, 9}};
                std::memcpy(n.corner, c, sizeof c);
                return n;
            };
            PlaceNote inside = stands(1, -4000, 1000, -3900, 1100), across = stands(2, 50, 50, 4000, 90), east = stands(3, 3001, 50, 4000, 90), north = stands(4, -50, 6001, 40, 9000), empty = stands(5, 9000, 0, 8000, 0);
            CHECK(!far_away(inside, own_map) && !far_away(across, own_map) && far_away(east, own_map) && far_away(north, own_map) && !far_away(empty, own_map) && !far_away(east, OwnMap{}));
            CHECK(east.corner[0][0] == -14000 && east.corner[1][2] == -2999 && east.corner[3][0] == -13999 && inside.corner[2][0] == -4000 && inside.corner[0][0] == -4500);
            p->own_map = own_map;
            PlaceNote seventh{};
            const uint32_t gone = g_outside;
            CHECK(on_note_place(&seventh, 0x1111111111111119, nullptr, nullptr, nullptr) == &seventh && seventh.corner[2][0] == 7 && g_outside == gone); // stands at 7, 7: inside
            p->own_map.side[0] = 50;
            CHECK(on_note_place(&seventh, 0x1111111111111119, nullptr, nullptr, nullptr) == &seventh && seventh.corner[2][0] == -14000 && g_outside == gone + 1);
            CHECK(on_note_place(&seventh, 0x1111111111111113, nullptr, nullptr, nullptr) == &seventh && seventh.corner[2][0] == -1.5f && g_outside == gone + 1); // one of our own places
            p->own_map = {};
        }
        p->placement_boxes.clear();
    }

    for (uint32_t i : {0u, 1u, 5u})
        CHECK(on_loose_number(nullptr, i) == 0x93359518368b8708);
    for (uint32_t i : {2u, 3u, 4u, 6u, 7u, 8u})
        CHECK(on_loose_number(nullptr, i) == 0xABCDEF);
    // with a short number behind the long one
    for (uint32_t i : {9u, 10u}) {
        CHECK(on_loose_number(nullptr, i) == 0x93359518368b8708);
        CHECK(on_loose_short(nullptr, i) == 0xF131914B);
    }
    for (uint32_t i : {11u, 12u, 13u, 14u})
        CHECK(on_loose_number(nullptr, i) == 0xABCDEF);
    for (uint32_t i : {0u, 1u, 2u, 5u, 11u, 12u, 13u, 14u})
        CHECK(on_loose_short(nullptr, i) == 0x5A5A);
    CHECK(g_short == 2);

    // pictures: files with a list of their own
    {
        std::vector<uint64_t> a1, b1, c1;
        std::vector<SolidBox> sb;
        std::vector<PlacementBox> pb;
        std::vector<Pictured::Exact> exact;
        const char* const lines = "V 0000000000000009 000000000000000b 000000000000000c\nV 0000000000000004\nV 0000000000000005 12\nV 0000000000000006 0000000000000000\nT 0000000000000007\nV 0000000000000004 000000000000000d\n";
        CHECK(parse(lines, std::strlen(lines), a1, b1, sb, pb, c1, nullptr, nullptr, nullptr, nullptr, &exact) == 2);
        CHECK(c1.size() == 3 && c1[0] == 4 && c1[1] == 7 && c1[2] == 9 && exact.size() == 2 && exact[0].number == 4 && exact[0].pictures.empty() && exact[1].pictures.size() == 2 && exact[1].pictures[1] == 0xc);
        CHECK(parse(lines, std::strlen(lines), a1, b1, sb, pb, c1) == 5);
        { // long lines: up to 2,047 characters are read since 1.2.2 (255 before); a real road of AtlasVI names 40 pictures in one line
            const auto v_line = [](int pictures, char file) { std::string s = "V 00000000000000a"; s += file; char t[24]; for (int i = 1; i <= pictures; ++i) { std::snprintf(t, sizeof t, " %016x", i); s += t; } return s + "\n"; };
            std::vector<uint64_t> a2, b2, c2; std::vector<SolidBox> sb2; std::vector<PlacementBox> pb2; std::vector<Pictured::Exact> e2;
            const std::string forty = v_line(40, 'a'), most = v_line(119, 'b'), over = v_line(120, 'c');
            CHECK(forty.size() == 699 && parse(forty.data(), forty.size(), a2, b2, sb2, pb2, c2, nullptr, nullptr, nullptr, nullptr, &e2) == 0 && e2.size() == 1 && e2[0].pictures.size() == 40 && e2[0].pictures[39] == 40);
            CHECK(most.size() == 2042 && parse(most.data(), most.size(), a2, b2, sb2, pb2, c2, nullptr, nullptr, nullptr, nullptr, &e2) == 0 && e2.size() == 2 && e2[1].pictures.size() == 119);
            CHECK(over.size() == 2059 && parse(over.data(), over.size(), a2, b2, sb2, pb2, c2, nullptr, nullptr, nullptr, nullptr, &e2) == 1 && e2.size() == 2);
        }
        auto q = std::make_unique<Plugin>();
        q->pictured.numbers = {4, 7, 9};
        q->pictured.exact = exact;
        q->pictured.own = {0x77};
        q->pictured.ready();
        for (uint32_t i = 0; i < 3; ++i)
            q->pictured.remember(100 + i, 0x30000 + i, i);
        CHECK(q->pictured.index_of(102) == 2 && q->pictured.index_of(103) == UINT32_MAX && q->pictured.exact_of(7) == nullptr && q->pictured.exact_of(9)->pictures.size() == 2);
        Plugin* const was = g_plugin.exchange(q.get());
        const Fill fill_was = g_fill;
        const auto where_was = g_where;
        g_where = [](uint32_t* h, uint32_t) -> uint32_t* { *h = 0; return h; };
        g_fill = [](void*, uint32_t, PictureList* l) { l->first[l->count++] = 0x501; l->first[l->count++] = 0x502; };
        const auto ask = [&](uint32_t file, uint64_t* out) {
            uint64_t first[8] = {0x400};
            PictureList list{8, 1, first};
            uint32_t h = 9;
            where_for_pictures(&h, file);
            fill_pictures(nullptr, h, &list);
            std::memcpy(out, list.first, list.count * 8);
            return list.count;
        };
        uint64_t got[16]{};
        CHECK(ask(102, got) == 3 && got[0] == 0x400 && got[1] == 0xb && got[2] == 0xc);  // exactly its own
        CHECK(ask(100, got) == 2 && got[0] == 0x400 && got[1] == 0x77);                   // only those for all
        CHECK(ask(101, got) == 4 && got[1] == 0x501 && got[2] == 0x502 && got[3] == 0x77); // the pack's and those for all
        CHECK(ask(999, got) == 3 && got[2] == 0x502);                                     // not ours
        // files whose copy in the pack lists no pictures
        const Count count_was = g_count;
        static uint32_t listed;
        g_count = [](void*, uint32_t) { return listed; };
        const auto count = [](uint32_t file) { uint32_t h = 9; where_for_pictures(&h, file); return count_pictures(nullptr, h); };
        listed = 0;
        CHECK(count(100) == 1 && count(102) == 1 && count(101) == 1 && count(999) == 0 && g_none == 3);
        t_noting = true;
        CHECK(count_pictures(nullptr, 1) == 1 && g_none == 3);
        t_noting = false;
        listed = 6;
        CHECK(count(100) == 6 && count(999) == 6 && g_none == 3);
        listed = 0;
        q->pictured.own.clear();
        CHECK(count(100) == 0 && count(102) == 1 && count(101) == 0);
        // a copy whose pack is not open: another place stands in, but only for a file with a list of its own
        g_answers = [](uint64_t, uint32_t h) -> uint32_t { return h == 0x70007 ? 0u : 1u; };
        keep_good(0x60001); // closed again: passed over
        keep_good(0x70007);
        keep_good(0x70009); // the same pack
        CHECK(g_good[1] == 0x70007 && g_good[2] == 0);
        uint32_t h = 9;
        where_for_pictures(&h, 102);
        CHECK(h == 0x70007 && g_stood_in == 1 && g_closed == 1);
        where_for_pictures(&h, 101);
        CHECK(h != 0x70007 && g_stood_in == 1 && g_closed == 2);
        g_answers = nullptr;
        for (auto& g : g_good)
            g = 0;
        g_good_next = 0;
        // the map's fog: our box and how far one sees; nothing when the game has not read its settings
        {
            uint8_t fog[0x100]{}, layers[2 * kFogLayer]{};
            uint8_t* const first = layers;
            const uint16_t two = 2;
            std::memcpy(fog + kFogLayers, &first, 8);
            std::memcpy(fog + kFogLayerCount, &two, 2);
            OwnMap mine;
            const float box[4] = {-10000, -8000, 24000, 18000};
            std::copy_n(box, 4, mine.fog);
            mine.seen = 20000;
            CHECK(change_fog(fog, mine) == -1 && layers[7] == 0);
            fog[kFogLoaded] = 1;
            CHECK(change_fog(fog, mine) == 2 && std::memcmp(fog + kFogBox, box, 16) == 0 && std::memcmp(layers + 4, &mine.seen, 4) == 0 && std::memcmp(layers + kFogLayer + 16, &mine.seen, 4) == 0);
            uint32_t rest = 1;
            std::memcpy(&rest, layers + 24, 4);
            CHECK(rest == 0); // the numbers behind them stay
            mine.seen = 0;
            CHECK(change_fog(fog, mine) == 0 && change_fog(nullptr, mine) == -2 && change_fog(fog, OwnMap{}) == -1);
        }
        // the big map's box and smallest zoom: only the menu's own numbers are changed
        {
            alignas(16) uint8_t cam[0x490]{};
            OwnMap mine;
            mine.zoom = 0.02f;
            const float view[4] = {-6544.f, -5520.f, 10640.f, 7568.f};
            std::copy_n(view, 4, mine.view);
            CHECK(!widen_map(cam, mine));
            std::memcpy(cam + 0x2E0, kMenuBox, 8);
            std::memcpy(cam + 0x2F0, kMenuBox + 2, 8);
            std::memcpy(cam + 0x44C, &kMenuLeast, 4);
            std::memcpy(cam + 0x3A4, &kMenuLeast, 4);
            CHECK(widen_map(cam, mine) && std::memcmp(cam + 0x2E0, view, 8) == 0 && std::memcmp(cam + 0x2F0, view + 2, 8) == 0 && std::memcmp(cam + 0x44C, &mine.zoom, 4) == 0 && std::memcmp(cam + 0x3A4, &mine.zoom, 4) == 0);
            CHECK(!widen_map(cam, mine));
        }
        t_ours = false;
        t_exact = nullptr;
        g_none = 0;
        g_count = count_was;
        g_plugin = was;
        g_fill = fill_was;
        g_where = where_was;
        g_asked = 0;
        g_longer = 0;
        g_exact = 0;
    }

    // pictures: the list
    CHECK(parse("T 93359518368b8708\nT 5555555555555555\nT 93359518368b8708\nT 1\nT 5555555555555556 1\n", 78, p->placements, p->solids, p->solid_boxes, p->placement_boxes, p->pictured.numbers) == 2);
    CHECK(p->pictured.numbers.size() == 2 && p->pictured.find(0x93359518368b8708) == 1 && p->pictured.find(0x5555555555555555) == 0 && p->pictured.find(7) == SIZE_MAX);
    {
        std::vector<uint64_t> a, b, c, own;
        std::vector<SolidBox> sb;
        std::vector<PlacementBox> pb;
        const char* const lines = "U 0000000000000007\nU 00000000000000aa\nU 0000000000000007\nU 0000000000000000\nU 12\n";
        CHECK(parse(lines, std::strlen(lines), a, b, sb, pb, c, nullptr, &own) == 2 && own.size() == 2 && own[0] == 7 && own[1] == 0xaa && a.empty() && b.empty() && c.empty());
        CHECK(parse(lines, std::strlen(lines), a, b, sb, pb, c) == 5);
        uint64_t first[3] = {5, 0xaa, 9}, room[8]{};
        PictureList list{3, 3, first};
        CHECK(!add_pictures(&list, own, room, 4) && list.first == first && list.count == 3);
        CHECK(add_pictures(&list, own, room, 8) && list.first == room && list.count == 4 && room[0] == 5 && room[1] == 0xaa && room[2] == 9 && room[3] == 7);
        CHECK(!add_pictures(&list, {}, room, 8) && !add_pictures(nullptr, own, room, 8));
        // a call that does not start on a border of eight bytes, and one that cannot be changed in one go
        auto* const page = static_cast<uint8_t*>(VirtualAlloc(nullptr, 4096, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE));
        CHECK(page != nullptr);
        for (int i = 0; i < 64; ++i)
            page[i] = 0x90;
        const uint64_t base = reinterpret_cast<uintptr_t>(page);
        for (const uint32_t o : {18u, 29u}) {
            const int32_t way = static_cast<int32_t>(2048 - (o + 5));
            page[o] = 0xE8;
            std::memcpy(page + o + 1, &way, 4);
        }
        CHECK(!redirect(base + 18, base + 2047, page) && redirect(base + 18, base + 2048, page + 3000));
        int32_t way = 0;
        std::memcpy(&way, page + 19, 4);
        const uint8_t* const jump = page + 23 + way;
        uint64_t to = 0;
        std::memcpy(&to, jump + 6, 8);
        CHECK(page[17] == 0x90 && page[18] == 0xE8 && page[23] == 0x90 && jump[0] == 0xFF && jump[1] == 0x25 && to == base + 3000);
        CHECK(!redirect(base + 29, base + 2048, page + 3000));
    }
    p->pictured.ready();
    CHECK(p->pictured.mask == 63);
    g_note = &fake_note;
    g_where = &fake_where;
    g_loose_kind = &fake_loose_kind;
    static uint64_t loose_reader = 0x1000000000 + kLooseTable, other_reader = 0x1000000000 + kPackTable;
    p->base = 0x1000000000;
    char pack = 0;
    on_note(0x7000005, 0, &loose_reader); // the pack was not passed yet: as before
    CHECK(told.size() == 1 && told[0].handle == 0 && told[0].reader == &loose_reader);
    CHECK(on_kind(&pack, 0x30004) == 0x05);                    // the pack's own copy goes by
    CHECK(on_kind(&pack, 0x30002) == 0x06);                    // a solid of the same number does not count
    on_note(0xA7000005, 0, &loose_reader);                     // loose file 0 carries that number and is of the same kind
    CHECK(told.size() == 2 && told[1].file == 0xA7000005 && told[1].handle == 0x30004 && told[1].reader == &pack);
    on_note(0x7000006, 1, &loose_reader);                      // the same number, another kind
    CHECK(told.size() == 3 && told[2].handle == 1 && told[2].reader == &loose_reader);
    on_note(0x7000007, 2, &loose_reader);                      // a loose file that is not in the list
    CHECK(told.size() == 4 && told[3].handle == 2);
    on_note(0x7000008, 0x30004, &pack);                        // a file in a pack
    CHECK(told.size() == 5 && told[4].handle == 0x30004 && told[4].reader == &pack);
    on_note(0x7000009, 0, &other_reader);                      // another reader
    CHECK(told.size() == 6 && told[5].reader == &other_reader);
    CHECK(g_noted == 1);
    uint32_t where = 9;
    places[5] = 0;       // loose file 0
    places[6] = 1;       // another loose file
    places[7] = 0x50007; // in a pack
    CHECK(where_for_pictures(&where, 0x7000005) == &where && where == 0x30004);
    CHECK(where_for_pictures(&where, 0xF7000005) == &where && where == 0x30004); // the top four bits are not part of the number
    CHECK(where_for_pictures(&where, 0x7000006) == &where && where == 1);
    CHECK(where_for_pictures(&where, 0x7000007) == &where && where == 0x50007);
    places[5] = 0x50009; // it moved into a pack: that counts
    CHECK(where_for_pictures(&where, 0x7000005) == &where && where == 0x50009);
    CHECK(g_asked == 2);
    { // a loose file of a further set (more_files.inl) is a loose file of ours as well
        static uint64_t further_reader = 0x77; // its table is a copy of its own, not the game's
        more::g_sets[0] = {reinterpret_cast<uint8_t*>(&further_reader), 12004, 0};
        more::g_set_count = 1;
        const size_t before = told.size();
        const uint32_t noted = g_noted, asked = g_asked;
        on_note(0xA700000A, 12004u << 16 | 0, &further_reader); // file 0 of that set carries the number and is of the same kind: the pack's copy stands in for it
        CHECK(told.size() == before + 1 && told.back().file == 0xA700000A && told.back().handle == 0x30004 && told.back().reader == &pack && g_noted == noted + 1);
        on_note(0x700000B, 12003u << 16 | 0, &other_reader);    // neither the game's loose reader nor one of ours: as it comes
        CHECK(told.size() == before + 2 && told.back().handle == 12003u << 16 && told.back().reader == &other_reader && g_noted == noted + 1);
        places[10] = 12004u << 16 | 0;
        CHECK(where_for_pictures(&where, 0x700000A) == &where && where == 0x30004 && g_asked == asked + 1);
        places[10] = 12003u << 16 | 0; // a set that is not ours
        CHECK(where_for_pictures(&where, 0x700000A) == &where && where == 12003u << 16 && g_asked == asked + 1);
        more::g_set_count = 0;
        places[10] = 12004u << 16 | 0; // and without the set nothing of it is left
        CHECK(where_for_pictures(&where, 0x700000A) == &where && where == 12004u << 16);
    }
    { // many files: every one is found again, no other one is
        Pictured many;
        for (uint64_t i = 1; i <= 5000; ++i)
            many.numbers.push_back(i);
        many.ready();
        for (uint32_t i = 0; i < 5000; ++i)
            many.remember(i * 977 + 3, i + 0x10000);
        bool right = true;
        for (uint32_t i = 0; i < 5000; ++i)
            right = right && many.handle_of(i * 977 + 3) == i + 0x10000 && many.handle_of(i * 977 + 4) == 0;
        CHECK(right);
        many.remember(3, 0x20001);
        CHECK(many.handle_of(3) == 0x20001);
    }

    // a call in write-protected code goes to our function afterwards, and only if it went where it should
    {
        auto* const code = static_cast<uint8_t*>(VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        std::memset(code, 0xCC, 4096);
        // 0x10: sub rsp, 0x28 at 0x0C, the call at 0x10, add rsp, 0x28, ret; the function it calls at 0x100: mov dword [rcx], 77; ret
        const uint8_t before[4] = {0x48, 0x83, 0xEC, 0x28}, after[5] = {0x48, 0x83, 0xC4, 0x28, 0xC3}, called[7] = {0xC7, 0x01, 77, 0, 0, 0, 0xC3};
        std::memcpy(code + 0x0C, before, 4);
        code[0x10] = 0xE8;
        const int32_t way = 0x100 - 0x15;
        std::memcpy(code + 0x11, &way, 4);
        std::memcpy(code + 0x15, after, 5);
        std::memcpy(code + 0x100, called, 7);
        DWORD was = 0;
        VirtualProtect(code, 4096, PAGE_EXECUTE_READ, &was);
        const auto run = reinterpret_cast<void (*)(uint32_t*, uint32_t)>(code + 0x0C);
        const auto base = reinterpret_cast<uintptr_t>(code);
        uint32_t got = 0;
        run(&got, 0x7000005);
        CHECK(got == 77);
        CHECK(!redirect(base + 0x10, base + 0x108, reinterpret_cast<void*>(&where_for_pictures))); // it goes elsewhere
        CHECK(!redirect(base + 0x18, base + 0x100, reinterpret_cast<void*>(&where_for_pictures))); // no call there
        CHECK(!redirect(16, 1, nullptr));
        run(&got, 0x7000005);
        CHECK(got == 77);
        places[5] = 0;
        CHECK(redirect(base + 0x10, base + 0x100, reinterpret_cast<void*>(&where_for_pictures)));
        run(&got, 0x7000005);
        CHECK(got == 0x30004);
        CHECK(code[0x15] == 0x48 && code[0x16] == 0x83 && code[0x17] == 0xC4 && code[0x0F] == 0x28);
        MEMORY_BASIC_INFORMATION m{};
        VirtualQuery(code, &m, sizeof m);
        CHECK(m.Protect == PAGE_EXECUTE_READ);
    }

    // a slot in write-protected memory, as the game's tables are
    auto** page = static_cast<void**>(VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    page[3] = reinterpret_cast<void*>(&fake_kind);
    page[4] = reinterpret_cast<void*>(&fake_number);
    DWORD old = 0;
    VirtualProtect(page, 4096, PAGE_READONLY, &old);
    const auto slot = [page](int i) { return reinterpret_cast<uintptr_t>(page + i); };
    CHECK(!put(slot(4), reinterpret_cast<uintptr_t>(&fake_kind), reinterpret_cast<void*>(&on_kind))); // another function there: left alone
    CHECK(page[4] == reinterpret_cast<void*>(&fake_number));
    CHECK(put(slot(3), reinterpret_cast<uintptr_t>(&fake_kind), reinterpret_cast<void*>(&on_kind)));
    CHECK(page[3] == reinterpret_cast<void*>(&on_kind));
    CHECK(!put(16, 1, nullptr)); // a wrong address does not take the game down
    MEMORY_BASIC_INFORMATION m{};
    VirtualQuery(page, &m, sizeof m);
    CHECK(m.Protect == PAGE_READONLY);
    // more room for open loose files
    {
        auto* const r = new LooseReader();
        const auto fresh = [r] { r->room = r->room_too = kRoom; r->open = r->first; for (auto& f : r->first) f = {-1, 0, 0, nullptr}; };
        fresh();
        CHECK(more_room(r, [](size_t bytes) { return ::operator new(bytes); }));
        CHECK(r->room == 4096 && r->room_too == 4096 && r->open != r->first);
        uint32_t free_places = 0;
        for (uint32_t i = 0; i < r->room; ++i)
            free_places += r->open[i].handle == -1 && r->open[i].device == nullptr;
        CHECK(free_places == 4096);
        CHECK(!more_room(r, [](size_t bytes) { return ::operator new(bytes); })); // only once
        ::operator delete(r->open);
        fresh();
        r->first[7].handle = 12;
        CHECK(!more_room(r, [](size_t bytes) { return ::operator new(bytes); }) && r->open == r->first && r->room == 400); // something is open already
        fresh();
        CHECK(!more_room(r, [](size_t) -> void* { return nullptr; }) && r->open == r->first && r->room == 400); // no memory
        CHECK(!more_room(nullptr, nullptr));
        delete r;
    }
    // a square of the map looks up where its layers stand each time its file comes: another map in the running game brings a file with fewer layers
    {
        const std::vector<uint32_t> layers{10, 20, 30, 40, 50}, old_map{10, 20, 30, 40, 50}, new_map{10, 20, 40, 50}, more{5, 10, 20, 30, 40, 50}, none{};
        const auto right = [&](const Square& q, const std::vector<uint32_t>& f) { // every layer the file has is found, and no place lies beyond its end
            for (size_t i = 0; i < layers.size(); ++i) {
                const bool there = std::find(f.begin(), f.end(), layers[i]) != f.end();
                if (there ? q.place[i] < 0 || q.place[i] >= static_cast<int32_t>(f.size()) || f[q.place[i]] != layers[i] : q.place[i] != -1)
                    return false;
            }
            return true;
        };
        for (const bool cure : {false, true}) {
            g_square_come = &fake_square_come;
            const SquareCome come = cure ? &on_square_come : &fake_square_come;
            Square q{};
            square_file = nullptr;
            CHECK(come(&q, &layers) == 1 && !q.here); // still being read
            square_file = &old_map;
            CHECK(come(&q, &layers) == 0 && q.here && q.known == 5 && right(q, old_map));
            square_file = &new_map; // exchanged while the old one is still in use: it stays as it is until the square lets go of it
            CHECK(come(&q, &layers) == 0 && q.known == 5 && q.models == reinterpret_cast<uintptr_t>(&old_map) && right(q, old_map));
            q.here = 0; // let go, and wanted again
            square_file = nullptr;
            CHECK(come(&q, &layers) == 1);
            square_file = &new_map;
            CHECK(come(&q, &layers) == 0 && q.here && q.models == reinterpret_cast<uintptr_t>(&new_map));
            CHECK(right(q, new_map) == cure); // the game alone keeps the old places: the last one lies beyond the end of the new list
            CHECK(cure || q.place[4] == 4);
            for (const auto* f : {&more, &old_map, &none, &new_map}) {
                q.here = 0;
                square_file = f;
                CHECK(come(&q, &layers) == 0 && (!cure || right(q, *f)));
            }
        }
    }
    // a square of the map that found no file looks again when it is wanted
    {
        g_square_name = &fake_square_name;
        g_square_want = &fake_square_want;
        signed_in = {11, 12};
        std::vector<Square> map(3000);
        for (size_t i = 0; i < map.size(); ++i)
            CHECK(on_square_name(&map[i], i + 11) == (i < 2));
        CHECK(g_squares_empty == 2998 && p->squares.used == 2998);
        CHECK(on_square_want(&map[0], true, 7) == 0x1122334455667788 && map[0].more[0] == 7); // it had its file: nothing changes
        CHECK(on_square_want(&map[2], true, 7) == 0x1122334455667788 && map[2].more[0] == 0 && (map[2].file & kNoFile) == kNoFile);
        signed_in.push_back(13); // now the file is there
        signed_in.push_back(3010);
        CHECK((map[2].file & kNoFile) == kNoFile);
        on_square_want(&map[2], false, 7); // not wanted: it does not look
        CHECK((map[2].file & kNoFile) == kNoFile && g_squares_found == 0);
        map[2].more[1] = 99;
        on_square_want(&map[2], true, 7);
        CHECK((map[2].file & kNoFile) == 2 && map[2].file >> 22 == 5 && map[2].more[0] == 7 && map[2].more[1] == 99 && g_squares_found == 1);
        on_square_want(&map[2], true, 7); // who wants it is not wiped
        CHECK(map[2].more[0] == 14 && g_squares_found == 1);
        on_square_want(&map[2999], true, 3);
        CHECK((map[2999].file & kNoFile) == 3 && map[2999].more[0] == 3 && g_squares_found == 2);
        for (size_t i = 3; i < 2999; ++i)
            on_square_want(&map[i], true, 1);
        CHECK(g_squares_found == 2 && (map[1500].file & kNoFile) == kNoFile);
        // the map is made anew: the same places with other names
        CHECK(on_square_name(&map[5], 12) && p->squares.name_of(&map[5]) == 0);
        CHECK(!on_square_name(&map[2], 77777) && p->squares.name_of(&map[2]) == 77777);
        CHECK(p->squares.name_of(&map) == 0 && p->squares.used == 2998);
        // more than it has room for: the rest stays as the game made it
        for (uint32_t i = 0; i < 100000; ++i)
            p->squares.remember(reinterpret_cast<const void*>(static_cast<uintptr_t>(0x700000000 + i * 0x60)), i + 1);
        CHECK(p->squares.used == Squares::kPlaces / 2 && p->squares.name_of(&map[4]) == 15);
    }
    // held numbers: the game's own value is told once, and written over whenever the game has another one
    {
        std::vector<uint64_t> a, b, c;
        std::vector<SolidBox> sb;
        std::vector<PlacementBox> pb;
        std::vector<Held> held;
        const char* const lines = "F 9164fc8 0\nF 6b16474 2.5\nF 9164fc9 0\nF 1000 1\nF abce398 1\nF 9164fc8\nF 9164fc8 x\nF zz 1\nF 123456789 1\nF 9164fc8 1 2\nF -9164fc8 1\n";
        CHECK(parse(lines, std::strlen(lines), a, b, sb, pb, c, nullptr, nullptr, &held) == 9 && held.size() == 2 && held[0].place == 0x9164fc8 && held[0].value == 0.0f && held[1].place == 0x6b16474 && held[1].value == 2.5f);
        CHECK(parse(lines, std::strlen(lines), a, b, sb, pb, c) == 11);
        std::vector<uint64_t> roads;
        const char* const two = "R 1d842a61fbe0f8d3\nR 00000000000000aa\nR 1\nR 00000000000000aa 1\n";
        CHECK(parse(two, std::strlen(two), a, b, sb, pb, c, nullptr, nullptr, nullptr, &roads) == 2 && roads.size() == 2 && roads[0] == 0x1d842a61fbe0f8d3 && a.empty());
        CHECK(parse(two, std::strlen(two), a, b, sb, pb, c) == 4);
        float game[3] = {20.0f, 1.0f, 7.0f};
        const auto base = reinterpret_cast<uint64_t>(&game[0]);
        held[0].place = 0;
        held[1].place = 4;
        static float was[4];
        static int said = 0;
        const auto tell = [](void*, const Held&, float v) { was[said++] = v; };
        CHECK(hold(held, base, tell, nullptr) == 2 && game[0] == 0.0f && game[1] == 2.5f && game[2] == 7.0f && said == 2 && was[0] == 20.0f && was[1] == 1.0f);
        CHECK(hold(held, base, tell, nullptr) == 0 && said == 2);
        game[1] = 1.0f; // the game sets it again
        CHECK(hold(held, base, tell, nullptr) == 1 && game[1] == 2.5f && said == 2);
    }
    { // files leave in the game's own moment for them
        using namespace swap_test; using atlasvi::Leavers; fresh(); Leavers l;
        l.add(0, 2, 1); l.add(0, 2, 1); l.add(7, 0x49, 3); CHECK(l.any(0) && l.any(7) && !l.any(6) && !l.any(99)); all[1].drawn = true; all[3].reach = -1;
        CHECK(l.come(0, leaver_game) == 0 && all[1].in && !l.any(0)); /* nobody looked at the marks: it stays, and is forgotten */ l.add(0, 2, 1); l.look(leaver_game); all[1].drawn = false; /* the game wipes the marks */ CHECK(l.come(0, leaver_game) == 0 && all[1].in);
        CHECK(l.come(6, leaver_game) == 0 && l.any(7) && l.come(7, leaver_game) == 1 && !all[3].in && !l.any(7)); l.add(0, 2, 1); l.look(leaver_game); CHECK(l.come(0, leaver_game) == 1 && !all[1].in); // its list has gone, and it was not drawn any more
        all[4].reach = 1; l.add(7, 0x49, 4); CHECK(l.come(7, leaver_game) == 0 && all[4].in); l.add(77, 2, 2); CHECK(!l.any(77) && l.come(77, leaver_game) == 0); // wanted again; no such moment
        fresh(); all[4].reach = -1; slow = 2; l.add(7, 0x49, 4); for (int i = 0; i < 3; ++i) { CHECK(l.any(7) && all[4].in); (void)l.come(7, leaver_game); } CHECK(!l.any(7) && !all[4].in); // a PC that takes three pictures' time for one: it waits its turn, and is not forgotten
        for (const bool turned : {false, true}) { fresh(); all.push_back({0x49, 0x33, 8, {4}}); all.push_back({0x49, 0x34, 9, {7}}); for (const uint32_t s : {4u, 7u, 8u}) all[s].reach = -1; for (const uint32_t s : turned ? std::vector<uint32_t>{8, 7, 4} : std::vector<uint32_t>{4, 7, 8}) l.add(7, 0x49, s); CHECK(l.come(7, leaver_game) == 3 && !all[4].in && !all[7].in && !all[8].in); } // three generations in one moment, in whatever order
    }
    { // a few files are exchanged in the running world
        using namespace swap_test;
        atlasvi::LiveSwap s;
        CHECK(!s.busy() && !s.step(game) && !s.begin("C:\\new", "") && s.news().error[0] && !s.busy());
        CHECK(!s.begin("C:\\new", "N 02 20 2 a.zdr\nX 1\n") && !s.begin("C:\\new", "N 02 20 2 ..\\a.zdr\n") && !s.begin("C:\\new", "N 02 zz 2 a.zdr\n") && !s.begin("C:\\new", "S 30 4\n") && !s.busy());
        fresh(); // one model of the near list: only that list goes and comes back
        CHECK(s.begin("C:\\new\\", "# built\r\nN 02 0000000000000020 00000002 a b.zdr\r\nS 0000000000000030 00000004\r\nS 77 77\n") && s.busy() && s.files() == 1);
        CHECK(run(s) > 0 && !s.busy() && s.news().files == 1 && s.news().left == 0 && s.news().lists == 1 && !s.news().error[0]);
        CHECK(all[1].raw == 101 && all[1].in && all[2].raw == 1 && all[3].in && all[3].reach == 1e4f && loads == 1);
        fresh(); // a type list: both lists on it go; a solid with a new box; the list's own new box
        CHECK(s.begin("C:\\new", "N 4A 10 1 t.ztyp\nN 06 40 6 s.zbn\nN 49 30 4 l.zmap\nQ 0000000000000040 0 0 0 128 128 20\nP 0000000000000030 -100 -100 -100 100 100 100 -32 -32 -5 32 32 7\n"));
        CHECK(run(s) > 0 && s.news().files == 3 && s.news().left == 0 && s.news().lists == 3 && loads == 3 && all[0].raw == 101 && all[5].raw == 102 && all[3].raw == 103 && all[4].raw == 1);
        CHECK(all[3].reach == 150.f * 150.f && all[3].middle[2] == 0 && all[3].size[0] == (33u << 16) && all[3].size[2] == (7u << 16 | 1u) && all[4].reach == 1e4f);
        CHECK(all[5].middle[0] == 64 && all[5].size[0] == (65u | 65u << 11 | 11u << 22) && all[5].reach > 1e4f);
        fresh(); all.push_back({0x49, 0x33, 8, {4}}); all.push_back({0x49, 0x34, 9, {7}}); // a list that names the far one as its parent, and one that names that: they step aside with it
        CHECK(s.begin("C:\\new", "N 02 21 3 a.zdr\nS 31 5\n") && run(s) > 0 && s.news().left == 0 && s.news().stayed == 0 && s.news().lists == 3 && s.news().held.empty() && loads == 3 && all[2].raw == 101 && all[7].in && all[8].in && all[8].reach == 1e4f && all[3].reach == 1e4f);
        for (const bool turned : {false, true}) { fresh(); all.push_back({0x49, 0x33, 8, {4, 4}}); all[4].far_ = true; // near trees and their far twins: the twins show when the near ones are gone, and then they don't leave. In whatever order the builder names them
            CHECK(s.begin("C:\\new", turned ? "N 49 33 8 near.zmap\nN 49 31 5 far.zmap\n" : "N 49 31 5 far.zmap\nN 49 33 8 near.zmap\n") && run(s) > 0 && s.news().stayed == 0 && s.news().left == 0 && s.news().lists == 2 && loads == 2 && all[4].in && all[7].in && all[4].raw != 1 && all[7].raw != 1); }
        for (const int near_ : {0, 1, 2, 5}) for (const int far__ : {0, 1, 3, 9}) { fresh(); all.push_back({0x49, 0x33, 8, {4, 4}}); all[4].far_ = true; all[7].late = near_; all[4].late = far__; // they leave the stage in different pictures: who is first gets the game's stamp, which stays as long as anybody sees it. They go together all the same, as soon as the last one is off the stage
            CHECK(s.begin("C:\\new", "N 49 33 8 near.zmap\nN 49 31 5 far.zmap\n")); const int t = run(s); CHECK(t > 0 && t < 80 && s.news().stayed == 0 && s.news().left == 0 && all[4].raw != 1 && all[7].raw != 1); }
        { fresh(); all.push_back({0x49, 0x33, 8, {4, 4}}); all[4].far_ = true; all[4].late = 3; by_the_book = true; const int t = (s.begin("C:\\new", "N 49 33 8 near.zmap\nN 49 31 5 far.zmap\n"), run(s)); CHECK(t > 90 && t < 220 && s.news().stayed > 0); by_the_book = false; } // by the game's own rule they would stay; and there is an end to the waiting
        { fresh(); all.push_back({0x49, 0x33, 8, {}}); all[7].stuck = true; const int t = (s.begin("C:\\new", "N 49 33 8 near.zmap\nN 49 31 5 far.zmap\n"), run(s)); CHECK(t > 90 && t < 220 && s.news().stayed == 1 && s.news().left == 1 && all[4].raw != 1 && all[4].in); } // one that something holds: the others go, and nobody waits ten seconds for it
        fresh(); all[1].stuck = true; // something else holds the model: it is told, and the map stands again all the same
        CHECK(s.begin("C:\\new", "N 02 20 2 a.zdr\nS 30 4\n") && run(s) > 0 && s.news().left == 1 && s.news().held == "a.zdr" && !s.news().error[0] && all[1].raw == 101 && all[3].in && all[3].reach == 1e4f);
        fresh(); // a file the game does not know, one that cannot be opened, a box without its file: nothing was touched
        CHECK(s.begin("C:\\new", "N 02 99 2 a.zdr\nS 30 4\n") && run(s) == 1 && s.news().error[0] && all[3].reach == 1e4f && loads == 0);
        refuse = true;
        CHECK(s.begin("C:\\new", "N 02 20 2 a.zdr\nS 30 4\n") && run(s) == 1 && s.news().error[0] && all[1].raw == 1 && all[3].reach == 1e4f);
        refuse = false;
        CHECK(s.begin("C:\\new", "N 02 20 2 a.zdr\nQ 40 0 0 0 1 1 1\n") && run(s) == 1 && s.news().error[0] && all[5].reach == 1e4f);
        fresh(); left = 1; // no numbers left for that many files: told before anything is touched
        CHECK(s.begin("C:\\new", "N 02 20 2 a.zdr\nN 02 21 3 b.zdr\nS 30 4\n") && run(s) == 1 && std::strstr(s.news().error, "no numbers left") && all[1].raw == 1 && all[3].reach == 1e4f && raws == 100);
        CHECK(s.begin("C:\\new", "N 02 20 2 a.zdr\nS 30 4\n") && run(s) > 0 && !s.news().error[0]); left = 1000;
        { // the game's list of loose files, made up: a number an exchange brought and a later one replaced is used again
            using Book = atlasvi::LooseBook; std::vector<uint8_t> reader(0x27C0, 0), blocks(3 * 0xC000, 0), table(4096 * 16, 0), opened(4 * 24, 0xFF); std::vector<std::string> names(2050);
            const auto set = [&](size_t at, auto v) { std::memcpy(reader.data() + at, &v, sizeof v); };
            for (size_t i = 0; i < 3; ++i) set(0x25A8 + 8 * i, blocks.data() + 0xC000 * i);
            const auto add = [&](const char* path) { const uint32_t n = Book::used(reader.data()); names[n] = path; const char* const c = names[n].c_str(); uint8_t* const e = blocks.data() + 0x30 * n; std::memset(e, static_cast<int>(n & 0xFF), 0x20); std::memcpy(e + 0x20, &c, 8); e[0x28] = 0xFF; size_t k = (n * 7919) & 4095; while (table[16 * k] || table[16 * k + 1] || table[16 * k + 2]) k = (k + 1) & 4095; std::memcpy(&table[16 * k], &c, 8); const uint16_t w = static_cast<uint16_t>(n); std::memcpy(&table[16 * k + 8], &w, 2); set(0x27A8, n + 1); return n; };
            const auto find = [&](const char* path) { for (size_t k = 0; k < 4096; ++k) { const char* c; std::memcpy(&c, &table[16 * k], 8); uint16_t w; std::memcpy(&w, &table[16 * k + 8], 2); if (c && !std::strcmp(c, path)) return static_cast<int>(w); } return -1; };
            const auto path_of = [&](uint32_t n) { const char* c; std::memcpy(&c, blocks.data() + 0x30 * n + 0x20, 8); return std::string(c); };
            set(0x27B0, uint32_t{4096}); set(0x27B8, table.data()); set(0x18, uint32_t{4}); set(0x20, opened.data());
            for (int i = 0; i < 2000; ++i) (void)add(("world" + std::to_string(i)).c_str());
            Book b; uint8_t* const r = reader.data(); CHECK(b.room(r) == Book::kMost - 2000 && !b.free());
            const uint32_t a1 = b.settle(r, add("build1\\a")), b1 = b.settle(r, add("build1\\b")); CHECK(a1 == 2000 && b1 == 2001 && Book::used(r) == 2002);
            b.replaced(5); CHECK(!b.free()); b.replaced(a1); b.replaced(a1); CHECK(b.free() == 1 && b.room(r) == Book::kMost - 2002 + 1); // 5 is a file of the world: never used again
            const uint32_t a2 = b.settle(r, add("build2\\a")); CHECK(a2 == a1 && Book::used(r) == 2002 && find("build2\\a") == static_cast<int>(a1) && path_of(a1) == "build2\\a" && path_of(b1) == "build1\\b" && !b.free());
            b.replaced(b1); { const int64_t h = 77; const uint32_t f = b1; std::memcpy(&opened[24], &h, 8); std::memcpy(&opened[32], &f, 4); } // still open: not yet
            CHECK(Book::open(r, b1) && b.settle(r, add("build2\\b")) == 2002 && b.free() == 1); std::memset(&opened[24], 0xFF, 24);
            CHECK(b.settle(r, add("build3\\c")) == b1 && Book::used(r) == 2003 && path_of(b1) == "build3\\c" && find("build3\\c") == static_cast<int>(b1) && path_of(2002) == "build2\\b" && !Book::move_last(r, 2002) && !Book::move_last(r, 5000));
            for (int i = 0; i < 2000; ++i) CHECK(path_of(static_cast<uint32_t>(i)) == "world" + std::to_string(i));
        }
        { // pictures of the sea: the ones the game holds are painted over and never thrown out, one it does not hold only gets its new file, a new name is signed in and the lists of squares made anew
            const auto sea = [&] { fresh(); all.push_back({5, 0x50, 1, {}}); all.push_back({5, 0x51, 2, {}}); all[8].in = false; };
            sea(); CHECK(s.begin("C:\\new", "N 05 50 1 a.ztd\nN 05 51 2 b.ztd\nN 05 52 3 c.ztd\nL waves.bin\n") && run(s) > 0 && !s.news().error[0] && s.news().files == 3 && s.news().left == 0 && s.news().painted == 1 && s.news().fresh == 1 && s.news().lists == 0);
            CHECK(all[7].in && all[7].raw == 101 && all[8].raw == 102 && all.size() == 10 && all[9].kind == 5 && all[9].raw == 103 && listed == 1 && painted == 1 && loads == 0 && beach_file == "C:\\new\\waves.bin");
            sea(); CHECK(s.begin("C:\\new", "N 05 51 2 b.ztd\n") && !s.step(game)); for (int i = 0; i < 20; ++i) (void)s.step(game); all[8].in = true; // it was on its way when its file was exchanged
            CHECK(run(s) > 0 && painted == 1 && s.news().painted == 1 && listed == 0 && beach_file.empty());
            // the squares round the viewer are copied again when the changed ones are there: brought, asked, copied, over; a square that never comes is waited for two seconds; no pictures: nothing
            sea(); CHECK(s.begin("C:\\new", "N 05 50 1 a.ztd\n") && run(s) > 0 && copying == "b?(7)o");
            sea(); CHECK(s.begin("C:\\new", "N 05 50 1 a.ztd\nN 05 51 2 b.ztd\n")); for (int i = 0; i < 40; ++i) (void)s.step(game); CHECK(s.busy() && copying.starts_with("b???")); all[8].in = true; CHECK(run(s) > 0 && copying.ends_with("?(78)o") && painted == 2);
            sea(); CHECK(s.begin("C:\\new", "N 05 51 2 b.ztd\n")); { const int took = run(s); CHECK(took > 120 && took < 150 && copying.ends_with("?(8)o") && !s.news().error[0]); }
            fresh(); CHECK(s.begin("C:\\new", "N 02 20 2 a.zdr\nS 30 4\n") && run(s) > 0 && copying.empty());
            sea(); CHECK(s.begin("C:\\new", "N 05 51 2 b.ztd\n")); while (s.at() != atlasvi::LiveSwap::At::coming) (void)s.step(game); s.give_back(game); s.fail("x"); CHECK(copying == "bo"); // a fault in the middle: the game's mark goes back
            sea(); { std::string many; for (int i = 0; i < 40; ++i) many += "N 02 20 2 a.zdr\n"; spare = 32; CHECK(s.begin("C:\\new", many) && !s.step(game) && s.at() == atlasvi::LiveSwap::At::leaving && raws == 140); (void)run(s); sea(); spare = 0; CHECK(s.begin("C:\\new", many) && !s.step(game) && s.at() == atlasvi::LiveSwap::At::opening && raws == 108); (void)run(s); } // as many as the frame has time for, eight at least
            // a type list something holds on to: ten frames without one more going are enough
            fresh(); all.push_back({0x4A, 0x60, 6, {}}); all.back().stuck = true; CHECK(s.begin("C:\\new", "N 4A 60 6 t.ztyp\n")); { const int t = run(s); CHECK(t > 40 && t < 60 && s.news().left == 1); }
            sea(); full = true; CHECK(s.begin("C:\\new", "N 05 52 3 c.ztd\n") && run(s) > 0 && s.news().left == 1 && s.news().fresh == 0 && listed == 0); // no place for a new name: told
            sea(); blind = true; CHECK(s.begin("C:\\new", "N 05 50 1 a.ztd\nL waves.bin\n") && run(s) > 0 && s.news().left == 2 && s.news().held == "a.ztd" && s.news().painted == 0);
            sea(); CHECK(!s.begin("C:\\new", "N 05 50 1 a.ztd\nL ..\\waves.bin\n") && !s.begin("C:\\new", "N 05 50 1 a.ztd\nL\n") && !s.begin("C:\\new", "L waves.bin\n") && !s.busy());
            sea(); CHECK(s.begin("C:\\new", "N 02 20 2 a.zdr\nN 05 50 1 a.ztd\nS 30 4\n") && run(s) > 0 && s.news().left == 0 && s.news().painted == 1 && s.news().lists == 1 && loads == 1 && all[1].raw == 101 && all[7].raw == 102 && all[7].in);
        }
        fresh(); // interrupted: everything gets its reach back
        CHECK(s.begin("C:\\new", "N 02 20 2 a.zdr\nS 30 4\n") && !s.step(game) && all[3].reach == -1.f && s.off() == 1);
        s.give_back(game); s.fail("x");
        CHECK(all[3].reach == 1e4f && !s.busy() && s.begin("C:\\new", "N 02 20 2 a.zdr\n"));
        std::string words;
        CHECK(bare::text_of("{\"folder\":\"C:\\\\At\\/x\",\"lines\": \"C:\\\\l.txt\"}", "folder", words) && words == "C:\\At/x" && bare::text_of("{\"folder\":\"C:\\\\At\",\"lines\": \"C:\\\\l.txt\"}", "lines", words) && words == "C:\\l.txt");
        CHECK(!bare::text_of("{\"folder\":3}", "folder", words) && !bare::text_of("{\"folder\":\"a", "folder", words) && !bare::text_of("{\"folder\":\"\\u0041\"}", "folder", words) && !bare::text_of("{}", "folder", words));
    }
    { // the part of the old land that stays, and what the game brings by itself
        atlasvi::Outline none;
        CHECK(!none.holds(0, 0) && none.size() == 0);
        none.add(0, 0), none.add(10, 0);
        CHECK(!none.holds(5, 0));
        const std::string lines = "A 0 0\nA 100 0\nA 100 50\nK -5000 -4000 4000 5000\nA 50 50\nA 50 100\nA 0 100\nA 5\n";
        std::vector<uint64_t> a1, a2, a3;
        std::vector<SolidBox> b1;
        std::vector<PlacementBox> b2;
        OwnMap place;
        CHECK(parse(lines.data(), lines.size(), a1, a2, b1, b2, a3, &place) == 1 && place.known && place.keep.size() == 6);
        CHECK(place.keep.holds(25, 75) && place.keep.holds(75, 25) && !place.keep.holds(75, 75) && !place.keep.holds(-1, 25) && !place.keep.holds(101, 25) && !place.keep.holds(25, 101));
        CHECK(parse(lines.data(), lines.size(), a1, a2, b1, b2, a3) == 8); // nobody asks for it
        std::vector<uint64_t> others = {5, 0x8EC3FF62D1D792B0, 9};
        leave_old_lists(others);
        CHECK(std::is_sorted(others.begin(), others.end()) && others.size() == std::size(atlasvi::kOldScenes) + std::size(atlasvi::kOldEffects) + std::size(atlasvi::kOldDances) + 2 && std::binary_search(others.begin(), others.end(), uint64_t{0x052EDB46D13E810F}));
        CHECK(std::size(atlasvi::kOldDances) == 43 && std::is_sorted(std::begin(atlasvi::kOldDances), std::end(atlasvi::kOldDances)) && std::binary_search(others.begin(), others.end(), uint64_t{0x00E598E4CF974F24})); // the list with the dance volume of the first music spot
        std::vector<uint64_t> places_{0xFFFFFFFFFFFFFFF0, atlasvi::kOldPlaces[5], 3};
        leave_old_places(places_);
        CHECK(std::is_sorted(places_.begin(), places_.end()) && places_.size() == std::size(atlasvi::kOldPlaces) + std::size(atlasvi::kOldLand) + std::size(atlasvi::kOldBlockers) + 2 && std::size(atlasvi::kOldPlaces) == 129 && std::size(atlasvi::kOldBlockers) == 744);
        CHECK(std::binary_search(places_.begin(), places_.end(), atlasvi::kOldBlockers[743]) && std::binary_search(places_.begin(), places_.end(), uint64_t{0x1BFE48E8822FBBC0}) && std::binary_search(places_.begin(), places_.end(), uint64_t{0x03B673F278F256C1})); // the old airport's ground from afar, and that of the islets beside it
        CHECK(std::is_sorted(std::begin(atlasvi::kOldLand), std::end(atlasvi::kOldLand)) && std::is_sorted(std::begin(atlasvi::kOldLandSolids), std::end(atlasvi::kOldLandSolids)));
        std::vector<uint64_t> solids_{0xFFFFFFFFFFFFFFF0, atlasvi::kOldLandSolids[7], 3};
        leave_old_solids(solids_);
        CHECK(std::is_sorted(solids_.begin(), solids_.end()) && solids_.size() == std::size(atlasvi::kOldLandSolids) + 2 && std::binary_search(solids_.begin(), solids_.end(), uint64_t{0x07F6C1A170D420CE}));
    }
    {
        Allowed a;
        CHECK(!a.at(0, 0, 0) && a.read("") == 0 && !a.at(0, 0, 0));
        CHECK(a.read("# ours\r\nroad 100 200 10 4\r\nroad 110 200 10.5 4 # next\n\nbox -500 60 3 20 5 8 90\nroad 1 2 3\nroad 1 2 3 4 5\nroad 1 2 nan 4\nhouse 1 2 3\nbox 0 0 0 1 1 1 0") == 4 && a.roads() == 2 && a.boxes() == 2);
        CHECK(a.at(100, 200, 10) && a.at(105, 208, 11) && !a.at(105, 215, 11) && !a.at(100, 200, 2) && !a.at(100, 200, 30)); // beside, under, over
        CHECK(a.at(-500, 79, 4) && !a.at(-481, 60, 4) && a.at(-506, 60, 12) && !a.at(-500, 60, -4) && !a.at(-500, 60, 20)); // turned by 90 degrees
        CHECK(a.read("road 63.9 0 0 3\n") == 0 && a.at(70, 0, 0) && a.at(60, -5, 0) && !a.at(-500, 79, 4)); // over a cell's edge; the old places are gone
        Border b;
        CHECK(read_border("{\"on\":1,\"west\":-4000,\"south\":-3000,\"east\":5000,\"north\":7000,\"zoom\":0.03}", b) && b.on && b.view[0] == -4000.f && b.view[3] == 7000.f && b.zoom == .03f);
        CHECK(read_border("{\"on\":0}", b) && !b.on);
        CHECK(!read_border("{}", b) && !read_border("{\"on\":1}", b) && !read_border("{\"on\":1,\"west\":9,\"south\":0,\"east\":1,\"north\":1,\"zoom\":0.05}", b) && !read_border("{\"on\":1,\"west\":0,\"south\":0,\"east\":1,\"north\":1,\"zoom\":0.5}", b));
    }
    {
        OwnMap ours; ours.seen = 20000; // on a bare map how far the fog lifts is not the list's matter
        const auto seen = [&](const wchar_t* text) { read_bare(text); return fog_numbers(ours).seen; };
        CHECK(seen(L"") == 20000 && !g_bare_map && seen(L"1") == 0 && g_bare_map && seen(L"2") == 0 && g_bare_map && ours.seen == 20000 && seen(L"3") == 20000 && !g_bare_map && seen(L"12") == 20000 && !g_bare_map);
        read_bare(L"");
    }
    {
        OwnCars c; // the rule by itself
        c.player(-1500, 500, 5);
        CHECK(c.shows(-1505, 502, 5) && !c.shows(1100, 1700, 20)); // still in the old land, beside one car of the save
        c.player(-6040, 3020, 4); // the way over
        CHECK(!c.shows(-1505, 502, 5) && !c.shows(1100, 1700, 20) && c.shows(-6036, 3022, 4)); // a car made beside the player
        float x = -6036;
        for (int i = 0; i < 400; ++i, x += 5) { c.player(x + 5, 3022, 4); CHECK(c.shows(x + 5, 3022, 4)); } // drives 2 km
        for (int i = 0; i < 400; ++i) c.player(x, 3022 + 5.f * i, 4); // walks off
        CHECK(c.shows(x, 3022, 4) && !c.shows(-6036, 3022, 4) && !c.shows(1100, 1700, 20));
        c.player(8000, 4500, 60); // a menu's jump
        CHECK(c.shows(x, 3022, 4));
        c.player(x + 3, 3030, 4); CHECK(c.shows(x, 3022, 4) && c.shows(x + 6, 3032, 4) && c.shows(x, 3022, 4)); // two beside each other keep a place each
        c.player(x + 3, 4770, 4); CHECK(c.shows(x, 3022, 4) && c.shows(x + 6, 3032, 4));
        c.player(1100, 1700, 80); CHECK(!c.shows(1100, 1700, 20)); // on the hill, the old car 60 m below in it
        c.player(-500, 2000, 14); CHECK(!c.shows(-500, 2000, -7)); // three old cars with new ground above them
        c.player(-200, 2010, 11); CHECK(!c.shows(-200, 2010, 3));
        c.player(-520, 2040, 12); CHECK(!c.shows(-520, 2040, 4));
        c.forget(); CHECK(!c.shows(x, 3022, 4));
    }
    {
        // put_icons_away() on a made-up map: the pool, six icons, the player's figure, all at the places the game has them
        using namespace bare;
        const uint64_t was = g_base; auto* const room = static_cast<uint8_t*>(VirtualAlloc(nullptr, 0x0AC00000, MEM_RESERVE, PAGE_NOACCESS)); CHECK(room != nullptr); g_base = reinterpret_cast<uint64_t>(room);
        for (const uint64_t page : {0x06197000ull, 0x07BC6000ull, 0x07BC7000ull, 0x0AB56000ull}) CHECK(VirtualAlloc(room + page, 0x1000, MEM_COMMIT, PAGE_READWRITE));
        struct alignas(16) Place { uint8_t b[0x160]; }; static Place place[8], me; static uint32_t marks[8], look[8][2]; static uint8_t pool[0x40], icons[0x150 * 8];
        const auto put = [](uint8_t* p, size_t o, auto v) { std::memcpy(p + o, &v, sizeof v); };
        at<bool (*)(const uint8_t*, float*)>(0x06197250 + 0x28) = [](const uint8_t* p, float* out) { // as the game does it: from the old place (+0x10) to where the thing is (here +0x120), +8 = what is left of 250 ms
            float last[4], real[4]; uint32_t left; std::memcpy(last, p + 0x10, 16); std::memcpy(real, p + 0x120, 16); std::memcpy(&left, p + 8, 4);
            for (int k = 0; k < 4; ++k) out[k] = last[k] + (real[k] - last[k]) * (static_cast<float>(250 - left) / 250.f);
            return true;
        };
        struct Row { uint64_t kind; uint32_t style; uint8_t what; float x, y; };
        const Row rows[8] = {{0x066E0090, 0x11111111, 0, 10, 20}, {0x066E0090, 0x85C4987B, 0, 30, 40}, {0x06197250, 0x7B9C0B71, 2, -6040, 3020}, {0x06197250, 0xD5287ECC, 1, 1100, 1700}, {0x06197250, 0x41B6ED57, 1, -6036, 3022}, {0x06197250, 0x22222222, 1, 5000, 5000}, {0x06197250, 0x3EA0A440, 2, -520, 2040}, {0x06197250, 0x85C4987B, 2, 7000, 7000}};
        for (uint32_t i = 0; i < 8; ++i) {
            uint8_t* const c = icons + 0x150 * i; marks[i] = 1u << 31 | (i + 1) << 24; look[i][0] = 0xE4DF46D5; look[i][1] = rows[i].style;
            put(c, 0x44, uint32_t{2}); put(c, 0x48, &look[i][0]); put(c, 0x110, 0xCA7E0000u + i); put(c, 0xB0, &place[i].b[0]); put(c, 0xE8, 1.f); put(c, 0xEC, 1.f); put(c, 0x140, i << 8 | (i + 1));
            put(place[i].b, 0, g_base + rows[i].kind); put(place[i].b, 0x10, rows[i].x); put(place[i].b, 0x14, rows[i].y); put(place[i].b, 0x18, 4.f); put(place[i].b, 0x4A, rows[i].what); std::memcpy(place[i].b + 0x120, place[i].b + 0x10, 16);
        }
        put(pool, 0, &icons[0]); put(pool, 8, uint32_t{0x150}); put(pool, 0xC, uint32_t{8}); put(pool, 0x28, &marks[0]); put(pool, 0x30, 1u << 31); at<uint8_t*>(0x07BC6828) = pool;
        const auto size_of = [&](int i) { float v; std::memcpy(&v, icons + 0x150 * i + 0xE8, 4); return v; }; const auto x_of = [&](int i) { float v; std::memcpy(&v, place[i].b + 0x10, 4); return v; };
        const auto stand = [&](float x, float y) { // as the game keeps it: the rest and the steps of 32 m
            const int16_t a = static_cast<int16_t>(std::lround(x / 32)), b = static_cast<int16_t>(std::lround(y / 32));
            put(me.b, 0x70, x - 32.f * a); put(me.b, 0x74, y - 32.f * b); put(me.b, 0x78, 4.f); put(me.b, 0x7C, a); put(me.b, 0x7E, b); at<uint8_t*>(kPlayer) = me.b;
        };
        put(me.b, 0x70, 8.f); put(me.b, 0x74, 12.f); put(me.b, 0x78, 4.5f); put(me.b, 0x7C, int16_t{-189}); put(me.b, 0x7E, int16_t{94}); // a place as the game keeps it
        CHECK(spot_of(me.b).x == -6040.f && spot_of(me.b).y == 3020.f && spot_of(me.b).z == 4.5f);
        g_own_cars.forget(); stand(1105, 1702); (void)put_icons_away(); // still in the old land, beside a car of the save
        CHECK(size_of(3) == 1.f && size_of(4) == 0.f && size_of(6) == 1.f && size_of(7) == 1.f); // never a person's: number 6 is the player's own arrow with an old place, as before the big map was ever opened
        stand(-6040, 3020); CHECK(put_icons_away() == 2); // over: the old car goes, the one here comes
        CHECK(size_of(3) == 0.f && size_of(4) == 1.f && size_of(2) == 1.f && size_of(5) == 1.f && x_of(0) > 100000.f && x_of(1) == 30.f && x_of(2) == -6040.f && x_of(3) == 1100.f && size_of(6) == 1.f && size_of(7) == 1.f); // the marker stays whatever it hangs on
        CHECK(put_icons_away() == 0); // nothing left to do
        { // an old icon that is put away is in no list of the big map (no category) and drawn nowhere (no look); the waypoint and what hangs on a thing keep both; a mod's own icon stays as it is
            const auto category_of = [&](int i) { uint32_t v; std::memcpy(&v, icons + 0x150 * i + 0x110, 4); return v; }; const auto looks_of = [&](int i) { uint32_t v; std::memcpy(&v, icons + 0x150 * i + 0x44, 4); return v; };
            CHECK(category_of(0) == 0 && looks_of(0) == 0 && category_of(1) == 0xCA7E0001 && looks_of(1) == 2 && category_of(2) == 0xCA7E0002 && looks_of(2) == 2 && category_of(6) == 0xCA7E0006 && looks_of(6) == 2);
            put(icons, 0x44, uint32_t{2}); put(icons, 0x110, uint32_t{0xCA7E0000}); (void)put_icons_away(); CHECK(category_of(0) == 0 && looks_of(0) == 0); // the game made it anew: taken off again
            look[0][1] = 0x4D53544C + 5; put(icons, 0x44, uint32_t{2}); put(icons, 0x110, uint32_t{0xCA7E0000}); CHECK(put_icons_away() == 1 && x_of(0) == 10.f && category_of(0) == 0xCA7E0000 && looks_of(0) == 2); // a look VISE gave a mod: back where it belongs, with all it had
            CHECK(own_look(0x85C4987B) && own_look(0x4D53544C) && own_look(0x4D53544C + 63) && !own_look(0x4D53544C + 64) && !own_look(0x4D53544B) && !own_look(0) && !own_look(0xE4DF46D5));
            look[0][1] = 0x11111111; CHECK(put_icons_away() == 1 && x_of(0) > 100000.f && category_of(0) == 0 && looks_of(0) == 0 && put_icons_away() == 0); // and an old one again
            // drawn nowhere, the corner map's edge included: the icon's own "shown" mark is off; the waypoint's and a thing's stay on
            const auto shown_of = [&](int i) { uint32_t v; std::memcpy(&v, icons + 0x150 * i + 0x114, 4); return v; };
            for (int i = 0; i < 3; ++i) put(icons + 0x150 * i, 0x114, uint32_t{0x1003});
            (void)put_icons_away(); CHECK(shown_of(0) == 0x1002 && shown_of(1) == 0x1003 && shown_of(2) == 0x1003 && put_icons_away() == 0);
            // the four points of the compass (the corner map's "N" is the northern one) stay where they are and as they are; one that was put far east comes back
            const std::pair<float, float> points[4] = {{0.f, 50000.f}, {0.f, -50000.f}, {50000.f, 0.f}, {-50000.f, 0.f}};
            for (const auto& [cx, cy] : points) {
                put(place[0].b, 0x10, cx); put(place[0].b, 0x14, cy); put(icons, 0x44, uint32_t{2}); put(icons, 0x110, uint32_t{0xC0A50000}); put(icons, 0x114, uint32_t{0x1003});
                CHECK(put_icons_away() == 0 && x_of(0) == cx && category_of(0) == 0xC0A50000 && looks_of(0) == 2 && shown_of(0) == 0x1003);
                put(place[0].b, 0x10, cx + 200000.f); CHECK(put_icons_away() == 1 && x_of(0) == cx && looks_of(0) == 2 && shown_of(0) == 0x1003);
            }
            CHECK(compass_point(0, 50000) && compass_point(-50000, 0) && !compass_point(0, 50001) && !compass_point(1, 50000) && !compass_point(0, 0) && !compass_point(50000, 50000));
            put(place[0].b, 0x10, 10.f); put(place[0].b, 0x14, 20.f); CHECK(put_icons_away() == 1 && x_of(0) > 100000.f && category_of(0) == 0 && looks_of(0) == 0 && shown_of(0) == 0x1002 && put_icons_away() == 0); // an old icon again, as before
        }
        stand(5000, -5000); CHECK(put_icons_away() == 0 && size_of(4) == 1.f && size_of(3) == 0.f); // parked and left behind
        put(icons + 0x150 * 3, 0xE8, 1.f); put(icons + 0x150 * 3, 0xEC, 1.f); marks[3] = 1u << 31 | 9u << 24; put(icons + 0x150 * 3, 0x140, 3u << 8 | 9u);
        CHECK(put_icons_away() == 1 && size_of(3) == 0.f); // the big map made it anew
        { // the list of the beach waves: ours laid over the game's one pointer and taken off again; a damaged file changes nothing
            atlasvi::WaveList w; std::vector<char> f(8 + 12 + 2 * 0x30 + 5 * 0x14); std::memcpy(f.data(), "SHORE001", 8); const uint32_t head[3] = {0xABCD1234, 2, 5}; std::memcpy(f.data() + 8, head, 12);
            const auto wave = [&](int i, uint64_t from, uint16_t n) { std::memcpy(f.data() + 20 + 0x30 * i + 8, &from, 8); std::memcpy(f.data() + 20 + 0x30 * i + 0x10, &n, 2); }; wave(0, 0, 3); wave(1, 3, 2);
            for (int i = 0; i < 25; ++i) { const float v = 100.f + i; std::memcpy(f.data() + 20 + 0x60 + 4 * i, &v, 4); }
            int theirs = 7; void* pointer = &theirs; CHECK(!w.swap(&pointer, true) && w.read(f.data(), f.size()) && w.count() == 2 && !w.swap(&pointer, false) && w.swap(&pointer, true) && pointer != &theirs && !w.swap(&pointer, true));
            const uint8_t* const set = static_cast<const uint8_t*>(pointer); uint32_t id; const uint8_t* first; uint16_t n; std::memcpy(&id, set, 4); std::memcpy(&first, set + 8, 8); std::memcpy(&n, set + 0x10, 2); const float* second_point; std::memcpy(&second_point, first + 0x30 + 8, 8);
            CHECK(id == 0xABCD1234 && n == 2 && second_point[0] == 115.f && second_point[9] == 124.f); CHECK(w.swap(&pointer, false) && pointer == &theirs && !w.swap(&pointer, false));
            atlasvi::WaveList bad; CHECK(!bad.read(f.data(), f.size() - 1) && bad.count() == 0); wave(1, 4, 2); CHECK(!bad.read(f.data(), f.size()) && !bad.swap(&pointer, true) && pointer == &theirs); wave(1, 3, 2); const float nan = NAN; std::memcpy(f.data() + 20 + 0x60 + 8, &nan, 4); (void)nan;
        }
        { // on a bare map a scene of the old land's sea never starts, others do until the player stands in the map; on any other map every one of them starts
            const auto was_start = g_start_script; static uint32_t asked = 0; g_start_script = [](uint32_t name, const void*, uint32_t) -> uint32_t { asked = name; return 7; }; const uint32_t before = g_not_started.load();
            const bool was_bare = g_bare_map; g_bare_map = false; g_empty_world = true; CHECK(on_start_script(0x315C957C, nullptr, 0) == 7 && asked == 0x315C957C && g_not_started.load() == before); g_empty_world = false; asked = 0; g_bare_map = true;
            CHECK(on_start_script(0x315C957C, nullptr, 0) == 0 && asked == 0 && on_start_script(0x11111111, nullptr, 0) == 7 && asked == 0x11111111 && g_not_started.load() == before + 1);
            g_empty_world = true; asked = 0; CHECK(on_start_script(0x11111111, nullptr, 0) == 0 && asked == 0 && g_not_started.load() == before + 2); g_empty_world = false; g_start_script = was_start; g_bare_map = was_bare;
        }
        { // the squares of the sea: fifteen numbers, looked at first, moved and put back
            for (const uint64_t pg : {0x05132000ull, 0x04E5F000ull, 0x02624000ull, 0x05087000ull, 0x055B3000ull, 0x06164000ull}) CHECK(VirtualAlloc(room + pg, 0x1000, MEM_COMMIT, PAGE_READWRITE));
            CHECK(!move_sea(g_base, 0, 8)); // nothing there yet
            for (const SeaPlace& s : kSeaPlaces) { const int32_t v = sea_number(s, 0); std::memcpy(room + s.rva, &v, 4); }
            const auto num = [&](uint32_t rva) { int32_t v = 0; std::memcpy(&v, room + rva, 4); return v; }; const auto real = [&](uint32_t rva) { float v = 0; std::memcpy(&v, room + rva, 4); return v; };
            CHECK(real(0x06164288) == -19456.f && real(0x061644E0) == 11264.f); CHECK(move_sea(g_base, 0, 8) && !move_sea(g_base, 0, 8));
            CHECK(num(0x051328B4) == -15360 && num(0x051328B9) == -14848 && num(0x04E5F9B1) == -15360 && num(0x04E5F9B6) == -14848 && num(0x02624B80) == -15872 && num(0x050874AE) == 15360 && real(0x06164288) == -15360.f && real(0x061644E0) == 15360.f);
            const auto square = [&](int x) { const int c = x + num(0x055B307C); return ((c >= 0 ? c : x + num(0x055B3081)) >> 9) - 100000; }; CHECK(square(-15360) == 0 && square(-15361) == -1 && square(15359) == 59 && square(0) == 30);
            const int32_t odd = 1; std::memcpy(room + 0x05087565, &odd, 4); CHECK(!move_sea(g_base, 8, 0) && num(0x051328B4) == -15360); const int32_t right = 15360; std::memcpy(room + 0x05087565, &right, 4); // one is another: none is touched
            CHECK(move_sea(g_base, 8, 0) && square(-19456) == 0 && num(0x05087565) == 11264);
        }
        { // the lists of the sea's squares: made anew when more pictures are known
            for (const uint64_t pg : {0x07651000ull, 0x01C9E000ull, 0x04F66000ull, 0x0AB42000ull}) CHECK(VirtualAlloc(room + pg, 0x1000, MEM_COMMIT, PAGE_READWRITE));
            // the game's store of pictures: three names in five places, two of them share one place
            struct Named { uint64_t number; uint32_t slot, next; }; static Named names[4] = {{7, 5, 1}, {12, 6, UINT32_MAX}, {3, 0x3FFFFF, UINT32_MAX}, {4, 9, UINT32_MAX}}; static uint32_t first[5] = {UINT32_MAX, UINT32_MAX, 0, 2, 3};
            put(room, 0x0AB42F20, uint32_t{5}); put(room, 0x0AB42F18, static_cast<const uint32_t*>(first)); put(room, 0x0AB42F08, static_cast<const Named*>(names));
            CHECK(picture_known(7) && picture_known(12) && picture_known(4) && !picture_known(3) && !picture_known(2) && !picture_known(5));
            put(room, 0x0AB42F20, uint32_t{0}); CHECK(!picture_known(7));
            // a grid of 8 x 3 squares of 512 m; its own list has 4 pictures, then 9 are known
            static uint32_t have, made; static char last[64]; have = 4; made = 0; static void* old_place[7]; static std::vector<std::vector<void*>> tables; tables.clear();
            const atlasvi::GridGame game{[](uint32_t kind, const char* name) -> uint64_t { strcpy_s(last, name); return kind == 2 ? std::strtoull(std::strrchr(name, '-') + 1, nullptr, 10) : 999999; }, [](uint64_t number) { return number < have; },
                                         [](void* g) { atlasvi::SquareList::Map m = atlasvi::SquareList::map(static_cast<uint8_t*>(g)); CHECK(!m.places && !m.room && !m.used && m.flags == 0x01000000); ++made; tables.emplace_back(have < 11 ? 11 : 23); m.places = tables.back().data(); m.room = static_cast<uint32_t>(tables.back().size()); m.used = have; std::memcpy(static_cast<uint8_t*>(g) + 0x28, &m, sizeof m); const uint64_t begins = 77; std::memcpy(static_cast<uint8_t*>(g) + 0x48, &begins, 8); }};
            alignas(32) static uint8_t grid[0x280]; std::memset(grid, 0, sizeof grid); static const char* const far_name = "shorewave-"; put(grid, 0xF0, uint32_t{8 * 512}); put(grid, 0xF4, uint32_t{3 * 512}); put(grid, 0xFC, uint32_t{512}); put(grid, 0x78, far_name);
            const atlasvi::SquareList::Map before{old_place, 7, 0, 4, 0x01000000}; std::memcpy(grid + 0x28, &before, sizeof before); put(grid, 0x48, uint64_t{55}); uint64_t v = 0; atlasvi::SquareList s;
            CHECK(s.known(grid, game) == 4 && !std::strcmp(last, "shorewave-23") && s.renew(grid, game) == 0 && made == 0); // nothing new
            have = 9; CHECK(s.renew(grid, game) == 9 && made == 1 && atlasvi::SquareList::map(grid).places == tables[0].data() && atlasvi::SquareList::map(grid).room == 11 && atlasvi::SquareList::map(grid).used == 9 && atlasvi::SquareList::map(grid).flags == 0x01000000);
            std::memcpy(&v, grid + 0x48, 8); CHECK(v == 55 && s.renew(grid, game) == 0 && made == 1); // where a grid that has not drawn yet begins stays as it was; and nothing is done twice
            have = 20; CHECK(s.renew(grid, game) == 20 && made == 2 && atlasvi::SquareList::map(grid).room == 23); // some more came later
            std::memcpy(grid + 0x28, &before, sizeof before);
            std::memcpy(grid + 0x78, "waterfogatlas-", 15); grid[0x87] = 0x80; atlasvi::SquareList t; CHECK(t.known(grid, game) == 20 && !std::strcmp(last, "waterfogatlas-23")); // a short name lies in the grid itself
            const atlasvi::GridGame poor{game.number, game.known, [](void* g) { ++made; atlasvi::SquareList::Map m = atlasvi::SquareList::map(static_cast<uint8_t*>(g)); m.places = old_place; m.room = 11; m.used = 4; std::memcpy(static_cast<uint8_t*>(g) + 0x28, &m, sizeof m); }};
            CHECK(t.renew(grid, poor) == 0 && made == 3 && t.renew(grid, poor) == 0 && made == 3 && !std::memcmp(grid + 0x28, &before, sizeof before)); // no better list: the old one stays, and it is not tried again
            put(grid, 0xFC, uint32_t{0}); atlasvi::SquareList u; CHECK(u.known(grid, game) == 0 && u.renew(grid, game) == 0); put(grid, 0xFC, uint32_t{512});
            { // the big picture round the viewer: only the cells with a changed square are struck out, the mark goes on and back
                uint32_t cells[9] = {5, 0x3FFFFF, 7, 0x80000007, 9, 5, 0x3FFFFE, 12, 7}; const uint32_t changed[] = {5, 7, 0x3FFFFF}; put(grid, 0x258, static_cast<uint32_t*>(cells)); put(grid, 0x260, uint16_t{8}); int seen = 0;
                atlasvi::CopiedSquares::each(grid, changed, 3, [&](uint32_t* e) { ++seen; atlasvi::CopiedSquares::strike(e); }); CHECK(seen == 4 && cells[0] == 0x3FFFFE && cells[1] == 0x3FFFFF && cells[2] == 0x3FFFFE && cells[3] == 0x3FFFFE && cells[4] == 9 && cells[5] == 0x3FFFFE && cells[7] == 12 && cells[8] == 7);
                atlasvi::CopiedSquares mark; mark.look(grid, false); CHECK(grid[0x278] == 0); mark.look(grid, true); mark.look(grid, true); CHECK(grid[0x278] == 1); mark.look(grid, false); CHECK(grid[0x278] == 0); grid[0x278] = 1; mark.look(grid, true); mark.look(grid, false); CHECK(grid[0x278] == 1); grid[0x278] = 0;
                put(grid, 0x258, static_cast<uint32_t*>(nullptr)); atlasvi::CopiedSquares::each(grid, changed, 3, [&](uint32_t*) { ++seen; }); CHECK(seen == 4);
            }
            put(room, 0x076514C0, int32_t{1}); CHECK(renew_squares(nullptr, -1) == 0); // another build of the game: the two functions do not begin as they should
        }
        // a saved car made near the player: its icon had just begun to slide from the place we gave it, 200 km east
        stand(-6040, 3020); put(place[3].b, 0x10, 186000.f); put(place[3].b, 8, uint32_t{234}); (void)put_icons_away(); uint32_t left; std::memcpy(&left, place[3].b + 8, 4);
        CHECK(std::fabs(x_of(3) - 1100.f) < .1f && left == 0 && size_of(3) == 0.f);
        { // nobody is ever in a forbidden area of the old land: the answer is "entered nothing", whatever is asked, and it is counted
            g_areas_kept_out = 0; int thing = 0; CHECK(on_enter_area(&thing, &thing) == 0 && on_enter_area(nullptr, nullptr) == 0 && g_areas_kept_out == 2);
            // nor in a warned one: nothing is put into the player's record of the law, nothing asked is touched, and it is counted
            g_warned_kept_out = 0; int record[4] = {7, 8, 9, 10}; on_warn_area(record, &thing); on_warn_area(nullptr, nullptr); CHECK(g_warned_kept_out == 2 && thing == 0 && record[0] == 7 && record[1] == 8 && record[2] == 9 && record[3] == 10);
            CHECK(sizeof kWarnAreaStart == 19 && kWarnAreaStart[12] == 0x58 && kWarnAreaStart[18] == 0x40 && kWarnArea != kEnterArea); // two whole steps of the game's code past the 14 bytes a hook needs
        }
        { // the old land's book of places: as the game has it until the player stands in the map, "none" from then on
            g_book_set = [](uint32_t n) -> uint64_t { return n + 1ull; }; g_book_group = [](uint32_t n) -> uint64_t { return n + 2ull; };
            const bool world = g_empty_world.exchange(false); g_book_closed = 0;
            CHECK(on_book_set(5) == 6 && on_book_group(5) == 7 && g_book_closed == 0);
            g_empty_world.store(true); CHECK(on_book_set(5) == 0 && on_book_group(5) == 0 && g_book_closed == 2);
            g_empty_world.store(world); g_book_set = nullptr; g_book_group = nullptr;
        }
        { // the rows of the big map: of the list of rows only "Personal" stays, a row has no entries, nothing in it is new, no old place is noted as discovered, no unlock note is played
            alignas(8) uint8_t list[0x28 + 4 * 8]{}; const uint32_t names[8] = {0x4A49FFAF, 0xC0755247, 0x573A3700, 0x1458B7E2, 0xA72CADE0, 0xC7F1B067, 0x438A83E9, 0xF9F36253};
            const auto fresh = [&](uint32_t count, uint32_t size) { std::memset(list, 0, sizeof list); std::memcpy(list + 8, &count, 4); std::memcpy(list + 0x10, &size, 4); std::memcpy(list + 0x28, names, sizeof names); };
            const auto count_of = [&] { uint32_t v; std::memcpy(&v, list + 8, 4); return v; }; const auto name_of = [&](int i) { uint32_t v; std::memcpy(&v, list + 0x28 + 4 * i, 4); return v; };
            fresh(8, 4); CHECK(only_personal(list) && count_of() == 1 && name_of(0) == 0x1458B7E2 && name_of(3) == 0x4A49FFAF && name_of(1) == 0xC0755247); // the first and "Personal" change places, the rest is past the end now
            CHECK(only_personal(list) && count_of() == 1 && name_of(0) == 0x1458B7E2);                                            // asked again: as it is
            fresh(3, 4); CHECK(!only_personal(list) && count_of() == 3 && name_of(0) == 0x4A49FFAF);                               // "Personal" is not among the first three: left alone
            fresh(8, 8); CHECK(!only_personal(list) && count_of() == 8); fresh(65, 4); CHECK(!only_personal(list) && count_of() == 65); // a list of something else, or an absurd one
            CHECK(!only_personal(nullptr));
            static int asked; static uint8_t* answer; asked = 0; answer = list; uint64_t args[2]{}, answers[2]{7, 8}; NativeCall call{args, answers, 0, 2};
            g_roots = [](NativeCall* c) { ++asked; c->answers[0] = reinterpret_cast<uint64_t>(answer); }; g_rows_closed = 0;
            fresh(8, 4); roots(&call, false); CHECK(asked == 1 && count_of() == 8 && g_rows_closed == 0 && answers[0] == reinterpret_cast<uint64_t>(list)); // a mod asks, or the player is not there yet: the game's answer
            roots(&call, true); CHECK(asked == 2 && count_of() == 1 && name_of(0) == 0x1458B7E2 && g_rows_closed == 1 && answers[0] == reinterpret_cast<uint64_t>(list)); // the game asks: its own list, one row long
            answer = nullptr; roots(&call, true); CHECK(asked == 3 && g_rows_closed == 1 && answers[0] == 0);                         // the game had no list: nothing to shorten
            g_row_entries = [](NativeCall* c) { ++asked; c->answers[0] = 0x1111; c->answers[1] = 0x2222; };
            row_entries(&call, false); CHECK(asked == 4 && answers[0] == 0x1111 && answers[1] == 0x2222); row_entries(&call, true); CHECK(asked == 4 && answers[0] == 0 && answers[1] == 0x0000002000000000ull); // no list, 0 entries of 32 bytes each: the game's own "empty"
            g_unseen = [](NativeCall* c) { ++asked; c->answers[0] = 1; }; unseen(&call, false); CHECK(asked == 5 && answers[0] == 1); unseen(&call, true); CHECK(asked == 5 && answers[0] == 0);
            g_icon_of = [](NativeCall* c) { ++asked; c->answers[0] = 0x1C01; }; icon_of(&call, false); CHECK(asked == 6 && answers[0] == 0x1C01); icon_of(&call, true); CHECK(asked == 6 && answers[0] == 0); --asked; // (counted on as before)
            g_discovered = [](NativeCall*) { ++asked; }; g_discoveries_kept = 0; discovered(&call, false); CHECK(asked == 6 && g_discoveries_kept == 0); discovered(&call, true); discovered(nullptr, true); CHECK(asked == 6 && g_discoveries_kept == 2);
            g_unlock_note = [](NativeCall* c) { ++asked; c->answers[0] = 3; }; g_unlock_notes_kept = 0; unlock_note(&call, false); CHECK(asked == 7 && answers[0] == 3 && g_unlock_notes_kept == 0); unlock_note(&call, true); CHECK(asked == 7 && answers[0] == 0 && g_unlock_notes_kept == 1);
            // only once the player stands in the map, and never for a mod's call (one that comes from where VISE's own "call a native" calls from)
            int there = 0, elsewhere = 0; const bool world = g_empty_world.exchange(false); g_mods_way = nullptr;
            CHECK(!an_old_row(&elsewhere)); g_empty_world.store(true); CHECK(an_old_row(&elsewhere) && an_old_row(&there) && an_old_row(nullptr)); // as long as the mods' way is not known, every call is the game's
            g_mods_way = &there; CHECK(an_old_row(&elsewhere) && !an_old_row(&there) && a_mod_calls(&there) && !a_mod_calls(&elsewhere) && !a_mod_calls(nullptr)); g_mods_way = nullptr;
            g_empty_world.store(world); g_roots = nullptr; g_row_entries = nullptr; g_unseen = nullptr; g_discovered = nullptr; g_unlock_note = nullptr; g_icon_of = nullptr;
            CHECK(sizeof kNativeStart == 13 && sizeof kRowEntriesStart == 14 && sizeof kUnlockNoteStart == 12 && kPersonalRow == 0x1458B7E2); // each ends where the native's first jump begins
        }
        { // who calls a hooked native: the game, or a mod through VISE. Where a mod's call comes from is learned by asking VISE for a native the Loader has hooked itself
            static int game_asked; game_asked = 0; fake_native_calls = 0; g_mods_way = nullptr;
            vise_host_api_v1 vise{}; vise.invoke_native = &fake_invoke_native;
            CHECK(!learn_mods_way(&vise) && fake_native_calls == 0 && !learn_mods_way(nullptr));                            // without the hook the Loader does not ask: the question would reach the game
            g_unseen = [](NativeCall* c) { ++game_asked; c->answers[0] = 1; }; const bool stood = g_empty_world.exchange(true);
            CHECK(learn_mods_way(&vise) && fake_native_calls == 1 && game_asked == 0 && g_mods_way.load() != nullptr && g_asking == 0); // learned, and the game was not asked
            CHECK(learn_mods_way(&vise) && fake_native_calls == 1);                                                         // known: not asked again
            vise_native_ctx_v1 vc{}; vc.size = sizeof vc; vc.arg_count = 1; (void)fake_invoke_native(nullptr, 0xD9CB15D99D119658, &vc);
            CHECK(game_asked == 1 && vc.returns[0] == 1);                                                                 // a mod's call through VISE: the game answers, on a map of one's own too
            uint64_t own_args[1]{}, own_answers[2]{7, 7}; NativeCall asked_call{own_args, own_answers, 1, 1}; on_unseen(&asked_call); CHECK(game_asked == 1 && own_answers[0] == 0); // the game's own call comes from elsewhere: "no"
            g_empty_world.store(false); on_unseen(&asked_call); CHECK(game_asked == 2 && own_answers[0] == 1);                     // before the arrival the game answers itself
            g_empty_world.store(stood); g_unseen = nullptr;
            // the loose weapons: with the mods' way known that decides; without it the older look does, the script machine within 48 places above the way back
            uint64_t frames[64]{}; frames[0] = 0x7FF900000000; int other_way = 0; const void* const mods = g_mods_way.load();
            CHECK(the_game_asks_for_a_weapon(&other_way, frames) && !the_game_asks_for_a_weapon(mods, frames)); frames[20] = g_base + 0x03DE2351; CHECK(!the_game_asks_for_a_weapon(mods, frames)); frames[20] = 0;
            g_mods_way = nullptr; CHECK(!the_game_asks_for_a_weapon(&other_way, frames) && !the_game_asks_for_a_weapon(mods, frames));
            frames[20] = g_base + 0x03DE2351; CHECK(the_game_asks_for_a_weapon(&other_way, frames) && the_script_machine_is_near(frames)); frames[20] = g_base + 0x03DE2390; CHECK(!the_script_machine_is_near(frames)); frames[20] = g_base + 0x03DE224F; CHECK(!the_script_machine_is_near(frames));
            frames[20] = 0; frames[47] = g_base + 0x03DE2250; CHECK(the_script_machine_is_near(frames)); frames[47] = 0; frames[48] = g_base + 0x03DE2351; CHECK(!the_script_machine_is_near(frames)); frames[48] = 0;
            frames[0] = g_base + 0x03DE2351; CHECK(!the_script_machine_is_near(frames)); frames[0] = 0x7FF900000000; // the way back itself does not count
            // the other place: three numbers of four bytes at +0x40, nothing else is touched; forty spots in a row, then the first again
            uint8_t asked[kWeaponAsked]; for (size_t k = 0; k < sizeof asked; ++k) asked[k] = static_cast<uint8_t>(k + 1); uint8_t was[kWeaponAsked]; std::memcpy(was, asked, sizeof was);
            lay_out_far_away(asked, 3); float at[3]; std::memcpy(at, asked + 0x40, 12); CHECK(at[0] == 17030.f && at[1] == 11950.f && at[2] == 600.f);
            CHECK(!std::memcmp(asked, was, 0x40) && !std::memcmp(asked + 0x4C, was + 0x4C, sizeof asked - 0x4C));
            lay_out_far_away(asked, 43); std::memcpy(at, asked + 0x40, 12); CHECK(at[0] == 17030.f); lay_out_far_away(asked, 39); std::memcpy(at, asked + 0x40, 12); CHECK(at[0] == 17390.f);
            // a call that is no game script's goes on as it came: the same block, nothing changed in it (the test itself is not the game)
            static void* seen_block = nullptr; static uint64_t answer = 0; void* call[3] = {asked, &answer, reinterpret_cast<void*>(static_cast<intptr_t>(20))}; std::memcpy(was, asked, sizeof was);
            g_weapon_thing = [](void** c) { seen_block = c[0]; *static_cast<uint64_t*>(c[1]) = 5; }; const bool world = g_empty_world.exchange(true); g_weapon_things_away = 0;
            on_weapon_thing(call); CHECK(seen_block == asked && answer == 5 && call[0] == asked && !std::memcmp(asked, was, sizeof was) && g_weapon_things_away == 0);
            g_empty_world.store(world); g_weapon_thing = nullptr;
        }
        { // the old land's ropes: the names of all groups out of a made-up table of the game's; a free place and an owner of another kind do not count
            for (const uint64_t page : {0x08FE0000ull, 0x0AB6C000ull}) CHECK(VirtualAlloc(room + page, 0x1000, MEM_COMMIT, PAGE_READWRITE));
            static uint8_t manager[0x40], top[0x210 * 2], tables[0x190 * 2]; static uint8_t* holder = manager; uint32_t names[8]{};
            CHECK(rope_groups(names, 8) == 0); // the game has not made its ropes yet
            put(room, 0x0AB6C900, &holder); CHECK(rope_groups(names, 8) == 0); // and no table
            std::memset(top, 0x80, sizeof top); std::memset(tables, 0x80, sizeof tables);
            top[3] = 0x11; std::memset(top + 16 + 32 * 3, 0, 32); put(top, 16 + 32 * 3 + 16, uint32_t{2}); put(top, 16 + 32 * 3 + 24, static_cast<const uint8_t*>(tables)); // the world's own ropes: two tables of groups
            top[0x210] = 0x22; std::memset(top + 0x210 + 16, 0, 32); put(top, 0x210 + 16, uint32_t{1}); put(top, 0x210 + 16 + 16, uint32_t{1}); put(top, 0x210 + 16 + 24, static_cast<const uint8_t*>(tables)); // an owner of another kind
            tables[0] = 0x01; put(tables, 16, uint32_t{0xAAAA0001}); tables[15] = 0x7F; put(tables, 16 + 24 * 15, uint32_t{0xAAAA0002}); tables[0x190 + 5] = 0x00; put(tables, 0x190 + 16 + 24 * 5, uint32_t{0xAAAA0003});
            put(room, 0x08FE0DA8, uint32_t{2}); put(room, 0x08FE0DB0, static_cast<const uint8_t*>(top));
            CHECK(rope_groups(names, 8) == 3 && names[0] == 0xAAAA0001 && names[1] == 0xAAAA0002 && names[2] == 0xAAAA0003);
            CHECK(rope_groups(names, 2) == 2); // never more than there is room for
            manager[0x18] = 3; CHECK(rope_groups(names, 8) == 0); manager[0x18] = 0; // a kind of owner the game does not have
            put(room, 0x08FE0DA8, uint32_t{65}); CHECK(rope_groups(names, 8) == 0); put(room, 0x08FE0DA8, uint32_t{0}); CHECK(rope_groups(names, 8) == 0); // a count that makes no sense; an empty table
        }
        g_base = was; VirtualFree(room, 0, MEM_RELEASE);
    }
    { // lists that lost a type list: read anew, only when it lasts, three times at most, and each gets its own reach back
        struct L { bool stage, memory, types, wanted_by; int sick; float reach; }; static L l[200]; static int dropped, brought, step_no; dropped = brought = step_no = 0; // sick: how many fresh readings do not help
        const auto game = []() { return atlasvi::ListGame{
            [](uint32_t* out, int room) { int n = 0; for (uint32_t i = 0; i < 200 && n < room; ++i) if (l[i].stage && !l[i].types) out[n++] = i; return n; }, [](uint32_t s) { return l[s].stage; }, [](uint32_t s) { return l[s].memory; },
            [](uint32_t s) { ++dropped; if (!l[s].wanted_by) l[s].memory = false; }, [](uint32_t s, const float* set) { const float was = l[s].reach; if (set) l[s].reach = *set; return was; },
            [](uint32_t s) { ++brought; if (l[s].sick < 50) l[s].sick = 0; }}; }();
        const auto world = [] { ++step_no; for (auto& q : l) { // the game between two looks: takes off and puts on the stage, and reads what is not in memory (then the type list comes too, unless it is sick)
            if (q.reach < 0) q.stage = false; else if (!q.stage) { if (!q.memory) { q.memory = true; q.types = q.sick == 0; if (q.sick) --q.sick; } q.stage = true; } } };
        for (int i = 0; i < 200; ++i) l[i] = {true, true, true, false, 0, 100.f + static_cast<float>(i)};
        for (const int i : {3, 50, 51, 120}) l[i].types = false; // four lost ones
        l[60].types = false;                                     // one that is just being read: well again by itself after two looks
        l[70].types = false; l[70].sick = 1; l[71].types = false; l[71].sick = 2; // helped by the second reading; helped only when its type list is asked for by name
        l[80].types = false; l[80].sick = 1000;                  // its type list does not exist
        l[90].types = false; l[90].wanted_by = true;             // something holds it
        l[91].types = false; l[91].reach = -1.f; l[91].stage = true;
        atlasvi::ListHealer h; uint32_t told = 0, healed = 0, stuck = 0, given_up = 0; bool sick60 = false;
        for (int k = 0; k < 400; ++k) { if (k == 2) l[60].types = true; const auto n = h.look(game, [&](uint32_t s) { ++told; sick60 |= s == 60; }); healed += n.healed; stuck += n.stuck; given_up += n.given_up; if (k == 3) CHECK(told == 0); world(); }
        for (int i = 0; i < 200; ++i) if (i != 91) { CHECK(l[i].reach == 100.f + static_cast<float>(i) && l[i].stage && l[i].memory); CHECK(l[i].types == (i != 80 && i != 90)); }
        CHECK(!sick60 && healed == 4 + 2 + 3 + 3 && stuck == 1 && given_up == 1 && brought == 2 && h.in_hand() == 0); CHECK(told == healed + stuck);
        for (auto& q : l) q = {true, true, true, false, 0, 5.f}; for (int k = 0; k < 130; ++k) (void)h.look(game, [](uint32_t) {}); // all well for a minute: what was tried before is forgotten
        for (int i = 0; i < 200; ++i) l[i] = {true, true, i >= 150, false, 0, 5.f}; // a very cold start: 150 at once, more than it takes in hand together
        for (int k = 0; k < 400; ++k) { (void)h.look(game, [](uint32_t) {}); world(); }
        int well = 0; for (const auto& q : l) well += q.types && q.stage && q.reach == 5.f; CHECK(well == 200 && h.in_hand() == 0);
    }
    { // the files of the map are looked over ahead of the game
        static std::atomic<size_t> files{0}; static std::atomic<uint32_t> bad{99}; const auto told = [](size_t n, uint32_t b, double) noexcept { files = n; bad = b; };
        wchar_t temp[MAX_PATH]; GetTempPathW(MAX_PATH, temp); std::wstring at = std::wstring(temp) + L"atlasvi-ahead-test"; CreateDirectoryW(at.c_str(), nullptr); CreateDirectoryW((at + L"\\stream").c_str(), nullptr);
        for (int i = 0; i < 60; ++i) { const HANDLE f = CreateFileW((at + L"\\stream\\" + std::to_wstring(i) + L".zdr").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); DWORD g; WriteFile(f, "abc", 3, &g, nullptr); CloseHandle(f); }
        const HANDLE shut = CreateFileW((at + L"\\stream\\7.zdr").c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr); // one that nobody else may open now
        Ahead a; CHECK(a.begin((at + L"\\heights.txt").c_str(), told)); for (int i = 0; i < 500 && a.running(); ++i) Sleep(10); CHECK(!a.running() && files == 60 && bad == 1); CloseHandle(shut);
        files = 0; CHECK(a.begin((at + L"\\heights.txt").c_str(), told)); for (int i = 0; i < 500 && a.running(); ++i) Sleep(10); CHECK(files == 60 && bad == 0); // and once more, all of them
        a.wanted(); CHECK(!a.running() && a.times() == 1); a.remembers = 0; files = 0; // looked over a moment ago: not again; long ago: again, three times in all
        for (uint32_t k = 2; k <= 5; ++k) { Sleep(20); a.wanted(); for (int i = 0; i < 500 && a.running(); ++i) Sleep(10); CHECK(a.times() == (k < 3 ? k : 3) && files == 60); }
        { Ahead b; b.remembers = 0; b.wanted(); CHECK(!b.running() && b.times() == 0); } // never begun: nothing
        files = 5; CHECK(a.begin((at + L"\\nowhere\\heights.txt").c_str(), told)); for (int i = 0; i < 500 && a.running(); ++i) Sleep(10); CHECK(!a.running() && files == 5); // no such folder: nothing, and nothing is said
        CHECK(!a.begin(L"heights.txt", told) && !a.running()); a.stop(); CHECK(a.helpers() == Ahead::kHelpers); a.send_home(); CHECK(a.helpers() == 0 && !a.running());
        // nobody ends and nobody new comes while the game runs: a thread that is just ending makes VISE refuse a hook
        const auto threads = [] { std::vector<DWORD> v; const HANDLE h = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0); THREADENTRY32 e{}; e.dwSize = sizeof e; for (BOOL ok = Thread32First(h, &e); ok; ok = Thread32Next(h, &e)) if (e.th32OwnerProcessID == GetCurrentProcessId()) v.push_back(e.th32ThreadID); CloseHandle(h); std::sort(v.begin(), v.end()); return v; };
        const auto more = [](const std::vector<DWORD>& now, const std::vector<DWORD>& before) { std::vector<DWORD> v; std::set_difference(now.begin(), now.end(), before.begin(), before.end(), std::back_inserter(v)); return v; };
        const std::vector<DWORD> before = threads(); files = 0; CHECK(a.begin((at + L"\\heights.txt").c_str(), told)); for (int i = 0; i < 500 && a.running(); ++i) Sleep(10);
        const std::vector<DWORD> ours = more(threads(), before); CHECK(ours.size() == Ahead::kHelpers && files == 60);
        for (int k = 0; k < 2; ++k) { Sleep(20); files = 0; a.wanted(); for (int i = 0; i < 500 && a.running(); ++i) Sleep(10); CHECK(files == 60 && more(threads(), before) == ours); }
        a.send_home(); CHECK(more(threads(), before).empty());
        for (int i = 0; i < 60; ++i) DeleteFileW((at + L"\\stream\\" + std::to_wstring(i) + L".zdr").c_str());
        RemoveDirectoryW((at + L"\\stream").c_str()); RemoveDirectoryW(at.c_str());
    }
    { // a hook that could not be written just now is asked for again, but not for ever; every other refusal is final
        static int asked, good_at, lines; static vise_status_t no; vise_host_api_v1 h{}; vise_hook_desc_v1 d{}; vise_handle_t handle{};
        h.log = [](void*, vise_log_level_t, vise_str_view_t) { ++lines; };
        h.register_hook = [](void*, const vise_hook_desc_v1*, vise_handle_t*) -> vise_status_t { return ++asked >= good_at ? VISE_OK : no; };
        const auto ask = [&](int from, vise_status_t answer) { asked = lines = 0; good_at = from; no = answer; return hook::set(&h, "test", d, &handle); };
        CHECK(ask(1, VISE_ERR_UNAVAILABLE) && asked == 1 && lines == 0);                       // at once: nothing to tell
        CHECK(ask(2, VISE_ERR_UNAVAILABLE) && asked == 2 && lines == 1);                       // refused once, then accepted
        CHECK(ask(hook::kTries, VISE_ERR_UNAVAILABLE) && asked == hook::kTries && lines == 1); // at the very last try
        CHECK(!ask(1000, VISE_ERR_UNAVAILABLE) && asked == hook::kTries && lines == 1);        // always refused: it gives up
        for (const vise_status_t final : {VISE_ERR_ALREADY_REGISTERED, VISE_ERR_INVALID_ARG, VISE_ERR_NOT_FOUND, VISE_ERR_NOT_SUPPORTED, VISE_ERR_OUT_OF_MEMORY}) CHECK(!ask(1000, final) && asked == 1 && lines == 0);
        h.register_hook = nullptr; CHECK(!hook::set(&h, "test", d, &handle)); // an old VISE without hooks
    }
    { // the big map's camera: our numbers in, others in their place, and back to the game's own
        alignas(16) uint8_t cam[0x490]{}; OwnMap a, b; a.zoom = .02f; b.zoom = .03f; const float one[4] = {-6544.f, -5520.f, 10640.f, 7568.f}, two[4] = {-9000.f, -9000.f, 9000.f, 9000.f}; std::copy_n(one, 4, a.view); std::copy_n(two, 4, b.view);
        std::memcpy(cam + 0x2E0, kMenuBox, 8); std::memcpy(cam + 0x2F0, kMenuBox + 2, 8); std::memcpy(cam + 0x44C, &kMenuLeast, 4); std::memcpy(cam + 0x3A4, &kMenuLeast, 4); uint8_t was[0x490]; std::memcpy(was, cam, sizeof cam);
        CHECK(widen_map(cam, a) && !narrow_map(cam, b) && narrow_map(cam, a) && !std::memcmp(was, cam, sizeof cam) && widen_map(cam, b) && !std::memcmp(cam + 0x2F0, two + 2, 8) && narrow_map(cam, b) && !std::memcmp(was, cam, sizeof cam));
    }
    { // the settings: a file beside the program, unless the surroundings name one; a path may begin at the program's own folder
        std::string_view v; const char* const ini = "\xEF\xBB\xBF[AtlasVI Loader]\r\n; list = no.txt\r\n  List = ..\\mods\\my map\\heights.txt \r\nbare_map=2\r\nlists = 5\r\npools =\r\nplaces=E:\\p.txt";
        CHECK(ini_value(ini, "list", v) && v == "..\\mods\\my map\\heights.txt" && ini_value(ini, "bare_map", v) && v == "2" && !ini_value(ini, "pools", v) && !ini_value(ini, "pool", v) && ini_value(ini, "places", v) && v == "E:\\p.txt" && !ini_value("", "list", v));
        wchar_t me[600]; GetModuleFileNameW(nullptr, me, 600); std::wstring folder(me); std::wstring file = folder.substr(0, folder.rfind(L'.')) + L".ini"; folder.resize(folder.rfind(L'\\') + 1); wchar_t out[1024];
        CHECK(setting("list", out, 1024, true) == 0);
        const HANDLE h = CreateFileW(file.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); DWORD g = 0; WriteFile(h, ini, static_cast<DWORD>(std::strlen(ini)), &g, nullptr); CloseHandle(h);
        CHECK(setting("list", out, 1024, true) == folder.size() + 26 && folder + L"..\\mods\\my map\\heights.txt" == out && setting("places", out, 1024, true) == 8 && !std::wcscmp(out, L"E:\\p.txt") && setting("bare_map", out, 8, false) == 1 && out[0] == L'2' && setting("pools", out, 1024, true) == 0);
        SetEnvironmentVariableW(L"ATLASVI_LOADER_LIST", L"E:\\other.txt"); CHECK(setting("list", out, 1024, true) == 12 && !std::wcscmp(out, L"E:\\other.txt")); SetEnvironmentVariableW(L"ATLASVI_LOADER_LIST", nullptr); DeleteFileW(file.c_str());
    }
    { // the old land's own sounds: the list of its sound areas, and how a frame goes through it
        const size_t n = std::size(sounds::kAreas); CHECK(n == 11351); bool rising = true; for (size_t i = 1; i < n; ++i) rising = rising && sounds::kAreas[i - 1] < sounds::kAreas[i]; CHECK(rising); // every area of the game's own index but the two below (up to 1.2.0: 10,985, the list missed 366)
        CHECK(std::binary_search(std::begin(sounds::kAreas), std::end(sounds::kAreas), 0xED035B3Au) && std::binary_search(std::begin(sounds::kAreas), std::end(sounds::kAreas), 0x0F99B857u)); // one the game's own scripts switch, and the strip along a road where a motor was heard
        CHECK(!std::binary_search(std::begin(sounds::kAreas), std::end(sounds::kAreas), 0xDFCFD657u) && !std::binary_search(std::begin(sounds::kAreas), std::end(sounds::kAreas), 0x7A245FC9u)); // as big as the world: they stay
        for (const uint32_t missed : {0x7F07C302u, 0x5BC8FF28u, 0x7195CFD2u}) CHECK(std::binary_search(std::begin(sounds::kAreas), std::end(sounds::kAreas), missed)); // three of the 366 the list missed up to 1.2.0: the areas of an old venue that played its music on a bare map
        CHECK(sounds::step(0, 300, 1000) == 300 && sounds::step(900, 300, 1000) == 1000 && sounds::step(1000, 300, 1000) == 1000 && sounds::step(5, 0, 10) == 5);
        CHECK(sounds::hold_shores(true, false, true) && !sounds::hold_shores(false, false, true) && !sounds::hold_shores(true, true, true) && !sounds::hold_shores(true, false, false)); // the old land's shore lines: held back only on a bare map, not when the old sounds are kept, and never a part that has no list
        sounds::read(L"on"); CHECK(sounds::g_keep); sounds::read(L""); CHECK(!sounds::g_keep); sounds::read(L"off"); CHECK(!sounds::g_keep);
    }
    { // the old land without its missions ("missions = off")
        { // "the player is playing" is said twice after the arrival: a second later, and eight seconds after that; never before, never a third time
            missions::Playing s; int said = 0, first = -1, second = -1; for (int t = 0; t < 10; ++t) CHECK(!missions::playing_step(s, t, false));
            for (int t = 10; t < 60; ++t) if (missions::playing_step(s, t, true)) { ++said; (said == 1 ? first : second) = t; } CHECK(said == 2 && first == 11 && second == 19);
            const bool sc = missions::g_scene, cl = missions::g_clean; missions::g_clean = true; missions::read_scene(L"off"); CHECK(!missions::let_in(missions::kLoadInScene)); missions::read_scene(L"on"); CHECK(missions::let_in(missions::kLoadInScene)); missions::g_scene = sc; missions::g_clean = cl;
        }
        { // on a clean map the scene after loading is let in, and only that; on any other map nothing is
            const bool was = missions::g_clean; missions::g_clean = true; CHECK(missions::let_in(missions::kLoadInScene) && !missions::let_in(0x8A6A62BF) && !missions::let_in(0));
            missions::g_clean = false; CHECK(!missions::let_in(missions::kLoadInScene)); missions::g_clean = was;
            CHECK(!missions::is_one(missions::kLoadInScene)); // it is no mission: "missions off" does not hold it back either
        }
        { // the game's word about the save's story: only the category "story", only a number from 0 to 100
            float v = -1.0f; uint64_t a[2] = {missions::kStory, 0}; const float full = 100.0f, half = 50.49f, over = 100.5f, nan = std::nanf("");
            std::memcpy(&a[1], &full, 4); CHECK(missions::story_of(a, 2, v) && v == 100.0f); std::memcpy(&a[1], &half, 4); CHECK(missions::story_of(a, 2, v) && v > 50.48f && v < 50.50f);
            a[0] = 0xAE6E9C22AE6E9C22ull; CHECK(missions::story_of(a, 2, v)); // the game hands the name over doubled: the lower half counts
            a[0] = 0x9CF7E52D; CHECK(!missions::story_of(a, 2, v)); a[0] = missions::kStory; CHECK(!missions::story_of(a, 1, v) && !missions::story_of(a, -1, v) && !missions::story_of(nullptr, 2, v));
            std::memcpy(&a[1], &over, 4); CHECK(!missions::story_of(a, 2, v)); std::memcpy(&a[1], &nan, 4); CHECK(!missions::story_of(a, 2, v));
        }
        { // a map says both settings itself, in its list; a K line behind them keeps them; anything else behind the S is not understood
            std::vector<uint64_t> a, b, c; std::vector<SolidBox> sb; std::vector<PlacementBox> pb; OwnMap own;
            const char list[] = "# words\nS missions off\nS clean 1\nK -100 -100 100 100\n"; CHECK(parse(list, sizeof list - 1, a, b, sb, pb, c, &own) == 0 && own.no_missions && own.clean && own.known);
            OwnMap plain; const char none[] = "K -100 -100 100 100\n"; CHECK(parse(none, sizeof none - 1, a, b, sb, pb, c, &plain) == 0 && !plain.no_missions && !plain.clean);
            OwnMap odd; const char wrong[] = "S missions on\nS clean\nS clean 12\nS\n"; CHECK(parse(wrong, sizeof wrong - 1, a, b, sb, pb, c, &odd) == 4 && !odd.no_missions && !odd.clean);
            CHECK(parse(list, sizeof list - 1, a, b, sb, pb, c) == 3); // without a map to tell it to (an older reader of the list): three lines it does not know, and it goes on
        }
        using namespace missions;
        // the list: in rising order, no name twice, 251 of them (145 missions and 106 lead-ins)
        CHECK(std::size(kPrograms) == 251); bool rising = true; for (size_t i = 1; i < std::size(kPrograms); ++i) rising = rising && kPrograms[i - 1] < kPrograms[i]; CHECK(rising);
        CHECK(is_one(kPrograms[0]) && is_one(kPrograms[250]) && is_one(kPrograms[125]) && !is_one(0) && !is_one(kPrograms[0] - 1) && !is_one(kPrograms[250] + 1));
        CHECK(!is_one(0x5B5EEFFE) && !is_one(0x9866AF61) && !is_one(0x074C5C69) && !is_one(0x315C957C)); // the main script, the shops, the story's housekeeping, a scene of the street
        // held back only with the setting
        const bool was_off = g_off; const uint32_t held0 = g_held.load();
        g_off = false; CHECK(!held_back(kPrograms[3]) && g_held.load() == held0);
        read(L"off"); CHECK(g_off && held_back(kPrograms[3]) && g_held.load() == held0 + 1 && !held_back(0x5B5EEFFE) && g_held.load() == held0 + 1);
        read(L"on"); CHECK(!g_off); read(L"0"); CHECK(g_off); read(L""); CHECK(!g_off); read(L"none"); CHECK(g_off); read(L"no"); CHECK(g_off);
        // the start by name: a mission answers "no thread" and the game is not asked; anything else goes to the game, also the two scenes a bare map never starts
        static uint32_t asked; asked = 0; const auto was_start = bare::g_start_script; bare::g_start_script = [](uint32_t name, const void*, uint32_t) -> uint32_t { asked = name; return 77; };
        const bool was_bare = g_bare_map; g_bare_map = false;
        CHECK(bare::on_start_script(kPrograms[10], nullptr, 0) == 0 && asked == 0);
        CHECK(bare::on_start_script(0x9866AF61, nullptr, 0) == 77 && asked == 0x9866AF61 && bare::on_start_script(0x315C957C, nullptr, 0) == 77 && asked == 0x315C957C);
        g_off = false; CHECK(bare::on_start_script(kPrograms[10], nullptr, 0) == 77 && asked == kPrograms[10]); // without the setting a mission starts
        // a clean map counts every start it holds back (for the start that waits); a bare map that is not clean does not
        g_bare_map = true; const bool was_world = bare::g_empty_world.exchange(true); g_clean = true; const uint32_t held1 = g_held.load(); CHECK(bare::on_start_script(0x9866AF61, nullptr, 0) == 0 && g_held.load() == held1 + 1);
        g_clean = false; CHECK(bare::on_start_script(0x9866AF61, nullptr, 0) == 0 && g_held.load() == held1 + 1); bare::g_empty_world.store(was_world);
        g_bare_map = was_bare; bare::g_start_script = was_start; g_held = held0;
        // the marks: a place of the mission type is hidden when the script sets a flag of it or switches it on, and cannot be shown again; other places are left alone
        static uint64_t hidden_place, hidden_how; static int hides, flags; hides = flags = 0;
        static uint64_t type_asked; type_asked = 0; g_is_of = [](bare::NativeCall* c) { type_asked = c->args[1]; c->answers[0] = (c->args[0] & 0xFFFFFFFF) == 0x5AE70594 && c->args[1] == 0xBD255B9F ? 0x7FF800000001 : 0x7FF800000000; }; // one byte of the answer counts
        g_set_hidden = [](bare::NativeCall* c) { ++hides; hidden_place = c->args[0]; hidden_how = c->args[1]; };
        g_set_flag = [](bare::NativeCall*) { ++flags; }; g_set_active = g_set_flag;
        g_marks = true; const uint32_t hidden0 = g_hidden.load();
        uint64_t a[2] = {0x11D92B355AE70594, 8}, r[2]{}; bare::NativeCall c{a, r, 2, 0};
        on_set_flag(&c); CHECK(flags == 1 && hides == 1 && hidden_place == 0x11D92B355AE70594 && hidden_how == 1 && g_hidden.load() == hidden0 + 1); // the place as the script named it, upper half and all
        a[0] = 0x2EF99CD1; on_set_flag(&c); CHECK(flags == 2 && hides == 1); // a place of another type: not touched
        a[0] = 0x5AE70594; a[1] = 1; on_set_active(&c); CHECK(flags == 3 && hides == 2);
        a[1] = 0; on_set_hidden(&c); CHECK(hides == 3 && hidden_how == 1 && a[1] == 1); // "show it again" becomes "hide it"
        a[0] = 0x2EF99CD1; a[1] = 0; on_set_hidden(&c); CHECK(hides == 4 && hidden_how == 0 && a[1] == 0);
        g_marks = false; a[0] = 0x5AE70594; a[1] = 0; on_set_hidden(&c); CHECK(hides == 5 && hidden_how == 0); on_set_flag(&c); CHECK(hides == 5 && flags == 4); // not in place: as the game does it
        bare::NativeCall name_asked{a, r, -1, 0}; g_marks = true; on_set_flag(&name_asked); on_set_hidden(&name_asked); CHECK(hides == 6 && hidden_how == 0 && flags == 5); // the question for the native's own name carries no place
        CHECK(type_asked == 0xBD255B9F && is_of(0x5AE70594, 0xBD255B9F) && !is_of(0x5AE70594, 0x4455E100) && !is_of(0x2EF99CD1, 0xBD255B9F)); g_is_of = nullptr; CHECK(!is_of(0x5AE70594, 0xBD255B9F)); // without the native nothing is a mission's place
        // a clean map: every place is hidden but the player's own cars, whatever its type
        g_marks = true; g_clean = true; g_is_of = [](bare::NativeCall* c) { c->answers[0] = 0; }; g_kind_of = [](bare::NativeCall* c) { c->answers[0] = (c->args[0] & 0xFFFFFFFF) == 0x0D37D8C8 ? 10 : (c->args[0] & 0xFFFFFFFF) == 0x2EF99CD1 ? 3 : 0; };
        const int hides0 = hides; a[0] = 0x2EF99CD1; a[1] = 8; on_set_flag(&c); CHECK(hides == hides0 + 1 && hidden_place == 0x2EF99CD1 && hidden_how == 1);
        a[0] = 0x0D37D8C8; on_set_flag(&c); CHECK(hides == hides0 + 1); a[1] = 0; on_set_hidden(&c); CHECK(hides == hides0 + 2 && hidden_how == 0); // one of the player's cars: shown as the game says
        a[0] = 0xE2AD4E4C; a[1] = 0; on_set_hidden(&c); CHECK(hides == hides0 + 3 && hidden_how == 1); // a place of no kind: hidden too
        g_kind_of = nullptr; a[0] = 0x2EF99CD1; a[1] = 0; on_set_hidden(&c); CHECK(hides == hides0 + 4 && hidden_how == 0); // without the native nothing is touched
        g_clean = false; g_is_of = nullptr;
        g_marks = false; g_set_hidden = nullptr; g_set_flag = nullptr; g_set_active = nullptr; g_hidden = hidden0;
        // the big map's rows: "Story" is taken out, the rows behind it move up; the last row is never taken
        alignas(8) uint8_t list[0x28 + 4 * 8]{}; const uint32_t names[8] = {0x1458B7E2, 0x4A49FFAF, 0xC0755247, 0x573A3700, 0xA72CADE0, 0xC7F1B067, 0x438A83E9, 0xF9F36253};
        const auto fresh = [&](uint32_t count, uint32_t size) { std::memset(list, 0, sizeof list); std::memcpy(list + 8, &count, 4); std::memcpy(list + 0x10, &size, 4); std::memcpy(list + 0x28, names, sizeof names); };
        const auto count_of = [&] { uint32_t v; std::memcpy(&v, list + 8, 4); return v; }; const auto name_of = [&](int i) { uint32_t v; std::memcpy(&v, list + 0x28 + 4 * i, 4); return v; };
        fresh(8, 4); CHECK(drop_row(list, kStoryRow) && count_of() == 7 && name_of(0) == 0x1458B7E2 && name_of(1) == 0xC0755247 && name_of(6) == 0xF9F36253);
        CHECK(!drop_row(list, kStoryRow) && count_of() == 7); // gone already
        fresh(1, 4); std::memcpy(list + 0x28, &names[1], 4); CHECK(!drop_row(list, kStoryRow) && count_of() == 1); // the only row: it stays
        fresh(2, 4); CHECK(drop_row(list, kStoryRow) && count_of() == 1 && name_of(0) == 0x1458B7E2);
        fresh(8, 8); CHECK(!drop_row(list, kStoryRow) && count_of() == 8); fresh(65, 4); CHECK(!drop_row(list, kStoryRow)); CHECK(!drop_row(nullptr, kStoryRow)); // a list of something else, an absurd one, none
        static uint8_t* the_list; the_list = list; g_roots = [](bare::NativeCall* c) { if (c->arg_count >= 0) c->answers[0] = reinterpret_cast<uint64_t>(the_list); }; fresh(8, 4); const uint32_t rows0 = g_rows.load();
        uint64_t ra[1]{}, rr[2]{}; bare::NativeCall rc{ra, rr, 0, 1}; missions::on_roots(&rc); CHECK(count_of() == 7 && g_rows.load() == rows0 + 1); missions::on_roots(&rc); CHECK(count_of() == 7 && g_rows.load() == rows0 + 1);
        fresh(8, 4); bare::NativeCall rn{ra, rr, -1, 1}; rr[0] = 0; missions::on_roots(&rn); CHECK(count_of() == 8); // the question for the native's name: the list is not looked at
        g_roots = nullptr; g_rows = rows0;
        // the black pictures the game's scripts ask for: read from the game's own list
        const uint64_t was = bare::g_base; auto* const room = static_cast<uint8_t*>(VirtualAlloc(nullptr, 0x0AC00000, MEM_RESERVE, PAGE_NOACCESS)); CHECK(room != nullptr); bare::g_base = reinterpret_cast<uint64_t>(room);
        CHECK(VirtualAlloc(room + 0x0A9EC000, 0x1000, MEM_COMMIT, PAGE_READWRITE));
        uint32_t found[4]{}; CHECK(black_pictures(found, 4) == 0); // no lists yet
        static uint8_t lists[0x40], groups[2 * 0x190]; std::memset(lists, 0, sizeof lists); std::memset(groups, 0xFF, sizeof groups);
        const auto put = [](uint8_t* p, size_t o, auto v) { std::memcpy(p + o, &v, sizeof v); };
        put(room, 0x0A9EC928, static_cast<const uint8_t*>(lists)); put(lists, 0x30, uint32_t{2}); CHECK(black_pictures(found, 4) == 0); // the groups are not there yet
        put(lists, 0x38, static_cast<const uint8_t*>(groups)); CHECK(black_pictures(found, 4) == 0); // nothing asked for
        groups[3] = 0; put(groups, 16 + 3 * 0x18, uint32_t{7}); put(groups, 16 + 3 * 0x18 + 4, uint32_t{0x23CFA1D9});
        groups[0x190 + 15] = 2; put(groups, 0x190 + 16 + 15 * 0x18, uint32_t{7}); put(groups, 0x190 + 16 + 15 * 0x18 + 4, uint32_t{0xA577F7EA});
        CHECK(black_pictures(found, 4) == 2 && found[0] == 0x23CFA1D9 && found[1] == 0xA577F7EA); CHECK(black_pictures(found, 1) == 1); // never more than there is room for
        put(lists, 0x30, uint32_t{65}); CHECK(black_pictures(found, 4) == 0); put(lists, 0x30, uint32_t{2}); // a count that makes no sense
        bare::g_base = was; VirtualFree(room, 0, MEM_RELEASE);
        // the icons, looked over: which numbers are in use, a few at a time and once round at most; and what is hidden of what they mark
        {
            const uint64_t was2 = bare::g_base; auto* const room2 = static_cast<uint8_t*>(VirtualAlloc(nullptr, 0x0AC00000, MEM_RESERVE, PAGE_NOACCESS)); CHECK(room2 != nullptr); bare::g_base = reinterpret_cast<uint64_t>(room2);
            CHECK(VirtualAlloc(room2 + 0x07BC6000, 0x1000, MEM_COMMIT, PAGE_READWRITE));
            uint32_t numbers[8]{}, at_icon = 0; CHECK(icon_numbers(numbers, 8, at_icon) == 0); // no pool yet
            static uint8_t pool[0x40], icons[0x150 * 5]; static uint32_t marks2[5]; std::memset(pool, 0, sizeof pool); std::memset(icons, 0, sizeof icons);
            const auto put2 = [](uint8_t* p, size_t o, auto v) { std::memcpy(p + o, &v, sizeof v); };
            put2(pool, 0, static_cast<const uint8_t*>(icons)); put2(pool, 8, uint32_t{0x150}); put2(pool, 0xC, uint32_t{5}); put2(pool, 0x28, static_cast<const uint32_t*>(marks2)); put2(pool, 0x30, uint32_t{0x80000000});
            marks2[0] = 0x81000000; marks2[1] = 0x02000000; marks2[2] = 0x83000000; marks2[3] = 0x85000000; marks2[4] = 0x81000000; // 1: free
            put2(icons, 0x140, uint32_t{0x001}); put2(icons + 0x150 * 2, 0x140, uint32_t{0x203}); put2(icons + 0x150 * 3, 0x140, uint32_t{0x399}); put2(icons + 0x150 * 4, 0x140, uint32_t{0x401}); // 3: another icon lives there by now
            put2(room2, 0x07BC6828, static_cast<const uint8_t*>(pool));
            CHECK(icon_numbers(numbers, 8, at_icon) == 3 && numbers[0] == 0x001 && numbers[1] == 0x203 && numbers[2] == 0x401 && at_icon == 0);
            at_icon = 0; CHECK(icon_numbers(numbers, 2, at_icon) == 2 && at_icon == 3 && icon_numbers(numbers, 2, at_icon) == 1 && numbers[0] == 0x401 && at_icon == 0); // in two goes
            put2(pool, 8, uint32_t{0x148}); at_icon = 0; CHECK(icon_numbers(numbers, 8, at_icon) == 0); put2(pool, 8, uint32_t{0x150}); // an icon of another size: another build of the game, hands off
            bare::g_base = was2; VirtualFree(room2, 0, MEM_RELEASE);
            static uint32_t hid[4]; static int hid_n; hid_n = 0;
            vise_host_api_v1 vise{}; vise.invoke_native = [](void*, uint64_t name, vise_native_ctx_v1* c) -> vise_status_t {
                if (name == 0x51) c->returns[0] = c->args[0] == 0x203 ? 0x0000000100000000ull | 0x5AE70594 : c->args[0] == 0x401 ? 0x2EF99CD1 : 0; // icon 1 marks no place
                else if (name == 0x52) c->returns[0] = c->args[0] == 0x5AE70594 && c->args[1] == 0xBD255B9F;
                else if (name == 0x53) { if (hid_n < 4) hid[hid_n] = static_cast<uint32_t>(c->args[0]); ++hid_n; CHECK(c->args[1] == 1); }
                return VISE_OK; };
            const Natives were = g_natives; g_natives.place_of = 0x51; g_natives.is_of = 0x52; g_natives.hide = 0x53;
            const uint32_t three[3] = {0x001, 0x203, 0x401}; CHECK(sweep_marks(&vise, three, 3) == 1 && hid_n == 1 && hid[0] == 0x5AE70594); CHECK(sweep_marks(&vise, three, 0) == 0);
            g_natives = were;
        }
        // a start that waits for a mission: what is done, second by second
        Wait w1; for (int s = 0; s < 30; ++s) CHECK(wait_step(w1, s, 0, true, true, true) == 0); // nothing was held back: nothing is done, however long the pictures stay
        Wait w2; int did = 0, when = -1; for (int s = 0; s < 30; ++s) { const int step = wait_step(w2, 100 + s, 1, s >= 3, true, false); if (step) { ++did; when = s; CHECK(step == 1); } }
        CHECK(did == 1 && when == 10); // the loading picture goes once, after 8 seconds with the player's figure there
        Wait w3; int backs = 0; for (int s = 0; s < 12; ++s) if (wait_step(w3, 200 + s, 1, true, false, true) == 2) ++backs; CHECK(backs == 2); // black: taken back after 5 seconds, and once more 5 seconds later
        Wait w4; for (int s = 0; s < 4; ++s) CHECK(wait_step(w4, 300 + s, 1, true, false, true) == 0); CHECK(wait_step(w4, 304, 1, true, false, false) == 0);
        for (int s = 0; s < 4; ++s) CHECK(wait_step(w4, 305 + s, 1, true, false, true) == 0); // a black picture of a few seconds is the game's own business, and each is counted anew
        Wait w5; CHECK(wait_step(w5, 400, 1, true, false, false) == 0); int late = 0; for (int s = 0; s < 20; ++s) late += wait_step(w5, 470 + s, 1, true, false, true); CHECK(late == 0); // more than a minute after: not ours
        CHECK(wait_step(w5, 500, 2, true, false, true) == 0); int again = 0; for (int s = 1; s < 6; ++s) again += wait_step(w5, 500 + s, 2, true, false, true) == 2; CHECK(again == 1); // another mission held back: watched again
        Wait w7{3, 2}; int quick = 0, when7 = -1, backs7 = 0; for (int s = 0; s < 6; ++s) if (wait_step(w7, 700 + s, 1, true, true, false) == 1) { ++quick; when7 = s; } for (int s = 6; s < 11; ++s) backs7 += wait_step(w7, 700 + s, 1, true, false, true) == 2;
        CHECK(quick == 1 && when7 == 2 && backs7 == 2); // a clean map: 3 seconds of loading picture, 2 of black
        // the figure on a clean map: held from the moment it is there, again and again, let go once when the map's script says the player has arrived
        Hold h1; CHECK(hold_step(h1, 0, false, false) == 0 && hold_step(h1, 1, true, false) == 1 && hold_step(h1, 2, true, false) == 1 && hold_step(h1, 3, true, true) == 2 && hold_step(h1, 4, true, true) == 0 && hold_step(h1, 5, true, false) == 0);
        Hold h2; CHECK(hold_step(h2, 0, true, true) == 0 && hold_step(h2, 1, true, false) == 0); // arrived before it was ever held: never touched
        Hold h3; CHECK(hold_step(h3, 10, true, false) == 1 && hold_step(h3, 99, true, false) == 1 && hold_step(h3, 101, true, false) == 2 && hold_step(h3, 102, true, false) == 0); // a script that never speaks: 90 seconds
        Wait w6; int gone = 0; for (int s = 0; s < 90; ++s) gone += wait_step(w6, 600 + s, 1, s >= 70, true, false) == 1; CHECK(gone == 1); // a long load: the watch lasts as long as the picture does
        g_off = was_off;
    }
    { // more_files.inl: room for big maps
        using namespace more;
        // a store grows by what its line says, and never past what it can count
        CHECK(grown(52700, 300000) == 352700 && grown(0, 5) == 5 && grown(kMostPlaces - 10, 300000) == kMostPlaces - 10 && grown(kMostPlaces - 300000, 300000) == kMostPlaces);
        { // the ask is led to a function of ours, only when it is the call it knows; our function asks the game as before and adds
            auto* const code = static_cast<uint8_t*>(VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
            const uint64_t base = reinterpret_cast<uintptr_t>(code);
            int32_t way = 0x800 - (7 + 5);
            code[7] = 0xE8; // at +7, as the game's asks lie: not in one piece of eight bytes
            std::memcpy(code + 8, &way, 4);
            CHECK(!redirect(base + 7, base + 0x800, reinterpret_cast<void*>(kOnAsk[0])));  // the careful way refuses such a place
            CHECK(!lead(base + 7, base + 0x801, reinterpret_cast<void*>(kOnAsk[0])));      // it goes elsewhere
            CHECK(!lead(base + 8, base + 0x800, reinterpret_cast<void*>(kOnAsk[0])));      // no call there
            CHECK(!lead(16, 1, nullptr));
            CHECK(lead(base + 7, base + 0x800, reinterpret_cast<void*>(kOnAsk[0])));
            std::memcpy(&way, code + 8, 4);
            const uint8_t* const jump = code + 12 + way;
            void* to = nullptr;
            std::memcpy(&to, jump + 6, 8);
            CHECK(code[7] == 0xE8 && jump[0] == 0xFF && jump[1] == 0x25 && to == reinterpret_cast<void*>(kOnAsk[0]));
            CHECK(!lead(base + 7, base + 0x800, reinterpret_cast<void*>(kOnAsk[0])));      // only once: it is not the game's call any more
            g_ask = [](void*, uint32_t, uint32_t name, uint32_t usual) noexcept -> uint32_t { return name == 7 ? 52700 : usual; };
            g_more[0] = 65966, g_more[1] = 0;
            CHECK(kOnAsk[0](nullptr, 0, 7, 1) == 52700 + 65966 && g_usual[0] == 52700 && kOnAsk[1](nullptr, 0, 9, 1000) == 1000 && g_usual[1] == 1000);
            VirtualFree(code, 0, MEM_RELEASE);
        }
        // how many places more: what the map's folders hold of the kind and the room for building, never more than the most
        CHECK(more_for(kStores[0], 0) == 60000 && more_for(kStores[0], 5966) == 65966 && more_for(kStores[0], 449968) == 509968 && more_for(kStores[0], 500000) == kMostFiles && more_for(kStores[0], 0xFFFFFFFF) == kMostFiles);
        // a map may bring 524,288 loose files in all: what "stream" holds leaves so many for the second folder
        CHECK(most_of_second(0) == 524288 && most_of_second(9515) == 514773 && most_of_second(524288) == 0 && most_of_second(600000) == 0 && kMostSets * size_t{kASet} >= kMostFiles);
        CHECK(more_for(kStores[1], 1086) == 21086 && more_for(kStores[1], 60000) == 60000 && more_for(kStores[2], 1476) == 4476 && more_for(kStores[3], 204) == 3204);
        { // the files of a folder, counted by the kinds the stores are for
            wchar_t folder[MAX_PATH], file[MAX_PATH];
            GetTempPathW(MAX_PATH, folder);
            wcscat_s(folder, L"atlasvi_loader_test_kinds");
            CreateDirectoryW(folder, nullptr);
            for (const wchar_t* const name : {L"a.zdd", L"B.ZDD", L"c.ztd", L"d.zhdat", L"e.zbn", L"f.zdd.bak", L"zdd", L"g.ztyp"}) {
                swprintf_s(file, L"%s\\%s", folder, name);
                CloseHandle(CreateFileW(file, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr));
            }
            uint32_t files[kStoreCount]{0, 10, 0, 0}, every = 100;
            count_kinds(folder, files, &every);
            CHECK(files[0] == 2 && files[1] == 11 && files[2] == 1 && files[3] == 1 && every == 108); // added to what was counted before; all eight files count
            wcscat_s(folder, L"\\");
            count_kinds(folder, files); // with a backslash at its end too
            CHECK(files[0] == 4 && files[1] == 12);
            count_kinds(L"", files), count_kinds(L"Q:\\no\\such\\folder", files);
            CHECK(files[0] == 4 && files[3] == 2);
            for (const wchar_t* const name : {L"a.zdd", L"B.ZDD", L"c.ztd", L"d.zhdat", L"e.zbn", L"f.zdd.bak", L"zdd", L"g.ztyp"}) {
                folder[std::wcslen(folder) - 1] = 0;
                swprintf_s(file, L"%s\\%s", folder, name);
                DeleteFileW(file);
                wcscat_s(folder, L"\\");
            }
            folder[std::wcslen(folder) - 1] = 0;
            RemoveDirectoryW(folder);
        }
        { // a store of the usual make is full when its list has no free place
            uint8_t store[0xB0]{};
            const auto set = [&store](uint64_t at, uint32_t v) { std::memcpy(store + at, &v, 4); };
            CHECK(!store_full(store)); // not made yet
            set(kStorePlaces, 100), set(kStoreRoom, 100), set(kStoreFree, 5);
            CHECK(!store_full(store));
            set(kStoreFree, kNoneFree);
            CHECK(store_full(store));
            set(kStoreRoom, 99); // not that make: nothing is said about it
            CHECK(!store_full(store) && !store_full(nullptr));
        }
        { // the register of sets: where a set stands, and the highest number nobody has
            static uint64_t low[kLowSets], high[50];
            struct { uint16_t most, used; uint32_t unused; uint64_t a; uint64_t* low; uint64_t b; uint64_t* high; } sets{1050, 0, 0, 0, low, 0, high};
            CHECK(place_of(&sets, 0) == &low[0] && place_of(&sets, 999) == &low[999] && place_of(&sets, 1000) == &high[0] && place_of(&sets, 1049) == &high[49] && place_of(&sets, 1050) == nullptr);
            CHECK(free_number(&sets) == 1049);
            high[49] = 1;
            CHECK(free_number(&sets) == 1048);
            for (uint64_t& h : high) h = 1;
            CHECK(free_number(&sets) == 999);
            for (uint64_t& l : low) l = 1;
            CHECK(free_number(&sets) == 0);
            low[0] = 0; // set 0 is the game's own reader and never one of ours
            CHECK(free_number(&sets) == 0);
            low[5] = 0, sets.most = 1000;
            CHECK(free_number(&sets) == 5);
            sets.high = nullptr, sets.most = 1050, high[3] = 0; // no list for the higher sets
            CHECK(place_of(&sets, 1003) == nullptr && free_number(&sets) == 5);
        }
        { // a reader of ours is filled as the game fills its own, and knows which set it is
            auto* const r = static_cast<uint8_t*>(VirtualAlloc(nullptr, kSetBytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)); // as make_set takes it: all zero
            uint64_t games[1 + kTableBytes / 8];
            for (size_t i = 0; i < std::size(games); ++i) games[i] = 0x1000 + i;
            fill_reader(r, games + 1, 0x2222, 0x3333, kWhichSet[2]);
            const auto q = [r](size_t at) { uint64_t v; std::memcpy(&v, r + at, 8); return v; };
            const auto d = [r](size_t at) { uint32_t v; std::memcpy(&v, r + at, 4); return v; };
            const auto* const table = reinterpret_cast<const uint64_t*>(q(0));
            CHECK(reinterpret_cast<const uint8_t*>(table) == r + kReaderBytes + 8); // a table of its own
            CHECK(table[-1] == 0x1000 && table[0] == 0x1001 && table[kSlotPlace / 8] == 0x1001 + kSlotPlace / 8 && table[kTableBytes / 8 - 1] == 0x1000 + kTableBytes / 8); // the game's, copied
            CHECK(table[kSlotWhichSet / 8] == reinterpret_cast<uintptr_t>(kWhichSet[2]));                                                                             // but for this one
            g_numbers[2] = 12002;
            CHECK(reinterpret_cast<WhichSet>(table[kSlotWhichSet / 8])(nullptr) == 12002);
            CHECK(q(8) == 0x2222 && q(0x10) == reinterpret_cast<uintptr_t>(r) && d(0x18) == kOpen && d(0x1C) == kOpen);
            const auto* const open = reinterpret_cast<const Open*>(q(0x20));
            CHECK(open[0].handle == -1 && open[kOpen - 1].handle == -1 && reinterpret_cast<const uint8_t*>(open + kOpen) == r + kSetBytes); // room for 4,096 open files, all free, all inside
            CHECK(q(0x28) == ~0ull && q(kFirstBlock - sizeof(Open)) == ~0ull);                                                           // the built-in list is free too
            const auto* const first = reinterpret_cast<const uint8_t*>(q(kFirstBlock));
            uint64_t name = 0;
            std::memcpy(&name, first + 0x20, 8);
            CHECK(first == r + kBlockAt && d(kFiles) == 1 && name == 0x3333 && first[0x28] == 0xFF && q(kFirstBlock + 8) == 0); // one block, its first place is the empty one
            CHECK(reinterpret_cast<uintptr_t>(first) % 64 == 0 && first >= reinterpret_cast<const uint8_t*>(table) + kTableBytes && reinterpret_cast<const uint8_t*>(open) == first + kBlockBytes); // nothing lies over anything else
            VirtualFree(r, 0, MEM_RELEASE);
        }
        { // which sets and readers are ours
            g_sets[0] = {reinterpret_cast<uint8_t*>(uintptr_t{0x100}), 12004, 0}, g_sets[1] = {reinterpret_cast<uint8_t*>(uintptr_t{0x200}), 12003, 0};
            g_set_count = 2;
            CHECK(is_set(12004) && is_set(12003) && !is_set(0) && !is_set(12002) && is_reader(reinterpret_cast<void*>(uintptr_t{0x200})) && !is_reader(nullptr) && !is_reader(&g_sets));
            g_set_count = 0;
            CHECK(!is_set(12004) && !is_reader(reinterpret_cast<void*>(uintptr_t{0x100})));
        }
        // the kinds of files the second folder takes
        CHECK(wanted_kind(L"hash_0123456789abcdef.zdd") && wanted_kind(L"A.ZTD") && wanted_kind(L"x.zbn") && wanted_kind(L"x.y.zdr"));
        CHECK(!wanted_kind(L"x.zmap") && !wanted_kind(L"x.zhdat") && !wanted_kind(L"x.zmt") && !wanted_kind(L"zdd") && !wanted_kind(L"x.zdd.bak") && !wanted_kind(L""));
        { // is the world shown? never under the script's black picture; else the game is asked: no loading picture and the picture faded in
            Hand h;
            Plugin q;
            vise_host_api_v1 vise{};
            static uint64_t loading_now, faded_now;
            vise.invoke_native = [](void*, uint64_t name, vise_native_ctx_v1* c) -> vise_status_t { c->returns[0] = name == 0x61 ? loading_now : faded_now; return VISE_OK; };
            q.host = &vise;
            CHECK(world_shown(&q, h)); // nobody to ask and no black picture: shown
            h.loading = 0x61, h.faded_in = 0x62;
            loading_now = 1, faded_now = 1;
            CHECK(!world_shown(&q, h));
            loading_now = 0, faded_now = 0;
            CHECK(!world_shown(&q, h));
            faded_now = 0xFFFFFF01; // only the lowest byte is the answer
            CHECK(world_shown(&q, h));
            on_covered(nullptr, {}, view("{\"on\":true}"));
            h.covered = g_hand.covered;
            CHECK(g_hand.covered && !world_shown(&q, h));
            on_covered(nullptr, {}, view("{\"on\":false}"));
            CHECK(!g_hand.covered);
        }
    }
    std::printf(failed ? "%d check(s) FAILED\n" : "all checks passed\n", failed);
    return failed != 0;
}
