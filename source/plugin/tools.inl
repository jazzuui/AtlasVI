// tools.inl: what the tools of the Library and the hand remember

enum ThingTool { Shift, Put, Row, Away }; constexpr int ThingTools = 4; constexpr const char* kThingTool[ThingTools] = {"Hand", "Place", "Along road", "Remove"};
struct { bool on = false; int tool = 1, group = 0, kind = 0, item = 0, way = 1, tried = 0, side = 2, held = -1, over = -1; float turn = 0, lift = 0, gap = 30, pull = 0; bool low = false, loose = false; } L; // loose: as Thing::loose; low: what was pulled closer stands on the ground there, not on the line of sight; the library's page; pull: so many metres nearer than the ground under the mouse
bool placing() { return L.tool == Put || L.tool == Row; }
struct { std::vector<int> ways, things; bool pressed = false, frame = false, wipe = false; float x = 0, y = 0; std::vector<int> ways_, things_; float from[3]{}; std::vector<Thing> was; bool moved = false; double burst = 0; } Z; // picked by hand; ways_ and things_: what the square or the wipe would take now
bool in_(const std::vector<int>& l, int v) { return std::find(l.begin(), l.end(), v) != l.end(); }
void touch_things();
