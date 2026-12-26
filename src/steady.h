// "steady": the hero runs about freely at the true size of the phone's picture. Two questions: how long does every picture take, and does anything flicker?
// Flicker: the same place in the world is looked at in three pictures in a row. A dot that turns brighter and at once darker again (or the reverse) flickers; the smaller of the two changes counts.
// Included by check.cpp. HD_SHAPE is the size of the picture, HD_RS how sharp it is drawn inside, HD_STEADY=time measures only the time, HD_STEADY=flick only the flicker.
struct SteadyPic { std::vector<u8> rgb; std::vector<float> place; std::vector<u8> kind; float vp[16]; int ox, oy; };
struct SteadySum { double moved = 0, bad = 0, n = 0; };

static bool steadyGrab(SteadyPic& p, int w, int h) {
  p.rgb.resize((size_t)w * h * 4);
  glBindFramebuffer(GL_FRAMEBUFFER, BF_); glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadPixels(0, 0, w, h, GL_BGRA, GL_UNSIGNED_BYTE, p.rgb.data());
  engineView(p.vp); engineOrigin(p.ox, p.oy);
  return engineProbe(w, h, p.place, p.kind);
}
static float steadyLight(const SteadyPic& p, int w, float x, float y) {   // brightness between four dots
  const int X = (int)x, Y = (int)y; const float fx = x - X, fy = y - Y;
  auto at = [&](int a, int b) { const u8* q = &p.rgb[((size_t)b * w + a) * 4]; return .11f * q[0] + .59f * q[1] + .30f * q[2]; };
  return (at(X, Y) * (1 - fx) + at(X + 1, Y) * fx) * (1 - fy) + (at(X, Y + 1) * (1 - fx) + at(X + 1, Y + 1) * fx) * fy;
}
// where a place of the picture "from" is seen in p; false: outside, or hidden there
static bool steadyFind(const SteadyPic& p, int w, int h, const float* q, int dx, int dy, float& x, float& y) {
  const float a = q[0] + dx, b = q[1], c = q[2] + dy; float r[4];
  for (int i = 0; i < 4; i++) r[i] = p.vp[i] * a + p.vp[4 + i] * b + p.vp[8 + i] * c + p.vp[12 + i];
  x = (r[0] / r[3] * .5f + .5f) * w - .5f; y = (r[1] / r[3] * .5f + .5f) * h - .5f;
  if (!(x > 1 && y > 1 && x < w - 2 && y < h - 2)) return false;
  const float* z = &p.place[((size_t)(int)(y + .5f) * w + (int)(x + .5f)) * 4];
  return z[3] > 0 && std::fabs(z[0] - a) + std::fabs(z[1] - b) + std::fabs(z[2] - c) < .06f;
}
// HD_STEADY=hours: the hero stands still while the day goes by. The light may change, but so slowly that no two pictures in a row show it:
// when many places of the picture change at the same moment, the light jumped (until build 39 the sun moved in steps, and all shadows with it).
static void steadyHours(int g, int n) {
  const int w = BW, h = BH, B = 12, bw = w / B, bh = h / B; const float rs = getenv("HD_RS") ? atof(getenv("HD_RS")) : .65f;
  EngineView v{w, h, 0, 0, (float)w, (float)h, rs}; freed(v);
  engineModern(true); engineFree(true); engineRealtime(false, false); TOD = 3;
  const int home = area(); std::vector<u8> pic((size_t)w * h * 4); std::vector<float> was, now(bw * bh);
  std::vector<float> minutes; for (int i = 0; i < 60; i += 2) minutes.push_back(i + .7f);
  for (float m : {9.f, 9.97f, 11.f, 34.f, 34.97f, 36.f, 44.f, 44.97f, 46.f, 58.f, 58.97f}) minutes.push_back(m);   // in the middle of every change, too: counted from a little before it
  std::sort(minutes.begin(), minutes.end());
  double worst = 0; float when = 0; int jumps = 0; std::string light;
  for (float m : minutes) {
    engineClockSet(m); std::vector<double> d; double sum = 0; was.clear();
    for (int i = 0; i < 74; i++) {
      step(0); if (!worldOn() || area() != home) break;
      engineRender(BF_, v, TOD, 1, false); if (i < 14) continue;   // the calm picture needs a moment
      glBindFramebuffer(GL_FRAMEBUFFER, BF_); glPixelStorei(GL_PACK_ALIGNMENT, 1); glReadPixels(0, 0, w, h, GL_BGRA, GL_UNSIGNED_BYTE, pic.data());
      sum = 0;
      for (int y = 0; y < bh; y++) for (int x = 0; x < bw; x++) {
        int t = 0; for (int b = 0; b < B; b += 2) for (int a = 0; a < B; a += 2) { const u8* q = &pic[((size_t)(y * B + b) * w + x * B + a) * 4]; t += 11 * q[0] + 59 * q[1] + 30 * q[2]; }
        now[y * bw + x] = t / (100.f * B * B / 4); sum += now[y * bw + x];
      }
      if (!was.empty()) { int c = 0; for (size_t k = 0; k < now.size(); k++) c += std::fabs(now[k] - was[k]) > 1.2f; d.push_back(100. * c / now.size()); }
      was = now;
    }
    if (d.size() < 40) continue;
    std::vector<double> s = d; std::sort(s.begin(), s.end()); const double usual = s[s.size() / 2];   // wind and creatures move in every picture
    for (double q : d) { if (q > usual + 12) jumps++; if (q - usual > worst) worst = q - usual, when = m; }
    light += fmt("%s[%.1f,%.0f,%.1f,%.1f]", light.empty() ? "" : ",", m, sum / now.size(), usual, s.back());
  }
  fprintf(LOG, "{\"area\":\"%d.%d\",\"kind\":\"hours\",\"jumps\":%d,\"worst\":%.1f,\"minute\":%.2f,\"light\":[%s]}\n", g, n, jumps, worst, when, light.c_str());
  fprintf(LOG, "{\"area\":\"%d.%d\",\"kind\":\"done\",\"frames\":%d}\n", g, n, 74 * (int)minutes.size()); fflush(LOG);
}
static void steadyArea(int g, int n, int frames) {
  if (getenv("HD_STEADY") && !strcmp(getenv("HD_STEADY"), "hours")) return steadyHours(g, n);
  const char* what = getenv("HD_STEADY"); const bool timeIt = !what || !strcmp(what, "time"), flickIt = !what || !strcmp(what, "flick");
  const float rs = getenv("HD_RS") ? atof(getenv("HD_RS")) : .65f; const int w = BW, h = BH;
  EngineView v{w, h, 0, 0, (float)w, (float)h, rs}; freed(v);
  engineModern(true); engineFree(true); engineRealtime(false, false);
  static const float WAY[8][2] = {{0, 1}, {-.7f, .7f}, {-1, 0}, {.8f, .6f}, {1, 0}, {.7f, -.7f}, {0, -1}, {-.6f, -.8f}};
  auto calm = [&] { const u32 f = R4(SB) + 0xEE0; for (int i = 0xA0; i < 0x100; i++) engineWrite(f + i, 1, 255); engineWrite(0x020386dc, 1, 1); };
  calm(); int at = 0; const int home = area();
  auto walk = [&] { static const bool still = getenv("HD_STILL"); if (still) { step(0); at++; return; } const float* d = WAY[at / 45 % 8]; engineStick(d[0], d[1]); step(at % 720 < 480 ? 2 : 0); at++; };   // running for two rounds, walking for one
  if (timeIt) {
    std::vector<float> t; double game = 0, own = 0; int counted = 0; int late0 = engineLate();
    for (int i = 0; i < frames; i++) {
      const double g0 = ms(); walk(); if (i >= 30) game += ms() - g0; if (!worldOn() || area() != home) break;
      glFinish(); const double t0 = ms(); engineRender(BF_, v, TOD, 1, false); if (i >= 30) own += ms() - t0, counted++; glFinish(); const float d = ms() - t0; const std::string why = engineWhy();
      if (i < 30) continue;
      t.push_back(d); if (getenv("HD_WHY") && d > atof(getenv("HD_WHY"))) printf("  picture %d: %.1f ms, %s\n", i, d, why.c_str());
    }
    std::sort(t.begin(), t.end()); if (t.empty()) t.push_back(0);
    fprintf(LOG, "{\"area\":\"%d.%d\",\"kind\":\"time\",\"pictures\":%d,\"usual\":%.1f,\"p95\":%.1f,\"p99\":%.1f,\"slowest\":%.1f,\"game\":%.1f,\"processor\":%.1f,\"built\":%d}\n", g, n, (int)t.size(), t[t.size() / 2], t[t.size() * 95 / 100], t[t.size() * 99 / 100], t.back(), game / std::max(1, counted), own / std::max(1, counted), engineLate() - late0);
    engineProfile();
  }
  if (flickIt) {
    SteadyPic p[3]; std::map<int, SteadySum> by; SteadySum all; std::vector<u8> heat; double worst = 0; char pic[40] = "";
    for (int r = 0; r < 16; r++) {
      for (int i = 0; i < 17; i++) { walk(); if (i > 8) engineRender(BF_, v, TOD, 1, false); }
      if (!worldOn() || area() != home) break;
      bool ok = true;
      for (int i = 0; i < 3; i++) { walk(); engineRender(BF_, v, TOD, 1, false); ok &= steadyGrab(p[i], w, h); }
      if (!ok) continue;
      SteadySum here; std::vector<u8> map((size_t)(w / 2) * (h / 2) * 4, 0);
      for (int y = 2; y < h - 2; y += 2) for (int x = 2; x < w - 2; x += 2) {
        const float* q = &p[1].place[((size_t)y * w + x) * 4]; if (q[3] <= 0) continue;
        float ax, ay, cx, cy;
        if (!steadyFind(p[0], w, h, q, p[1].ox - p[0].ox, p[1].oy - p[0].oy, ax, ay) || !steadyFind(p[2], w, h, q, p[1].ox - p[2].ox, p[1].oy - p[2].oy, cx, cy)) continue;
        const float A = steadyLight(p[0], w, ax, ay), B = steadyLight(p[1], w, x, y), C = steadyLight(p[2], w, cx, cy), u = B - A, e = B - C;
        const float f = u * e > 0 ? std::min(std::fabs(u), std::fabs(e)) : 0; const int k = (int)q[3] - 1;
        for (SteadySum* s : {&here, &all, &by[k]}) { s->n++; s->moved += f; s->bad += f > 10; }
        u8* o = &map[((size_t)(y / 2) * (w / 2) + x / 2) * 4]; o[2] = std::min(255.f, f * 10); o[1] = o[0] = (u8)(B * .3f); if (f > 10) o[1] = o[0] = 0; o[3] = 255;
      }
      if (here.n && here.bad / here.n > worst) { worst = here.bad / here.n; heat = map; snprintf(pic, 40, "flick"); bmp(OUT + "/flick_was.bmp", w, h, p[1].rgb.data()); }
    }
    if (heat.size()) bmp(OUT + "/flick.bmp", w / 2, h / 2, heat.data());
    std::string kinds; for (auto& q : by) kinds += fmt("%s\"%d\":[%.2f,%.2f,%.0f]", kinds.empty() ? "" : ",", q.first, q.second.moved / q.second.n, 100 * q.second.bad / q.second.n, 100 * q.second.n / all.n);
    fprintf(LOG, "{\"area\":\"%d.%d\",\"kind\":\"flicker\",\"middle\":%.2f,\"bad\":%.2f,\"worst\":%.2f,\"kinds\":{%s}}\n", g, n, all.n ? all.moved / all.n : 0, all.n ? 100 * all.bad / all.n : 0, 100 * worst, kinds.c_str());
  }
  engineStick(0, 0); fprintf(LOG, "{\"area\":\"%d.%d\",\"kind\":\"done\",\"frames\":%d}\n", g, n, at); fflush(LOG);
}
