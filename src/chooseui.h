// The team laid out to choose from in the middle of a fight, see choose.h. Included by fightui.h, after ceremony.h.
static GLuint chooseTex;
static void chooseGone() { chooseTex = 0; }   // the drawing surface was made anew

// the six drawings side by side, dot for dot as they are in the player's own file
static void choosePics() {
  choose.fresh = false;
  std::vector<u32> o(256 * 128, 0);
  for (int i = 0; i < choose.n; i++) {
    const auto p = cerMon(choose.card[i].look);
    for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) o[(i / 4 * 64 + y) * 256 + i % 4 * 64 + x] = p[y * 64 + x];
  }
  glActiveTexture(GL_TEXTURE0);
  if (!chooseTex) glGenTextures(1, &chooseTex);
  glBindTexture(GL_TEXTURE_2D, chooseTex);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 256, 128, 0, GL_RGBA, GL_UNSIGNED_BYTE, o.data());
  for (int q : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) glTexParameteri(GL_TEXTURE_2D, q, GL_LINEAR);
  for (int q : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T}) glTexParameteri(GL_TEXTURE_2D, q, GL_CLAMP_TO_EDGE);
}
static void chooseMark(int type, float x, float y, float r, float a) {
  ui.dia(x, y, r, r * .17f, typeCol(type), a);
  ui.diaRim(x, y, r, r * .17f, 1.6f, MD_WHITE, a);
  ui.sign(type, x, y, r * .47f, MD_WHITE, a);
}
static void chooseCard(int i, float x, float y, float W, float H, float s, float a) {
  const Choose::Card& c = choose.card[i];
  const bool mark = i == choose.at, here = i == rt.mi, can = chooseCan(i);
  const float dim = can || here ? 1 : .45f, lean = H * .20f;
  if (mark && choose.no < .3f) x += std::sin(choose.no * 60) * 6 * s * (1 - choose.no / .3f);   // "not this one"
  ui.slab(x + 2, y + 4, W, H, lean, 3, {0, 0, 0}, .30f * a);
  if (mark) ui.slab(x - 3 * s, y - 3 * s, W + 6 * s, H + 6 * s, lean, 4, MD_CYAN, a);
  ui.slab(x, y, W, H, lean, 3, mark ? V3{.10f, .23f, .31f} : MD_INK, (mark ? 1.f : .92f) * a);
  ui.glow(x + H * .62f, y + H * .5f, H * .62f, H * .50f, typeCol(c.t1), .55f * a * dim);
  // the drawing: every dot covers the same whole number of the screen's dots
  const float z = 64 * std::max(1.f, std::floor(H * 1.02f * ui.k / 64)) / ui.k, px = std::round((x + H * .62f - z / 2) * ui.k) / ui.k, py = std::round((y + H * .5f - z / 2) * ui.k) / ui.k;
  const float u = i % 4 * .25f, v = i / 4 * .5f;
  ui.rect(px, py, px + z, py + z, {1, 1, 1}, a * dim, 9, 0, 1, u, v + .5f, u + .25f, v);
  const float l = x + H * 1.22f, r = x + W - lean - 8 * s, mid = r - l;
  const V3 word = mark || can || here ? MD_WHITE : MD_SOFT;
  const std::string lv = c.egg ? "" : "Lv. " + std::to_string(c.lv);
  const float lw = lv.empty() ? 0 : ui.width(lv, 14 * s, FBOLD) + 8 * s;
  cerText(c.name, l, y + H * .34f, 19 * s, word, a, 0, mid - lw);
  if (c.egg) return;
  ui.text(lv, r, y + H * .33f, 14 * s, {.60f, .94f, .97f}, a, 2, 0, FBOLD);
  const float f = c.hp / (float)c.max;
  slabBar(l, y + H * .46f, mid, 8 * s, f, f, lifeCol(f), a * (c.hp ? 1 : .6f));
  chooseMark(c.t1, l + 9 * s, y + H * .79f, 10.5f * s, a * dim);
  if (c.t2 >= 0) chooseMark(c.t2, l + 31 * s, y + H * .79f, 10.5f * s, a * dim);
  const char* say_ = here ? "In battle" : !c.hp ? "Fainted" : c.ill & 7 ? "Asleep" : c.ill & 0x88 ? "Poisoned" : c.ill & 0x10 ? "Burned" : c.ill & 0x20 ? "Frozen" : c.ill & 0x40 ? "Paralyzed" : nullptr;
  const std::string life = std::to_string(c.hp) + " / " + std::to_string(c.max);
  ui.text(say_ ? say_ : life, r, y + H * .86f, 14 * s, here ? MD_CYAN : !c.hp ? V3{1.f, .50f, .45f} : say_ ? V3{1.f, .80f, .35f} : MD_WHITE, a, 2, 0, FBOLD);
}
static void chooseUi(GLuint fin, int W, int Hall, float w, float h) {   // w, h: the picture without the lower half of a half folded phone
  if (choose.show <= 0 || !choose.n) return;
  if (choose.fresh) choosePics();
  ui.o.clear();
  const float a = ease(choose.show), slide = (1 - cerOut(choose.show)) * 40;
  ui.rect(0, 0, w, h, {.02f, .05f, .08f}, .58f * a, 0, .0001f, w / h);
  const bool tall = h > w * .95f;
  const bool flat = w > h * 2.2f;   // the upper half of a half folded phone: three beside each other
  const int cols = tall ? 1 : flat ? 3 : 2, rows = 6 / cols;
  // as large as fits: head, cards, one button below. Six places always, so that they never move
  const float s = std::min(tall ? 1.25f : 1.35f, std::min(w / (tall ? 390.f : flat ? 1070.f : 720.f), h / (tall ? 640.f : flat ? 335.f : 440.f)));
  const float cw = (tall ? 350 : 330) * s, ch = (tall ? 74 : 92) * s, gap = (tall ? 10 : 14) * s, head = 62 * s, foot = 62 * s;
  const float all = head + rows * ch + (rows - 1) * gap + foot, X = (w - cols * cw - (cols - 1) * gap) / 2, Y = std::max(4 * s, (h - all) / 2);
  const float R = X + cols * cw + (cols - 1) * gap;
  // in the middle, because the phone's own "..." button and its camera stand in the corners
  ui.text("Choose a Pok\u00e9mon", w / 2, Y + 38 * s, (tall ? 27 : 30) * s, MD_WHITE, a, 1, 0, FBOLD);
  // whom it goes against, with its kinds: that is what one chooses by
  if (rt.foe.sp) {
    float x = X + 18 * s;
    const float y = Y + all - 21 * s;
    chooseMark(rt.foe.t1, x, y, 12 * s, a);
    if (rt.foe.t2 >= 0) { x += 25 * s; chooseMark(rt.foe.t2, x, y, 12 * s, a); }
    cerText("against " + letterCase(rt.foe.name), x + 20 * s, y + 6 * s, 18 * s, MD_WHITE, a, 0, R - X - 190 * s - (x - X) - 40 * s);
  }
  for (int i = 0; i < choose.n; i++) {
    const float x = X + i % cols * (cw + gap), y = Y + head + i / cols * (ch + gap);
    choose.box[i][0] = x / w; choose.box[i][1] = y / h; choose.box[i][2] = (x + cw) / w; choose.box[i][3] = (y + ch) / h;
    chooseCard(i, x - slide * (1 + .3f * (i / cols)), y, cw, ch, s, a);
  }
  {
    const float bw = 190 * s, bh = 42 * s, x = R - bw, y = Y + all - bh;
    ui.slab(x, y, bw, bh, bh * .28f, 2, {.24f, .36f, .46f}, a);
    ui.slab(x + .5f, y + bh - 2.6f, bw - bh * .28f, 2.6f, .7f, .3f, MD_CYAN, a);
    ui.text("Back", x + bw / 2, y + bh * .67f, 19 * s, MD_WHITE, a, 1, 0, FBOLD);
    choose.back[0] = x / w; choose.back[1] = y / h; choose.back[2] = (x + bw) / w; choose.back[3] = (y + bh) / h;
    if (!deskHint[1].empty()) deskCap(deskHint[1], x + bw - 14 * s, y + 4 * s, 12, a);
    if (!deskHint[0].empty()) {
      const float* b = choose.box[choose.at];
      deskCap(deskHint[0], b[2] * w - 16 * s, b[1] * h + 2 * s, 12, a);
    }
  }
  const GLuint kept_ = cerTex;
  cerTex = chooseTex;
  uiFlush(fin, W, Hall, true);
  cerTex = kept_;
}
