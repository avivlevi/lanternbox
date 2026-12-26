// The program's own settings (what is in them: settings.h), and the names of keys beside the buttons of a fight. Included by engine.cpp.
// The phone uses all of it too: the settings with fingers, the names of buttons while a controller plays.

// ---- names of keys beside the fight's buttons (fightui.h asks for them) ----
static std::string deskHint[8];
void engineDeskHints(const char* const h[8]) {
  for (int i = 0; i < 8; i++) deskHint[i] = h ? h[i] : "";
}

// a small light cap with the name of a key, its middle at x, y
static void deskCap(const std::string& s, float x, float y, float size, float a) {
  if (s.empty()) return;
  const float h = size * 1.55f, w = std::max(h, ui.width(s, size, FBOLD) + size * .9f);
  ui.box(x - w / 2, y - h / 2 + 1.5f, w, h, h * .28f, {0, 0, 0}, .35f * a);
  ui.box(x - w / 2, y - h / 2, w, h, h * .28f, {.95f, .97f, .98f}, a);
  ui.text(s, x, y + size * .36f, size, MD_INK, a, 1, 0, FBOLD);
}

// ---- the program's own menu ----
// Before a game file is chosen there is no engine yet, only this drawing
static void rtGL();
void engineDeskGL(const char* assets) {
  assetDir = assets;   // the first page has letters before any game is there
  rtGL();
}

struct DeskBox { float x, y, w, h; DeskHit hit; };
static std::vector<DeskBox> deskBoxes;   // what can be pressed, in pixels, as last drawn
static void deskBox(float x, float y, float w, float h, DeskHit hit) { deskBoxes.push_back({x * ui.k, y * ui.k, w * ui.k, h * ui.k, hit}); }
DeskHit engineDeskAt(float x, float y) {
  for (auto b = deskBoxes.rbegin(); b != deskBoxes.rend(); ++b) if (x >= b->x && y >= b->y && x < b->x + b->w && y < b->y + b->h) return b->hit;   // the last drawn lies on top
  return {};
}

static void deskStart(int W, int H, float k) {
  ui.o.clear();
  ui.ox = ui.oy = 0;
  if (gy > GS * .7f) { glyphs.clear(); gx = gy = 2; gh = 0; }
  ui.W = W;
  ui.H = H;
  ui.k = k > 0 ? k : std::max(.5f, std::min(W / 900.f, H / 660.f));
}

static const V3 DESK_ROW{.095f, .165f, .235f}, DESK_LOW{.56f, .90f, .93f};
static void deskRow(const DeskRow& r, int i, bool on, float x, float y, float w, float h, float z, float a) {
  const float mid = y + h / 2, R = x + w - 16;
  const V3 ink = on ? MD_INK : MD_WHITE, soft = on ? MD_INK : DESK_LOW;
  if (r.kind != DeskRow::PLAIN) {
    ui.slab(x, y, w, h, 7, 2, on ? MD_CYAN : DESK_ROW, a);
    deskBox(x, y - 2, w, h + 4, {i, -1, 0, false});
  }
  float end = R;
  if (r.kind == DeskRow::SWITCH) {
    const float sw = 42, sh = 20, sx = R - sw, sy = mid - sh / 2;
    ui.slab(sx, sy, sw, sh, 5, 3, r.on ? (on ? MD_INK : MD_CYAN) : V3{.20f, .28f, .35f}, a);
    ui.slab(r.on ? sx + sw - 24 : sx + 3, sy + 3, 21, sh - 6, 3.6f, 2, r.on ? (on ? MD_CYAN : MD_INK) : V3{.62f, .70f, .76f}, a);
    end = sx - 10;
    ui.text(r.value, end, mid + z * .36f, z * .92f, r.on ? soft : on ? MD_INK : MD_SOFT, a, 2, 0, FBOLD);
    end -= ui.width(r.value, z * .92f, FBOLD);
  } else if (r.kind == DeskRow::CHOICE || r.kind == DeskRow::STEPS) {
    const float room = r.kind == DeskRow::STEPS ? 116 : std::max(70.f, ui.width(r.value, z * .92f, FBOLD) + 10);
    ui.sign(SG_RIGHT, R - 6, mid, 5.5f, soft, a);
    ui.sign(SG_LEFT, R - 26 - room, mid, 5.5f, soft, a);
    deskBox(R - 26, y - 2, 42, h + 4, {i, -1, 1, false});
    deskBox(R - 46 - room, y - 2, 40, h + 4, {i, -1, -1, false});
    const float cx = R - 16 - room / 2;
    if (r.kind == DeskRow::CHOICE) ui.text(r.value, cx, mid + z * .34f, z * .92f, soft, a, 1, 0, FBOLD);
    else {
      const float one = (room - 8) / std::max(1, r.steps);
      for (int s = 0; s < r.steps; s++) ui.slab(cx - room / 2 + 4 + one * s, mid - 6, one - 2, 12, 3, 1, s < r.step ? soft : on ? V3{.16f, .60f, .66f} : V3{.20f, .28f, .35f}, a);
    }
    end = R - 40 - room;
  } else if (r.kind == DeskRow::ACTION) {
    ui.sign(SG_RIGHT, R - 6, mid, 4.6f, on ? MD_INK : MD_SOFT, a * .8f);
    end = R - 20;
    if (!r.value.empty()) { ui.text(r.value, end, mid + z * .34f, z * .92f, soft, a, 2, 0, FBOLD); end -= ui.width(r.value, z * .92f, FBOLD) + 6; }
  } else {
    ui.text(r.value, R, mid + z * .34f, z * .92f, MD_WHITE, a, 2, 0, FBOLD);
    end -= ui.width(r.value, z * .92f, FBOLD) + 6;
  }
  const float tw = ui.width(r.text, z, FBOLD), room = end - 6 - (x + 18);
  ui.text(r.text, x + 18, mid + z * .36f, z, r.kind == DeskRow::PLAIN ? MD_SOFT : ink, a, 0, 0, FBOLD, MD_INK, std::min(1.f, std::max(.6f, room / std::max(1.f, tw))));
}

// lines no wider than the panel
static std::vector<std::string> deskLines(const std::string& s, float size, float w) {
  std::vector<std::string> o;
  std::string line, word;
  auto flush = [&] { if (!line.empty()) o.push_back(line); line.clear(); };
  auto add = [&] {
    if (word.empty()) return;
    if (!line.empty() && ui.width(line + " " + word, size, FBOLD) > w) flush();
    line += (line.empty() ? "" : " ") + word;
    word.clear();
  };
  for (char c : s) { if (c == ' ' || c == '\n') { add(); if (c == '\n') flush(); } else word += c; }
  add();
  flush();
  return o;
}

void engineDeskDraw(GLuint target, int W, int H, const DeskPanel& p) {
  deskStart(W, H, p.k);
  deskBoxes.clear();
  const float w = W / ui.k, h = H / ui.k, a = ease(cl01(p.in)), slide = (1 - a) * 14;
  if (p.solid) ui.grad(0, 0, w, h, {.10f, .19f, .27f}, 1, {.03f, .06f, .10f}, 1, 0, .001f, w / h);
  else ui.rect(0, 0, w, h, {.02f, .04f, .07f}, .58f * a, 0, .001f, w / h);
  const bool all = p.r <= p.l;
  const float L = all ? 0 : p.l / ui.k, T0 = all ? 0 : p.t / ui.k, R = all ? w : p.r / ui.k, B = all ? h : p.b / ui.k;
  const float pw = std::min(R - L - 16, 640.f), x = (L + R - pw) / 2, in = 14;
  const int n = (int)p.rows.size(), most = std::max(n, p.most);
  const bool tabs = !p.tabs.empty();

  const auto note = deskLines(p.note, 15, pw - 2 * in - 12);
  const float head = 50, tabH = tabs ? 46 : 0, noteH = note.empty() ? 0 : note.size() * 21.f + 12, helpH = tabs ? 40 : 12;
  const float rh = std::max(26.f, std::min(48.f, (B - T0 - 12 - head - tabH - noteH - helpH) / std::max(1, most))), z = std::min(17.f, rh * .42f);
  const float ph = head + tabH + noteH + rh * most + helpH, y = std::max(T0 + 4, (T0 + B - ph) / 2) + slide;
  deskBox(0, 0, w, h, {-1, -1, 0, true});   // beside the panel: away with it
  deskBox(x, y, pw, ph, {});
  ui.box(x + 3, y + 5, pw, ph, 10, {0, 0, 0}, .30f * a);
  ui.box(x, y, pw, ph, 10, MD_INK, .97f * a);
  ui.text(p.title, x + in + 4, y + 33, 22, MD_WHITE, a, 0, 0, FBOLD);
  if (!p.foot.empty()) ui.text(p.foot, x + pw - 52, y + 31, 12.5f, MD_SOFT, a, 2, 0, FBOLD);
  ui.sign(SG_CLOSE, x + pw - 26, y + 26, 7, MD_SOFT, a);
  deskBox(x + pw - 50, y, 50, head, {-1, -1, 0, true});

  if (tabs) {   // every tab has its sign; where there is no room only the open one has its name
    const int m = (int)p.tabs.size();
    static const int SIGN[] = {SG_HOME, SG_PAD, SG_CLAW, SG_GRASS, SG_PICTURE, SG_FILES};
    float full = 0;
    for (auto& q : p.tabs) full += ui.width(q.name, 14.5f, FBOLD) + 48;
    const bool names = full <= pw - 2 * in;
    const float ty = y + head, th = 36, open = names ? 0 : ui.width(p.tabs[p.tab].name, 14.5f, FBOLD) + 50, one = names ? 0 : (pw - 2 * in - open) / std::max(1, m - 1), extra = names ? (pw - 2 * in - full) / m : 0;
    float tx = x + in;
    for (int i = 0; i < m; i++) {
      const bool on = i == p.tab, named = names || on;
      const float nw = ui.width(p.tabs[i].name, 14.5f, FBOLD), tw = names ? nw + 48 + extra : on ? open : one;
      if (on) ui.slab(tx, ty, tw, th, 7, 2, p.at < 0 ? MD_CYAN : V3{.13f, .40f, .48f}, a);
      const V3 c = on ? (p.at < 0 ? MD_INK : MD_WHITE) : MD_SOFT;
      const float all_ = named ? nw + 24 : 16, sx = tx + (tw - all_) / 2 + 8;
      ui.sign(SIGN[p.tabs[i].sign], sx, ty + th / 2, 8, c, a);
      if (named) ui.text(p.tabs[i].name, sx + 16, ty + th / 2 + 5.2f, 14.5f, c, a, 0, 0, FBOLD);
      deskBox(tx, ty - 4, tw, th + 8, {-1, i, 0, false});
      tx += tw;
    }
    ui.rect(x + in, ty + th + 3, x + pw - in, ty + th + 4.4f, MD_CYAN, .75f * a, 0, .02f, 60);
  } else ui.rect(x + in, y + head - 4, x + pw - in, y + head - 2.6f, MD_CYAN, .75f * a, 0, .02f, 60);

  float ry = y + head + tabH;
  for (size_t i = 0; i < note.size(); i++) ui.text(note[i], x + in + 4, ry + 18 + i * 21, 15, MD_SOFT, a, 0, 0, FBOLD);
  ry += noteH;
  for (int i = 0; i < n; i++) deskRow(p.rows[i], i, i == p.at && p.rows[i].kind != DeskRow::PLAIN, x + in, ry + rh * i + 2, pw - 2 * in, rh - 4, z, a);
  if (tabs && !p.help.empty()) {
    const float hw = ui.width(p.help, 13, FBOLD), room = pw - 2 * in - 8;
    ui.text(p.help, x + in + 4, y + ph - 15, 13, MD_SOFT, a, 0, 0, FBOLD, MD_INK, std::min(1.f, std::max(.72f, room / hw)));
  }
  uiFlush(target, W, H, true);
  ui.o.clear();
}

void engineDeskLine(GLuint target, int W, int H, const char* s, float a, bool middle, float k, float bottom) {
  deskStart(W, H, k);
  const float z = middle ? 16 : 14, w = ui.width(s, z, FBOLD) + (middle ? 40 : 24), h = (H - bottom) / ui.k, bh = middle ? 34 : 26, x = middle ? (W / ui.k - w) / 2 : 12, y = middle ? h - 74 : h - 38;
  if (middle) { ui.slab(x + 1, y + 2, w, bh, 7, 2, {0, 0, 0}, .25f * a); ui.slab(x, y, w, bh, 7, 2, MD_INK, .92f * a); ui.rect(x + 2, y + bh - 2, x + w - 8, y + bh - .4f, MD_CYAN, a, 0, .02f, 60); }
  else ui.box(x, y, w, bh, 6, MD_INK, .82f * a);
  ui.text(s, x + w / 2, y + bh / 2 + z * .35f, z, MD_WHITE, a, 1, 0, FBOLD);
  uiFlush(target, W, H, true);
  ui.o.clear();
}

void engineDeskBack(GLuint target, int W, int H, float x, float y, float k) {
  deskStart(W, H, k);
  x /= ui.k;
  y /= ui.k;
  ui.slab(x + 1, y + 2, 84, 34, 7, 2, {0, 0, 0}, .25f);
  ui.slab(x, y, 84, 34, 7, 2, MD_INK, .90f);
  ui.rect(x + 1, y + 32, x + 77, y + 33.6f, MD_CYAN, .9f, 0, .02f, 60);
  ui.sign(SG_BACK, x + 20, y + 17, 7.5f, MD_CYAN, 1);
  ui.text("Back", x + 34, y + 22.4f, 15, MD_WHITE, 1, 0, 0, FBOLD);
  uiFlush(target, W, H, true);
  ui.o.clear();
}
