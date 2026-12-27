// travel_test.cpp <folder>: the settings and the list of maps of AtlasVI Travel, without the game
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
namespace fs = std::filesystem;
#include "../travel/places.inl"
#pragma comment(lib, "user32.lib")
int good = 0, wrong = 0; void ok(bool y, const char* what) { ++(y ? good : wrong); if (!y) std::printf("WRONG: %s\n", what); }
void put(const fs::path& p, const std::string& t) { fs::create_directories(p.parent_path()); std::ofstream(p, std::ios::binary) << t; }
std::string get(const fs::path& p) { std::ifstream f(p, std::ios::binary); return {std::istreambuf_iterator<char>(f), {}}; }
int wmain(int n, wchar_t** a)
{
    if (n < 2) return 2; const fs::path d = fs::path(a[1]) / L"travel test", home = d / L"Atlas VI"; fs::remove_all(d); const std::wstring f = (d / L"port" / L"AtlasVITravel.ini").wstring(); fs::create_directories(d / L"port");
    put(home / L"maps/New Island/map.ini", "; x\r\nname=New Island\r\nfloor=-60\r\n"); put(home / L"maps/b/map.ini", "\xEF\xBB\xBFname=C\xC3\xB4te d'Azur\n"); put(home / L"maps/no map/x.txt", "x"); put(d / L"elsewhere/Big/map.ini", "world=world\n"); put(home / L"Building Kit/Empty Canvas/map.ini", "name=Canvas");
    put(home / L"paths.ini", "[game]\r\npath=x\r\n[maps]\r\n; folder=no\r\n1=" + (d / L"elsewhere/Big").string() + "\r\n2=" + (home / L"maps/New Island").string() + "\r\n3=" + (home / L"Building Kit/Empty Canvas").string() + "\r\n4=Q:\\gone\r\nlast=x\r\n");
    { Travel t; read_travel(f, t); ok(t.places.empty() && t.start == 0, "without its settings it stays in Leonida"); }
    put(f, "[Travel]\r\natlasvi=" + home.string() + "\\\r\n"); { Travel t; read_travel(f, t); ok(t.places.size() == 3, "three maps: two in the folder, one from elsewhere, none twice, none of the kit"); ok(t.start == -1, "it asks"); if (t.places.size() == 3) { ok(t.places[0].name == L"C\u00f4te d'Azur" && t.places[1].name == L"New Island" && t.places[2].name == L"Big", "their names"); }
        write_travel(f, t); const std::string s = get(f); ok(s.find("start_in=Ask\r\n") != s.npos && s.find("\r\nNew Island=1\r\n") != s.npos && s.find("C\xC3\xB4te d'Azur=1") != s.npos, "all lines are written"); const auto when = fs::last_write_time(f); Sleep(30); Travel u; read_travel(f, u); write_travel(f, u); ok(get(f) == s && fs::last_write_time(f) == when, "nothing new, nothing written"); }
    const auto with = [&](const char* start, const char* more) { put(f, std::string("[Travel]\nstart_in=") + start + "\natlasvi=" + home.string() + "\n[Islands]\n" + more); Travel t; read_travel(f, t); return t; };
    ok(with("Leonida", "").start == 0, "Leonida"); ok(with("new island", "").start == 2, "a map by its name"); ok(with("New Island", "New Island=0\n").start == -1, "a map that is switched off is asked for again"); ok(with("Atlantis", "").start == -1, "a map that is gone");
    { Travel t = with("Ask", "New Island=0\nBig=0\n"); ok(t.places.size() == 3 && t.places[0].on && !t.places[1].on && !t.places[2].on && t.start == -1, "switched off"); write_travel(f, t); ok(get(f).find("New Island=0\r\n") != std::string::npos, "and it stays so"); }
    ok(with("Ask", "New Island=0\nBig=0\nC\xC3\xB4te d'Azur=0\n").start == 0, "all switched off: no question"); put(home / L"paths.ini", "[maps]\nfolder=" + (d / L"elsewhere").string() + "\n"); { Travel t = with("Ask", ""); ok(t.places.size() == 1 && t.places[0].name == L"Big", "another maps folder"); }
    { Travel t = with("Ask", "Big=0\n"); std::vector<int> w; put(d / L"new/Reef/map.ini", "name=Palm Reef\n"); const std::string one = (d / L"elsewhere/Big").string(), two = (d / L"new/Reef").string(); ok(t.start == 0, "Big is off"); ok(take_added("\xEF\xBB\xBF" + one + "\r\n" + two + "\r\nQ:\\gone\r\n", t, w) && t.places.size() == 2 && t.places[0].on && t.places[1].name == L"Palm Reef" && w == std::vector<int>({1, 2, 0}), "maps added on the screen: one switched on again, one new, one gone"); std::vector<int> u{1}; ok(!take_added(one + "\r\n", t, u) && u.size() == 1, "nothing was added"); }
    { put(home / L"paths.ini", "[maps]\nfolder=" + (d / L"nothing").string() + "\n"); Travel t = with("Ask", ""); ok(t.places.empty() && t.start == -1, "no map yet: it asks, so that one can be added"); ok(with("Leonida", "").start == 0, "unless Leonida is set"); }
    std::printf("travel: %d right, %d wrong\n", good, wrong); return wrong != 0;
}
