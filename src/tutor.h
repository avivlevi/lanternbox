// The old man in the second town who shows how a creature is caught. The original has a fight of its own for it (kind 0x200), in which he stands on the old
// fight screen and does everything by himself. Here the same lesson is what the player will really do and see: the wild one appears on the road, the
// button "Bag" is pressed, the bag opens (the original's own, which he leafs through), and he throws the ball with the ceremony of every catch (catch.h).
// The original runs unseen behind it as in every fight, so what the story remembers afterwards is its own doing. HD_OLDMAN=1: as it was (for the checks).
// Included by realtime.h, before rtSim(). The catch itself asks thrower() for whoever throws.
static const float TU_SAYS = .9f, TU_PRESS = 2.7f, TU_BAG = 3.1f;   // seconds after the opening: he says what to look at, the button goes down, the bag
static const u32 TUTOR = 0x200;
static bool tutorOn() { static const bool old = getenv("HD_OLDMAN"); return !old; }

static V3 thrower() { return rt.tutor ? rt.man : rt.hero; }

// his own drawing from the game file, turned to the creature; walks: with one foot forward, as he throws
static void tutorPose(bool walks) {
  if (rt.manSpr < 0 || rt.manGfx < 0) return;
  const u32 info = folkInfo(rt.manGfx); if (!info || r16(info + 8) != 16 || r16(info + 10) != 32) return;
  const V3 d = dirTo(rt.man, rt.foe.p);
  const int face = std::fabs(d.x) > std::fabs(d.z) ? (d.x > 0 ? 3 : 2) : d.z > 0 ? 0 : 1;   // the original's order: down, up, left, right
  bool flip = false; const int f = folkFrame(info, (walks ? 4 : 0) + face, 0, flip);
  const u32 im = r32(r32(info + 0x1C) + 8 * f); if (im >> 25 != 4) return;
  u32 cols[16] = {0}; const u16 tag = r16(info + 2);
  for (int i = 0; i < 18; i++) if (r16(0x083A5158 + 8 * i + 4) == tag) for (int j = 1; j < 16; j++) cols[j] = bgr(r16(r32(0x083A5158 + 8 * i) + 2 * j));
  std::vector<u32> px(4096, 0);
  for (int y = 0; y < 32; y++) for (int x = 0; x < 16; x++) {
    const int v = r8(im + ((y >> 3) * 2 + (x >> 3)) * 32 + (y & 7) * 4 + ((x & 7) >> 1)) >> (4 * (x & 1)) & 15;
    if (v) px[y * 64 + (flip ? 15 - x : x)] = cols[v];
  }
  rtPend.push_back({rt.manSpr, px});
}

// right after rtBegin()
static void tutorEnter() {
  rt.tutor = true; rt.stay = false; rt.manSpr = rt.manGfx = -1; rt.man = rt.hero;
  float best = 3;
  for (const Spr& s : sprs) if (s.who > 0 && s.who < 16 && isPerson(s)) {   // he stands beside the hero
    const float d = flat(standsAt(s), rt.start); if (d >= best) continue;
    best = d; rt.man = standsAt(s); rt.manSpr = s.slot; rt.manGfx = r8(0x02036E38 + 0x24 * s.who + 5);
  }
  if (rt.walkIn) {                            // our own creature watches from beside the two, not in front of the old man or behind him
    const float gap = std::max(1.05f, .42f + (rt.me.bx[0].x1 - rt.me.bx[0].x0) * rt.me.full * .5f);
    const float side = rt.man.x > rt.hero.x ? 1 : -1;
    for (const V3& to : {rt.hero + V3{-side * gap, 0, .12f}, rt.man + V3{side * (gap + .3f), 0, .12f}, rt.hero + V3{-side * .5f, 0, 1.f}})
      if (!blocked(to, .22f, true)) { rt.me.aim = to; break; }
  }
  tutorPose(false);
}

// one sixtieth of a second while the creature stands there and nobody has thrown anything yet
static void tutorStep(float dt) {
  auto at = [&](float s) { return rt.t >= s && rt.t - dt < s; };
  if (at(TU_SAYS)) say("Watch closely. First, open the Bag.", 2.4f);
  if (at(TU_PRESS)) rtSE(5);
  if (rt.t >= TU_BAG) { rt.phase = P_BAG; rt.t = 0; }
}
static float tutorButton() { return rt.tutor && (rt.phase == P_INTRO || rt.phase == P_BAG) ? ease((rt.t + (rt.phase == P_BAG ? 9 : 0) - .5f) / .3f) : 0; }   // how much of the button "Bag" is seen
static float tutorPress() { return rt.phase == P_BAG ? 1 : ease((rt.t - TU_PRESS) / .12f); }
