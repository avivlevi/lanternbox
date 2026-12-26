// Catching a creature: it happens in the field where the fight was, not on the original's own screen.
// The original stays in charge: it takes the ball out of the bag and rolls its dice. That runs unseen and fast while the picture is dark;
// what it decided is then shown here: the throw, the camera close to the ball, the shakes, the click, the list, and the way into the team or the PC.
// What is written on the screen is in catchui.h. HD_CATCHCER=0 (tests): the original's own screen instead.
// Included by realtime.h after recall().
static const u32 BALL_SHEETS = 0x0826056C, BALL_COLOURS = 0x082605CC;   // the original's drawings of the balls: shut, half open, open
static const int BALL_SLOT = 47;
static const float CT_THROW = .30f, CT_FLY = .62f, CT_PULL = .42f, CT_DROP = .50f, CT_REST = .30f, CT_SHAKE = .80f;
static const V3 CT_WARM{1.5f, 1.25f, .75f}, CT_RED{1.7f, .42f, .30f};

static UV slotUV(int slot, Box b);
static V3 typeCol(int t);
static int cerWas();
static void rtBill(Mesh& o, V3 p, float w, float h, float y, UV t, float shade, float rot, float sx, float sy, bool flip, V3 tint);

static struct Catch {
  bool on = false;                         // from the throw to the click
  bool shown = false;                      // this catch was shown here, so what follows is ours too
  bool ready = false;                      // the unseen original is done
  bool ok = false, fresh = false;          // it holds; a kind never caught before
  bool missed = false;                     // the creature cannot be hit at all, like the ghost in the tower
  int ball = 0, shakes = 0, frames = 0, after = 0;
  float t = 0, was = 0, night = 0, tilt = 0, lid = 0, spin = 0;
  float rest = .02f;                       // how high it lies: on top of the grass, not under it
  V3 from, hit, lie, p;                    // the hand; where it meets the creature; where it comes to rest; where it is
  // after the list: on its way to the team or the PC
  float send = -1;
  bool team = false, seen = false, sent = false;
  int slot = 0, box = 0;
  V3 start;
  bool typing = false, named = false;      // the original's own screen for a name is open; it has been there
} ct;
static std::vector<u32> ctPx;              // the drawings of this ball
static std::vector<u8> ctAsked;            // the whole unseen game at the moment it asks for a name

static bool ctOnHere() { static const char* e = getenv("HD_CATCHCER"); return !e || atoi(e); }
static void ctForget() { ct = Catch(); ctNext = 0; ctAsked.clear(); }
static int ballOf(int item) {
  static const int B[13] = {-1, 4, 3, 1, 0, 2, 5, 6, 7, 8, 9, 10, 11};
  return item >= 1 && item <= 12 ? B[item] : -1;
}
static bool ctAt(float s) { return ct.was < s && ct.t >= s; }
static float ctRamp(float a, float b) { return ease((ct.t - a) / std::max(.001f, b - a)); }
static float ctHit() { return CT_THROW + CT_FLY; }
static float ctShut() { return ctHit() + CT_PULL; }
static float ctDown() { return ctShut() + CT_DROP; }
static float ctShakeAt(int i) { return ctDown() + CT_REST + CT_SHAKE * i; }
static float ctEnd() { return ctShakeAt(ct.shakes) + (ct.ok ? .12f : -.12f); }      // the click, or it bursts open
static int ctShakesNow() { return std::max(0, std::min(3, (int)std::floor((ct.t - ctShakeAt(0)) / CT_SHAKE) + 1)); }
static u32 ctCaughtBits() { return r32(0x0300500C) + 0x28; }
static const int CT_KINDS = 151 + 214;   // the game's own and those of newcomers.txt with their evolutions and the legendary ones
static int ctCaughtKinds() { int n = 0; for (int i = 0; i < 386; i++) n += r8(ctCaughtBits() + i / 8) >> (i & 7) & 1; return n; }
static bool ctKnows(int sp) {
  const int n = r16(0x08251FEE + 2 * (sp - 1));
  return n > 0 && n <= 386 && r8(ctCaughtBits() + (n - 1) / 8) >> ((n - 1) & 7) & 1;
}
static bool ctNew() { return rt.caught && ct.shown && ct.fresh; }   // its page is shown, and it stands there meanwhile
static bool ctOut() { return ctNew(); }
static bool ctQuick() { return rt.caught && ct.shown; }             // it happens often: the list is there at once
static float ctReady() { return !ctQuick() ? 3.6f : ct.fresh ? 3.f : 1.7f; }

static void ctPics() {
  auto d = unlz(r32(BALL_SHEETS + 8 * ct.ball)), c = unlz(r32(BALL_COLOURS + 8 * ct.ball));
  std::vector<u32> px(4096, 0);
  if (d.size() >= 384 && c.size() >= 32)
    for (int f = 0; f < 3; f++) for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
      const int v = d[f * 128 + ((y >> 3) * 2 + (x >> 3)) * 32 + (y & 7) * 4 + ((x & 7) >> 1)] >> (4 * (x & 1)) & 15;
      if (v) px[y * 64 + f * 16 + x] = bgr(c[2 * v] | c[2 * v + 1] << 8);
    }
  ctPx = px; cerPic = -1; rtPend.push_back({BALL_SLOT, px});
}
static u32 ctShakeByte() { return r32(r32(0x02024018) + 8) + 8; }   // the original writes here how often the ball shakes
// Where the ball comes to lie: where the creature stood, unless somebody stands on that place or right in front of it. Then the ball would be
// hidden behind them the whole time, and it rolls to the nearest free place beside them. HD_CTHID=1: as it was (for the checks).
static bool ctHides(V3 at, V3 who) { return std::fabs(who.x - at.x) < .8f && who.z > at.z - .25f && who.z < at.z + 1.5f; }
static bool ctBehind(V3 at) {
  if (ctHides(at, rt.hero) || (rt.me.sp && rt.me.alpha > 0 && ctHides(at, rt.me.p))) return true;
  for (const V3& q : rt.npc) if (ctHides(at, q)) return true;
  return cover(at);                        // a tree, a wall or a house in front of it
}
static V3 ctPlace() {
  static const bool old = getenv("HD_CTHID");
  const V3 at = rt.foe.p + V3{0, 0, .12f}; if (old || !ctBehind(at)) return at;
  for (float r = .4f; r < 2.6f; r += .2f) for (int i = 0; i < 12; i++) {
    const float a = i * 3.14159f / 6; const V3 p = at + V3{std::cos(a) * r, 0, std::sin(a) * r};
    if (!blocked(p, .25f, true) && !blocked(mixv(at, p, .5f), .2f, true) && !ctBehind(p)) return p;
  }
  return at;
}
static void ctBegin(int item) {
  const bool fresh = !kept.rt.tutor && !ctKnows(kept.rt.foe.sp);   // his catch is not ours: no page for it
  rtResume(); rt.phase = P_CATCH; rt.toastT = 0;
  ctForget(); ct.on = ct.shown = true; ct.ball = std::max(0, ballOf(item)); ct.fresh = fresh;
  w8(ctShakeByte(), 0xEE);                 // no number yet
  ctPics();
  ct.from = thrower() + V3{0, 1.2f, .1f}; ct.hit = chest(rt.foe); ct.lie = ctPlace();
  ct.p = ct.from; ct.rest = tallAt(rt.foe.p) ? .40f : .02f;
  turnTo(dirTo(rt.hero, rt.foe.p)); if (rt.tutor) tutorPose(false);
}

// ---------- the unseen original: until it is done with everything it has to say about this ball ----------
static bool ctAsking() { return r8(r32(0x02023D74)) == 0xF3 && r8(0x02023E82) == 1; }   // "a nickname?", with its yes and no on the screen
// after every unseen picture; true: enough
static bool ctHiddenFrame() {
  static const bool talk = getenv("HD_RTDBG");
  ct.frames++; ctTap = ct.frames % 10 < 3 ? 2 : 0;
  if (!ct.after) {
    if (const int v = r8(ctShakeByte()); v <= 4) {
      ct.shakes = std::min(3, v); ct.ok = v == 4; ct.after = 1;
      if (talk) printf("the ball: %d, after %d hidden frames\n", v, ct.frames);
    } else if (ct.frames > 20 && atMenu()) ct.ready = ct.missed = true;
  }
  if (ct.ok && !ct.named && ctAsked.empty() && ctAsking()) { ctAsked.resize(C->stateSize(C)); if (!C->saveState(C, ctAsked.data())) ctAsked.clear(); }
  if (ct.after && (ct.ok ? r8(0x02023E8A) == 7 : atMenu())) ct.ready = true;
  if (!ct.ready && ct.frames > 6000) { ct.ready = true; ct.ok = false; }
  if (ct.ready) {
    ctTap = 0;
    if (talk) printf("the original is done after %d hidden frames%s\n", ct.frames, ct.missed ? ", the ball missed" : "");
    if (ct.ok && !(bandPlays() && !ct.named)) rtBGM(ct.named ? 322 : 0);   // the band plays the song of the fight until the ball has clicked
  }
  return ct.ready;
}
template <class Q> static void ctHidden(Q quick) {
  if (!ct.ready) { rtHush = true; quick(40, false); return; }
  rtHush = false;
  if (!ct.ok) { ctTap = 0; quick(1, false); return; }
  const u32 a = r32(CB2 - 4), b = r32(CB2);   // the original stands still, only its sound goes on
  C->busWrite32(C, CB2 - 4, 0); C->busWrite32(C, CB2, 0); C->setKeys(C, 0); C->runFrame(C);
  if (!r32(CB2 - 4)) C->busWrite32(C, CB2 - 4, a);
  if (!r32(CB2)) C->busWrite32(C, CB2, b);
}

// ---------- the camera ----------
static void ctGo(float dt, V3 a, float d, float p, float y, float speed, float rise = 1) {   // rise: how much sooner it goes away and up than aside
  const float k = 1 - std::exp(-dt * speed), up = 1 - std::exp(-dt * speed * rise);
  rt.cx += (a.x - rt.cx) * k; rt.cz += (a.z - rt.cz) * k; rt.cd += (d - rt.cd) * up; rt.pitch += (p - rt.pitch) * up; rt.cy += (y - rt.cy) * k;
}
// Whoever stands between the ball and us must not fill the picture with the back of a head, and the camera must not fly through them:
// then it stays further away and looks down over them. HD_CTNEAR=1: as it was (for the checks).
static float ctInWay(V3 a, V3 p) { const float x = std::fabs(p.x - a.x), z = p.z - a.z; return cl01((2.2f - x) / 1.f) * cl01((z + .5f) / .8f); }   // beside it counts too
static float ctCrowd(V3 a) {
  static const bool old = getenv("HD_CTNEAR"); if (old) return 0;
  float w = ctInWay(a, rt.hero); if (rt.me.sp && rt.me.alpha > 0) w = std::max(w, ctInWay(a, rt.me.p));
  for (const V3& q : rt.npc) w = std::max(w, ctInWay(a, q));
  static const bool hides = getenv("HD_CTHID"); if (!hides && cover(a)) w = 1;                      // a tree or a wall right in front of it: from higher up less of it is in the way
  return w;
}
static void ctGoClear(float dt, V3 a, float d, float p, float y, float speed) {
  const float w = ctCrowd(a), far = std::max(d, 8.6f + .25f * (d - 6.2f)), high = std::max(p, .60f);   // still a little nearer with every shake
  ctGo(dt, a, d + (far - d) * w, p + (high - p) * w, y, speed);
}
static void ctCam(float dt) {                 // down to the ball, nearer with every shake
  const int n = ctShakesNow();
  if (ct.t > ctEnd() + (ct.ok ? .55f : .15f)) {
    if (ct.ok) ctGo(dt, mixv(rt.hero, rt.tutor ? rt.man : rt.me.p, .5f), 11, .50f, .6f, 2.2f, 2.5f + .6f * std::max(0.f, flat(rt.hero, ct.lie) - 3));   // on the way back from a ball that lies far off, the hero comes close to the camera
    else ctGo(dt, mixv(rt.hero, rt.foe.p, .45f), fightView(flat(rt.hero, rt.foe.p)), .56f, .6f, 3.2f);
  }
  else if (ct.t < ctHit()) ctGo(dt, mixv(thrower(), rt.foe.p, .35f + .5f * cl01((ct.t - CT_THROW) / CT_FLY)), 10.5f, .46f, .7f, 5);
  else if (ct.t < ctShut()) ctGoClear(dt, rt.foe.p, 8.5f, .40f, .6f, 5);
  else ctGoClear(dt, ct.lie, 6.2f - .85f * n, .34f, .34f, n ? 7 : 4.5f);
}

// ---------- light ----------
static void ctGlint(V3 p, float s, float life, V3 c) { part(p, {0, 0, 0}, life, s * .35f, s, c, c * .7f, 9, 1); }
static void ctRing(V3 p, float r0, float r1, float life, V3 c) { rt.waves.push_back({p, r0, r1, 0, life, c, 1}); }
static void ctSparks(V3 p, int n, float s, V3 a, V3 b) {
  for (int i = 0; i < n; i++) {
    const float w = i * 6.2832f / n;
    part(p, V3{std::cos(w) * s, frr(.6f, 1.5f), std::sin(w) * s * .6f}, .50f + .2f * fr01(), .075f, .02f, a, b, 6, .3f, -2.5f, 1.6f);
  }
}
// In the air and while the creature is drawn in, and then not again before the click: a ball that only rocks does not shine.
static void ctLight() {
  const V3 at = ct.p + V3{0, .24f, .14f};
  if (ctAt(CT_THROW)) ctGlint(at, .5f, .25f, CT_WARM);
  if (ct.t >= CT_THROW && ct.t < ctHit()) part(ct.p + V3{0, .20f, 0}, {0, 0, 0}, .24f, .17f, .03f, CT_RED, {.8f, .12f, .10f}, 0, 1, 0, 0, .55f);
  if (ct.missed) return;
  if (ctAt(ctHit())) ctGlint(ct.hit + V3{0, .1f, .1f}, 1.1f, .30f, CT_WARM);
  if (ct.t >= ctHit() + .06f && ct.t < ctShut()) for (int i = 0; i < 2; i++) {   // red light runs from the creature into the ball
    const float w = fr01() * 6.2832f, r = .75f * (1 - ctRamp(ctHit(), ctShut()) * .5f);
    const V3 s = ct.p + V3{std::cos(w) * r, std::sin(w) * r * .8f, .05f};
    part(s, (ct.p - s) * 6.5f, .15f, .085f, .03f, CT_RED, CT_WARM, 0, 1);
  }
  static const bool wrong = getenv("HD_SHINE");                                  // test: the fault that engineTestShine() must find
  if (wrong) for (int i = 0; i < ct.shakes; i++) if (ctAt(ctShakeAt(i) + .02f)) ctGlint(at, .5f, .4f, CT_WARM);
  if (ct.ok && ctAt(ctEnd())) {                                                  // it holds: three stars, as in the original
    for (int i = -1; i <= 1; i++) {
      const float s = i ? .24f : .30f;
      part(at + V3{i * .12f, .18f, .02f}, {i * 1.25f, i ? 1.3f : 1.75f, 0}, .85f, s, s * .75f, {1.9f, 1.6f, .55f}, {1.5f, 1.05f, .25f}, 9, 1, -1.9f, 1.4f);
    }
    ctGlint(at, 1.2f, .38f, CT_WARM);
    ctSparks(ct.p + V3{0, .18f, .05f}, 10, 1.25f, {1.25f, 1.1f, .55f}, {.9f, .7f, .25f});
    ctRing(ct.lie, .15f, 2.4f, .55f, {.75f, .85f, .6f});
  }
}

// ---------- one sixtieth of a second ----------
static void ctThrow(float dt) {
  RtMon& m = rt.foe; m.st = S_IDLE; m.t += dt; m.alpha = 1;
  if (ctAt(CT_THROW)) { rtSE(54); if (rt.tutor) tutorPose(true); else rt.hstep = 1; }
  if (ct.t < CT_THROW) return;
  const float q = (ct.t - CT_THROW) / CT_FLY;
  ct.p = mixv(ct.from, ct.hit, q); ct.p.y += std::sin(q * 3.14159f) * 1.05f; ct.spin += dt * 17; ct.tilt = ct.spin;
}
static void ctPullIn() {                      // it is drawn into the ball
  RtMon& m = rt.foe;
  if (ctAt(ctHit())) {
    rtSE(15); ct.tilt = 0; rt.freeze = 0; rt.shake = .22f;
    part(ct.hit, {0, 0, 0}, .26f, .16f, .85f * std::max(1.f, across(m)), {1.5f, 1.45f, 1.3f}, {.8f, .7f, .6f}, 1, 1);
  }
  const float q = ease((ct.t - ctHit() - .08f) / (CT_PULL - .10f));
  ct.p = ct.hit + V3{0, .30f * ctRamp(ctHit(), ctHit() + .2f), .02f}; ct.lid = 2;
  m.st = S_IDLE; m.alpha = 1; m.px = m.full * (1 - .97f * q); m.y = (ct.p.y - .06f) * q; m.flash = .05f;
  if (fr01() < .7f) { const V3 s = ct.p + rv(.55f * (1 - q) + .1f); part(s, (ct.p - s) * 5.f, .18f, .055f, .02f, {1.3f, 1.2f, 1.1f}, {.9f, .5f, .4f}, 6, .3f); }
}
static void ctFall() {                        // it falls and hops twice
  if (ctAt(ctShut())) { rt.foe.alpha = 0; ct.lid = 0; rtSE(23); }
  const float u = ct.t - ctShut(), before = ct.was - ctShut(), y0 = ct.hit.y + .30f - ct.rest, f = std::sqrt(2 * y0 / 22.f), hop = .19f;
  float y;
  if (u < f) y = y0 - 11 * u * u;
  else { const float v = u - f; y = v < hop ? .20f * std::sin(v / hop * 3.14159f) : .05f * std::sin(cl01((v - hop) / .09f) * 3.14159f); }
  ct.p = mixv(ct.hit, ct.lie, cl01(u / f)); ct.p.y = ct.rest + y;
  if (before < f && u >= f) { rtSE(49); puff(ct.lie, 6, .8f); }
  if (before < f + hop && u >= f + hop) rtSE(50);
}
static void ctRock() {                        // from side to side, once for every shake
  ct.p = ct.lie + V3{0, ct.rest, 0}; ct.tilt = 0;
  for (int i = 0; i < ct.shakes; i++) {
    const float u = (ct.t - ctShakeAt(i)) / .52f, side = i & 1 ? -1.f : 1.f;
    if (ctAt(ctShakeAt(i) + .02f)) {
      rtSE(23); rt.buzz = 1;
      for (int k = 0; k < 4; k++) part(ct.lie + V3{frr(-.2f, .2f), .06f, .05f}, {frr(-1.f, 1.f), frr(.6f, 1.3f), 0}, .4f, .05f, .03f, {.45f, .7f, .25f}, {.3f, .5f, .2f}, 6, 0, -5);
    }
    if (u > 0 && u < 1) { const float w = std::sin(u * 6.2832f) * (1 - u * .35f); ct.tilt = -.55f * side * w; ct.p.x += .10f * side * w; }
  }
}
static void ctBurst() {                       // it does not hold
  RtMon& m = rt.foe;
  rtSE(15); ct.lid = 2; rt.shake = .4f; rt.buzz = 2; m.p = {ct.lie.x, 0, ct.lie.z}; m.st = S_ENTER; m.t = 0; m.px = m.full; m.y = 0;
  part(ct.p + V3{0, .2f, 0}, {0, 0, 0}, .3f, .15f, 1.f, {1.5f, 1.4f, 1.3f}, {.8f, .7f, .6f}, 1, 1); puff(ct.lie, 9, 1.6f);
  say(letterCase(m.name) + (ct.shakes == 3 ? " broke free! So close!" : " broke free!"), 1.7f);
}
static void ctFightOn() { RtMon& m = rt.foe; ct.on = false; m.st = S_IDLE; m.t = 0; m.alpha = 1; m.y = 0; m.think = .6f; rt.phase = P_FIGHT; rt.t = 0; rt.menuSeen = true; rt.cy = .6f; }
static void ctStand() {                       // beside its page the new one stands there; otherwise only the ball
  RtMon& m = rt.foe; m.st = S_FAINT; m.t = 9; m.alpha = 0; m.hp = 0; m.px = m.full;
  if (ctNew()) { m.st = S_ENTER; m.t = 0; m.alpha = 1; m.hp = 1; m.y = 0; m.p = {ct.lie.x, 0, ct.lie.z}; }
}
static void ctList() {                        // now the list that waits for Continue
  ct.on = false; rt.phase = P_WIN; rt.won = rt.caught = true; rt.t = 0; rt.winT = .72f; rt.newsAt = rt.moneyAt = 0;
  rt.go = rt.back2 = rt.stop = false; rt.readyT = 0;
  ctStand(); if (ctNew()) { rtSE(15); puff(rt.foe.p, 6, 1.f); }
  if (ctAsked.size()) { keep(4); kept.on = false; }   // whoever wants to give it a name comes back to exactly this
}
static void ctSim(float dt, const RtInput& in) {
  if (ct.named) {                             // it has its name: as soon as the original is done, on to where it goes
    if (ct.ready) { rt.phase = P_WIN; rt.t = 1; ct.on = false; ctStand(); ctLeave(); }
    return;
  }
  static const bool slow = getenv("HD_CTSLOW");   // as it was: a black picture until the original has said everything
  if (slow ? !ct.ready || rtVeil > .75f : rtVeil > .6f) dt = 0;
  ct.was = ct.t; ct.t += dt; rt.t += dt;
  const bool press = in.move || in.dodge || in.back || in.go, hit = press && !wasPress; wasPress = press;
  if (!ct.missed) {
    if (hit && ct.t > .3f && ct.t < ctShakeAt(0) - .1f) {   // a press goes straight to the shaking, the next one to the end
      ct.t = ct.was = ctShakeAt(0) - .1f; rt.foe.alpha = 0; ct.p = ct.lie + V3{0, ct.rest, 0}; ct.lid = 0;
    } else if (hit && ct.t > ctShakeAt(0) && ct.t < ctEnd() - .3f) ct.t = ct.was = ctEnd() - .3f;
  }
  // The ball flies while the original still rolls its dice, unseen. Should it be slower than that, the ball waits where nobody notices: in the
  // hand, and later at rest on the ground after its last shake.
  if (!ct.ready) ct.t = std::min(ct.t, std::max(ct.was, !ct.after ? CT_THROW - .02f : ctEnd() - .10f));
  RtMon& m = rt.foe; m.v = {0, 0, 0}; m.mv = -1;
  if (ct.t < ctHit()) ctThrow(dt);
  else if (ct.missed) { if (ctAt(ctHit())) { rtSE(23); puff(ct.hit, 6, 1.f); say(letterCase(m.name) + " dodged the ball!", 1.7f); } }
  else if (ct.t < ctShut()) ctPullIn();
  else if (ct.t < ctDown()) ctFall();
  else if (ct.t < ctEnd()) ctRock();
  if (!ct.missed && ctAt(ctEnd())) {
    if (ct.ok) { rtSE(49); rtBGM(319); ctNext = 3.3f; rt.buzz = 2; ct.tilt = 0; ct.lid = 0; } else ctBurst();
  }
  if (!ct.missed && !ct.ok && ct.t > ctEnd()) { m.t += dt; m.alpha = ease(m.t / .2f); m.y = std::sin(cl01(m.t / .45f) * 3.14f) * .55f; }
  if (ct.missed || ct.t > ctEnd() || ct.t < ctHit()) m.flash = std::max(0.f, m.flash - dt);
  if (rt.me.t > -50) stepMon(rt.me, rt.foe, true, dt);
  ctLight();
  const float want = ct.t > ctDown() && ct.t < ctEnd() && !ct.missed ? .16f + .14f * ctShakesNow() : 0;   // it gets a little darker round the ball
  ct.night += (want - ct.night) * (1 - std::exp(-dt * 8));
  rt.shake = std::max(0.f, rt.shake - dt * 1.1f); rt.toastT = std::max(0.f, rt.toastT - dt);
  if (ct.t > CT_THROW + .25f) rt.hstep = 0;
  if (rt.tutor && ctAt(CT_THROW + .3f)) tutorPose(false);
  for (auto& p : rt.parts) {
    p.age += dt; p.v.y += p.g * dt; p.v = p.v * std::max(0.f, 1 - p.drag * dt); p.p = p.p + p.v * dt;
    if (p.p.y < .04f && p.g < 0) { p.p.y = .04f; p.v = p.v * .3f; }
  }
  rt.parts.erase(std::remove_if(rt.parts.begin(), rt.parts.end(), [](Part& p) { return p.age >= p.life; }), rt.parts.end());
  for (auto& w : rt.waves) w.age += dt;
  rt.waves.erase(std::remove_if(rt.waves.begin(), rt.waves.end(), [](Wave& w) { return w.age > w.life; }), rt.waves.end());
  ctCam(dt);
  if (ct.missed) { if (ct.t > ctHit() + .5f) ctFightOn(); }
  else if (ct.ok && ct.t > ctEnd() + .95f) ctList();
  else if (!ct.ok && ct.t > ctEnd() + 1.0f) ctFightOn();
}

// ---------- the ball as a standing picture ----------
static bool ctUnseen = false;               // tests: the same picture without the ball, see engineTestBall()
static bool ctLies() {
  if (ct.send >= 0) return rt.caught && ct.seen;
  if (!ct.on || rt.phase != P_CATCH || ct.t < CT_THROW) return false;
  return ct.missed ? ct.t < ctHit() : ct.ok || ct.t < ctEnd() + .12f;
}
static V3 ctBallAt() { return ct.p; }
static void ctDraw(Mesh& o) {
  if (!ctLies() || ctUnseen) return;
  const Box b{(int)ct.lid * 16 + 1, 0, (int)ct.lid * 16 + 15, 16}; const float size = .50f;
  rtBill(o, {ct.p.x, 0, ct.p.z + ct.p.y * .18f}, size * 14 / 12, size * 16 / 12, ct.p.y - size * .12f, slotUV(BALL_SLOT, b), 1, ct.tilt == 0 ? .0001f : ct.tilt, 1, 1, false, {1, 1, 1});
}

// ---------- a name of its own: back to the original's question, and this time the answer is yes ----------
static bool ctCanName() { return ctQuick() && ctAsked.size() && !ct.named && rt.phase == P_WIN && ct.send < 0 && !ct.sent; }
static void ctNameIt() {
  if (!C->loadState(C, ctAsked.data())) return;
  ctNext = 0; ct.typing = false; ct.named = true; kept.on = true; kept.n = kept.back = 0;
  rtVeil = 1; rtEnd();
}
static uint32_t ctNaming(uint32_t keys) {     // the keys while the original's own screen for a name is up
  const bool fight = (r32(CB2) & ~1u) == 0x08011100;
  if (!ct.typing && kept.n < 900) {
    rtVeil = 1; if (fight) return kept.n % 14 > 10 ? 1 : 0;
    ct.typing = true; return 0;
  }
  if (!fight) return keys;
  rtVeil = 1; rtResume();                     // the name is written; the original has a few more words to say, unseen
  rt.phase = P_CATCH; ct.on = true; ct.ready = false; ct.frames = 0; ct.after = 1; wasPress = true;
  return 0;
}

// ---------- after the list: into the team, or away to the PC ----------
static const float GO_IN = .42f, GO_SHUT = .50f, GO_FLY = .62f, GO_THERE = 1.22f, GO_END = 2.55f;
static u32 pcAt() { return r32(0x03005010); }
static u32 pcMon(int box, int i) { return pcAt() + 4 + 80 * (30 * box + i); }
static bool pcHas(int box, int i) { return r8(pcMon(box, i) + 0x13) >> 1 & 1; }
static bool ctBusy() { return rt.caught && ct.send >= 0 && !ct.sent; }
static bool ctLeave() {
  if (!ctQuick() || ct.sent || rt.phase != P_WIN || rt.tutor) return false;   // his own catch stays with him
  ct.send = 0; ct.seen = false; ct.team = r8(0x02024029) > cerWas(); ct.slot = ct.box = 0; ct.lid = 0; ct.tilt = 0; rt.stop = false; wasPress = true;
  if (ct.team) ct.slot = r8(0x02024029) - 1;
  else {                                      // where in the PC it is: the original looks for a free place by itself, also in the next boxes
    const u32 id = r32(foeA()); ct.box = r8(pcAt()) % 14;
    for (int k = 0; k < 14 * 30; k++) if (pcHas(k / 30, k % 30) && r32(pcMon(k / 30, k % 30)) == id) { ct.box = k / 30; ct.slot = k % 30; break; }
  }
  cerPic = -1; ct.start = ct.p = ct.lie + V3{0, .55f, .05f};
  if (!ctNew()) { ct.send = GO_SHUT - .20f; ct.start = ct.p = ct.lie + V3{0, ct.rest, 0}; ct.seen = true; }   // it is in its ball already
  if (getenv("HD_RTDBG")) printf("goes to %s, place %d, box %d\n", ct.team ? "the team" : "the PC", ct.slot, ct.box);
  return true;
}
static void ctAwayCam(float dt) {
  const float half = .239f * 10.5f * std::max(1.f, 1.15f / rtAspect);
  const V3 side = rtAspect < .85f ? V3{0, 0, .56f * half / .5f} : V3{.42f * half * rtAspect, 0, 0};   // free of the panel
  const float to = ct.team && ct.send >= GO_FLY ? .22f : .5f;
  ctGo(dt, mixv(rt.hero, ct.lie, to) + side, ct.team ? 10.f : 10.5f, .46f, ct.team ? .7f : 1.05f, 3.6f);
}
static void ctBackIn(float t, bool first) {   // the new one goes back into its ball
  RtMon& m = rt.foe; const float q = ease(t / GO_IN);
  ct.seen = true; ct.p = ct.start; ct.lid = 2;
  if (first) { rtSE(15); ctGlint(ct.start + V3{0, .2f, .1f}, .8f, .25f, CT_WARM); }
  m.st = S_IDLE; m.alpha = q < .98f ? 1 : 0; m.px = m.full * (1 - .97f * q); m.y = (ct.start.y - .06f) * q; m.flash = .05f;
  for (int i = 0; i < 2; i++) {
    const float w = fr01() * 6.2832f; const V3 s = ct.p + V3{std::cos(w) * .7f, std::sin(w) * .5f, .05f};
    part(s, (ct.p - s) * 6.f, .16f, .08f, .03f, CT_RED, CT_WARM, 0, 1);
  }
}
static void ctAway(float dt, bool press) {
  const float was = ct.send; ct.send += dt;
  auto at = [&](float s) { return was < s && ct.send >= s; };
  RtMon& m = rt.foe;
  if (press && ct.send > .3f && ct.send < GO_THERE - .05f) { ct.send = GO_THERE - .05f; m.alpha = 0; m.st = S_FAINT; m.t = 9; ct.seen = false; ct.lid = 0; return; }
  if (press && ct.send > GO_THERE + .25f) ct.send = GO_END;
  if (ctNew() && ct.send < GO_SHUT) ctBackIn(ct.send, was == 0);
  if (at(GO_SHUT)) { m.alpha = 0; m.st = S_FAINT; m.t = 9; ct.lid = 0; rtSE(23); ctGlint(ct.p + V3{0, .24f, .14f}, .7f, .25f, CT_WARM); ct.start = ct.p; }
  if (at(GO_FLY)) {                           // it leaves the world for its place in the panel, see ctGone()
    rtSE(ct.team ? 54 : 2); ct.seen = false;
    ctGlint(ct.start + V3{0, .24f, .14f}, .8f, .3f, CT_WARM); ctRing({ct.lie.x, 0, ct.lie.z}, .1f, 1.3f, .5f, CT_WARM * .5f);
  }
  if (at(GO_THERE)) { rtSE(49); rt.buzz = 1; }
  if (ct.send >= GO_END) { ct.sent = true; ct.send = -1; ct.seen = false; ctNext = 0; ctAsked.clear(); rt.go = true; }
}
bool engineTestBehind() { return ct.on && ctBehind(ct.lie); }   // somebody stands on the ball or right in front of it
float engineTestFace() {                      // how near the nearest head in the picture is to the eye
  const float d = rt.cd * std::max(1.f, 1.15f / rtAspect), c = std::cos(rt.pitch), s = std::sin(rt.pitch); const V3 eye{rt.cx, rt.cy + s * d, rt.cz + c * d};
  float best = 99; auto look = [&](V3 p, float tall) {
    const V3 q = p + V3{0, tall, 0} - eye; const float deep = -q.y * s - q.z * c, up = q.y * c - q.z * s;
    if (deep > -.5f && std::fabs(up) < .24f * deep + .3f && std::fabs(q.x) < .24f * deep * rtAspect + .5f) best = std::min(best, deep);
  };
  look(rt.hero, 1.1f); if (rt.me.sp && rt.me.alpha > .5f) look(rt.me.p, (rt.me.bx[0].y1 - rt.me.bx[0].y0) * rt.me.px * .8f); for (const V3& p : rt.npc) look(p, 1.1f);
  return best;
}
int engineTestShakes() { return ct.missed ? -1 : ct.ok ? 4 : ct.shakes; }
bool engineTestShine() {
  if (rt.phase != P_CATCH || ct.missed || ct.t < ctShakeAt(0) || ct.t >= ctEnd()) return false;
  if (rt.waves.size()) return true;
  for (auto& p : rt.parts) if (p.add > 0) return true;
  return false;
}
// tests: where the ball lies in the picture is what differs between two pictures, with it and without it. false: there is none now
bool engineTestBall(bool hide) { ctUnseen = hide; return rt.phase == P_CATCH && ct.on && !ct.missed && ct.t > CT_THROW + .05f && (ct.t < ctHit() - .05f || ct.t > ctShut()) && ct.t < ctEnd() - .05f; }   // not in the flash of light as it hits
// tests: where the hero, the creature and the camera are; 8 numbers
void engineTestStand(float* o) { const float v[8] = {rt.hero.x, rt.hero.z, rt.me.p.x, rt.me.p.z, rt.cx, rt.cz, rt.cd, rt.pitch}; std::copy(v, v + 8, o); }
// tests: the song that is heard now, and how far it is, in the original's own count: it goes on by one for every picture
uint32_t engineTestTune(uint32_t& song) {
  auto look = [&] { song = r32(0x03007300); return r32(0x03007300 + 0x0C); };
  if (!bandPlays()) return look();
  WithBand w; return look();
}
// tests: the creature goes to the nearest place with a tree right in front of it, where a ball could not be seen. false: there is none
bool engineTestShelter() {
  float best = 9; V3 to;
  for (int y = -9; y <= 9; y++) for (int x = -9; x <= 9; x++) {
    const V3 p{std::floor(rt.hero.x) + x + .5f, 0, std::floor(rt.hero.z) + y + .9f}; const int cx = (int)std::floor(p.x), cz = (int)std::floor(p.z - .1f);
    if (p.x < 1 || p.z < 1 || p.x > mapW - 1 || p.z > mapH - 2 || blocked(p, .2f, true) ) continue;
    const int k1 = cellKind(cx, cz + 1), k2 = cellKind(cx, cz + 2); if (k1 != Area::TREE && k1 != Area::OAK && k2 != Area::TREE && k2 != Area::OAK) continue;
    if (const float d = flat(p, rt.hero); d < best) { best = d; to = p; }
  }
  if (best < 9) { rt.foe.p = to; rt.foe.st = S_IDLE; rt.foe.t = 0; rt.foe.v = {0, 0, 0}; rt.foe.para = 9; rt.foe.think = 9; }
  return best < 9;
}
