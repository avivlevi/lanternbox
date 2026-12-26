// The menus made for a hand: the main menu, the bag and the team as one drawing of our own that follows the finger. Included by engine.cpp after touch.h.
// touch.h turns a tap into presses on the original's lists. Here there is no list of the original on the screen at all: its start menu lies open
// unseen, everything is read from its memory, and what is only an order (the team, the bag) is written there. Whatever is a rule of the game
// (does a potion work, what does it say) is done by the original itself, unseen and hurried, and we show what came of it. If it asks something
// we do not know, its own screen appears and can be used as always.
// A controller works on the same drawing: the mark appears with the first press and goes away with the first touch.

void engineTestGift(int item, int n);
namespace palm {
enum { ENTRY_DEX, ENTRY_TEAM, ENTRY_BAG, ENTRY_CARD, ENTRY_SAVE, ENTRY_OPTION, ENTRY_EXIT };
enum { START_AT = 0x020370F4, START_N = 0x020370F5, START_ORDER = 0x020370F6, BAG_STATE = 0x0203ACFC, CB_BAG = 0x08107EE1, CB_CASE = 0x08131D0D, USED_A = 0x0811C6FD, USED_B = 0x08124DE1, PARTY_AT = 0x0203B0A9 };
enum { CB_BUY = 0x0809ADE5, GOODS_AT = 0x02039938, STORE = 0x03005010 };
// MENU: the team and the bag. SHOP: what is sold there and the bag. PC: the team and a box. The others lie beside or over them
enum Page { MENU, SHOP, PC, MON, SAVING, HERO, OPTIONS, DEX, DEXMON, PCMON };
enum Where { WORLD, FIGHT, STORE_BUY, BOXES };   // over which of the original's screens we stand
enum Kind { NOTHING, OUTSIDE, GRAB, BACK, TILE, MON_CARD, ITEM_ROW, TAB, BUTTON, LIST, GOOD, DEX_ROW, CELL, FREE_SLOT, TURN, CHOICE };
enum Act { USE, GIVE, TOSS, TAKE, FIELD, LESS = 20, MORE, BUY, SELL, YES, CRY, APPSET, TAKE_BOX };

// what springs back: critically damped, so it never swings for long
struct Spring {
  float x = 0, v = 0;
  void to(float goal, float dt, float hard = 380, float soft = 34) { for (int i = 0; i < 2; i++) { v += ((goal - x) * hard - v * soft) * dt / 2; x += v * dt / 2; } }
  void set(float q) { x = q; v = 0; }
};

struct Pocket { const char* name; u32 off; int room, game; int sign; };
static const Pocket POCKETS[5] = {{"Items", 0x310, 42, 0, SG_BAG}, {"Balls", 0x430, 13, 2, SG_BALL}, {"TMs", 0x464, 58, 3, SG_CLAW}, {"Berries", 0x54C, 43, 4, SG_GRASS}, {"Key", 0x3B8, 30, 1, SG_HOME}};
struct Item { int id, n; };

struct Mon {
  int sp = 0, lv = 1, hp = 0, max = 1, t1 = 0, t2 = -1, held = 0, stat[5] = {}, mv[4] = {}, pp[4] = {};
  u32 ill = 0; float exp = 0; bool egg = false; std::string name, kind; RtMon look;
};

struct Box { float x, y, w, h; int kind, i; };

static struct State {
  int style = getenv("HD_HAND") ? atoi(getenv("HD_HAND")) : 0;   // 0: the original's own menus, as the checks use them; the phone and the computer switch these on
  Where where = WORLD; bool own = false;
  bool leftEdge = false;     // what is carried was away from the sides of the box since it was lifted
  int kept = 0, keptI = 0;   // what was marked before a page was opened over it
  bool coming = false;       // a screen of the original comes up that we are about to lie over
  bool on = false, wanted = false, shutting = false, shown = false;   // shown: the original's own screen is up, for something we leave to it
  int wait = 0, away = 0, there = 0;
  Page page = MENU; int mon = 0;
  Spring open, turn;         // how far it is up; from one page to the next
  Page last = MENU;
  float t = 0;
  // the team
  int n = 0; Mon m[6]; int order[6] = {0, 1, 2, 3, 4, 5}; Spring mx[6], my[6]; float life[6] = {}; bool placed = false;
  float glad[6] = {}, sad[6] = {};
  // the bag
  int pocket = 0; std::vector<Item> items[5]; Spring scroll[7], pager, fold; int openAt = -1, list = 0; float listH[7] = {1, 1, 1, 1, 1, 1, 1}, long_[7] = {}, rowTop = 0, pageW = 300;
  // the finger
  bool down = false, moved = false, byKeys = false; float x0 = 0, y0 = 0, x = 0, y = 0, lx = 0, ly = 0, vx = 0, vy = 0, held = 0, from = 0; Box hit{0, 0, 0, 0, NOTHING, 0};
  enum Drag { NONE, SCROLL, PAGES, SHEET, LIFT_MON, LIFT_ITEM, PEEL, LIFT_BOX, BOXES_TURN } drag = NONE;
  int lift = -1; Item cargo{0, 0}; Spring liftX, liftY, big; float gripX = 0, gripY = 0, homeX = 0, homeW = 0; /* where on its card a creature was taken, and where the card lay */ int over = -1; bool aim = false; int aimAct = USE;   // aim: a creature is to be chosen for the item
  Box mark{0, 0, 0, 0, NOTHING, 0};
  u32 keys = 0; float rep = 0;
  // the shop
  std::vector<int> goods; int good = -1, many = 1;
  // the boxes
  int boxNo = 0, cell = -1, boxHeld = 0; Spring boxer; float edge = 0; int carryBox = -1, again = 0;   // carryBox: out of which box comes what is being carried
  // the book of creatures
  std::vector<int> book; int leaf = -1, seenN = 0, ownN = 0; float leave = 0;
  std::string say; float sayT = 0, stay = 0;   // stay: the creatures remain at the edge until one has seen what came of it
  bool fresh = true, jump = false;   // jump: with a controller the mark goes on to the buttons of the line just opened
  float w = 0, h = 0;
} S;
static std::vector<Box> boxes;
static float hostK = 0;       // pixels for one point, told by the phone; 0: worked out from the picture

static float cam[4] = {0, 0, 0, 0};    // the camera's corner in points: left, above, right, below; all 0: none
static float safe[4] = {0, 0, 0, 0};   // points at the left, above, at the right and below that belong to the camera and the edge
static int ticks = 0;         // how often something was felt under the finger: the phone gives a small push for each
static void tick() { ticks++; rtSE(5); }
static bool on() { return S.on; }
static bool covers() { return S.on && !S.shown; }

// ---------- reading ----------
static std::string read(u32 a, int n) {   // the game's own letters; a new line is a space
  std::string o;
  for (int i = 0; i < n; i++) {
    const u8 c = r8(a + i); if (c == 0xFF) break;
    if (c >= 0xBB && c <= 0xEE) { o += c <= 0xD4 ? char('A' + c - 0xBB) : char('a' + c - 0xD5); continue; }
    switch (c) {
      case 0x1B: o += "\u00e9"; break; case 0xAB: o += '!'; break; case 0xB8: o += ','; break; case 0xBA: o += '/'; break; case 0xF0: o += ':'; break; case 0x5B: o += '%'; break;
      case 0x5C: o += '('; break; case 0x5D: o += ')'; break; case 0xFE: case 0xFA: case 0xFB: o += ' '; break; default: o += gtext(a + i, 1);
    }
  }
  return o;
}
static std::string itemName(int id) { return letterCase(read(0x083DB028 + 44 * id, 14)); }
static bool machine(int id) { return id >= 289 && id <= 346; }
static int machineMove(int id) { return r16(0x0845A5A4 + 2 * (id - 289)); }
static std::string moveName(int m) { return letterCase(gtext(0x08247094 + 13 * m, 13)); }
static bool canLearn(int sp, int id) { const int b = id - 289; return r8(0x08252BC8 + 8 * sp + b / 8) >> (b & 7) & 1; }
static bool suits(int mon, int id) { const Mon& c = S.m[mon]; return !c.egg && (!machine(id) || canLearn(c.sp, id)); }   // may this creature learn what the machine teaches
static u32 itemUse(int id) { return r32(0x083DB028 + 44 * id + 28); }
static std::string itemWords(int id) {
  const u32 a = r32(0x083DB028 + 44 * id + 20); if (a >> 24 != 8) return "";
  std::string s = read(a, 120); for (size_t i; (i = s.find("POK\u00e9")) != std::string::npos;) s.replace(i, 3, "Pok");   // the original shouts in the middle of a sentence
  for (size_t i; (i = s.find("Pok\u00e9MON")) != std::string::npos;) s.replace(i, 8, "Pok\u00e9mon");
  for (size_t i; (i = s.find("Pok\u00e9BALL")) != std::string::npos;) s.replace(i, 9, "Pok\u00e9 Ball");
  return s;
}
static u16 itemKey() { return (u16)r32(r32(0x0300500C) + 0xF20); }
static void readBag() {
  for (int p = 0; p < 5; p++) {
    S.items[p].clear();
    for (int i = 0; i < POCKETS[p].room; i++) { const u32 a = r32(SB1) + POCKETS[p].off + 4 * i; const int id = r16(a); if (!id) continue; S.items[p].push_back({id, (u16)(r16(a + 2) ^ itemKey())}); }
  }
}
static void writePocket(int p) {
  for (int i = 0; i < POCKETS[p].room; i++) {
    const u32 a = r32(SB1) + POCKETS[p].off + 4 * i; const bool is = i < (int)S.items[p].size();
    w16(a, is ? S.items[p][i].id : 0); w16(a + 2, (is ? S.items[p][i].n : 0) ^ itemKey());
  }
}
static void readTeam() {
  S.n = std::min<int>(6, r8(0x02024029));
  for (int i = 0; i < S.n; i++) {
    const u32 a = PARTY + 100 * i; Mon& c = S.m[i]; const Mon was = c; c = Mon();
    const u32 g = sub(a, 0), mv = sub(a, 1);
    c.sp = dec(a, g) & 0xffff; c.held = dec(a, g) >> 16; c.egg = (r8(a + 0x13) & 7) != 2;
    c.lv = r8(a + 0x54); c.hp = r16(a + 0x56); c.max = std::max<int>(1, r16(a + 0x58)); c.ill = r32(a + 0x50);
    for (int k = 0; k < 5; k++) c.stat[k] = r16(a + 0x5A + 2 * k);
    for (int k = 0; k < 4; k++) { c.mv[k] = dec(a, mv + 4 * (k / 2)) >> 16 * (k & 1) & 0xffff; c.pp[k] = dec(a, mv + 8) >> 8 * k & 255; }
    const u32 b = 0x08254784 + 28 * c.sp, pid = r32(a), owner = r32(a + 4), e = dec(a, g + 4);
    c.t1 = r8(b + 6); c.t2 = r8(b + 7) == c.t1 ? -1 : r8(b + 7);
    c.exp = c.lv >= 100 ? 1 : cl01((e - (float)expAt(c.sp, c.lv)) / std::max<float>(1, (float)expAt(c.sp, c.lv + 1) - expAt(c.sp, c.lv)));
    c.kind = letterCase(gtext(0x08245EE0 + 11 * c.sp, 11));
    c.name = c.egg ? "Egg" : letterCase(gtext(a + 8, 10));
    c.look.sp = c.egg ? 412 : c.sp; c.look.shiny = !c.egg && ((pid >> 16) ^ (pid & 0xffff) ^ (owner >> 16) ^ (owner & 0xffff)) < 8;
    if (c.sp == 201) c.look.form = letterOf(pid);
    if (was.sp != c.sp || was.look.shiny != c.look.shiny) S.fresh = true;
  }
}

// is the original's start menu lying open? Its lines are read from its window
static bool fading() { return r8(0x02037AB8 + 7) & 0x80; }
static bool menuThere() {
  if (r32(CB2) != CB2_WORLD || rt.on) return false;
  for (int i = 0; i < 32; i++) if (MWin* m = touchRead(i)) if (m->cur >= 0 && m->x > 100) {
    bool exit = false, option = false;
    for (auto& r : touchRows(*m)) { exit |= r.s.find("EXIT") != std::string::npos; option |= r.s.find("OPTION") != std::string::npos; }
    if (exit && option) return true;
  }
  return false;
}

// ---------- the original does something, unseen ----------
struct Errand {
  std::vector<std::function<int()>> steps;   // each says what to press: 0 nothing yet, -1 done, -2 something unknown: show the original
  size_t at = 0; int hold = 0, rest = 0, age = 0, all = 0; u32 key = 0;
  std::function<void(bool)> done; bool said = false;
  bool fast = false;   // also on the map, where people talk
  std::string words; u32 lair = 0;   // the screen of the case the errand went through
};
static Errand job;
static std::string bottom();
static bool busy() { return !job.steps.empty(); }
static void endJob(bool well) { auto f = job.done; job = Errand(); if (f) f(well); }
static void reveal() {
  if (getenv("HD_HANDDBG")) { printf("hand: gives up at step %d of %d, age %d, screen %x\n", (int)job.at, (int)job.steps.size(), job.age, r32(CB2)); for (int i = 0; i < 32; i++) if (MWin* m = touchRead(i)) { printf("  window %d at %d,%d %dx%d mark %d:", i, m->x, m->y, m->w, m->h, m->cur); for (auto& r : touchRows(*m)) printf(" [%s]", r.s.c_str()); puts(""); } }
  job = Errand(); S.shown = true; S.away = 0; }
static u32 errandKeys() {
  Errand& j = job;
  if (j.hold > 0) { j.hold--; return j.key; }
  if (j.rest > 0) { j.rest--; return 0; }
  if (++j.age > 900) { reveal(); return 0; }
  const int k = j.steps[j.at]();
  if (!busy()) return 0;
  static const bool tell = getenv("HD_HANDDBG"); if (tell && k) printf("hand: step %d, age %d, screen %x: %d  [%s]\n", (int)j.at, j.age, r32(CB2), k, bottom().c_str());
  if (k == -2) { reveal(); return 0; }
  if (k == -1) { j.age = 0; j.rest = 2; if (++j.at >= j.steps.size()) endJob(true); return 0; }
  if (k > 0) { j.key = k; j.hold = 2; j.rest = 6; }
  return k > 0 ? k : 0;
}
static std::function<int()> press(u32 k) { auto n = std::make_shared<int>(0); return [k, n]() -> int { return (*n)++ ? -1 : (int)k; }; }
static std::function<int()> entry(int what) {   // a line of the start menu
  auto n = std::make_shared<int>(0);
  return [what, n]() -> int {
    if (*n) return -1;
    if (!menuThere()) return 0;
    for (int i = 0; i < r8(START_N) && i < 9; i++) if (r8(START_ORDER + i) == what) { w8(START_AT, i); ++*n; return TK_A; }
    return -2;
  };
}
static std::function<int()> line(const char* word) {   // a line of the list that listens
  return [word, n = std::make_shared<int>(0)]() -> int {
    if (*n) return -1;
    const int i = touchActive(); if (i < 0) return 0;
    MWin& m = touchWin[i]; const auto R = touchRows(m); const int at = touchRowAt(R, m.cur + 7);
    for (int r = 0; r < (int)R.size(); r++) if (R[r].s.find(word) != std::string::npos) { if (at == r) { ++*n; return TK_A; } return at < r ? TK_DOWN : TK_UP; }
    return 0;
  };
}
static std::function<int()> screen(u32 cb) { return [cb]() -> int { return r32(CB2) == cb && !(r8(0x02037AB8 + 7) & 0x80) ? -1 : 0; }; }
static std::string plain(const std::string& w) { std::string o; for (char c : w) if (isalnum((unsigned char)c) && (unsigned char)c < 128) o += (char)toupper(c); return o; }
static std::function<int()> bagLine(int p, int i, int id) {   // the original's bag opens on this very item
  return [=]() -> int {
    if (r32(CB2) != CB_BAG) return 0;
    const int k = touchActive(); if (k < 0) return 0;
    MWin& m = touchWin[k]; const auto R = touchRows(m); const int at = touchRowAt(R, m.cur + 7);
    if (at < 0) return 0;
    const std::string want = plain(gtext(0x083DB028 + 44 * id, 14));
    return plain(R[at].s).compare(0, want.size(), want) == 0 ? -1 : job.age > 240 ? -2 : 0;
  };
}
static std::string bottom() {   // the words under the picture, without spaces
  std::string all;
  for (int i = 0; i < 32; i++) if (MWin* m = touchRead(i)) if (m->cur < 0 && m->y >= 100 && m->w > 90) for (auto& r : touchRows(*m)) all += r.s;
  return all;
}
static std::function<int()> until(std::function<bool()> yes) {   // A, once more if it was not heard, until something has come of it
  return [yes]() -> int { return yes() ? -1 : job.age % 24 == 1 ? TK_A : 0; };
}
static bool choice() { const int i = touchActive(); return i >= 0 && touchWin[i].w < 100; }   // the small list about one thing
static bool asked() { return bottom().find("Choose") == std::string::npos && bottom().find("which") == std::string::npos; }
static std::function<int()> pick(int mon) {
  return [mon]() -> int { if (r32(CB2) != CB_PARTY) return 0; const int c = r8(PARTY_AT); return c == mon ? -1 : c > mon ? TK_UP : TK_DOWN; };
}
// reads what the original says and goes on, until its start menu lies there again. A question is answered only when it is the one about
// changing what a creature holds; for all others (a new move, a new shape) the original's own screen appears
static std::function<int()> talkBack() {
  struct Heard { std::string last; int same = 0; }; auto h = std::make_shared<Heard>();
  return [h]() -> int {
    if (menuThere()) return -1;
    const u32 cb = r32(CB2); if (cb == CB2_WORLD) return job.age > 400 ? -2 : 0;   // coming back
    const std::string say = bottom(); if (say == h->last) h->same++; else { h->last = say; h->same = 0; }
    if (h->same < 10) return 0;
    if (cb != CB_PARTY && cb != CB_BAG && cb != job.lair && cb != USED_A && cb != USED_B) return h->same > 150 ? -2 : 0;
    const int k = touchActive();
    if (k >= 0 && cb != CB_BAG && cb != job.lair) {
      const auto R = touchRows(touchWin[k]);
      if (R.size() == 2 && R[0].s.find("YES") != std::string::npos && say.find("switch") == std::string::npos) return -2;
      h->same = 0; return R.size() == 2 ? TK_A : TK_B;
    }
    h->same = 0;
    const bool rests = say.empty() || say.find("Choose") != std::string::npos || say.find("which") != std::string::npos || cb == CB_BAG || cb == job.lair;
    if (!rests) job.words = say;
    return rests ? TK_B : TK_A;
  };
}

static void toast(const std::string& s) { S.say = s; S.sayT = 2.2f; }
static void intoBag(int p, int i) {
  const int g = POCKETS[p].game; if (g > 2) return;
  const int rows = 6, count = (int)S.items[p].size() + 1, top = std::max(0, std::min(i, count - rows));
  w16(BAG_STATE + 6, g); w16(BAG_STATE + 8 + 2 * g, i - top); w16(BAG_STATE + 14 + 2 * g, top);
}
// machines and berries lie in a case of their own, which is one of the special things: the way there
static bool caseSteps(int p, int id) {
  const int want = p == 2 ? 364 : 365; int at = -1; for (int i = 0; i < (int)S.items[4].size(); i++) if (S.items[4][i].id == want) at = i;
  if (at < 0) return false;
  const std::string name = plain(p == 2 ? gtext(0x08247094 + 13 * machineMove(id), 13) : gtext(0x083DB028 + 44 * id, 14));
  intoBag(4, at);
  job.steps = {entry(ENTRY_BAG), screen(CB_BAG), bagLine(4, at, want), until(choice), line("OPEN"),
    []() -> int { const u32 cb = r32(CB2); if (cb == CB_BAG || cb == CB2_WORLD || (r8(0x02037AB8 + 7) & 0x80) || touchActive() < 0) return 0; job.lair = cb; return -1; },
    [name, turn = std::make_shared<int>(TK_DOWN)]() -> int {   // the case remembers where one was: down to the end, and then up
      const int k = touchActive(); if (k < 0) return 0;
      MWin& m = touchWin[k]; const auto R = touchRows(m); const int at = touchRowAt(R, m.cur + 7); if (at < 0) return 0;
      for (int i = 0; i < (int)R.size(); i++) if (plain(R[i].s).find(name) != std::string::npos) return i == at ? -1 : i > at ? TK_DOWN : TK_UP;
      if (plain(R[at].s).find("CLOSE") == 0 || plain(R[at].s).find("CANCEL") == 0) *turn = TK_UP;
      return *turn;
    }, until(choice)};
  return true;
}
static void act(int what, int p, int i, int mon) {   // an item and a creature
  if (busy() || p < 0 || i < 0 || i >= (int)S.items[p].size()) return;
  const Item it = S.items[p][i];
  if (what == GIVE && p == 4) return;
  if (S.where != WORLD) return;
  if (S.m[mon].egg) { toast("An Egg cannot use this"); S.sad[mon] = 1; return; }
  if (what == USE && !itemUse(it.id) && !machine(it.id)) { S.sad[mon] = 1; toast("This is not for now"); return; }
  if (!suits(mon, it.id)) { S.sad[mon] = 1; toast(S.m[mon].name + " cannot learn " + moveName(machineMove(it.id))); rtSE(26); return; }
  S.stay = 1.3f;
  const Mon before = S.m[mon];
  if (p == 2 || p == 3) { if (!caseSteps(p, it.id)) return; }
  else { intoBag(p, i); job.steps = {entry(ENTRY_BAG), screen(CB_BAG), bagLine(p, i, it.id), until(choice)}; }
  job.steps.push_back(line(what == USE ? "USE" : "GIVE"));
  if (p == 2) job.steps.push_back([]() -> int { return r32(CB2) == CB_PARTY ? -1 : job.age % 24 == 1 ? TK_A : 0; });   // it tells what is inside and asks whether to teach it
  for (auto& q : {screen(CB_PARTY), pick(mon), until(asked), talkBack()}) job.steps.push_back(q);
  job.done = [=](bool) {
    readTeam(); readBag();
    const Mon& now = S.m[mon];
    int left = 0; for (auto& q : S.items[p]) if (q.id == it.id) left = q.n;
    bool learned = false; for (int k = 0; k < 4; k++) learned |= machine(it.id) && now.mv[k] == machineMove(it.id) && before.mv[k] != now.mv[k];
    const bool went = learned || left < it.n || now.held != before.held;
    if (went) S.glad[mon] = 1; else S.sad[mon] = 1;
    if (now.hp > before.hp) toast(now.name + "  +" + std::to_string(now.hp - before.hp) + " HP");
    else if (learned) toast(now.name + " learned " + moveName(machineMove(it.id)));
    else if (machine(it.id)) toast(now.name + " knows it already");
    else if (what == GIVE && now.held == it.id) toast(now.name + " holds " + itemName(it.id));
    else if (went) toast(now.name + ": " + itemName(it.id));
    else toast("No effect on " + now.name);
    rtSE(went ? 1 : 26);
    if (S.openAt >= (int)S.items[p].size() || (S.openAt >= 0 && S.items[p][S.openAt].id != it.id)) S.openAt = -1;
  };
}
static void useAlone(int p, int i) {   // the bicycle, the map, a spray: no creature is needed. What comes of it is the original's to show
  if (busy()) return;
  const Item it = S.items[p][i];
  if (p == 2 || p == 3) return;
  if (it.id == 364 || it.id == 365) { S.pocket = it.id == 364 ? 2 : 3; S.openAt = -1; tick(); return; }   // the cases are pockets here
  intoBag(p, i);
  job.steps = {entry(ENTRY_BAG), screen(CB_BAG), bagLine(p, i, it.id), until(choice), line("USE"), []() -> int { return job.age > 10 ? -2 : 0; }};
}
static void takeItem(int mon) {
  if (busy()) return;
  const std::string what = itemName(S.m[mon].held);
  job.steps = {entry(ENTRY_TEAM), screen(CB_PARTY), pick(mon), until(choice), line("ITEM"), line("TAKE"), talkBack()};
  job.done = [=](bool) { readTeam(); readBag(); if (!S.m[mon].held) { S.glad[mon] = 1; toast(what + " is back in the bag"); rtSE(1); } };
}
static const std::map<int, const char*>& fieldMoves() { static const std::map<int, const char*> f = {{15, "CUT"}, {19, "FLY"}, {57, "SURF"}, {70, "STRENGTH"}, {91, "DIG"}, {100, "TELEPORT"}, {135, "SOFT"}, {148, "FLASH"}, {208, "MILK"}, {230, "SWEET"}, {249, "ROCK"}, {127, "WATERFALL"}}; return f; }
static void fieldMove(int mon, int k) {
  auto f = fieldMoves().find(S.m[mon].mv[k]); if (busy() || f == fieldMoves().end()) return;
  job.steps = {entry(ENTRY_TEAM), screen(CB_PARTY), pick(mon), until(choice), line(f->second), []() -> int {
    if (r32(CB2) != CB_PARTY) return -2;
    const std::string say = bottom(); return job.age < 9 ? 0 : say.find("nothing") != std::string::npos || say.find("an't") != std::string::npos || say.find("annot") != std::string::npos || say.find("NewBADGE") != std::string::npos || say.find("newBADGE") != std::string::npos ? -1 : job.age > 12 ? -2 : 0; }, talkBack()};
  job.done = [=](bool) { S.sad[mon] = 1; toast(moveName(S.m[mon].mv[k]) + ": not here"); rtSE(26); };
}

static bool forMon(int id) { const u32 f = itemUse(id); return machine(id) || f == 0x080A16E1 || f == 0x080A1751 || (f && r8(0x083DB028 + 44 * id + 27) == 1); }   // opens the team

// ---------- in a fight: the bag is open already, and one thing can be used ----------
static u32 fightUse(int id) { return r32(0x083DB028 + 44 * id + 36) ? r32(0x083DB028 + 44 * id + 32) : 0; }   // 1: on a creature, 2: at once, 0: not in a fight
static std::function<int()> inBag() { return []() -> int { return r32(CB2) == CB_BAG && !fading() && touchActive() >= 0 ? -1 : 0; }; }
static std::function<int()> toPocket(int g) { return [g, n = std::make_shared<int>(0)]() -> int { if (*n > 0) { --*n; return 0; } const int now = r16(BAG_STATE + 6); if (now == g) return -1; *n = 14; return now < g ? TK_RIGHT : TK_LEFT; }; }
static std::function<int()> toLine(const std::string& name) {   // down to the end, and then up, until the bar stands on it
  return [name, turn = std::make_shared<int>(TK_DOWN)]() -> int {
    const int k = touchActive(); if (k < 0) return 0;
    MWin& m = touchWin[k]; const auto R = touchRows(m); const int at = touchRowAt(R, m.cur + 7); if (at < 0) return 0;
    for (int i = 0; i < (int)R.size(); i++) if (plain(R[i].s).find(name) != std::string::npos) return i == at ? -1 : i > at ? TK_DOWN : TK_UP;
    if (plain(R[at].s).find("CLOSE") == 0 || plain(R[at].s).find("CANCEL") == 0) *turn = TK_UP;
    return *turn;
  };
}
static std::function<int()> tillFight() {   // reads on until the fight is there again
  auto t = talkBack(); return [t]() -> int { const u32 cb = r32(CB2); if (cb != CB_BAG && cb != CB_PARTY && cb != job.lair && cb != USED_A && cb != USED_B && !fading()) return -1; return t(); };
}
static void inFight(int p, int i, int mon) {
  if (busy() || i < 0 || i >= (int)S.items[p].size()) return;
  const Item it = S.items[p][i]; const u32 how = fightUse(it.id);
  if (!how) { toast("Not in a fight"); rtSE(26); return; }
  const std::string name = plain(gtext(0x083DB028 + 44 * it.id, 14)), pouch = plain(gtext(0x083DB028 + 44 * 365, 14));
  job.steps = {inBag(), toPocket(p == 3 ? 1 : POCKETS[p].game), inBag(), toLine(p == 3 ? pouch : name), until(choice)};
  if (p == 3) {
    job.steps.push_back(line("OPEN"));
    job.steps.push_back([]() -> int { const u32 cb = r32(CB2); if (cb == CB_BAG || fading() || touchActive() < 0) return 0; job.lair = cb; return -1; });
    job.steps.push_back(toLine(name)); job.steps.push_back(until(choice));
  }
  job.steps.push_back(line("USE"));
  if (how == 1) for (auto& q : {screen(CB_PARTY), pick(mon), until(asked)}) job.steps.push_back(q);
  job.steps.push_back(tillFight()); job.fast = true;
  job.done = [](bool) { S.on = false; };
}

// ---------- the shop ----------
static int purse() { return (int)(r32(r32(SB1) + 0x290) ^ r32(r32(0x0300500C) + 0xF20)); }
static void pay(int by) { w32(r32(SB1) + 0x290, (u32)std::clamp(purse() + by, 0, 999999) ^ r32(r32(0x0300500C) + 0xF20)); }
static int price(int id) { return r16(0x083DB028 + 44 * id + 16); }
static int inTheBag(int id) { int n = 0; for (auto& p : S.items) for (auto& i : p) if (i.id == id) n += i.n; return n; }
static bool canSell(int p, int id) { return p != 4 && price(id) > 1 && !(id >= 339 && id <= 346); }
static int mostOf() {   // how many can be had, or given away
  if (S.good >= 0) { const int id = S.goods[S.good]; return std::max(1, std::min(price(id) ? purse() / price(id) : 99, std::min(99, 999 - inTheBag(id)))); }
  if (S.openAt >= 0 && S.openAt < (int)S.items[S.pocket].size()) return S.items[S.pocket][S.openAt].n;
  return 1;
}
static std::string coins(int n) { std::string s = std::to_string(n); if (n > 9999) s.insert(s.size() - 3, ","); return "\u20bd" + s; }
static void count(int by) { const int was = S.many, top = mostOf(); S.many = std::clamp(S.many + by, 1, top); if (was == S.many && !S.down) S.many = by > 0 ? 1 : top; if (was != S.many) tick(); }
static void buy() {
  const int id = S.goods[S.good], all = price(id) * S.many;
  if (all > purse()) { toast("Not enough money"); rtSE(26); return; }
  callGame(0x0809A084, id, S.many); if (!callRet) { toast("No more room in the bag"); rtSE(26); return; }
  pay(-all); readBag(); toast(itemName(id) + "  \u00d7 " + std::to_string(S.many)); rtSE(248); S.many = 1; S.fresh = true;
  for (int p = 0; p < 5; p++) for (auto& i : S.items[p]) if (i.id == id) S.pocket = p;
}
static void sell() {
  auto& L = S.items[S.pocket]; if (S.openAt < 0 || S.openAt >= (int)L.size()) return;
  const Item it = L[S.openAt]; if (!canSell(S.pocket, it.id)) return;
  const int n = std::min(S.many, it.n), all = price(it.id) / 2 * n;
  if ((L[S.openAt].n -= n) <= 0) { L.erase(L.begin() + S.openAt); S.openAt = -1; }
  writePocket(S.pocket); pay(all); toast("Sold for " + coins(all)); rtSE(248); S.many = 1;
}

// ---------- the boxes ----------
struct Mini { int sp = 0, lv = 0, held = 0; bool egg = false, shiny = false; int form = 0; };
static Mini stored[14][30];
static u32 cellAt(int b, int i) { return r32(STORE) + 4 + 80 * (30 * b + i); }
static Mini readMini(u32 a) {
  Mini m; const u32 g = sub(a, 0), pid = r32(a), owner = r32(a + 4); m.sp = dec(a, g) & 0xffff; if (!m.sp || !(r8(a + 0x13) & 2)) return Mini();
  m.held = dec(a, g) >> 16; m.egg = (r8(a + 0x13) & 7) != 2; const u32 e = dec(a, g + 4); m.lv = 1; while (m.lv < 100 && e >= expAt(m.sp, m.lv + 1)) m.lv++;
  m.shiny = !m.egg && ((pid >> 16) ^ (pid & 0xffff) ^ (owner >> 16) ^ (owner & 0xffff)) < 8; if (m.sp == 201) m.form = letterOf(pid); return m;
}
static void readBoxes() { for (int b = 0; b < 14; b++) for (int i = 0; i < 30; i++) stored[b][i] = readMini(cellAt(b, i)); }
static std::string boxName(int b) { return letterCase(read(r32(STORE) + 0x8344 + 9 * b, 9)); }
typedef std::array<u32, 25> Raw;
static Raw rawOf(int i) { Raw o; for (int k = 0; k < 25; k++) o[k] = r32(PARTY + 100 * i + 4 * k); return o; }
static void setRaw(int i, const Raw& o) { for (int k = 0; k < 25; k++) w32(PARTY + 100 * i + 4 * k, o[k]); }
static void rested(int i) {   // what goes into a box has all its power again, as in the original
  const u32 a = PARTY + 100 * i, buf = 0x02021D18, bonus = dec(a, sub(a, 0) + 8);
  for (int k = 0; k < 4; k++) { const int mv = S.m[i].mv[k]; if (!mv) continue; w32(buf, r8(0x08250C04 + 12 * mv + 4) * (5 + (bonus >> 2 * k & 3)) / 5); callGame(0x0804037C, a, 17 + k, buf); }
}
static bool stays(int without, bool comes) { if (comes) return true; for (int i = 0; i < S.n; i++) if (i != without && S.m[i].hp > 0 && !S.m[i].egg) return true; return false; }
static void store(int mon, int b, int c) {   // one of the team and a place in a box: they change places
  if (mon < 0 || mon >= S.n) return;
  const Mini there = stored[b][c]; const int held = S.m[mon].held;
  if (held >= 121 && held <= 132) { toast("Take its Mail first"); S.sad[mon] = 1; rtSE(26); return; }
  if (!stays(mon, there.sp && !there.egg)) { toast("Somebody has to stay with you"); S.sad[mon] = 1; rtSE(26); return; }
  rested(mon); const Raw in = rawOf(mon); u32 out[20]; for (int k = 0; k < 20; k++) out[k] = r32(cellAt(b, c) + 4 * k);
  for (int k = 0; k < 20; k++) w32(cellAt(b, c) + 4 * k, in[k]);
  if (there.sp) { Raw o{}; for (int k = 0; k < 20; k++) o[k] = out[k]; o[21] = 255u << 8; setRaw(mon, o); callGame(0x0803E47C, PARTY + 100 * mon); }
  else { for (int i = mon; i + 1 < S.n; i++) setRaw(i, rawOf(i + 1)); setRaw(S.n - 1, Raw{}); w8(0x02024029, S.n - 1); }
  stored[b][c] = readMini(cellAt(b, c)); readTeam(); for (int i = 0; i < 6; i++) { S.life[i] = S.m[i].hp; S.order[i] = i; } if (there.sp) S.glad[mon] = 1; S.fresh = true; S.placed = false; tick();
}
static void fetch(int b, int c, int mon) {   // out of a box, into the team: into a place, or behind the others
  if (!stored[b][c].sp) return;
  if (mon < S.n) { store(mon, b, c); return; }
  if (S.n >= 6) { toast("The team is full"); rtSE(26); return; }
  Raw o{}; for (int k = 0; k < 20; k++) o[k] = r32(cellAt(b, c) + 4 * k); o[21] = 255u << 8;
  setRaw(S.n, o); callGame(0x0803E47C, PARTY + 100 * S.n); w8(0x02024029, S.n + 1); for (int k = 0; k < 20; k++) w32(cellAt(b, c) + 4 * k, 0);
  stored[b][c] = Mini(); readTeam(); for (int i = 0; i < 6; i++) { S.life[i] = S.m[i].hp; S.order[i] = i; } S.glad[S.n - 1] = 1; S.fresh = true; S.placed = false; tick();
}
static void shift(int b, int c, int b2, int c2) {   // from one place to another, also into another box
  if (b == b2 && c == c2) return;
  for (int k = 0; k < 20; k++) { const u32 x = r32(cellAt(b, c) + 4 * k), y = r32(cellAt(b2, c2) + 4 * k); w32(cellAt(b, c) + 4 * k, y); w32(cellAt(b2, c2) + 4 * k, x); }
  std::swap(stored[b][c], stored[b2][c2]); tick();
}
static void turnBox(int by) { S.boxNo = (S.boxNo + by + 14) % 14; S.boxer.x -= by; w8(r32(STORE), S.boxNo); S.cell = -1; tick(); }
static void unhand(int b, int c) {   // what a creature in a box holds goes into the bag
  Mini& m = stored[b][c]; if (!m.held) return; const int id = m.held;
  callGame(0x0809A084, id, 1); if (!callRet) { toast("No more room in the bag"); rtSE(26); return; }
  const u32 buf = 0x02021D18; w32(buf, 0); callGame(0x0804037C, cellAt(b, c), 12, buf); m = readMini(cellAt(b, c)); readBag(); toast(itemName(id) + " is back in the bag"); rtSE(1);
}

// ---------- the book of creatures ----------
static int nationalOf(int sp) { return r16(0x08251FEE + 2 * (sp - 1)); }
static bool inBook(int n, bool own) { const u32 a = r32(0x0300500C) + (own ? 0x28 : 0x5C); return r8(a + (n - 1) / 8) >> ((n - 1) & 7) & 1; }
static void readBook() {
  S.book.clear(); S.seenN = S.ownN = 0; int last = 0;
  for (int n = 1; n <= 386; n++) if (inBook(n, false)) { last = n; S.seenN++; S.ownN += inBook(n, true); }
  for (int n = 1; n <= std::max(151, last); n++) if (n <= 151 || inBook(n, false)) S.book.push_back(n);
}
static std::string placesOf(int sp) {   // where it lives, by the original's own lists
  std::vector<std::string> o;
  for (u32 h = 0x083C9CB8; r8(h) != 0xff; h += 20) {
    bool here = false; static const int SLOT[4] = {12, 5, 5, 10};
    for (int k = 0; k < 4 && !here; k++) if (const u32 info = r32(h + 4 + 4 * k)) { const u32 L = r32(info + 4); for (int i = 0; i < SLOT[k]; i++) here |= r16(L + 4 * i + 2) == sp; }
    if (!here) continue;
    const u32 map = r32(r32(0x083526A8 + 4 * r8(h)) + 4 * r8(h + 1)); const int sec = r8(map + 0x14); if (sec < 0x58 || sec > 0xC4) continue;
    const std::string name = letterCase(read(r32(0x083F1CAC + 4 * (sec - 0x58)), 20)); if (std::find(o.begin(), o.end(), name) == o.end()) o.push_back(name);
  }
  std::string s; for (size_t i = 0; i < o.size() && i < 9; i++) s += (i ? ", " : "") + o[i]; if (o.size() > 9) s += " and more"; return s;
}

// ---------- pages ----------
static Page root() { return S.where == STORE_BUY ? SHOP : S.where == BOXES ? PC : MENU; }
static bool aside(int p) { return p == MON || p == SAVING || p == HERO || p == OPTIONS || p == PCMON; }   // takes the place of the bag, the team stays
static bool bagThere() { return S.page == MENU || S.page == SHOP; }
static void turnTo(Page p) {
  if (p == S.page) return; if (S.page == root()) { S.kept = S.mark.kind; S.keptI = S.mark.i; }
  S.last = S.page; S.page = p; S.turn.set(0); S.aim = false; S.mark.kind = NOTHING; if (p == root() && S.kept) { S.mark.kind = S.kept; S.mark.i = S.keptI; S.kept = 0; }   // back where one came from
  if (!aside(p) || !aside(S.last)) S.placed = S.placed && (aside(p) || aside(S.last)); }
static void openUp(Where where = WORLD) {
  const int style = S.style; const int pocket = S.pocket; const bool byKeys = S.byKeys; const u32 k = S.keys; S = State(); S.style = style; S.pocket = pocket; S.on = true; S.where = where; S.byKeys = byKeys; S.keys = k;
  S.open.set(0); S.turn.set(1); readTeam(); readBag(); S.page = S.last = root();
  if (where == FIGHT) { S.pocket = 0; for (int p : {1, 0}) for (auto& i : S.items[p]) if (fightUse(i.id)) S.pocket = p; }
  if (where == STORE_BUY) { const u32 a = r32(GOODS_AT); for (int i = 0; i < 40 && a && r16(a + 2 * i); i++) S.goods.push_back(r16(a + 2 * i)); }
  if (where == BOXES) { S.boxNo = std::min<int>(13, r8(r32(STORE))); readBoxes(); }
  S.pager.set((float)S.pocket); for (int i = 0; i < 6; i++) S.life[i] = S.m[i].hp;
}
static void shut() {
  if (S.shutting || busy()) return; S.shutting = true; tick();
  if (S.where == WORLD) { job.steps = {press(TK_B)}; job.done = [](bool) {}; return; }
  if (S.where == FIGHT) { job.steps = {[]() -> int { return r32(CB2) != CB_BAG ? -1 : job.age % 24 == 1 ? TK_B : 0; }}; job.done = [](bool) { S.on = false; }; return; }
  // out of the shop or the boxes, past the lists and the words about it, until one can walk again
  job.steps = {[]() -> int { if (r32(CB2) == CB2_WORLD && !wLocked() && !fading()) return -1; return job.age % 16 == 1 ? TK_B : 0; }}; job.fast = true;
  job.done = [](bool) {};
}
static void letGo() { S.lift = -1; S.drag = State::NONE; S.carryBox = -1; for (int i = 0; i < 6; i++) S.order[i] = i; }
static void back() {
  if (S.lift >= 0 || S.carryBox >= 0) { letGo(); return; }
  if (S.aim) { S.aim = false; return; }
  if (S.page != root()) { turnTo(S.page == DEXMON && S.w <= 560 ? DEX : root()); tick(); return; }
  if (S.byKeys && (S.openAt >= 0 || S.good >= 0)) {   // the line closes and the mark stays on it
    const int row = S.good >= 0 ? S.good : S.openAt, kind = S.good >= 0 ? GOOD : ITEM_ROW;
    S.mark = {0, 0, 0, 0, kind, row};
    for (auto& b : boxes) if (b.kind == kind && b.i == row) S.mark = b;
    S.openAt = S.good = -1; tick(); return;
  }
  shut();
}
static void commitTeam() {   // the order of the creatures as it lies on the screen
  bool same = true; for (int i = 0; i < S.n; i++) same &= S.order[i] == i;
  if (same) return;
  std::vector<u32> raw(25 * 6);
  for (int i = 0; i < S.n * 25; i++) raw[i] = r32(PARTY + 4 * i);
  Mon m[6]; float life[6], g[6]; Spring x[6], y[6];
  for (int i = 0; i < 6; i++) { m[i] = S.m[i]; life[i] = S.life[i]; g[i] = S.glad[i]; x[i] = S.mx[i]; y[i] = S.my[i]; }
  for (int i = 0; i < S.n; i++) { const int f = S.order[i]; for (int k = 0; k < 25; k++) w32(PARTY + 100 * i + 4 * k, raw[25 * f + k]); S.m[i] = m[f]; S.life[i] = life[f]; S.glad[i] = g[f]; S.mx[i] = x[f]; S.my[i] = y[f]; }
  for (int i = 0; i < 6; i++) S.order[i] = i;
  S.fresh = true; tick();
}
static void saveGame() {   // the original writes it, with all its questions answered: yes
  if (busy()) return;
  job.steps = {entry(ENTRY_SAVE), []() -> int { if (job.age > 40 && r32(CB2) == CB2_WORLD && !wLocked()) return -1; return job.age % 20 == 10 ? TK_A : 0; }}; job.fast = true;
  job.done = [](bool) { toast("The game is saved"); rtSE(1); S.leave = 1.3f; };
}
static bool wantsSettings = false;
struct Choice { const char* name; std::vector<const char*> is; int at, shift, bits; };
static const std::vector<Choice>& choices() { static const std::vector<Choice> c = {{"Text", {"Slow", "Normal", "Fast"}, 0x14, 0, 3}, {"Attack effects", {"On", "Off"}, 0x15, 2, 1}, {"After a win", {"Ask to swap", "Go on"}, 0x15, 1, 1}, {"Sound", {"Mono", "Stereo"}, 0x15, 0, 1}, {"L and R", {"Help", "L, R", "L = A"}, 0x13, 0, 8}}; return c; }
static int chosen(int i) { const Choice& c = choices()[i]; return r8(r32(0x0300500C) + c.at) >> c.shift & ((1 << c.bits) - 1); }
static void choose(int i, int v) { const Choice& c = choices()[i]; const u32 a = r32(0x0300500C) + c.at; const int m = ((1 << c.bits) - 1) << c.shift; w8(a, (r8(a) & ~m) | v << c.shift); }

static void press_(const Box& b) {   // a tap, or the lower button on the mark
  if (busy() || S.leave > 0) return;
  switch (b.kind) {
    case OUTSIDE: S.aim ? (void)(S.aim = false) : shut(); break;
    case BACK: back(); break;
    case TAB: S.pocket = b.i; S.openAt = -1; S.aim = false; tick(); break;
    case TILE:
      tick();
      if (b.i == ENTRY_DEX) { readBook(); turnTo(DEX); if (S.w > 560 && S.leaf < 0) for (int n : S.book) if (S.leaf < 0 && inBook(n, false)) S.leaf = n; }
      else if (b.i == ENTRY_SAVE) S.page == SAVING ? back() : turnTo(SAVING);
      else if (b.i == ENTRY_CARD) { readBook(); S.page == HERO ? back() : turnTo(HERO); }
      else if (b.i == ENTRY_OPTION) S.page == OPTIONS ? back() : turnTo(OPTIONS);
      else job.steps = {entry(b.i), []() -> int { return job.age > 6 ? -2 : 0; }};
      break;
    case MON_CARD:
      if (S.aim) { S.aim = false; if (S.where == FIGHT) inFight(S.pocket, S.openAt, b.i); else act(S.aimAct, S.pocket, S.openAt, b.i); break; }
      tick(); if (S.m[b.i].egg) { S.sad[b.i] = .4f; break; }
      if (S.page == MON && S.mon == b.i) back(); else { S.mon = b.i; if (S.page != MON) turnTo(MON); }
      break;
    case ITEM_ROW: S.aim = false; S.good = -1; S.many = 1; S.openAt = S.openAt == b.i ? -1 : b.i; S.fold.set(0); S.jump = S.byKeys && S.openAt >= 0; tick(); break;
    case GOOD: S.openAt = -1; S.many = 1; S.good = S.good == b.i ? -1 : b.i; S.fold.set(0); S.jump = S.byKeys && S.good >= 0; tick(); break;
    case DEX_ROW: if (!inBook(b.i, false)) { rtSE(26); break; } S.leaf = b.i; tick(); if (S.w <= 560) turnTo(DEXMON); break;
    case CELL: if (stored[S.boxNo][b.i].sp && !stored[S.boxNo][b.i].egg) { S.cell = b.i; tick(); turnTo(PCMON); } break;
    case TURN: turnBox(b.i ? 1 : -1); break;
    case CHOICE: choose(b.i / 8, b.i % 8); tick(); break;
    case BUTTON:
      if (b.i == USE) {
        const int id = S.items[S.pocket][S.openAt].id;
        if (S.where == FIGHT) { if (fightUse(id) == 1) { S.aim = true; S.aimAct = USE; tick(); } else inFight(S.pocket, S.openAt, 0); }
        else if (forMon(id)) { S.aim = true; S.aimAct = USE; tick(); } else useAlone(S.pocket, S.openAt);
      }
      else if (b.i == GIVE) { S.aim = true; S.aimAct = GIVE; tick(); }
      else if (b.i == TOSS) { auto& L = S.items[S.pocket]; if (S.openAt < (int)L.size()) { if (--L[S.openAt].n <= 0) { L.erase(L.begin() + S.openAt); S.openAt = -1; } writePocket(S.pocket); tick(); } }
      else if (b.i == TAKE) takeItem(S.mon);
      else if (b.i == LESS || b.i == MORE) count(b.i == MORE ? 1 : -1);
      else if (b.i == BUY) buy(); else if (b.i == SELL) sell();
      else if (b.i == YES) saveGame();
      else if (b.i == CRY) { for (int sp = 1; sp < 412; sp++) if (nationalOf(sp) == S.leaf && !rtMute) { callGame(0x08071E3C, sp, (u32)0, 110); break; } }
      else if (b.i == APPSET) { tick(); wantsSettings = true; }
      else if (b.i == TAKE_BOX) unhand(S.boxNo, S.cell);
      else if (b.i >= FIELD && b.i < FIELD + 4) fieldMove(S.mon, b.i - FIELD);
      break;
  }
}

// ---------- the finger ----------
static const Box* at(float x, float y, float reach = 0) {
  for (auto b = boxes.rbegin(); b != boxes.rend(); ++b) if (x >= b->x - reach && y >= b->y - reach && x < b->x + b->w + reach && y < b->y + b->h + reach) return &*b;
  return nullptr;
}
static float most(int p) { return std::max(0.f, S.long_[p] - S.listH[p]); }
static int listAt(float x, float y) { for (auto b = boxes.rbegin(); b != boxes.rend(); ++b) if (b->kind == LIST && x >= b->x && y >= b->y && x < b->x + b->w && y < b->y + b->h) return b->i; return -1; }
static void liftItem(int i) {
  S.drag = State::LIFT_ITEM; S.lift = i; S.cargo = S.items[S.pocket][i]; S.openAt = -1; S.big.set(0); S.over = -1; S.liftX.set(S.x); S.liftY.set(S.y); tick();
}
static void liftCell(int c) { S.drag = State::LIFT_BOX; S.carryBox = S.boxNo; S.lift = -1; S.cell = c; S.big.set(0); S.liftX.set(S.x); S.liftY.set(S.y); tick(); }
static bool grabsMore(const Box& b) { return b.kind == BUTTON && (b.i == LESS || b.i == MORE); }
static void touch(int phase, float px, float py) {
  const float x = px / ui.k, y = py / ui.k;
  if (S.byKeys && (S.lift >= 0 || S.carryBox >= 0)) letGo();
  S.mark.kind = NOTHING; S.byKeys = false;
  if (phase == 0) {
    S.down = true; S.moved = false; S.held = 0; S.x0 = S.x = S.lx = x; S.y0 = S.y = S.ly = y; S.vx = S.vy = 0; S.drag = State::NONE; S.again = 0;
    const Box* b = at(x, y); S.hit = b ? *b : Box{0, 0, 0, 0, NOTHING, 0};
    S.list = listAt(x, y);
    if (S.list >= 0) { S.from = S.scroll[S.list].x; if (std::fabs(S.scroll[S.list].v) > 40) { S.scroll[S.list].v = 0; S.moved = true; } }   // a finger on a running list only stops it
    return;
  }
  if (!S.down) return;
  S.x = x; S.y = y;
  const float dx = x - S.x0, dy = y - S.y0;
  if (phase == 1) {
    if (S.drag == State::NONE && std::hypot(dx, dy) > 9 && !busy() && !(S.leave > 0)) {
      S.moved = true;
      const int k = S.hit.kind; const bool up = std::fabs(dy) > std::fabs(dx), right = dx > 1.4f * std::fabs(dy), wide = S.w > 560;
      if (right && !S.aim && ((aside(S.page) && k != MON_CARD && (!wide || x > S.w * .47f)) || (!wide && (S.page == DEXMON || S.page == DEX)))) {   // the page comes away with the finger, as everywhere on the phone
        S.drag = State::PEEL; S.x0 = x; turnTo(S.page == DEXMON ? DEX : root()); return;
      }
      if (k == MON_CARD && !S.aim && S.where != FIGHT) { S.drag = State::LIFT_MON; S.lift = S.hit.i; S.big.set(0); S.liftX.set(S.mx[S.lift].x); S.liftY.set(S.my[S.lift].x); S.homeX = S.mx[S.lift].x; S.homeW = S.hit.w; S.gripX = S.x - S.homeX; S.gripY = S.y - S.my[S.lift].x; tick(); }
      else if (k == CELL && stored[S.boxNo][S.hit.i].sp && (up || S.held > .16f)) liftCell(S.hit.i);
      else if (k == CELL || k == TURN) { S.drag = State::BOXES_TURN; S.x0 = x; }
      else if (S.list >= 0) { S.drag = up || S.list > 4 ? State::SCROLL : State::PAGES; S.x0 = x; S.y0 = y; S.from = up || S.list > 4 ? S.scroll[S.list].x : S.pager.x; }
      else if (k == TAB) { S.drag = State::PAGES; S.x0 = x; S.from = S.pager.x; }
      else if (k == OUTSIDE || k == GRAB || k == TILE) S.drag = State::SHEET;
    }
    return;
  }
  // let go, or taken away
  S.down = false;
  const auto drag = S.drag; S.drag = State::NONE;
  if (drag == State::PEEL) { if (phase == 2 && (S.turn.x > .4f || S.vx > 450)) { S.turn.v = S.vx / S.pageW; tick(); } else { std::swap(S.page, S.last); S.turn.set(1 - S.turn.x); } return; }
  if (drag == State::SCROLL) { S.scroll[S.list].v = -S.vy; return; }
  if (drag == State::PAGES) { const float go = S.pager.x - S.vx / S.pageW * .18f; const int to = std::clamp((int)std::lround(std::clamp(go, S.pocket - 1.f, S.pocket + 1.f)), 0, 4); if (to != S.pocket) { S.pocket = to; S.openAt = -1; tick(); } S.pager.v = -S.vx / S.pageW; return; }
  if (drag == State::BOXES_TURN) { const float go = dx + S.vx * .18f; S.boxer.x = -dx / S.pageW; if (phase == 2 && std::fabs(go) > S.pageW * .3f) turnBox(go < 0 ? 1 : -1); return; }
  if (drag == State::SHEET) { if (phase == 2 && (dy > 130 || S.vy > 700)) shut(); return; }
  if (drag == State::LIFT_BOX) {
    const int from = S.carryBox, c = S.cell; S.carryBox = S.cell = -1; if (phase != 2) return;
    const Box* b = at(x, y); if (!b) return;
    if (b->kind == CELL) shift(from, c, S.boxNo, b->i); else if (b->kind == MON_CARD) fetch(from, c, b->i); else if (b->kind == FREE_SLOT) fetch(from, c, 6);
    return;
  }
  if (drag == State::LIFT_MON) {
    const int m = S.lift; S.lift = -1; const Box* b = phase == 2 && S.page == PC ? at(x, y) : nullptr;
    if (b && b->kind == CELL) { for (int i = 0; i < 6; i++) S.order[i] = i; store(m, S.boxNo, b->i); }
    else if (phase == 2) commitTeam(); else for (int i = 0; i < 6; i++) S.order[i] = i;
    return;
  }
  if (drag == State::LIFT_ITEM) {
    const int i = S.lift; S.lift = -1;
    if (phase != 2) return;
    if (S.over >= 0) act(forMon(S.cargo.id) ? USE : GIVE, S.pocket, i, S.over);
    else if (const Box* b = at(x, y)) if (b->kind == ITEM_ROW && b->i != i) { auto& L = S.items[S.pocket]; const Item it = L[i]; L.erase(L.begin() + i); L.insert(L.begin() + std::min<int>(b->i, L.size()), it); writePocket(S.pocket); tick(); }
    return;
  }
  if (phase == 2 && !S.moved && !S.again) press_(S.hit);
}

// ---------- the controller ----------
static bool canMark(const Box& b) { return b.kind != NOTHING && b.kind != OUTSIDE && b.kind != GRAB && b.kind != LIST && b.kind != TAB && b.kind != TURN; }
static bool carrying() { return S.lift >= 0 || S.carryBox >= 0; }
static bool mayGo(const Box& b) { return canMark(b) && (S.aim ? b.kind == MON_CARD : !carrying() || b.kind == MON_CARD || b.kind == CELL || b.kind == FREE_SLOT); }
static void markFirst() {
  const int first = aside(S.page) ? BUTTON : S.page == DEX || S.page == DEXMON ? DEX_ROW : S.page == SHOP ? GOOD : S.where == FIGHT && !S.aim ? ITEM_ROW : NOTHING;
  if (first) for (auto& b : boxes) if (mayGo(b) && b.kind == first && (first != DEX_ROW || b.i == S.leaf)) { S.mark = b; return; }
  if (first) for (auto& b : boxes) if (mayGo(b) && b.kind == first) { S.mark = b; return; }
  for (auto& b : boxes) if (mayGo(b) && b.kind != BACK) { S.mark = b; return; }
}
static void markFollows() {   // after every picture: with a controller something is always marked
  if (!S.byKeys || S.shutting || S.lift >= 0) return;
  if (S.jump) { for (int want : {USE, GIVE, BUY, SELL}) for (auto& b : boxes) if (S.jump && b.kind == BUTTON && b.i == want) { S.mark = b; S.jump = false; } if (S.openAt < 0 && S.good < 0) S.jump = false; }
  bool there = false; for (auto& b : boxes) there |= b.kind == S.mark.kind && b.i == S.mark.i;
  if (S.aim ? S.mark.kind != MON_CARD : S.mark.kind == NOTHING || (!there && S.mark.kind != ITEM_ROW && S.mark.kind != GOOD && S.mark.kind != DEX_ROW)) {
    const int row = S.good >= 0 ? S.good : S.openAt, kind = S.good >= 0 ? GOOD : ITEM_ROW;
    if (!S.aim && bagThere() && row >= 0) { S.mark = {0, 0, 0, 0, kind, row}; for (auto& b : boxes) if (b.kind == kind && b.i == row) S.mark = b; } else markFirst();
  }
}
static void putDown() {   // what is carried with the controller
  if (S.carryBox >= 0) { const int from = S.carryBox, c = S.cell; S.carryBox = S.cell = -1; if (S.mark.kind == CELL) shift(from, c, S.boxNo, S.mark.i); else fetch(from, c, S.mark.kind == MON_CARD ? S.mark.i : 6); return; }
  if (S.mark.kind == CELL) { const int m = S.lift; letGo(); store(m, S.boxNo, S.mark.i); return; }
  int to = 0; for (int j = 0; j < S.n; j++) if (S.order[j] == S.lift) to = j;
  S.lift = -1; commitTeam(); S.mark.i = to;
}
static void go(int dx, int dy) {
  const Box a = S.mark; const float x = a.x + a.w / 2, y = a.y + a.h / 2; const Box* best = nullptr; float least = 1e9f;
  for (auto& b : boxes) {
    if (!mayGo(b) || (b.kind == a.kind && b.i == a.i)) continue;
    const float qx = b.x + b.w / 2 - x, qy = b.y + b.h / 2 - y, along = qx * dx + qy * dy, across = std::fabs(dx ? qy : qx);
    // a wide row lies under all that stands above it
    const bool under = dy && b.x < a.x + a.w - 4 && a.x < b.x + b.w - 4; if (along < 6 || (!under && across > along * 2.6f + 30)) continue;
    const float far = along + (under ? across * .25f : across * 1.7f); if (far < least) { least = far; best = &b; }
  }
  if (best) { S.mark = *best; tick(); }
  else if (S.page == PC && dx && (a.kind == CELL)) { turnBox(dx); S.mark.i = a.i / 6 * 6 + (dx > 0 ? 0 : 5); }
}
static u32 keys(u32 k) {   // the host's buttons of this picture; what the original is to see comes back
  if (!S.on) {
    const u32 fresh = k & ~S.keys; S.keys = k;
    if (S.style && modernOn && (fresh & TK_START) && r32(CB2) == CB2_WORLD && !rt.on && !wLocked() && have) { S.wanted = true; S.wait = 40; }
    if (S.wanted) { if (menuThere()) openUp(); else if (--S.wait <= 0) S.wanted = false; }
    return k;
  }
  if (S.shown) return k;
  const u32 fresh = k & ~S.keys; S.keys = k;
  if (busy() || S.shutting || S.leave > 0) return 0;
  const u32 dirs = k & (TK_UP | TK_DOWN | TK_LEFT | TK_RIGHT); u32 now = fresh;
  if (dirs) { S.rep += 1 / 60.f; if (S.rep > .36f) { S.rep -= .09f; now |= dirs; } } else S.rep = 0;
  if (!now) return 0;
  S.byKeys = true;
  if (now & TK_START) { shut(); return 0; }
  if (now & TK_B) { back(); return 0; }
  if (now & 0x300) {
    const int by = now & 0x100 ? 1 : -1;
    if (S.page == MON) { S.mon = (S.mon + by + S.n) % S.n; if (S.m[S.mon].egg) S.mon = (S.mon + by + S.n) % S.n; tick(); }
    else if (S.page == PC) turnBox(by);
    else if (bagThere()) { S.pocket = (S.pocket + by + 5) % 5; S.openAt = -1; S.mark.kind = NOTHING; tick(); for (auto& b : boxes) if (b.kind == ITEM_ROW) { S.mark = {b.x, b.y, b.w, b.h, ITEM_ROW, 0}; break; } }
    return 0;
  }
  if (S.mark.kind == NOTHING) { markFirst(); return 0; }
  if (now & TK_SEL) {   // picks a creature up, and puts it down
    if (carrying()) putDown(); else if (S.mark.kind == MON_CARD && !S.aim && S.where != FIGHT) { S.lift = S.mark.i; S.big.set(0); } else if (S.mark.kind == CELL && stored[S.boxNo][S.mark.i].sp) { S.carryBox = S.boxNo; S.cell = S.mark.i; S.big.set(0); S.liftX.set(S.mark.x + S.mark.w / 2); S.liftY.set(S.mark.y); tick(); }
    return 0;
  }
  if (now & TK_A) { if (carrying()) putDown(); else press_(S.mark); return 0; }
  const int dx = now & TK_LEFT ? -1 : now & TK_RIGHT ? 1 : 0, dy = now & TK_UP ? -1 : now & TK_DOWN ? 1 : 0;
  if (dx && S.mark.kind == BUTTON && (S.mark.i == BUY || S.mark.i == SELL)) { count(dx); return 0; }   // how many, without leaving the button
  if (dx || dy) go(dx && !dy ? dx : 0, dy);
  return 0;
}

static void step() {   // after every step of the game
  if (!S.on) {   // a screen of the original that we have a better one for?
    S.coming = false; if (!S.style || !modernOn) return;
    const u32 cb = r32(CB2); Where w = WORLD;
    if (cb == CB_BUY && r32(GOODS_AT) >> 24 == 8) w = STORE_BUY; else if (cb == CB_BOX) w = BOXES;
    else if (cb == CB_BAG && r8(BAG_STATE + 4) == 2) w = STORE_BUY; else if (cb == CB_BAG && r8(BAG_STATE + 4) == 5 && !rt.tutor) w = FIGHT;
    S.coming = w != WORLD; if (fading()) return;
    if (w != WORLD && ++S.there > 3) openUp(w); else if (w == WORLD) S.there = 0;
    return;
  }
  if (S.leave > 0 && (S.leave -= 1 / 60.f) <= 0) { S.shutting = true; return; }
  if (S.leave > 0) return;
  if (S.shown) {   // the original is up; when its start menu lies there again we take over
    if (menuThere()) { S.shown = false; readTeam(); readBag(); for (int i = 0; i < 6; i++) S.life[i] = S.m[i].hp; S.open.set(1); S.placed = false; }
    else if (S.where != WORLD) { if (r32(CB2) == CB2_WORLD || rt.on) S.on = false; }
    else if (r32(CB2) == CB2_WORLD && !wLocked()) { if (++S.away > 20) S.on = false; } else S.away = 0;
    return;
  }
  if (S.where != WORLD) { const u32 cb = r32(CB2); if (!busy() && !S.shutting && cb != CB_BUY && cb != CB_BAG && cb != CB_BOX) S.on = false; return; }
  if (!busy() && !S.shutting && !menuThere()) { if (++S.away > 30) { if (wLocked() || r32(CB2) != CB2_WORLD) S.shown = true; else S.on = false; } } else S.away = 0;
}
}  // namespace palm

#include "handui.h"

void engineHand(int style) { palm::S.style = style; }
bool engineHandOn() { return palm::covers(); }
void engineHandScale(float k) { palm::hostK = k; }
void engineHandSafe(float l, float t, float r, float b) { palm::safe[0] = l; palm::safe[1] = t; palm::safe[2] = r; palm::safe[3] = b; }
void engineHandCam(float l, float t, float r, float b) { palm::cam[0] = l; palm::cam[1] = t; palm::cam[2] = r; palm::cam[3] = b; }
int engineHandTicks() { return palm::ticks; }
bool engineHandBack() { using namespace palm; if (!covers()) return false; if (S.on && !S.shutting && !busy()) back(); return true; }
bool engineHandSettings() { const bool w = palm::wantsSettings; palm::wantsSettings = false; return w; }
bool engineHandWheel(float x, float y, float up) { using namespace palm; if (!covers()) return false; if (S.byKeys) { S.byKeys = false; S.mark.kind = NOTHING; } int l = x < 0 ? -1 : listAt(x / ui.k, y / ui.k); if (l < 0) l = S.page == DEX || S.page == DEXMON ? 6 : S.pocket; if (l >= 0) S.scroll[l].v -= up * 260; return true; }
void engineTestHand(int o[6]) { using namespace palm; o[0] = S.on ? S.shown ? 2 : 1 : 0; o[1] = S.page; o[2] = S.where == BOXES ? S.boxNo : S.pocket; o[3] = busy(); o[4] = S.openAt; o[5] = S.n; }
void engineTestHandMark(int o[2]) { o[0] = palm::S.mark.kind; o[1] = palm::S.mark.i; }
float engineTestHandScale() { return ui.k; }
bool engineTestHandBox(int kind, int i, float o[2]) { for (auto& b : palm::boxes) if (b.kind == kind && b.i == i) { o[0] = (b.x + b.w / 2) * ui.k; o[1] = (b.y + b.h / 2) * ui.k; return true; } return false; }

static bool handHides() { return palm::covers() || palm::S.wanted; }
static u32 handKeys(u32 k) { return palm::keys(k); }
static void handStep() { palm::step(); }
// The original goes on an errand: many of its frames for one picture, as many as there is time for, without a sound
static bool handErrand() {
  if (palm::S.wanted) {   // the start menu of the original comes up unseen: at once, not after its own quarter of a second
    for (int i = 0; i < 6 && palm::S.wanted; i++) { palm::keys(palm::S.keys); if (!palm::S.wanted) break; oneFrame(TK_START); }
    T += 1 / 60.f; wildStep(); return true;
  }
  if (!palm::busy()) return false;
  dropSound();
  const auto t0 = std::chrono::steady_clock::now(); const bool walks = r32(CB2) == CB2_WORLD && palm::S.shutting && !palm::job.fast;
  for (int i = 0; i < (walks ? 1 : 60) && palm::busy(); i++) { oneFrame(palm::errandKeys()); dropSound(); if (std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count() > .008f) break; }
  T += 1 / 60.f; wildStep(); handStep(); return true;
}
static bool handTouch(int phase, float px, float py) { if (!palm::covers()) return false; palm::touch(phase, px, py); return true; }
