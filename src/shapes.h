// Letters and drawn signs as small grey pictures, for systems without Apple's text drawing. The outline of a letter comes from the system's own font
// through stb_truetype; the filling, and the edge around it, is done here, since the signs need holes (a point is inside when a line from it crosses the outline an odd number of times).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
struct Outline {
  struct Side { float x0, y0, x1, y1; };
  std::vector<Side> sides;
  float sx = 0, sy = 0, x = 0, y = 0;   // where this piece began, and the pen
  void move(float a, float b) { shut(); sx = x = a; sy = y = b; }
  void line(float a, float b) { if (a != x || b != y) sides.push_back({x, y, a, b}); x = a; y = b; }
  void shut() { line(sx, sy); }
  void curve(float ax, float ay, float bx, float by, float cx, float cy) {
    const float px = x, py = y;
    for (int i = 1; i <= 12; i++) {
      const float t = i / 12.f, u = 1 - t, p = u * u * u, q = 3 * u * u * t, r = 3 * u * t * t, s = t * t * t;
      line(p * px + q * ax + r * bx + s * cx, p * py + q * ay + r * by + s * cy);
    }
  }
  void round(float ax, float ay, float bx, float by) { curve(x + (ax - x) * 2 / 3, y + (ay - y) * 2 / 3, bx + (ax - bx) * 2 / 3, by + (ay - by) * 2 / 3, bx, by); }
  void circle(float cx, float cy, float r) { move(cx + r, cy); for (int i = 1; i <= 48; i++) { const float a = i * 6.2831853f / 48; line(cx + r * std::cos(a), cy + r * std::sin(a)); } shut(); }
  bool box(float& l, float& b, float& r, float& t) const {
    l = b = 1e9f; r = t = -1e9f;
    for (auto& s : sides) { l = std::min({l, s.x0, s.x1}); r = std::max({r, s.x0, s.x1}); b = std::min({b, s.y0, s.y1}); t = std::max({t, s.y0, s.y1}); }
    if (sides.empty()) l = b = r = t = 0;
    return !sides.empty();
  }
  // w by h dots, the top row first; the outline's point (0, 0) lies at (ox, oy) from the lower left corner. edge: how far beyond the outline is filled too.
  // hollow: only the line itself. odd: holes where outlines overlap (signs); otherwise what is inside any of them (letters)
  std::vector<uint8_t> fill(int w, int h, float ox, float oy, float edge, bool odd, bool hollow = false) const {
    const int N = 4, W = w * N, H = h * N;
    std::vector<uint8_t> in((size_t)W * H, 0);
    struct Cut { float x; int d; };
    std::vector<Cut> cuts;
    if (!hollow) for (int j = 0; j < H; j++) {
      const float yy = (j + .5f) / N - oy;
      cuts.clear();
      for (auto& s : sides) if ((s.y0 <= yy) != (s.y1 <= yy)) cuts.push_back({s.x0 + (yy - s.y0) / (s.y1 - s.y0) * (s.x1 - s.x0), s.y1 > s.y0 ? 1 : -1});
      std::sort(cuts.begin(), cuts.end(), [](const Cut& a, const Cut& b) { return a.x < b.x; });
      int n = 0;
      for (size_t i = 0; i + 1 < cuts.size(); i++) {
        n += odd ? 1 : cuts[i].d;
        if (odd ? !(n & 1) : !n) continue;
        const int a = std::max(0, (int)std::ceil((cuts[i].x + ox) * N - .5f)), b = std::min(W, (int)std::ceil((cuts[i + 1].x + ox) * N - .5f));
        for (int x_ = a; x_ < b; x_++) in[(size_t)j * W + x_] = 1;
      }
    }
    if (edge > 0) for (auto& s : sides) {
      const float dx = s.x1 - s.x0, dy = s.y1 - s.y0, l = dx * dx + dy * dy;
      const int x0 = std::max(0, (int)((std::min(s.x0, s.x1) - edge + ox) * N)), x1 = std::min(W, (int)((std::max(s.x0, s.x1) + edge + ox) * N) + 1);
      const int y0 = std::max(0, (int)((std::min(s.y0, s.y1) - edge + oy) * N)), y1 = std::min(H, (int)((std::max(s.y0, s.y1) + edge + oy) * N) + 1);
      for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) {
        const float px = (i + .5f) / N - ox - s.x0, py = (j + .5f) / N - oy - s.y0, t = l > 0 ? std::clamp((px * dx + py * dy) / l, 0.f, 1.f) : 0, ex = px - t * dx, ey = py - t * dy;
        if (ex * ex + ey * ey <= edge * edge) in[(size_t)j * W + i] = 1;
      }
    }
    std::vector<uint8_t> o((size_t)w * h);
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
      int c = 0;
      for (int b = 0; b < N; b++) for (int a = 0; a < N; a++) c += in[(size_t)(j * N + b) * W + i * N + a];
      o[(size_t)(h - 1 - j) * w + i] = (uint8_t)(c * 255 / (N * N));
    }
    return o;
  }
};
