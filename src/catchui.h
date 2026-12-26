// What a catch writes on the screen: the page about a kind never caught before, the buttons below the list, and where the creature goes. See catch.h.
// Included by ceremony.h, before cerList() and cerOver().
static const V3 CT_GOLD{1.f, .80f, .30f}, CT_PLATE{.17f, .26f, .34f};
static void ctBallUi(float x, float y, float size, float rot) {   // the original's ball, turned round its middle
  const float u0 = (192 + 16 * ct.lid) / 256.f, u1 = u0 + 16 / 256.f, v = 16.f / cerH, z = size / 2, c = std::cos(rot), s = std::sin(rot);
  const float X[4] = {-z, z, z, -z}, Y[4] = {z, z, -z, -z}, U_[4] = {u0, u1, u1, u0}, V_[4] = {v, v, 0, 0};
  Vtx q[4];
  for (int i = 0; i < 4; i++) {
    const float px = x + X[i] * c - Y[i] * s, py = y + X[i] * s + Y[i] * c;
    q[i] = {{(px * ui.k + ui.ox) / ui.W * 2 - 1, 1 - (py * ui.k + ui.oy) / ui.H * 2, 0}, {9, 0, 1}, {U_[i], V_[i]}, {1, 1, 1, 1}};
  }
  for (int i : {0, 1, 2, 0, 2, 3}) ui.o.push_back(q[i]);
}

// ---------- the panel: beside the world, or below it when the picture is tall ----------
struct CtRoom { float X, R, y, s; };
static CtRoom ctRoom(float w, float h, float u, float need, float up, V3 line) {   // u: how far it has come in; need: how high it is; up: how much of that is above the middle
  if (h <= w * 1.18f) {
    const float s = std::min(w / 951, h / 669), T = std::min(std::min(1.f, w / 951), (h - 52 * s) / 560), l = h * .15f;
    const float W = std::min(w * .455f, std::max(w * .36f, 440 * T)), x = w - W * u, a = x + l * .7f, b = x - l * .3f;
    cerQuad(a, a + w, b, b + w, 0, h, MD_INK, .86f); cerQuad(a, a + 5 * s, b, b + 5 * s, 0, h, MD_CYAN, 1);
    return {a + 22 * T, x + W - 34 * T, h * .5f - up * T, T};
  }
  const float s = w / 466, top = h * .40f + h * .62f * (1 - u);
  float P[8] = {0, h * 1.7f, w, h * 1.7f, w, top - 22 * s, 0, top + 22 * s}, Q[8] = {0, top + 26 * s, w, top - 18 * s, w, top - 22 * s, 0, top + 22 * s};
  ui.free4(P, MD_INK, .90f, 0, .0005f, 1); ui.free4(Q, line, 1, 0, .0005f, 1);
  return {30 * s, w - 30 * s, top + 44 * s, std::min(s, (h * .60f - 60 * s) / need)};
}

// ---------- the buttons below the list ----------
static void ctButton(const char* word, float x, float y, float W, float s, float a, bool main, float* spot, float w, float h) {
  const float H = 48 * s, beat = .5f + .5f * std::sin(rt.readyT * 4);
  if (main) ui.slab(x, y, W, H, H * .30f, 2, mixv(MD_CYAN, MD_WHITE, .25f * beat), a);
  else ui.slab(x, y, W, H, H * .30f, 2, {.24f, .36f, .46f}, a);
  ui.text(word, x + W / 2, y + H * .68f, (main ? 24 : 18) * s, main ? MD_INK : MD_WHITE, a, 1, 0, FBOLD);
  if (rt.go || rt.phase != P_WIN || ct.send >= 0) return;
  spot[0] = x / w; spot[1] = y / h; spot[2] = (x + W) / w; spot[3] = (y + H) / h;
}
static void ctButtons(float X, float R, float y, float s, float out, float w, float h) {
  const float a = cl01(rt.readyT / .25f) * (1 - out); if (a <= 0) return;
  const float gap = 12 * s, W = std::min(R - X, 400 * s), name = W * .40f;
  ctButton("Continue", ctCanName() ? R - W + name + gap : R - std::min(W, 300 * s), y, ctCanName() ? W - name - gap : std::min(W, 300 * s), s, a, true, cerBtn, w, h);
  if (ctCanName()) ctButton("Nickname", R - W, y, name, s, a, false, cerNick, w, h);
  if (ctCanName() && !deskHint[6].empty()) deskCap(deskHint[6], R - W + 4 * s, y, 12 * s, a);   // on a computer: the key for it
}

// ---------- a kind never caught before: its whole page beside the creature itself ----------
static std::string ctNo(int sp) { char b[16]; snprintf(b, 16, "No. %03d", r16(0x08251FEE + 2 * (sp - 1))); return b; }
static void ctPage(float w, float h, float t, float out) {
  const float u = cerOut((t - .75f) / .35f) * (1 - out * out); if (u <= 0) return;
  std::string all; for (auto& q : gtalk(r32(dexRow(rt.foe.sp) + 16), 300)) for (char c : q + " ") all += c == '\n' ? ' ' : c;
  // The narrow screen gives the page little height, and its lines are long: there everything moves up as far as the words allow, and all of it can be larger
  const bool tall = h > w * 1.18f; const float unit = w / 466; const int rows = tall ? (int)cerLines(all, w - 60 * unit, 19 * unit).size() : 0;
  const float low = tall ? 219 + 27 * rows + 14 : 392, last = tall ? low + 38 : 456;
  const CtRoom p = ctRoom(w, h, u, tall ? last + 50 : 520, 262, MD_CYAN); const float s = p.s, X = p.X, R = p.R, y = p.y;
  auto in = [&](float d) { return cerOut((t - d) / .32f); };
  const int sp = rt.foe.sp; const u32 e = dexRow(sp); const V3 pale{.56f, .92f, .95f};
  float a = in(.95f); const char* news = "New in the Pok\u00e9dex"; const float tw = ui.width(news, 17 * s, FBOLD) + 30 * s;
  ui.slab(X, y, tw, 30 * s, 8 * s, 2, {.93f, .66f, .18f}, a); ui.text(news, X + tw / 2, y + 21 * s, 17 * s, MD_INK, a, 1, 0, FBOLD);
  a = in(1.05f);
  cerText(letterCase(rt.foe.name), X + 24 * (1 - a), y + 88 * s, 50 * s, MD_WHITE, a, 0, R - X - 100 * s);
  ui.text(ctNo(sp), R, y + 86 * s, 21 * s, pale, a, 2, 0, FBOLD);
  cerText(letterCase(gtext(e, 12)) + " Pok\u00e9mon", X + 2 * s, y + 116 * s, 18 * s, MD_SOFT, in(1.15f), 0, R - X);
  a = in(1.3f); float x = X + 17 * s; const float ty = y + 153 * s;
  for (int type : {rt.foe.t1, rt.foe.t2}) if (type >= 0) {
    ui.dia(x, ty, 17 * s, 3 * s, typeCol(type), a); ui.diaRim(x, ty, 17 * s, 3 * s, 2, MD_WHITE, a); ui.sign(type, x, ty, 8 * s, MD_WHITE, a); x += 42 * s;
  }
  const int inch = (int)std::lround(r16(e + 12) * 3.937f); char b[40];
  snprintf(b, 40, "%d'%02d\"", inch / 12, inch % 12); ui.text(b, R - 118 * s, y + 160 * s, 20 * s, MD_WHITE, a, 2, 0, FBOLD);
  snprintf(b, 40, "%.1f lbs.", r16(e + 14) * .220462f); ui.text(b, R, y + 160 * s, 20 * s, MD_WHITE, a, 2, 0, FBOLD);
  a = in(1.5f); ui.rect(X, y + 188 * s, R, y + 189.4f * s, MD_WHITE, .18f * a, 0, .0001f, 1);
  float yy = y + 219 * s; for (auto& l : cerLines(all, R - X, 19 * s)) { ui.text(l, X, yy, 19 * s, MD_WHITE, a, 0, 0, FBOLD); yy += 27 * s; }
  a = in(2.0f); const int n = ctCaughtKinds(); const float f = ease((t - 2.3f) / .6f), full = (n - 1 + f) / (float)CT_KINDS, by = y + low * s;
  ui.text("Caught so far", X, by, 16 * s, MD_SOFT, a, 0, 0, FBOLD); ui.text(std::to_string(n - (f < 1)) + " of " + std::to_string(CT_KINDS), R, by, 19 * s, {1.f, .86f, .45f}, a, 2, 0, FBOLD);
  slabBar(X, by + 11 * s, R - X, 11 * s, full, full, CT_GOLD, a);
  ctButtons(X, R, y + last * s, s, out, w, h);
}

// ---------- the small drawings of the team and of the box ----------
// Out of the player's own game file, in the ceremonies' picture below the large ones: eight in a row, the team first.
static int monSp(u32 m) { return dec(m, sub(m, 0)) & 0x1FF; }
static void icoPut(std::vector<u32>& o, int n, int sp) {
  if (sp <= 0 || sp > 411) return;
  const u32 a = icoAt(sp), p = 0x083D3740 + 32 * (r8(0x083D3E80 + sp) % 3); if (a >> 24 != 8 && a >> 24 != 9) return;
  for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) {
    const int v = r8(a + ((y >> 3) * 4 + (x >> 3)) * 32 + (y & 7) * 4 + ((x & 7) >> 1)) >> (4 * (x & 1)) & 15;
    if (v) o[(64 + n / 8 * 32 + y) * 256 + n % 8 * 32 + x] = bgr(r16(p + 2 * v));
  }
}
static int ctIcons(std::vector<u32>& o) {     // how high the picture is now
  if (ct.send < 0) return 64;
  o.resize(256 * 256, 0);
  for (int i = 0; i < 6 && i < r8(0x02024029); i++) icoPut(o, i, monSp(PARTY + 100 * i));
  if (!ct.team) for (int i = 0; i < 30; i++) if (pcHas(ct.box, i)) icoPut(o, 8 + i, monSp(pcMon(ct.box, i)));
  return 256;
}
static void ctIco(int n, float x, float y, float size, float a) {   // x, y: middle; whole dots only
  const float k = ui.k, z = 32 * std::max(1.f, std::floor(size * k / 32 + .3f)), x0 = std::round(x * k - z / 2), y0 = std::round(y * k - z / 2);
  const float u = n % 8 / 8.f, v = (64 + n / 8 * 32) / (float)cerH;
  ui.rect(x0 / k, y0 / k, (x0 + z) / k, (y0 + z) / k, {1, 1, 1}, a, 9, 0, 1, u, v + 32.f / cerH, u + .125f, v);
}

// ---------- where it goes ----------
static std::function<bool(V3, float&, float&)> ctProj;   // from the world to the screen
static std::string ctBoxName() {
  std::string n = letterCase(gtext(pcAt() + 0x8344 + 9 * ct.box, 9));
  if (n.size() > 3 && n.compare(0, 3, "Box") == 0 && isdigit((unsigned char)n[3])) n.insert(3, " ");
  return n;
}
static int ctBoxFull() { int n = 0; for (int i = 0; i < 30; i++) n += pcHas(ct.box, i); return n; }
static V3 ctPlace(bool me, float land, V3 line, float much) {   // the place it gets lights up when it lands
  return me && land > 0 ? mixv(CT_PLATE, line, much + .4f * std::max(0.f, 1 - land / .4f)) : CT_PLATE;
}
static void ctTeamRows(const CtRoom& p, float t, float land, float& tx, float& ty) {
  const float X = p.X, R = p.R, s = p.s, r = 68 * s, y0 = p.y + 66 * s, up = 12 * s * std::sin(cl01(land / .35f) * 3.14159f);
  tx = X + 34 * s; ty = y0 + r * (ct.slot + .5f);
  for (int i = 0; i < 6; i++) {
    const bool me = i == ct.slot, full = i < ct.slot || (me && land > 0); const u32 m = PARTY + 100 * i;
    const float a = cerOut((t - .26f - .04f * i) / .25f), q = me ? cl01(land / .25f) : 1, x = X + 18 * s * (1 - a), y = y0 + r * i, mid = y + r * .5f;
    ui.slab(x, y + 3 * s, R - X, r - 7 * s, 9 * s, 2, ctPlace(me, land, CT_GOLD, .30f), (full ? .95f : .55f) * a); if (!full) continue;
    ctIco(i, x + 36 * s, mid - 3 * s - (me ? up : 0), 84 * s, a);
    cerText(letterCase(gtext(m + 8, 10)), x + 86 * s, mid + 7 * s, 23 * s, MD_WHITE, a * q, 0, R - X - 170 * s);
    ui.text("Lv. " + std::to_string(r8(m + 0x54)), x + R - X - 20 * s, mid + 7 * s, 19 * s, me ? CT_GOLD : MD_SOFT, a * q, 2, 0, FBOLD);
  }
}
static void ctBoxCells(const CtRoom& p, float t, float land, V3 line, float& tx, float& ty) {
  const float s = p.s, c = std::min((p.R - p.X) / 6, 78 * s), y0 = p.y + 72 * s, x0 = p.X + (p.R - p.X - 6 * c) / 2, z = c * .46f;
  auto place = [&](int i, float& x, float& y) { x = x0 + c * (i % 6 + .5f); y = y0 + c * (i / 6 + .5f); };
  place(ct.slot, tx, ty);
  for (int i = 0; i < 30; i++) {
    const bool me = i == ct.slot, full = me ? land > 0 : pcHas(ct.box, i); const float a = cerOut((t - .26f - .012f * i) / .25f); float x, y; place(i, x, y);
    ui.box(x - z, y - z, 2 * z, 2 * z, 6 * s, ctPlace(me, land, line, .40f), (full ? .95f : .55f) * a);
    if (full) ctIco(8 + i, x, y - (me ? 10 * s * std::sin(cl01(land / .35f) * 3.14159f) : 0), c * .92f, a);
  }
  if (land > 0) cerText(letterCase(gtext(pcMon(ct.box, ct.slot) + 8, 10)) + " was sent to the PC", p.X, y0 + 5 * c + 38 * s, 20 * s, line, cl01(land / .25f), 0, p.R - p.X);
}
static void ctGone(float w, float h, float t, float out) {   // the ball leaves the world and lands in its place in the panel
  const V3 line = ct.team ? CT_GOLD : V3{.40f, .85f, 1.f}; const float land = t - GO_THERE;
  const float u = cerOut((t - .18f) / .32f) * (1 - out * out); if (u <= 0) return;
  const CtRoom p = ctRoom(w, h, u, ct.team ? 480 : 520, 250, line); const float s = p.s;
  cerText(ct.team ? "Your team" : ctBoxName(), p.X, p.y + 42 * s, 44 * s, MD_WHITE, 1, 0, p.R - p.X - 100 * s);
  const int n = (ct.team ? ct.slot + 1 : ctBoxFull()) - (land <= 0);
  ui.text(std::to_string(n) + (ct.team ? " of 6" : " of 30"), p.R, p.y + 42 * s, 21 * s, line, 1, 2, 0, FBOLD);
  float tx, ty, bx, by;
  if (ct.team) ctTeamRows(p, t, land, tx, ty); else ctBoxCells(p, t, land, line, tx, ty);
  if (land > 0 && land < .45f) { const float f = land / .45f; ui.diaRim(tx, ty, (30 + 60 * f) * s, 4 * s, 5 * s * (1 - f) + .5f, MD_WHITE, 1 - f); }
  if (t < GO_FLY || land > 0 || !ctProj || !ctProj(ct.start, bx, by)) return;
  const float g = cl01((t - GO_FLY) / (GO_THERE - GO_FLY)), e = g * g * (3 - 2 * g), arc = std::sin(g * 3.14159f) * 90 * s;
  auto on = [&](float q, float& x, float& y) { x = bx + (tx - bx) * q; y = by + (ty - by) * q - arc; };
  float x, y;
  for (int i = 5; i > 0; i--) { on(std::max(0.f, e - .045f * i), x, y); ui.glow(x, y, 26 * s, 26 * s, line, .22f * g); }
  on(e, x, y); ctBallUi(x, y, 16 * std::max(1.f, std::floor((60 - 14 * g) * s * ui.k / 16 + .5f)) / ui.k, g * 12.566f);
}
