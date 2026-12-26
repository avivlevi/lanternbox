// Fights without a picture, played by the test players on both sides of the comparison (Mac only). Included by engine.cpp.
// Used by tools/balance.py:  HD_BALANCE="way,skill,kind,seed,fights"  prints one line for every fight.
//   way    0 = the trainer is moved (as before), 1 = the creature is moved, 2 = the original's rules, by turns, as the measure
//   skill  0..100: 0 a beginner, 50 an ordinary player, 100 a very good one
//   kind   wild | trainer | leader | special | pair (every kind against every kind, one each) | level (the other side 0, 5, 10 levels higher)
// Teams, levels and moves are read from the person's own game file. Nobody uses items, and everybody begins in full health.

struct BalMon { int sp, lv; std::vector<int> moves; };

static int balGrown(int sp, int lv) {   // what this creature has become by that level; stones and trades count from 32 on
  for (int guard = 0; guard < 3; guard++) {
    int to = 0;
    for (int i = 0; i < 5; i++) {
      const u32 a = 0x08259754 + 40 * sp + 8 * i;
      const int how = r16(a), at = r16(a + 2), next = r16(a + 4);
      if (!how || next < 1 || next > 151) continue;
      if ((how >= 4 && how <= 14 && how != 5 && how != 6 && how != 7) ? lv >= at : lv >= 32) { to = next; if (fr01() < .5f) break; }
    }
    if (!to) return sp;
    sp = to;
  }
  return sp;
}
static int balAny(int lv) {   // any of the first 151 a player may have, none of the birds and Mew's kind
  for (;;) {
    const int sp = 1 + rand() % 143;
    bool first = true;   // begin with the smallest shape, then let it grow
    for (int s = 1; s <= 151 && first; s++) for (int i = 0; i < 5; i++) if (r16(0x08259754 + 40 * s + 8 * i) && r16(0x08259754 + 40 * s + 8 * i + 4) == sp) first = false;
    if (first) return balGrown(sp, lv);
  }
}
// The moves a person would have kept: the three strongest of different kinds it has learned, and one that does something else
static std::vector<int> balMoves(int sp, int lv) {
  std::vector<RtMove> hurt, rest;
  const u32 l = r32(0x0825D7B4 + 4 * sp), b = 0x08254784 + 28 * sp;
  for (int i = 0; i < 40; i++) {
    const int e = r16(l + 2 * i);
    if (e == 0xffff || (e >> 9) > lv) break;
    const RtMove m = readMove(e & 511);
    (m.pow && m.eff != 7 ? hurt : rest).push_back(m);
  }
  auto worth = [&](const RtMove& m) { return playPower(m) * (m.type == r8(b + 6) || m.type == r8(b + 7) ? 1.5f : 1); };
  std::stable_sort(hurt.begin(), hurt.end(), [&](const RtMove& x, const RtMove& y) { return worth(x) > worth(y); });
  std::vector<int> out;
  std::set<int> kinds;
  for (auto& m : hurt) if (out.size() < 3 && kinds.insert(m.type).second) out.push_back(m.id);
  if (!rest.empty()) out.push_back(rest.back().id);
  for (auto& m : hurt) if (out.size() < 4 && std::find(out.begin(), out.end(), m.id) == out.end()) out.push_back(m.id);
  return out;
}
static BalMon balOurs(int lv) {
  static const int one = getenv("HD_ONEMON") ? atoi(getenv("HD_ONEMON")) : 0;   // look closely at a single creature
  static bool ours = false;
  ours = !ours;
  const int any = balAny(lv), sp = one && ours ? one : any; return {sp, lv, balMoves(sp, lv)}; }
static std::vector<BalMon> balTeam(int trainer) {
  const u32 t = 0x0823EAC8 + 40 * trainer;
  const int fl = r8(t), n = r8(t + 32);
  const u32 p = r32(t + 36);
  std::vector<BalMon> out;
  if (p >> 25 != 4 || n > 6) return out;
  for (int i = 0; i < n; i++) {
    const u32 a = p + (fl & 1 ? 16 : 8) * i;
    BalMon m{r16(a + 4), r8(a + 2), {}};
    if (fl & 1) for (int k = 0; k < 4; k++) { const int id = r16(a + (fl & 2 ? 8 : 6) + 2 * k); if (id) m.moves.push_back(id); }
    if (m.sp > 0 && m.sp < 412 && m.lv > 0 && m.lv <= 100) out.push_back(m);
  }
  return out;
}
struct BalWild { int sp, lo, hi; };
static std::vector<BalWild> balWilds() {
  std::vector<BalWild> out;
  for (u32 h = 0x083C9CB8; r8(h) != 0xff && out.size() < 5000; h += 20) {
    const u32 land = r32(h + 4);
    if (land >> 25 != 4) continue;
    const u32 list = r32(land + 4);
    for (int i = 0; i < 12; i++) out.push_back({r16(list + 4 * i + 2), r8(list + 4 * i), r8(list + 4 * i + 1)});
  }
  return out;
}

struct BalEnd { bool won; float time; int left; float hp; int fell; };

static BalEnd balPlay(bool self, float skill, const std::vector<BalMon>& us, const std::vector<BalMon>& them, int wits) {
  rtSelfWanted = self;
  botSkill = skill;
  rtBegin(false, us[0].sp, us[0].lv, us[0].moves, them[0].sp, them[0].lv, them[0].moves);
  rt.wits = wits;
  size_t a = 0, b = 0;
  float time = 0;
  rtBotOn = true;
  for (int n = 0; n < 60 * 420; n++) {
    rtPend.clear();
    rtSim(1 / 60.f);
    if (rt.phase == P_FIGHT) time += 1 / 60.f;
    static const int trace = getenv("HD_TRACE") ? atoi(getenv("HD_TRACE")) : 0;
    if (trace && n % trace == 0) printf("%5.1f ph %d hero %.1f,%.1f me %d %.0f/%d %.1f,%.1f st %d mv %d | foe %d %.0f/%d %.1f,%.1f st %d mv %d think %.1f stuck %.1f\n", n / 60.f, rt.phase, rt.hero.x, rt.hero.z, rt.me.sp, rt.me.hp, rt.me.maxhp, rt.me.p.x, rt.me.p.z, rt.me.st, rt.me.mv, rt.foe.sp, rt.foe.hp, rt.foe.maxhp, rt.foe.p.x, rt.foe.p.z, rt.foe.st, rt.foe.mv, rt.foe.think, rt.foe.stuck);
    if (rt.phase != P_WIN && rt.phase != P_LOSE) continue;
    const bool theirs = rt.phase == P_WIN;
    if (theirs ? ++b >= them.size() : ++a >= us.size()) return {theirs, time, (int)(us.size() - a), theirs ? rt.me.hp / rt.me.maxhp : 0, (int)b};
    // the next one steps in. Its place, and the wait of the one that stays, are as in a real trainer's fight
    if (theirs) {
      V3 p = rt.foe.p;
      findSpot(p);
      setMon(rt.foe, 42, 0, them[b].sp, them[b].lv, them[b].moves);
      rt.foe.p = p; rt.foe.st = S_ENTER; rt.foe.think = 1.4f;
      if (rt.me.st == S_FAINT) { rt.me.st = S_IDLE; rt.me.hp = 1; }
    } else {
      const V3 d = dirTo(rt.hero, rt.foe.p);
      setMon(rt.me, 40, 0, us[a].sp, us[a].lv, us[a].moves);
      rt.me.p = rt.hero + d * 1.25f; rt.me.st = S_ENTER;
      if (rt.foe.hp <= 0) { rt.foe.hp = 1; rt.foe.st = S_IDLE; }
    }
    for (int i = 0; i < 4; i++) { rt.me.cd[i] = std::max(0.f, rt.me.cd[i] - 2); rt.foe.cd[i] = std::max(0.f, rt.foe.cd[i] - 2); }
    rt.shots.clear();
    rt.phase = P_FIGHT; rt.t = 0; rt.won = false; rt.order = -1;
  }
  return {false, time, 0, 0, (int)b};
}

// ---------- the measure: the same teams by turns, with the original's damage ----------
static float balHit(const RtMon& a, const RtMove& m, const RtMon& d) {
  if (!m.pow || fr01() * 100 >= (m.acc ? m.acc : 100)) return 0;
  const bool phys = m.type < 9;
  const float power = m.eff == 29 ? m.pow * 3 : m.eff == 44 ? m.pow * 2 : m.pow == 1 ? 55 : m.pow, A = phys ? a.atk : a.spa, D = phys ? d.def : d.spd;
  const float eff = playEff(a, m, d);
  return ((2 * a.lv / 5.f + 2) * power * A / std::max(1.f, D) / 50 + 2) * (m.type == a.t1 || m.type == a.t2 ? 1.5f : 1) * eff *
         frr(.85f, 1) * (fr01() < 1 / 16.f ? 2 : 1);
}
static int balPick(const RtMon& a, const RtMon& d, float sure) {
  std::vector<int> ok;
  int best = -1;
  for (int i = 0; i < (int)a.m.size(); i++) if (a.m[i].pow) { ok.push_back(i); if (best < 0 || playWorth(a, a.m[i], d) > playWorth(a, a.m[best], d)) best = i; }
  return ok.empty() ? -1 : fr01() < sure ? best : ok[rand() % ok.size()];
}
static BalEnd balTurns(float skill, const std::vector<BalMon>& us, const std::vector<BalMon>& them, int wits) {
  size_t a = 0, b = 0;
  RtMon m, e;
  rt.self = true;   // Struggle for those that need it
  setMon(m, 40, 0, us[0].sp, us[0].lv, us[0].moves);
  setMon(e, 42, 0, them[0].sp, them[0].lv, them[0].moves);
  static const float best[3] = {.25f, .5f, .8f};
  int turns = 0;
  for (; turns < 400; turns++) {
    rtPend.clear();
    const int p = balPick(m, e, .3f + .7f * skill), q = balPick(e, m, best[wits]);
    const bool first = m.spe == e.spe ? fr01() < .5f : m.spe > e.spe;
    for (int k = 0; k < 2 && m.hp > 0 && e.hp > 0; k++) {
      if (first == !k) { if (p >= 0) e.hp -= balHit(m, m.m[p], e); }
      else if (q >= 0) m.hp -= balHit(e, e.m[q], m);
    }
    if (e.hp <= 0) { if (++b >= them.size()) return {true, (float)turns + 1, (int)(us.size() - a), m.hp / m.maxhp, (int)b}; setMon(e, 42, 0, them[b].sp, them[b].lv, them[b].moves); }
    if (m.hp <= 0) { if (++a >= us.size()) return {false, (float)turns + 1, 0, 0, (int)b}; setMon(m, 40, 0, us[a].sp, us[a].lv, us[a].moves); }
  }
  return {false, 400, 0, 0, (int)b};
}

int engineBalance(const char* what) {
  int way = 0, skill = 50, seed = 1, n = 10;
  char kind[20] = "wild";
  if (sscanf(what, "%d,%d,%19[a-z],%d,%d", &way, &skill, kind, &seed, &n) != 5) { puts("HD_BALANCE=way,skill,kind,seed,fights"); return 2; }
  rtMute = true;
  struct Tell { ~Tell() { static const char* S[6] = {"blow", "shot", "beam", "round", "wave", "self"}; for (int s : {1, 0}) for (int k = 0; k < 4; k++) printf("H %d %s tried %d hits %.1f\n", s, S[k], triedN[s][k], hitN[s][k]); } } tell;
  struct Mean { ~Mean() { for (int s : {1, 0}) printf("D %d damage taken off by moves %.0f\n", s, hitF[s]); } } mean;
  // Without the ground everything counts as wall: nobody could walk and every shot would burst at once
  int ground = 0;
  const V3 at = stoodAt();
  for (int y = -4; y <= 4; y++) for (int x = -5; x <= 5; x++) ground += !cellSolid((int)at.x + x, (int)at.z + y);
  printf("G %d of 99 squares around %.1f,%.1f are free, area %dx%d\n", ground, at.x, at.z, mapW, mapH);
  if (ground < 60) { puts("this state does not stand on open ground"); return 3; }
  const std::string k = kind;
  const auto wilds = balWilds();
  // Brock, Misty, Surge, Erika, Koga, Sabrina, Blaine, Giovanni; then the four and the champion
  static const int LEAD[13] = {414, 415, 416, 417, 418, 420, 419, 350, 410, 411, 412, 413, 438};
  for (int i = 0; i < n; i++) {
    srand(seed * 100003 + i * 17);   // the same teams for every way that is compared
    for (int z = 0; z < 8; z++) rand();   // neighbouring seeds begin with neighbouring numbers
    std::vector<BalMon> us, them;
    int wits = 0, id = 0;
    if (k == "wild") {
      const auto& w = wilds[rand() % wilds.size()];
      const int lv = w.lo + rand() % std::max(1, w.hi - w.lo + 1);
      them = {{w.sp, lv, {}}};
      us = {balOurs(lv)};
    } else if (k == "special") {   // the ones that stand on the map: Snorlax, the three birds, Mewtwo; met by four that are a little below them
      static const int S[5][2] = {{143, 30}, {144, 50}, {145, 50}, {146, 50}, {150, 70}};
      id = S[i % 5][0];
      wits = playSpecial;
      them = {{id, S[i % 5][1], {}}};
      for (int j = 0; j < 4; j++) us.push_back(balOurs(S[i % 5][1] - 4));
    } else if (k == "trainer" || k == "leader") {
      wits = k == "leader" ? 2 : 1;
      if (wits == 2) { id = i % 13; them = balTeam(LEAD[id]); }
      else while (them.empty()) { id = 1 + rand() % 742; const int cl = r8(0x0823EAC8 + 40 * id + 1); if (cl != 84 && cl != 87 && cl != 90 && !r8(0x0823EAC8 + 40 * id + 24)) them = balTeam(id); }
      if (them.empty()) continue;
      int top = 0;
      for (auto& m : them) top = std::max(top, m.lv);
      const int many = wits == 2 ? std::min(6, 3 + id / 3) : 3;   // a team as it usually is by then
      for (int j = 0; j < many; j++) us.push_back(balOurs(top - (wits == 2 ? 1 : 0)));
    } else {
      static const int LV[4] = {8, 20, 35, 50};
      const int lv = LV[i % 4], more = k == "level" ? (i / 4 % 5 - 2) * 4 : 0;
      us = {balOurs(lv)};
      { BalMon m = balOurs(lv); m.lv = std::max(2, lv + more); them = {m}; }
      wits = 1;
      id = more;
    }
    srand(seed * 7919 + i * 31 + way * 1000003 + skill);
    for (int z = 0; z < 8; z++) rand();
    const BalEnd e = way == 2 ? balTurns(skill / 100.f, us, them, wits) : balPlay(way == 1, skill / 100.f, us, them, wits);
    printf("B %d %d %s %d won %d time %.1f left %d hp %.2f fell %d us", way, skill, kind, id, e.won, e.time, e.left, e.hp, e.fell);
    for (auto& m : us) printf(" %d,%d", m.sp, m.lv);
    printf(" them");
    for (auto& m : them) printf(" %d,%d", m.sp, m.lv);
    puts("");
  }
  return 0;
}
