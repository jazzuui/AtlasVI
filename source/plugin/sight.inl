// sight.inl: how far out the game shows its fine things while the editor is open: the ground and the paint that follow the brush, roads, houses, whole trees
// Usually the fine ground ends about 165 m away. The editor asks for up to g_wide_sight times as much, as far as the PC manages it at about 55 pictures a second: where a lot stands, in a forest or a town, it ends nearer. Nothing changes while the mouse is at work
float g_sight = 3.5f; bool g_sight_free = true; constexpr float kSightLeast = 1.5f; // how many times as far as usual now; free: it follows the speed (a test may hold it)
float sight_now(float dt)
{
    static float took = 1 / 60.f, before = 1e9f, usual = 0, low = 0, spared = 0; dt = std::clamp(dt, .001f, .1f); took += (dt - took) * std::min(1.f, dt / .4f); const float fast = 1 / took, most = g_wide_sight; spared = std::max(0.f, spared - dt);
    if (!g_sight_free || most <= kSightLeast) return g_sight = most; if (E.pressing || E.drag || B.step || Go.step) return g_sight; float step = fast < 54 ? -std::min(1.5f, (54 - fast) * .25f) : fast > 57 ? .35f : 0;
    // A PC that is held at 30 or 50 pictures a second, or is slow for another reason: if looking less far brought nothing, it looks as far as it can for the next ten minutes, or until it gets a good deal slower
    if (g_sight > most - .05f) before = fast; else if (step < 0 && g_sight > most * .6f) before = std::min(before, fast); low = g_sight > kSightLeast + .01f || step >= 0 ? 0 : low + dt; if (low > 1.5f && before > 0) { if (fast < before * 1.06f) spared = 600, usual = fast; before = 0; }
    if (spared > 0) { if (fast < usual * .85f) spared = 0; else step = .7f; } return g_sight = std::clamp(g_sight + step * dt, kSightLeast, most);
}
// Whole trees would then stand up to 800 m away, and a forest got slow. So they are shown twice as far as usual at most, and beyond that their simple twins, as the game does it
float g_tree_sight = 2; constexpr const char* kTreeDial = "tree_imposter_dist_scale";
void trees_tick() // at every picture, the editor open or not
{
    static bool held = false; static double told = 0; static float was = 0; const float part = g_sight > 1 && g_tree_sight > 0 ? std::min(1.f, g_tree_sight / g_sight) : 1; const bool want = g_open && part < .99f;
    if (want ? held && std::fabs(part - was) < .02f && now() - told < 5000 : !held) return; told = now(); was = part; Call c; if (want) { if (!c.u(joaat(kTreeDial)).f(part).go(kLightHold) || !(c.c.returns[0] & 0xFF)) { if (!held) log("[Sculptor] the trees stay as the game shows them"); } } else c.u(joaat(kTreeDial)).go(kLightFree); held = want;
}
