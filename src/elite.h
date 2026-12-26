// The four of the league and the champion, each with a ground of his own and one great moment in the opening. Included at the end of leaders.h.
// The way it works is the leaders': a floor, things that come in one after the other, light, soft things, and a place that answers to every blow.
enum { EL_LAKE = 9, EL_RING, EL_GRAVES, EL_DRAGON, EL_EIGHT };
static const V3 EL_TYPE[8] = {{1.5f, .95f, .45f}, {.40f, .95f, 1.7f}, {1.7f, 1.45f, .40f}, {.55f, 1.4f, .50f}, {1.2f, .50f, 1.6f}, {1.7f, .55f, 1.15f}, {1.9f, .62f, .16f}, {1.35f, .95f, .55f}};   // the eight gyms in their order
static const float EL_PEAK = 2.75f;   // seconds after the ground began to open: the great moment

static float eliteApron(int) { return 2.8f; }
static bool eliteOpenAir() { return ar.who == EL_GRAVES; }
static float elitePast(float at) { return ar.back ? 9 : ar.t - at; }                                    // seconds since a moment of the opening
static float eliteSwell(float at, float up, float down) { const float d = ar.back ? 9 : ar.t - at; return d < 0 ? std::max(0.f, 1 + d / up) : std::max(0.f, 1 - d / down); }   // grows towards a moment, and dies down after it

static V3 eliteStone(int i) { const float X[8] = {-7.f, -7.f, -5.0f, -2.75f, 2.75f, 5.0f, 7.f, 7.f}, Z[8] = {4.7f, 1.3f, -1.05f, -1.05f, -1.05f, -1.05f, 1.3f, 4.7f}; return {X[i], 1.32f, Z[i]}; }
static float eliteLit(int i) { return arenaDone(1.0f + .17f * i, .35f); }   // the eight light up one after the other
static const V3 EL_CROWN{0, 3.95f, -1.30f};

static void elitePlan() {
  auto& L = lead.props;
  auto one = [&](const char* s, V3 at, float size, float yaw, float delay, int comes = COMES_UP, V3 dye = V3{1, 1, 1}) { L.push_back({s, at, size, yaw, delay, comes, dye}); };
  auto pair = [&](const char* s, float x, float y, float z, float size, float yaw, float delay, int comes = COMES_UP, V3 dye = V3{1, 1, 1}) {
    one(s, {-x, y, z}, size, yaw, delay, comes, dye); one(s, {x, y, z}, size, -yaw, delay + .09f, comes, dye); };
  auto walls = [&](const char* s, V3 dye, float out, float size = 1) {
    const float side = 6.f + out, back = -out - .25f;
    for (int i = 0; i < 6; i++) one(s, {-7.5f + 3 * i, 0, back}, size, 0, .12f + .05f * std::fabs(i - 2.5f), COMES_UP, dye);
    for (int i = 0; i < 2; i++) for (int q : {-1, 1}) one(s, {q * (side + .45f), -1.25f * i, back + 1.6f + 3 * i}, size, -q * 1.5708f, .34f + .1f * i, COMES_UP, dye * .85f); };
  switch (ar.who) {
    case EL_LAKE:   // the fan of ice opens behind her
      walls("lead_wall_ice", {.50f, .62f, .84f}, 2.7f);
      pair("lead_ice_0", 3.9f, 0, -1.40f, 1.15f, .3f, .55f); pair("lead_ice_1", 5.7f, 0, -1.25f, 1.15f, 1.2f, .75f); pair("lead_ice_2", 2.75f, 0, -1.0f, .9f, 2.f, 2.95f);
      pair("lead_ice_0", 7.2f, 0, .7f, .95f, 2.2f, .95f); pair("lead_ice_1", 7.2f, 0, 4.4f, 1.f, 3.f, 1.20f); pair("lead_ice_2", 6.9f, 0, 7.5f, 1.f, 1.f, 1.35f);
      pair("lead_icelamp", 6.55f, 0, 2.4f, 1.f, 0, 1.40f); pair("lead_icelamp", 6.55f, 0, 6.0f, 1.f, 0, 1.60f); pair("lead_icelamp", 4.75f, 0, -.55f, .95f, 0, 1.25f);
      break;
    case EL_RING:   // two fists of stone, the drums, and the gong
      walls("lead_wall_rock", {.92f, .80f, .62f}, 2.7f);
      pair("lead_post", 6.15f, 0, -.15f, 1.15f, 0, .45f, COMES_DOWN); pair("lead_post", 6.15f, 0, 3.95f, 1.15f, 0, .65f, COMES_DOWN); pair("lead_post", 6.15f, 0, 8.05f, 1.15f, 0, .85f, COMES_DOWN); pair("lead_post", 2.05f, 0, -.15f, 1.15f, 0, .55f, COMES_DOWN);
      one("lead_gongframe", {0, 0, -1.55f}, 1.f, 0, .95f);
      pair("lead_banner", 1.95f, 0, -2.35f, 1.05f, 0, .80f, COMES_DOWN); pair("lead_banner", 6.0f, 0, -2.2f, 1.05f, 0, .95f, COMES_DOWN); pair("lead_banner", 7.7f, -.9f, 1.4f, 1.f, 1.25f, 1.05f, COMES_DOWN); pair("lead_banner", 7.8f, -1.2f, 4.4f, 1.f, 1.35f, 1.15f, COMES_DOWN);
      pair("lead_brazier", 7.0f, 0, 2.6f, 1.05f, 0, 1.20f, COMES_DOWN); pair("lead_brazier", 7.0f, 0, 6.3f, 1.f, 0, 1.30f, COMES_DOWN);
      break;
    case EL_GRAVES:   // the gate opens, and what was behind it comes out
      for (int i = 0; i < 6; i++) if (i != 2 && i != 3) one("lead_ironfence", {-7.5f + 3 * i + (i < 3 ? -.05f : .05f), 0, -2.45f}, 1, 0, .25f + .05f * std::fabs(i - 2.5f));
      one("lead_ironfence", {-2.45f, 0, -2.45f}, .62f, 0, .35f); one("lead_ironfence", {2.45f, 0, -2.45f}, .62f, 0, .35f);
      one("lead_gate", {0, 0, -2.40f}, 1.f, 0, .55f); one("lead_chapel", {-3.4f, -.6f, -8.2f}, 1.05f, .12f, .15f);
      for (int i = 0; i < 3; i++) pair("lead_ironfence", 8.2f, 0, -.9f + 3 * i, 1, 1.5708f, .45f + .1f * i);
      pair("lead_deadtree", 6.1f, 0, -1.6f, 1.25f, .3f, .50f); pair("lead_grave_1", 4.3f, 0, -1.0f, 1.05f, .1f, .80f); pair("lead_grave_0", 3.0f, 0, -1.15f, 1.f, -.1f, .90f);
      pair("lead_grave_0", 6.9f, 0, 1.4f, 1.f, .5f, 1.05f); pair("lead_grave_1", 7.0f, 0, 3.4f, .95f, .4f, 1.15f); pair("lead_grave_2", 6.8f, 0, 5.2f, 1.1f, .6f, 1.25f); pair("lead_grave_0", 7.0f, 0, 7.2f, .9f, .4f, 1.35f);
      pair("lead_bonehand", 3.6f, 0, -.35f, .95f, .2f, 2.90f); pair("lead_bonehand", 5.5f, 0, -.35f, .8f, -.3f, 3.15f); pair("lead_bonehand", 6.35f, 0, 2.5f, .85f, .7f, 3.30f); pair("lead_bonehand", 6.4f, 0, 6.3f, .8f, .4f, 3.45f);
      break;
    case EL_DRAGON:   // the oldest one wakes in the wall
      walls("lead_wall_rock", {.42f, .50f, .56f}, 2.9f);
      one("lead_dragonhead", {0, -.15f, -2.35f}, 1.02f, 0, .55f);
      one("lead_dragon", {-4.6f, 0, -1.15f}, 1.05f, 0, .75f); one("lead_dragon", {4.6f, 0, -1.15f}, -1.05f, 0, .90f);
      one("lead_dragon", {-7.0f, 0, 2.2f}, .90f, 0, 1.05f); one("lead_dragon", {7.0f, 0, 2.2f}, -.90f, 0, 1.15f);
      pair("lead_fang_1", 6.6f, 0, -.6f, 1.f, 3.14f, .5f); pair("lead_fang_1", 7.0f, 0, 5.0f, 1.f, 3.14f, 1.25f); pair("lead_fang_2", 6.8f, 0, 7.3f, 1.1f, 3.14f, 1.35f); pair("lead_brazier", 2.75f, 0, -.8f, 1.f, 0, 1.2f, COMES_DOWN); pair("lead_brazier", 6.7f, 0, 3.7f, .95f, 0, 1.4f, COMES_DOWN);
      break;
    case EL_EIGHT:   // the light of the eight meets, and makes a crown
      walls("lead_wall_champ", {.80f, .82f, 1.f}, 2.9f);
      one("lead_throne", {0, 0, -1.85f}, 1.02f, 0, .60f);
      for (int i = 0; i < 8; i++) { const V3 p = eliteStone(i); one("lead_pedestal", {p.x, 0, p.z}, 1.05f, 0, .35f + .05f * i); }
      pair("lead_pennant", 3.55f, 0, -2.35f, 1.f, 0, .75f, COMES_DOWN); pair("lead_pennant", 6.0f, 0, -2.25f, 1.f, 0, .85f, COMES_DOWN);
      pair("lead_lighttower", 7.6f, 0, -1.2f, 1.f, .5f, .55f); pair("lead_lighttower", 7.6f, 0, 6.6f, .85f, .9f, .95f);
      break;
    default: break;
  }
  static const std::vector<const char*> MOVES[5] = {{"lead_flake"}, {"lead_rope", "lead_gong", "lead_drum", "lead_fist"}, {"lead_moon", "lead_bat", "lead_gateleaf", "lead_spirit"}, {"lead_wyrmhead", "lead_wyrmbody"},
    {"lead_amber", "lead_shell", "lead_coil", "lead_petal", "lead_heart", "lead_lantern", "lead_ring", "lead_gem_0", "lead_volcano", "lead_tooth_1", "lead_crown"}};
  for (const char* s : MOVES[ar.who - EL_LAKE]) leadMesh(s);
}

// ---------- the floor, in squares of four dots ----------
static void eliteFloor(Mesh& m) {
  const GymRect f = gymField(); const float M = ar.apron, k = arenaOpen(), g = .125f; const V3 mid{(f.x0 + f.x1) / 2, 0, (f.z0 + f.z1) / 2};
  if (k <= 0) return;
  const float t = ar.back ? 99 : ar.t;
  for (float z = f.z0 - M; z < f.z1 + 4.2f; z += g) for (float x = f.x0 - M; x < f.x1 + M; x += g) {
    const int i = (int)std::floor(x * 4 + .01f), j = (int)std::floor(z * 4 + .01f); const float cx = x + g / 2, cz = z + g / 2, n = rnd(i, j, 131), far = std::hypot(cx - rt.boss.x, cz - rt.boss.z), out = std::hypot(cx - mid.x, cz - mid.z);
    const float reach = std::min(k * 14, 3 + t * 9);
    if ((ar.who == EL_LAKE ? far + n * 1.3f : out) > reach) continue;
    const float w = gymNoise(cx * .7f, cz * .9f, 3), dx = (cx - mid.x), dz = (cz - mid.z); V3 c{1, 1, 1};
    switch (ar.who) {
      case EL_LAKE: { // clear ice: deep and light places, thin white cracks, long gleams
        const float q1 = std::fabs(std::sin(cx * .55f + 1.3f * std::sin(cz * .62f + 1)) - .25f), q2 = std::fabs(std::sin(cz * .70f - 1.1f * std::sin(cx * .47f)) + .35f); c = mixv({.30f, .58f, .87f}, {.50f, .78f, .96f}, w * .9f + .06f * n);
        const float gl = std::fmod(cx + cz * .75f + 40, 6.f); if (gl < .55f || (gl > .8f && gl < 1.0f)) c = c + V3{.10f, .08f, .05f}; if (std::min(q1, q2) < .06f) c = c + V3{.13f, .11f, .05f}; break; }
      case EL_RING: { const bool plank = ((j % 4) + 4) % 4 == 0; c = mixv({.80f, .60f, .36f}, {.92f, .74f, .48f}, .5f * rnd(i / 14 + (j / 4) * 7, j / 4, 132) + .4f * n); if (plank) c = c * .82f; if (std::fabs(dx) > 6.f || std::fabs(dz) > 4.f) c = V3{.62f, .50f, .40f} * (.9f + .15f * n); break; }
      case EL_GRAVES: { const float path = std::fabs(dx + .5f * std::sin(cz * .8f)); c = mixv({.22f, .32f, .30f}, {.36f, .47f, .38f}, w * .7f + .4f * n); if (path < 1.5f + .3f * n) c = mixv({.44f, .39f, .46f}, {.56f, .50f, .56f}, n); break; }
      case EL_DRAGON: { // three tails wound into each other in a double ring
        const float r = std::hypot(dx, dz), a = std::atan2(dz, dx), u = std::fmod(a + 20 * 3.14159f - r * .95f, 2.0944f) / 2.0944f; c = mixv({.26f, .45f, .49f}, {.33f, .55f, .58f}, .5f * rnd(i >> 2, j >> 2, 134) + .3f * n);
        const V3 au{.88f, .68f, .32f}; if ((r > 3.62f && r < 3.86f) || (r > 3.40f && r < 3.50f) || r < .32f) c = au; else if (r < 3.2f && r > .5f && u < .30f * (1 - r / 3.4f) + .05f) c = au; break; }
      case EL_EIGHT: { const float r = std::hypot(dx, dz); c = mixv({.78f, .75f, .74f}, {.88f, .85f, .82f}, .6f * rnd(i >> 3, j >> 3, 135) + .3f * n); if (((i % 8) + 8) % 8 == 0 || ((j % 8) + 8) % 8 == 0) c = c * .88f; if (r > 3.3f && r < 3.8f) c = {.92f, .72f, .32f};
        for (int q = 0; q < 8; q++) { const V3 s = leadBack() + eliteStone(q); const float ax = s.x - mid.x, az = s.z - mid.z, l = std::hypot(ax, az), u = (dx * ax + dz * az) / l, v = std::fabs(dx * az - dz * ax) / l; if (u > 3.8f && u < l - .6f && v < .17f) c = V3{.35f, .33f, .36f} + EL_TYPE[q] * (.38f * eliteLit(q)); } break; }
    }
    arenaQuad(m, x, z, x + g, z + g, .010f, c);
  }
}
// far behind: a sky in broad steps of colour, as a wall that stands across the view
static void eliteSky(Mesh& m) {
  if (!eliteOpenAir()) return;
  const V3 b = leadBack(); const float z = -21;
  for (float y = -30; y < 8; y += .4f) {
    const float u = cl01((y + 13) / 16);   // 0 far below, 1 at the upper edge of the picture
    const V3 c = u > .62f ? mixv({.17f, .10f, .30f}, {.03f, .03f, .10f}, (u - .62f) / .38f) : mixv({.02f, .02f, .06f}, {.17f, .10f, .30f}, u / .62f);
    gymLit(m, b + V3{-34, y, z}, b + V3{34, y, z}, b + V3{34, y + .4f, z}, b + V3{-34, y + .4f, z}, c);
  }
  for (int i = 0; i < 90; i++) { const float x = -17 + 34 * rnd(i, 1, 139), y = -5 + 9 * rnd(i, 2, 139), r = .025f + .035f * rnd(i, 3, 139), v = .5f + .7f * rnd(i, 4, 139); gymLit(m, b + V3{x - r, y - r, z + .3f}, b + V3{x + r, y - r, z + .3f}, b + V3{x + r, y + r, z + .3f}, b + V3{x - r, y + r, z + .3f}, V3{.9f, .9f, 1.1f} * v); }
}

// ---------- what moves by itself ----------
// The dragon of light: comes out of the mouth, goes round the ground, and from then on it circles behind and above.
static V3 eliteWyrm(float s) {   // where its body is; s: how far along the way
  const float a = s * .42f; const V3 round = V3{std::sin(a) * 7.4f, 3.0f + .75f * std::sin(a * 2.1f), 1.7f - 4.1f * std::cos(a)};
  const float out = smooth01(s / 3.2f); return mixv(V3{0, 1.75f, -3.0f}, round, out) + V3{0, .22f * std::sin(s * 1.7f - rt.T * 2), 0};
}
static const int WYRM = 52;
static float eliteWyrmAt() { const float t = elitePast(EL_PEAK + .15f); return t <= 0 ? 0 : ar.back ? 30 + rt.T * 3.2f : t < 3 ? t * 5.2f : 15.6f + (rt.t < 0 ? 0 : (t - 3) * 3.2f); }
// the little ghosts: a stream through the gate, then each has its own round between the stones
static V3 eliteSpirit(int i, float& size) {
  const float T = rt.T, t = elitePast(EL_PEAK - .35f + .13f * i), a = T * (.32f + .03f * i) + i * 1.05f, side = i & 1 ? 1 : -1; size = smooth01(t / .35f);
  const V3 home{side * (4.6f + 1.9f * std::sin(a)), 1.6f + .45f * std::sin(a * 2.3f + i), -.9f + (i % 4) * 1.7f + .5f * std::cos(a * 1.3f)};
  const float u = smooth01(t / 1.9f), w = i * 1.05f + t * 3.2f; const V3 way{std::sin(w) * 2.6f * u, 1.1f + 1.7f * u + .3f * std::cos(w), -3.4f + 5.6f * u};
  return ar.back ? home : mixv(way, home, smooth01((t - 1.0f) / 1.6f));
}
static float eliteDrum(int i) { float v = 0; for (float at : {1.45f, 1.75f, 2.05f, 2.25f, 2.40f, 2.52f}) { const float d = elitePast(at + .03f * i); if (d >= 0 && d < .22f) v = 1 - d / .22f; } return std::max(v, lead.beat); }   // the skin of a drum after a blow

static void eliteDraw(bool shadow) {
  const V3 b = leadBack(); const float T = rt.T, past = elitePast(EL_PEAK);
  if (ar.who == EL_LAKE) {
    // the blades shoot up together, too far, and settle
    const float k = ar.back ? arenaDone(0) : past <= 0 ? 0 : 1 - std::exp(-past * 7.5f) * std::cos(past * 13);
    if (k > .02f) leadPut("lead_icefan", b + V3{0, -.1f, -1.95f}, 1.06f * std::min(1.f, .55f + .45f * k), about(AX, -.05f), k * (1 + .05f * lead.beat));
    const float f = gymPop(arenaDone(1.f, .9f)); if (!shadow) leadPut("lead_flake", b + V3{0, 2.35f + 1.3f * smooth01(past / .5f + .3f), -1.25f}, (1.25f + .35f * eliteSwell(EL_PEAK, .5f, .6f)) * f * (1 + .06f * lead.beat), about(AX, 1.25f) * about(AY, T * .35f + 9 * smooth01((past + 1.1f) / 1.3f)));
  }
  if (ar.who == EL_RING) {
    const float k = arenaDone(1.25f, .3f); const Quat side = about(AY, 1.5708f);
    if (k > 0) for (float y : {.72f, 1.29f}) { const float j = .03f * lead.beat * std::sin(T * 40);
      for (int s : {-1, 1}) { leadPut("lead_rope", b + V3{s * 4.1f, y + j - (1 - k), -.15f}, 1.025f, about(AY, 0)); for (int i = 0; i < 2; i++) leadPut("lead_rope", b + V3{s * 6.15f, y - j - (1 - k), 1.9f + 4.1f * i}, 1.025f, side); }
      leadPut("lead_rope", b + V3{0, y + j - (1 - k), -.15f}, 1.025f, about(AY, 0)); }
    for (int i = 0; i < 4; i++) { const float g = arenaDone(1.f + .08f * i, .35f), hit = eliteDrum(i), X[4] = {-6.55f, -5.30f, 5.30f, 6.55f}; if (g > 0) leadPut("lead_drum", b + V3{X[i], .06f * hit - 3 * (1 - gymPop(g)), i % 3 ? -1.15f : -.35f}, (i % 3 ? .86f : .75f) * (1 + .07f * hit), about(AY, X[i] < 0 ? .12f : -.12f), 1 - .06f * hit); }
    const float up = arenaDone(1.05f, .4f), swing = (past > 0 && past < 5 ? .55f * std::exp(-past * 1.1f) : 0) + .35f * lead.beat;
    leadPut("lead_gong", b + V3{0, 1.60f - 3 * (1 - gymPop(up)), -1.50f}, .93f, about(AX, swing * std::sin(T * 9)));
    // the fists rise with the last roll of the drums and stop with the gong
    const float r = ar.back ? arenaDone(0) : cl01((past + .75f) / .75f), h = ar.back ? r : r * r * (3 - 2 * r); if (r > 0) for (int s : {-1, 1}) leadPut("lead_fist", b + V3{s * 3.55f + (r < 1 && !ar.back ? .04f * std::sin(T * 60 + s) : 0), -3.7f * (1 - h), -1.45f}, s * 1.26f, about(AY, s * -.16f));
  }
  if (ar.who == EL_GRAVES) {
    const float open = ar.back ? 1 : smooth01((past + .75f) / .8f) , up = gymPop(arenaDone(.55f)), a = open * (1.35f + .05f * leadWave(1)) ;
    for (int s : {-1, 1}) leadPut("lead_gateleaf", b + V3{s * -1.22f, .02f - 3.1f * (1 - up), -2.40f}, s, about(AY, s * -a));
    if (!shadow) {
      const float k = arenaDone(.3f, 1.4f); leadPut("lead_moon", b + V3{4.4f, -4.f + 4.3f * k, -13.f}, 2.1f, about(AY, .2f));
      if (!ar.back) for (int i = 0; i < 14; i++) { const float a2 = T * (.55f + .06f * (i % 9)) + i * 1.7f, come = smooth01((ar.t - 1.3f - .1f * i) / .6f); const V3 p = b + V3{std::sin(a2) * 6.8f, 2.9f + .7f * std::sin(a2 * 2.3f + i), -1.6f + 2.4f * std::cos(a2 * .8f + i)}; const float flap = .7f * std::sin(T * 13 + i * 2); const Quat q = about(AY, a2 + 1.57f); leadPut("lead_bat", p, .55f * come, q * about(AZ, flap)); leadPut("lead_bat", p, .55f * come, q * about(AY, 3.14159f) * about(AZ, flap)); }
      const float here_ = ar.back ? arenaDone(0, .4f) : 1;
      for (int i = 0; i < 10; i++) { float z; const V3 p = eliteSpirit(i, z), n = eliteSpirit((i), z); (void)n; if (z > .02f) leadPut("lead_spirit", b + p, (.62f + .10f * (i % 3)) * z * here_ * (1 + .25f * lead.beat), about(AY, .45f * std::sin(T * .9f + i * 2)) * about(AZ, .16f * leadWave(i, 1.9f))); }
    }
  }
  if (ar.who == EL_DRAGON && !shadow) {
    const float s = eliteWyrmAt(), here_ = ar.back ? arenaDone(0, .4f) : 1;
    if (s > 0) for (int i = 0; i < WYRM; i++) {
      const float q = s - .21f * i; if (q <= .05f) break; const V3 p = eliteWyrm(q), n = eliteWyrm(q + .1f), d = norm(n - p);
      const Quat turn = about(AY, -std::atan2(d.z, d.x)) * about(AZ, std::asin(std::max(-1.f, std::min(1.f, d.y)))); const float grow = std::min(1.f, q / 1.2f) * here_ * (1 + .12f * lead.beat);
      if (!i) leadPut("lead_wyrmhead", b + p, .95f * grow, turn); else leadPut("lead_wyrmbody", b + p, (1.12f - .95f * std::pow(i / (float)WYRM, 2.f)) * grow, turn);
    }
  }
  if (ar.who == EL_EIGHT) {
    for (int i = 0; i < 8; i++) {
      const float g = gymPop(eliteLit(i)); if (g <= .02f) continue; const V3 p = b + eliteStone(i); const float hop = .05f * leadWave(i) + .10f * lead.beat; const V3 q = p + V3{0, .10f + hop, 0};
      switch (i) {
        case 0: leadPut("lead_amber", p, .85f * g, about(AY, T * .4f)); break;
        case 1: leadPut("lead_shell", p, .55f * g, about(AY, .5f)); break;
        case 2: leadPut("lead_coil", p, .42f * g, about(AY, 0)); break;
        case 3: for (int r = 0; r < 2; r++) for (int l = 0; l < 7; l++) leadPut("lead_petal", q, .60f * g * (r ? .72f : 1), about(AX, .55f) * about(AY, PI2 * (l + r * .5f) / 7) * about(AZ, r ? .8f : .3f)); leadPut("lead_heart", q, .55f * g, about(AX, .55f)); break;
        case 4: leadPut("lead_lantern", p, .80f * g, about(AY, 0)); break;
        case 5: leadPut("lead_ring", p + V3{0, .60f, 0}, .52f * g, about(AX, 1.2f) * about(AY, T)); leadPut("lead_ring", p + V3{0, .60f, 0}, .38f * g, about(AZ, 1.1f + T * .6f)); leadPut("lead_gem_0", p + V3{0, .36f, 0}, .42f * g, about(AY, T * 1.4f)); break;
        case 6: leadPut("lead_volcano", p, .34f * g, about(AY, .4f)); break;
        case 7: leadPut("lead_tooth_1", p, .52f * g, about(AY, .3f)); break;
      }
    }
    const float c = ar.back ? arenaDone(0) : past <= 0 ? 0 : 1 - std::exp(-past * 6) * std::cos(past * 11); if (c > .02f) leadPut("lead_crown", b + EL_CROWN + V3{0, -.45f + .10f * leadWave(2), 0}, 1.05f * c * (1 + .08f * lead.beat), about(AX, .20f) * about(AY, T * .55f + 7 * std::exp(-std::max(0.f, past) * 1.6f)));
  }
}

// ---------- light ----------
static float eliteDark() {
  const float k = arenaDone(.1f, 1.f), hush = .16f * eliteSwell(EL_PEAK, .9f, .15f);   // it gets darker just before the great moment
  switch (ar.who) { case EL_LAKE: return .16f * k + hush; case EL_RING: return .24f * k + hush; case EL_GRAVES: return .46f * k; case EL_DRAGON: return .36f * k + hush; case EL_EIGHT: return .48f * k + hush; }
  return 0;
}
static void eliteLights(std::vector<LeadLight>& L) {   // eight at the most
  const float k = arenaDone(.8f, .7f), hit = 1 + .8f * lead.beat, flick = 1 + .10f * std::sin(rt.T * 13) + .07f * std::sin(rt.T * 29), peak = eliteSwell(EL_PEAK, .12f, 1.1f), past = elitePast(EL_PEAK);
  auto both = [&](float x, float y, float z, V3 c, float power) { for (int s : {-1, 1}) L.push_back({leadAt({s * x, y, z}), c, power * k}); };
  const V3 fire{1.9f, .75f, .22f};
  switch (ar.who) {
    case EL_LAKE: L.push_back({leadAt({0, 2.2f, -.5f}), {.55f, 1.0f, 1.5f}, k * hit * (.35f + .55f * (past > 0) + 1.3f * peak)}); both(4.75f, 1.4f, .2f, {.45f, .95f, 1.5f}, .7f * hit); both(6.3f, 1.3f, 2.8f, {.45f, .95f, 1.5f}, .7f * hit); both(6.3f, 1.3f, 6.2f, {.45f, .95f, 1.5f}, .6f); break;
    case EL_RING: L.push_back({leadAt({0, 2.f, -.6f}), {1.7f, 1.05f, .4f}, k * hit * (.35f + 1.9f * peak)}); both(3.75f, 2.2f, -.7f, {1.6f, 1.0f, .5f}, .75f * hit + .8f * peak); both(6.8f, 1.5f, 2.8f, fire, .85f * hit * flick); both(6.8f, 1.4f, 6.4f, fire, .7f * flick); break;
    case EL_GRAVES: L.push_back({leadAt({2.5f, 4.5f, -2.f}), {.75f, .72f, 1.2f}, 1.5f * k}); L.push_back({leadAt({0, 1.5f, -1.4f}), {.45f, .85f, 1.8f}, k * hit * (.35f * (past > -.7f) + 1.8f * peak)}); both(3.1f, 1.1f, -.5f, {.40f, .75f, 1.6f}, .8f * hit * flick); both(6.4f, 1.f, 2.4f, {.40f, .75f, 1.6f}, .8f * hit * flick); both(6.4f, .9f, 6.2f, {.40f, .75f, 1.6f}, .6f * flick); break;
    case EL_DRAGON: { L.push_back({leadAt({0, 1.8f, -.6f}), mixv(fire, {.6f, 1.6f, 1.9f}, cl01(past / .4f)), k * hit * (.45f + 1.8f * peak) * flick}); both(2.75f, 1.4f, -.4f, fire, .7f * hit * flick); both(5.9f, 2.4f, 2.4f, {.35f, 1.1f, 1.25f}, .8f * hit); both(6.4f, 1.3f, 4.4f, fire, .5f * flick); const float s = eliteWyrmAt(); if (s > 0 && !ar.back) L.push_back({leadBack() + eliteWyrm(s), {.35f, 1.3f, 1.6f}, 1.1f}); break; }
    case EL_EIGHT: { // the lamps of two neighbours are one, so that the crown has its own
      const int A[6] = {0, 1, 2, 5, 6, 7}; for (int i : A) L.push_back({leadAt(eliteStone(i) + V3{0, .6f, .5f}), i == 2 ? mixv(EL_TYPE[2], EL_TYPE[3], .5f) : i == 5 ? mixv(EL_TYPE[5], EL_TYPE[4], .5f) : EL_TYPE[i], .95f * eliteLit(i) * hit}); L.push_back({leadAt({0, 2.8f, -.2f}), {1.9f, 1.5f, .75f}, k * hit * (.75f * (past > 0) + 1.4f * peak)}); break; }
  }
}

// ---------- soft things ----------
static void eliteFx(Mesh& o, V3 R, V3 Up, V3 way) {
  const V3 b = leadBack(), X{1, 0, 0}, Z{0, 0, -1}; const float k = arenaDone(.8f, .7f), T = rt.T, past = elitePast(EL_PEAK), peak = eliteSwell(EL_PEAK, .10f, .9f); if (k <= 0) return;
  auto glow = [&](V3 p, float s, V3 c, float a) { fxQuad(o, b + p, R * s, Up * s, c, a * k, 0, 0, 0); };
  auto fire = [&](V3 p, float size, V3 low, V3 high, float seed) { fxQuad(o, b + p + V3{0, size * .55f, .02f}, R * (size * .55f), Up * size, low, .9f * k, 3, 0, seed); fxQuad(o, b + p + V3{0, size * .30f, .04f}, R * (size * .30f), Up * (size * .55f), high, .85f * k, 3, 0, seed + 7); };
  auto beam = [&](V3 from, V3 to, float wide, V3 c, float a) { const V3 d = to - from; fxQuad(o, b + from + d * .5f, norm(cross(d, way)) * wide, d * .5f, c, a, 0, 0, 0); };
  auto rays = [&](V3 p, float len, V3 c, float a) { if (a > .01f) for (int i = 0; i < 12; i++) { const float an = i * .5236f + T * .10f, l = len * (.7f + .3f * std::sin(i * 2.7f)); const V3 d = R * std::cos(an) + Up * std::sin(an), s = R * -std::sin(an) + Up * std::cos(an); fxQuad(o, b + p + d * (l * .5f), s * (.10f * l), d * (l * .5f), c, a * k, 0, 0, 0); } };
  auto ring = [&](V3 p, float r, V3 c, float a) { if (a > .01f) fxQuad(o, b + p, R * r, Up * r, c, a * k, 10, 0, 0); };
  const V3 f1{2.2f, .75f, .12f}, f2{2.8f, 1.9f, .5f};
  switch (ar.who) {
    case EL_LAKE:
      // northern lights over the frozen fall, three curtains (the third only a tall picture shows)
      for (int l = 0; l < 3; l++) for (int i = 0; i < 16; i++) { const float x = -8 + 1.05f * i, w = std::sin(i * .7f + T * .6f + l * 2), h = 1.3f + .4f * std::sin(i * 1.1f - T * .8f + l); fxQuad(o, b + V3{x, 3.8f + .9f * l + .35f * w, -2.8f - .6f * l}, X * .85f, V3{.25f * w, h, 0}, mixv({.25f, 1.25f, .80f}, {.60f, .45f, 1.5f}, .5f + .5f * std::sin(i * .45f + T * .35f + l * 2)), (.26f + .10f * w + .15f * lead.beat + .20f * peak) * (l ? .6f : 1) * k, 17, 0, i); }
      fxQuad(o, b + V3{0, .05f, 4.f}, X * 5.9f, Z * 3.9f, {.55f, .95f, 1.25f}, (.16f + .25f * peak) * k, 18, 0, 0);
      for (int s : {-1, 1}) for (V3 p : {V3{4.75f, 1.12f, -.40f}, V3{6.55f, 1.18f, 2.55f}, V3{6.55f, 1.18f, 6.15f}}) glow({s * p.x, p.y, p.z}, .85f, {.40f, .85f, 1.4f}, .30f + .05f * leadWave(p.z + s) + .25f * lead.beat);
      glow({0, 2.7f, .1f}, 2.5f, {.35f, .75f, 1.35f}, .08f * (past > 0) + .06f * lead.beat + .22f * peak); rays({0, 2.6f, -1.0f}, 5.f, {.5f, 1.0f, 1.5f}, .13f * peak); if (past > 0 && past < .7f) ring({0, 2.7f, .1f}, .6f + 3.0f * past, {.7f, 1.3f, 1.8f}, .5f * (1 - past / .7f));
      break;
    case EL_RING:
      for (int s : {-1, 1}) { fxQuad(o, b + V3{s * 2.6f, 2.2f, .4f}, X * 1.3f, V3{s * .8f, 2.6f, 0}, {1.4f, 1.1f, .6f}, .12f * k, 17, 0, s);
        for (V3 p : {V3{7.0f, 1.02f, 2.65f}, V3{7.0f, .98f, 6.35f}}) { glow({s * p.x, p.y + .3f, p.z + .1f}, 1.1f, {1.7f, .55f, .10f}, .20f + .2f * lead.beat); fire({s * p.x, p.y, p.z}, .60f * (1 + .5f * lead.beat + .7f * peak), f1, f2, p.z + s); } }
      for (int i = 0; i < 4; i++) { const float X4[4] = {-6.55f, -5.30f, 5.30f, 6.55f}, v = eliteDrum(i); if (v > .05f) ring({X4[i], .95f, -.3f}, .7f + 1.1f * (1 - v), {1.5f, .95f, .45f}, .55f * v); }
      if (past > 0 && past < 1.6f) for (int i = 0; i < 4; i++) { const float u = (past - .16f * i) / .95f; if (u > 0 && u < 1) ring({0, 1.9f, -.3f}, .7f + 2.0f * u, {1.7f, 1.15f, .5f}, .55f * (1 - u) * (1 - u)); } glow({0, 1.9f, -.3f}, 1.8f, {1.7f, 1.05f, .4f}, .34f * peak);
      break;
    case EL_GRAVES: {
      glow({4.4f, .4f, -12.f}, 4.6f, {.55f, .50f, .95f}, .32f); glow({-3.4f, 1.6f, -6.6f}, 1.9f, {1.5f, .85f, .30f}, .20f + .03f * leadWave(3, 5));
      for (int s : {-1, 1}) { glow({s * 1.55f, 3.02f, -2.2f}, .8f, {.30f, .70f, 1.5f}, .40f); fire({s * 1.55f, 2.86f, -2.15f}, .34f, {.25f, .75f, 2.0f}, {1.2f, 2.0f, 2.8f}, s * 3.f); }
      // the light that pours through the open gate
      const float open = ar.back ? 1 : smooth01((past + .7f) / .8f); fxQuad(o, b + V3{0, 1.6f, -2.75f}, X * 1.25f, V3{0, 1.7f, 0}, {.45f, .95f, 1.9f}, (.30f + .55f * peak + .10f * leadWave(2)) * open * k, 0, 0, 0); fxQuad(o, b + V3{0, .05f, -.6f}, X * (1.5f + .5f * open), Z * 2.4f, {.40f, .85f, 1.7f}, (.22f + .35f * peak) * open * k, 0, 0, 0); rays({0, 1.6f, -2.5f}, 4.5f, {.45f, .9f, 1.7f}, .28f * peak);
      for (int i = 0; i < 10; i++) { float z; const V3 p = eliteSpirit(i, z); if (z > .02f && !ar.back) { glow(p, .80f * z, {.18f, .50f, 1.4f}, .22f + .2f * lead.beat); for (int q = 1; q < 4; q++) glow(p + V3{.10f * q * std::sin(T * 3 + i), -.10f * q, -.16f * q}, (.45f - .09f * q) * z, {.30f, .70f, 1.6f}, .16f); } }
      for (int i = 0; i < 6; i++) { const float s = i & 1 ? 1 : -1; const V3 p[3] = {{3.6f, .75f, -.75f}, {6.6f, .65f, 2.4f}, {6.6f, .6f, 6.2f}}; V3 q = p[i / 2]; q.x *= s; q.x += .25f * leadWave(i, .7f); q.y += .18f * leadWave(i + 3, 1.3f); glow(q + V3{0, .15f, 0}, .8f, {.20f, .55f, 1.4f}, .30f + .2f * lead.beat); fire(q, .46f * (1 + .6f * lead.beat), {.25f, .75f, 2.0f}, {1.2f, 2.0f, 2.8f}, i * 5.f); }
      break; }
    case EL_DRAGON: {
      const float wake = smooth01((ar.t - EL_PEAK + .75f) / .35f) * (ar.back ? 1.f : 1.f), roar = std::max(lead.beat * .8f, ar.back ? 0.f : cl01((past + .05f) / .12f) * cl01((1.15f - past) / .4f));
      for (int s : {-1, 1}) { fire({s * 2.75f, .98f, -.75f}, .55f * (1 + .5f * lead.beat), f1, f2, 3.f + s); glow({s * 2.75f, 1.3f, -.65f}, 1.0f, {1.7f, .55f, .10f}, .20f); fire({s * 6.7f, .92f, 3.75f}, .50f, f1, f2, 5.f + s);
        glow({s * .67f, 2.73f, -2.55f}, .55f + .25f * roar, {2.4f, .95f, .20f}, (.45f + .35f * roar) * wake);   // the eyes of the oldest one
        for (int j = 0; j < 2; j++) { const float z = j ? .90f : 1.05f; const V3 at{s * ((j ? 7.0f : 4.6f) - 1.62f * z), 2.95f * z, (j ? 2.2f : -1.15f) + .66f * z}; glow(at, .50f, {2.0f, .75f, .18f}, (.30f + .3f * roar) * wake); } }
      glow({0, 1.75f, -2.2f}, 1.0f + .8f * roar, {2.0f, .75f, .15f}, (.30f + .05f * leadWave(1, 6)) * wake + .4f * roar);
      // its breath parts in two over their heads
      if (roar > .03f) for (int m : {-1, 1}) for (int q = 0; q < 20; q++) { const float u = std::fmod(q / 20.f + T * 1.5f, 1.f), w = .45f + 1.7f * u; const V3 at{m * (.15f + 6.4f * u), 1.75f + 1.1f * std::sin(u * 3.f) + .3f * u * std::sin(q * 2.4f + T * 5), -2.2f + 4.2f * u}; fxQuad(o, b + at, R * w * .55f, Up * w * .55f, mixv({2.4f, 1.6f, .45f}, {1.8f, .40f, .08f}, u), roar * (1 - u * u) * .62f * k, 3, 0, q * 3 + std::floor(T * 14)); }
      const float s = eliteWyrmAt(); if (s > 0 && !ar.back) for (int i = 0; i < WYRM; i += 2) { const float q = s - .21f * i; if (q <= .05f) break; glow(eliteWyrm(q), .80f - .010f * i, {.06f, .40f, 1.1f}, .09f + .08f * lead.beat); }
      rays({0, 1.8f, -2.f}, 5.f, {1.8f, .75f, .2f}, .22f * peak);
      break; }
    case EL_EIGHT: {
      const V3 top = EL_CROWN; const float meet = ar.back ? 0 : cl01((past + .55f) / .35f) * cl01((1.5f - past) / .8f);
      for (int i = 0; i < 8; i++) { const float l = eliteLit(i), pop = std::max(0.f, 1 - std::fabs(ar.t - 1.25f - .17f * i) / .35f) * !ar.back; const V3 p = eliteStone(i) + V3{0, .35f, .12f}; glow(p, .95f + .5f * pop, EL_TYPE[i], (.15f + .22f * pop + .18f * lead.beat) * l); fxQuad(o, b + p + V3{0, 1.5f, -.1f}, X * .42f, V3{0, 1.9f, 0}, EL_TYPE[i], (.20f + .30f * pop) * l * k, 17, 0, i);
        if (i == 6) fire(p + V3{0, .28f, 0}, .42f * l, f1, f2, 9); if (i == 4) fire(p + V3{0, .25f, .15f}, .26f * l, {1.2f, .35f, 2.0f}, {2.2f, 1.4f, 2.6f}, 4);
        if (meet > .01f) { const V3 e = mixv(p, top, cl01((past + .55f) / .35f)); beam(p, e, .20f, EL_TYPE[i], .55f * meet); beam(p, e, .05f, {2.4f, 2.3f, 2.1f}, .8f * meet); glow(e, .5f, EL_TYPE[i], .6f * meet); } }
      if (past > 0) { glow(top, 1.7f, {1.5f, 1.1f, .45f}, .20f + .5f * peak + .15f * lead.beat); rays(top, 2.6f + 3.4f * peak, {1.7f, 1.25f, .5f}, .07f + .15f * peak); fxQuad(o, b + V3{0, 2.2f, -1.3f}, X * 1.1f, V3{0, 2.2f, 0}, {1.5f, 1.15f, .5f}, .14f * k, 17, 0, 3); } if (past > 0 && past < .8f) ring(top, .6f + 3.4f * past, {1.8f, 1.4f, .7f}, .6f * (1 - past / .8f));
      break; }
  }
}

// ---------- the place answers ----------
static void eliteFirework(V3 p, V3 c) {   // p from the middle of the back edge
  const V3 at = leadBack() + p; part(at, {0, 0, 0}, .25f, .3f, 1.4f, c * 1.6f, c, 1); for (int i = 0; i < 46; i++) { const float a = fr01() * PI2, u = frr(-1, 1), s = std::sqrt(1 - u * u), v = frr(2.6f, 3.4f); part(at, {std::cos(a) * s * v, u * v + .5f, std::sin(a) * s * v}, frr(.9f, 1.5f), .085f, .02f, c * 1.9f, c, 0, 1, -1.7f, 1.3f); }
}
static void eliteBurst(float power) {
  const GymRect f = gymField(); const V3 b = leadBack(); const int n = (int)(14 * power); auto side = [] { return fr01() < .5f ? -1.f : 1.f; };
  auto over = [&](float y) { return V3{f.x0 + (f.x1 - f.x0) * fr01(), y, f.z0 + (f.z1 - f.z0) * fr01()}; };
  switch (ar.who) {
    case EL_LAKE: for (int i = 0; i < n * 2; i++) part(b + V3{frr(-6.5f, 6.5f), frr(1.f, 3.f), frr(-1.4f, -.4f)}, {frr(-1.2f, 1.2f), frr(.4f, 2.4f), frr(.2f, 2.f)}, 1.2f, .09f, .04f, {.9f, 1.3f, 1.6f}, {.5f, .8f, 1.4f}, 6, .5f, -5); if (power > 1) eliteFirework({frr(-5, 5), frr(2.6f, 3.8f), -1.f}, {.45f, .95f, 1.5f}); break;
    case EL_RING: rtSE(171); rt.shake = std::max(rt.shake, .22f * power); rt.waves.push_back({b + V3{0, 0, .2f}, .4f, 5.f, 0, .7f, {.95f, .65f, .25f}, 1}); for (int i = 0; i < n; i++) puff(b + V3{side() * frr(3, 6.4f), 0, frr(-1.f, .2f)}, 1, 1.3f); if (power > 1) for (int i = 0; i < 40; i++) { const float s = side(); part(b + V3{s * 6.8f, 1.2f, 2.6f}, {-s * frr(.2f, 2.2f), frr(2.5f, 5.5f), frr(-1.f, 1.f)}, 1.4f, .10f, .03f, {2.8f, 1.5f, .35f}, {1.7f, .3f, .04f}, 0, 1, -5); } break;
    case EL_GRAVES: for (int i = 0; i < n; i++) part(b + V3{side() * frr(1.f, 6.6f), .3f, frr(-1.f, 0)}, {frr(-.3f, .3f), frr(1.f, 2.6f), frr(0, .6f)}, 1.4f, .22f, .05f, {.5f, 1.2f, 2.6f}, {.1f, .3f, 1.3f}, 3, 1); if (power > 1) for (int i = 0; i < 30; i++) part(over(.1f), {frr(-.3f, .3f), frr(1.2f, 3.2f), 0}, 2.f, .12f, .03f, {.6f, 1.4f, 2.6f}, {.2f, .5f, 1.6f}, 0, 1); break;
    case EL_DRAGON: rt.shake = std::max(rt.shake, .20f * power); for (int i = 0; i < n * 2; i++) { const float s = side(); part(b + V3{s * 2.8f, 3.0f, -.3f}, {-s * frr(.2f, 2.2f), frr(-.5f, 1.2f), frr(1.f, 3.f)}, .9f, .16f, .05f, {2.6f, 1.5f, .4f}, {1.7f, .3f, .05f}, 0, 1); } break;
    case EL_EIGHT: for (int i = 0; i < n * 2; i++) { const V3 c = EL_TYPE[(int)(fr01() * 7.99f)] * .62f; if (power > 1) part(b + V3{side() * frr(4.4f, 6.4f), .6f, frr(-.8f, 1.f)}, {frr(-3.2f, 3.2f), frr(4.f, 7.5f), frr(.4f, 3.4f)}, 2.8f, .085f, .08f, c, c, 6, 0, -5.f, .9f); else part(over(.1f), {0, frr(.8f, 2.f), 0}, 1.f, .06f, .02f, c * 1.5f, c, 6, .7f); } if (power > 1) for (int i = 0; i < 2; i++) eliteFirework({frr(-6, 6), frr(3.0f, 4.4f), frr(-1.4f, 0)}, EL_TYPE[(int)(fr01() * 7.99f)]); break;
  }
}
// what happens once, at the great moment
static void elitePeak() {
  const V3 b = leadBack(); rt.shake = std::max(rt.shake, ar.who == EL_GRAVES ? .25f : .55f); lead.beat = 1;
  switch (ar.who) {
    case EL_LAKE: rtSE(171); rtSE(131); rt.waves.push_back({b + V3{0, 0, -.6f}, .5f, 11.f, 0, 1.2f, {.55f, 1.1f, 1.6f}, 1}); rt.waves.push_back({b + V3{0, 0, -.6f}, .5f, 7.f, 0, .9f, {.9f, 1.3f, 1.6f}, 1}); for (int i = 0; i < 90; i++) { const float a = fr01() * 3.14f, v = frr(2.f, 7.f); part(b + V3{0, .6f, -1.2f}, {std::cos(a) * v, std::sin(a) * v, frr(0, 2.6f)}, frr(1.2f, 2.2f), .10f, .04f, {1.1f, 1.5f, 1.8f}, {.6f, .95f, 1.5f}, 6, .5f, -4, .6f); } for (int i = 0; i < 14; i++) puff(b + V3{frr(-3, 3), 0, -.8f}, 1, 1.8f); break;
    case EL_RING: rtSE(171); rtSE(199); for (float r : {5.f, 8.f, 12.f}) rt.waves.push_back({b + V3{0, 0, -.3f}, .4f, r, 0, .5f + r * .07f, {1.3f, .85f, .35f}, 1}); for (int i = 0; i < 26; i++) puff(b + V3{(i & 1 ? 1 : -1) * frr(2.6f, 5.f), 0, frr(-1.6f, -.6f)}, 1, 2.f); for (int i = 0; i < 50; i++) part(b + V3{(i & 1 ? 1 : -1) * frr(2.8f, 4.8f), frr(.2f, 2.8f), -1.4f}, {frr(-2.4f, 2.4f), frr(1.f, 4.5f), frr(.4f, 2.6f)}, 1.1f, .12f, .07f, {.66f, .54f, .42f}, {.44f, .35f, .28f}, 6, 0, -9); break;
    case EL_GRAVES: rtSE(199); rt.waves.push_back({b + V3{0, 0, -1.6f}, .4f, 8.f, 0, 1.3f, {.35f, .8f, 1.6f}, 1}); for (int i = 0; i < 40; i++) part(b + V3{frr(-1.1f, 1.1f), frr(.2f, 2.2f), -2.4f}, {frr(-1.6f, 1.6f), frr(-.1f, .8f), frr(1.6f, 5.f)}, 2.2f, frr(.4f, .7f), 1.5f, {.30f, .42f, .70f}, {.14f, .18f, .36f}, 8, 0, 0, .7f, .35f); break;
    case EL_DRAGON: rtSE(171); rtSE(144); rt.waves.push_back({b + V3{0, 0, -.6f}, .5f, 9.f, 0, 1.f, {1.7f, .7f, .2f}, 1}); for (int i = 0; i < 70; i++) part(b + V3{frr(-.5f, .5f), 1.8f, -2.f}, {frr(-3.4f, 3.4f), frr(.2f, 4.f), frr(1.5f, 6.f)}, frr(.9f, 1.9f), .13f, .03f, {2.8f, 1.5f, .35f}, {1.7f, .25f, .04f}, 0, 1, -3, .5f); break;
    case EL_EIGHT: rtSE(24); rtSE(208); rt.waves.push_back({b + V3{0, 0, .2f}, .5f, 10.f, 0, 1.1f, {1.7f, 1.25f, .5f}, 1}); for (int i = 0; i < 110; i++) { const float a = fr01() * PI2, v = frr(1.5f, 6.5f); const V3 c = i & 1 ? V3{1.f, .80f, .35f} : EL_TYPE[i / 2 % 8] * .62f; part(b + EL_CROWN, {std::cos(a) * v, std::sin(a) * v * .7f + 1.4f, frr(.2f, 3.f)}, frr(1.8f, 3.2f), .085f, .07f, c * 1.3f, c, 6, .3f, -3.4f, .8f); } for (int s : {-1, 1}) eliteFirework({s * 4.6f, 3.6f, -1.2f}, EL_TYPE[s < 0 ? 1 : 6]); break;
  }
}
static void eliteOften(float dt) {
  const GymRect f = gymField(); const V3 b = leadBack(); auto often = [&](float n) { return fr01() < n * dt; };
  auto over = [&](float y) { return V3{f.x0 + (f.x1 - f.x0) * fr01(), y, f.z0 + (f.z1 - f.z0) * fr01()}; };
  switch (ar.who) {
    case EL_LAKE: if (often(22)) part(over(3.2f) + V3{0, 0, -1}, {frr(-.1f, .3f), -.65f, .1f}, 4.4f, .045f, .045f, {.95f, .98f, 1.f}, {.95f, .98f, 1.f}, 6, .2f, 0, 0, .9f); if (often(5)) part(b + V3{frr(-3, 3), frr(.4f, 3.8f), -1.2f}, {0, 0, 0}, .5f, .02f, .20f, {1.6f, 1.9f, 2.2f}, {.6f, 1.f, 1.6f}, 7, 1); break;
    case EL_RING: if (often(7)) part(over(frr(.4f, 2.4f)), {.12f, -.06f, 0}, 3.f, .035f, .03f, {1.2f, .95f, .6f}, {.8f, .6f, .4f}, 0, .5f, 0, 0, .5f); if (often(9)) { const float s = fr01() < .5f ? -1 : 1; part(b + V3{s * 7.0f, 1.2f, fr01() < .5f ? 2.6f : 6.3f}, {frr(-.4f, .4f), frr(.9f, 1.9f), 0}, 1.4f, .05f, .02f, {2.4f, 1.2f, .3f}, {1.4f, .3f, .05f}, 0, 1); } break;
    case EL_GRAVES: if (often(12)) part(b + V3{frr(-7, 7), .12f, frr(-1, 7.5f)}, {.35f, .03f, 0}, 4.f, .6f, 1.2f, {.34f, .36f, .52f}, {.20f, .22f, .36f}, 8, 0, 0, 0, .26f); if (often(6) && elitePast(EL_PEAK - .6f) > 0) part(b + V3{frr(-1, 1), .15f, -2.3f}, {frr(-.4f, .4f), .04f, frr(.6f, 1.3f)}, 3.4f, .5f, 1.2f, {.32f, .46f, .74f}, {.16f, .22f, .40f}, 8, 0, 0, .1f, .30f); if (often(4)) part(over(.2f), {frr(-.2f, .2f), .5f, 0}, 2.4f, .07f, .03f, {.5f, 1.2f, 2.4f}, {.2f, .5f, 1.4f}, 0, 1); break;
    case EL_DRAGON: { if (often(16)) part(over(.1f), {frr(-.2f, .3f), frr(.5f, 1.1f), 0}, 2.4f, .04f, .02f, {2.4f, 1.1f, .25f}, {1.4f, .3f, .05f}, 0, 1); const float s = eliteWyrmAt(); if (s > 1 && often(26)) part(b + eliteWyrm(s - frr(0, 9)), {frr(-.2f, .2f), frr(-.5f, .1f), frr(-.1f, .2f)}, 1.3f, .07f, .02f, {.8f, 2.0f, 2.4f}, {.2f, .8f, 1.5f}, 0, 1); break; }
    case EL_EIGHT: if (often(16)) { const int i = (int)(fr01() * 7.99f); part(b + eliteStone(i) + V3{frr(-.3f, .3f), .2f, .1f}, {frr(-.1f, .1f), frr(.6f, 1.2f), .05f}, 1.8f, .05f, .02f, EL_TYPE[i] * 1.5f, EL_TYPE[i], 6, .8f); } if (elitePast(EL_PEAK) > 0 && often(14)) part(b + EL_CROWN + V3{frr(-1.1f, 1.1f), frr(-.5f, .3f), frr(-.3f, .5f)}, {0, -.5f, .1f}, 2.2f, .05f, .02f, {1.9f, 1.5f, .7f}, {1.2f, .8f, .3f}, 0, 1, -.2f); break;
  }
  if (ar.back) return;
  static float was = 0; auto at = [&](float s) { return was < s && ar.t >= s && ar.t < was + .06f; };   // nothing of it when it is hurried
  if (ar.who == EL_EIGHT) { for (int i = 0; i < 8; i++) if (at(1.05f + .17f * i)) rtSE(23); if (at(EL_PEAK - .5f)) rtSE(208); }
  if (ar.who == EL_RING) { for (float s : {1.45f, 1.75f, 2.05f, 2.25f, 2.40f, 2.52f}) if (at(s)) { rtSE(150); rt.shake = std::max(rt.shake, .16f); } }
  if (ar.who == EL_GRAVES && at(EL_PEAK - .7f)) rtSE(153);
  if (at(EL_PEAK)) elitePeak();
  was = ar.t;
}

// ---------- the colour of the two pictures at the beginning ----------
static int elitePerson() { return ar.who > LEAD_EARTH ? ar.who - EL_LAKE : -1; }
