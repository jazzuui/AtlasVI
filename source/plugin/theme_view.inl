// theme_view.inl: puts the theme into the game while it runs; nothing of the game's files is changed
constexpr uint64_t kLightHold = 0x5649534554435631, kLightFree = 0x5649534554435630, kWeatherSet = 0x01F6A4A5A6E8B0E5;
struct { bool on = false, refused = false; } C; bool g_theme_new = false, g_theme_was = false; Lit g_lit; // C: the page is open; g_lit: what is held now
void theme_changed(bool weather) { g_theme_new = true; map_changed(); if (weather) Call().u(joaat(kWeather[std::max(g_theme.weather, 0)].game)).u(1).u(1).u(1).f(2).u(0).u(0).go(kWeatherSet); }
void theme_take(int i) { const bool sky = g_theme.weather != kTheme[i].look.weather; if (i == kOwnTheme && g_theme.pick) g_theme.pick = i; else { g_theme = kTheme[i].look; float h = kTheme[i].hour; if (h >= 0) { if (g_hour_before < 0) g_hour_before = hour_now(); } else if (i != kOwnTheme) { h = g_hour_before; g_hour_before = -1; } if (h >= 0) { E.hour = h; keep_hour(h); } } theme_changed(sky); } // "My own" goes on from what is there; "Map's own" and "Game default" bring back the hour from before
void theme_tell() // the map's own script lets go of the light while a theme holds it
{
    if (g_host->size < offsetof(vise_host_api_v1, emit_event) + sizeof(g_host->emit_event) || !g_host->emit_event) return; static constexpr char name[] = "atlasvi:theme"; const char* const t = g_theme.pick ? "{\"on\":1}" : "{\"on\":0}"; g_host->emit_event(g_host->ctx, {name, sizeof name - 1}, {t, 8}, 0);
}
void theme_tick()
{
    static double last = 0, began = 0, sky = 0; const double t = now(); if (began == 0) began = t; const bool on = g_theme.pick != 0, again = on && t - last > 10000; if (!g_theme_new && !again && on == g_theme_was) return;
    last = t; g_theme_new = false; const Lit want = light_of(g_theme); int bad = 0;
    for (size_t i = 0; i < Lights; ++i) {
        if (want[i]) { if (!again && on == g_theme_was && g_lit[i] == want[i]) continue; Call c; if (!c.u(joaat(kLight[i])).f(*want[i]).go(kLightHold) || !(c.c.returns[0] & 0xFF)) ++bad; }
        else if (g_lit[i] || on != g_theme_was || again) Call().u(joaat(kLight[i])).go(kLightFree);
    }
    if (bad && !C.refused) log("[Sculptor] theme: %d light settings were refused", bad); C.refused = bad != 0; g_lit = want; if (on != g_theme_was || again) theme_tell(); g_theme_was = on;
    if (on && g_theme.weather >= 0 && t - began < 240000 && t - sky > 20000) { sky = t; Call().u(joaat(kWeather[g_theme.weather].game)).u(1).u(1).u(1).f(2).u(0).u(0).go(kWeatherSet); } // the map's script sets its own weather when one arrives
}
