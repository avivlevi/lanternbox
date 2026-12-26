// The Hall of Fame: a stage rises in the hall, each of the team comes out on it with its own light and a list beside it, and then all of them stand round the hero.
// Included by engine.cpp after wild.h, the drawing on the screen after modern.h (hallui.h). The shapes come from tools/leaders.py.
// The original stays in charge: its machine begins with a task, which is held until our ceremony is over. Then it keeps the team and shows it once more on plain screens;
// those run by hidden and quickly behind our last picture, up to the closing titles.
static const u32 HALL_TASK = 0x08083D1D, HALL_REST = 0x0800800B /* a routine that only returns */, HALL_TASKS = 0x03005090, HALL_BEGINS = 0x080F1EFD, HALL_SCREENS = 0x080F1DC1;
static struct Hall {
  bool on = false, fresh = true, done = false, cover = false, shown = false; int task = -1, n = 0, hidden = 0;
  float t = 0, was = 0, light = 0, last = -1 /* all have come: the closing picture begins */, end = -1, covered = 0;
  RtMon m[6]; std::vector<u32> px[6]; int foot[6], met[6]; float size[6], from[6], len = 2.9f; V3 home[6]; bool out[6];
  V3 mid, hero; int hdir = 1; float step = 0, boom = 0; std::vector<int> row;
} ha;
static bool hallOn() { return ha.on; }
int engineHall() { return !ha.on ? -1 : ha.cover ? 9 : (int)std::count(ha.out, ha.out + 6, true); }
static float haRamp(float a, float b) { return ease((ha.t - a) / std::max(.001f, b - a)); }
static bool haAt(float s) { return ha.was < s && ha.t >= s; }
static V3 haStage() { return ha.mid + V3{0, 0, .45f}; }
static const float STAGE_R = 1.52f, STAGE_Y = .30f, STAGE_AT = .75f;
static float haHigh(V3 p) { const float d = flat(p, haStage()); return STAGE_Y * haRamp(STAGE_AT, STAGE_AT + .8f) * (d < 1.18f ? 1 : d < 1.24f ? 1 - (d - 1.18f) / .12f : d < 1.46f ? .5f : cl01((STAGE_R + .06f - d) / .12f) * .5f); }   // the floor under somebody, with the two steps
static bool hallHides(int id) { return ha.on && id == r8(0x02037078 + 4); }   // the hero of the original stays before the machine; ours walks to the middle
static V3 haCol(int i) { V3 c = typeCol(ha.m[i].t1); const float m = std::max({c.x, c.y, c.z, .1f}); return mixv(c * (1 / m), {1, .95f, .85f}, .22f); }
static int haNow() { for (int i = ha.n - 1; i >= 0; i--) if (ha.t >= ha.from[i] - .1f) return ha.t < ha.last ? i : -1; return -1; }

static void hallBegin(int task) {
  const u32 tk = HALL_TASKS + 40 * task; C->busWrite32(C, tk, HALL_REST);
  ha = Hall(); ha.on = true; ha.task = task; ha.n = std::max(1, std::min<int>(6, r8(0x02024029)));
  loadHero(); ha.hero = wHero; ha.mid = {5.5f, 0, 8.42f};
  for (int i = 0; i < ha.n; i++) {
    const u32 a = PARTY + 100 * i; RtMon& m = ha.m[i]; setMon(m, 50 + 2 * i, a, 0, 0, {}); m.name = letterCase(gtext(a + 8, 10)); m.alpha = 0; m.st = S_IDLE; m.t = 1;
    ha.px[i] = cerMon(m); ha.met[i] = dec(a, sub(a, 3)) >> 16 & 127; ha.size[i] = drawSize(m, 1.95f); ha.out[i] = false;
    for (ha.foot[i] = 64; ha.foot[i] > 1; ha.foot[i]--) if (std::any_of(&ha.px[i][(ha.foot[i] - 1) * 64], &ha.px[i][(ha.foot[i] - 1) * 64] + 64, [](u32 c) { return c != 0; })) break;
    ha.row.push_back(i);
  }
  // the tall ones stand further back
  std::sort(ha.row.begin(), ha.row.end(), [](int a, int b) { const auto h = [](int i) { return (ha.m[i].bx[0].y1 - ha.m[i].bx[0].y0) * ha.size[i]; }; return h(a) > h(b); });
  static const V3 STAND[6] = {{-1.75f, 0, -1.25f}, {1.75f, 0, -1.25f}, {-3.45f, 0, -.65f}, {3.45f, 0, -.65f}, {-2.55f, 0, 1.0f}, {2.55f, 0, 1.0f}};
  for (int k = 0; k < ha.n; k++) { const int i = ha.row[k]; ha.home[i] = ha.mid + STAND[k]; ha.from[i] = 2.6f + ha.len * i; ha.m[i].p = ha.m[i].was = haStage(); ha.m[i].face = {0, 0, 1}; }
  ha.last = 2.6f + ha.len * ha.n + .5f;
  for (const char* s : {"lead_dais", "lead_laurel", "lead_drape", "lead_trophy"}) leadMesh(s);
}
// what flies about when one of them comes out goes with its type
static void hallSparks(int ty, V3 c) {
  const V3 col = typeCol(ty); auto many = [&](int n, int shape, float g, float up, float out, float s, float life, V3 a, V3 b, float add) { for (int k = 0; k < n; k++) { const float an = fr01() * PI2, v = frr(.4f, 1.f) * out; part(c + V3{0, frr(-.2f, .5f), .1f}, {std::cos(an) * v, frr(.3f, 1.f) * up, std::sin(an) * v}, frr(.6f, 1.f) * life, s, s * .3f, a, b, shape, add, g, .6f); } };
  switch (ty) {
    case 10: many(46, 0, -2.f, 4.2f, 2.4f, .15f, 1.4f, {2.8f, 1.5f, .35f}, {1.7f, .25f, .04f}, 1); break;
    case 11: many(46, 0, -7.f, 5.2f, 2.6f, .12f, 1.3f, {.8f, 1.4f, 2.f}, {.3f, .7f, 1.5f}, .5f); break;
    case 12: many(40, 6, -1.4f, 3.2f, 2.8f, .11f, 2.2f, {.60f, 1.05f, .35f}, {.35f, .70f, .25f}, 0); break;
    case 13: many(30, 7, 0, 2.2f, 2.8f, .40f, .7f, {2.8f, 2.5f, .8f}, {2.f, 1.3f, .2f}, 1); break;
    case 15: many(46, 6, -2.f, 3.f, 2.6f, .10f, 1.8f, {1.1f, 1.5f, 1.8f}, {.6f, .95f, 1.5f}, .5f); break;
    case 4: case 5: case 1: many(34, 6, -8.f, 4.6f, 2.6f, .12f, 1.1f, {.72f, .56f, .40f}, {.46f, .36f, .28f}, 0); break;
    case 3: case 7: many(22, 8, 0, 1.4f, 1.8f, .45f, 1.6f, mixv(col, {.3f, .2f, .4f}, .3f), col * .3f, 0); many(20, 0, 0, 3.f, 1.6f, .10f, 1.5f, col * 2.f, col, 1); break;
    default: many(44, 0, -.6f, 3.2f, 2.4f, .10f, 1.6f, col * 1.9f, col, 1); break;
  }
}
static void hallOut(int i) {
  RtMon& m = ha.m[i]; ha.out[i] = true; m.alpha = .01f; const V3 c = m.p + V3{0, STAGE_Y + .45f, .1f};
  part(c, {0, 0, 0}, .36f, .2f, 1.3f, {1.9f, 1.9f, 2.3f}, haCol(i), 1); for (int k = 0; k < 16; k++) part(c, rv(2.2f), .5f, .08f, .02f, {3.f, 3.f, 3.4f}, {.8f, 1.f, 2.f}, 0, 1, 0, 2);
  rt.waves.push_back({haStage() + V3{0, STAGE_Y, 0}, .3f, 4.6f, 0, .8f, haCol(i) * 1.3f, 1}); hallSparks(m.t1, c); ha.boom = 1;
  rtSE(15); callGame(0x08071E3C, m.sp, (u32)0, 110);
}
static void hallWork(V3 p, V3 c) { part(p, {0, 0, 0}, .25f, .3f, 1.4f, c * 1.6f, c, 1); for (int i = 0; i < 44; i++) { const float a = fr01() * PI2, u = frr(-1, 1), s = std::sqrt(1 - u * u), v = frr(2.2f, 2.9f); part(p, {std::cos(a) * s * v, u * v + .4f, std::sin(a) * s * v}, frr(.9f, 1.5f), .08f, .02f, c * 1.9f, c, 0, 1, -1.6f, 1.3f); } }
static void hallHurry();
static void hallStep(u32 keys) {
  static u32 old = 0; const u32 now = keys & ~old; old = keys; const float dt = 1 / 60.f; const u32 cb = r32(CB2); const bool world = cb == CB2_WORLD;
  if (getenv("HD_RTDBG")) { static u32 seen = 0; static int f = 0; f++; if (seen != cb) printf("callback %07x at step %d\n", seen = cb, f); }
  if (ha.cover) { hallHurry(); return; }
  if (!ha.on) {
    if (!world) ha.done = false;
    else if (!ha.done && r8(MAPHDR + 0x14) != 255) for (int i = 0; i < 16; i++) if (r8(HALL_TASKS + 40 * i + 4) && r32(HALL_TASKS + 40 * i) == HALL_TASK && r16(HALL_TASKS + 40 * i + 8) <= 1) { hallBegin(i); ha.done = true; break; }
    return;
  }
  if (!world) { ha.on = false; return; }
  ha.was = ha.t; ha.t += dt; ha.boom *= std::exp(-dt * 2.2f);
  // a press: the next one; at the closing picture: on
  if (now & 3 && ha.t > .4f) {
    if (ha.t >= ha.last + .8f) { if (ha.end < 0) ha.end = ha.t; }
    else if (ha.t < ha.last) { float to = ha.last; for (int i = ha.n - 1; i >= 0; i--) if (ha.from[i] > ha.t) to = ha.from[i]; const float d = to - ha.t - .02f; if (d > 0) { for (int i = 0; i < ha.n; i++) ha.from[i] -= d; ha.last -= d; } }
  }
  if (haAt(STAGE_AT)) { rtSE(171); rt.shake = .3f; for (int i = 0; i < 16; i++) { const float a = i * PI2 / 16; puff(haStage() + V3{std::cos(a) * STAGE_R, 0, std::sin(a) * STAGE_R}, 1, 1.4f); } }
  // the hero makes room beside the stage, and at the end he is the one who stands on it
  const V3 to = ha.t < ha.last ? ha.mid + V3{2.0f, 0, -1.35f} : haStage(); const float far = flat(to, ha.hero);
  if (ha.t > .35f && far > .02f) { const V3 w = dirTo(ha.hero, to); const float s = std::min(far, 2.9f * dt); ha.hero = ha.hero + w * s; ha.step += dt * 7; ha.hdir = std::fabs(w.x) > std::fabs(w.z) * 1.4f ? (w.x < 0 ? 2 : 3) : w.z > 0 ? 0 : 1; } else if (ha.t > .35f) { ha.step = 0; ha.hdir = ha.t < ha.last ? 2 : 0; }
  for (int i = 0; i < ha.n; i++) {
    RtMon& m = ha.m[i]; m.t += dt; if (!ha.out[i] && ha.t >= ha.from[i]) hallOut(i); if (!ha.out[i]) continue;
    m.alpha = std::min(1.f, m.alpha + dt * 5);
    const float a = ha.t - ha.from[i];   // after its moment it goes to its place beside the stage
    if (a > ha.len - .55f) { const float side = ha.home[i].x < ha.mid.x ? -1 : 1; const V3 aim = ha.t < ha.last - .9f ? ha.mid + V3{side * 4.9f, 0, -.6f + .5f * (i / 2)} : ha.home[i]; const float d = flat(m.p, aim); if (d > .03f) { const V3 w = dirTo(m.p, aim); m.p = m.p + w * std::min(d, 4.2f * dt); turnBody(m, w); } else turnBody(m, {0, 0, 1}); }
    if (a > .35f && a < 1.25f) m.y = .34f * std::fabs(std::sin((a - .35f) * 6.98f)) * (a < .8f ? 1 : .6f);   // two leaps for joy
    else if (ha.t > ha.last && ha.t < ha.last + 2.2f) m.y = .20f * std::fabs(std::sin((ha.t - ha.last) * 5.2f + i * .7f)) * (1 - cl01((ha.t - ha.last - 1.4f) / .8f)); else m.y = 0;
  }
  if (haAt(ha.last)) rtSE(24);
  if (haAt(ha.last + .95f)) { rtSE(27); rt.shake = .3f; ha.boom = 1; rt.waves.push_back({haStage() + V3{0, STAGE_Y, 0}, .4f, 8.f, 0, 1.1f, {1.7f, 1.25f, .5f}, 1}); for (int i = 0; i < 90; i++) { const float a = fr01() * PI2, v = frr(1.5f, 5.f); const V3 c = i & 1 ? V3{1.f, .80f, .35f} : typeCol(ha.m[i / 2 % ha.n].t1); part(haStage() + V3{0, 1.6f, -.4f}, {std::cos(a) * v, frr(1.5f, 5.f), std::sin(a) * v * .6f}, frr(1.8f, 3.2f), .08f, .07f, c * 1.2f, c, 6, .2f, -3.2f, .8f); } }
  for (int j = 0; j < 5; j++) if (haAt(ha.last + 1.4f + .55f * j)) hallWork(ha.mid + V3{(j & 1 ? 1 : -1) * frr(2.2f, 4.2f), frr(3.0f, 3.9f), -1.6f}, haCol(j % ha.n) * 1.1f);
  if (ha.t > ha.last && ha.t < ha.last + 7 && fr01() < .5f) { const V3 c = fr01() < .5f ? V3{1.4f, 1.05f, .4f} : typeCol(ha.m[(int)(fr01() * (ha.n - .01f))].t1); part(ha.mid + V3{frr(-5, 5), frr(3.4f, 4.4f), frr(-3.f, 2.6f)}, {frr(-.3f, .3f), -.9f, 0}, 3.2f, .055f, .055f, c, c, 6, 0, 0, 0, .95f); }
  { const int i = haNow(); if (i >= 0 && ha.out[i] && fr01() < .30f) part(haStage() + V3{frr(-1.1f, 1.1f), STAGE_Y, frr(-.6f, .8f)}, {0, frr(.6f, 1.4f), 0}, 1.5f, .05f, .02f, haCol(i) * 1.8f, haCol(i), 0, 1); }
  ha.light += std::max(-.02f, std::min(.02f, (ha.end >= 0 ? .6f : ha.t > ha.last ? .55f : 1.f) - ha.light));
  if (ha.end >= 0 && ha.t > ha.end + .5f) { C->busWrite32(C, HALL_TASKS + 40 * ha.task, HALL_TASK); ha.cover = true; ha.covered = 0; ha.fresh = true; ha.done = true; }
}
// The original's own screens: many of its frames for each of ours, with a finger on the button. It writes the team into its hall and saves on the way.
static bool hallCovers() { return ha.cover; }
static void hallHurry() {
  ha.covered += 1 / 60.f; ha.t += 1 / 60.f; static int16_t dump[8192];
  for (int i = 0; i < 8 && ha.cover; i++) { C->setKeys(C, ha.hidden++ % 20 < 3 ? 1 : 0); C->runFrame(C); const u32 cb = r32(CB2); if (cb == HALL_SCREENS) ha.shown = true; else if (ha.shown && cb != HALL_BEGINS || ha.hidden > 60 * 90) ha.cover = ha.on = false; if (ha.cover && i < 7) while (engineAudio(dump, 4096) == 4096); }
}
// ---------- drawing in the hall ----------
static float hallDim() { return ha.on ? 1 - .66f * ease(ha.light) : 1; }
static std::vector<LeadLight> hallLights() {
  std::vector<LeadLight> l; const float k = ease(ha.light) / hallDim(); const int i = haNow(); const V3 s = haStage(), warm{1.9f, 1.65f, 1.25f};
  const V3 c = i < 0 ? warm : mixv(haCol(i), {1, 1, 1}, .30f) * 1.8f; l.push_back({s + V3{0, 2.6f, 1.0f}, c, 1.5f * k * (1 + .6f * ha.boom)});
  if (i >= 0) { const float on = haRamp(ha.from[i], ha.from[i] + .25f); for (int q : {-1, 1}) l.push_back({s + V3{q * 2.6f, 1.2f, -1.4f}, haCol(i) * 1.8f, 1.0f * k * on}); }
  else for (int q : {-1, 1}) { l.push_back({ha.mid + V3{q * 2.9f, 2.4f, 1.0f}, warm, 1.1f * k}); }
  for (int q : {-1, 1}) l.push_back({ha.mid + V3{q * 4.4f, 1.6f, -1.6f}, {1.7f, .85f, .45f}, .55f * k});
  return l;
}
// the stage and what hangs round it (for the light as well as for the picture)
static void hallScenery(GLuint prog) {
  if (!ha.on) return; worldOff(prog, 0, 0); leadProg = prog; const float gone = ha.t; auto pop = [&](float at, float len) { const float u = cl01((gone - at) / len); return u <= 0 ? 0.f : gymPop(u); };
  const V3 s = haStage(); const float up = haRamp(STAGE_AT, STAGE_AT + .8f);
  if (up > 0) leadPut("lead_dais", s + V3{0, -.36f * (1 - up), 0}, 1, about(AY, 0));
  const float d = 1 - std::pow(1 - cl01((gone - .2f) / 1.0f), 3.f); for (int q : {-1, 1}) leadPut("lead_drape", ha.mid + V3{q * (4.75f + 2.5f * (1 - d)), 0, -2.55f}, q * -1.f * .92f, about(AY, 0)); 
  const float w = pop(1.3f, .7f); if (w > 0) leadPut("lead_laurel", s + V3{0, .55f + .04f * std::sin(gone * 1.6f), -1.75f}, 1.02f * w * (1 + .05f * ha.boom), about(AX, -.12f));
  const float t = cl01((gone - ha.last - .55f) / .4f); if (t > 0) for (int q : {-1, 1}) { const float fall = 1 - t * t; leadPut("lead_trophy", s + V3{q * 1.05f, STAGE_Y * .5f - .02f + 4.f * fall, .95f}, .52f, about(AY, q * -.25f + (1 - t) * 5)); }
  glUniform4f(glGetUniformLocation(prog, "put"), 0, 0, 0, 0);
}
static void hallDraw(Mesh& o) {
  if (!ha.on) return;
  { const int base = ha.hdir == 0 ? 0 : ha.hdir == 1 ? 1 : 2; const int k = ((int)ha.step) & 3, a = 3 + base * 2, f = ha.step <= 0 ? base : k == 0 ? a : k == 2 ? a + 1 : base; const Box b{(f % 8 % 4) * 16, (f % 8 / 4) * 32, (f % 8 % 4) * 16 + 16, (f % 8 / 4) * 32 + 32}; rtBill(o, ha.hero + V3{0, haHigh(ha.hero), 0}, 1, 2, 0, slotUV(44 + f / 8, b), 1, 0, 1, 1, ha.hdir == 3); }
  for (int i = 0; i < ha.n; i++) if (ha.out[i]) { RtMon& m = ha.m[i]; const float y = m.y; m.y += haHigh(m.p); wDraw(o, m, ha.size[i], 1); m.y = y; }
}
static void hallFx(Mesh& o, V3 R, V3 Up) {
  if (!ha.on) return; const V3 X{1, 0, 0}, Z{0, 0, -1}; const float k = ease(ha.light), T = ha.t; const V3 s = haStage(); const int i = haNow();
  auto glow = [&](V3 p, float r, V3 c, float a) { fxQuad(o, p, R * r, Up * r, c, a * k, 0, 0, 0); };
  auto beam = [&](V3 p, V3 c, float a, float w) { fxQuad(o, p + V3{0, 2.6f, -.62f}, X * w, V3{0, 2.6f, 0}, c, a * k, 17, 0, p.x); fxQuad(o, p + V3{0, .05f, 0}, X * (w * 1.15f), Z * (w * .9f), c, a * 1.3f * k, 0, 0, 0); };
  auto rays = [&](V3 p, float len, V3 c, float a) { if (a > .005f) for (int j = 0; j < 14; j++) { const float an = j * .4488f + T * .12f, l = len * (.7f + .3f * std::sin(j * 2.7f)); const V3 d = R * std::cos(an) + Up * std::sin(an), n = R * -std::sin(an) + Up * std::cos(an); fxQuad(o, p + d * (l * .5f), n * (.10f * l), d * (l * .5f), c, a * k, 0, 0, 0); } };
  for (int j = 0; j < ha.n; j++) { // the ball flies from the hero's hand onto the stage
    const float q = (ha.t - ha.from[j] + .55f) / .55f; if (q > 0 && q < 1) { V3 c = mixv(ha.hero + V3{0, .9f, .1f}, s + V3{0, STAGE_Y + .3f, 0}, q); c.y += 4.2f * q * (1 - q); for (int g = 0; g < 4; g++) { const float e = std::max(0.f, q - .05f * g); V3 b = mixv(ha.hero + V3{0, .9f, .1f}, s + V3{0, STAGE_Y + .3f, 0}, e); b.y += 4.2f * e * (1 - e); if (g) glow(b, .16f, {2.f, .7f, .5f}, .30f / g); } fxQuad(o, c, R * .17f, Up * .17f, {2.4f, .5f, .4f}, .9f, 0, 0, 0); fxQuad(o, c, R * .08f, Up * .08f, {3, 2.8f, 2.6f}, 1, 0, 0, 0); } }
  if (i >= 0) { const float on = haRamp(ha.from[i], ha.from[i] + .3f); const V3 c = haCol(i) * 1.4f; beam(s + V3{0, STAGE_Y, -.2f}, c, .10f * on, 1.25f); rays(s + V3{0, 1.5f, -1.5f}, 3.4f, c, (.05f + .14f * ha.boom) * on);
    for (int q : {-1, 1}) { const V3 a = s + V3{q * 4.2f, 4.6f, -1.8f}, e = s + V3{q * .2f + .5f * std::sin(T * 1.1f + q), STAGE_Y, .1f}, d = e - a; fxQuad(o, a + d * .5f, norm(cross(d, cross(R, Up))) * .7f, d * .5f, c, .07f * on * k, 17, 0, q); }
    fxQuad(o, s + V3{0, STAGE_Y + .02f, 0}, X * 1.5f, Z * 1.5f, c, (.22f + .3f * ha.boom) * on * k, 10, 0, 0); }
  else if (ha.t > ha.last) { const float on = haRamp(ha.last + .3f, ha.last + 1.1f); rays(s + V3{0, 1.7f, -1.5f}, 4.6f, {1.7f, 1.25f, .5f}, (.09f + .16f * ha.boom) * on); beam(s + V3{0, STAGE_Y, -.2f}, {1.6f, 1.3f, .7f}, .12f * on, 1.2f); }
  glow(s + V3{0, 1.9f, -1.6f}, 1.9f, {1.6f, 1.1f, .4f}, (.10f + .15f * ha.boom) * haRamp(1.3f, 2.f));
}
static void hallCam(V3& foc, float& pitch, float& base, float as) {
  if (!ha.on) return; const float k = haRamp(0, 1.4f); const bool wide = as > 1; const float q = haRamp(ha.last - .2f, ha.last + 1.1f), in = ha.t > ha.last ? 0 : .5f * ha.boom;
  const V3 one = ha.mid + (wide ? V3{1.65f, 1.15f, .1f} : V3{0, 1.0f, 2.0f}), all = ha.mid + (wide ? V3{2.55f, 1.05f, -.2f} : V3{0, 1.0f, 2.2f}); const float b = 9.6f + 7.6f * q - in, p = .37f + .03f * q;
  const float sh = rt.shake * rt.shake * 1.2f; rt.shake = std::max(0.f, rt.shake - .012f); const V3 f = mixv(one, all, q) + V3{std::sin(ha.t * 71) * sh, std::sin(ha.t * 83) * sh * .6f, 0};
  foc = mixv(foc, f, k); pitch += (p - pitch) * k; base += (b - base) * k;
}
