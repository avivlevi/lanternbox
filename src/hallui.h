// What is written on the screen in the Hall of Fame, see hall.h.
static std::string haTime() { const u32 s = r32(0x0300500C); char b[32]; snprintf(b, 32, "%d:%02d", (int)r16(s + 0x0E), (int)r8(s + 0x10)); return b; }
static void haFaces() {
  std::vector<u32> o(512 * 64, 0); for (int k = 0; k < ha.n; k++) for (int y = 0; y < 64; y++) std::copy(&ha.px[k][y * 64], &ha.px[k][y * 64] + 64, &o[y * 512 + k * 64]);
  glActiveTexture(GL_TEXTURE0); if (!cerTex) glGenTextures(1, &cerTex); glBindTexture(GL_TEXTURE_2D, cerTex); glPixelStorei(GL_UNPACK_ALIGNMENT, 4); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 512, 64, 0, GL_RGBA, GL_UNSIGNED_BYTE, o.data());
  for (int q : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) glTexParameteri(GL_TEXTURE_2D, q, GL_LINEAR); for (int q : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T}) glTexParameteri(GL_TEXTURE_2D, q, GL_CLAMP_TO_EDGE); cerPic = -1;
}
static void haFace(int i, float x, float foot, float size, float a) {   // x: left. Every dot of the drawing covers the same whole number of the screen's dots
  const float z = 64 * std::max(1.f, std::floor(size * ui.k / 64 + .15f)) / ui.k, y = foot + (64 - ha.foot[i]) * z / 64, gx = std::round(x * ui.k) / ui.k, gy = std::round((y - z) * ui.k) / ui.k;
  ui.rect(gx, gy, gx + z, gy + z, {1, 1, 1}, a, 9, 0, 1, i / 8.f, 1, (i + 1) / 8.f, 0);
}
static const V3 HA_GOLD{1.f, .82f, .42f};
static void haPanel(float w, float h) {
  const bool tall = h > w * 1.18f; const float s = tall ? std::min(w / 466, h / 800) : std::min(w / 951, h / 669);
  const float u = cerOut((ha.t - 1.2f) / .45f) ; if (u <= 0) return; float X, R, top, bot;
  if (tall) { const float y = h * .46f + h * .56f * (1 - u); float P[8] = {0, h + 9, w, h + 9, w, y - 22 * s, 0, y + 22 * s}; ui.free4(P, MD_INK, .88f, 0, .0005f, 1); float Q[8] = {0, y + 26 * s, w, y - 18 * s, w, y - 22 * s, 0, y + 22 * s}; ui.free4(Q, HA_GOLD, 1, 0, .0005f, 1); X = 26 * s; R = w - 26 * s; top = y + 34 * s; bot = h - 20 * s; }
  else { const float lean = h * .15f, W = w * .42f, x = w - W * u; cerQuad(x + lean * .7f, x + lean * .7f + w, x - lean * .3f, x - lean * .3f + w, 0, h, MD_INK, .86f); cerQuad(x + lean * .7f, x + lean * .7f + 5 * s, x - lean * .3f, x - lean * .3f + 5 * s, 0, h, HA_GOLD, 1); X = x + lean * .7f + 20 * s; R = x + W - 30 * s; top = 40 * s; bot = h - 34 * s; }
  const int i = haNow();
  if (ha.t < ha.last) {
    if (i < 0) return; const RtMon& m = ha.m[i]; const float t = ha.t - ha.from[i]; auto in = [&](float d) { return cerOut((t - d) / .28f) * u; }; float a = in(.05f);
    const V3 c = typeCol(m.t1); const float big = std::min(R - X, (bot - top) * (tall ? .50f : .46f));
    ui.text(std::to_string(i + 1) + " / " + std::to_string(ha.n), R, top + 24 * s, 21 * s, MD_SOFT, a, 2, 0, FBOLD);
    ui.sign(m.t1, X + (R - X) * .5f, top + big * .52f, big * .44f, c, .17f * a);
    haFace(i, X + (R - X - big) * .5f + 46 * s * (1 - a), top + big, big, a);
    float y = top + big + 48 * s; a = in(.15f); cerText(m.name, X + 30 * s * (1 - a), y, 40 * s, MD_WHITE, a, 0, R - X - 110 * s); ui.text("Lv. " + std::to_string(m.lv), R, y, 26 * s, HA_GOLD, a, 2, 0, FBOLD);
    y += 18 * s; ui.rect(X, y, R, y + 1.4f * s, MD_WHITE, .2f * a, 0, .0001f, 1); y += 30 * s; a = in(.25f); float x = X + 14 * s;
    for (int ty : {m.t1, m.t2}) if (ty >= 0) { cerSign(ty, x, y, 14 * s, a); x += 34 * s; } if (ha.met[i] > 0 && ha.met[i] < m.lv) ui.text("With you since Lv. " + std::to_string(ha.met[i]), R, y + 6 * s, 18 * s, MD_SOFT, a, 2, 0, FBOLD);
    y += 40 * s; int k = 0; for (auto& q : m.m) { a = in(.35f + .07f * k); const float cx = X + (k & 1) * (R - X) * .5f, cy = y + (k / 2) * 34 * s; if (cy > bot) break; cerSign(q.type, cx + 12 * s, cy, 10 * s, a); cerText(letterCase(q.name), cx + 30 * s, cy + 6 * s, 18 * s, MD_WHITE, a, 0, (R - X) * .5f - 40 * s); k++; }
  } else {
    const float t = ha.t - ha.last; auto in = [&](float d) { return cerOut((t - d) / .3f) * u; }; ui.text("Hall of Fame", X, top + 34 * s, 40 * s, HA_GOLD, in(.05f), 0, 0, FBOLD); ui.text("Champion " + cerMe(), X, top + 64 * s, 21 * s, MD_WHITE, in(.15f), 0, 0, FBOLD); ui.text(haTime(), R, top + 64 * s, 21 * s, MD_SOFT, in(.15f), 2, 0, FBOLD);
    ui.rect(X, top + 80 * s, R, top + 81.4f * s, MD_WHITE, .2f * in(.2f), 0, .0001f, 1); const float y0 = top + 90 * s, row = (bot - 44 * s - y0) / 6;
    for (int k = 0; k < ha.n; k++) { const float a = in(.3f + .09f * k), y = y0 + row * k, z = row * 1.15f; if (a <= 0) continue; haFace(k, X + 40 * s * (1 - a), y + row * .95f, z, a); cerText(ha.m[k].name, X + z + 14 * s, y + row * .62f, 22 * s, MD_WHITE, a, 0, R - X - z - 100 * s); ui.text("Lv. " + std::to_string(ha.m[k].lv), R, y + row * .62f, 20 * s, HA_GOLD, a, 2, 0, FBOLD); }
  }
}
static GLuint haTex = 0;
static void hallUi(GLuint fin, int W, int H) {
  ui.o.clear(); ui.ox = ui.oy = 0; if (gy > GS * .7f) { glyphs.clear(); gx = gy = 2; gh = 0; }
  ui.W = W; ui.H = H; ui.k = std::min(W / 951.f, H / 669.f); ui.k = std::max(ui.k, std::min(W / 466.f, H / 678.f) * .92f * (W < H ? 1.f : 0.f)); const float w = W / ui.k, h = H / ui.k;
  const bool take = ha.cover && ha.fresh;
  if (ha.cover && !take) {   // our last picture stands while the original writes everything down
    ui.rect(0, 0, w, h, {1, 1, 1}, 1, 9, .0001f, 1, 0, 0, 1, 1); ui.rect(0, 0, w, h, {0, 0, 0}, .55f * ease(ha.covered / .6f), 0, .0001f, 1);
    ui.text(std::string("Saving") + std::string(1 + (int)(ha.covered * 2.5f) % 3, '.'), 30, h - 28, 24, MD_WHITE, cl01(ha.covered / .4f), 0, 0, FBOLD); uiFlush(fin, W, H); return; }
  if (ha.fresh || cerPic != -1 || !cerTex) { haFaces(); ha.fresh = take; }
  haPanel(w, h); uiFlush(fin, W, H);
  if (take) { glBindFramebuffer(GL_FRAMEBUFFER, fin); glActiveTexture(GL_TEXTURE0); if (!haTex) glGenTextures(1, &haTex); glBindTexture(GL_TEXTURE_2D, haTex); glCopyTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, 0, finUp, W, H, 0); for (int q : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) glTexParameteri(GL_TEXTURE_2D, q, GL_LINEAR); std::swap(haTex, cerTex); cerPic = -1; ha.fresh = false; }
}
