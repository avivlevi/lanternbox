// What is written and drawn over a change of shape, see evolve.h.
static void evoFaces() {   // the original's two large drawings, where the ceremony of a fight keeps its own
  std::vector<u32> o(256 * 64, 0); const RtMon* m[2] = {&ev.from, &ev.to};
  for (int k = 0; k < 2; k++) { auto a = cerMon(*m[k]); for (int y = 0; y < 64; y++) std::copy(&a[y * 64], &a[y * 64] + 64, &o[y * 256 + k * 64]); }
  glActiveTexture(GL_TEXTURE0); if (!cerTex) glGenTextures(1, &cerTex); glBindTexture(GL_TEXTURE_2D, cerTex); glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 256, 64, 0, GL_RGBA, GL_UNSIGNED_BYTE, o.data());
  for (int q : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) glTexParameteri(GL_TEXTURE_2D, q, GL_LINEAR);
  for (int q : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T}) glTexParameteri(GL_TEXTURE_2D, q, GL_CLAMP_TO_EDGE);
  cerPic = -2;   // the next fight makes its own again
}
// k: 0 the old, 1 the new. Every dot of the drawing covers the same whole number of the screen's dots; c = {1,1,1} leaves it as it is.
static void evoFace(int k, float x, float y, float h, V3 c, float a) {
  const RtMon& m = k ? ev.to : ev.from; const float u = ui.k, z = 64 * std::max(1.f, std::floor(h * u / 64 + .3f)), x0 = std::round(x * u - z / 2), y1 = std::round(y * u) + std::round((64 - m.bx[0].y1) * z / 64);
  const float u0 = k * .25f, u1 = u0 + .25f;
  ui.rect(x0 / u, (y1 - z) / u, (x0 + z) / u, y1 / u, c, a, 9, 0, 1, u0, 1, u1, 0);
}
static void evoStopSign(float w, float h, float s) {   // B stops it, as always; on the phone there has to be something to press
  const float a = !ev.can ? 0 : evoRamp(.5f, .8f) * (ev.cut >= 0 ? 0 : 1 - cl01((ev.t - EVO_TURN + .25f) / .2f)); if (a <= 0) return;
  const float bw = 104 * s, bh = 34 * s, x = 26 * s, y = h - bh - 24 * s;
  ui.slab(x, y, bw, bh, bh * .3f, 2, MD_INK, .72f * a); ui.dia(x + 20 * s, y + bh / 2, 11 * s, 2 * s, {.84f, .23f, .36f}, a); ui.text(deskHint[1].empty() ? "B" : deskHint[1], x + 20 * s, y + bh / 2 + 5 * s, 14 * s, MD_WHITE, a, 1, 0, FBOLD); ui.text("Stop", x + 40 * s, y + bh * .67f, 17 * s, MD_WHITE, a, 0, 0, FBOLD);
  if (a > .5f) { evoBtn[0] = x / w; evoBtn[1] = y / h; evoBtn[2] = (x + bw) / w; evoBtn[3] = (y + bh) / h; }
}
static void evoFly(float w, float h, bool tall, float x1, float y1, float q, int i, V3 c, float T) {   // a spark from the creature to its number
  const float x0 = w * (tall ? .5f : .30f), y0 = h * (tall ? .24f : .52f), bx = (x0 + x1) / 2, by = std::min(y0, y1) - h * (.10f + .02f * i);
  for (int k = 0; k < 7; k++) { const float t = q - k * .045f; if (t <= 0 || t >= 1) continue; const float e = t * t * (3 - 2 * t), a = (1 - e) * (1 - e), b = 2 * e * (1 - e), d = e * e, z = (13 - 1.5f * k) * T;
    const float x = a * x0 + b * bx + d * x1, y = a * y0 + b * by + d * y1; ui.glow(x, y, z * 1.6f, z * 1.6f, c, .50f * (1 - k / 7.f)); if (k < 3) ui.dia(x, y, (6 - 1.5f * k) * T, 1, mixv(c, MD_WHITE, .6f), 1 - k * .25f); }
}
static void evoList(float w, float h) {   // the shape it had and the one it gets, and what becomes stronger
  const bool tall = h > w * 1.18f; const float u = cerOut((ev.t - .5f) / .4f) * (1 - evoRamp(ev.end - .45f, ev.end - .1f)); if (u <= 0) return;
  float X, R, top, s, room;
  if (tall) {
    s = std::min(w / 466, h / 800); const float y = h * .42f + h * .60f * (1 - u); float P[8] = {0, h + 9, w, h + 9, w, y - 22 * s, 0, y + 22 * s}; ui.free4(P, MD_INK, .88f, 0, .0005f, 1);
    float Q[8] = {0, y + 26 * s, w, y - 18 * s, w, y - 22 * s, 0, y + 22 * s}; ui.free4(Q, MD_CYAN, 1, 0, .0005f, 1); X = 28 * s; R = w - 28 * s; top = y + 30 * s; room = h - top - 26 * s;
  } else {
    s = std::min(w / 951, h / 669); const float lean = h * .15f, W = std::min(w * .455f, std::max(w * .36f, 440 * s)), x = w - W * u;
    cerQuad(x + lean * .7f, x + lean * .7f + w, x - lean * .3f, x - lean * .3f + w, 0, h, MD_INK, .86f); cerQuad(x + lean * .7f, x + lean * .7f + 5 * s, x - lean * .3f, x - lean * .3f + 5 * s, 0, h, MD_CYAN, 1);
    X = x + lean * .7f + 20 * s; R = x + W - 34 * s; top = 40 * s; room = h - top - 34 * s;
  }
  const bool done = evoNew(); const float n = ev.t - EVO_TURN, T = std::min(s, room / 560); const std::string a = letterCase(ev.from.name), b = letterCase(ev.to.name);
  ui.text(ev.cut >= 0 ? "Stopped" : done ? "Evolved" : "Evolving", X, top + 46 * T, 48 * T, MD_WHITE, u, 0, 0, FBOLD);
  cerText(ev.cut >= 0 ? a + " stays as it is" : done ? a + " is now " + b : a, X + 2 * T, top + 78 * T, 18 * T, {.56f, .92f, .95f}, u, 0, R - X);
  const float y1 = top + 210 * T, z = 118 * T, cx = X + (R - X) * .24f, dx = X + (R - X) * .76f, pop = done ? cerBack(n / .25f) : 1;
  evoFace(0, cx, y1, z, {1, 1, 1}, u * (done ? .55f : 1)); ui.text("\u203a", (cx + dx) / 2, y1 - z * .32f, 46 * T, MD_CYAN, u, 1, 0, FBOLD);
  if (ev.cut < 0) {   // the shape to come glows with every beat; the edge of the list lights up at the change
    const float q = evoRamp(1.6f, EVO_TURN), beat = .5f + .5f * std::sin(ev.t * (4 + 9 * q)), a = done ? .55f * (1 - cl01(n / 1.2f)) + .12f : q * (.18f + .34f * beat); ui.glow(dx, y1 - z * .45f, z * .95f, z * .80f, cerLight(ev.to.t1), a * u);
    if (done && n < .5f) ui.glow(X - 30 * s, h * .5f, 90 * s, h * .7f, cerLight(ev.to.t1), .55f * (1 - n / .5f));
  }
  evoFace(1, dx, y1 - (done && n < .4f ? 9 * T * std::sin(n / .4f * 3.14159f) : 0), z * pop, done ? V3{1, 1, 1} : V3{0, 0, 0}, u * .75f);
  static const char* N[6] = {"HP", "Attack", "Defense", "Sp. Atk", "Sp. Def", "Speed"}; const float row = 41 * T, y0 = top + 232 * T; int most = 60; for (int i = 0; i < 6; i++) most = std::max(most, (int)(ev.now[i] * 1.12f));
  for (int i = 0; i < 6; i++) {
    const float q = !done || !ev.counted ? 0 : ease(cl01((ev.t - evoRise(i)) / .45f)), y = y0 + row * i, val = ev.old[i] + (ev.now[i] - ev.old[i]) * q; const int more = ev.now[i] - ev.old[i];
    const float since = ev.t - evoRise(i), hit = !ev.hurry && done && since > 0 && since < .7f ? 1 - since / .7f : 0; const V3 mine = cerLight(ev.to.t1);
    if (hit > 0) ui.slab(X - 12 * T, y - 6 * T, R - X + 20 * T, 39 * T, 10 * T, 2, mine, .34f * hit);
    cerText(N[i], X, y + 19 * T, 17 * T, MD_SOFT, u, 0, 90 * T); const float bx = X + 92 * T, bw = R - bx - 96 * T;
    slabBar(bx, y + 8 * T, bw, 11 * T, val / most, val / most, q > 0 ? mine : V3{.40f, .56f, .66f}, u); if (q > 0) ui.slab(bx, y + 8 * T, bw * ev.old[i] / most, 11 * T, 4 * T, .6f, {.40f, .56f, .66f}, u);
    if (hit > 0) ui.glow(bx + bw * val / most, y + 13 * T, 26 * T, 20 * T, mixv(mine, MD_WHITE, .5f), .75f * hit);
    if (done && !ev.hurry && since > -.55f && since < .05f) evoFly(w, h, tall, bx + bw * ev.old[i] / most, y + 13 * T, (since + .55f) / .60f, i, mine, T);
    ui.text(std::to_string((int)std::lround(val)), R - 44 * T, y + 20 * T, (19 + 7 * hit * hit) * T, MD_WHITE, u, 2, 0, FBOLD); if (q > 0 && more > 0) ui.text("+" + std::to_string(more), R, y + 20 * T, 16 * T, {.56f, .98f, .72f}, q * u, 2, 0, FBOLD);
  }
  // a move it learns with its new shape; if it already has four, the original asks after our list
  const std::string news = ev.asks ? "Can learn a new move" : ev.learned.empty() ? "" : "Learned " + ev.learned;
  if (!news.empty() && ev.t > evoRead()) cerText(news, X, y0 + row * 6 + 14 * T, 18 * T, mixv(cerLight(ev.to.t1), MD_WHITE, .35f), u * cl01((ev.t - std::max(evoRead(), ev.learnedT)) / .3f), 0, R - X);
  if (ev.t > evoRead() && ev.cut < 0) { const float q = cl01((ev.t - evoRead()) / .25f) * u, bw = tall ? R - X : std::min(R - X, 280 * T), bh = 46 * T, x = R - bw, y = top + room - bh; ui.slab(x, y, bw, bh, bh * .3f, 2, mixv(MD_CYAN, MD_WHITE, .12f + .12f * std::sin(rt.T * 4)), q); ui.text("Continue", x + bw / 2, y + bh * .68f, 23 * T, MD_INK, q, 1, 0, FBOLD); cerBtn[0] = x / w; cerBtn[1] = y / h; cerBtn[2] = (x + bw) / w; cerBtn[3] = (y + bh) / h; }
}
static void evoUi(float w, float h) {
  for (float& b : evoBtn) b = 0;
  if (!ev.on) return;
  if (cerPic != -2 || !cerTex || ev.t < .06f) evoFaces();
  evoList(w, h);
  evoStopSign(w, h, std::max(h > w * 1.18f ? std::min(w / 466, h / 800) : std::min(w / 951, h / 669), .74f));
}
