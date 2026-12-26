// The list beside the healing, see heal.h. Included by engine.cpp after modern.h.
static void healFaces() {   // the original's large drawings of the team, side by side, where the ceremony of a fight keeps its own
  std::vector<u32> o(512 * 64, 0);
  for (int k = 0; k < hl.n; k++) for (int y = 0; y < 64; y++) std::copy(&hl.m[k].px[y * 64], &hl.m[k].px[y * 64] + 64, &o[y * 512 + k * 64]);
  glActiveTexture(GL_TEXTURE0); if (!cerTex) glGenTextures(1, &cerTex); glBindTexture(GL_TEXTURE_2D, cerTex); glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 512, 64, 0, GL_RGBA, GL_UNSIGNED_BYTE, o.data());
  for (int q : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) glTexParameteri(GL_TEXTURE_2D, q, GL_LINEAR);
  for (int q : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T}) glTexParameteri(GL_TEXTURE_2D, q, GL_CLAMP_TO_EDGE);
  cerPic = -1;   // the next fight makes its own again
}
static void healList(float w, float h) {
  const bool tall = h > w * 1.18f;
  const float u = cerOut((hl.t - hl.lead - .15f) / .4f) * (1 - hlRamp(hl.end - .5f, hl.end - .1f)); if (u <= 0) return;
  float X, R, top, row, s;
  if (tall) {
    s = std::min(w / 466, h / 800); const float y = h * .40f + (h * .62f) * (1 - u);
    float P[8] = {0, h + 9, w, h + 9, w, y - 22 * s, 0, y + 22 * s}; ui.free4(P, MD_INK, .88f, 0, .0005f, 1);
    float Q[8] = {0, y + 26 * s, w, y - 18 * s, w, y - 22 * s, 0, y + 22 * s}; ui.free4(Q, MD_CYAN, 1, 0, .0005f, 1);
    X = 26 * s; R = w - 28 * s; top = y + 34 * s; row = std::min(82 * s, (h * .60f - 104 * s) / 6);   // as tall as they are once the list has arrived
  } else {
    s = std::min(w / 951, h / 669); const float lean = h * .15f, W = std::min(w * .455f, std::max(w * .36f, 440 * s)), x = w - W * u;
    cerQuad(x + lean * .7f, x + lean * .7f + w, x - lean * .3f, x - lean * .3f + w, 0, h, MD_INK, .86f);
    cerQuad(x + lean * .7f, x + lean * .7f + 5 * s, x - lean * .3f, x - lean * .3f + 5 * s, 0, h, MD_CYAN, 1);
    X = x + lean * .7f + 18 * s; R = x + W - 32 * s; top = 40 * s; row = (h - top - 84 * s - 24 * s) / 6;
  }
  const float hd = tall ? 30 * s : 44 * s;
  ui.text(healAll() ? "All healed" : "Healing", X, top + hd * .9f, hd, MD_WHITE, u, 0, 0, FBOLD);
  if (!tall) ui.rect(X, top + hd * 1.25f, R, top + hd * 1.25f + 1.4f * s, MD_WHITE, .18f * u, 0, .0001f, 1);
  const float y0 = top + (tall ? 46 : 70) * s;
  // the drawing keeps its own dots: each covers the same whole number of the screen's dots
  const float z = 64 * std::max(1.f, std::floor(row * 1.25f * ui.k / 64 + .35f)) / ui.k, room = R - X - z - 102 * s;
  float f = std::min(19 * s, row * .30f), wide = 1; const float nums = f * .84f;
  for (int i = 0; i < hl.n; i++) wide = std::max(wide, ui.width(hl.m[i].name, f, FBOLD));
  f *= std::min(1.f, room / wide);   // all names in one size, so that the longest has room
  for (int i = 0; i < hl.n; i++) {
    const Heal::Mon& m = hl.m[i]; const float a = cerOut((hl.t - hl.lead - .5f - HEAL_EACH * i) / .3f); if (a <= 0) continue;
    const float y = y0 + row * i, slide = 60 * s * (1 - a), q = healPart(i), ha = hl.t - healedAt();
    const bool better = m.hp < m.max && ha > 0; const float hop = better && ha < .4f ? std::sin(ha / .4f * 3.14159f) * 7 * s : 0;
    const float px = X + slide, foot = y + row * .94f + (64 - m.foot) * z / 64 - hop;
    if (better && ha < .5f) ui.glow(px + z * .5f, y + row * .5f, z * .55f, row * .6f, {.45f, .95f, .70f}, .35f * (1 - ha / .5f));
    const float gx = std::round(px * ui.k) / ui.k, gy = std::round((foot - z) * ui.k) / ui.k;
    ui.rect(gx, gy, gx + z, gy + z, {1, 1, 1}, a, 9, 0, 1, i / 8.f, 1, (i + 1) / 8.f, 0);
    const float x = X + z + 10 * s + slide, hp = q * m.max;
    ui.text(m.name, x, y + row * .42f, f, MD_WHITE, a, 0, 0, FBOLD);
    if (m.egg) continue;   // nothing to heal in there
    ui.text(std::to_string((int)std::lround(hp)) + " / " + std::to_string((int)m.max), R, y + row * .42f, nums, q >= 1 ? V3{.56f, .98f, .72f} : MD_SOFT, a, 2, 0, FBOLD);
    slabBar(x, y + row * .56f, R - x, std::max(7 * s, row * .15f), q, q, lifeCol(q), a);
  }
}
static void healUi(GLuint fin, int W, int H) {
  ui.o.clear(); ui.ox = ui.oy = 0; if (gy > GS * .7f) { glyphs.clear(); gx = gy = 2; gh = 0; }
  ui.W = W; ui.H = H; ui.k = std::min(W / 951.f, H / 669.f); ui.k = std::max(ui.k, std::min(W / 466.f, H / 678.f) * .92f * (W < H ? 1.f : 0.f));
  if (hl.fresh || cerPic != -1 || !cerTex) { healFaces(); hl.fresh = false; }
  healList(W / ui.k, H / ui.k); uiFlush(fin, W, H);
}
