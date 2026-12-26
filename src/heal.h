// Healing in a Pokemon Center (his pick of four, 2026-12-25): the balls fly into the machine, and beside it a list of the team fills up.
// The original stays in charge. Its own effect is a task, and an unseen sprite that counts for it: lays the balls, plays the jingle, waits for its end. Then the talk goes on.
// Only that sprite is held: until our balls are in place, and again until our list has gone. A press of A or B, or a finger anywhere, shortens it: everybody is well at once.
// Included by engine.cpp after free.h; what is written on the screen is in healui.h.
static const u32 HEAL_TASK = 0x08083BD1, HEAL_COUNT = 0x08083E71, HEAL_REST = 0x0800800B /* a routine that only returns */;
static const u32 HEAL_BALLS = 0x080841D8, HEAL_SCREEN = 0x0808424C;   // the original's pictures: the balls, the screen on the wall
static const u32 TASKS = 0x03005090, SPRITES = 0x0202063C;
static const int HEAL_MARK = 0x4C48;                       // written into a free place of the task while we hold it, see healFree
static const float HEAL_JINGLE = 2.66f;                    // how long the jingle is
static const float HEAL_FILL = 1.7f;                       // how long the bars take, all of them together
static const float HEAL_CALL = .62f;                      // how long the companion needs into its ball; everything else waits for that
static const float HEAL_FIRST = .55f, HEAL_EACH = .16f, HEAL_FLY = .42f;   // when the first ball lies in the machine, how long until the next, how long one flies

static struct Heal {
  bool on = false;
  int n = 0, task = -1;
  float t = 0, was = 0;              // seconds since the beginning; the frame before
  float sing = 0, back = 0, end = 0;   // the jingle begins; the balls fly back; all is over
  float cut = -1;                    // when somebody shortened it
  float light = 0;                   // 0 the room as always, 1 dark, with the machine shining
  bool released = false, fresh = true;
  float lead = 0;                    // HEAL_CALL when the companion was out, else 0
  int mate = -1;                     // whose ball the companion went into, -1: it was not out
  V3 mateAt;                         // where it stood
  float mateSize = 0;                // how big it was drawn there
  V3 o;                              // how far this room's machine is from the one in Viridian City
  struct Mon { std::string name; float hp = 0, max = 1, cutAt = 0; bool egg = false; int foot = 64; std::vector<u32> px; } m[6];
} hl;
static bool healWanted = true;       // off with the original picture; without the modern windows there is none either
static bool hlDone = false;          // this effect has had its healing: the original needs a moment to end after ours
static int hlQuiet = 0;              // the original's old words stay hidden until its next ones
static bool healOn() { return hl.on; }
static bool healQuiet() { return hl.on || hlQuiet > 0; }
static bool hlAt(float s) { return hl.was < s && hl.t >= s; }   // true in the one frame that passes s
static float hlRamp(float a, float b) { return ease((hl.t - a) / std::max(.001f, b - a)); }

// ---------- how well each of them is ----------
// All bars rise together and are full at the same moment (his wish, 2026-12-25; before that one after the other)
static float healFrom() { return hl.sing + .15f; }
static float healedAt() { return hl.cut >= 0 ? hl.cut + .3f : healFrom() + HEAL_FILL; }
static float healPart(int i) {
  const Heal::Mon& m = hl.m[i]; const float from = m.hp / m.max;
  if (hl.cut >= 0) return m.cutAt + (1 - m.cutAt) * hlRamp(hl.cut, hl.cut + .3f);
  return from + (1 - from) * hlRamp(healFrom(), healedAt());
}
static bool healAll() { return hl.t > healedAt(); }
static float hlLand(int i) { return hl.lead + HEAL_FIRST + HEAL_EACH * i; }
static float hlOff(int i) { return std::max(hl.back + .07f * i, hl.cut >= 0 ? hlLand(i) + .05f : 0); }
static bool hlSent(int i) { return hl.cut < 0 || hlLand(i) - HEAL_FLY < hl.cut; }   // the balls still in the hand when it was shortened stay there

// ---------- the small drawing: the game's own ball ----------
static void healPics() {
  std::vector<u32> px(4096, 0);
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
    const int v = r8(0x0838BA28 + ((y >> 3) * 2 + (x >> 3)) * 32 + (y & 7) * 4 + ((x & 7) >> 1)) >> (4 * (x & 1)) & 15;
    if (v) px[y * 64 + x] = bgr(r16(0x0836D888 + 2 * v));
  }
  rtPend.push_back({47, px});
}
static void healBall(Mesh& o, V3 p, float size, float shade, float rot) {
  static const Box b{3, 5, 13, 15};
  const float k = size / (b.x1 - b.x0);
  rtBill(o, {p.x, 0, p.z + p.y * .18f}, size, k * (b.y1 - b.y0), p.y, slotUV(47, b), shade, rot, 1, 1, false, {1, 1, 1});
}

// ---------- places ----------
static V3 hlPanel(int i) { return hl.o + V3{5.80f + .40f * (i & 1), 1.03f - .165f * (i / 2), 2.66f + .23f * (i / 2)}; }   // the six hollows of the machine
static V3 healHand() { return (wHave ? wHero : walkAt()) + V3{0, .95f, .05f}; }

// ---------- the beginning, the end, a press ----------
static u32 hlTask() { return TASKS + 40 * hl.task; }
static u32 hlCount(u32 task) { return SPRITES + 0x44 * (r16(task + 8 + 12) & 63); }   // the sprite: +1C what it does each frame, +2E how far it is, +30 how long until the next step
static bool healRuns() { return r8(hlTask() + 4) && r32(hlTask()) == HEAL_TASK; }
static void healHold(u32 task, bool on) { C->busWrite32(C, hlCount(task) + 0x1C, on ? HEAL_REST : HEAL_COUNT); C->busWrite16(C, task + 8 + 30, on ? HEAL_MARK : 0); }
static void healFree() {
  static const bool stuck = getenv("HD_HEALSTUCK"); if (stuck && !hl.on) return;   // made on purpose, for the checks
    // also for a state that was kept while we held it: nobody holds it any more, or the talk would never go on
  for (int i = 0; i < 16; i++) { const u32 a = TASKS + 40 * i; if (r8(a + 4) && r32(a) == HEAL_TASK && r16(a + 8 + 30) == HEAL_MARK) healHold(a, false); }
}
// ---------- the companion ----------
// It goes into its ball before the balls are handed over, and comes out of it once they are back in the hero's hand.
static float mateOut() { return hlSent(hl.mate) ? hlOff(hl.mate) + HEAL_FLY : hl.cut + .30f; }
static int hlOther = 0, hlWas = 0;    // the first of the team had fainted: who comes out now is somebody else, once the game itself has healed them (frames we wait at most, who it was)
static int hlFirst() { for (int i = 0; i < hl.n; i++) if (!hl.m[i].egg) return i; return hl.mate; }
static bool healMate() { return (hl.on && hl.mate >= 0) || hlOther > 0; }   // wild.h leaves the companion to us
static void mateIn() {
  static const bool stays = getenv("HD_HEALMATE"); if (stays) return;   // as it was, for the checks
  if (!palOn || !mate.in || mate.m.alpha < .5f || mate.mi < 0 || mate.mi >= hl.n) return;
  hl.mate = mate.mi; hl.lead = HEAL_CALL; hl.mateAt = mate.m.p; hl.mateAt.y = mate.m.y; hl.mateSize = mate.size;
  mate.markT = 0; mate.act = 0;
}
static void mateRing(V3 c) {   // the flash of a ball that opens or shuts
  part(c, {0, 0, 0}, .30f, .18f, .85f, {3.2f, 2.9f, 2.6f}, {1.6f, .5f, .5f}, 9, 1, 0, 0, .9f);
  for (int i = 0; i < 10; i++) part(c, rv(1.5f), .4f, .06f, .02f, {3.3f, 2.7f, 1.8f}, {1.6f, .6f, .4f}, 0, 1, -1.5f, 2);
}
static void mateBall() {
  if (hl.mate < 0) return;
  RtMon& m = mate.m; const V3 h = healHand(); const float out = mateOut();
  if (hl.t < HEAL_CALL && hl.cut < 0) {   // drawn into the ball in the hero's hand, as after a fight (recall in realtime.h)
    const float k = ease((hl.t / HEAL_CALL - .25f) / .75f), q = k * k;
    m.p = mixv(hl.mateAt, V3{h.x, 0, h.z}, q); m.p.y = 0; m.y = hl.mateAt.y * (1 - q) + h.y * q;
    mate.size = hl.mateSize * (1 - .85f * q); mate.back *= .8f;
    const V3 c = mixv(V3{hl.mateAt.x, hl.mateAt.y + .45f, hl.mateAt.z}, h, q);
    for (int i = 0; i < 3; i++) {
      const float f = fr01(); const V3 p = mixv(h, c, f) + rv(.06f + .08f * f);
      part(p, (h - p) * (1.6f + fr01()), .24f, .08f, .02f, i ? V3{2.2f, .45f, .38f} : V3{2.4f, 2.f, 1.8f}, {1.1f, .18f, .24f}, 0);
    }
  } else if (hl.t < out || hlFirst() != hl.mate) {
    if (m.alpha > 0) { mateRing(h); rtSE(17); }
    m.alpha = 0;
  } else {
    if (m.alpha <= 0) {   // back where it stood
      m.p = hl.mateAt; m.p.y = 0; m.y = 0; m.st = S_IDLE; m.t = 0; m.hp = m.maxhp; mate.back = 0; mate.look = dirTo(m.p, wHero);
      mateRing(m.p + V3{0, .45f, .1f}); rtSE(15);
    }
    m.alpha = std::min(1.f, m.alpha + 5 / 60.f);
    mate.size = hl.mateSize * (.3f + .7f * ease((hl.t - out) / .25f));
  }
}
static void mateFree() {   // the end, or the healing was broken off: it is out again, whatever happened
  if (hl.mate < 0) return;
  if (hlFirst() != hl.mate && hl.t >= hl.end) { hlOther = 120; hlWas = hl.mate; hl.mate = -1; mate.in = false; mate.m.alpha = 0; mate.size = hl.mateSize; return; }
  mate.size = hl.mateSize; mate.m.p = hl.mateAt; mate.m.p.y = 0; mate.m.y = 0; mate.m.alpha = 1; hl.mate = -1;
}
void engineTestHealBars(int& full, int& hurt) { full = hurt = 0; for (int i = 0; i < hl.n; i++) if (!hl.m[i].egg && hl.m[i].hp < hl.m[i].max) { hurt++; full += healPart(i) >= .999f; } }
int engineTestHealMate() { return !hl.on || hl.mate < 0 ? -1 : mate.m.alpha > .1f; }

static void healBegin(int task) {
  hl = Heal();
  hl.on = true; hl.task = task; hl.n = std::max(1, std::min<int>(6, r8(0x02024029)));
  // the machine always stands at the same place of the picture, seen from whoever talks to the nurse
  hl.o = {std::round((camX + 120) / 16 - 7.5f), 0, std::round((camY + 88) / 16 - 4.88f)};
  for (int i = 0; i < hl.n; i++) {
    const u32 a = PARTY + 100 * i; const size_t pend = rtPend.size();
    RtMon q; setMon(q, 62, a, 0, 0, {}); rtPend.resize(pend);   // only its numbers are needed, not a place in the sheet
    Heal::Mon& m = hl.m[i];
    m.egg = r8(a + 0x13) & 4;
    if (m.egg) { q.sp = 412; q.form = 0; q.shiny = false; }     // an egg does not tell who is in it
    m.name = m.egg ? "Egg" : letterCase(gtext(a + 8, 10));
    m.max = std::max(1, q.maxhp); m.hp = m.egg ? m.max : std::min<float>(q.hp, m.max);
    m.px = cerMon(q);
    for (m.foot = 64; m.foot > 1; m.foot--) if (std::any_of(&m.px[(m.foot - 1) * 64], &m.px[(m.foot - 1) * 64] + 64, [](u32 c) { return c != 0; })) break;
  }
  healPics();
  mateIn();
  hl.sing = hl.lead + HEAL_FIRST + HEAL_EACH * hl.n + .35f; hl.back = hl.sing + HEAL_JINGLE + .05f; hl.end = hl.sing + HEAL_JINGLE + .75f;
  healHold(hlTask(), true);
}
static void healStop() { mateFree(); hl.on = false; hlQuiet = 0; healFree(); }
static void healForget() { mateFree(); hlOther = 0; hl.on = false; hlQuiet = 0; hlDone = false; }   // another state was loaded: what it holds is let go by the next healStep
static void healSkip() {
  if (!hl.on || hl.cut >= 0 || hl.t < .25f || hl.t > hl.back - .2f) return;
  for (int i = 0; i < hl.n; i++) hl.m[i].cutAt = healPart(i);
  // the original's effect takes its last steps at once: the one that counts says that all is done, and the effect cleans up after itself
  if (healRuns()) { C->busWrite16(C, hlTask() + 8 + 30, 0); C->busWrite32(C, hlCount(hlTask()) + 0x1C, HEAL_REST); C->busWrite16(C, hlCount(hlTask()) + 0x2E, 7); }
  hl.cut = hl.t; hl.back = hl.t + .30f; hl.end = hl.t + 1.15f;
  if (hl.t < hl.sing) rtSE(1);   // the jingle has not begun: the sound of a remedy instead
}
void engineHeal(bool on) { healWanted = on; }
bool engineHealShows() { return hl.on; }
bool engineHealing() { return hl.on && hl.cut < 0; }
void engineHealSkip() { healSkip(); }
bool engineTestHealSeen(bool on) { const bool was = hl.on; hl.on = on; return was; }
int engineTestHeal() { return hl.on ? (int)(hl.t * 100) : -1; }
// ---------- every sixtieth of a second ----------
static void healStep(u32 keys) {
  static u32 old = 0; const u32 now = keys & ~old; old = keys;
  const bool world = r32(CB2) == CB2_WORLD;
  static const bool off = getenv("HD_HEAL") && !atoi(getenv("HD_HEAL")); if (off) return;   // checks: the original's own healing
  if (hlOther > 0 && (!world || nextAble(-1) != hlWas)) hlOther = 0; else if (hlOther > 0) hlOther--;
  if (!hl.on) {
    if (!world) { hlDone = false; return; }
    healFree();
    int at = -1;
    for (int i = 0; i < 16; i++) if (r8(TASKS + 40 * i + 4) && r32(TASKS + 40 * i) == HEAL_TASK) at = i;
    if (at < 0) { hlDone = false; if (hlQuiet > 0) hlQuiet--; }
    else if (!hlDone && healWanted && modernOn && r16(TASKS + 40 * at + 8) <= 1) { hlDone = true; healBegin(at); hlQuiet = 16; }
    return;
  }
  // another state was loaded, or the original went on without us
  if (!world || (hl.t < hl.back - .3f && hl.cut < 0 && !healRuns())) { healStop(); hlDone = false; return; }
  hl.was = hl.t; hl.t += 1 / 60.f;
  if (now & 3) healSkip();
  if (hl.cut < 0 && !hl.released && hl.t >= hl.sing - 1.5f / 60) {   // straight to the jingle
    hl.released = true; healHold(hlTask(), false); C->busWrite16(C, hlCount(hlTask()) + 0x2E, 1); C->busWrite16(C, hlCount(hlTask()) + 0x30, 1);
  } else if (hl.cut < 0 && hl.released && hl.t >= hl.back - .30f && hl.t < hl.end && healRuns() && r16(hlTask() + 8 + 30) != HEAL_MARK) healHold(hlTask(), true);
  for (int i = 0; i < hl.n; i++) if (hlSent(i) && hlAt(hlLand(i))) rtSE(23);
  const float dark = hl.t > hl.sing - .5f && hl.t < hl.back + .1f ? 1 : 0;
  hl.light += std::max(-.035f, std::min(.035f, dark - hl.light));
  mateBall();
  if (hl.t >= hl.end) { mateFree(); healFree(); hl.on = false; }
}

// ---------- drawing ----------
static bool healHides(const Spr& s) {   // the original's own balls lie at the same place; its screen would light up when it is hurried
  if (!hl.on || s.id < 0) return false;
  const u32 cb = gspr[s.id].cb & ~1u;
  return cb == HEAL_BALLS || (cb == HEAL_SCREEN && hl.cut >= 0);
}
static void healFly(Mesh& o, V3 a, V3 b, float q) {
  if (q <= 0 || q >= 1) return;
  V3 p = mixv(a, b, q); p.y += 3 * q * (1 - q); healBall(o, p, .30f, 1, q * 12.6f);
}
static void healDraw(Mesh& o) {
  if (!hl.on) return;
  for (int i = 0; i < hl.n; i++) {
    if (!hlSent(i)) continue;
    const float land = hlLand(i), off = hlOff(i); const V3 c = hlPanel(i);
    healFly(o, healHand(), c, (hl.t - land + HEAL_FLY) / HEAL_FLY);
    if (hl.t >= land && hl.t < off) {
      const float hop = .05f * std::max(0.f, std::sin((hl.t - land) * 16)) * std::exp(-(hl.t - land) * 7), s = hl.t - hl.sing;
      const float glow = s > 0 && hl.t < hl.back ? .5f + .5f * std::sin(s * 11.8f - (i / 2) * .9f) : 0;
      healBall(o, c + V3{0, hop, 0}, .30f, 1 + .55f * glow, 0);
    }
    healFly(o, c, healHand(), (hl.t - off) / HEAL_FLY);
  }
}
// camera: what it looks at, how steep, how far. The machine and whoever stands before it are seen beside the list, on a tall screen above it
static void healCam(V3& foc, float& pitch, float& base, float as) {
  if (!hl.on) return;
  const float k = hlRamp(0, .9f) * (1 - hlRamp(hl.end - .75f, hl.end));
  const V3 f = hl.o + (as > 1 ? V3{9.1f, .7f, 4.2f} : V3{7.0f, .7f, 7.6f});
  foc = mixv(foc, f, k); pitch += (.60f - pitch) * k; base += (12.5f - base) * k;
}
static float healDim() { return hl.on ? 1 - .58f * ease(hl.light) : 1; }   // how bright the room still is
static std::vector<LeadLight> healLights() {
  const float beat = .75f + .25f * std::sin((hl.t - hl.sing) * 11.8f);
  return {{hl.o + V3{6.f, 1.35f, 3.35f}, {1.45f, 1.75f, 2.0f}, 1.7f * ease(hl.light) * beat / healDim()}};   // the room's lamps are turned down together, this one is not
}
