// How the menus made for a hand look and move (hand.h). Included by hand.h.
namespace palm {
static const V3 CARD{.105f, .185f, .260f}, CARD_ON{.150f, .300f, .390f}, EDGE{.20f, .32f, .41f};
static GLuint atlas = 0, behind = 0; static int bw = 0, bh = 0, snapAge = 99;
static std::map<int, int> cell;   // item -> its place among the small pictures

static void gone() { atlas = behind = 0; bw = bh = 0; }
static void sheetTexture(GLuint t, int filter) { glBindTexture(GL_TEXTURE_2D, t); for (int q : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) glTexParameteri(GL_TEXTURE_2D, q, filter); for (int q : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T}) glTexParameteri(GL_TEXTURE_2D, q, GL_CLAMP_TO_EDGE); }

// the team's large drawings above, the items below, dot for dot out of the player's own file
struct Mug { int key = 0; u32 used = 0; };   // creatures of the boxes and the book, 192 at a time, in the rest of the same texture
static std::vector<Mug> mugs; static u32 mugT = 0; static int mugLeft = 0;
static void pictures() {
  S.fresh = false; cell.clear();
  std::vector<u32> o(512 * 512, 0); if (!atlas) { mugs.clear(); }
  for (int i = 0; i < S.n; i++) { const auto p = cerMon(S.m[i].look); for (int y = 0; y < 64; y++) std::copy(&p[y * 64], &p[y * 64] + 64, &o[y * 512 + i * 64]); }
  int at = 0;
  auto add = [&](int id) {
    if (!id || cell.count(id) || at >= 224) return;
    const auto t = unlz(r32(0x083D4294 + 8 * id)), c = unlz(r32(0x083D4298 + 8 * id)); if (t.size() < 288 || c.size() < 32) return;
    const int X = at % 16 * 32 + 4, Y = 64 + at / 16 * 32 + 4; cell[id] = at++;
    for (int y = 0; y < 24; y++) for (int x = 0; x < 24; x++) { const int v = t[((y >> 3) * 3 + (x >> 3)) * 32 + (y & 7) * 4 + ((x & 7) >> 1)] >> 4 * (x & 1) & 15; if (v) o[(Y + y) * 512 + X + x] = bgr(c[2 * v] | c[2 * v + 1] << 8); }
  };
  for (int id : S.goods) add(id);
  if (S.boxHeld) add(S.boxHeld);
  for (auto& p : S.items) for (auto& i : p) add(i.id);
  for (auto& m : S.m) add(m.held);
  if (!atlas) glGenTextures(1, &atlas);
  glActiveTexture(GL_TEXTURE0); sheetTexture(atlas, GL_LINEAR); glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  if (mugs.empty()) { mugs.resize(192); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1024, 1024, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr); }
  glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 512, 512, GL_RGBA, GL_UNSIGNED_BYTE, o.data());
}
static bool mug(int sp, bool shiny, int form, float x, float y, float size, float a, bool shade = false);
static float whole(float size, int dots) { return dots * std::max(1.f, std::floor(size * ui.k / dots + .3f)) / ui.k; }   // every dot of a drawing covers the same whole number of the screen's dots
static void face(int i, float x, float y, float size, float a) {
  const float z = whole(size, 64), px = std::round((x - z / 2) * ui.k) / ui.k, py = std::round((y - z / 2) * ui.k) / ui.k;
  ui.rect(px, py, px + z, py + z, {1, 1, 1}, a, 9, 0, 1, i / 16.f, 64 / 1024.f, (i + 1) / 16.f, 0);
}
static bool mug(int sp, bool shiny, int form, float x, float y, float size, float a, bool shade) {
  if (!atlas || mugs.empty()) return false;
  const int key = (sp * 32 + form) * 2 + shiny; int at = -1, old = 0;
  for (int i = 0; i < (int)mugs.size(); i++) { if (mugs[i].key == key) { at = i; break; } if (mugs[i].used < mugs[old].used) old = i; }
  auto spot = [](int i, int& X, int& Y) { if (i < 64) { X = 512 + i % 8 * 64; Y = i / 8 * 64; } else { X = (i - 64) % 16 * 64; Y = 512 + (i - 64) / 16 * 64; } };
  int X, Y;
  if (at < 0) {
    if (mugLeft <= 0) return false; mugLeft--; at = old; spot(at, X, Y);
    RtMon m; m.sp = sp; m.shiny = shiny; m.form = form; const auto p = cerMon(m); mugs[at].key = key;
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, atlas); glPixelStorei(GL_UNPACK_ALIGNMENT, 4); glTexSubImage2D(GL_TEXTURE_2D, 0, X, Y, 64, 64, GL_RGBA, GL_UNSIGNED_BYTE, p.data());
  }
  mugs[at].used = mugT; spot(at, X, Y);
  const float z = size >= 60 ? whole(size, 64) : size, px = std::round((x - z / 2) * ui.k) / ui.k, py = std::round((y - z / 2) * ui.k) / ui.k; const V3 c = shade ? V3{.02f, .05f, .08f} : V3{1, 1, 1};
  ui.rect(px, py, px + z, py + z, c, a, 9, 0, 1, X / 1024.f, (Y + 64) / 1024.f, (X + 64) / 1024.f, Y / 1024.f); return true;
}
static void thing(int id, float x, float y, float size, float a) {
  auto c = cell.find(id); if (c == cell.end()) { S.fresh = true; return; }
  const float z = whole(size, 24), px = std::round((x - z / 2) * ui.k) / ui.k, py = std::round((y - z / 2) * ui.k) / ui.k, u = (c->second % 16 * 32 + 4) / 1024.f, v = (64 + c->second / 16 * 32 + 4) / 1024.f, d = 24 / 1024.f;
  ui.rect(px, py, px + z, py + z, {1, 1, 1}, a, 9, 0, 1, u, v + d, u + d, v);
}
static void words(const std::string& s, float x, float y, float z, V3 c, float a, int al, float room) { cerText(s, x, y, z, c, a, al, room); }

static float shiftX = 0, shiftY = 0;
static bool pressed(int kind, int i) { return S.down && !S.moved && S.hit.kind == kind && S.hit.i == i; }
static bool marked(int kind, int i) { return S.byKeys && S.mark.kind == kind && S.mark.i == i; }
static void box(float x, float y, float w, float h, int kind, int i) { boxes.push_back({x, y, w, h, kind, i}); if (S.mark.kind == kind && S.mark.i == i) S.mark = boxes.back(); }
static void plate(float x, float y, float w, float h, bool down, bool mark, V3 c, float a) {
  if (down) { const float d = .018f; x += w * d; y += h * d; w -= 2 * w * d; h -= 2 * h * d; }
  if (mark) ui.box(x - 2.5f, y - 2.5f, w + 5, h + 5, 13, MD_CYAN, a);
  ui.box(x, y, w, h, 11, down ? mixv(c, MD_CYAN, .28f) : c, a);
}

// ---------- the team ----------
static float slot[6][4];
static void lifeBar(int i, float x, float y, float w, float h, float a) {
  const Mon& c = S.m[i]; const float f = cl01(S.life[i] / c.max);
  ui.box(x, y, w, h, h / 2, {.03f, .06f, .09f}, .9f * a);
  if (f > 0) ui.box(x, y, std::max(h, w * f), h, h / 2, lifeCol(f), a);
}
static void monCard(int i, float cx, float cy, float w, float h, float a, bool small) {
  const Mon& c = S.m[i]; const bool lifted = S.lift == i && (S.drag == State::LIFT_MON || S.byKeys) && S.drag != State::LIFT_ITEM, here = S.over == i || (S.aim && marked(MON_CARD, i));
  float grow = 1 + (lifted ? .05f * S.big.x : 0) + (here ? .04f : 0);
  const float shake = S.sad[i] > 0 ? std::sin(S.sad[i] * 50) * 7 * S.sad[i] : 0;
  w *= grow; h *= grow; const float x = cx - w / 2 + shake, y = cy - h / 2;
  if (lifted) ui.box(x - 2, y + 8, w + 4, h + 6, 16, {0, 0, 0}, .45f * a);
  plate(x, y, w, h, pressed(MON_CARD, i), marked(MON_CARD, i) || here, here || lifted ? CARD_ON : CARD, a);
  if (S.where == FIGHT && S.aim && (c.egg)) a *= .38f;
  { const int id = S.where == FIGHT ? 0 : S.drag == State::LIFT_ITEM ? S.cargo.id : S.aim && S.openAt >= 0 && S.openAt < (int)S.items[S.pocket].size() ? S.items[S.pocket][S.openAt].id : 0; if (id && !suits(i, id)) a *= .38f; }   // not for this one
  if (S.glad[i] > 0) ui.box(x, y, w, h, 11, {.45f, .98f, .72f}, .45f * S.glad[i] * a);
  if (small) {
    ui.glow(cx, y + h * .40f, h * .5f, h * .42f, typeCol(c.t1), .45f * a);
    const bool named = w > 100; face(i, cx, y + h * (named ? .36f : .40f), std::min(w * .95f, h * .86f), a * (c.hp || c.egg ? 1 : .5f));
    if (named) words(c.name, x + 10, y + h - 18, 13, MD_WHITE, a, 0, w - 20 - 34);
    if (named && !c.egg) ui.text(std::to_string(c.lv), x + w - 10, y + h - 18, 13, MD_SOFT, a, 2, 0, FBOLD);
    if (!c.egg) lifeBar(i, x + 9, y + h - 12, w - 18, 5.5f, a);
    return;
  }
  const float pic = std::min(h * 1.0f, 92.f), l = x + pic + 12, r = x + w - 14;
  ui.glow(x + pic * .56f, y + h * .5f, pic * .55f, h * .46f, typeCol(c.t1), .5f * a);
  face(i, x + pic * .56f, y + h * .5f, h * 1.12f, a * (c.hp || c.egg ? 1 : .5f));
  if (c.egg) { words(c.name, l, y + h * .58f, 18, MD_WHITE, a, 0, r - l); return; }
  words(c.name, l, y + h * .40f, 18, MD_WHITE, a, 0, r - l - 58);
  ui.text("Lv. " + std::to_string(c.lv), r, y + h * .39f, 14, MD_SOFT, a, 2, 0, FBOLD);
  lifeBar(i, l, y + h * .54f, r - l, 7, a);
  const char* ill = !c.hp ? "Fainted" : c.ill & 7 ? "Asleep" : c.ill & 0x88 ? "Poisoned" : c.ill & 0x10 ? "Burned" : c.ill & 0x20 ? "Frozen" : c.ill & 0x40 ? "Paralyzed" : "";
  ui.text(ill, l, y + h * .86f, 13, {1.f, .72f, .38f}, a, 0, 0, FBOLD);
  if (c.held) thing(c.held, *ill ? l + 78 : l + 10, y + h * .80f, 22, a);
  ui.text(std::to_string((int)std::lround(S.life[i])) + " / " + std::to_string(c.max), r, y + h * .86f, 13.5f, MD_WHITE, a, 2, 0, FBOLD);
}
static void teamView(float x, float y, float w, float h, int cols, bool small, float a, bool touchable) {
  const int rows = 6 / cols; const float gap = small ? 7 : 9, cw = (w - gap * (cols - 1)) / cols, ch = std::min(small ? 96.f : 92.f, (h - gap * (rows - 1)) / rows);
  for (int j = 0; j < 6; j++) { float* q = slot[j]; q[0] = x + j % cols * (cw + gap) + cw / 2; q[1] = y + j / cols * (ch + gap) + ch / 2; q[2] = cw; q[3] = ch; }
  const bool overBox = S.page == PC && S.liftY.x > 0 && S.drag == State::LIFT_MON && (S.liftX.x < x - 20 || S.liftX.x > x + w + 20 || S.liftY.x > y + h + 14);
  if (S.drag == State::LIFT_MON && S.lift >= 0 && !overBox) {   // the others make room while it is carried over them
    int near = 0; float least = 1e9f;
    for (int j = 0; j < S.n; j++) { const float d = std::hypot(S.liftX.x - slot[j][0], S.liftY.x - slot[j][1]); if (d < least) { least = d; near = j; } }
    int now = 0; for (int j = 0; j < S.n; j++) if (S.order[j] == S.lift) now = j;
    if (near != now) { for (int j = now; j != near; j += near > now ? 1 : -1) std::swap(S.order[j], S.order[j + (near > now ? 1 : -1)]); tick(); }
  } else if (overBox) { for (int j = 0; j < S.n; j++) S.order[j] = j;   // it leaves its own place empty
  } else if (S.byKeys && S.lift >= 0 && S.mark.kind == MON_CARD && S.mark.i != S.lift && S.drag == State::NONE) {   // carried with the controller: the mark says where
    int from = 0, to = 0; for (int j = 0; j < S.n; j++) { if (S.order[j] == S.lift) from = j; if (S.order[j] == S.mark.i) to = j; }
    for (int j = from; j != to; j += to > from ? 1 : -1) std::swap(S.order[j], S.order[j + (to > from ? 1 : -1)]);
    S.mark.i = S.lift;
  }
  auto one = [&](int j) {
    const int i = S.order[j]; float* q = slot[j];
    if (S.drag == State::LIFT_MON && S.lift == i) { S.mx[i].set(S.liftX.x); S.my[i].set(S.liftY.x); }
    else if (!S.placed) { S.mx[i].set(q[0] - shiftX); S.my[i].set(q[1] - shiftY); }
    else { S.mx[i].to(q[0] - shiftX, 1 / 60.f); S.my[i].to(q[1] - shiftY, 1 / 60.f); }
    const bool lifted = S.drag == State::LIFT_MON && S.lift == i; const float X = S.mx[i].x + (lifted ? 0 : shiftX), Y = S.my[i].x + (lifted ? 0 : shiftY);
    if (!(lifted && overBox)) monCard(i, X, Y, q[2], q[3], a, small);
    if (touchable) box(X - q[2] / 2, Y - q[3] / 2, q[2], q[3], MON_CARD, i);
  };
  for (int j = S.n; j < 6; j++) {
    const float X = slot[j][0] - slot[j][2] / 2, Y = slot[j][1] - slot[j][3] / 2; const bool to = S.page == PC && S.carryBox >= 0 && S.x >= X && S.y >= Y && S.x < X + slot[j][2] && S.y < Y + slot[j][3];
    if (marked(FREE_SLOT, j)) { ui.box(X - 2.5f, Y - 2.5f, slot[j][2] + 5, slot[j][3] + 5, 13, MD_CYAN, a); ui.box(X, Y, slot[j][2], slot[j][3], 11, {.025f, .055f, .085f}, a); }
    ui.box(X, Y, slot[j][2], slot[j][3], 11, to ? CARD_ON : CARD, (to ? .9f : .30f) * a); if (touchable && S.page == PC && j == S.n) box(X, Y, slot[j][2], slot[j][3], FREE_SLOT, j);
  }
  static int top = -1; if (S.lift >= 0 && S.drag != State::LIFT_ITEM) top = S.lift;   // the one carried last lies over the others until it has settled
  for (int j = 0; j < S.n; j++) if (S.order[j] != top) one(j);
  for (int j = 0; j < S.n; j++) if (S.order[j] == top) one(j);
  if (S.drag == State::NONE && S.lift < 0 && top >= 0 && S.order[top] == top && top < S.n && std::fabs(S.my[top].v) < 8) top = -1;
  S.placed = true;
}

// ---------- the bag ----------
struct Clip { float x, y, w, h; };
static GLuint target; static int TW, TH; static Clip bound; static bool bounded = false;   // bounded: nothing is drawn outside of this
static void flush(const Clip* c = nullptr) {
  if (ui.o.empty()) return;
  Clip q; if (bounded) { q = bound; if (c) { q.x = std::max(c->x, bound.x); q.y = std::max(c->y, bound.y); q.w = std::min(c->x + c->w, bound.x + bound.w) - q.x; q.h = std::min(c->y + c->h, bound.y + bound.h) - q.y; } c = &q; }
  const GLuint keep = cerTex; cerTex = atlas;
  if (c) { glEnable(GL_SCISSOR_TEST); const float k = ui.k; glScissor((int)(c->x * k), (int)(TH - (c->y + c->h) * k) + (target == finOf ? finUp : 0), std::max(0, (int)(c->w * k)), std::max(0, (int)(c->h * k))); }
  uiFlush(target, TW, TH); if (c) glDisable(GL_SCISSOR_TEST);
  cerTex = keep; ui.o.clear();
}
static float foldRoom(int id, float w, std::vector<std::string>* out = nullptr) { auto L = deskLines(itemWords(id), 14.5f, w - 40); if (out) *out = L; return L.size() * 20.f + 66; }
static void button(const char* s, float x, float y, float w, int i, float a, bool main) {
  const bool d = pressed(BUTTON, i);
  plate(x, y, w, 46, d, marked(BUTTON, i), main ? mixv(MD_CYAN, MD_INK, .12f) : EDGE, a);
  words(s, x + w / 2, y + 29, 16.5f, main ? MD_INK : MD_WHITE, a, 1, w - 12); box(x, y, w, 46, BUTTON, i);
}
static void stepper(float x, float y, float w, int n, const std::string& what, int i, float a) {   // fewer, how many, more, and done
  const float b = 50, mid = 46; for (int k : {0, 1}) { const float X = x + k * (b + mid); const int id = k ? MORE : LESS; plate(X, y, b, 46, pressed(BUTTON, id), marked(BUTTON, id), EDGE, a); ui.box(X + b / 2 - 8, y + 21.5f, 16, 3, 1.5f, MD_WHITE, a); if (k) ui.box(X + b / 2 - 1.5f, y + 15, 3, 16, 1.5f, MD_WHITE, a); box(X, y, b, 46, BUTTON, id); }
  ui.text(std::to_string(n), x + b + mid / 2, y + 30, 20, MD_WHITE, a, 1, 0, FBOLD); button(what.c_str(), x + 2 * b + mid + 10, y, w - 2 * b - mid - 10, i, a, true);
}
static void bagRows(int p, float x, float y, float w, float h, float a, bool live) {
  auto& L = S.items[p]; const float rh = 58; float yy = y + 4 - S.scroll[p].x; const float top = yy;
  if (L.empty()) ui.text("Nothing here yet", x + w / 2, y + 64, 16, MD_SOFT, a, 1, 0, FBOLD);
  for (int i = 0; i < (int)L.size(); i++) {
    const bool open = live && i == S.openAt, carried = live && S.drag == State::LIFT_ITEM && S.lift == i;
    std::vector<std::string> say; const float more = open ? foldRoom(L[i].id, w, &say) * S.fold.x : 0;
    if (yy + rh + more > y - 4 && yy < y + h + 4) {
      const float q = carried ? .25f * a : a;
      plate(x, yy, w, rh - 6 + more, live && pressed(ITEM_ROW, i), live && marked(ITEM_ROW, i), open ? CARD_ON : CARD, q);
      thing(L[i].id, x + 30, yy + 26, 40, q);
      const bool dull = S.where == FIGHT && !fightUse(L[i].id); const float q0 = q; const bool many = p != 4; (void)q0; words(p == 2 ? moveName(machineMove(L[i].id)) : itemName(L[i].id), x + 60, yy + 32, 17.5f, dull ? MD_SOFT : MD_WHITE, q, 0, w - 60 - (many ? 62 : 16));
      if (many) ui.text("\u00d7 " + std::to_string(L[i].n), x + w - 18, yy + 32, 16, MD_SOFT, q, 2, 0, FBOLD);
      if (live && yy > y - rh && yy < y + h) { const float t = std::max(yy, y), b = std::min(yy + rh - 6, y + h); if (b > t) box(x, t, w, b - t, ITEM_ROW, i); }
      if (open) {
        const float f = a * cl01(S.fold.x * 2 - 1);
        for (size_t l = 0; l < say.size(); l++) ui.text(say[l], x + 18, yy + 68 + 20 * l, 14.5f, MD_SOFT, f, 0, 0, FBOLD);
        if (S.fold.x > .6f) {
          const float by = yy + 54 + say.size() * 20.f + 4;
          if (S.where == STORE_BUY) { if (canSell(p, L[i].id)) stepper(x + 12, by, w - 24, S.many, "Sell  " + coins(price(L[i].id) / 2 * S.many), SELL, f); else ui.text("Nobody buys this", x + w / 2, by + 29, 15, MD_SOFT, f, 1, 0, FBOLD); }
          else {
            const bool fight = S.where == FIGHT, use = fight ? fightUse(L[i].id) : itemUse(L[i].id) || p == 2, give = !fight && p != 4 && p != 2, toss = give; const int n = use + give + toss; const float bwid = (w - 24 - 8 * (n - 1)) / std::max(1, n); float bx = x + 12;
            if (use) { button(fight && p == 1 ? "Throw" : "Use", bx, by, bwid, USE, f, true); bx += bwid + 8; }
            if (give) { button("Give", bx, by, bwid, GIVE, f, !use); bx += bwid + 8; }
            if (toss) button("Toss 1", bx, by, bwid, TOSS, f, false);
            if (fight && !use) ui.text("Not in a fight", x + w / 2, by + 29, 15, MD_SOFT, f, 1, 0, FBOLD);
          }
        }
      }
    }
    yy += rh + more;
  }
  if (live) S.long_[p] = yy - top + 6; else S.long_[p] = L.size() * rh + 6;
}
static void bagView(float x, float y, float w, float h, float a, bool touchable) {
  // the pockets: the light under them goes with the finger from one to the next
  const float th = 50, one = w / 5; ui.box(x, y, w, th - 6, 12, CARD, .75f * a);
  const float q = std::clamp(S.pager.x, -.2f, 4.2f); ui.box(x + q * one + 3, y + 3, one - 6, th - 12, 10, V3{.13f, .42f, .50f}, a);
  for (int p = 0; p < 5; p++) {
    const float near = cl01(1 - std::fabs(S.pager.x - p)); const V3 c = mixv(MD_SOFT, MD_WHITE, near);
    ui.sign(POCKETS[p].sign, x + (p + .5f) * one, y + 14, 7.5f, c, a); words(POCKETS[p].name, x + (p + .5f) * one, y + 36, 12.5f, c, a, 1, one - 8);
    if (touchable) box(x + p * one, y - 4, one, th + 4, TAB, p);
  }
  const float ly = y + th + 2, lh = h - th - 2; S.listH[S.pocket] = lh; for (float& q : S.listH) if (&q < S.listH + 5) q = lh; S.pageW = w + 16; flush();
  if (touchable) box(x, ly, w, lh, LIST, S.pocket);
  const int p0 = std::max(0, (int)std::floor(S.pager.x)), p1 = std::min(4, (int)std::ceil(S.pager.x));
  for (int p = p0; p <= p1; p++) bagRows(p, x + (p - S.pager.x) * S.pageW, ly, w, lh, a, touchable && p == S.pocket);
  Clip c{x - 4, ly, w + 8, lh}; flush(&c);
  const float all = S.long_[S.pocket]; if (all > lh + 4 && std::fabs(S.scroll[S.pocket].v) + (S.drag == State::SCROLL && S.list == S.pocket ? 99 : 0) > 12) { const float b = std::max(34.f, lh * lh / all), t = cl01(S.scroll[S.pocket].x / (all - lh)); ui.box(x + w - 1, ly + (lh - b) * t, 3.5f, b, 1.7f, MD_WHITE, .5f * a); }
}

// ---------- one creature ----------
static void monView(const Mon& c, int i_, float x, float y, float w, float h, float a, bool touchable) {   // i_ -1: out of a box
  const float s = std::min(1.25f, std::max(.72f, h / 440)); const float ph = 150 * s;
  ui.box(x, y, w, ph, 14, CARD, a); ui.glow(x + 80 * s, y + ph * .52f, 92 * s, ph * .5f, typeCol(c.t1), .65f * a); if (i_ >= 0) face(i_, x + 80 * s, y + ph * .5f, 136 * s, a); else mug(c.sp, c.look.shiny, c.look.form, x + 80 * s, y + ph * .5f, 136 * s, a);
  const float l = x + 162 * s, r = x + w - 16;
  words(c.name, l, y + 36 * s, 25 * s, MD_WHITE, a, 0, r - l - 62 * s); ui.text("Lv. " + std::to_string(c.lv), r, y + 34 * s, 16 * s, MD_SOFT, a, 2, 0, FBOLD);
  static const char* TN[18] = {"Normal", "Fighting", "Flying", "Poison", "Ground", "Rock", "Bug", "Ghost", "Steel", "???", "Fire", "Water", "Grass", "Electric", "Psychic", "Ice", "Dragon", "Dark"};
  float tx = l; for (int t : {c.t1, c.t2}) if (t >= 0) { const float tw = ui.width(TN[t % 18], 13 * s, FBOLD) + 36 * s; ui.box(tx, y + 48 * s, tw, 25 * s, 8, typeCol(t), a); ui.sign(t, tx + 14 * s, y + 60.5f * s, 7 * s, MD_WHITE, a); ui.text(TN[t % 18], tx + 26 * s, y + 65 * s, 13 * s, MD_WHITE, a, 0, 0, FBOLD); tx += tw + 7; }
  if (i_ >= 0) {
  lifeBar(i_, l, y + 87 * s, r - l, 9 * s, a); ui.text("HP", l, y + 113 * s, 13 * s, MD_SOFT, a, 0, 0, FBOLD); ui.text(std::to_string((int)std::lround(S.life[i_])) + " / " + std::to_string(c.max), r, y + 113 * s, 14 * s, MD_WHITE, a, 2, 0, FBOLD);
  ui.box(l, y + 124 * s, r - l, 5 * s, 2.5f * s, {.03f, .06f, .09f}, .9f * a); if (c.exp > 0) ui.box(l, y + 124 * s, std::max(5 * s, (r - l) * c.exp), 5 * s, 2.5f * s, {.42f, .72f, 1.f}, a);
  }
  y += ph + 10 * s;
  if (i_ >= 0) {
  static const char* SN[5] = {"Attack", "Defense", "Speed", "Sp. Atk", "Sp. Def"}; const float sw = (w - 4 * 6) / 5;
  for (int i = 0; i < 5; i++) { const int k = i == 2 ? 3 : i == 3 ? 4 : i == 4 ? 2 : i; ui.box(x + i * (sw + 6), y, sw, 54 * s, 10, CARD, .8f * a); words(SN[k], x + i * (sw + 6) + sw / 2, y + 20 * s, 12.5f * s, MD_SOFT, a, 1, sw - 8); ui.text(std::to_string(c.stat[k]), x + i * (sw + 6) + sw / 2, y + 43 * s, 19 * s, MD_WHITE, a, 1, 0, FBOLD); }
  y += 64 * s;
  }
  for (int i = 0; i < 4; i++) {
    const float bw_ = (w - 8) / 2, bx = x + i % 2 * (bw_ + 8), by = y + i / 2 * 72 * s; const int id = c.mv[i];
    if (!id) { ui.box(bx, by, bw_, 64 * s, 11, CARD, .35f * a); continue; }
    const u32 d = 0x08250C04 + 12 * id; const int ty = r8(d + 2), at_ = i_ >= 0 ? PARTY + 100 * i_ : cellAt(S.boxNo, S.cell), full = r8(d + 4) * (5 + (dec(at_, sub(at_, 0) + 8) >> 2 * i & 3)) / 5;
    const bool can = i_ >= 0 && S.where == WORLD && fieldMoves().count(id); plate(bx, by, bw_, 64 * s, can && pressed(BUTTON, FIELD + i), can && marked(BUTTON, FIELD + i), CARD, a);
    ui.dia(bx + 24 * s, by + 32 * s, 17 * s, 3, typeCol(ty), a); ui.sign(ty, bx + 24 * s, by + 32 * s, 8 * s, MD_WHITE, a);
    words(letterCase(gtext(0x08247094 + 13 * id, 13)), bx + 48 * s, by + 27 * s, 16 * s, MD_WHITE, a, 0, bw_ - 58 * s);
    ui.text("PP " + std::to_string(c.pp[i]) + " / " + std::to_string(full), bx + 48 * s, by + 49 * s, 13 * s, MD_SOFT, a, 0, 0, FBOLD);
    if (can) { ui.text("Use", bx + bw_ - 12, by + 49 * s, 13 * s, MD_CYAN, a, 2, 0, FBOLD); if (touchable) box(bx, by, bw_, 64 * s, BUTTON, FIELD + i); }
  }
  y += 150 * s;
  if (c.held) { ui.box(x, y, w, 58, 11, CARD, a); thing(c.held, x + 30, y + 29, 40, a); words(itemName(c.held), x + 60, y + 35, 17, MD_WHITE, a, 0, w - 200); if (touchable && S.where != FIGHT) button("Take", x + w - 122, y + 6, 114, i_ < 0 || S.where == BOXES ? TAKE_BOX : TAKE, a, false); }
}

// ---------- the other things of the menu ----------
struct Tile { int what; const char* name; int sign; V3 c; };
static const Tile TILES[6] = {{ENTRY_TEAM, "Pok\u00e9mon", SG_BALL, {.93f, .36f, .33f}}, {ENTRY_BAG, "Bag", SG_BAG, {.96f, .66f, .22f}}, {ENTRY_DEX, "Pok\u00e9dex", SG_PICTURE, {.30f, .62f, .95f}},
                              {ENTRY_CARD, "Trainer", SG_HOME, {.42f, .78f, .52f}}, {ENTRY_SAVE, "Save", SG_FILES, {.55f, .56f, .92f}}, {ENTRY_OPTION, "Options", SG_PAD, {.52f, .64f, .72f}}};
static bool has(int what) { for (int i = 0; i < r8(START_N) && i < 9; i++) if (r8(START_ORDER + i) == what) return true; return false; }
static void tiles(float x, float y, float w, float h, int cols, int first, float a, bool touchable) {
  int n = 0; for (int i = first; i < 6; i++) n += has(TILES[i].what);
  const int rows = std::max(1, (n + cols - 1) / cols); const float gap = 10, cw = (w - gap * (cols - 1)) / cols, ch = (h - gap * (rows - 1)) / rows; int k = 0;
  for (int i = first; i < 6; i++) {
    const Tile& t = TILES[i]; if (!has(t.what)) continue;
    const float X = x + k % cols * (cw + gap), Y = y + k / cols * (ch + gap); k++;
    plate(X, Y, cw, ch, pressed(TILE, t.what), marked(TILE, t.what), CARD, a);
    if (ch > 84) { ui.glow(X + cw / 2, Y + ch * .40f, cw * .42f, ch * .40f, t.c, .5f * a); ui.sign(t.sign, X + cw / 2, Y + ch * .40f, std::min(23.f, ch * .2f), t.c, a); words(t.name, X + cw / 2, Y + ch - 17, 16, MD_WHITE, a, 1, cw - 12); }
    else { const float room = std::min(ui.width(t.name, 15, FBOLD), cw - 44), z = X + (cw - room - 26) / 2; ui.sign(t.sign, z + 9, Y + ch / 2, 9.5f, t.c, a); words(t.name, z + 26, Y + ch / 2 + 5.5f, 15, MD_WHITE, a, 0, room + 2); }
    if (touchable) box(X, Y, cw, ch, TILE, t.what);
  }
}

// ---------- what is sold ----------
static void listEdge(int l, float x, float y, float w, float h, float a) {   // the thin bar beside a list that runs
  const float all = S.long_[l]; if (all > h + 4 && std::fabs(S.scroll[l].v) + (S.drag == State::SCROLL && S.list == l ? 99 : 0) > 12) { const float b = std::max(34.f, h * h / all), t = cl01(S.scroll[l].x / (all - h)); ui.box(x + w - 1, y + (h - b) * t, 3.5f, b, 1.7f, MD_WHITE, .5f * a); }
}
static void goodsView(float x, float y, float w, float h, float a, bool live) {
  S.listH[5] = h; flush(); if (live) box(x, y, w, h, LIST, 5);
  const float rh = 58; float yy = y + 4 - S.scroll[5].x; const float top = yy; auto& L = S.goods;
  for (int i = 0; i < (int)L.size(); i++) {
    const bool open = i == S.good; std::vector<std::string> say; const int id = L[i]; if (open && machine(id)) say = {}; const float more = open ? foldRoom(id, w, &say) * S.fold.x : 0;
    if (yy + rh + more > y - 4 && yy < y + h + 4) {
      const bool can = price(id) <= purse();
      plate(x, yy, w, rh - 6 + more, live && pressed(GOOD, i), live && marked(GOOD, i), open ? CARD_ON : CARD, a); thing(id, x + 30, yy + 26, 40, a);
      const std::string cost = coins(price(id)); const float cw = ui.width(cost, 16, FBOLD); ui.text(cost, x + w - 18, yy + 32, 16, can ? MD_CYAN : MD_SOFT, a, 2, 0, FBOLD);
      words(machine(id) ? moveName(machineMove(id)) : itemName(id), x + 60, yy + 32, 17.5f, can ? MD_WHITE : MD_SOFT, a, 0, w - 88 - cw);
      if (live && yy > y - rh && yy < y + h) { const float t = std::max(yy, y), b = std::min(yy + rh - 6, y + h); if (b > t) box(x, t, w, b - t, GOOD, i); }
      if (open) {
        const float f = a * cl01(S.fold.x * 2 - 1); for (size_t l = 0; l < say.size(); l++) ui.text(say[l], x + 18, yy + 68 + 20 * l, 14.5f, MD_SOFT, f, 0, 0, FBOLD);
        if (S.fold.x > .6f) stepper(x + 12, yy + 54 + say.size() * 20.f + 4, w - 24, S.many, "Buy  " + coins(price(id) * S.many), BUY, f);
      }
    }
    yy += rh + more;
  }
  S.long_[5] = yy - top + 6; Clip c{x - 4, y, w + 8, h}; flush(&c); listEdge(5, x, y, w, h, a);
}

// ---------- the boxes ----------
static void boxView(float x, float y, float w, float h, float a, bool live) {
  S.pageW = w + 16; const float head = 46, mid = x + w / 2;
  for (int k : {0, 1}) { const float X = k ? x + w - 50 : x; plate(X, y, 50, head - 4, live && pressed(TURN, k), false, CARD, a); ui.sign(k ? SG_RIGHT : SG_LEFT, X + 25, y + 21, 8, MD_WHITE, a); if (live) box(X, y - 4, 56, head + 4, TURN, k); }
  int n = 0; for (auto& m : stored[S.boxNo]) n += m.sp > 0; words(boxName(S.boxNo), mid - 26, y + 28, 19, MD_WHITE, a, 1, w - 190); ui.text(std::to_string(n) + " / 30", x + w - 62, y + 27, 13.5f, MD_SOFT, a, 2, 0, FBOLD);
  flush(); const float gy = y + head + 4, gh = h - head - 4, gap = 6, cw = (w - 5 * gap) / 6, ch = std::min(96.f, (gh - 4 * gap) / 5);
  for (int d = -1; d <= 1; d++) {
    const float off = (d + S.boxer.x) * (w + 16) * 1.f; if (std::fabs(off) > w + 15) continue; const int b = (S.boxNo + d + 14) % 14;
    for (int i = 0; i < 30; i++) {
      const float X = x + off + i % 6 * (cw + gap), Y = gy + i / 6 * (ch + gap); const Mini& m = stored[b][i]; const bool here = !d && live, gone = S.carryBox == b && S.cell == i;
      const bool over = here && (S.drag == State::LIFT_BOX || (S.drag == State::LIFT_MON && S.lift >= 0)) && S.x >= X && S.y >= Y && S.x < X + cw && S.y < Y + ch;
      plate(X, Y, cw, ch, here && m.sp && pressed(CELL, i), here && marked(CELL, i), over ? CARD_ON : CARD, m.sp || over ? a : .45f * a);
      if (m.sp) {
        const float q = gone ? .22f * a : a; ui.glow(X + cw / 2, Y + ch * .46f, cw * .44f, ch * .42f, typeCol(r8(0x08254784 + 28 * m.sp + 6)), .4f * q);
        mug(m.egg ? 412 : m.sp, m.shiny, m.form, X + cw / 2, Y + ch * .46f, std::min(cw, ch) * 1.05f, q); if (!m.egg && ch > 52) ui.text(std::to_string(m.lv), X + cw - 7, Y + ch - 7, 12, MD_SOFT, q, 2, 0, FBOLD);
        if (m.held) ui.disc(X + 11, Y + 11, 3.6f, MD_CYAN, q);
      }
      if (here) box(X, Y, cw + gap * .9f, ch + gap * .9f, CELL, i);
    }
  }
  Clip c{x - 4, gy - 4, w + 8, gh + 8}; flush(&c);
}

// ---------- saving, the hero, the choices ----------
static void line(const char* what, const std::string& is, float x, float& y, float w, float a) { ui.text(what, x + 18, y + 26, 15.5f, MD_SOFT, a, 0, 0, FBOLD); words(is, x + w - 18, y + 26, 16.5f, MD_WHITE, a, 2, w * .6f); y += 34; }
static std::string clockText() { const u32 b = r32(0x0300500C); char t[16]; snprintf(t, 16, "%d:%02d", r16(b + 0x0E), r8(b + 0x10)); return t; }
static int badgeBits() { return r8(r32(SB1) + 0xEE0 + 0x104); }
static std::string placeName() { const int sec = r8(MAPHDR + 0x14); return sec >= 0x58 && sec <= 0xC4 ? letterCase(read(r32(0x083F1CAC + 4 * (sec - 0x58)), 20)) : ""; }
static void badgeRow(float x, float y, float w, float a) {
  static const int T[8] = {5, 11, 13, 12, 3, 14, 10, 4}; const float one = w / 8, r = std::min(19.f, one * .42f);   // each in the element of its leader
  for (int i = 0; i < 8; i++) { const bool has_ = badgeBits() >> i & 1; const float X = x + (i + .5f) * one; ui.dia(X, y, r, 4, has_ ? typeCol(T[i]) : V3{.05f, .09f, .13f}, a); if (has_) ui.sign(T[i], X, y, r * .48f, MD_WHITE, a); }
}
static void saveView(float x, float y, float w, float h, float a, bool live) {
  const std::string where = placeName(); float yy = y + 12; ui.box(x, y, w, 34 * (where.empty() ? 3 : 4) + 24, 14, CARD, a);
  if (!where.empty()) line("Place", where, x, yy, w, a);
  line("Time", clockText(), x, yy, w, a); int b = 0; for (int i = 0; i < 8; i++) b += badgeBits() >> i & 1; line("Badges", std::to_string(b), x, yy, w, a); line("Team", std::to_string(S.n) + " Pok\u00e9mon", x, yy, w, a);
  yy += 24; if (!S.leave) button("Save the game", x, yy, w, YES, a, true); (void)h; (void)live;
}
static void cardView(float x, float y, float w, float h, float a) {
  const u32 b = r32(0x0300500C); ui.box(x, y, w, 34 * 5 + 40, 14, CARD, a); words(letterCase(read(b, 8)), x + 18, y + 38, 25, MD_WHITE, a, 0, w * .55f); char id[12]; snprintf(id, 12, "ID %05d", r16(b + 10)); ui.text(id, x + w - 18, y + 36, 15, MD_SOFT, a, 2, 0, FBOLD);
  float yy = y + 58; line("Money", coins(purse()), x, yy, w, a); line("Time", clockText(), x, yy, w, a); line("Seen", std::to_string(S.seenN), x, yy, w, a); line("Caught", std::to_string(S.ownN), x, yy, w, a);
  yy = y + 34 * 5 + 50; ui.box(x, yy, w, 62, 14, CARD, a); badgeRow(x + 10, yy + 31, w - 20, a); (void)h;
}
static void optionView(float x, float y, float w, float h, float a, bool live) {
  auto& C = choices(); const int n = C.size(); const float row = std::min(64.f, (h - 56) / n), rh = std::min(46.f, row - 6);
  for (int i = 0; i < n; i++) {
    const float yy = y + i * row, left = std::min(150.f, w * .36f), sw = w - left, one = sw / C[i].is.size(); ui.box(x, yy, w, rh, 12, CARD, .55f * a); words(C[i].name, x + 14, yy + rh / 2 + 6, 15.5f, MD_WHITE, a, 0, left - 18);
    ui.box(x + left, yy, sw, rh, 12, CARD, a); const int is = std::min<int>(chosen(i), C[i].is.size() - 1); static float slide[8]; static float t0 = 0; if (S.t < t0) for (float& q : slide) q = -1; t0 = S.t; if (slide[i] < 0) slide[i] = is; slide[i] += (is - slide[i]) * .25f;
    ui.box(x + left + slide[i] * one + 3, yy + 3, one - 6, rh - 6, 10, V3{.13f, .42f, .50f}, a);
    for (int k = 0; k < (int)C[i].is.size(); k++) { const float X = x + left + k * one; if (marked(CHOICE, i * 8 + k)) { ui.box(X + 1, yy + 1, one - 2, rh - 2, 11, MD_CYAN, a); ui.box(X + 4, yy + 4, one - 8, rh - 8, 9, V3{.13f, .42f, .50f}, a); } words(C[i].is[k], X + one / 2, yy + rh / 2 + 6, 15, k == is ? MD_WHITE : MD_SOFT, a, 1, one - 10); if (live) box(X, yy - 3, one, row, CHOICE, i * 8 + k); }
  }
  if (live || a > .5f) button("More settings", x, y + n * row + 6, w, APPSET, a, false);
}

// ---------- the book of creatures ----------
static void bookView(float x, float y, float w, float h, float a, bool live) {
  S.listH[6] = h; flush(); if (live) box(x, y, w, h, LIST, 6);
  const int cols = std::max(3, (int)(w / 108)); const float gap = 7, cw = (w - gap * (cols - 1)) / cols, ch = 98; const int n = S.book.size();
  for (int i = 0; i < n; i++) {
    const float X = x + i % cols * (cw + gap), Y = y + 4 + i / cols * (ch + gap) - S.scroll[6].x; if (Y > y + h || Y + ch < y) continue;
    const int nat = S.book[i]; const bool seen = inBook(nat, false), own = inBook(nat, true); int sp = 0; if (seen) { static std::map<int, int> of; if (of.empty()) for (int q = 1; q < 412; q++) if (q < 252 || q > 276) of[nationalOf(q)] = q; sp = of[nat]; }
    plate(X, Y, cw, ch, live && pressed(DEX_ROW, nat), live && marked(DEX_ROW, nat), nat == S.leaf ? CARD_ON : CARD, seen ? a : .45f * a);
    if (sp) { if (own) ui.glow(X + cw / 2, Y + ch * .42f, cw * .4f, ch * .36f, typeCol(r8(0x08254784 + 28 * sp + 6)), .42f * a); mug(sp, false, 0, X + cw / 2, Y + 41, 64, a); words(letterCase(gtext(0x08245EE0 + 11 * sp, 11)), X + cw / 2, Y + ch - 11, 13.5f, own ? MD_WHITE : MD_SOFT, a, 1, cw - 10); if (own) ui.sign(SG_BALL, X + cw - 14, Y + 14, 5.5f, {.93f, .36f, .33f}, a); }
    char no[8]; snprintf(no, 8, "%03d", nat); ui.text(no, X + 8, Y + 17, 12, MD_SOFT, a, 0, 0, FBOLD);
    if (live) { const float t = std::max(Y, y), b = std::min(Y + ch, y + h); if (b - t > 12) box(X, t, cw, b - t, DEX_ROW, nat); }
  }
  S.long_[6] = (n + cols - 1) / cols * (ch + gap) + 8;
  if (S.byKeys && S.mark.kind == DEX_ROW) for (int i = 0; i < n; i++) if (S.book[i] == S.mark.i) { const float t = i / cols * (ch + gap), q = S.scroll[6].x; if (t < q + 60) S.scroll[6].to(std::max(0.f, t - 60), 1 / 60.f); else if (t + ch + 60 > q + h) S.scroll[6].to(std::min(most(6), t + ch + 60 - h), 1 / 60.f); }
  Clip c{x - 4, y, w + 8, h}; flush(&c); listEdge(6, x, y, w, h, a);
}
static void leafView(float x, float y, float w, float h, float a, bool live) {
  if (S.leaf < 1) return; int sp = 0; for (int q = 1; q < 412 && !sp; q++) if ((q < 252 || q > 276) && nationalOf(q) == S.leaf) sp = q; if (!sp) return;
  const bool own = inBook(S.leaf, true); const u32 d = 0x0844E850 + 36 * S.leaf, base = 0x08254784 + 28 * sp; const int t1 = r8(base + 6), t2 = r8(base + 7);
  const float ph = std::min(190.f, h * .36f); ui.box(x, y, w, ph, 14, CARD, a); ui.glow(x + w * .27f, y + ph / 2, w * .26f, ph * .46f, typeCol(t1), .6f * a); mug(sp, false, 0, x + w * .27f, y + ph / 2, ph * .92f, a);
  const float l = x + w * .52f, r = x + w - 14; char no[12]; snprintf(no, 12, "No. %03d", S.leaf); ui.text(no, l, y + 32, 14.5f, MD_SOFT, a, 0, 0, FBOLD);
  words(own ? letterCase(read(d, 12)) + " Pok\u00e9mon" : "Not caught yet", l, y + 56, 15.5f, MD_WHITE, a, 0, r - l);
  float tx = l; for (int k = 0; k < 2 && own; k++) { const int t = k ? t2 : t1; if (k && t2 == t1) break; ui.dia(tx + 13, y + 83, 13, 3, typeCol(t), a); ui.sign(t, tx + 13, y + 83, 6.4f, MD_WHITE, a); tx += 34; }
  if (own) { char b[40]; snprintf(b, 40, "%.1f m   %.1f kg", r16(d + 12) / 10.f, r16(d + 14) / 10.f); if (ph > 118) words(b, l, y + 120, 14.5f, MD_SOFT, a, 0, r - l); }
  float yy = y + ph + 10; button("Hear it", x, yy, w, CRY, a, false); yy += 56; (void)live;
  auto text = [&](const char* head, const std::string& s) { const auto L = deskLines(s, 15.5f, w - 36); const float bh = 40 + L.size() * 21.f; if (yy + bh > y + h + 6) return; ui.box(x, yy, w, bh, 14, CARD, a); ui.text(head, x + 18, yy + 25, 13.5f, MD_SOFT, a, 0, 0, FBOLD); for (size_t i = 0; i < L.size(); i++) ui.text(L[i], x + 18, yy + 47 + i * 21, 15.5f, MD_WHITE, a, 0, 0, FBOLD); yy += bh + 10; };
  if (own) text("In the book", read(r32(d + 16), 200));
  static int of = 0; static std::string where; if (of != sp) { of = sp; where = placesOf(sp); } text("Where it lives", where.empty() ? "Not in the wild that we know of" : where);
}

static Mon boxMon;   // the one of a box that is being looked at
static void lookInto() {
  Mon& c = boxMon; c = Mon(); S.boxHeld = 0; if (S.cell < 0) return; const Mini& m = stored[S.boxNo][S.cell]; if (!m.sp) return; const u32 a = cellAt(S.boxNo, S.cell), mv = sub(a, 1), b = 0x08254784 + 28 * m.sp;
  c.sp = m.sp; c.lv = m.lv; c.held = m.held; c.t1 = r8(b + 6); c.t2 = r8(b + 7) == c.t1 ? -1 : r8(b + 7); c.name = letterCase(gtext(a + 8, 10)); c.kind = letterCase(gtext(0x08245EE0 + 11 * m.sp, 11)); c.look.shiny = m.shiny; c.look.form = m.form;
  for (int k = 0; k < 4; k++) { c.mv[k] = dec(a, mv + 4 * (k / 2)) >> 16 * (k & 1) & 0xffff; c.pp[k] = dec(a, mv + 8) >> 8 * k & 255; } S.boxHeld = c.held; if (c.held && !cell.count(c.held)) S.fresh = true;
}

static void markFollows();
static void physics() {
  const float dt = 1 / 60.f; S.t += dt;
  if (S.down) { S.held += dt; S.vx = S.vx * .55f + (S.x - S.lx) * 60 * .45f; S.vy = S.vy * .55f + (S.y - S.ly) * 60 * .45f; S.lx = S.x; S.ly = S.y; if (!S.moved && S.held > .24f && !busy()) { if (S.hit.kind == ITEM_ROW && S.where == WORLD) { S.moved = true; liftItem(S.hit.i); } else if (S.hit.kind == CELL && stored[S.boxNo][S.hit.i].sp) { S.moved = true; liftCell(S.hit.i); } } }
  S.open.to(S.shutting ? 0 : 1, dt, S.shutting ? 420 : 330, S.shutting ? 41 : 32); if (S.drag == State::PEEL) S.turn.set(cl01((S.x - S.x0) / S.pageW)); else S.turn.to(1, dt, 330, 34); S.fold.to(1, dt, 420, 38); S.big.to(1, dt, 520, 34);
  if (S.drag == State::LIFT_MON || S.drag == State::LIFT_ITEM || S.drag == State::LIFT_BOX) {
    // a card stays under the finger where it was taken; on the way from the team to a box it becomes a small picture right at the finger
    const float grip = S.drag == State::LIFT_MON && (S.page != PC || std::fabs(S.x - S.homeX) < S.homeW / 2 + 8) ? 1 : 0;
    S.liftX.to(S.x - S.gripX * grip, dt, 2600, 100); S.liftY.to(S.y - S.gripY * grip, dt, 2600, 100); }
  for (int p = 0; p < 7; p++) {
    Spring& q = S.scroll[p]; const float end = most(p);
    if (p == S.list && S.drag == State::SCROLL) { float g = S.from - (S.y - S.y0); auto soft = [&](float over) { const float d = S.listH[p]; return d * (1 - 1 / (over * .55f / d + 1)); }; q.x = g < 0 ? -soft(-g) : g > end ? end + soft(g - end) : g; q.v = 0; }
    else if (q.x < 0 || q.x > end) q.to(q.x < 0 ? 0 : end, dt, 260, 32);
    else { q.x += q.v * dt; q.v *= .967f; if (std::fabs(q.v) < 6) q.v = 0; }
  }
  if (S.drag == State::BOXES_TURN) S.boxer.x = (S.x - S.x0) / S.pageW; else S.boxer.to(0, dt, 330, 34);
  if (S.down && !S.moved && grabsMore(S.hit) && S.held > .38f && !busy()) { if (++S.again % (S.held > 1.6f ? 2 : 5) == 0) count(S.hit.i == MORE ? 1 : -1); }
  if (S.drag == State::PAGES) S.pager.x = std::clamp(S.from - (S.x - S.x0) / S.pageW, -.25f, 4.25f); else S.pager.to((float)S.pocket, dt, 330, 34);
  for (int i = 0; i < 6; i++) { S.glad[i] = std::max(0.f, S.glad[i] - dt * 1.3f); S.sad[i] = std::max(0.f, S.sad[i] - dt * 2.2f); const float d = S.m[i].hp - S.life[i], v = std::max(.35f, S.m[i].max / 50.f); S.life[i] += std::clamp(d, -v, v); }
  if (S.sayT > 0) S.sayT -= dt;
  if (S.byKeys && S.mark.kind == GOOD) { const float top = S.mark.i * 58.f, q = S.scroll[5].x; if (top < q + 10) S.scroll[5].to(std::max(0.f, top - 58), dt); else if (top + 170 > q + S.listH[5]) S.scroll[5].to(std::min(most(5), top + 170 - S.listH[5]), dt); }
  if (S.byKeys && S.mark.kind == ITEM_ROW) { const float top = S.mark.i * 58.f, q = S.scroll[S.pocket].x; if (top < q + 10) S.scroll[S.pocket].to(std::max(0.f, top - 58), dt); else if (top + 130 > q + S.listH[S.pocket]) S.scroll[S.pocket].to(std::min(most(S.pocket), top + 130 - S.listH[S.pocket]), dt); }
}

static void behindIt(int W, int H, bool world, float light) {   // what lies behind while the original is busy: the last picture of the world
  const bool steady = world && light > .97f && !busy() && !S.shown;
  if (steady) { if (++snapAge > 20 || bw != W || bh != H) {
      snapAge = 0; glBindFramebuffer(GL_FRAMEBUFFER, target); glActiveTexture(GL_TEXTURE0);
      if (!behind) glGenTextures(1, &behind);
      sheetTexture(behind, GL_LINEAR); if (bw != W || bh != H) { glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr); bw = W; bh = H; }
      glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, target == finOf ? finUp : 0, W, H); }
    return; }
  snapAge = 99;
  if (!behind || bw != W || bh != H) return;
  ui.o.clear(); ui.rect(0, 0, W / ui.k, H / ui.k, {1, 1, 1}, 1, 9, 0, 1, 0, 0, 1, 1);
  const GLuint keep = cerTex; cerTex = behind; uiFlush(target, W, H); cerTex = keep; ui.o.clear();
}

static const char* titleOf(int p) { return p == MON ? S.mon < S.n ? S.m[S.mon].kind.c_str() : "" : p == PCMON ? boxMon.kind.c_str() : p == SAVING ? "Save" : p == HERO ? "Trainer" : p == OPTIONS ? "Options" : p == DEX ? "Pok\u00e9dex" : p == SHOP ? "Shop" : p == PC ? "Boxes" : ""; }
static void paneView(int p, float x, float y, float w, float h, float a, bool live) {   // what takes the place of the bag for a while
  if (p == MON) { if (S.mon < S.n) monView(S.m[S.mon], S.mon, x, y, w, h, a, live); } else if (p == PCMON) monView(boxMon, -1, x, y, w, h, a, live);
  else if (p == SAVING) saveView(x, y, w, h, a, live); else if (p == HERO) cardView(x, y, w, h, a); else if (p == OPTIONS) optionView(x, y, w, h, a, live);
}
static void homeView(int p, float x, float y, float w, float h, float a, bool live) { if (p == PC) boxView(x, y, w, h, a, live); else bagView(x, y, w, h, a, live); }

static void draw(GLuint fin, int W, int H, bool world, float light) {
  if (!S.on && S.coming) { ui.o.clear(); ui.ox = ui.oy = ui.skew = 0; ui.W = W; ui.H = H; ui.k = 1; ui.rect(0, 0, W, H, {.012f, .027f, .042f}, 1, 0, .0001f, 1); uiFlush(fin, W, H); ui.o.clear(); return; }
  if (!S.on || S.shown) return;
  target = fin; TW = W; TH = H; ui.o.clear(); ui.ox = ui.oy = ui.skew = 0; ui.W = W; ui.H = H; ui.k = hostK > 0 ? hostK : W < H ? W / 466.f : H / 669.f;
  if (gy > GS * .7f) { glyphs.clear(); gx = gy = 2; gh = 0; }
  const float w = S.w = W / ui.k, h = S.h = H / ui.k; physics(); mugT++; mugLeft = 8; if (S.page == PCMON || S.last == PCMON) { if (S.page == PCMON) lookInto(); }
  if (S.fresh || !atlas) pictures();
  behindIt(W, H, world, light); boxes.clear();
  const float a = cl01(S.open.x); const bool live = !S.shutting && !(S.leave > 0), carry = S.drag == State::LIFT_ITEM;
  box(0, 0, w, h, OUTSIDE, 0);
  const float pull = S.drag == State::SHEET ? std::max(0.f, S.y - S.y0) : 0;
  ui.rect(0, 0, w, h, {.025f, .055f, .085f}, S.where == WORLD ? .80f * a : S.shutting ? a : 1, 0, .0001f, w / h);
  const float dy = (1 - S.open.x) * 60 + pull; shiftY = dy;
  const float q = cl01(S.turn.x); const bool wide = w > 560, book = S.page == DEX || S.page == DEXMON, wasBook = S.last == DEX || S.last == DEXMON;
  // the pane beside or under the team: how much of it is there, and which
  const float pane = aside(S.page) ? aside(S.last) ? 1 : q : aside(S.last) ? 1 - q : 0; const int which = aside(S.page) ? S.page : S.last;
  const float bk = book ? wasBook ? 1 : q : wasBook ? 1 - q : 0;   // the book lies over all of it
  const int home = root(); const bool homeLive = live && !aside(S.page) && !book;
  const float m = wide ? std::max(22.f, std::max(safe[0], std::max(safe[1], safe[3]))) : 12, end = std::max(wide ? m : 20.f, safe[3]);
  const float right = cam[2] > cam[0] ? std::min(w - m - 6, cam[0] - 8) : w - m - 6;   // on the closed phone the camera sits in the upper right corner
  const bool bar_ = S.where == WORLD; const float bar = bar_ ? wide ? 56 : 54 : -14;
  auto head = [&](const std::string& s, float x, float y, float room, V3 c, float a) { words(s, x, y, 22, c, a, 0, room); };
  const std::string bagHead = S.aim ? "For whom?" : "Bag"; const float under = a * (1 - bk);
  if (under > .01f) {
    const bool on_ = live && !book;
    if (wide) {
      const float mid = w * .47f, hh = h - 2 * m - bar - 14 - 38, x = mid + 9, cw = w - m - x, y = m + 38 + dy;
      if (home == SHOP) { head("Shop", m + 62, m + 24 + dy, 160, MD_WHITE, under); ui.text(coins(purse()), mid - 14, m + 24 + dy, 20, MD_CYAN, under, 2, 0, FBOLD); goodsView(m, y, mid - m - 9, hh, under, on_); }
      else { head(S.where == FIGHT && S.aim ? "For whom?" : "Pok\u00e9mon", m + 62, m + 24 + dy, 220, MD_WHITE, under); teamView(m, y, mid - m - 9, hh, 1, false, under, on_); }
      if (pane < .99f) { head(home == PC ? "Boxes" : bagHead, x + 4, m + 24 + dy, 200, S.aim ? MD_CYAN : MD_WHITE, under * (1 - pane)); homeView(home, x, y, cw, hh, under * (1 - pane), homeLive); flush(); }
      if (pane > .01f) { const float X = x + (1 - pane) * (cw + 30), f = under * cl01(pane * 2); ui.box(X, m - 6 + dy, 42, 38, 11, pressed(BACK, 0) ? CARD_ON : CARD, f); ui.sign(SG_LEFT, X + 21, m + 13 + dy, 8, MD_WHITE, f); if (on_ && aside(S.page)) box(X - 6, m - 12, 60, 52, BACK, 0); head(titleOf(which), X + 54, m + 24 + dy, cw - 60, MD_WHITE, f); S.pageW = cw + 30; paneView(which, X, y, cw, hh, f, on_ && aside(S.page)); }
      if (bar_) tiles(m, h - m - bar + dy, w - 2 * m, bar, 4, 2, under, on_);
    } else {
      const float top = std::max(58 + std::max(8.f, safe[1]), cam[3] + 4), cw = w - 2 * m;
      if (home == SHOP) {
        const float hh = h - top - end - 10, up = std::round(hh * .47f); goodsView(m, top + dy, cw, up, under, on_); bagView(m, top + up + 12 + dy, cw, hh - up - 12, under, on_);
        ui.text(coins(purse()), right, std::max(8.f, safe[1]) + 28 + dy, 20, MD_CYAN, under, 2, 0, FBOLD);
      } else {
        const float th = 2 * 96 + 7, y = top + th + 14, hh = h - y - bar - 12 - end; teamView(m, top + dy, cw, th, 3, true, under, on_);
        if (pane < .99f) { homeView(home, m, y + dy, cw, hh, under * (1 - pane), homeLive); flush(); }
        if (pane > .01f) { S.pageW = cw + 30; paneView(which, m + (1 - pane) * (cw + 30), y + dy, cw, hh, under * cl01(pane * 2), on_ && aside(S.page)); }
        if (bar_) tiles(m, h - bar - end + dy, cw, bar, 4, 2, under, on_);
      }
      const std::string t = S.aim ? "For whom?" : pane > .5f ? titleOf(which) : home == SHOP ? "Shop" : home == PC ? "Pok\u00e9mon and boxes" : "Pok\u00e9mon and bag"; head(t, 66, std::max(8.f, safe[1]) + 28 + dy, right - 66 - (home == SHOP ? 100 : 0), S.aim ? MD_CYAN : MD_WHITE, under);
    }
    flush();
  }
  if (bk > .01f) {
    const float f = a * bk, top = (wide ? m + 38 : std::max(58 + std::max(8.f, safe[1]), cam[3] + 4)) + dy, hh = h - top - end + dy, slip = (1 - bk) * 50; const std::string sum = std::to_string(S.ownN) + " caught, " + std::to_string(S.seenN) + " seen";
    ui.rect(0, 0, w, h, {.025f, .055f, .085f}, (wasBook && book ? .0f : .0f), 0, .0001f, w / h);
    if (wide) {
      const float mid = w * .56f; head("Pok\u00e9dex", m + 62 + slip, m + 24 + dy, 160, MD_WHITE, f); ui.text(sum, mid - 12 + slip, m + 23 + dy, 14.5f, MD_SOFT, f, 2, 0, FBOLD);
      bookView(m + slip, top, mid - m - 9, hh, f, live && book); int sp = 0; for (int k = 1; k < 412 && !sp; k++) if (S.leaf > 0 && (k < 252 || k > 276) && nationalOf(k) == S.leaf) sp = k;
      if (sp) head(letterCase(gtext(0x08245EE0 + 11 * sp, 11)), mid + 13 + slip, m + 24 + dy, 260, MD_WHITE, f); leafView(mid + 9 + slip, top, w - m - mid - 9, hh, f, live && book);
    } else {
      const float lf = S.page == DEXMON ? S.last == DEX ? q : 1 : S.last == DEXMON && S.page == DEX ? 1 - q : 0, cw = w - 2 * m; int sp = 0; for (int k = 1; k < 412 && !sp; k++) if (S.leaf > 0 && (k < 252 || k > 276) && nationalOf(k) == S.leaf) sp = k;
      if (lf < .99f) bookView(m + slip - lf * w * .3f, top, cw, hh, f * (1 - lf), live && S.page == DEX);
      if (lf > .01f) { S.pageW = w; leafView(m + (1 - lf) * w, top, cw, hh, f * cl01(lf * 2), live && S.page == DEXMON); } else S.pageW = w;
      head(lf > .5f && sp ? letterCase(gtext(0x08245EE0 + 11 * sp, 11)) : "Pok\u00e9dex", 66, std::max(8.f, safe[1]) + 28 + dy, right - 66 - (lf < .5f ? 150 : 0), MD_WHITE, f); if (lf < .5f) ui.text(sum, right, std::max(8.f, safe[1]) + 27 + dy, 14, MD_SOFT, f, 2, 0, FBOLD);
    }
    flush();
  }
  shiftY = 0;
  {   // the way out, or back, at the upper left
    const bool one = !wide ? aside(S.page) || book : book; const float tx = wide ? std::max(22.f, safe[0]) : 12, ty = wide ? m - 6 : std::max(8.f, safe[1]); const bool d = one ? pressed(BACK, 1) : pressed(OUTSIDE, 1);
    ui.box(tx, ty + dy, 42, 40, 12, d ? CARD_ON : CARD, a); ui.sign(one ? SG_LEFT : SG_CLOSE, tx + 21, ty + 20 + dy, one ? 8 : 7.5f, MD_WHITE, a); if (live) box(tx - 8, ty - 8, 62, 60, one ? BACK : OUTSIDE, 1);
  }
  // what is in the hand
  if (carry) {
    int over = -1; for (auto& b : boxes) if (b.kind == MON_CARD && S.x >= b.x - 4 && S.y >= b.y - 4 && S.x < b.x + b.w + 4 && S.y < b.y + b.h + 4) over = b.i;
    if (over != S.over) { S.over = over; if (over >= 0) tick(); }
    const float z = 1 + .25f * S.big.x, x = S.liftX.x, y = S.liftY.x - 34 * S.big.x; ui.disc(x + 2, y + 7, 34 * z, {0, 0, 0}, .35f); ui.disc(x, y, 32 * z, over >= 0 ? MD_CYAN : CARD_ON, .97f); thing(S.cargo.id, x, y, 46 * z, 1);
    if (over >= 0) { const std::string s = forMon(S.cargo.id) ? "Use" : "Give"; const float q = ui.width(s, 14, FBOLD) + 20; ui.box(x - q / 2, y - 32 * z - 30, q, 24, 9, MD_CYAN, 1); ui.text(s, x, y - 32 * z - 13, 14, MD_INK, 1, 1, 0, FBOLD); }
  } else S.over = -1;
  if (S.carryBox >= 0 && S.cell >= 0) {   // a creature out of a box
    if (S.drag != State::LIFT_BOX) { S.liftX.to(S.mark.x + S.mark.w / 2, 1 / 60.f, 900, 60); S.liftY.to(S.mark.y + S.mark.h * .4f, 1 / 60.f, 900, 60); }
    const Mini& c = stored[S.carryBox][S.cell]; const float z = 34 + 6 * S.big.x, x = S.liftX.x, y = S.liftY.x - 26 * S.big.x; ui.disc(x + 2, y + 8, z, {0, 0, 0}, .4f); ui.disc(x, y, z, CARD_ON, .97f); mug(c.egg ? 412 : c.sp, c.shiny, c.form, x, y - 2, 64, 1);
  }
  if (S.page == PC && S.drag == State::LIFT_MON && S.lift >= 0) {   // one of the team over the box
    float l = 1e9f, r = 0, t = 1e9f, b = 0; for (int j = 0; j < 6; j++) { l = std::min(l, slot[j][0] - slot[j][2] / 2); r = std::max(r, slot[j][0] + slot[j][2] / 2); t = std::min(t, slot[j][1] - slot[j][3] / 2); b = std::max(b, slot[j][1] + slot[j][3] / 2); }
    if (S.liftX.x < l - 20 || S.liftX.x > r + 20 || S.liftY.x > b + 14) { const float x = S.liftX.x, y = S.liftY.x - 26; ui.disc(x + 2, y + 8, 40, {0, 0, 0}, .4f); ui.disc(x, y, 40, CARD_ON, .97f); face(S.lift, x, y - 2, 64, 1); }
  }
  if (S.page == PC && S.drag != State::NONE && (S.drag == State::LIFT_BOX || S.drag == State::LIFT_MON)) {   // held at the side of the box: the next box comes
    float l = 1e9f, r = 0, t = 0; for (auto& b : boxes) if (b.kind == CELL) { l = std::min(l, b.x); r = std::max(r, b.x + b.w); t = t ? std::min(t, b.y) : b.y; }
    int side = S.y < t ? 0 : S.x > r - 22 && S.x < r + 30 ? 1 : S.x < l + 22 && S.x > l - 16 ? -1 : 0; if (!side) S.leftEdge = true; else if (!S.leftEdge) side = 0;   // lifted right at the side: nothing turns before it was away from there
    for (auto& b : boxes) if (b.kind == TURN && S.x >= b.x && S.y >= b.y && S.x < b.x + b.w && S.y < b.y + b.h) side = b.i ? 1 : -1;
    if (!side) S.edge = 0; else if ((S.edge += 1 / 60.f) > .55f) { S.edge = -.35f; const int c = S.cell; turnBox(side); S.cell = c; }
  } else { S.edge = 0; S.leftEdge = false; }
  if (busy() && !S.shutting && job.all++ > 14) { const float q = T * 7; for (int i = 0; i < 3; i++) ui.disc(w / 2 - 14 + 14 * i, h - 24, 3.6f, MD_WHITE, .35f + .5f * std::max(0.f, std::sin(q - i * .8f))); }
  if (S.sayT > 0) { const float q = cl01(S.sayT * 4) * cl01((2.2f - S.sayT) * 8), tw = std::min(w - 24, ui.width(S.say, 16, FBOLD) + 40), y = h - (bar_ ? 128 : 74) - std::max(20.f, safe[3]) + (1 - q) * 20; ui.box((w - tw) / 2, y + 2, tw, 42, 14, {0, 0, 0}, .35f * q); ui.box((w - tw) / 2, y, tw, 42, 14, {.94f, .97f, .98f}, q); words(S.say, w / 2, y + 27, 16, MD_INK, q, 1, tw - 24); }
  flush(); markFollows();
  if (S.shutting && S.open.x < .02f && !busy()) { S.on = false; S.keys = 0; }
}
}  // namespace palm
