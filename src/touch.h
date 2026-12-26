// A finger or the mouse on the game's own windows: lists, the team, the bag, the boxes, talk. Included by engine.cpp after modern.h.
// The original knows only its buttons and stays in charge: a tap is turned into the presses that lead there. After every press the
// screen is read again, and the last press, "A", only comes when the bar really stands on what was tapped. So a list that scrolls,
// a slow screen or a window that closes meanwhile can never choose the wrong thing.

enum { TK_A = 1, TK_B = 2, TK_SEL = 4, TK_START = 8, TK_RIGHT = 16, TK_LEFT = 32, TK_UP = 64, TK_DOWN = 128 };

static MWin touchWin[32];   // the windows as they are at this moment; those of modern.h are as last drawn
static MWin* touchRead(int i) { MWin& m = touchWin[i]; m.on = mdRead(i, m); return m.on ? &m : nullptr; }

// ---- the rows of a list ----
struct TouchRow { int y; std::string s; };
static std::vector<TouchRow> touchRows(const MWin& m) {
  std::vector<TouchRow> o;
  for (const Letter& l : m.L) {   // sorted by height, then from left to right
    if (l.ch == 0xEF) continue;
    if (o.empty() || l.y - o.back().y > 5) o.push_back({l.y, ""});
    o.back().s += letterText(l.ch);
  }
  return o;
}
static int touchRowAt(const std::vector<TouchRow>& R, float y) {   // the row nearest to a height inside the window
  int b = -1;
  float best = 13;   // under the last row there is nothing
  for (size_t i = 0; i < R.size(); i++) { const float d = std::fabs(R[i].y + 7 - y); if (d < best) { best = d; b = (int)i; } }
  return b;
}

// ---- what is being done: "next" says what to press now. 0: nothing yet, -1: finished ----
struct TouchJob {
  std::function<int()> next;
  std::function<u32()> sight;   // what changes when a press has arrived
  int age = 0, wait = 0, tries = 0;
  u32 key = 0, seen = 0;
  int hold = 0;
};
static TouchJob touchJob;
static bool touchBusy() { return (bool)touchJob.next; }
static void touchStart(std::function<int()> next, std::function<u32()> sight) { touchJob = TouchJob(); touchJob.next = next; touchJob.sight = sight; }
static void touchPress(u32 k, u32 then = 0) {   // one press, or two after each other
  auto n = std::make_shared<int>(0);
  touchStart([k, then, n]() -> int { const int i = (*n)++; return !i ? (int)k : then && i == 6 ? (int)then : then && i < 6 ? 0 : -1; }, [] { return 0u; });
}

// Added to the buttons of every step of the game. A real button takes over at once.
static u32 touchKeys(u32 keys) {
  TouchJob& j = touchJob;
  if (!j.next) return keys;
  if (keys || rt.on || ++j.age > 600) { j = TouchJob(); return keys; }
  if (j.hold > 0) { j.hold--; return j.key; }
  if (j.wait > 0) {   // let go; the next press comes as soon as this one can be seen, or after a while
    j.wait--;
    if (j.wait > 10 || (j.sight() == j.seen && j.wait > 0)) return 0;
    j.wait = 0;
  }
  j.seen = j.sight();
  auto next = j.next;   // it may end the job it belongs to
  const int k = next();
  if (k < 0) { j = TouchJob(); return 0; }
  if (!k) { if (++j.tries > 40) j = TouchJob(); return 0; }
  j.tries = 0;
  j.key = k;
  j.hold = 2;    // three steps down
  j.wait = 13;   // at least three up, so that the original sees them as two
  return k;
}

static u32 touchSight(int i) { MWin* m = touchRead(i); return m ? m->hash ^ (u32)(m->cur * 977 + m->x * 31 + m->y) : 1u; }

// The bar of list i goes to a row, then "A" (or nothing). Lists scroll under the bar, so the way is counted and the words are compared at the end.
static void touchList(int i, int row, bool choose) {
  MWin* m = touchRead(i);
  if (!m || m->cur < 0) return;
  const auto R = touchRows(*m);
  const int from = touchRowAt(R, m->cur + 7);
  if (row < 0 || from < 0) return;
  struct S { int left; std::string want; u32 before; int dead; bool moved; };
  auto s = std::make_shared<S>(S{row - from, R[row].s, 0, 0, false});
  touchStart([i, s, choose]() -> int {
    MWin* m = touchRead(i);
    if (!m || m->cur < 0) return -1;
    const u32 now = m->hash ^ (u32)(m->cur * 977);
    if (s->moved) {
      s->moved = false;
      if (now != s->before) { s->left += s->left > 0 ? -1 : 1; s->dead = 0; }
      else if (++s->dead > 3) return -1;   // the end of the list, or it does not listen
    }
    if (s->left) { s->before = now; s->moved = true; return s->left > 0 ? TK_DOWN : TK_UP; }
    const auto R = touchRows(*m);
    const int at = touchRowAt(R, m->cur + 7);
    if (!choose || at < 0 || R[at].s != s->want) return -1;
    if (s->dead == 99) return -1;
    s->dead = 99;
    return TK_A;
  }, [i] { return touchSight(i); });
}

// a cursor whose place is a number in the game's memory: "way" says what to press to come nearer, 0 when it is there
static void touchTo(u32 screen, std::function<u32()> place, std::function<int()> way, u32 last, int settle = 0) {   // settle: steps to wait before the last press, where the original is deaf while its cursor still glides
  auto n = std::make_shared<std::array<int, 3>>(std::array<int, 3>{0, 0, 0});
  touchStart([=]() -> int {
    if (r32(CB2) != screen || (*n)[1]) return -1;
    const int k = way();
    if (k > 0) { (*n)[2] = settle; return ++(*n)[0] > 40 ? -1 : k; }
    if (last && k == 0 && (*n)[2]-- > 0) return 0;
    (*n)[1] = 1;
    return last && k == 0 ? (int)last : -1;
  }, place);
}

// ---- screens with a cursor of their own ----
static bool touchParty(float x, float y) {
  int to = -1;
  if (y > 128 && x > 176) to = 7;   // "Cancel"
  for (int i = 0; i < 6; i++) if (MWin* m = touchRead(i)) if (!m->bg && r8(0x02024284 + 100 * i + 84) && x >= m->x - 12 && x < m->x + m->w && y >= m->y && y < m->y + m->h) to = i;
  if (to < 0) return false;
  const u32 at = 0x0203B0A9;
  touchTo(CB_PARTY, [at] { return (u32)r8(at); }, [at, to] { const int c = r8(at); return c == to ? 0 : to > c ? TK_DOWN : TK_UP; }, TK_A);
  return true;
}

static bool touchBox(float x, float y) {
  enum { INBOX, TEAM, TITLE, BUTTONS };
  const u32 at = 0x02039820;
  if (engineTestSays("DepositinwhichBOX")) {   // the plate with a box's name between two arrows
    const bool on = x > 112 && x < 208 && y > 58 && y < 116;
    touchPress(!on ? TK_B : x < 136 ? TK_LEFT : x > 184 ? TK_RIGHT : TK_A);
    return true;
  }
  int area = -1, pos = 0;
  u32 last = TK_A;
  if (y < 16 && x >= 82 && x < 150) area = BUTTONS, pos = 0;
  else if (y < 16 && x >= 168) area = BUTTONS, pos = 1;
  else if (r8(at) == TEAM || mdBoxOpen) {
    if (y >= 136 && x >= 132 && x < 172) area = TEAM, pos = 6;
    else if (x >= 84 && x < 126 && y >= 40 && y < 90) area = TEAM, pos = 0;
    else if (x >= 130 && x < 172 && y >= 8 && y < 132) area = TEAM, pos = 1 + std::min(4, (int)((y - 8) / 24.f));
    else return false;
  } else if (y < 42 && x >= 82) { area = TITLE; last = x < 98 ? TK_LEFT : x > 222 ? TK_RIGHT : TK_A; }
  else if (x >= 86 && y < 158) area = INBOX, pos = std::clamp((int)((x - 88) / 24), 0, 5) + 6 * std::clamp((int)((y - 36) / 24), 0, 4);
  else return false;
  touchTo(CB_BOX, [at] { return (u32)r16(at); }, [=]() -> int {
    const int a = r8(at), p = r8(at + 1);
    if (a == area && (p == pos || a == TITLE)) return 0;
    if (area == TEAM) return a != TEAM ? -1 : !p && pos < 6 ? TK_RIGHT : !pos ? TK_LEFT : pos > p ? TK_DOWN : TK_UP;
    if (a == TEAM) return -1;
    if (area == BUTTONS) return a == BUTTONS ? (pos > p ? TK_RIGHT : TK_LEFT) : a == TITLE ? TK_UP : TK_DOWN;
    if (area == TITLE) return a == BUTTONS ? TK_DOWN : TK_UP;
    if (a != INBOX) return TK_DOWN;
    return pos / 6 != p / 6 ? (pos / 6 > p / 6 ? TK_DOWN : TK_UP) : pos > p ? TK_RIGHT : TK_LEFT;
  }, last, 16);
  return true;
}

// the letters to write a name with: the frame around the chosen one is read from the picture (modern.h)
static bool touchName(float x, float y) {
  if (x >= 184 && y >= 72 && y < 156) { if (y >= 125) touchPress(TK_START, TK_A);   // the original first only goes to "OK"
    else touchPress(y < 102 ? TK_SEL : TK_B);
    return true; }
  if (y < 72 || y > 154 || x < 24 || x > 184) return false;
  const u32 screen = r32(CB2);
  touchTo(screen, [] { return (u32)(keyX0 * 256 + keyY0); }, [x, y]() -> int {
    if (keyX1 < 0) return -1;
    const float dx = x - (keyX0 + keyX1) / 2.f, dy = y - (keyY0 + keyY1) / 2.f;
    return std::fabs(dy) > 8 ? (dy > 0 ? TK_DOWN : TK_UP) : std::fabs(dx) > 7 ? (dx > 0 ? TK_RIGHT : TK_LEFT) : 0;
  }, TK_A);
  return true;
}

static bool touchOptions(float x, float y) {
  for (int i = 0; i < 8; i++) {
    MWin* m = touchRead(i);
    if (!m || m->h < 80 || !m->in(x, y, 4)) continue;
    const auto R = touchRows(*m);
    const int row = touchRowAt(R, y - m->y);
    if (row < 0) return false;
    const u32 at = 0x0200001E;
    touchTo(CB_OPT, [at] { return (u32)r16(at); }, [at, row] { const int c = r16(at); return c == row ? 0 : row > c ? TK_DOWN : TK_UP; },
            row + 1 == (int)R.size() ? TK_A : TK_RIGHT);
    return true;
  }
  return false;
}

// the moves of one creature: the first tap goes to a move and shows it, a second one on the same move chooses it
static bool touchMoves(float x, float y) {
  if (x < 124 || y < 18) return false;
  if (mdSays(0).find("MOVES") == std::string::npos) return false;
  bool pick = false;
  for (int i = 0; i < 8; i++) pick |= mdSays(i).find("PICK") != std::string::npos;
  if (!pick) { touchPress(TK_A); return true; }
  const int row = std::clamp((int)((y - 18) / 28), 0, 4);
  const u32 at = 0x0203B16D;
  touchTo(CB_SUM, [at] { return (u32)r8(at); }, [at, row] { const int c = r8(at); return c == row ? 0 : row > c ? TK_DOWN : TK_UP; }, r8(at) == row || row == 4 ? TK_A : 0);
  return true;
}

// the map of the country, also the one to fly with: the first tap goes to a place, a second one on it is "A"
static bool touchMap(float x, float y) {
  const u32 at = r32(0x020399E4);
  if (y < 18 || at >> 24 != 2) return false;
  const int cx = (int)std::floor((x - 32) / 8), cy = (int)std::floor((y - 32) / 8);
  if (cx >= 20 && cx <= 22 && cy >= 12) { touchPress(TK_B); return true; }   // the arrow that leads out
  if (cx < 0 || cx > 21 || cy < 0 || cy > 14) return false;
  const bool there = r16(at) == cx && r16(at + 2) == cy;
  touchTo(CB_MAP, [at] { return r32(at); }, [=]() -> int {
    const int dx = cx - r16(at), dy = cy - r16(at + 2);
    return dx ? (dx > 0 ? TK_RIGHT : TK_LEFT) : dy ? (dy > 0 ? TK_DOWN : TK_UP) : 0;
  }, there ? TK_A : 0);
  return true;
}

// the first list of all: the original keeps the chosen box light with one of the picture chip's windows
static bool touchTitle(float x, float y) {
  touchTo(CB2_MENU, [] { return (u32)io(0x44); }, [y]() -> int {
    const int top = io(0x44) >> 8, bottom = io(0x44) & 255;
    return y < top - 2 ? TK_UP : y > bottom + 2 ? TK_DOWN : 0;
  }, TK_A);
  return true;
}

// the original's own fight: two times two tiles, twice
static bool touchFight(float x, float y) {
  u32 seen = 0;
  for (int i = 0; i < 32; i++) if (touchRead(i)) seen |= 1u << i;
  const bool moves = seen & 0x78, acts = (seen & 4) && !moves;
  if (r8(0x02023E82 + 1) < 2) for (int i = 10; i < 32; i++) if (MWin* m = touchRead(i)) if (m->w < 60 && m->h >= 32 && m->y < 112) {   // yes or no
    if (!m->in(x, y)) return true;
    const int row = y - m->y >= 16;
    touchTo(r32(CB2), [] { return (u32)r8(0x02023E83); }, [row] { const int c = r8(0x02023E83); return c == row ? 0 : row > c ? TK_DOWN : TK_UP; }, TK_A);
    return true;
  }
  if (!moves && !acts) { touchPress(TK_A); return true; }
  const int turn = r8(0x02023BC8), who = !(turn & 1) && turn & 4 ? 2 : 0;
  const u32 at = (moves ? 0x02023FFC : 0x02023FF8) + who;
  const float x0 = moves ? 5 : 126, w = moves ? 85 : 55;
  if (y < 113 || x < x0 || x >= x0 + 2 * w) { if (moves && y < 113) touchPress(TK_B); return true; }
  const int to = (x >= x0 + w) + 2 * (y >= 136);
  if (moves && !r16(0x02023BE4 + 0x58 * who + 0x0C + 2 * to)) return true;
  touchTo(r32(CB2), [at] { return (u32)r8(at); }, [at, to]() -> int {
    const int d = (r8(at) & 3) ^ to;
    return d & 1 ? (to & 1 ? TK_RIGHT : TK_LEFT) : d & 2 ? (to & 2 ? TK_DOWN : TK_UP) : 0;
  }, TK_A);
  return true;
}

// The words beside the drawn buttons ("Cancel", "Page", "OK") can be pressed like the buttons they name.
static bool touchWords(const MWin& m, float x, float y) {
  if (m.h > 20 && m.w > 100) return false;
  for (const MRun& r : mdRuns(m)) {
    if (x < m.x + r.x - 12 || x > m.x + r.x1 + 6 || std::fabs(y - (m.y + r.y + 7)) > 12) continue;
    static const struct { const char* s; u32 k; } W[] = {{"Cancel", TK_B}, {"Back", TK_B}, {"Exit", TK_B}, {"Page", TK_RIGHT}, {"Detail", TK_A}, {"OK", TK_A}, {"Next", TK_A}, {"Switch", TK_A}, {"Check", TK_A}, {"Data", TK_A}};
    for (auto& w : W) if (r.s.find(w.s) != std::string::npos) { touchPress(w.k); return true; }
  }
  return false;
}

// ---- where things are ----
static float touchS = 0, touchX = 0, touchY = 0;   // the game's 240 x 160 dots on the surface, noted with every picture
static void touchArea(int W, int H, float cx, float cy, float hx, float hy) { touchS = hx * W / 240; touchX = (cx - hx + 1) * .5f * W; touchY = (1 - cy - hy) * .5f * H; }

// 0 nothing of the kind on the screen, 1 talk only (a tap anywhere goes on), 2 something to choose from, 3 a screen of its own
static int touchKind() {
  if (rt.on || !C || !touchS) return 0;
  if (r32(CB2) != CB2_WORLD) return 3;
  int k = 0;
  for (int i = 0; i < 32; i++) if (MWin* m = touchRead(i)) {
    if (m->L.empty() || (m->x < 40 && m->y < 24 && m->h <= 24)) continue;   // the sign with the name of the place
    k = std::max(k, m->cur >= 0 ? 2 : 1);
  }
  return k && wLocked() ? k : 0;
}

// the list that listens: the one that came last; of two that came together the smaller one
static bool touchQuiet(const MWin& m) {   // the original paints the arrow of a list that waits behind another window in grey
  for (const Letter& l : m.L) if (l.ch == 0xEF) return l.fg == 3 && l.sh == 2;
  return false;
}
static int touchActive() {
  int b = -1;
  for (int i = 0; i < 32; i++) {
    MWin* m = touchRead(i);
    if (!m || m->cur < 0 || touchQuiet(*m)) continue;
    if (b < 0) { b = i; continue; }
    const float d = mwin[i].born - mwin[b].born;
    if (d > .02f || (d > -.02f && m->w * m->h < touchWin[b].w * touchWin[b].h)) b = i;
  }
  return b;
}

// how many? The small window with "x01" between two arrows
static int touchHowMany() {
  for (int i = 0; i < 32; i++) if (MWin* m = touchRead(i)) if (m->cur < 0 && m->w < 130 && m->h <= 40 && m->L.size() >= 3 && m->L[0].ch == 0xB9 && m->L[1].ch >= 0xA1 && m->L[1].ch <= 0xAA) return i;
  return -1;
}

static bool touchTap(float x, float y) {
  const int kind = touchKind();
  if (!kind || touchBusy()) return kind > 0;
  const u32 cb = r32(CB2);
  if (cb == 0x08011101 && !taskRuns(0x08106BE8)) return touchFight(x, y);
  if (kind == 1) { touchPress(TK_A); return true; }
  const int many = touchHowMany(), i = touchActive();
  if (many >= 0) {
    MWin& m = touchWin[many];
    if (m.in(x, y, 14)) { const float q = (y - m.y) / m.h; touchPress(q < .3f ? TK_UP : q > .7f ? TK_DOWN : TK_A); }
    else touchPress(y > m.y - 14 ? TK_A : TK_B);
    return true;
  }
  if (i >= 0) {
    MWin& m = touchWin[i];
    if (m.in(x, y, 7)) { touchList(i, touchRowAt(touchRows(m), y - m.y), true); return true; }
    if (cb == CB2_WORLD) {   // beside a list on the map: away with it, if its last line says the same
      const auto R = touchRows(m);
      if (R.size() > 2) for (const char* e : {"EXIT", "CANCEL", "Cancel", "SEE YA", "QUIT"}) if (R.back().s.find(e) != std::string::npos) { touchPress(TK_B); break; }
      return true;
    }
  }
  if (cb != CB2_WORLD) {
    for (int k = 0; k < 32; k++) if (MWin* m = touchRead(k)) if (m->cur < 0 && m->in(x, y, 6) && touchWords(*m, x, y)) return true;
    if (i >= 0) {
      const MWin& m = touchWin[i];
      bool under = false;   // a small list over another window: beside it means "not now"
      for (int k = 0; k < 32; k++) if (k != i) if (MWin* o = touchRead(k)) under |= mwin[k].born < mwin[i].born - .02f && o->cur >= 0;
      if (under || cb == CB_PARTY) { touchPress(TK_B); return true; }
      if (x < m.x && y < 112) { touchPress(x < m.x * .45f ? TK_LEFT : TK_RIGHT); return true; }   // the bag beside its list: the pocket before or after
      return true;
    }
    if (cb == CB_PARTY) return touchParty(x, y), true;
    if (cb == CB_BOX) return touchBox(x, y), true;
    if (cb == CB_NAME) return touchName(x, y), true;
    if (cb == CB_OPT) return touchOptions(x, y), true;
    if (cb == CB2_MENU) return touchTitle(x, y);
    if (cb == CB_MAP) return touchMap(x, y), true;
    if (cb == CB_SUM) return touchMoves(x, y) || (x > 160 && y < 18 ? (touchPress(TK_RIGHT), true) : true);
  }
  touchPress(TK_A);
  return true;
}

// ---- fingers ----
static struct { bool on = false, dragged = false; float x0, y0, x, y; } touchNow;
// phase 0 down, 1 moved, 2 up, 3 taken away. x, y: surface pixels from the top left. True: the finger belongs to a window of the game.
static bool handTouch(int phase, float px, float py);
bool engineTouch(int phase, float px, float py) {
  if (handTouch(phase, px, py)) return true;
  if (!touchS) return false;
  const float x = (px - touchX) / touchS, y = (py - touchY) / touchS;
  auto& t = touchNow;
  if (phase == 0) { t.on = touchKind() > 0; t.dragged = false; t.x0 = t.x = x; t.y0 = t.y = y; return t.on; }
  if (!t.on) return false;
  if (phase == 3) { t.on = false; return true; }
  if (phase == 2) { t.on = false; if (!t.dragged) touchTap(t.x0, t.y0); return true; }
  if (touchBusy() || touchKind() < 2) return true;
  // lists follow the finger row by row; a finger across turns the page or the pocket, once for each stroke
  const u32 cb = r32(CB2);
  const float dx = x - t.x, dy = y - t.y;
  if (std::fabs(dy) > 13 && std::fabs(dy) > std::fabs(dx)) {
    t.dragged = true;
    t.y += dy > 0 ? 13 : -13;
    t.x = x;
    const bool page = cb == CB_SUM;
    if (page) t.on = false;
    if (touchHowMany() >= 0) touchPress(dy > 0 ? TK_DOWN : TK_UP);
    else touchPress(dy > 0 ? TK_UP : TK_DOWN);
  } else if (std::fabs(dx) > 30) {
    t.dragged = true;
    t.on = false;
    if (cb != CB2_WORLD) touchPress(dx < 0 ? TK_RIGHT : TK_LEFT);
  }
  return true;
}
int engineTouchKind() { return touchKind(); }
bool engineTouchCanBack() {   // not over the opening film and the title: there is nothing to go back to
  const u32 page = r32(CB2) >> 12;
  return touchKind() >= 2 && page != 0x80EC && page != 0x8078;
}
bool engineHandWheel(float x, float y, float up);
bool engineHandBack();
void engineWheel(float up, float x, float y) { if (engineHandWheel(x, y, up)) return; if (touchKind() > 1 && !touchBusy() && up) touchPress(up > 0 ? TK_UP : TK_DOWN); }
void engineTouchBack() { if (engineHandBack()) return; if (touchKind() > 0) touchPress(TK_B); }
void engineTestTouchArea(float o[3]) { o[0] = touchS; o[1] = touchX; o[2] = touchY; }
bool engineTestTouching() { return touchBusy(); }
// for the scenes: is this to be read in one of the windows? The bar stands on that row if the words begin with "*"
bool engineTestSays(const char* w) {
  const bool bar = *w == '*';
  if (bar) w++;
  for (int i = 0; i < 32; i++) if (MWin* m = touchRead(i)) for (auto& r : touchRows(*m)) if (r.s.find(w) != std::string::npos && (!bar || (m->cur >= 0 && std::abs(m->cur - r.y) < 5))) return true;
  return false;
}
