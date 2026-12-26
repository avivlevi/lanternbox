// Choosing the first creature in the professor's laboratory (his pick of four, 2026-12-25): it comes out of its ball to the hero and brings its element into the room,
// a meadow, a pool or flames. A no sends it back; after a yes it comes to the hero and stays; the rival's comes out too.
// The original stays in charge of the talk, of yes and no and of who gets which. We only watch it: while its picture of a creature is up, ours is out;
// for a moment at the beginning, and after a yes, its words wait until ours is ready. A press of A or B, or a finger anywhere, ends that wait.
// Included by engine.cpp after free.h.
enum { ST_NONE, ST_SHOW, ST_BACK, ST_JOY, ST_WITH };   // nobody chosen; one is being looked at; it goes back; it was chosen; it stays with the hero
static const u32 ST_PICTURE = 0x0809D289;              // the original's task that keeps the picture of a creature on the screen
static const u32 ST_PRINTERS = 0x02020034;             // its text printers, 0x24 bytes each
static const int ST_SPECIES[3] = {1, 7, 4};            // on the table from left to right
static const float ST_TABLE_Z = 5.18f;

struct StMon { RtMon m; float out = -1, in = -1; bool there = false; V3 spot; };   // out, in: when it came out of its ball and went back (st.T)
static const float ST_OPEN = .52f, ST_TALK = 1.70f, ST_JOY_TALK = 1.10f;   // the ball opens; the words of the talk come; after a yes they go on
static struct Starter {
  bool lab = false, cut = false;           // cut: somebody has seen enough
  int phase = ST_NONE, pick = -1, rival = -1, loose = 0;   // loose: frames since the hero is free again though nothing was given
  float T = 0, t = 0, was = 0, hold = 0;   // T: since the laboratory was entered; t: since the phase began; hold: the words wait until then
  StMon c[3], other;                       // the three on the table; the rival's
  bool ball[3] = {true, true, true};
  V3 hero;
  float cam = 0, dim = 0; V3 foc; float pitch = .67f, base = 17, yaw = 0;
  float grow = 0;                          // how much of its element is in the room
} st;
static bool stWanted = true;               // off with the original picture
struct StBit { V3 p, v; float age, life, size; };
static std::vector<StBit> stHearts;

static u32 stVar(int v) { return r16(r32(SB1) + 0x1000 + 2 * (v & 0xfff)); }
static bool stAt(float s) { return st.was < s && st.t >= s; }
static bool stHolds() { return st.lab && st.t < st.hold && (st.phase == ST_SHOW || st.phase == ST_JOY); }
static bool stTurns() { return st.phase == ST_SHOW && st.t > .30f; }   // the hero looks at the one that came out
static bool stOwnHero() { return st.lab && (stTurns() || st.phase == ST_JOY || st.phase == ST_WITH); }
static bool stHidesMate() { return st.lab && st.phase != ST_NONE; }
static bool stPicture() { for (int i = 0; i < 16; i++) { const u32 a = 0x03005090 + 40 * i; if (r8(a + 4) && r32(a) == ST_PICTURE) return true; } return false; }
static bool stHidesWindow(int w, int h) { return st.lab && w == 64 && h == 64; }   // the original's window with the picture

// ---------- small pictures: the game's own ball, and a heart ----------
static const Box ST_BALL{3, 5, 13, 15}, ST_HEART{16, 0, 23, 7};
static void stPics() {
  std::vector<u32> px(4096, 0);
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
    const int v = r8(0x0838BA28 + ((y >> 3) * 2 + (x >> 3)) * 32 + (y & 7) * 4 + ((x & 7) >> 1)) >> (4 * (x & 1)) & 15;
    if (v) px[y * 64 + x] = bgr(r16(0x0836D888 + 2 * v));
  }
  static const char* heart[7] = {".aa.aa.", "abbabba", "abwbbba", "abbbbba", ".abbba.", "..aba..", "...a..."};
  for (int y = 0; y < 7; y++) for (int x = 0; x < 7; x++) {
    const char c = heart[y][x];
    if (c != '.') px[y * 64 + 16 + x] = c == 'a' ? 0xff3a1e8cu : c == 'b' ? 0xff6a50f0u : 0xffe6e6ffu;
  }
  rtPend.push_back({47, px});
}
static void stPic(Mesh& o, V3 p, float size, Box b, float rot = 0, float shade = 1) {
  const float k = size / (b.x1 - b.x0);
  rtBill(o, {p.x, 0, p.z + p.y * .18f}, size, k * (b.y1 - b.y0), p.y, slotUV(47, b), shade, rot, 1, 1, false);
}

// ---------- places ----------
static float stTop() { return .438f; }                                       // the top of the table
static V3 stOnTable(int i) { return {8.5f + i, stTop(), ST_TABLE_Z + .02f}; }   // y: height
static V3 stFloor() {                                                        // where one of them shows itself on the floor
  return {st.hero.x + (st.pick == 2 ? -1.15f : 1.15f), 0, st.hero.z + .42f};
}
static V3 stBeside() {   // where it stays afterwards: never in the rival's way
  static const V3 q[3] = {{1.0f, 0, .30f}, {1.05f, 0, .55f}, {1.05f, 0, .35f}};
  return st.hero + q[std::max(0, st.pick)];
}
static float stTall(const RtMon& m) { return (m.bx[0].y1 - m.bx[0].y0) * m.px; }
static V3 stFire() { return {1.f, .50f, .16f}; }
static V3 stTint(int i) { return i == 0 ? V3{.90f, 1.10f, .62f} : i == 1 ? V3{.35f, .70f, 1.15f} : V3{1.25f, .60f, .22f}; }

static void stBurst(V3 c, int n) {
  part(c, {0, 0, 0}, .24f, .15f, .60f, {1.1f, 1.1f, 1.2f}, {.5f, .6f, .9f}, 1, 1, 0, 0, .7f);
  for (int i = 0; i < n; i++) part(c, rv(1.5f), .4f, .05f, .02f, {2.0f, 2.0f, 2.2f}, {.7f, .8f, 1.2f}, 0, 1, 0, 2);
}
static void stHeart(V3 p, float size = .30f) { stHearts.push_back({p, {frr(-.12f, .12f), .70f, 0}, 0, 1.1f, size}); }
static void stCry(int sp) { if (!rtMute) callGame(0x08071E3C, sp, (u32)0, 110); }

static void stOpen(StMon& c, V3 at, bool sound) {   // it comes out of its ball here
  c.there = true; c.out = st.T; c.in = -1; c.spot = at; c.m.p = {at.x, 0, at.z}; c.m.y = at.y; c.m.alpha = 0; c.m.st = S_IDLE; c.m.t = 0;
  stBurst(at + V3{0, .4f, .1f}, 8); if (sound) rtSE(15);
}
static void stClose(StMon& c, bool sound) {
  if (!c.there || c.in >= 0) return;
  c.in = st.T; stBurst(c.m.p + V3{0, c.m.y + .4f, .1f}, 6); if (sound) rtSE(17);
}

// ---------- entering the laboratory ----------
static bool stBegin() {
  st = Starter(); stHearts.clear();
  for (int i = 0; i < 3; i++) {
    RtMon& m = st.c[i].m; const size_t pend = rtPend.size();
    setMon(m, 62 + 2 * i, 0, ST_SPECIES[i], 5, {});
    rtPend.resize(pend);                   // they walk with their own pictures; the sheet has no room for all the still ones
    if (!strides(m)) return false;         // without those pictures the original's window stays
    m.px = drawSize(m, 2.2f) * (i == 0 ? .86f : 1.f); m.full = m.px; m.st = S_IDLE; m.alpha = 0; m.wasAt = m.p;
  }
  stPics(); loadHero();
  return st.lab = true;
}
static void stForget() { st.lab = false; st.phase = ST_NONE; }   // another state was loaded

// ---------- how one of them behaves ----------
static void stMove(RtMon& m, V3 to, float speed, float dt) {   // walks there, looks where it goes
  const float d = flat(m.p, to); if (d < .02f) { m.p = {to.x, m.p.y, to.z}; return; }
  const V3 dir = dirTo(m.p, to); m.p = m.p + dir * std::min(d, speed * dt); turnBody(m, dir);
}
static void stHops(RtMon& m, float since, float high, int n, float each = .36f) {   // n small jumps for joy
  const float q = since / each; m.y = q > 0 && q < n ? std::fabs(std::sin(q * 3.14159f)) * high : 0;
}
static void stAct(RtMon& m, float s) {   // while the professor talks it shows what it is like: looks round, jumps, tries an attack
  const float q = std::fmod(s, 5.2f);
  if (q < 1.3f) turnBody(m, {0, 0, 1});
  else if (q < 2.0f) { static const V3 round[7] = {{1, 0, 1}, {1, 0, 0}, {1, 0, -1}, {0, 0, -1}, {-1, 0, -1}, {-1, 0, 0}, {-1, 0, 1}}; turnBody(m, round[std::min(6, (int)((q - 1.3f) / .1f))]); }
  else if (q < 3.4f) { turnBody(m, {0, 0, 1}); if (q > 2.3f) m.y = std::max(m.y, std::fabs(std::sin((q - 2.3f) / .36f * 3.14159f)) * .22f * (q < 3.02f)); }
  else {
    turnBody(m, {st.pick == 2 ? -.8f : .8f, 0, .8f});
    if (m.mv < 0) for (size_t k = 0; k < m.m.size(); k++) if (m.m[k].pow) { m.mv = (int)k; break; }
    const bool hit = q > 3.6f && q < 4.5f;
    if (hit && m.st != S_STRIKE) { m.st = S_STRIKE; m.t = 0; } else if (!hit && m.st == S_STRIKE) { m.st = S_IDLE; m.t = 0; }
    return;
  }
  if (m.st == S_STRIKE) { m.st = S_IDLE; m.t = 0; }
}

// ---------- its element ----------
static void stElementStep(float dt) {
  const bool on = (st.phase == ST_SHOW && st.t > ST_OPEN + .05f) || (st.phase == ST_JOY && st.t < .45f);
  st.grow += ((on ? 1.f : 0.f) - st.grow) * (1 - std::exp(-dt * (on ? 4.2f : 6.f)));
  if (st.grow < .03f || st.pick < 0) return;
  const V3 c = st.c[st.pick].m.p; static float due = 0; due += dt * st.grow;
  if (st.pick == 2) while (due > .022f) {   // flames in a ring, low, and sparks
    due -= .022f; const float a = frr(0, 6.283f), r = 1.55f * st.grow; const V3 p = c + V3{std::cos(a) * r, .06f, std::sin(a) * r * .72f};
    part(p, {frr(-.1f, .1f), frr(.5f, 1.0f), 0}, .55f, .20f, .05f, {1.7f, .75f, .18f}, {1.1f, .18f, .04f}, 3, 1, 0, .6f, .75f);
    if (fr01() < .18f) part(p, {frr(-.3f, .3f), frr(1.2f, 2.0f), frr(-.2f, .2f)}, 1.1f, .035f, .015f, {2.0f, 1.0f, .3f}, {1.2f, .3f, .1f}, 0, 1, 0, .8f);
  }
  if (st.pick == 1) while (due > .10f) {   // bubbles, and rings where a drop falls
    due -= .10f; const float a = frr(0, 6.283f), r = 1.7f * std::sqrt(fr01()); const V3 p = c + V3{std::cos(a) * r, .08f, std::sin(a) * r * .8f};
    part(p, {frr(-.08f, .08f), frr(.35f, .75f), 0}, 1.7f, .06f + .09f * fr01(), .10f, {.75f, 1.05f, 1.35f}, {.45f, .75f, 1.1f}, 10, 1, 0, .2f, .8f);
    if (fr01() < .15f) rt.waves.push_back({{p.x, 0, p.z}, .05f, .55f, 0, .9f, {.20f, .30f, .40f}, 1});
  }
  if (st.pick == 0) while (due > .13f) {   // leaves that sail round it
    due -= .13f; const float a = frr(0, 6.283f), r = frr(.8f, 1.9f); const V3 p = c + V3{std::cos(a) * r, frr(.3f, 1.5f), std::sin(a) * r * .7f};
    part(p, {-std::sin(a) * .9f, frr(.05f, .35f), std::cos(a) * .6f}, 1.6f, .09f, .07f, {.55f, .95f, .30f}, {.40f, .72f, .22f}, 6, 0, -.25f, .3f);
  }
}
static void stElementDraw(Mesh& o) {
  if (st.grow < .03f || st.pick < 0 || st.pick == 2) return;
  const V3 c = st.c[st.pick].m.p; const float g = st.grow;
  if (st.pick == 1) {   // a pool, in squares of four dots like everything here
    const float R = 2.1f * g, t = std::floor(rt.T * 8) / 8;
    for (int j = -15; j < 15; j++) for (int i = -18; i < 18; i++) {
      const float x = std::floor(c.x * 8) / 8 + i * .125f, z = std::floor(c.z * 8) / 8 + j * .125f, d = std::hypot(x + .06f - c.x, (z + .06f - c.z) * 1.25f);
      const float edge = R - d + .28f * (gymNoise(x * 2.1f, z * 2.3f, 3) - .5f); if (edge < 0 || z < 5.02f) continue;
      const float n = gymNoise(x * 1.6f, z * 2.4f, t * 1.3f);
      const V3 q = edge < .09f || n > .93f ? V3{.90f, .97f, 1.f} : n > .58f ? V3{.50f, .76f, .93f} : n > .32f ? V3{.40f, .68f, .90f} : V3{.33f, .60f, .85f};
      arenaQuad(o, x, z, x + .125f, z + .125f, .022f, q);
    }
    return;
  }
  {   // a piece of meadow, in the same small squares
    const float R = 2.0f * g;
    for (int j = -15; j < 15; j++) for (int i = -18; i < 18; i++) {
      const float x = std::floor(c.x * 8) / 8 + i * .125f, z = std::floor(c.z * 8) / 8 + j * .125f, d = std::hypot(x + .06f - c.x, (z + .06f - c.z) * 1.25f);
      const float n = gymNoise(x * 3.1f, z * 3.3f, 5); if (R - d + .5f * (n - .5f) < 0 || z < 5.02f) continue;
      arenaQuad(o, x, z, x + .125f, z + .125f, .020f, n > .68f ? V3{.62f, .82f, .36f} : n > .36f ? V3{.50f, .74f, .32f} : V3{.42f, .66f, .30f});
    }
  }
  for (int i = 0; i < 200; i++) {   // grass and flowers grow out from under its feet
    const float a = rnd(i, 1, 811) * 6.283f, r = std::sqrt(rnd(i, 2, 811)) * 2.15f, k = cl01((g * 2.6f - r) / .7f); if (k <= 0) continue;
    const V3 p{c.x + std::cos(a) * r, 0, c.z + .05f + std::sin(a) * r * .78f}; if (p.z < 5.05f || r < .30f) continue;
    if (i % 7 == 0) putModel(o, i % 3 == 0 ? "bloom_0" : i % 3 == 1 ? "bloom_2" : "bloom_1", p, 1.15f * k, i * 2.f, 3);
    else tuft(o, p.x, 0, p.z, 3, (.13f + .10f * rnd(i, 3, 811)) * k, .10f, i + 7000);
  }
}

// ---------- every sixtieth of a second ----------
static void stPhase(int p, float hold) { st.phase = p; st.cut = false; st.t = st.was = 0; st.hold = hold; }

static void stShowStep() {   // one of them is being looked at
  StMon& c = st.c[st.pick]; RtMon& m = c.m;
  if (stAt(.06f)) rtSE(23);
  if (stAt(ST_OPEN) && !c.there) { st.ball[st.pick] = false; stOpen(c, stFloor(), true); }
  if (stAt(ST_OPEN + .20f)) stCry(m.sp);
  if (!c.there) return;
  const float s = st.t - ST_OPEN - .10f; m.y = 0;
  if (s < .72f) { turnBody(m, dirTo(m.p, st.hero)); stHops(m, s, .22f, 2); } else stAct(m, s - .72f);
}
static void stJoyStep(float dt) {   // it was chosen: over to the hero, and glad about it
  StMon& c = st.c[st.pick]; RtMon& m = c.m; const V3 to = stBeside();
  if (m.st == S_STRIKE) m.st = S_IDLE;
  if (!c.there) { st.ball[st.pick] = false; stOpen(c, to, true); }   // a yes before the ball was open
  if (stAt(.02f)) rtSE(23);
  m.y = 0;
  if (flat(m.p, to) > .03f && st.t < .9f) stMove(m, to, 4.8f, dt);
  else { m.p = to; turnBody(m, dirTo(m.p, st.hero)); }
  stHops(m, st.t - .12f, .30f, 3, .30f);
  for (float a : {.18f, .42f, .66f}) if (stAt(a)) stHeart(m.p + V3{frr(-.2f, .2f), stTall(m) + .15f, .1f});
  if (stAt(.16f)) stCry(m.sp);
}
static void stRival() {   // he takes his: its ball is gone from the table, and it comes out beside him
  RtMon& m = st.c[st.pick].m;
  if (st.other.there) { if (st.other.in < 0) { RtMon& q = st.other.m; stHops(q, st.T - st.other.out - .2f, .26f, 2); turnBody(q, dirTo(q.p, m.p)); } return; }
  if (st.rival >= 0) return;
  bool left[3] = {false, false, false}; int riv = -1;
  for (int k = 0; k < 16; k++) {
    const u32 a = 0x02036E38 + 0x24 * k; if (!(r8(a) & 1)) continue;
    const int x = r16(a + 0x10) - 7, y = r16(a + 0x12) - 7;
    if (r8(a + 5) == 92 && y == 4 && x >= 8 && x <= 10) left[x - 8] = true;
    if (r8(a + 5) == 72) riv = k;
  }
  for (int i = 0; i < 3; i++) if (i != st.pick && !left[i] && riv >= 0) {
    st.rival = i; const u32 a = 0x02036E38 + 0x24 * riv; const V3 r{r16(a + 0x10) - 7 + .5f, 0, r16(a + 0x12) - 7 + .88f};
    st.other = StMon(); st.other.m = st.c[i].m; st.ball[i] = false;
    stOpen(st.other, r + V3{r.x < st.hero.x ? -1.05f : 1.05f, 0, .45f}, true); stCry(st.other.m.sp);
  }
}
static void stWithStep() {
  StMon& c = st.c[st.pick]; RtMon& m = c.m; m.p = stBeside(); m.y = 0;
  turnBody(m, st.other.there ? dirTo(m.p, st.other.m.p) : V3{0, 0, 1});
  stRival();
  if (wLocked()) { st.loose = 0; return; }
  if (++st.loose < 3) return;
  // the walk goes on: ours walks along from where it stands (or goes into its ball when nobody walks along), the rival's goes back into its ball
  if (st.other.there) stClose(st.other, false);
  const bool along = palOn && mate.m.sp == m.sp;
  if (!along) stClose(c, false);
  else if (st.loose == 3) { mate.in = true; mate.m.alpha = 1; mate.m.p = m.p; mate.m.st = S_IDLE; mate.look = {0, 0, 1}; mate.trail.clear(); for (int i = 0; i <= 12; i++) mate.trail.push_back(mixv(m.p, wHero, i / 12.f)); mate.still = 0; }
  if (st.loose > 24) st.lab = false;
}
static void stStep() {
  const float dt = 1 / 60.f; const u32 s1 = r32(SB1);
  const bool world = r32(CB2) == CB2_WORLD && s1 >> 24 == 2, lab = world && r16(s1 + 4) == 0x0304;
  if (rt.on || !lab) { if ((world || st.phase != ST_WITH)) st.lab = false; return; }   // while it gets a name the laboratory is only out of sight
  static const bool never = getenv("HD_NOFIRST");   // made on purpose, for the checks
  if (!st.lab) { if (never || !stWanted || !modernOn || stVar(0x4055) != 2 || !stBegin()) return; }
  if (st.phase == ST_NONE && stVar(0x4055) != 2) { st.lab = false; return; }   // a state kept after the yes was loaded, and by now all is given
  st.was = st.t; st.t += dt; st.T += dt; if (st.cut) st.t = std::max(st.t, st.hold); st.cut = false;   // all that lies between happens now
  if (!palOn && !wildOn) rt.T += dt;
  rt.tail = .5f; rt.where = here ? here->id : 0;
  // what the original is doing
  const bool pic = stPicture();
  if (st.phase == ST_NONE || st.phase == ST_BACK) {
    st.hero = walkAt();
    if (pic) { for (int i = 0; i < 3; i++) if ((int)stVar(0x4002) == ST_SPECIES[i]) st.pick = i; if (st.pick >= 0) { st.c[st.pick].there = false; st.c[st.pick].in = -1; st.ball[st.pick] = true; stPhase(ST_SHOW, ST_TALK); st.rival = -1; } }
  } else if (st.phase == ST_SHOW && !pic) {
    if (r16(0x020370D0) == 1) stPhase(ST_JOY, ST_JOY_TALK);
    else { stPhase(ST_BACK, 0); stClose(st.c[st.pick], true); }
  } else if (st.phase == ST_JOY && st.t > st.hold) stPhase(ST_WITH, 0);
  if (stHolds()) for (int i = 0; i < 32; i++) { const u32 a = ST_PRINTERS + 0x24 * i; if (r8(a + 0x1B)) w8(a + 0x1E, 2); }   // the words wait
  // the three, and the rival's
  for (int i = 0; i < 4; i++) {
    StMon& c = i < 3 ? st.c[i] : st.other; RtMon& m = c.m; m.t += dt; m.sq = std::max(0.f, m.sq - dt * 1.6f); if (!c.there) continue;
    m.alpha = c.in < 0 ? cl01((st.T - c.out) / .16f) : 1 - cl01((st.T - c.in) / .16f);
    if (c.in >= 0 && st.T - c.in > .45f) { c.there = false; c.in = -1; if (i < 3 && st.phase != ST_WITH) st.ball[i] = true; }
  }
  if (st.phase == ST_SHOW) stShowStep();
  if (st.phase == ST_JOY) stJoyStep(dt);
  if (st.phase == ST_WITH) stWithStep();
  if (st.phase == ST_BACK && st.t > .6f) stPhase(ST_NONE, 0);
  stElementStep(dt);
  st.dim = cl01(st.dim + (st.phase == ST_SHOW && st.t > .25f ? dt / .5f : -dt / .5f));
  for (size_t i = 0; i < stHearts.size();) { StBit& b = stHearts[i]; b.age += dt; b.p = b.p + b.v * dt; if (b.age > b.life) stHearts.erase(stHearts.begin() + i); else i++; }
}
static void stSkip() { if (stHolds() && st.t > .15f) st.cut = true; }
void engineStarter(bool on) { stWanted = on; }
bool engineStarting() { return stHolds(); }
void engineStarterSkip() { stSkip(); }
int engineTestStarter() {   // -1 nothing of ours; else 100 x phase + 10 when the hero's can be seen + 1 when the rival's can
  if (!st.lab) return -1;
  const auto seen = [](const StMon& c) { return c.there && c.in < 0 && c.m.alpha > .9f; };
  return st.phase * 100 + (st.pick >= 0 && seen(st.c[st.pick]) ? 10 : 0) + (seen(st.other) ? 1 : 0);
}
static uint32_t stKeys(uint32_t k) {
  static uint32_t was = 0; const uint32_t down = k & ~was; was = k;
  if (!stHolds()) return k;
  if (down & 3) stSkip();
  return 0;
}

// ---------- drawing ----------
static bool stHides(const Spr& s) {   // the original's balls where ours are open, and the hero while he steps back
  if (!st.lab || s.who < 0) return false;
  const u32 a = 0x02036E38 + 0x24 * s.who;
  if (stOwnHero() && s.who == r8(0x02037078 + 5)) return true;
  if (r8(a + 5) != 92) return false;
  const int i = r16(a + 0x10) - 7 - 8;
  if (i < 0 || i > 2 || r16(a + 0x12) - 7 != 4) return false;
  return !st.ball[i] || (st.pick == i && st.phase == ST_SHOW);
}
static void stDraw(Mesh& o) {
  if (!st.lab) return;
  if (stOwnHero()) {
    rt.hero = st.hero; rt.hstep = rt.hroll = rt.hinv = rt.hhurt = 0;
    rt.hdir = st.phase == ST_SHOW ? (stFloor().x < st.hero.x ? 2 : 3) : (st.c[st.pick].m.p.x < st.hero.x ? 2 : 3);
    rtDrawHero(o);
  }
  stElementDraw(o);
  for (auto& c : st.c) if (c.there) rtDrawMon(o, c.m);
  if (st.other.there) rtDrawMon(o, st.other.m);
  if (st.phase == ST_SHOW && !st.c[st.pick].there) {   // the ball wakes up, and flies to where it opens
    const V3 a = stOnTable(st.pick); const float up = .16f;
    if (st.t < up) stPic(o, a + V3{.05f * std::sin(st.t * 45), 0, 0}, .62f, ST_BALL, .22f * std::sin(st.t * 45));
    else { const float q = cl01((st.t - up) / (ST_OPEN - up)); V3 p = mixv(a, stFloor() + V3{0, .30f, .05f}, q); p.y += 3.6f * q * (1 - q); stPic(o, p, .62f, ST_BALL, q * 12.6f); }
  }
  if (st.phase == ST_BACK && st.c[st.pick].there && st.c[st.pick].in >= 0) {   // back to its place on the table
    const float q = cl01((st.T - st.c[st.pick].in - .05f) / .38f); V3 p = mixv(st.c[st.pick].m.p + V3{0, .3f, .05f}, stOnTable(st.pick), q); p.y += 1.9f * q * (1 - q); stPic(o, p, .62f, ST_BALL, -q * 12.6f);
  }
  for (auto& b : stHearts) { const float g = std::min(1.f, b.age / .12f); stPic(o, b.p, b.size * (b.age > b.life - .2f ? (b.life - b.age) / .2f : g) + .001f, ST_HEART, 0, 1.25f); }
}
static void stFeet(const std::function<void(V3, float)>& add) {   // soft shadows under them
  if (!st.lab) return;
  for (int i = 0; i < 4; i++) { const StMon& c = i < 3 ? st.c[i] : st.other; if (c.there && c.m.alpha > .5f && c.m.y < .45f) add(c.m.p, across(c.m) * .55f * (1 - std::min(.5f, c.m.y))); }
}

// ---------- camera and light ----------
static void stCam(V3& foc, float& pitch, float& base, float& yaw) {
  if (!st.lab && st.cam <= 0) return;
  const bool on = st.lab && (st.phase == ST_SHOW || (st.phase == ST_JOY));
  const float dt = 1 / 60.f; static float seen = -1; if (seen != T) { seen = T; st.cam = std::max(0.f, std::min(1.f, st.cam + (on ? dt / .6f : -dt / .7f))); }
  if (st.cam <= 0) return;
  V3 f = st.hero; float p = .60f, b = 10.5f, y = 0; const float in = cl01(st.t / 9);
  const float side = st.pick == 2 ? -1.f : 1.f;
  f = st.hero + V3{side * .70f, .15f, .95f}; b = 11.4f - 1.0f * in; p = .68f; y = side * (-.20f + .16f * in);
  if (st.phase == ST_JOY || st.phase == ST_WITH) { f = st.hero + V3{.5f, .20f, .85f}; b = 10.2f; p = .64f; y = 0; }
  static int was = -1; if (st.cam < .03f || was < 0) { st.foc = f; st.pitch = p; st.base = b; st.yaw = y; } was = st.phase;
  const float k = .07f; st.foc = mixv(st.foc, f, k); st.pitch += (p - st.pitch) * k; st.base += (b - st.base) * k; st.yaw += (y - st.yaw) * k;
  const float e = ease(st.cam); foc = mixv(foc, st.foc, e); pitch += (st.pitch - pitch) * e; base += (st.base - base) * e; yaw = st.yaw * e;
}
static float stDim() { return 1 - .76f * ease(st.dim); }   // how bright the room still is
static bool stLit() { return st.dim > .001f && st.pick >= 0; }
static std::vector<LeadLight> stLights() {
  std::vector<LeadLight> L; if (!stLit()) return L;
  const RtMon& m = st.c[st.pick].m; const float a = ease(st.dim) / std::max(.2f, stDim()); const V3 at = m.p + V3{0, m.y, 0};
  const float fl = st.pick == 2 ? .88f + .08f * std::sin(rt.T * 9) + .06f * std::sin(rt.T * 23) : .95f + .05f * std::sin(rt.T * 1.7f);
  L.push_back({at + V3{0, 1.35f, .75f}, stTint(st.pick) * 1.35f, (.45f + 1.0f * st.grow) * a * fl * .62f});
  L.push_back({at + V3{0, 2.6f, 1.2f}, {1.1f, 1.05f, .95f}, .45f * a * .62f});
  return L;
}
