// icons.inl: our own icons, as lines on a grid of 24 by 24. M: go there, L: a line to there, O: a ring, D: a dot
constexpr const char* kIconHand = "M6 3 L6 18 L10 14.4 L12.6 20.3 L15 19.2 L12.5 13.4 L17.8 13 L6 3";
constexpr const char* kIconDraw = "M4 20 L5.1 15.3 L15.8 4.6 L19.4 8.2 L8.7 18.9 L4 20 M13.3 7.1 L16.9 10.7";
constexpr const char* kIconStraight = "M7.1 16.9 L16.9 7.1 O5 19 2.6 O19 5 2.6"; // from one point to the other
constexpr const char* kIconArc = "M5 16.2 L5.9 12.4 L8 9 L11.2 6.6 L16.2 5.1 O5 19 2.6 O19 5 2.6"; // one bend
constexpr const char* kIconSpline = "M4.6 16.6 L6 12.6 L8.4 10.8 L11 11.6 L13.2 13.2 L15.6 12.6 L17.6 10 L18.9 7.4 O4 19 2.2 O19.7 5 2.2 O12.1 12.4 1.6";
constexpr const char* kIconBend = "M4.2 19.5 L6 14 L10 9.9 M13.2 9.2 L17 8 L20 4.5 O11.6 9.4 2.1 D4 19.6 1.9 D20 4.4 1.9";
constexpr const char* kIconWalk = "M7.2 21 L10.2 3 M16.8 21 L13.8 3 M3 21 L7.8 3 M21 21 L16.2 3 M5.2 12.8 L8.6 12.8 M15.4 12.8 L18.8 12.8 M6.3 8.6 L9.3 8.6 M14.7 8.6 L17.7 8.6 M4 17.4 L7.8 17.4 M16.2 17.4 L20 17.4"; // a street with slabs on both sides
constexpr const char* kIconRound = "O12 12 5.2 M12 2.4 L12 6.8 M12 17.2 L12 21.6 M2.4 12 L6.8 12 M17.2 12 L21.6 12";
constexpr const char* kIconBin = "M4.8 7 L19.2 7 M9.4 6.6 L9.4 4.2 L14.6 4.2 L14.6 6.6 M6.4 7 L7.4 20.2 L16.6 20.2 L17.6 7 M10.3 10.6 L10.6 16.6 M13.7 10.6 L13.4 16.6";
constexpr const char* kIconUpgrade = "M5.5 12.5 L12 6 L18.5 12.5 M5.5 18.5 L12 12 L18.5 18.5";
constexpr const char* kIconPin = "O12 9 5.6 M7.7 12.8 L12 21 L16.3 12.8 D12 9 1.9";
constexpr const char* kIconWood = "M9 20.6 L9 17 M9 3 L5.6 8 L7.4 8 L4.2 12.6 L6.2 12.6 L3 17 L15 17 L11.8 12.6 L13.8 12.6 L10.6 8 L12.4 8 L9 3 M18.4 20.6 L18.4 13.6 O18.4 10.2 3.2"; // a wood
constexpr const char* kIconPlant = "M12 21 L12 11 M12 14.6 L8.2 11.6 M12 13 L15.4 10 M12 3 L8.4 4.4 L6.2 7.6 L6.4 11 L9 13 M12 3 L15.6 4.4 L17.8 7.6 L17.6 11 L15 13 M7 21 L17 21";
constexpr const char* kIconRow = "M2.8 19.5 L21.2 19.5 M5 16 L5 9.6 M12 16 L12 9.6 M19 16 L19 9.6 D5 7 2 D12 7 2 D19 7 2";
constexpr const char* kIconRaise = "M2.8 20 L7.6 15 L16.4 15 L21.2 20 M12 11.6 L12 3.4 M8.6 6.8 L12 3.4 L15.4 6.8";
constexpr const char* kIconLower = "M2.8 14 L7.6 19.4 L16.4 19.4 L21.2 14 M12 3.4 L12 12.4 M8.6 9 L12 12.4 L15.4 9";
constexpr const char* kIconSmooth = "M2.6 13.6 L5 10.6 L7.6 9.2 L10 9.8 L12.6 11.8 L15.2 12.8 L18 11.6 L21.4 7.8 M2.6 18.6 L21.4 18.6";
constexpr const char* kIconFlatten = "M2.8 12 L21.2 12 M12 2.6 L12 8.4 M9.2 5.8 L12 8.6 L14.8 5.8 M12 21.4 L12 15.6 M9.2 18.2 L12 15.4 L14.8 18.2";
constexpr const char* kIconSlope = "M3 19 L21 19 L21 6.4 L3 19";
constexpr const char* kIconRough = "M2.4 17.4 L5.8 9 L8.8 15 L12.4 5 L15.8 16.4 L18.4 11 L21.6 17.4";
constexpr const char* kIconIsle = "M4.6 15 L7.4 11.4 L10.6 9.8 L14.4 10.4 L17.2 12.2 L19.4 15 M2.6 18.8 L5.8 17.4 L9 18.8 L12.1 17.4 L15.2 18.8 L18.3 17.4 L21.4 18.8 M12 9.8 L12.6 4.6 M12.6 4.6 L9.4 5.4 M12.6 4.6 L16 5.6 M12.6 4.6 L14.6 2.8";
constexpr const char* kIconMount = "M2 19.4 L8.8 5.6 L13 14 M11.2 10.4 L14.6 7.4 L22 19.4 L2 19.4 M6.4 10.4 L8 12 L9.4 10.2 L11 11.6";
constexpr const char* kIconMountOf[4] = {"M2 19.4 L6 16.8 L9 12.4 L12 3.8 L14.8 11 L18 16.4 L22 19.4 M10 9.6 L11.6 11.4 L13.8 9.4", "M1.8 19.4 L4.6 12 L7.2 9.2 L10 11.2 L13.4 7.4 L16.4 10.2 L18.8 9.2 L22.2 19.4 M7.2 9.2 L8.6 14.6 M13.4 7.4 L14.8 13.6", "M1.8 19.4 L6.4 9.6 L9.2 6.8 L11.8 8.2 L15 6.2 L17.8 9.6 L22.2 19.4 M11.8 8.2 L10.6 12.4 L12.6 15.4", "M1.8 19.4 L6 16 L9.4 8.6 L10.8 10 L13.2 10 L14.6 8.6 L18 16 L22.2 19.4 M11.4 6.6 L12.6 4.8 L11.6 2.8"}; // sharp peak, long ridge, broad mountain, volcano
constexpr const char* kIconCalm = "M3 7.6 L14.4 7.6 M18 7.6 L21 7.6 M3 12 L6 12 M9.6 12 L21 12 M3 16.4 L12 16.4 M15.6 16.4 L21 16.4";
constexpr const char* kIconSurf = "M2.4 18.0 L3.9 17.3 L5.2 15.6 L6.4 13.3 L7.7 10.7 L9.2 8.4 L11.1 6.7 L13.6 6.0 L15.3 6.2 L16.8 6.7 L17.9 7.6 L18.6 8.6 L19.1 9.8 L19.1 11.1 L18.8 12.4 L18.0 11.5 L17.0 11.0 L16.0 10.9 L15.0 11.1 L14.1 11.7 L13.5 12.7 L13.2 14.0 L13.3 15.0 L13.8 15.9 L14.6 16.7 L15.7 17.2 L17.3 17.7 L19.2 17.9 L21.6 18.0"; // a breaking wave
constexpr const char* kIconLake = "M2.6 8.4 L5.6 8.4 L7.4 12.6 L9.4 15.4 L12 16.6 L14.8 15.6 L16.8 12.6 L18.4 8.4 L21.4 8.4 M6.6 10.8 L8.8 9.8 L11 10.8 L13.2 9.8 L15.4 10.8 L17.4 10"; // a hollow with water in it
constexpr const char* kIconWave = "M2.6 9 L5.8 6.6 L9 9 L12.1 6.6 L15.2 9 L18.3 6.6 L21.4 9 M2.6 16.4 L5.8 14 L9 16.4 L12.1 14 L15.2 16.4 L18.3 14 L21.4 16.4";
constexpr const char* kIconUndo = "M8 4.6 L3.8 8.8 L8 13 M3.8 8.8 L14 8.8 L17.8 10.4 L19.4 13.8 L17.8 17.2 L14 18.8 L9 18.8";
constexpr const char* kIconRedo = "M16 4.6 L20.2 8.8 L16 13 M20.2 8.8 L10 8.8 L6.2 10.4 L4.6 13.8 L6.2 17.2 L10 18.8 L15 18.8";
constexpr const char* kIconMap = "M3 6.2 L9 3.8 L15 6.2 L21 3.8 L21 17.8 L15 20.2 L9 17.8 L3 20.2 L3 6.2 M9 3.8 L9 17.8 M15 6.2 L15 20.2";
constexpr const char* kIconDown = "M7 10 L12 15 L17 10";
constexpr const char* kIconRight = "M10 7 L15 12 L10 17";
constexpr const char* kIconSeek = "O10.5 10.5 6.2 M15 15 L20.4 20.4";
constexpr const char* kIconHidden = "M2 12 L5.2 8.4 L8.8 6.3 L12 5.7 L15.2 6.3 L18.8 8.4 L22 12 L18.8 15.6 L15.2 17.7 L12 18.3 L8.8 17.7 L5.2 15.6 L2 12 O12 12 3.1 M4 20.5 L20 3.5"; // an eye with a line through it
constexpr const char* kIconClose = "M6 6 L18 18 M18 6 L6 18";
constexpr const char* kIconBrush = "M14.4 3.6 L20.4 9.6 L12.6 15.6 L8.4 11.4 L14.4 3.6 M8.4 11.4 L5.6 14.4 L6 17 L3.4 20.6 L9.4 19.4 L12.6 15.6";
constexpr const char* kIconPicker = "M4 20 L4.8 16.6 L12.4 9 L15 11.6 L7.4 19.2 L4 20 M11 7.6 L16.4 13 M14 7.6 L17.2 4.2 L19.8 6.8 L16.4 10";
void icon(const char* t, float x, float y, float size, Colour c, float thick)
{
    const float k = size / 24; float px = 0, py = 0; const auto num = [&](float& v) { char* e = nullptr; v = std::strtof(t, &e); t = e; }; const auto joint = [&](float u, float v) { box(u - thick / 2, v - thick / 2, thick, thick, c, thick / 2); };
    while (*t) {
        const char q = *t++; if (q == ' ') continue; float a = 0, b = 0, r = 0; num(a); num(b); a = x + a * k; b = y + b * k;
        if (q == 'M') { joint(a, b); px = a; py = b; } else if (q == 'L') { line(px, py, a, b, c, thick); joint(a, b); px = a; py = b; }
        else { num(r); r *= k; if (q == 'D') box(a - r, b - r, 2 * r, 2 * r, c, r); else frame(a - r, b - r, 2 * r, 2 * r, c, r, thick); }
    }
}
void road_icon(const Look& l, float x, float y, float size, Colour c, float thick) // a road seen from above, as wide as it is beside the others
{
    if (l.foot) { const float k = size / 24, m = x + size / 2, h = 4.6f * k, y0 = y + 2.5f * k, y1 = y + 21.5f * k; line(m - h, y0, m - h, y1, c, thick); line(m + h, y0, m + h, y1, c, thick); for (int i = 1; i < 5; ++i) line(m - h, y0 + 3.8f * k * static_cast<float>(i), m + h, y0 + 3.8f * k * static_cast<float>(i), c, thick * .75f); return; } // slabs
    if (l.path()) { const float k = size / 24, m = x + size / 2, y0 = y + 2.5f * k; const auto at_ = [&](int i) { return m + 3.1f * k * std::sin(static_cast<float>(i) * .72f); }; for (int i = 0; i < 8; ++i) for (const float g : {-2.7f * k, 2.7f * k}) line(at_(i) + g, y0 + 2.375f * k * static_cast<float>(i), at_(i + 1) + g, y0 + 2.375f * k * static_cast<float>(i + 1), c, thick); return; } // a path winds along
    const float k = size / 24, half = std::clamp(l.width() * .42f, 2.6f, 10.f) * k, m = x + size / 2, y0 = y + 2.5f * k, y1 = y + 21.5f * k, per = l.width() > 0 ? half * 2 / l.width() : 0; line(m - half, y0, m - half, y1, c, thick); line(m + half, y0, m + half, y1, c, thick);
    const auto dashes = [&](float u) { for (int i = 0; i < 4; ++i) line(u, y0 + (static_cast<float>(i) * 5.2f + 1) * k, u, y0 + (static_cast<float>(i) * 5.2f + 3.6f) * k, c, thick * .75f); };
    if (l.mid > 3) { const float g = l.mid / 2 * per; line(m - g, y0, m - g, y1, c, thick * .8f); line(m + g, y0, m + g, y1, c, thick * .8f); for (const float s : {-1.f, 1.f}) dashes(m + s * (g + l.lane * per)); return; }
    if (l.there > 1) { line(m, y0, m, y1, c, thick * .8f); for (const float s : {-1.f, 1.f}) dashes(m + s * (l.mid / 2 + l.lane) * per); return; }
    if (l.back && l.width() > 7) dashes(m); if (!l.back) { line(m, y + 17 * k, m, y + 7.4f * k, c, thick); line(m - 2.6f * k, y + 10 * k, m, y + 7.2f * k, c, thick); line(m + 2.6f * k, y + 10 * k, m, y + 7.2f * k, c, thick); if (l.width() > 5.6f) line(m + half, y1, m + half + 3.4f * k, y1 - 6 * k, c, thick); }
}
void surface_icon(int i, float x, float y, float size) // a little picture of what lies on the road
{
    const Surface& q = kSurface[std::clamp(i, 0, Surfaces - 1)]; const float k = size / 24; const Colour base{q.r, q.g, q.b, 1}, lighter{std::min(1.f, q.r + .13f), std::min(1.f, q.g + .13f), std::min(1.f, q.b + .12f), 1}, darker{q.r * .68f, q.g * .68f, q.b * .68f, 1}; box(x, y, size, size, base, 4 * k);
    const auto speck = [&](float u, float v, float r, Colour c) { box(x + (u - r) * k, y + (v - r) * k, 2 * r * k, 2 * r * k, c, r * k); };
    if (i == kCobbles || i == kMossy) { const Colour stone_ = i == kMossy ? Colour{.42f, .41f, .39f, 1} : Colour{q.r, q.g, q.b, 1}; box(x, y, size, size, i == kMossy ? Colour{.26f, .38f, .13f, 1} : darker, 4 * k); constexpr float wide[] = {5.6f, 4.5f, 6.2f, 5, 4.7f}; for (int r = 0; r < 4; ++r) { float u = 1.3f; for (int c = 0; u < 20; ++c) { float w = wide[(r * 2 + c) % 5]; if (22.7f - u - w < 3) w = 22.7f - u; const float l = static_cast<float>((r * 2 + c * 4 + r / 2) % 3) / 2; box(x + u * k, y + (1.3f + static_cast<float>(r) * 5.45f) * k, (w - .8f) * k, 4.65f * k, {stone_.r + .12f * l, stone_.g + .12f * l, stone_.b + .11f * l, 1}, 1.9f * k); u += w; } } return; } // cobblestone
    if (i == 5) { for (int r = 0; r < 4; ++r) { const float v = y + (static_cast<float>(r) * 5.4f + 3.4f) * k; line(x + 1.5f * k, v + 2.7f * k, x + 22.5f * k, v + 2.7f * k, darker, 1.1f * k); for (int c = 0; c < 3; ++c) { const float u = x + (static_cast<float>(c) * 7.4f + (r % 2 ? 3.2f : 6.8f)) * k; line(u, v - 2.4f * k, u, v + 2.6f * k, darker, 1.1f * k); } } return; }
    if (i == 2) { line(x + 12 * k, y + 1.5f * k, x + 12 * k, y + 22.5f * k, darker, 1.2f * k); line(x + 1.5f * k, y + 12 * k, x + 22.5f * k, y + 12 * k, darker, 1.2f * k); return; }
    const float big = i >= 3 ? 1.5f : .7f; for (int n = 0; n < (i == 0 ? 9 : 14); ++n) { const float u = 3 + static_cast<float>((n * 37 + 11) % 73) / 4, v = 3 + static_cast<float>((n * 53 + 7) % 71) / 4; speck(u, v, big * (n % 3 ? .8f : 1.1f), n % 2 ? lighter : darker); }
    if (i == 1) { line(x + 4 * k, y + 5 * k, x + 9 * k, y + 11 * k, darker, 1.1f * k); line(x + 9 * k, y + 11 * k, x + 8 * k, y + 16 * k, darker, 1.1f * k); line(x + 8 * k, y + 16 * k, x + 13 * k, y + 20 * k, darker, 1.1f * k); }
}
void stone_icon(int i, float x, float y, float size) // a little picture of a kind of rock: flat faces and the cracks between them
{
    constexpr Colour base[rock::kKinds] = {{.52f, .53f, .54f, 1}, {.50f, .40f, .30f, 1}, {.78f, .61f, .42f, 1}, {.27f, .30f, .34f, 1}, {.76f, .74f, .68f, 1}, {.60f, .58f, .49f, 1}}; i = std::clamp(i, 0, rock::kKinds - 1); const float k = size / 24; const Colour q = base[i], lighter{std::min(1.f, q.r + .13f), std::min(1.f, q.g + .13f), std::min(1.f, q.b + .13f), 1}, darker{q.r * .58f, q.g * .58f, q.b * .60f, 1}; box(x, y, size, size, q, 4 * k);
    const auto go = [&](std::initializer_list<float> l, Colour c, float thick) { const float* p = l.begin(); for (size_t n = 2; n + 1 < l.size(); n += 2) line(x + p[n - 2] * k, y + p[n - 1] * k, x + p[n] * k, y + p[n + 1] * k, c, thick * k); };
    if (i == 0) { go({4, 19, 10, 6, 15, 12, 20, 5}, lighter, 1.6f); go({3, 9, 9, 13, 8, 21}, darker, 1.3f); go({12, 3, 14, 10, 20, 15, 21, 20}, darker, 1.3f); }
    else if (i == 1) { go({2, 7, 9, 5, 15, 8, 22, 6}, darker, 1.4f); go({2, 13, 8, 12, 14, 15, 22, 13}, lighter, 1.6f); go({2, 19, 10, 18, 16, 20, 22, 18}, darker, 1.4f); }
    else if (i == 2) for (int n = 0; n < 5; ++n) { const float v = 4 + 4 * static_cast<float>(n); go({2, v, 12, v + .8f, 22, v - .6f}, n % 2 ? lighter : darker, n % 2 ? 1.5f : 1.f); }
    else if (i == 3) { go({5, 21, 9, 3}, lighter, 1.5f); go({9, 21, 13, 4}, darker, 1.4f); go({14, 21, 17, 6}, lighter, 1.2f); go({18, 21, 21, 8}, darker, 1.4f); }
    else if (i == 4) { go({2, 14, 11, 11, 22, 15}, darker, 1.5f); go({11, 11, 13, 2}, darker, 1.5f); go({4, 6, 8, 5}, lighter, 1.6f); go({14, 19, 19, 20}, lighter, 1.6f); }
    else { go({3, 6, 7, 10, 11, 4, 15, 9, 21, 4}, darker, 1.3f); go({3, 14, 8, 17, 12, 12, 17, 17, 21, 12}, lighter, 1.4f); go({4, 21, 9, 20, 13, 22, 19, 19}, darker, 1.3f); }
}
void soil_icon(int i, float x, float y, float size) // a little picture of a kind of ground
{
    if (i >= Stone_) { stone_icon(i - Stone_, x, y, size); return; }
    constexpr Colour base[4] = {{.86f, .70f, .42f, 1}, {.60f, .58f, .30f, 1}, {.38f, .60f, .20f, 1}, {.14f, .30f, .13f, 1}}; const float k = size / 24; const Colour q = base[std::clamp(i, 0, 3)], lighter{std::min(1.f, q.r + .12f), std::min(1.f, q.g + .13f), std::min(1.f, q.b + .10f), 1}, darker{q.r * .70f, q.g * .72f, q.b * .70f, 1}; box(x, y, size, size, q, 4 * k);
    if (i == Sand_) for (int n = 0; n < 3; ++n) { const float v = y + (6 + 6 * static_cast<float>(n)) * k; line(x + 3 * k, v, x + 9 * k, v - 1.6f * k, darker, 1.2f * k); line(x + 9 * k, v - 1.6f * k, x + 15 * k, v, darker, 1.2f * k); line(x + 15 * k, v, x + 21 * k, v - 1.6f * k, darker, 1.2f * k); }
    else if (i == Moss_) for (int n = 0; n < 7; ++n) { const float u = 4 + static_cast<float>((n * 37 + 11) % 67) / 4.2f, v = 4 + static_cast<float>((n * 53 + 7) % 67) / 4.2f, r = n % 2 ? 2.2f : 1.5f; box(x + (u - r) * k, y + (v - r) * k, 2 * r * k, 2 * r * k, n % 2 ? Colour{.36f, .48f, .18f, 1} : lighter, r * k); }
    else if (i == Grass_) for (int n = 0; n < 5; ++n) { const float u = x + (4 + 4 * static_cast<float>(n)) * k, v = y + (n % 2 ? 13.f : 20.f) * k; line(u, v, u - 1.8f * k, v - 7 * k, lighter, 1.3f * k); line(u, v, u + 1.8f * k, v - 6 * k, darker, 1.3f * k); }
    else for (int n = 0; n < 4; ++n) { const float u = x + (n % 2 ? 16.f : 7.f) * k, v = y + (n < 2 ? 7.f : 16.5f) * k; line(u - 4 * k, v + 2.5f * k, u + 4 * k, v - 2.5f * k, lighter, 3.4f * k); line(u - 4 * k, v + 2.5f * k, u + 4 * k, v - 2.5f * k, darker, .9f * k); }
}
