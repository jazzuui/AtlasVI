// theme.inl: how the map feels: light, colours, haze, leaves, ground and weather. Kept in the plan, so everybody who visits the map sees it
enum { ThWarm, ThPink, ThColour, ThContrast, ThBright, ThHaze, ThLeaves, ThSoil, ThSliders }; constexpr int Themes = 9, kOwnTheme = 8;
struct Theme { int pick = 0; float v[ThSliders]{0, 0, 1, 1, 1, 1, 0, 0}, leaf[3]{.12f, .30f, .09f}, soil[3]{.5f, .4f, .25f}; int weather = -1; } g_theme; float g_hour_before = -1; // the hour before a look brought its own; -1: none did, or the user has set another one since. pick 0: the map's own look, nothing is touched. leaf, soil: the colour they are tinted with
constexpr struct { const char* name; float lo, hi; } kThemeSlider[ThSliders] = {{"Cold to warm", -1, 1}, {"Green to pink", -1, 1}, {"Strength of colors", 0, 2}, {"Contrast", .6f, 1.4f}, {"Brightness", .5f, 1.5f}, {"Haze far away", 0, 2}, {"Tint of the leaves", 0, 1}, {"Tint of the ground", 0, 1}};
constexpr struct { const char* name; float hour; Theme look; } kTheme[Themes] = {
    {"Map's own", -1, {}},
    {"Tropical", 11, {1, {.35f, .1f, 1.3f, 1, 1.05f, .6f, .15f, 0}, {.12f, .30f, .09f}, {.5f, .4f, .25f}, 0}},
    {"Golden evening", 19, {2, {.9f, .35f, 1.25f, 1.05f, 1.02f, .9f, .1f, 0}, {.30f, .28f, .06f}, {.5f, .4f, .25f}, 0}},
    {"Dry and dusty", 13, {3, {.7f, 0, .75f, 1.05f, 1.08f, 1.5f, .45f, .35f}, {.34f, .28f, .10f}, {.52f, .38f, .22f}, 0}},
    {"Misty forest", 8, {4, {-.35f, -.1f, .8f, .95f, .92f, 1.7f, .3f, .15f}, {.06f, .16f, .07f}, {.10f, .13f, .07f}, 2}},
    {"Neon night", 22.5f, {5, {-.6f, .7f, 1.45f, 1.15f, .95f, .8f, 0, 0}, {.12f, .30f, .09f}, {.5f, .4f, .25f}, 0}},
    {"Winter Wonderland", 11, {6, {-.55f, .05f, .7f, 1.1f, 1, 1.1f, .6f, .7f}, {.44f, .48f, .54f}, {.42f, .46f, .53f}, 1}},
    {"Game default", -1, {7, {0, 0, 1, 1, 1, 1, 0, 0}, {.12f, .30f, .09f}, {.5f, .4f, .25f}, -1}}, // the game itself tints nothing (its weather files say 1 or 0 everywhere): all is let go, the map's own look too
    {"My own", -1, {8, {0, 0, 1, 1, 1, 1, 0, 0}, {.12f, .30f, .09f}, {.5f, .4f, .25f}, -1}}};
constexpr const char* look_name(int i, bool own) { return kTheme[i == 0 && !own ? 7 : i].name; } // on a map without a look of its own the first one IS the game's
constexpr int Weathers = 6; constexpr struct { const char* name; const char* game; } kWeather[Weathers] = {{"Clear", "HIGHPRESSURE"}, {"Clouds", "CLOUDS"}, {"Misty", "MISTY"}, {"Overcast", "OVERCAST"}, {"Rain", "RAIN"}, {"Hurricane", "HURRICANE"}};
constexpr const char* kLight[] = {"postfx_color_grading_enabled", "postfx_color_grading_global_saturation_a", "postfx_color_grading_global_contrast_a", "postfx_color_grading_global_gain_r", "postfx_color_grading_global_gain_g", "postfx_color_grading_global_gain_b", "sky_new_intensity_aerial", "local_atmosphere_fog_density",
    "gbuffer_override_albedo_type_tree_r", "gbuffer_override_albedo_type_tree_g", "gbuffer_override_albedo_type_tree_b", "gbuffer_override_albedo_type_tree_blend", "gbuffer_override_albedo_type_terrain_r", "gbuffer_override_albedo_type_terrain_g", "gbuffer_override_albedo_type_terrain_b", "gbuffer_override_albedo_type_terrain_blend"};
constexpr int Lights = 16; using Lit = std::array<std::optional<float>, Lights>;
Lit light_of(const Theme& t) // the game's settings for it; nothing = the game's own value
{
    Lit o; if (!t.pick) return o; const float w = t.v[ThWarm], p = t.v[ThPink], b = t.v[ThBright];
    if (w != 0 || p != 0 || b != 1 || t.v[ThColour] != 1 || t.v[ThContrast] != 1) { o[0] = 1.f; o[1] = t.v[ThColour]; o[2] = t.v[ThContrast]; o[3] = b * (1 + .10f * w + .05f * p); o[4] = b * (1 + .02f * w - .05f * p); o[5] = b * (1 - .14f * w + .05f * p); }
    if (std::fabs(t.v[ThHaze] - 1) > .01f) o[6] = t.v[ThHaze]; if (t.v[ThHaze] < .55f) o[7] = 0.f;
    if (t.v[ThLeaves] > .01f) { for (size_t i = 0; i < 3; ++i) o[8 + i] = t.leaf[i]; o[11] = t.v[ThLeaves]; } if (t.v[ThSoil] > .01f) { for (size_t i = 0; i < 3; ++i) o[12 + i] = t.soil[i]; o[15] = t.v[ThSoil]; } return o;
}
std::string theme_text()
{
    if (!g_theme.pick) return "null"; char t[60]; const Theme& a = g_theme; std::string o = "{\"name\": " + quoted(kTheme[a.pick].name) + ", \"look\": ["; const auto put = [&](const float* v, int n) { for (int i = 0; i < n; ++i) { std::snprintf(t, sizeof t, "%s%.3f", i ? ", " : "", v[i]); o += t; } };
    put(a.v, ThSliders); o += "], \"leaves\": ["; put(a.leaf, 3); o += "], \"ground\": ["; put(a.soil, 3); return o + "], \"weather\": " + quoted(a.weather >= 0 ? kWeather[a.weather].game : "") + "}";
}
void read_theme(const J& j) // what is not understood is left as the map has it: a theme never stops a map from opening
{
    g_theme = {}; if (j["look"].a.size() != ThSliders) return; int p = kOwnTheme; for (int i = 1; i < Themes; ++i) if (j["name"].s.rfind(kTheme[i].name, 0) == 0 || (j["name"].s.rfind("Sunset", 0) == 0 && std::strcmp(kTheme[i].name, "Golden evening") == 0)) p = i; /* a map that was saved with a longer name of it too */ g_theme = kTheme[p].look;
    for (size_t i = 0; i < ThSliders; ++i) { const float v = j["look"].a[i].f(); if (std::isfinite(v)) g_theme.v[i] = std::clamp(v, kThemeSlider[i].lo, kThemeSlider[i].hi); }
    if (j["leaves"].a.size() == 3 && j["ground"].a.size() == 3) for (size_t i = 0; i < 3; ++i) { g_theme.leaf[i] = std::clamp(j["leaves"].a[i].f(), 0.f, 1.f); g_theme.soil[i] = std::clamp(j["ground"].a[i].f(), 0.f, 1.f); }
    g_theme.weather = -1; for (int i = 0; i < Weathers; ++i) if (j["weather"].s == kWeather[i].game) g_theme.weather = i;
}
