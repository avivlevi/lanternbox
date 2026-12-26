// A creature changes its shape (his pick out of twelve, 2026-12-25: "its element wakes up"). The world falls dark, its own element gathers out of the
// grass round it, closes in and breaks out, and beside it a list shows what became stronger. It stays until somebody presses "Continue".
// The original stays in charge. Its own scene runs unseen up to the moment in which it changes the shape, and is held there while ours plays.
// Only then is it let go; or it is given the B button, and it takes its own way out, as always. Two ways lead here:
//   out of a real-time fight (rtAsk), and from everywhere else: a stone, a sweet, a fight by turns (evoWatch).
// Included by engine.cpp after free.h; what is written on the screen is in evoui.h.
static const u32 EVO_TASK = 0x080CE8DD;
static const int EVO_CHANGES = 8 /* here B counts */, EVO_DONE = 15 /* it has its new shape: is there a move to learn? */, EVO_ENDS = 16, EVO_LEARNED = 20, EVO_ASKS = 22 /* a fifth move: the player must choose */;
static const float EVO_TURN = 6.2f;        // when the new shape is there
static const float EVO_ROW = .30f;         // from one number to the next
static const float EVO_NEVER = 1e9f;

static struct Evo {
  bool on = false;
  bool apart = false;                      // not out of a real-time fight: we opened the world for it, and close it again
  bool can = true;                         // may it be stopped? (not when a stone was used)
  bool guest = false;                      // somebody else than the one who stood there: it comes out of its ball first
  int slot = 0;                            // its place in the team
  float t = 0, was = 0;                    // seconds since the beginning; the frame before
  float end = EVO_NEVER;                   // when all is over
  float cut = -1;                          // when it was stopped
  RtMon from, to;                          // as it was, as it will be
  int old[6] = {}, now[6] = {};            // health, attack, defence, sp. attack, sp. defence, speed
  bool counted = false; int waits = 0; float countT = 0;
  bool hurry = false;                      // a press while the numbers rise: all at once
  bool asks = false;                       // the original has a question (a fifth move): its own screen comes after ours
  std::string learned; float learnedT = 0;
  u32 held = ~0u;                          // buttons that were already down: only a new press counts
  float cam[4] = {};                       // where the camera was
  V3 at;
} ev;

static bool evoOn() { return ev.on && rt.on && rt.phase == P_EVO; }
static bool evoWanted() { static const bool old = getenv("HD_OLDEVO"); /* as it was, for the checks */ return healWanted && modernOn && !old; }
static bool evoAt(float s) { return ev.was < s && ev.t >= s; }          // true in the one frame that passes s
static float evoRamp(float a, float b) { return ease(cl01((ev.t - a) / std::max(.001f, b - a))); }
static bool evoNew() { return ev.cut < 0 && ev.t >= EVO_TURN; }
static float evoRise(int i) { return !ev.counted ? EVO_NEVER : ev.hurry ? 0 : std::max(ev.countT, EVO_TURN + 2.5f) + .10f + EVO_ROW * i; }   // when number i begins to rise
static float evoRead() { return !ev.counted ? EVO_NEVER : ev.hurry ? EVO_TURN + 1 : evoRise(5) + .6f; }   // when all of them have
static float evoTall(const RtMon& m) { return (m.bx[0].y1 - m.bx[0].y0) * m.px; }
static float evoBig() { return std::max(.7f, std::max(evoTall(ev.from), evoTall(ev.to))); }
static u32 evoMon() { return PARTY + 100 * ev.slot; }
static void evoStats(int* o) { static const int at[6] = {0x58, 0x5A, 0x5C, 0x60, 0x62, 0x5E}; for (int i = 0; i < 6; i++) o[i] = r16(evoMon() + at[i]); }
static u32 evoTask() { for (int i = 0; i < 16; i++) { const u32 a = TASKS + 40 * i; if (r8(a + 4) && r32(a) == EVO_TASK) return a; } return 0; }
static bool evoScene() { const u32 c = r32(CB2) & ~1u; return c >= 0x080CDD18 && c < 0x080CE72A; }   // the original's scene is loading or running

// ---------- the beginning ----------
static bool evoBegin(bool apart) {
  const u32 a = evoTask();
  if (!evoWanted() || !a) return false;
  const int old = r16(a + 10), neu = r16(a + 12), slot = r16(a + 8 + 20);
  if (old < 1 || old > 411 || neu < 1 || neu > 411 || slot > 5) return false;
  ev = Evo(); ev.on = true; ev.apart = apart; ev.slot = slot; ev.can = r16(a + 14) != 0;
  ev.at = rt.me.p; ev.guest = apart ? rt.mi != slot : rt.me.sp != old || rt.mi != slot;
  const float dir = rt.me.dir;
  setMon(rt.me, 40, evoMon(), 0, 0, {}); rt.me.p = ev.at; rt.me.dir = dir; rt.me.alpha = 1; rt.me.t = 0; rt.me.st = S_IDLE;
  ev.from = rt.me; evoStats(ev.old);
  setMon(ev.to, 42, 0, neu, rt.me.lv, {}, r32(evoMon()), r32(evoMon() + 4));
  ev.to.p = ev.at; ev.to.alpha = 0; ev.to.st = S_IDLE; ev.to.dir = dir; ev.to.face = {0, 0, 1};
  ev.cam[0] = rt.cx; ev.cam[1] = rt.cz; ev.cam[2] = rt.cd; ev.cam[3] = rt.pitch;
  rt.phase = P_EVO; rt.t = 0; rt.foe.alpha = 0; rt.foe.st = S_FAINT; rt.foe.t = 9; rt.toastT = 0; rt.next.clear(); rt.shots.clear();
  return true;
}
// a place beside the hero where it has room: to the right if possible, the list covers that side of the picture least
static V3 evoPlace(V3 h) {
  for (float r : {1.35f, 1.05f, .8f}) for (float w : {.25f, -.25f, .9f, 2.9f, 2.2f, 1.57f, -.9f, 3.5f, -1.57f}) {
    const V3 q = h + V3{std::cos(w) * r, 0, std::sin(w) * r}; bool ok = !blocked(q, .28f, true);
    for (int s = 1; s < 6 && ok; s++) ok = !blocked(mixv(h, q, s / 6.f), .16f, true);
    if (ok) return q;
  }
  return h + V3{.7f, 0, .12f};
}
// Not out of a real-time fight: the original has just opened its scene over the bag, the team or a fight by turns. The world as it was seen last is still there.
static void evoWatch() {
  if (rt.on || !evoWanted() || !evoScene()) return;
  const u32 a = evoTask(); if (!a || r16(a + 8) >= EVO_CHANGES) return;
  if (!here || !wHave || !seenLayout || seenLayout != (int)r32(MAPHDR) || (r8(0x02037078) & 0x18)) return;   // on the water there is nowhere to stand: the original's own screen
  const V3 hero = wHero; const bool out = mate.in && palOn && flat(mate.m.p, hero) < 3; const V3 friend_ = mate.m.p; const int who = out ? mate.mi : -1; const float dir = mate.m.dir;
  rt = Rt(); rt.on = true; rtPend.clear(); rt.saveX = camX; rt.saveY = camY; rt.mi = who; rt.hero = rt.start = hero; rt.won = true; rt.winT = 99;   // like after a fight: no buttons, no bars
  { const int W = mapW + 2 * EXT, x = (int)std::floor(hero.x) + EXT, y = (int)std::floor(hero.z - .1f) + EXT; if (x >= 0 && y >= 0 && x < W && (size_t)(y * W + x) < grid.size()) { const int lv = grid[y * W + x] >> 12 & 15; rt.level = lv == 15 ? 0 : lv; } }
  loadHero();
  const int me = r8(0x02037078 + 5); sprs.erase(std::remove_if(sprs.begin(), sprs.end(), [&](const Spr& s) { return s.w == 16 && s.h == 32 && s.who == me && s.cls == S_CHAR; }), sprs.end());   // our own hero takes over
  for (const Spr& s : sprs) if (isPerson(s)) rt.npc.push_back(standsAt(s));
  rt.me.p = who == (int)r16(a + 8 + 20) ? friend_ : evoPlace(hero); rt.me.dir = dir;
  rt.cx = hero.x; rt.cz = hero.z + .12f; rt.cd = 21; rt.pitch = .62f;
  if (!evoBegin(true)) { rt = Rt(); return; }
  rtVeil = 1;
}

// ---------- the unseen game ----------
static void evoHold() {   // it stands still, only its music plays on
  const u32 x = r32(CB2 - 4), y = r32(CB2);
  C->busWrite32(C, CB2 - 4, 0); C->busWrite32(C, CB2, 0); C->setKeys(C, 0); C->runFrame(C);
  if (!r32(CB2 - 4)) C->busWrite32(C, CB2 - 4, x);
  if (!r32(CB2)) C->busWrite32(C, CB2, y);
}
static void evoHidden() {
  static int16_t dump[8192];
  const bool over = ev.t >= ev.end;
  for (int i = 0; i < 10; i++) {
    const u32 a = evoTask(); const int s = a ? r16(a + 8) : -1; u32 keys = 0; bool slow = false;
    if (!a && !evoScene()) return;
    if (s == EVO_CHANGES && ev.cut < 0 && ev.t < EVO_TURN) { if (!i) evoHold(); return; }
    if (s == EVO_CHANGES && ev.cut >= 0) keys = 2;
    if (s >= EVO_DONE) {
      if (ev.cut < 0 && !ev.counted) {   // "Congratulations": the game writes the new numbers a moment later
        evoStats(ev.now); bool more = false; for (int q = 0; q < 6; q++) more |= ev.now[q] != ev.old[q];
        if (more || ++ev.waits > 90) { ev.counted = true; ev.countT = ev.t; if (getenv("HD_RTDBG")) printf("evolution: counted at %.2f s, health %d to %d, attack %d to %d\n", ev.t, ev.old[0], ev.now[0], ev.old[1], ev.now[1]); }
        slow = true;
      }
      if (s == EVO_LEARNED && ev.learned.empty()) { ev.learned = letterCase(gtext(0x08247094 + 13 * r16(0x02024022), 13)); ev.learnedT = ev.t; }
      if (s == EVO_ASKS) { ev.asks = true; if (!i) evoHold(); return; }
      if (s == EVO_ENDS && !over) { if (!i) evoHold(); return; }
      if (!over) slow = true;   // what it plays now is heard
      if (ev.counted || ev.cut >= 0) keys = rt.emuF++ % 14 < 3 ? 1 : 0;
    }
    C->setKeys(C, keys); C->runFrame(C); settle();
    if (slow) return;
    if (i < 9) dropSound();
  }
}

// ---------- what flies about ----------
static void evoGather(float k) {   // light from the grass round it, towards it
  const float h = evoTall(ev.from);
  for (int i = 0; i < 2; i++) {
    if (fr01() > .25f + .6f * k) continue;
    const float w = fr01() * 6.283f, r = 1.6f + 1.2f * fr01(); const V3 p = ev.at + V3{std::cos(w) * r, .08f + .5f * fr01(), std::sin(w) * r * .8f}, c = ev.at + V3{0, h * .5f, .05f};
    part(p, (c - p) * 1.15f + V3{-std::sin(w) * .9f, .25f, std::cos(w) * .7f}, .80f, .035f, .012f, {1.9f, 1.8f, 1.35f}, {1.1f, .9f, .5f}, 0, 1);
  }
}
static void evoOpen() {   // the moment itself: a ring over the ground, the grass bows
  rt.waves.push_back({ev.at, .3f, 7.5f, 0, 1.0f, {.80f, .78f, .55f}, 1});
  rt.shake = .28f; rt.buzz = 2;
  for (int i = 0; i < 26; i++) { const float w = i / 26.f * 6.283f; const V3 d{std::cos(w), 0, std::sin(w)}; const V3 p = ev.at + d * (.5f + .3f * fr01()) + V3{0, .1f, 0}; if (tallAt(p)) part(p, d * (2.2f + fr01()) + V3{0, 1.6f + fr01(), 0}, .8f, .08f, .05f, {.50f, .78f, .28f}, {.3f, .5f, .2f}, 6, 0, -4, .6f); }
}
// one piece of its element. k: how big; every kind has its own shape and its own way to move
static void evoPiece(V3 p, V3 v, float life, float k) {
  const int ty = ev.to.t1; const V3 c = TYPEC[ty % 18];
  switch (ty) {
    case 10: part(p, v + V3{0, .5f, 0}, life * .8f, .17f * k, .04f * k, {1.05f, .40f, .08f}, {.60f, .09f, .02f}, 3, .45f, 0, 0, .8f); break;                    // flames
    case 11: part(p, v, life, .10f * k, .05f * k, {.26f, .62f, 1.2f}, {.10f, .30f, .85f}, 10, .35f, 0, 0, .85f); break;                                      // drops
    case 15: part(p, v, life, .085f * k, .04f * k, {.75f, 1.15f, 1.35f}, {.40f, .75f, 1.0f}, 6, .4f, 0, 0, .9f); break;                                      // splinters of ice
    case 12: part(p, v, life, .11f * k, .08f * k, {.55f, 1.15f, .30f}, {.26f, .70f, .16f}, 6, 0); break;                                                     // leaves
    case 6: part(p, v, life, .07f * k, .04f * k, {1.0f, 1.2f, .35f}, {.6f, .8f, .2f}, 6, .3f); break;
    case 2: part(p, v * .8f, life * 1.2f, .11f * k, .08f * k, {1.0f, 1.05f, 1.2f}, {.7f, .78f, .95f}, 6, 0); break;                                          // feathers
    case 4: case 5: part(p, v, life, .11f * k, .08f * k, c * .95f, c * .60f, 6, 0); break;                                                                    // stones
    case 13: if (fr01() < .45f) part(p, v * .3f, .13f, .24f * k, .17f * k, {2.0f, 1.7f, .5f}, {1.5f, 1.0f, .2f}, 7, .9f); else part(p, v * 1.3f, life * .6f, .05f * k, .015f, {1.8f, 1.5f, .5f}, {1.2f, .8f, .2f}, 0, .8f); break;   // lightning
    case 14: part(p, v * .7f, life, .07f * k, .15f * k, {1.3f, .50f, .95f}, {.65f, .22f, .75f}, 13, .6f); break;                                             // rings of thought
    case 7: case 17: if (fr01() < .5f) part(p, v * .6f, life * 1.2f, .12f * k, .26f * k, {.22f, .13f, .36f}, {.10f, .05f, .20f}, 8, 0, 0, 0, .75f); else part(p, v, life, .075f * k, .02f, {.85f, .45f, 1.5f}, {.40f, .18f, .95f}, 0, .7f); break;   // smoke with something in it
    case 3: part(p, v * .8f, life, .09f * k, .06f * k, {.80f, .38f, .95f}, {.45f, .16f, .60f}, 10, .3f, 0, 0, .85f); break;                                  // bubbles of poison
    case 16: part(p, v, life, .12f * k, .03f * k, {.50f, .55f, 1.6f}, {.35f, .15f, 1.1f}, 3, .5f, 0, 0, .8f); break;                                         // a dragon's fire
    case 1: part(p, v, life, .10f * k, .03f * k, {1.4f, .55f, .30f}, {.8f, .2f, .12f}, 9, .6f); break;
    default: part(p, v, life, .11f * k, .02f * k, {1.4f, 1.3f, 1.05f}, {.9f, .8f, .55f}, 9, .6f); break;                                                     // small stars
  }
}
static V3 evoTone() { return mixv(V3{1.15f, 1.05f, .80f}, TYPEC[ev.to.t1 % 18] * 1.25f, .72f); }   // the light of this evolution
static void evoFlies() {   // small lights that wake up in the dark grass, all around
  if (fr01() > .40f) return;
  const V3 c = evoTone() * 1.25f, p = ev.at + V3{frr(-4.2f, 3.2f), .10f + .7f * fr01(), frr(-2.6f, 1.6f)};
  part(p, V3{frr(-.18f, .18f), .10f + .16f * fr01(), frr(-.10f, .10f)}, 1.8f + 1.4f * fr01(), .030f, .012f, c, c * .5f, 0, .9f);
}
static void evoWake(float k) {   // arms of its element, turning in from far away, then up round it
  const float h = evoBig();
  for (int i = 0; i < (int)(1.5f + 3.f * k + fr01()); i++) {
    const float q = fr01(), w = rt.T * (1.5f + 2.2f * k) + (i % 3) * 2.094f + q * 2.6f, r = .55f + .45f * h + (1 - k * .55f) * 1.7f * q; const V3 d{std::cos(w), 0, std::sin(w)}, side{-d.z, 0, d.x};
    evoPiece(ev.at + V3{d.x * r, .08f + h * .9f * (1 - q) * k * fr01(), d.z * r * .8f}, side * (1.1f + 1.0f * k) - d * .55f + V3{0, .35f + .9f * k * (1 - q), 0}, .55f + .3f * fr01(), .85f + .5f * k);
  }
}
static void evoErupt() {   // and all of it at once, up and out
  const float h = evoTall(ev.to);
  for (int i = 0; i < 70; i++) { const float w = i * 2.399f, v = .5f + .5f * fr01(); const V3 d{std::cos(w), 0, std::sin(w)}; evoPiece(ev.at + V3{d.x * .5f, h * .5f * fr01(), d.z * .4f - .25f}, d * (3.2f * v) + V3{0, 1.2f + 2.6f * fr01(), 0}, .7f + .5f * fr01(), 1.5f); }
}
static V3 evoOrb(int i) {   // three lights that carry their glow over the ground, nearer and nearer
  const float in = evoRamp(1.4f, EVO_TURN - .45f), w = ev.t * (1.4f + .9f * in) + 5.f * in * in + i * 2.094f, r = 2.3f - 1.9f * in; return ev.at + V3{std::cos(w) * r, .25f + evoBig() * .45f * in + .12f * std::sin(ev.t * 3 + i * 2), std::sin(w) * r * .8f};
}
static void evoBeat(float r, V3 c) { rt.waves.push_back({ev.at, .2f, r, 0, .7f, c, 1}); }

// ---------- every sixtieth of a second ----------
static void evoCam() {   // rt's own camera, taken over: closer and closer up to the change, then back
  const float big = evoBig(), q = ev.apart ? 1 : evoRamp(0, .9f), p = .43f, d = 7.7f + 2.2f * big + 1.5f * (1 - evoRamp(1.2f, EVO_TURN)) + 1.2f * evoRamp(EVO_TURN, EVO_TURN + .35f);
  const bool narrow = rtAspect < .85f; const float half = .239f * d * std::max(1.f, 1.15f / rtAspect);
  const V3 at = ev.at + (narrow ? V3{0, 0, .52f * half / std::sin(p)} : V3{.42f * half * rtAspect * (rtAspect > 1.9f ? .8f : 1.f), 0, .1f});   // beside the list, or above it
  rt.cx = ev.cam[0] + (at.x - ev.cam[0]) * q; rt.cz = ev.cam[1] + (at.z - ev.cam[1]) * q; rt.cd = ev.cam[2] + (d - ev.cam[2]) * q; rt.pitch = ev.cam[3] + (p - ev.cam[3]) * q;
}
static void evoPress() {   // stop, straight to the new shape, all numbers at once, Continue. Only a new press counts: the button that used the stone may still be down
  const bool yes = rtIn.go || rtIn.dodge || rtIn.move == 1, no = rtIn.back || rtIn.run || rtIn.move == 2;
  const u32 down = yes | no << 1, fresh = down & ~ev.held; ev.held = down;
  const bool self = rtBotOn && ev.t > evoRead() + 1.2f;   // the checks play by themselves
  if ((fresh & 2) && ev.can && ev.cut < 0 && ev.t < EVO_TURN - .1f) { ev.cut = ev.t; ev.end = ev.t + 2.3f; rtSE(16); }
  else if (ev.cut >= 0 || !((fresh & 3) || self)) return;
  else if (ev.t < EVO_TURN - .1f) { if ((fresh & 1) && ev.t > .3f) { ev.t = EVO_TURN - .1f; ev.was = ev.t - 1 / 60.f; } }
  else if (ev.counted && ev.t > EVO_TURN + 1 && ev.t < evoRead()) ev.hurry = true;
  else if (ev.t > evoRead() && ev.end == EVO_NEVER && (rtIn.go || rtIn.move == 1 || self)) ev.end = ev.t + .45f;   // a finger just anywhere does not send the list away
}
static void evoEntrance(float dt) {   // somebody else of the team: out of its ball
  RtMon& a = rt.me; if (!ev.guest) return;
  a.alpha = cl01((ev.t - .30f) / .30f); a.st = a.alpha < 1 ? S_ENTER : S_IDLE;
  if (!evoAt(.30f)) return;
  const V3 c = ev.at + V3{0, evoTall(a) * .5f, .1f}; rtSE(15);
  part(c, {0, 0, 0}, .4f, .2f, 1.3f, {1.9f, 1.9f, 2.3f}, {.6f, .8f, 1.6f}, 1); for (int i = 0; i < 18; i++) part(c, rv(2.6f), .5f, .08f, .02f, {3.f, 3.f, 3.4f}, {.8f, 1.f, 2.f}, 0, 1, 0, 2);
}
static void evoClose() {
  const V3 p = ev.at; const float dir = rt.me.dir; const bool apart = ev.apart, asks = ev.asks;
  ev.on = false;
  if (apart) {   // back to whatever the original shows now
    camX = rt.saveX; camY = rt.saveY; rt = Rt(); rtVeil = 1; texHash = 0; shAge = 0; have = false; return;
  }
  setMon(rt.me, 40, own(), 0, 0, {}); rt.me.p = p; rt.me.st = S_IDLE; rt.me.alpha = 1; rt.me.dir = dir;
  rt.go = true; rt.over = true; rt.left = false; rt.emuF = 0;
  if (asks) { rt.phase = P_HAND; rt.hand = 2; rt.t = 1; return; }   // the original's own screen, for the question
  rt.phase = P_WIN; rt.t = 2.0f; rt.winT = 99;   // everything goes on as after any fight that is won
}
static void evoStep(float dt) {
  ev.was = ev.t; ev.t += dt;
  RtMon &a = rt.me, &b = ev.to;
  evoPress(); evoHidden();
  if (evoAt(ev.guest ? .65f : .45f)) callGame(0x08071E3C, ev.from.sp, (u32)0, 90);   // its voice
  const V3 look = dirTo(ev.at, rt.hero), face{look.x > 0 ? .3f : -.3f, 0, 1};
  a.p = b.p = ev.at; a.st = b.st = S_IDLE; a.t += dt; b.t += dt; b.sq = std::max(0.f, b.sq - dt * 1.6f);
  turnBody(a, face); turnBody(b, face);
  a.flash = b.flash = 0; a.y = b.y = 0; a.alpha = evoNew() ? 0 : 1; b.alpha = evoNew() ? 1 : 0;
  const float s = ev.t - EVO_TURN;
  if (ev.cut >= 0) { a.alpha = 1; b.alpha = 0; const float c = ev.t - ev.cut; a.y = c > .3f && c < .7f ? .20f * std::sin((c - .3f) / .4f * 3.14159f) : 0; }
  else {
    const V3 c = TYPEC[b.t1 % 18]; const float go = EVO_TURN - 2.4f;
    evoEntrance(dt);
    if (ev.t > 1.0f && s < 0) evoGather(evoRamp(1.f, EVO_TURN - .4f));
    if (ev.t > go && s < 0) {   // the two shapes take turns, faster and faster, as in the original
      const float q = (ev.t - go) / 2.4f, turns = 1.2f * q + 5.5f * q * q * q; const bool other = std::fmod(turns, 1.f) > .5f;
      a.alpha = other ? 0 : 1; b.alpha = other ? 1 : 0; a.flash = b.flash = 1;
    }
    if (ev.t > 1.6f && s < 0) {   // a heart that beats faster and faster, on the ground
      const float q = (ev.t - 1.6f) / (EVO_TURN - 1.6f), z = (ev.was - 1.6f) / (EVO_TURN - 1.6f); auto f = [](float x) { return std::floor(2.f * x + 6.f * x * x * x); };
      if (z >= 0 && f(q) != f(z)) { evoBeat(1.6f + 1.8f * q, mixv(V3{.75f, .70f, .50f}, c, .5f)); rt.shake = std::max(rt.shake, .05f + .10f * q); }
    }
    if (ev.t > 1.2f && s < 1.6f) evoFlies();
    if (ev.t > 1.3f && s < -.42f) evoWake(evoRamp(1.3f, EVO_TURN - .8f));
    if (evoAt(EVO_TURN - .42f)) for (auto& q : rt.parts) { q.v = (ev.at + V3{0, evoBig() * .45f, .05f} - q.p) * 2.5f; q.g = q.drag = 0; q.age = 0; q.life = .40f; }   // a breath in: everything that flies about falls into it
    if (evoAt(EVO_TURN)) { evoErupt(); evoOpen(); puff(ev.at, 8, 1.5f); rtSE(15); }
    if (evoAt(EVO_TURN + .12f)) evoBeat(4.5f, c * .9f);
    if (evoAt(EVO_TURN + .26f)) evoBeat(3.0f, c * .7f);
    if (evoAt(EVO_TURN + .45f)) callGame(0x08071E3C, b.sp, (u32)0, 110);
    if (s > .3f && s < 9 && ev.t < ev.end && fr01() < .22f) { const float w = rt.T * 1.9f + fr01() * 6.283f, q = .6f + .5f * evoBig(); evoPiece(ev.at + V3{std::cos(w) * q, .1f + evoTall(b) * .8f * fr01(), std::sin(w) * q * .8f - .1f}, V3{-std::sin(w) * .7f, .3f, std::cos(w) * .55f}, .8f, .7f); }
    const float j = s - .35f;   // two jumps
    if (j > 0 && j < .8f) b.y = .34f * std::fabs(std::sin(j / .4f * 3.14159f)) * (j < .4f ? 1 : .55f);
    if (s > 0 && s < .2f) b.sq = -.35f * (1 - s / .2f);
  }
  turnTo(dirTo(rt.hero, ev.at));   // the hero watches
  evoCam();
  if (ev.apart && ev.t > ev.end - .4f) rtVeil = std::min(1.f, rtVeil + 1 / 11.f);   // more than what rtStep takes away
  if (ev.t >= ev.end && (ev.asks || (!evoTask() && !evoScene()))) evoClose();
}

// ---------- drawing ----------
static void evoDraw(Mesh& o) { rtDrawMon(o, rt.me); rtDrawMon(o, ev.to); rtDrawHero(o); }
static float evoDim() {   // how bright the world still is
  if (!evoOn()) return 1;
  const float back = ev.cut >= 0 ? ev.cut : EVO_TURN + 1.6f;
  return 1 - (1 - .055f) * evoRamp(.5f, 1.6f) * (1 - evoRamp(back, back + 1.1f));
}
static std::vector<LeadLight> evoLights(bool room) {   // a pale floor throws back much more light than grass
  const float back = ev.cut >= 0 ? ev.cut : EVO_TURN + 1.5f, k = evoRamp(1.f, EVO_TURN - .3f) * (1 - evoRamp(back + .1f, back + 1.2f)), s = ev.t - EVO_TURN;
  const float gone = ev.cut >= 0 ? 1 - cl01((ev.t - ev.cut) / .5f) : 1; const V3 c = evoTone() * 1.5f;
  std::vector<LeadLight> L{{ev.at + V3{0, evoBig() * .8f + .5f, .75f}, mixv(V3{1.75f, 1.60f, 1.20f}, c, .55f), 2.0f * k * (.93f + .07f * std::sin(rt.T * 17))}};
  if (s < 0) for (int i = 0; i < 3; i++) L.push_back({evoOrb(i) + V3{0, .25f, .2f}, c, .58f * evoRamp(1.3f, 2.2f) * gone});
  else if (s < 1.4f && ev.cut < 0) L.push_back({ev.at + V3{0, 1.6f, 1.2f}, mixv(c, V3{1.9f, 1.8f, 1.6f}, .4f), 2.3f * (1 - s / 1.4f) * (1 - s / 1.4f)});
  if (room) for (auto& l : L) l.power *= .45f;
  return L;
}
