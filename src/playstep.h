// "Play as your creature", second part: what happens while the fight runs. The numbers are in playas.h. Included by realtime.h.

static RtInput rtPad;   // what the thumbs (or the test player) want in this step

// ---------- being hit ----------
// Called for every hit that landed, after the health was taken off.
static void playHit(RtMon& a, const RtMove& m, RtMon& d, int n, bool crit) {
  const float part = n / (float)std::max(1, d.maxhp);
  const bool open = d.st == S_IDLE || d.st == S_GO || d.st == S_REC, busy = d.st == S_WIND;
  if ((open && part > standsFirm(d)) || (busy && (crit || part > .10f + standsFirm(d)))) { d.st = S_HURT; d.t = 0; }
  if (&d == &rt.me) rt.vign = std::max(rt.vign, std::min(.8f, part * 3));
  auto heal = [&](float h) {
    h = std::min(h, a.maxhp - a.hp);
    if (h < 1 || a.hp <= 0) return;
    a.hp += h;
    num(over(a), "+" + std::to_string((int)h), {.45f, 1.f, .55f}, .6f);
  };
  if (m.eff == 3 || m.eff == 8) heal(n * .5f);                                          // Absorb, Dream Eater
  if (m.eff == 48 || m.eff == 198) a.hp = std::max(1.f, a.hp - n * .25f);                // Take Down, Double-Edge
}
// Exploding costs the one who does it, as in the original, whether it hits or not
static void playBurst(RtMon& m, const RtMove& q) {
  if (q.eff == 7) { m.hp = 0; faint(m); }
}
// A move that heals in the original heals here too
static bool playMend(RtMon& m, const RtMove& q) {
  if (q.eff != 32 && q.eff != 37 && q.eff != 132 && q.eff != 133 && q.eff != 134 && q.eff != 157) return false;
  const float h = std::min(m.maxhp - m.hp, m.maxhp * .30f);
  m.hp += h;
  num(over(m), "+" + std::to_string((int)h), {.45f, 1.f, .55f}, .7f);
  return true;
}

// ---------- aiming ----------
static void playSpeed(RtMon& m, float dt) {
  const V3 d = m.p - m.wasAt;
  m.wasAt = m.p;
  const float far = std::sqrt(d.x * d.x + d.z * d.z);
  if (far > .4f || dt < 1e-4f) { m.vel = {0, 0, 0}; return; }   // it was put somewhere else
  m.vel = mixv(m.vel, V3{d.x / dt, 0, d.z / dt}, 1 - std::exp(-dt * 10));
}
// Where the other one will be when it lands, as well as this creature can guess. Whoever just keeps walking gets hit; a turn
// or a hop at the right moment does not. The marks on the ground show the guess.
static V3 playAhead(const RtMon& m, const RtMon& o, const RtMove& q, float wind, bool mine) {
  static const float good[3] = {.55f, .75f, .92f};
  const float left = std::max(0.f, wind - m.t), gap = flat(m.p, o.p);
  const float fly = q.style == SHOT ? gap / (q.type == 13 ? 13.f : 9.f) : q.style == MELEE ? gap / 12 : q.style == BEAM ? .16f : 0;
  if (q.style == AREA) return o.p;
  V3 d = o.vel * ((left + fly) * (mine ? .9f : std::min(1.f, good[rt.wits] * tune.guess)));
  const float l = std::sqrt(d.x * d.x + d.z * d.z), most = 2.2f;
  if (l > most) d = d * (most / l);
  return o.p + d;
}

// ---------- our own creature ----------
static void playWalk(RtMon& m, float pace, float part, float dt) {
  V3 to{rtPad.mx, 0, rtPad.my};
  const float l = std::sqrt(to.x * to.x + to.z * to.z);
  to = l < .16f ? V3{0, 0, 0} : to * (pace * part / std::max(1.f, l));
  // light ones turn on the spot, heavy ones need a moment to get going and to stop
  rt.go2 = mixv(rt.go2, to, 1 - std::exp(-dt * (18 - 12.5f * heavy(m))));
  const float now = std::sqrt(rt.go2.x * rt.go2.x + rt.go2.z * rt.go2.z);
  if (now < .08f) { m.y *= .8f; return; }
  const V3 was = m.p;
  moveBy(m.p, rt.go2 * dt, .24f, true);
  m.step += flat(was, m.p) * 4.2f;
  if (m.st == S_IDLE) m.y = strides(m) ? 0 : std::fabs(std::sin(m.step)) * .10f;
}
// An attack begins where it stands: getting near enough is up to the player
static bool playOrder(RtMon& m, RtMon& o) {
  const int w = rt.order;
  rt.order = -1;
  if (w < 0 || w >= (int)m.m.size() || m.cd[w] > 0 || o.st == S_FAINT) return false;
  m.mv = w; m.st = S_WIND; m.t = 0; m.aim = o.p; m.hitMask = 0; m.shots = 0;
  setMove(m, w, true);
  if (m.m[w].style == WAVE) rtSE(160);
  if (m.m[w].style == BEAM) rtSE(196);
  return true;
}
static void perfectHop() {   // see perfect.h
  if (!perfectOn || perfect.slow > 0) return;
  const RtMon &m = rt.me, &e = rt.foe;
  bool now = false;
  if (e.st == S_WIND && e.mv >= 0 && e.m[e.mv].pow) {
    const RtMove& q = e.m[e.mv];
    const bool meant = q.style == AREA ? flat(m.p, e.p) < 2.6f * roomy(m, e) : inLane(m.p, e.p, dirTo(e.p, e.aim), 5.8f, .95f);
    now = meant && windOf(q, false) - e.t < PERFECT_IN;
  }
  for (const auto& s : rt.shots) now |= !s.mine && s.life > 0 && flat(s.p, m.p) < 1.3f;
  if (now) perfectNow();
}
static void playHop() {
  RtMon& m = rt.me;
  if (rt.hopT > 0 || (m.st != S_IDLE && m.st != S_REC && m.st != S_HURT && m.st != S_WIND)) return;
  V3 to{rtPad.mx, 0, rtPad.my};
  if (std::sqrt(to.x * to.x + to.z * to.z) < .2f) {   // nothing pushed: to the side of where the other one is aiming
    const V3 a = dirTo(rt.foe.p, m.p);
    to = {a.z, 0, -a.x};
    if (blocked(m.p + to, .25f, true)) to = to * -1.f;
  }
  if (m.st == S_WIND && m.mv >= 0) m.cd[m.mv] = std::min(m.cd[m.mv], .8f);   // the attack is given up, but not lost
  m.aim = m.p + dirTo({0, 0, 0}, to);
  m.aim = dirTo(m.p, m.aim);
  m.st = S_DODGE; m.t = 0; m.inv = tune.hopSafe - .10f * heavy(m);
  rt.hopT = rt.hopMax = hopRest(m);
  perfectHop();
  puff(m.p, 4, 1);
  rtSE(153);
}
// Over a rock or the water a flying creature rises, and comes down behind it
static void playAir(RtMon& m, bool mine, float dt) {
  static float high[2] = {0, 0};
  float& h = high[mine];
  const bool up = flownOver((int)std::floor(m.p.x), (int)std::floor(m.p.z - .1f)) && cellSolid((int)std::floor(m.p.x), (int)std::floor(m.p.z - .1f));
  h += ((up ? .75f : 0) - h) * std::min(1.f, dt * 12);
  if (h > .02f) m.y = std::max(m.y, h);
}

// ---------- the trainer ----------
// Stays a few steps behind the creature, on the side away from the other one, and walks only when it has to.
// Never between the creature and whoever looks at the picture: there he steps to the side.
static V3 playFollow() {
  const V3 c = rt.me.t > -50 ? rt.me.p : rt.hero;
  V3 away = dirTo(rt.foe.p, c);
  if (away.z > .2f) {
    const float side = std::fabs(away.x) > .3f ? away.x : rt.hero.x - c.x;
    away = V3{side < 0 ? -.98f : .98f, 0, .2f};
  }
  const bool covers = std::fabs(rt.hero.x - c.x) < .9f && rt.hero.z > c.z + .1f && rt.hero.z < c.z + 3;
  const float to = flat(rt.hero, c), foe = flat(rt.hero, rt.foe.p);
  if (to > 4.2f || foe < 2.3f || to < .9f || covers) rt.follows = true;
  V3 at = c + away * 2.6f;
  if (blocked(at, .24f, true)) for (int i = 1; i < 9; i++) {
    const float a = (i + 1) / 2 * .4f * (i & 1 ? 1 : -1);
    const V3 q = c + V3{away.x * std::cos(a) - away.z * std::sin(a), 0, away.x * std::sin(a) + away.z * std::cos(a)} * 2.4f;
    if (!blocked(q, .24f, true)) { at = q; break; }
  }
  const float d = flat(rt.hero, at);
  if (d < .3f) rt.follows = false;
  if (!rt.follows) return {0, 0, 0};
  return dirTo(rt.hero, at) * std::min(1.f, .45f + d * .4f);
}

// ---------- the other side ----------
// Wild ones do what comes to mind; trainers' creatures choose better, a leader's choose well and step aside more often.
static float playThink() { return rt.wits == 2 ? .80f : rt.wits ? 1.f : 1.15f; }
static float playWorth(const RtMon& m, const RtMove& q, const RtMon& o) {
  if (!q.pow) return 22;
  if (q.eff == 7 && m.hp > m.maxhp * .3f) return 1;   // exploding is the last thing one does
  const float A = q.type < 9 ? m.atk : m.spa, D = q.type < 9 ? o.def : o.spd;
  return playPower(q) * playEff(m, q, o) * (q.type == m.t1 || q.type == m.t2 ? 1.5f : 1) * A / std::max(1.f, D);
}
static int playChoice(const RtMon& m, const RtMon& o, std::vector<int> ok) {
  if (ok.size() > 1 && m.hp > m.maxhp * .3f) {
    std::vector<int> calm;
    for (int i : ok) if (m.m[i].eff != 7) calm.push_back(i);
    if (!calm.empty()) ok = calm;
  }
  static const float best[3] = {.25f, .50f, .80f};
  if (fr01() >= best[rt.wits]) return ok[rand() % ok.size()];
  int b = ok[0];
  for (int i : ok) if (playWorth(m, m.m[i], o) > playWorth(m, m.m[b], o)) b = i;
  return b;
}
// Seen once for every attack of ours: does it get out of the way? The quicker of the two has the better chance.
static void playAside(RtMon& m, const RtMon& o) {
  static int seen = -1;
  const bool comes = o.st == S_WIND && o.mv >= 0 && o.m[o.mv].pow > 0;
  if (!comes) { seen = -1; return; }
  if (seen == o.mv || o.t < .10f) return;
  seen = o.mv;
  static const float often[3] = {.07f, .13f, .20f};
  if (fr01() > often[rt.wits] * std::min(2.f, quick(m) / quick(o))) return;
  const V3 a = dirTo(o.p, m.p);
  V3 to = V3{a.z, 0, -a.x} * (fr01() < .5f ? 1.f : -1.f);
  if (blocked(m.p + to, .25f, true)) to = to * -1.f;
  m.aim = to; m.st = S_DODGE; m.t = 0; m.inv = .30f;
}

// ---------- changing creatures ----------
// Whoever rests in the ball gets its attacks back only as fast as outside: changing is a choice, not a trick.
static void playKeep() {
  if (!rt.self || rt.mi < 0 || rt.mi > 5) return;
  for (int i = 0; i < 4; i++) rt.rest[rt.mi].cd[i] = rt.me.cd[i];
  rt.rest[rt.mi].at = rt.T;
}
static void playBack() {
  if (!rt.self || rt.mi < 0 || rt.mi > 5) return;
  rt.swapT = 4;
  rt.go2 = {0, 0, 0};
  const auto& r = rt.rest[rt.mi];
  if (r.at < 0) return;
  for (int i = 0; i < 4 && i < (int)rt.me.m.size(); i++) {
    rt.me.cd[i] = std::max(0.f, r.cd[i] - (rt.T - r.at));
    rt.me.cdM[i] = std::max(.1f, rt.me.m[i].cd * playRest(rt.me, true));
  }
}

// ---------- playing by itself, for tests and films ----------
static bool botRound = false; void engineTestRound(bool on) { botRound = on; }   // for films: it only runs around the other one
static RtInput playBot() {
  static float sx = 0, sy = 0, turn = 0, side = 1, wait = 0, late = 0;
  static bool saw = false;
  static int next = -1;
  RtInput in{};
  RtMon &m = rt.me, &e = rt.foe;
  if (rt.phase != P_FIGHT) { saw = false; next = -1; wait = .2f; return in; }
  const float dt = 1 / 60.f;
  wait -= dt;
  if ((turn -= dt) <= 0) { turn = frr(.8f, 2.f); side = fr01() < .5f ? -1 : 1; }
  // which attack comes next
  if (next < 0 || m.cd[next] > 0) {
    next = -1;
    float top = 0;
    for (int i = 0; i < (int)m.m.size(); i++) {
      if (m.cd[i] > .3f) continue;
      float s = m.m[i].pow ? playWorth(m, m.m[i], e) : (rt.t > 2 && e.atkM == 1 && m.atkM == 1 ? 30 : 0);
      s *= 1 + (1.2f - botSkill) * frr(-.6f, .6f);
      if (s > top) { top = s; next = i; }
    }
  }
  const float gap = flat(m.p, e.p);
  float want = 3.9f;
  if (next >= 0) {
    const RtMove& q = m.m[next];
    want = q.style == MELEE ? 1.7f + .4f * across(m) : q.style == AREA ? 1.6f * roomy(m, e) : q.style == WAVE ? 3.f : 4.2f;
  }
  const V3 out = dirTo(e.p, m.p);
  const float a = side * (want < 2.5f ? .15f : .5f);
  const V3 at = e.p + V3{out.x * std::cos(a) - out.z * std::sin(a), 0, out.x * std::sin(a) + out.z * std::cos(a)} * want;
  V3 go = dirTo(m.p, at) * (flat(m.p, at) > .3f ? 1.f : 0.f);
  if (botRound) {   // along the circle, and back onto it
    const float off = std::max(-1.f, std::min(1.f, gap - 3.4f));
    go = V3{-out.z - out.x * off, 0, out.x - out.z * off};
    next = -1;
  }
  // out of the way of what is coming, if it is seen in time
  if (e.st == S_WIND && e.mv >= 0 && e.m[e.mv].pow) {
    const RtMove& q = e.m[e.mv];
    if (!saw) { saw = true; late = fr01() < .25f + .65f * botSkill ? frr(.12f, .42f) * (1.4f - .8f * botSkill) : 9; }
    const V3 lane = dirTo(e.p, e.aim);
    const bool hit = q.style == AREA ? gap < 2.6f * roomy(m, e) : inLane(m.p, e.p, lane, 5.8f, .95f);
    if (hit && e.t > late) {
      const float s = (m.p.x - e.p.x) * lane.z - (m.p.z - e.p.z) * lane.x > 0 ? 1.f : -1.f;
      go = q.style == AREA ? out : V3{lane.z * s, 0, -lane.x * s};
      if (windOf(q, false) - e.t < .16f) in.dodge = true;
    }
  } else saw = false;
  // two ways of playing that must not be the best ones: standing and pressing everything, or only ever running away
  static const std::string habit = getenv("HD_HABIT") ? getenv("HD_HABIT") : "";
  if (habit == "stand") { go = {0, 0, 0}; in.dodge = false; if (next < 0 || gap > 5.5f) go = dirTo(m.p, e.p); }
  if (habit == "mash") { in.dodge = false; go = gap > want ? dirTo(m.p, e.p) : V3{0, 0, 0}; }
  if (habit == "away" && gap < 5.f) go = out;
  if (habit == "careful" && e.st == S_WIND && e.mv >= 0 && e.m[e.mv].pow) {   // sees every attack a quarter of a second after it begins, steps aside and hops, as well as a hand can time it
    static float at = 0;
    static int mv = -1;
    if (mv != e.mv || e.t < .02f) { mv = e.mv; at = .22f + frr(-.12f, .12f); }
    const RtMove& q = e.m[e.mv];
    const V3 lane = dirTo(e.p, e.aim);
    in.dodge = false;
    if (e.t > .25f && (q.style == AREA ? gap < 2.6f * roomy(m, e) : inLane(m.p, e.p, lane, 5.8f, .95f))) {
      const float s = (m.p.x - e.p.x) * lane.z - (m.p.z - e.p.z) * lane.x > 0 ? 1.f : -1.f;
      go = q.style == AREA ? out : V3{lane.z * s, 0, -lane.x * s};
      in.dodge = windOf(q, false) - e.t < at;
    }
  }
  if (habit == "round") {   // never dodges, only runs in a circle: that alone must not be enough
    const float off = std::max(-1.f, std::min(1.f, gap - 3.0f));
    go = V3{-out.z - out.x * off, 0, out.x - out.z * off};
    in.dodge = false;
  }
  sx += (go.x - sx) * .25f;
  sy += (go.z - sy) * .25f;
  in.mx = sx; in.my = sy;
  if (wait <= 0 && next >= 0 && m.st == S_IDLE && m.cd[next] <= 0) {
    const RtMove& q = m.m[next];
    const float r = q.style == MELEE ? tune.lunge + .35f * reach(m, e) : q.style == AREA ? 2.2f * roomy(m, e) : q.style == WAVE ? 4.f : 5.2f;
    if (gap < r) { in.move = next + 1; wait = frr(.25f, .8f) * (1.7f - 1.3f * botSkill); }
  }
  return in;
}
