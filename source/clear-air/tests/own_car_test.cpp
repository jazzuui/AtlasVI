// a pretend game for own_car.hpp: a hilly ground, a player, cars
#define OWN_CAR_TEST
#define WIN32_LEAN_AND_MEAN
#include "../plugin/own_car.hpp"
#include <map>
#include <string>
#include <vector>
using namespace own_car;
static int hushed, riders; static uint64_t shown_calls; static int bad; static std::string logs; static std::vector<Car> pool; static V3 me{0, 0, 2}, inside_car{}; static bool black_now, dead_now, driving, sea; static V3 last_place{}; static int real_orders, failed_orders, moves; static float facing;
#define CHECK(x) do { if (!(x)) { ++bad; std::printf("WRONG line %d: %s\n", __LINE__, #x); } } while (0)
uint32_t own_car::cars(Car* out, uint32_t room) { uint32_t n = 0; for (auto& c : pool) if (n < room) out[n++] = c; return n; }
static float lift; // raises the whole land: a hill of 60 m, a mountain of 150 m
static float hill(float x, float y) { return lift + 20.f + 3.f * std::sin(x * 0.02f) + 2.f * std::cos(y * 0.03f); }
static uint64_t real(void* s, uint64_t, uint64_t, uint64_t) { V3 p; std::memcpy(&p, static_cast<uint8_t*>(s) + 0x20, 12); if (std::fabs(p.x) >= 32768.f) { ++failed_orders; return 7; } last_place = p; ++real_orders; return 9; }
static const char* names[] = {"", "PLAYER_PED_ID", "GET_ENTITY_COORDS", "IS_ENTITY_DEAD", "FADED", "HEADING", "GROUND_Z", "WATER", "OCCUPIED", "_SET_ENTITY_COORDS", "ON_GROUND", "IS_PED_IN", "ENTITY_VISIBLE", "ENTITY_COLLISION", "FREEZE", "ENTITY_MODEL", "DISPLAY_NAME", "TEXT_LABEL", "GET_PED_IN_VEHICLE_SEAT", "STOP_PED_SPEAKING", "BLIP_ADD_FOR_ENTITY", "BLIP_ADD_FOR_COORDS", "REMOVE_BLIP", "SET_BLIP_SPRITE", "SET_TEXT_BY_HASH", "DOES_BLIP_EXIST", "_BLIP_OVERRIDE_COLOUR", "BLIP_ADD_MODIFIER", "DELETE_VEHICLE", "BLIP_REMOVE_MODIFIER"};
struct Mark { uint64_t car; V3 at; uint32_t picture, words, colour = 0, more = 0; }; static std::map<uint32_t, Mark> marks; static uint32_t next_mark_id = 100;
static vise_status_t VISE_CALL t_name(void*, vise_str_view_t n, uint64_t* h) { std::string s(n.data, n.len); if (s.find("_CREATE_VEHICLE_FROM_SETUP") != s.npos) { *h = 30; return VISE_OK; } if (s.find("LOS_PROBE") != s.npos || s.find("SHAPE_TEST_RESULT") != s.npos) { *h = s.find("LOS_PROBE") != s.npos ? 33 : 34; return VISE_OK; } if (s.find("ENTITY_VELOCITY") != s.npos) { *h = s.find("::GET_") != s.npos ? 31 : 32; return VISE_OK; } for (int i = 1; i < 30; ++i) if (s.find(names[i]) != std::string::npos) { *h = i; if (i == 5 && s.find("_SET_") != std::string::npos) continue; return VISE_OK; } return VISE_ERR_NOT_FOUND; }
static float f(uint64_t v, int k = 0) { float o[2]; std::memcpy(o, &v, 8); return o[k]; }
static uint32_t rays; static float ray_x, road_x = 1e9f, road_z; static bool ray_hit; /* a road, which the question for the ground does not know */ static bool no_ground = false, can_listen = true; static std::map<uint64_t, int> still; static std::map<uint64_t, V3> speeds; static uint64_t made; // still: cars that are held
struct Call { uint64_t* args; uint64_t* answers; int32_t arg_count, answer_count; };
__declspec(noinline) static uint64_t vise_way(Call& c) { const uint64_t r = own_car::on_make(&c); made += 1; return r; }  // a mod asks through VISE
__declspec(noinline) static uint64_t game_way(Call& c) { const uint64_t r = own_car::on_make(&c); made += 1000; return r; } // one of the game's programs asks
static uint64_t real_make(void* p) { Call& c = *static_cast<Call*>(p); alignas(32) uint8_t s[0x60]{}; std::memcpy(s, c.args, sizeof s); c.answers[0] = own_car::on_order(s, 1, 2, 3); return 0; } // on it goes to the order
static vise_status_t VISE_CALL t_native(void*, uint64_t h, vise_native_ctx_v1* c)
{
    if (h == 30) { uint64_t args[14]{}; std::memcpy(args, c->args, sizeof args); Call k{args, c->returns, 14, 1}; c->return_count = 1; (void)vise_way(k); return VISE_OK; }
    if (h == 31) { CHECK(c->arg_count == 3); const V3 v = speeds[c->args[0]]; c->returns[0] = two(v.x, v.y); c->returns[1] = one(v.z); c->return_count = 2; return VISE_OK; }
    if (h == 32) { CHECK(c->arg_count == 4 && !still[c->args[0]]); std::memcpy(&speeds[c->args[0]], c->args + 2, 12); return VISE_OK; }
    if (h == 33) { CHECK(c->arg_count == 8 && c->args[4] == 17 && c->args[7] == 7); ray_x = f(c->args[0]); ray_hit = std::fabs(ray_x - road_x) < 3 && f(c->args[1]) >= road_z && f(c->args[3]) <= road_z; c->returns[0] = 0xABCD00000000ull | ++rays; c->return_count = 1; return VISE_OK; }
    if (h == 34) { CHECK(c->arg_count == 6 && c->args[0] == rays); *reinterpret_cast<int32_t*>(c->args[1]) = ray_hit; reinterpret_cast<float*>(c->args[2])[2] = road_z; c->returns[0] = 2; c->return_count = 1; return VISE_OK; }
    c->return_count = 1; auto* a = c->args; auto* r = c->returns;
    switch (h) {
    case 1: r[0] = 5; r[1] = 6; c->return_count = 2; break;
    case 2: r[0] = two(me.x, me.y); r[1] = one(me.z); c->return_count = 2; break;
    case 3: r[0] = dead_now; break;
    case 4: r[0] = black_now; break;
    case 5: r[0] = one(facing); break;
    case 6: { const float x = f(a[0]), y = f(a[0], 1), z = f(a[1]), g0 = sea ? -30.f : hill(x, y); if (z < g0 || no_ground) { r[0] = 0; break; } *reinterpret_cast<float*>(a[2]) = g0; reinterpret_cast<float*>(a[3])[2] = 0.98f; r[0] = 1; break; }
    case 7: *reinterpret_cast<float*>(a[2]) = 0.f; r[0] = 1; break;
    case 8: r[0] = 0; for (auto& p : pool) if (std::hypot(p.at.x - f(a[0]), p.at.y - f(a[0], 1)) < 4 && std::fabs(p.at.z - f(a[1])) < 4) r[0] = 1; break;
    case 9: ++moves; CHECK(c->arg_count == 8); for (auto& p : pool) if (p.h.a == a[0]) p.at = {f(a[2]), f(a[2], 1), f(a[3])}; break;
    case 10: CHECK(c->arg_count == 5); break;
    case 11: r[0] = driving; break;
    case 12: shown_calls = shown_calls * 10 + 1 + a[2]; break;
    case 13: CHECK(c->arg_count == 5); break;
    case 14: CHECK(c->arg_count == 3); still[a[0]] = static_cast<int>(a[2]); break;
    case 15: r[0] = a[0] == 500 ? 0x8EA8FC103C513F9A : 0xAABB; break;
    case 18: CHECK(a[0] == 500 && c->arg_count == 3); r[0] = 600; r[1] = 1; c->return_count = 2; break;
    case 19: CHECK(a[0] == 600 && c->arg_count == 3); ++hushed; break;
    case 20: CHECK(c->arg_count == 8 && a[0] == 0x85C4987B && a[2] == 1); marks[++next_mark_id] = {a[1], {}, 0, 0}; r[0] = next_mark_id; break;
    case 21: CHECK(c->arg_count == 3 && a[0] == 0x85C4987B); marks[++next_mark_id] = {0, {f(a[1]), f(a[1], 1), f(a[2])}, 0, 0}; r[0] = next_mark_id; break;
    case 22: CHECK(marks.erase(*reinterpret_cast<uint32_t*>(a[0])) == 1); break;
    case 23: marks.at(static_cast<uint32_t>(a[0])).picture = static_cast<uint32_t>(a[1]); marks.at(static_cast<uint32_t>(a[0])).colour = 0; break;
    case 24: marks.at(static_cast<uint32_t>(a[0])).words = static_cast<uint32_t>(a[1]); break;
    case 29: CHECK(marks.at(static_cast<uint32_t>(a[0])).more == a[1]); marks.at(static_cast<uint32_t>(a[0])).more = 0; break;
    case 26: CHECK(c->arg_count == 3 && a[1] == (a[2] ? 1u : 0u)); marks.at(static_cast<uint32_t>(a[0])).colour = static_cast<uint32_t>(a[2]); break;
    case 27: marks.at(static_cast<uint32_t>(a[0])).more = static_cast<uint32_t>(a[1]); break;
    case 25: r[0] = marks.count(static_cast<uint32_t>(a[0])); break;
    case 16: CHECK(a[0] == 0xAABB); r[0] = 0x1234; break;
    case 17: CHECK(a[0] == 0x1234 && a[2] == 255); std::strcpy(reinterpret_cast<char*>(a[1]), "Red\" car"); break;
    }
    return VISE_OK;
}
static int told, here, lost; static std::string list; static vise_event_fn list_fn, hide_fn, ride_fn, goes_fn, back_fn; static int events;
static vise_status_t VISE_CALL t_emit(void*, vise_str_view_t n, vise_str_view_t t, uint32_t) { const std::string name(n.data, n.len), x(t.data, t.len); if (name == "clearair:cars") list = x; else if (name == "clearair:scooter?") ++riders; else { CHECK(name == "atlasvi:say"); if (x == "{\"text\":\"Your car can't come here, it needs flat, dry ground nearby\",\"seconds\":5}") ++told; else if (x == "{\"text\":\"Your car couldn't be brought here\",\"seconds\":5}") ++lost; else { CHECK(x == "{\"text\":\"Your car is here\",\"seconds\":4}"); ++here; } } return VISE_OK; }
static vise_status_t VISE_CALL t_sub(void*, vise_str_view_t n, vise_event_fn f, void*, vise_handle_t*) { ++events; const std::string w(n.data, n.len); (w == "clearair:list" ? list_fn : w == "clearair:hide" ? hide_fn : w == "atlasvi:swap" ? goes_fn : w == "atlasvi:swapped" ? back_fn : ride_fn) = f; return VISE_OK; }
static vise_status_t VISE_CALL t_unsub(void*, vise_handle_t) { --events; return VISE_OK; }
static void hide(const char* t) { hide_fn(nullptr, {}, {t, std::strlen(t)}); }
static void VISE_CALL t_log(void*, vise_log_level_t, vise_str_view_t m) { logs.append(m.data, m.len); logs += '\n'; }
static uint64_t real_area(void* c) { *static_cast<uint64_t**>(c)[1] = 77; return 0; }
static uint64_t area(uint32_t name) { uint64_t a = name, r = 5; uint64_t* c[3] = {&a, &r, nullptr}; (void)on_area(c); return r; }
// the game's search for a place on a road: finds nothing by itself
alignas(16) static uint8_t record[0x200]; static uint32_t searches; static std::vector<std::vector<uint8_t>> got;
uint8_t* own_car::test_record(uint32_t id) { CHECK(id == searches); return record; }
static uint32_t real_search(const uint8_t*) { return ++searches; }
static uint64_t real_found(uint32_t, void*) { uint32_t n; const uint8_t* l; std::memcpy(&n, record + 0x12C, 4); std::memcpy(&l, record + 0x130, 8); got.clear(); for (uint32_t i = 0; i < n; ++i) got.emplace_back(l + i * 0x50, l + i * 0x50 + 0x50); return n != 0; }
static uint64_t real_since(void* c) { *reinterpret_cast<int32_t*>((*static_cast<uint64_t**>(c))[5]) = 0; return 0; }
static uint64_t real_unlocked(void* c) { *static_cast<uint64_t**>(c)[1] = 0; return 0; }
static uint64_t real_volumes(void* c) { *static_cast<uint64_t**>(c)[1] = 1; return 0; }
static uint64_t owned = 55; // the list of the player's estates, as the game hands it out; 0: they have none
static uint64_t real_estates(void* c) { *static_cast<uint64_t**>(c)[1] = owned; return 0; }
static uint64_t estates() { uint64_t a = 0, r = 5; uint64_t* c[3] = {&a, &r, nullptr}; (void)on_estates(c); return r; }
static bool search(uint32_t kind, V3 around, V3& at, V3& way)
{
    alignas(16) uint8_t w[0xC0]{}; std::memcpy(w + 0x10, &around, 12); std::memcpy(w + 0x20, &kind, 4);
    const uint32_t id = on_search(w); void* out = nullptr; const bool any = on_found(id, &out) != 0; uint32_t n; std::memcpy(&n, record + 0x12C, 4); CHECK(n == 0);
    if (any) { CHECK(got.size() == 1); std::memcpy(&at, got[0].data(), 12); std::memcpy(&way, got[0].data() + 0x10, 12); } return any;
}
static int free_calls(uint32_t day, int used) { int32_t v[5]{}; uint64_t a[7] = {day + 40000u, day}; for (int i = 0; i < 5; ++i) a[2 + i] = reinterpret_cast<uint64_t>(&v[i]); uint64_t r; uint64_t* c[3] = {a, &r, nullptr}; on_since(c); uint64_t u = 0x01BAD7D5; uint64_t* d[3] = {&u, &r, nullptr}; on_unlocked(d); return v[3] > 0 ? 3 : 3 - used; }
static uint64_t zone(V3 at) { alignas(16) uint8_t q[0x40]{}; const float reach = 20.f; std::memcpy(q, &at, 12); std::memcpy(q + 0x20, &reach, 4); uint64_t a[2] = {reinterpret_cast<uint64_t>(q), 0}, r = 0; uint64_t* c[3] = {a, &r, nullptr}; on_volumes(c); return r; }
static std::map<uint64_t, int> asks; // every place is busy at the first try
static vise_status_t VISE_CALL t_hook(void*, const vise_hook_desc_v1* d, vise_handle_t*) {
    if (++asks[d->target_rva] == 1) return VISE_ERR_UNAVAILABLE;
    const std::map<uint64_t, void*> more = {{0x015A8D30, reinterpret_cast<void*>(&real_search)}, {0x01899D90, reinterpret_cast<void*>(&real_found)}, {0x03CD16F0, reinterpret_cast<void*>(&real_since)}, {0x044CB870, reinterpret_cast<void*>(&real_unlocked)}, {0x04A81AE0, reinterpret_cast<void*>(&real_volumes)}, {0x0445DCA0, reinterpret_cast<void*>(&real_estates)}};
    if (more.count(d->target_rva)) { *d->original = more.at(d->target_rva); return VISE_OK; }
    if (d->target_rva == 0x04A80260) { if (!can_listen) return VISE_ERR_UNAVAILABLE; *d->original = reinterpret_cast<void*>(&real_make); return VISE_OK; }
    if (d->target_rva == 0x03C19880) { *d->original = reinterpret_cast<void*>(&real_area); return VISE_OK; } CHECK(d->target_rva == 0x04AB82C0); *d->original = reinterpret_cast<void*>(&real); return VISE_OK; }
static vise_status_t VISE_CALL t_unhook(void*, vise_handle_t) { return VISE_OK; }
static void pass(double s, bool on = true) { for (int k = 0; k < s * 60; ++k) own_car::tick(on, 1.0 / 60); }
static uint64_t order(V3 p, uint32_t number = 5) { alignas(32) uint8_t s[0x60]{}; std::memcpy(s, &number, 4); std::memcpy(s + 0x20, &p, 12); const auto r = on_order(s, 1, 2, 3); V3 q; std::memcpy(&q, s + 0x20, 12); CHECK(q.x == p.x); return r; }
static float beside_me(const V3& p) { return std::hypot(p.x - me.x, p.y - me.y); }
int main()
{
    vise_host_api_v1 h{}; h.size = sizeof h; h.log = t_log; h.register_hook = t_hook; h.unregister_hook = t_unhook; h.resolve_native_name = t_name; h.invoke_native = t_native; h.emit_event = t_emit; h.subscribe_event = t_sub; h.unsubscribe_event = t_unsub;
    begin(&h); CHECK(g.hooked && events == 5); CHECK(g.everywhere && g.making && g.more == 63 && asks.size() == 9); for (const auto& a : asks) CHECK(a.second == 2);
    list_fn(nullptr, {}, {}); pass(0.1, false); CHECK(list == "{\"cars\":[]}"); list.clear(); // answered in the ordinary game too
    const V3 old{-500, 2000, 2};
    pass(1, false); CHECK(order(old) == 9 && real_orders == 1);              // the ordinary game: untouched
    CHECK(estates() == 55);
    CHECK(area(0xCCF31A70) == 77);                                           // the app's own area stays in the ordinary game
    me = {-500, 2000, 22}; black_now = true; pass(3); CHECK(area(0xCCF31A70) == 0 && area(0x1234) == 77);
    CHECK(order(old) == 7); // loading: refused
    black_now = false; pass(4); CHECK(order(old) == 7); CHECK(order({-200, 2010, 3}) == 7);
    me = {100, 100, hill(100, 100) + 1}; pass(10); for (int i = 0; i < 500; ++i) CHECK(order(old) == 7); // it asks again and again
    CHECK(failed_orders == 503); CHECK(order({3000, 3000, 2}) == 7);          // another old place, far away
    pool.push_back({{77, 1}, {130, 100, hill(130, 100)}});                    // somebody else's car
    CHECK(free_calls(864000 + 5, 3) == 0 && free_calls(864000 + 5, 3) == 3 && free_calls(864000 + 5000, 3) == 0 && free_calls(864000 + 5000, 3) == 0); // learned at the first look; other times are left alone
    V3 at{}, way{};
    const auto under = [&] { return V3{me.x, me.y, -21}; };             // where the game lets a called car wait: 21 m under the sea, however high the player stands
    const auto beneath = [&] { return V3{me.x, me.y, me.z - 21}; };     // and as it was read at first: 21 m under the player
    CHECK(!search(1, me, at, way) && !search(1, me, at, way));                // nobody was called: no answer
    const char off[] = "{\"on\": false}", on[] = "{\"on\":true}"; ride_fn(nullptr, {}, {off, sizeof off - 1}); pass(1);
    // a call: the car waits under the player, and nobody else moves it
    V3 u = under(); CHECK(order(u) == 9 && last_place.z == u.z); pool.push_back({{78, 1}, u}); pass(3);
    CHECK(marks.empty() && moves == 0 && here == 0 && told == 0 && g.called[0].waits > 0 && list.find("Red car") == list.npos);
    CHECK(!search(1, me, at, way) && !search(2, me, at, way) && !search(8, me, at, way) && !search(1, {me.x + 90, me.y, me.z}, at, way)); // the first one, other kinds, other places
    CHECK(search(1, me, at, way)); CHECK(beside_me(at) < 12 && beside_me(at) > 5 && std::fabs(at.z - hill(at.x, at.y)) < 0.1f); CHECK(std::fabs(std::hypot(way.x, way.y) - 1.f) < 0.01f && std::fabs(way.x * (at.x - me.x) + way.y * (at.y - me.y)) < 0.05f);
    CHECK(zone(at) == 0 && zone({at.x + 5, at.y, at.z}) == 1);
    const V3 one_ = at; pass(0.3); CHECK(search(1, me, at, way) && flat(at, one_) > 3.9f); pass(0.3);                  // not taken: another place
    pool[1].at = {at.x, at.y, at.z + 0.6f}; pass(0.3); CHECK(moves == 0 && here == 1 && list.find("{\"cars\":[{\"id\":1,\"name\":\"Red car\",\"hidden\":false,\"x\":") == 0);
    CHECK(!search(1, me, at, way) && zone(at) == 1); pass(5); CHECK(here == 1 && moves == 0);
    CHECK(marks.size() == 1 && marks.begin()->second.car == 78 && marks.begin()->second.picture == 0x682549AA && marks.begin()->second.words == 0x1234);
    marks.clear(); pass(1.3); CHECK(marks.size() == 1); // the game dropped it: made again
    hide("{\"id\":1,\"hidden\":true}"); pass(0.3); CHECK(shown_calls == 1 && list.find("\"hidden\":true") != list.npos); hide("{\"id\":9,\"hidden\":false}"); hide("nonsense"); pass(0.3); CHECK(shown_calls == 1);
    hide("{\"id\": 0, \"hidden\": false}"); pass(0.3); CHECK(shown_calls == 12 && list.find("\"hidden\":true") == list.npos);
    driving = true; hide("{\"id\":0,\"hidden\":true}"); pass(0.3); CHECK(shown_calls == 12); driving = false; // not the one they sit in
    driving = true; for (int i = 0; i < 200; ++i) { pool[1].at.x += 5; me.x += 5; pass(0.1); } CHECK(moves == 0 && marks.empty()); // driven: the arrow is there
    driving = false; me = {400, 420, hill(400, 420) + 1}; pass(3); CHECK(moves == 0 && marks.size() == 1);         // walked away from it
    // called once more, while hidden
    hide("{\"id\":0,\"hidden\":true}"); pass(0.3); CHECK(shown_calls == 121); shown_calls = 0; g.said = 0;
    pool[1].at = under(); pass(0.3); CHECK(g.called[0].waits > 0 && moves == 0); CHECK(!search(1, me, at, way) && search(1, me, at, way)); pool[1].at = at; pass(0.3);
    CHECK(here == 2 && shown_calls == 2 && list.find("\"hidden\":true") == list.npos && beside_me(pool[1].at) < 12);
    pool.pop_back(); pass(1); CHECK(!g.called[0].h && marks.empty() && list == "{\"cars\":[]}");
    // open sea: the reason once, no place, the game takes it back; then ashore
    sea = true; me = {5000, 5000, 0}; pass(1); CHECK(order(under()) == 9); pool.push_back({{79, 1}, under()}); pass(0.3); CHECK(told == 1);
    for (int i = 0; i < 9; ++i) { CHECK(!search(1, me, at, way)); pass(0.5); } CHECK(told == 1 && moves == 0); pool.pop_back(); pass(0.3); CHECK(g.bring == 0.0 && !g.called[0].h && told == 1 && here == 2 && lost == 0);
    CHECK(logs.find("took the called car back (searches of this call: 9 followed, 0 answered, 8 without ground, 0 went by; lists of estates held back: 0)") != logs.npos && logs.find("got no answer: no dry") != logs.npos);
    sea = false; me.z = hill(5000, 5000) + 1; pass(1); CHECK(order(under()) == 9); pool.push_back({{80, 1}, under()}); pass(0.3); CHECK(!search(1, me, at, way) && search(1, me, at, way));
    CHECK(order(at) == 9); pool.back() = {{82, 1}, at}; g.said = 0; pass(0.5); CHECK(here == 3 && g.called[1].h.a == 82 && !g.called[0].h && told == 1);    // the game makes it anew there
    dead_now = true; pass(1); CHECK(order(under()) == 7 && order(beneath()) == 7); dead_now = false; pass(10); CHECK(order(beneath()) == 9); pass(125); CHECK(g.bring <= 0.0);
    list.clear(); pass(1, false); CHECK(order(old) == 9 && list == "{\"cars\":[]}" && free_calls(864000 + 5, 3) == 0);                 // back home: all as it was
    // high ground: a called car waits 21 m under the sea there too, so it comes on a hill of 26 m (where it was refused once), of 60 m and on a mountain of 150 m
    for (const float top : {25.8f, 60.f, 150.f}) {
        lift = 0; lift = top - 1 - hill(2000, 2000); me = {2000, 2000, top}; pool.clear(); pass(20); CHECK(std::fabs(hill(me.x, me.y) + 1 - top) < 0.01f && marks.empty());
        const int here0 = here, told0 = told, moves0 = moves; const size_t said0 = logs.size(); g.said = 0;
        if (top > 50) { CHECK(order({me.x, me.y, 3}, 9) == 7); CHECK(order({me.x, me.y, top - 50}, 9) == 7); } // a parked car of the save right under the player, at the old land's height: no call
        pass(0.2); CHECK(order(under(), 9) == 9 && last_place.z == -21); pool.push_back({{600, 1}, under()}); pass(0.3); CHECK(g.called[0].h.a == 600 && g.called[0].waits > 0);
        CHECK(logs.find("at (2000, 2000, -21) was called", said0) != logs.npos && logs.find("at (2000, 2000, -21) held back", said0) == logs.npos);
        CHECK(!search(1, me, at, way) && search(1, me, at, way)); CHECK(beside_me(at) < 12 && beside_me(at) > 5 && std::fabs(at.z - hill(at.x, at.y)) < 0.1f && std::fabs(at.z - top) < 6);
        pool[0].at = {at.x, at.y, at.z + 0.6f}; pass(0.3); CHECK(here == here0 + 1 && told == told0 && moves == moves0 && g.called[0].waits == 0); pass(1); CHECK(marks.size() == 1 && marks.begin()->second.car == 600);
        // called once more while it stands there: it waits under the player again, nobody else moves it, and it comes back up
        g.said = 0; pool[0].at = under(); pass(0.3); CHECK(g.called[0].waits > 0 && moves == moves0 && marks.empty()); CHECK(!search(1, me, at, way) && search(1, me, at, way)); pool[0].at = at; pass(0.3);
        CHECK(here == here0 + 2 && told == told0 && moves == moves0 && g.called[0].waits == 0 && beside_me(pool[0].at) < 12); pass(1); CHECK(marks.size() == 1);
        pass(1, false); pool.clear(); CHECK(marks.empty() && list == "{\"cars\":[]}");
    }
    lift = 0;
    // left far behind, put away by the game, made again when the player comes back
    me = {3000, 3000, hill(3000, 3000) + 1}; pool.clear(); pass(20); CHECK(order(under(), 7) == 9); pool.push_back({{90, 1}, under()}); pass(0.3); CHECK(!search(1, me, at, way) && search(1, me, at, way)); pool[0].at = at; pass(0.3);
    const std::string kept = list.substr(0, list.find(",\"x\"")); const V3 home = pool[0].at; CHECK(kept.find("\"hidden\":false") != kept.npos);
    me = {5000, 3000, hill(5000, 3000) + 1}; pass(1); pool.clear(); pass(1); CHECK(list.find(kept) == 0 && !g.called[0].h && marks.size() == 1 && !marks.begin()->second.car && flat(marks.begin()->second.at, home) < 0.1f); // still in the list
    CHECK(order({2500, 3000, 5}, 8) == 7 && order({2500, 3000, 5}, 7) == 7);                                                                 // another car, another place: no
    hide("{\"id\":0,\"hidden\":true}"); pass(0.3); CHECK(list.find("\"hidden\":true") != list.npos); shown_calls = 0;
    me = {3100, 3000, hill(3100, 3000) + 1}; pass(1); const int t0 = told, h0 = here; CHECK(order(home, 7) == 9); pool.push_back({{91, 1}, home}); pass(0.3);
    CHECK(g.called[0].h.a == 91 && g.called[0].waits == 0 && shown_calls == 1 && told == t0 && here == h0 && list.find("\"hidden\":true") != list.npos && std::count(list.begin(), list.end(), 'R') == 1); pass(1); CHECK(marks.size() == 1 && marks.begin()->second.car == 91);
    CHECK(!search(1, me, at, way) && !search(1, me, at, way)); list.clear(); pass(1, false); CHECK(list == "{\"cars\":[]}" && marks.empty()); here = 3; riders = 1;
    // the rider: seen, then not seen
    ride_fn(nullptr, {}, {on, sizeof on - 1});
    CHECK(riders == 1); me = {7000, 7000, hill(7000, 7000) + 1}; pool.clear(); pass(20); CHECK(riders == 2); g.said = 0; const int m0 = moves; hushed = 0;
    CHECK(order(under()) == 9 && order({0, 0, -11}, 0x3C513F9A) == 9);
    pool.push_back({{500, 1}, {7002, 7000, -30}}); pool.push_back({{81, 1}, under()}); pass(0.3); CHECK(g.called[0].h.a == 81 && g.rider.a == 500 && moves == m0 && hushed == 0); // the scooter is not taken for the car
    CHECK(!search(1, me, at, way) && search(1, me, at, way)); CHECK(-std::sin(facing) * (at.x - me.x) + std::cos(facing) * (at.y - me.y) < 0); // behind the player: out of sight
    pool[1].at = at; pass(0.3); CHECK(here == 4 && moves == m0); pool.erase(pool.begin()); pass(0.3); CHECK(!g.rider);
    ride_fn(nullptr, {}, {off, sizeof off - 1}); pool.clear(); pass(0.3);
    CHECK(order(under()) == 9 && order({0, 0, -11}, 0x3C513F9A) == 9); pass(0.1);
    pool.push_back({{500, 1}, {7003, 7000, 20}}); const int m1 = moves; pass(0.3); CHECK(hushed == 1 && moves == m1 + 1 && pool.back().at.z > 400); pass(3); CHECK(hushed == 1);
    pool.back().at = {7003, 7000, 20}; pass(0.3); CHECK(hushed == 2 && pool.back().at.z > 400); CHECK(list.find("\"hidden\":true") == list.npos);
    // two cars, one for each character: the latest blue, the other grey; a third takes the place (and the number) of an earlier one, which the game puts away itself, near or far
    {
        const auto colour = [&](uint64_t car) { for (auto& [id, m] : marks) if (m.car == car) { CHECK(m.words == 0x1234 && (m.more == 0x4BDC0561) == (m.colour == 0xA095ABAB)); return m.colour ? m.colour : 0x2799C363u; } return 0u; };
        const auto call = [&](uint64_t car, uint32_t number, uint64_t instead = 0) {
            g.said = 0; CHECK(order(under(), number) == 9); pass(0.1); std::erase_if(pool, [&](const Car& q) { return q.h.a == instead; }); pass(0.1);
            pool.push_back({{car, 1}, under()}); pass(0.3); V3 to{}, w{}; CHECK(!search(1, me, to, w) && search(1, me, to, w)); pool.back().at = to; pass(0.5); };
        const auto count = [&] { return std::count(list.begin(), list.end(), 'R'); };
        pass(1, false); pool.clear(); pass(1, false); me = {9000, 9000, hill(9000, 9000) + 1}; pass(12); CHECK(marks.empty());
        call(101, 21); CHECK(marks.size() == 1 && colour(101) == 0x2799C363);
        call(102, 22); CHECK(marks.size() == 2 && colour(101) == 0xA095ABAB && colour(102) == 0x2799C363 && count() == 2);
        call(103, 21, 101); CHECK(marks.size() == 2 && !colour(101) && colour(102) == 0xA095ABAB && colour(103) == 0x2799C363 && count() == 2);
        me = {9200, 9000, hill(9200, 9000) + 1}; pass(1);
        call(104, 21, 103); CHECK(marks.size() == 2 && !colour(103) && colour(102) == 0xA095ABAB && colour(104) == 0x2799C363 && count() == 2);
        me = {12000, 9000, hill(12000, 9000) + 1}; pass(1); pool.clear(); pass(1); CHECK(marks.size() == 2 && count() == 2); // both left behind: they stay on the map
        call(105, 22); CHECK(marks.size() == 2 && count() == 2 && colour(105) == 0x2799C363); int grey = 0; for (auto& [id, m] : marks) grey += m.colour == 0xA095ABAB; CHECK(grey == 1);
        // both far away again; the game wants one back beside where it stood, under another number
        const V3 stood = pool.back().at; pass(1); me = {20000, 9000, hill(20000, 9000) + 1}; pass(1); pool.clear(); pass(1); CHECK(marks.size() == 2 && count() == 2);
        me = {12000, 9060, hill(12000, 9060) + 1}; pass(1); const V3 near_it{stood.x + 2, stood.y + 2, stood.z};
        CHECK(order({stood.x + 40, stood.y, stood.z}, 99) == 7); CHECK(order(near_it, 99) == 9); pool.push_back({{106, 1}, near_it}); pass(0.5); CHECK(marks.size() == 2 && count() == 2 && colour(106) == 0x2799C363);
        // two that stood side by side come back at once, both under one number, in either order, beside a car of somebody else that stands there already
        for (int turn = 0; turn < 3; ++turn) {
            pass(1, false); pool.clear(); marks.clear(); pass(1, false); me = {15000, 9000, hill(15000, 9000) + 1}; pass(12); CHECK(marks.empty() && count() == 0);
            call(201, 31); call(202, 32); if (turn == 1) { pool[1].at = {pool[0].at.x + 2.6f, pool[0].at.y, pool[0].at.z}; pass(1); } const V3 one = pool[0].at, two_ = pool[1].at; CHECK(pool.size() == 2 && flat(one, two_) > (turn == 1 ? 2.5f : 3.9f) && flat(one, two_) < 30.f); // once parked door to door
            const uint32_t first_id = g.called[0].id, second_id = g.called[1].id; if (turn == 2) { hide(("{\"id\":" + std::to_string(first_id) + ",\"hidden\":true}").c_str()); pass(0.3); }
            me = {19000, 9000, hill(19000, 9000) + 1}; pass(1); pool.clear(); pass(1); CHECK(marks.size() == 2 && count() == 2 && !g.called[0].h && !g.called[1].h);
            pool.push_back({{300, 1}, {one.x + 2.5f, one.y, one.z}});                // a car made with the editor, for example
            me = {15150, 9000, hill(15150, 9000) + 1}; pass(1); const int moved = moves, told_here = here;
            const V3 a = turn ? two_ : one, b = turn ? one : two_;
            CHECK(order(a, 31) == 9 && order(b, 31) == 9); if (turn == 1) pass(0.5); CHECK(count() == 2 && marks.size() == 2);
            pool.push_back({{turn ? 204ull : 203ull, 1}, a}); if (turn == 1) pass(0.3); pool.push_back({{turn ? 203ull : 204ull, 1}, b}); pass(1.5);
            CHECK(moves == moved && here == told_here && count() == 2 && marks.size() == 2 && colour(203) == 0xA095ABAB && colour(204) == 0x2799C363);
            int right = 0; for (const Called& k : g.called) if (k.h) right += k.waits == 0 && ((k.h.a == 203 && k.id == first_id && k.number == 31) || (k.h.a == 204 && k.id == second_id && k.number == 32)); CHECK(right == 2);
            CHECK((list.find("\"hidden\":true") != list.npos) == (turn == 2));
            for (const State::Left& k : g.left) CHECK(!k.number);
            // and away and back a second time
            me = {19000, 9000, hill(19000, 9000) + 1}; pass(1); std::erase_if(pool, [](const Car& q) { return q.h.a != 300; }); pass(1); CHECK(marks.size() == 2 && count() == 2);
            me = {15150, 9000, hill(15150, 9000) + 1}; pass(1); CHECK(order(one, 31) == 9); pass(31); CHECK(logs.find("was not made again") != logs.npos && count() == 2 && marks.size() == 2); // the game did not manage it: asked for once more it may
            CHECK(order(one, 31) == 9); pool.push_back({{205, 1}, one}); pass(1); CHECK(colour(205) == 0xA095ABAB && marks.size() == 2 && count() == 2);
            // a call goes on while the other one comes back
            CHECK(order(two_, 31) == 9 && order(under(), 33) == 9); pool.push_back({{207, 1}, under()}); pool.push_back({{206, 1}, two_}); pass(0.5); V3 to{}, w{}; CHECK(!search(1, me, to, w) && search(1, me, to, w));
            for (Car& q : pool) if (q.h.a == 207) q.at = to; pass(1.5); CHECK(colour(207) == 0x2799C363 && colour(206) == 0xA095ABAB && colour(205) == 0xA095ABAB && marks.size() == 3 && count() == 3);
        }
    }
    // an estate of the old land: the game would search around a far place of its own, or around the player at a height of its own. While the car is called the estates do not count,
    // and such a search is answered as well
    {
        pass(1, false); pool.clear(); marks.clear(); pass(1, false); me = {1900, 1465, hill(1900, 1465) + 1}; pass(12); CHECK(estates() == 55); // nobody is called: the game hears its own answer
        const int here0 = here, told0 = told; const size_t said0 = logs.size(); g.said = 0; V3 to{}, w{};
        CHECK(order(under(), 41) == 9); CHECK(estates() == 0 && estates() == 0); owned = 0; CHECK(estates() == 0); owned = 55; pool.push_back({{401, 1}, under()}); pass(0.3);
        CHECK(!search(1, me, to, w));                                                                                  // the first one
        CHECK(!search(1, {me.x + 90, me.y, me.z}, to, w) && !search(1, {1971.1f, 1549.5f, 40.f}, to, w));             // not the call's
        CHECK(search(1, {1971.1f, 1549.5f, 3.5f}, to, w) && beside_me(to) < 12 && beside_me(to) > 5); pass(0.3);      // 110 m away: the estate's own place
        CHECK(search(1, {me.x, me.y, 2.8964f}, to, w) && beside_me(to) < 12 && std::fabs(to.z - hill(to.x, to.y)) < 0.1f); pass(0.3); // 18 m lower: another estate's height
        CHECK(search(1, {-48.528f, -941.677f, 9.514f}, to, w)); pass(0.3); CHECK(search(1, {-2889.6f, 4597.5f, 24.1f}, to, w) && beside_me(to) < 30);
        pool.back().at = to; pass(0.5); CHECK(here == here0 + 1 && told == told0 && lost == 0 && g.called[0].waits == 0 && g.bring == 0.0); CHECK(estates() == 55); // it stands: the estates count again
        CHECK(logs.find("the old land's estates do not count while the car is called", said0) != logs.npos && logs.find("a search went by during the call: around (1990.0, 1465.0, ", said0) != logs.npos);
        size_t lines = 0; for (size_t i = logs.find("do not count", said0); i != logs.npos; i = logs.find("do not count", i + 1)) ++lines; CHECK(lines == 1);
        // every search goes by and the game takes the car back: the player hears of it once, and the log says what was seen
        me = {2400, 1465, hill(2400, 1465) + 1}; pass(1); g.said = 0; const size_t said1 = logs.size();
        CHECK(order(under(), 42) == 9); pool.push_back({{402, 1}, under()}); pass(0.3); for (int i = 0; i < 5; ++i) { CHECK(!search(1, {me.x + 110, me.y, me.z}, to, w)); pass(0.2); }
        pool.pop_back(); pass(0.3); CHECK(lost == 1 && told == told0 && here == here0 + 1 && g.bring == 0.0);
        CHECK(logs.find("took the called car back (searches of this call: 0 followed, 0 answered, 0 without ground, 5 went by; lists of estates held back: 0)", said1) != logs.npos);
        lines = 0; for (size_t i = logs.find("a search went by", said1); i != logs.npos; i = logs.find("a search went by", i + 1)) ++lines; CHECK(lines == 3); // not more than three lines a call
        pass(1, false); pool.clear(); CHECK(estates() == 55);
    }
    // a mod makes a car: through the same call as the game's programs, and it is not one of the save's
    {
        const auto make = [&](V3 p, bool mod, uint32_t number = 77) { uint64_t a[14]{}, r = 0; std::memcpy(a, &number, 4); std::memcpy(reinterpret_cast<uint8_t*>(a) + 0x20, &p, 12); Call c{a, &r, 14, 1}; (void)(mod ? vise_way(c) : game_way(c)); return r; };
        pool.clear(); marks.clear(); me = {25000, 9000, hill(25000, 9000) + 1}; pass(12); CHECK(g.learned && g_mod_way.load() && logs.find("cars that mods make are told from those of the save") != logs.npos);
        const V3 near_{me.x + 6, me.y, me.z}, far_{me.x + 900, me.y, 3}; const int real0 = real_orders;
        CHECK(make(near_, true) == 9 && make(far_, true) == 9 && real_orders == real0 + 2); CHECK(make(near_, false) == 7 && make(far_, false) == 7 && real_orders == real0 + 2); CHECK(make(near_, true) == 9); // also where the game was refused before
        pass(1); CHECK(g.called[0].h.a == 0 && marks.empty() && logs.find("a mod makes a car") != logs.npos); CHECK(make({me.x, me.y, -21}, false, 5) == 9 && g.bring > 0); pass(125); CHECK(g.bring <= 0); // a call goes its way as before
        // nobody knows who asks: the place decides
        void* const known_way = g_mod_way.exchange(nullptr); me = {26000, 9000, hill(26000, 9000) + 1}; pass(12); CHECK(make({me.x + 6, me.y, me.z}, true) == 9 && make({me.x + 200, me.y, me.z}, true) == 7 && make({me.x + 5, me.y + 5, me.z - 40}, true) == 7); black_now = true; pass(1); CHECK(make({me.x + 9, me.y, me.z}, true) == 7); black_now = false; pass(12); CHECK(make({me.x + 9, me.y, me.z}, true) == 7); /* asked for while loading: one of the save's */ g_mod_way = known_way; pass(1);
    }
    // a Save's new land goes in: no ground for a while. All cars stay where they are, one goes on driving afterwards, one is lifted on to higher land
    {
        me = {30000, 9000, hill(30000, 9000) + 1}; pool.clear(); still.clear(); pass(12); const auto on_land = [&](float x, float y) { return V3{x, y, hill(x, y)}; }; pool.push_back({{401, 1}, on_land(30010, 9000)}); pool.push_back({{402, 1}, on_land(30020, 9010)}); pool.push_back({{403, 1}, {30030, 9000, 60}}); speeds[402] = {0, 25, 0}; const V3 up_ = pool[0].at; const int moves0 = moves;
        goes_fn(nullptr, {}, {}); no_ground = true; pass(.1); CHECK(still[401] == 1 && still[402] == 1 && still[403] == 1); speeds[402] = {}; const int told0 = told; CHECK(order(under(), 9) == 9); pool.push_back({{404, 1}, under()}); pass(2); CHECK(still[401] == 1 && told == told0 && !still[404]); /* a car that is being brought: no word that there is no ground */ back_fn(nullptr, {}, {}); pass(.5); CHECK(still[401] == 1); no_ground = false; pass(.3); CHECK(!still[401] && !still[402] && !still[403] && moves == moves0 && speeds[402].y == 25 && !g.holding);
        CHECK(!search(1, me, at, way) && search(1, me, at, way)); pool.back().at = at; pass(.5); std::erase_if(pool, [](const Car& q) { return q.h.a == 404; }); pass(1);
        goes_fn(nullptr, {}, {}); no_ground = true; pass(1); lift = 30; no_ground = false; pool[2].at.z = 70; back_fn(nullptr, {}, {}); pass(.5); CHECK(!still[401] && std::fabs(pool[0].at.z - up_.z - 30.9f) < .1f && moves >= moves0 + 2); lift = 0; pool[0].at = up_; pool[1].at = on_land(30020, 9010);
        goes_fn(nullptr, {}, {}); no_ground = true; pass(1); CHECK(still[401] == 1); back_fn(nullptr, {}, {}); pass(6); CHECK(still[401] == 1); pass(4); CHECK(!still[401] && !g.holding); no_ground = false; // the ground never answers: not held for ever
        for (const float over : {8.f, 60.f, 140.f, 400.f}) { // a tunnel under a hill: the car stands on the road, the land lies over it. It stays in there, and is let go as soon as the land is said to be back
            lift = 0; const float z0 = hill(30010, 9000); lift = over; pool[0].at = {30010, 9000, z0}; road_x = 30010; road_z = z0 - .6f; const int moves1 = moves; speeds[401] = {27, 0, 0};
            goes_fn(nullptr, {}, {}); pass(1); CHECK(still[401] == 1); speeds[401] = {}; back_fn(nullptr, {}, {}); pass(.3); CHECK(!still[401] && pool[0].at.z == z0 && speeds[401].x == 27); pass(9); CHECK(!g.holding);
            for (int i = 0; i < 1; ++i) CHECK(pool[0].at.z == z0); (void)moves1;
            road_x = 1e9f; goes_fn(nullptr, {}, {}); pass(1); back_fn(nullptr, {}, {}); pass(9); CHECK(!still[401] && !g.holding && (over < 150 ? std::fabs(pool[0].at.z - z0 - over - .9f) < .1f : pool[0].at.z == z0)); // no road under it: the land was raised over it, and it goes up with the land
        }
        lift = 0; pool[0].at = up_; pool[1].at = on_land(30020, 9010);
        goes_fn(nullptr, {}, {}); pass(60); CHECK(still[401] == 1); pass(12); CHECK(!still[401] && !g.holding); back_fn(nullptr, {}, {}); pass(1); CHECK(!g.holding); pass(1, false); pool.clear(); // nor when no word comes at all
    }
    end(); CHECK(events == 0); std::printf("%s%s", logs.c_str(), bad ? "FAILED\n" : "all right\n"); return bad;
}
