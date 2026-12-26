// "Play as your creature": in a real-time fight the stick moves the creature itself, not the trainer. Included by realtime.h.
// The usual way (his pick, 2026-12-24). engineRtSelf(false), the switch in the app's menu, or HD_SELF=0 give the older one: the stick moves the trainer.
//
// Every number here comes from the creature's own values in the running game: speed, attack, defence and health through its
// level, kinds through the game's own table, weight from the game's lists. Measured with tools/balance.py.

static bool rtSelfWanted = true;
static const int playSpecial = 1;   // how well a creature of which there is only one thinks: 0 as a wild one, 1 as a trainer's, 2 as a leader's
static float botSkill = .5f; void engineTestSkill(float s) { botSkill = s; }   // the test player: 0 a beginner, .5 an ordinary player, 1 a very good one

// ---------- what a creature's own numbers mean on the ground ----------

// Speed compared with an ordinary creature of the same level, so that level 5 and level 50 feel alike. 1 = ordinary.
static float quick(const RtMon& m) {
  const float ordinary = (2 * 65 + 15) * m.lv / 100.f + 5;
  return std::max(.45f, std::min(2.f, m.spe / ordinary));
}
// 0 = light as a bird (up to 10 kg), 1 = as heavy as Snorlax
static float heavy(const RtMon& m) { return cl01((std::log10(std::max(1.f, dexKilo(m.sp))) - 1) / 1.65f); }

struct PlayTune {   // all of it in one place, tools/balance.py tries other numbers with HD_TUNE="name=value,..."
  float run = 3.3f, runBy = .42f;        // squares a second, and how strongly speed counts
  float foeRun = .80f;                   // the other side walks a little slower than we do
  float restBy = .20f, foeRest = 1.f;  // how strongly speed shortens the wait between attacks
  float mine = .42f, theirs = .85f;      // how much of the game's own damage one hit does (there a fight has fewer hits)
  float level = 1.f;                     // whoever is higher in level hits harder still: dodging would hide the difference
  float trainers = 1.25f, leaders = 1.45f;   // what theirs grows by there
  float close = 1.15f;                   // a blow from close up is the greater risk, so it does more
  float hop = 2.0f, hopRest = 1.05f;     // the dodge: how far, and how long until the next
  float lunge = 2.3f;                    // how far a blow carries
  float lock = .65f, lockWits = .04f;    // for this part of its wind-up the other side still turns after us (trainers' and leaders' creatures longer still):
                                         // later = less time to step aside. It was .55 for all, and whoever watched was hit by 11 to 18 of 100 attacks
  float foeWind = 1.f;                   // how long its wind-up takes, against the times in windOf()
  float hopSafe = .36f;                  // for so long nothing can hit us while we hop
  float guess = 1.f;                     // how well it guesses where we will be
  float crowd = .55f;                    // what the part of a power above 60 still counts
};
static PlayTune tune = [] {
  PlayTune t;
  const std::map<std::string, float*> names = {
      {"run", &t.run}, {"runBy", &t.runBy}, {"foeRun", &t.foeRun}, {"restBy", &t.restBy}, {"foeRest", &t.foeRest},
      {"mine", &t.mine}, {"theirs", &t.theirs}, {"close", &t.close}, {"level", &t.level}, {"trainers", &t.trainers}, {"leaders", &t.leaders}, {"hop", &t.hop}, {"hopRest", &t.hopRest},
      {"lunge", &t.lunge}, {"crowd", &t.crowd}, {"lock", &t.lock}, {"lockWits", &t.lockWits}, {"foeWind", &t.foeWind}, {"hopSafe", &t.hopSafe}, {"guess", &t.guess}};
  std::string s = getenv("HD_TUNE") ? getenv("HD_TUNE") : "";
  while (!s.empty()) {
    const size_t end = std::min(s.find(','), s.size()), eq = s.find('=');
    const auto it = names.find(s.substr(0, eq));
    if (it != names.end()) *it->second = atof(s.c_str() + eq + 1);
    else printf("HD_TUNE: unknown %s\n", s.substr(0, end).c_str());
    s = end < s.size() ? s.substr(end + 1) : "";
  }
  return t;
}();

static float playPace(const RtMon& m, bool mine) { return tune.run * std::pow(quick(m), tune.runBy) * (mine ? 1 : tune.foeRun); }
static float playRest(const RtMon& m, bool mine) { return std::pow(quick(m), -tune.restBy) * (mine ? 1 : tune.foeRest); }
static float hopFar(const RtMon& m) { return tune.hop * std::pow(quick(m), .30f) * (1 - .30f * heavy(m)); }
static float hopRest(const RtMon& m) { return tune.hopRest * std::pow(quick(m), -.50f); }
// How much of the original's damage one hit does here
static float playShare(const RtMon& a, const RtMove& m, const RtMon& d, bool mine) {
  const float up = std::max(.6f, std::min(1.6f, std::pow(a.lv / (float)std::max(1, d.lv), tune.level)));
  const float side = mine ? tune.mine : tune.theirs * (rt.wits == 2 ? tune.leaders : rt.wits ? tune.trainers : 1);
  return side * up * (m.style == MELEE ? tune.close : 1);
}
// Heavy ones are not stopped by a small blow: from which part of its health on a hit interrupts it
static float standsFirm(const RtMon& m) { return .03f + .14f * heavy(m); }

// Moves whose power the game works out while fighting stand in its list with 1; without this they would do nothing here
static float playPower(const RtMove& m) {
  float p = m.pow;
  if (p == 1) {
    static const std::map<int, float> known = {{38, 95}, {40, 65}, {41, 60}, {87, 60}, {88, 60}, {89, 60}, {126, 70}, {130, 35}};
    const auto it = known.find(m.eff);
    p = it == known.end() ? 55 : it->second;
  }
  if (m.eff == 29) p *= 3;                    // hits two to five times
  if (m.eff == 44 || m.eff == 77) p *= 2;    // hits twice
  if (m.eff == 104) p *= 4;
  return p <= 60 ? p : 60 + (p - 60) * tune.crowd;
}

// ---------- over water, ledges, fences and rocks ----------
static bool flies(const RtMon& m) { return floats(m.sp) || ((m.t1 == 2 || m.t2 == 2) && m.sp != 84 && m.sp != 85); }
static bool inAir = false;   // the creature that is being moved now flies: inWay() asks
static bool flownOver(int x, int y) {
  static const std::set<int> low = {Area::WATER, Area::HEDGE, Area::POSTH, Area::POSTV, Area::RAILH, Area::RAILV,
                                    Area::LEDGE, Area::CARD, Area::LOWER, Area::MODEL, Area::THING};
  return inAir && x >= 0 && y >= 0 && x < mapW && y < mapH && low.count(cellKind(x, y)) > 0;
}

// ---------- when nothing works ----------
// In the original a creature that cannot hurt the other one struggles once its moves are used up. Here no move is ever used
// up, so two that cannot touch each other would fight for ever: whoever has no move that works at all hits weakly instead.
static float playEff(const RtMon& a, const RtMove& m, const RtMon& d) {
  const float eff = typeEff(m.type, d.t1) * typeEff(m.type, d.t2);
  if (eff > 0) return eff;
  for (auto& q : a.m) if (q.pow && typeEff(q.type, d.t1) * typeEff(q.type, d.t2) > 0) return 0;
  return .5f;
}
// One that knows no attack at all (Metapod, Ditto, a young Cubone) has the original's own Struggle at once: it hurts the other
// one a little and itself too. If four other moves are in the way it takes the place of the last.
static void playNeeds(RtMon& m) {
  for (auto& q : m.m) if (q.pow) return;
  RtMove q = readMove(165);
  q.cd = 3;
  if (m.m.size() < 4) m.m.push_back(q);
  else m.m[3] = q;
}
