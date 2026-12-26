// "Swap" in a real-time fight: everything stands still and the team is laid out to choose from (his word, 2026-12-25; before, the
// next one simply came). Included by realtime.h; the drawing is in chooseui.h.
// It works with a finger on a card, with the stick or the cross and the lower / right button of a gamepad, and with the keys of the
// same moves on a computer. The game behind goes on playing its music and nothing else.

struct Choose {
  bool on = false;
  float show = 0;             // how far it is on the screen
  float t = 0;                // seconds since it opened
  int at = 0, n = 0;          // the card that is marked, how many there are
  float no = 9;               // since when a card says that it cannot be chosen
  float held = 0;             // how long the stick has pointed the same way
  int way = -1;
  bool after = false;         // just closed: what closed it is still held and must not become a move
  bool shut = true, stickShut = true;   // what was held when it opened counts only after it was let go
  struct Card { int sp = 0, lv = 1, hp = 0, max = 1, t1 = 0, t2 = -1; u32 ill = 0; bool egg = false; std::string name; RtMon look; } card[6];
  float box[6][4] = {}, back[4] = {};   // where they were drawn, in parts of the picture: for fingers, and for which card lies where
  bool fresh = false;         // the pictures of the team have to be sent to the graphics chip
};
static Choose choose;
static bool choosing() { return choose.on; }
bool engineChoosing() { return choose.on; }
static void chooseForget() { choose = Choose(); }
static bool chooseCan(int i) { return i >= 0 && i < choose.n && i != rt.mi && able(PARTY + 100 * i); }

static void chooseOpen() {
  choose = Choose();
  choose.on = choose.fresh = true;
  choose.n = std::min<int>(6, r8(0x02024029));
  for (int i = 0; i < choose.n; i++) {
    const u32 m = PARTY + 100 * i;
    for (int k = 0; k < 60000 && !whole(m); k++) C->step(C);
    Choose::Card& c = choose.card[i];
    c.sp = dec(m, sub(m, 0)) & 0xffff;
    c.egg = (r8(m + 0x13) & 7) != 2;
    c.lv = r8(m + 0x54);
    c.hp = i == rt.mi ? (int)std::ceil(std::max(0.f, rt.me.hp)) : r16(m + 0x56);
    c.max = std::max<int>(1, r16(m + 0x58));
    c.ill = r32(m + 0x50);
    const u32 b = 0x08254784 + 28 * c.sp, pid = r32(m), owner = r32(m + 4);
    c.t1 = r8(b + 6);
    c.t2 = r8(b + 7) == c.t1 ? -1 : r8(b + 7);
    c.name = c.egg ? "Egg" : letterCase(gtext(0x08245EE0 + 11 * c.sp, 11));
    c.look.sp = c.egg ? 412 : c.sp;
    c.look.shiny = !c.egg && ((pid >> 16) ^ (pid & 0xffff) ^ (owner >> 16) ^ (owner & 0xffff)) < 8;
    if (c.sp == 201) c.look.form = letterOf(pid);
  }
  choose.at = std::max(0, nextAble(rt.mi));
  rtSE(5);
}
static void chooseClose() { choose.on = false; choose.after = true; rt.order = -1; }

// the next card in that direction, as they lie on the screen (0 up, 1 right, 2 down, 3 left)
static void chooseMove(int way) {
  const float* a = choose.box[choose.at];
  const float x = (a[0] + a[2]) / 2, y = (a[1] + a[3]) / 2;
  int best = -1;
  float least = 1e9f;
  for (int i = 0; i < choose.n; i++) {
    if (i == choose.at) continue;
    const float* b = choose.box[i];
    const float dx = (b[0] + b[2]) / 2 - x, dy = (b[1] + b[3]) / 2 - y;
    const float along = way == 0 ? -dy : way == 1 ? dx : way == 2 ? dy : -dx, across = std::fabs(way & 1 ? dy : dx);
    if (along < .02f || across > along * 3) continue;
    if (along + across * 2 < least) { least = along + across * 2; best = i; }
  }
  if (best >= 0) { choose.at = best; rtSE(5); }
}
static void chooseTake(int i);   // the exchange itself, in realtime.h
static void choosePress(int i) {
  choose.at = i;
  if (i == rt.mi) { rtSE(5); chooseClose(); return; }   // the one that fights already: it stays
  if (!chooseCan(i)) { choose.no = 0; rtSE(26); return; }
  chooseClose();
  chooseTake(i);
}
// One step while it is open. True: the fight stands still.
static bool chooseStep(float dt, RtInput& in) {
  choose.show = std::max(0.f, std::min(1.f, choose.show + (choose.on ? dt / .16f : -dt / .14f)));
  if (!choose.on) {
    if (choose.after && (in.move || in.back || in.run || in.dodge)) { in.move = 0; in.back = in.run = in.dodge = false; }
    else choose.after = false;
    return false;
  }
  choose.t += dt;
  choose.no += dt;
  const bool yes = in.move == 1 || in.go, no = in.move == 2 || in.back || in.run || in.no;
  const bool shut = choose.shut;
  choose.shut = shut ? yes || no || in.dodge : yes || no;
  if (in.pick > 0 && in.pick <= choose.n) { choosePress(in.pick - 1); return true; }
  if (in.no || (no && !shut)) { rtSE(5); chooseClose(); return true; }
  if (yes && !shut && choose.t > .12f) { choosePress(choose.at); return true; }
  const float far = std::max(std::fabs(in.mx), std::fabs(in.my));
  if (far < .35f) { choose.stickShut = false; choose.way = -1; return true; }
  if (choose.stickShut || far < .5f) return true;
  const int way = std::fabs(in.mx) > std::fabs(in.my) ? (in.mx > 0 ? 1 : 3) : in.my > 0 ? 2 : 0;
  if (way != choose.way) { choose.way = way; choose.held = 0; chooseMove(way); }
  else if ((choose.held += dt) > .38f) { choose.held -= .14f; chooseMove(way); }
  return true;
}
