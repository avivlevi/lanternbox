// The eight badges as real pieces: each one is a shape worked out by formula (rim, enamel, cut faces), turned once into a picture of
// directions and colours. Nothing here comes from the game file. Included by badge.h.
struct MdSpot { float d = -1, h = 0; V3 c{0, 0, 0}; float metal = 0; };   // d: how far inside the outline; h: height; both in halves of the badge
static const int MD_N = 384;
static const float MD_EXT = 1.05f;
struct MdPic { std::vector<float> d, h; std::vector<u8> dir, col; };

static float mdHump(float d, float w) { const float u = 2 * d / w - 1; return u > -1 && u < 1 ? std::sqrt(1 - u * u) : 0; }
static float mdDome(float d, float w) { const float u = 1 - std::min(1.f, std::max(0.f, d) / w); return std::sqrt(std::max(0.f, 1 - u * u)); }
static float mdOct(float x, float y, float r) { float m = 0; for (int i = 0; i < 4; i++) { const float a = i * .785398f; m = std::max(m, std::fabs(x * std::cos(a) + y * std::sin(a))); } return r - m; }

// an outline through points; a third number of 1 makes a sharp corner there
struct MdLine {
  std::vector<std::array<float, 2>> p;
  MdLine(std::initializer_list<std::array<float, 3>> k0, float scale = 1, float dx = 0, float dy = 0, float turn = 0) {
    std::vector<std::array<float, 3>> k(k0);
    const int n = (int)k.size(); const float C_ = std::cos(turn), S_ = std::sin(turn);
    for (int i = 0; i < n; i++) {
      const auto &a = k[(i + n - 1) % n], &b = k[i], &c = k[(i + 1) % n], &e = k[(i + 2) % n];
      for (int j = 0; j < 7; j++) {
        const float t = j / 7.f, t2 = t * t, t3 = t2 * t; float q[2];
        for (int z = 0; z < 2; z++) {
          const float m0 = b[2] > 0 ? (c[z] - b[z]) * .8f : (c[z] - a[z]) * .5f, m1 = c[2] > 0 ? (c[z] - b[z]) * .8f : (e[z] - b[z]) * .5f;
          q[z] = (2 * t3 - 3 * t2 + 1) * b[z] + (t3 - 2 * t2 + t) * m0 + (3 * t2 - 2 * t3) * c[z] + (t3 - t2) * m1;
        }
        p.push_back({(q[0] * C_ - q[1] * S_) * scale + dx, (q[0] * S_ + q[1] * C_) * scale + dy});
      }
    }
  }
  float in(float x, float y) const {
    float best = 1e9f; bool inside = false;
    for (size_t i = 0, j = p.size() - 1; i < p.size(); j = i++) {
      const float ex = p[j][0] - p[i][0], ey = p[j][1] - p[i][1], wx = x - p[i][0], wy = y - p[i][1];
      const float t = std::clamp((wx * ex + wy * ey) / std::max(1e-9f, ex * ex + ey * ey), 0.f, 1.f), bx = wx - ex * t, by = wy - ey * t;
      best = std::min(best, bx * bx + by * by);
      if ((p[i][1] > y) != (p[j][1] > y) && x < ex * (y - p[i][1]) / ey + p[i][0]) inside = !inside;
    }
    return inside ? std::sqrt(best) : -std::sqrt(best);
  }
};

static const V3 MD_GOLD{1.f, .77f, .36f}, MD_SILVER{.90f, .92f, .96f};
// a polished rim, and behind it enamel that rises softly
static MdSpot mdEnamel(float d, float w, V3 rim, V3 c, float round_, float up) {
  MdSpot s; s.d = d;
  if (d < w) { s.h = .13f * mdHump(d, w); s.c = rim; s.metal = 1; }
  else { s.h = .035f + up * mdDome(d - w, round_); s.c = c; }
  return s;
}

static MdSpot mdAt(int id, float x, float y) {
  MdSpot s;
  switch (id) {
    case 0: {   // a cut stone of steel: eight faces, a step, eight flatter ones
      const float d = mdOct(x, y, .87f); s.d = d; s.metal = 1; s.c = {.74f, .77f, .83f};
      if (d < .30f) s.h = .03f + d * .62f;
      else if (d < .345f) { s.h = .165f; s.c = {.30f, .33f, .39f}; }
      else s.h = .200f + std::min(d - .345f, .20f) * .30f, s.c = {.84f, .87f, .92f};
      if (d > .545f) s.h = .262f, s.c = {.92f, .94f, .98f};
      return s;
    }
    case 1: {   // a drop
      static const MdLine o({{0, .95f, 1}, {.20f, .52f, 0}, {.47f, .12f, 0}, {.60f, -.30f, 0}, {.43f, -.72f, 0}, {0, -.90f, 0}, {-.43f, -.72f, 0}, {-.60f, -.30f, 0}, {-.47f, .12f, 0}, {-.20f, .52f, 0}});
      static const MdLine i({{0, .95f, 1}, {.20f, .52f, 0}, {.47f, .12f, 0}, {.60f, -.30f, 0}, {.43f, -.72f, 0}, {0, -.90f, 0}, {-.43f, -.72f, 0}, {-.60f, -.30f, 0}, {-.47f, .12f, 0}, {-.20f, .52f, 0}}, .50f, 0, -.17f);
      const float g = cl01((y + .8f) / 1.5f), e = i.in(x, y);
      s = mdEnamel(o.in(x, y), .085f, MD_SILVER, mixv({.05f, .30f, .86f}, {.22f, .62f, 1.f}, g), .34f, .17f);
      if (e > 0) s.c = mixv({.34f, .72f, 1.f}, {.72f, .92f, 1.f}, g), s.h += .05f * mdDome(e, .05f);
      return s;
    }
    case 2: {   // a sun with eight rays, each one folded along its middle
      const float a = std::atan2(y, x), r = std::hypot(x, y), q = std::fabs(std::fmod(a + 6.283185f + .392699f, .785398f) - .392699f);
      const float px = r * std::cos(q), py = r * std::sin(q);   // the ray points along px, from its tip at .95 down to a valley
      const float vx = .60f * std::cos(.392699f), vy = .60f * std::sin(.392699f), ex = vx - .95f, ey = vy, l = std::hypot(ex, ey);
      s.d = (py * ex - (px - .95f) * ey) / l;
      const float o = mdOct(x * .92388f - y * .382683f, x * .382683f + y * .92388f, .46f);
      if (o <= 0) { s.h = .03f + .62f * std::min(s.d, .5f); s.c = {1.f, .50f, .10f}; s.metal = .62f; if (s.d < .035f) s.c = MD_GOLD, s.metal = 1; }
      else { const MdSpot k = mdEnamel(o, .075f, MD_GOLD, {1.f, .80f, .18f}, .22f, .10f); s.h = k.h + .14f; s.c = k.c; s.metal = k.metal; }
      return s;
    }
    case 3: {   // a flower of eight colours
      static const V3 P[8] = {{.95f, .16f, .18f}, {1.f, .50f, .10f}, {1.f, .82f, .14f}, {.30f, .78f, .24f}, {.10f, .74f, .68f}, {.16f, .44f, .96f}, {.52f, .28f, .90f}, {.98f, .36f, .66f}};
      const float a = std::atan2(x, y) + 6.283185f, r = std::hypot(x, y); const int i = (int)std::floor(a / .785398f + .5f) & 7;
      const float q = i * .785398f, u = x * std::sin(q) + y * std::cos(q), v = x * std::cos(q) - y * std::sin(q);
      const float R = .262f, ell = u > .62f ? R - std::hypot(u - .62f, v) : std::min(R * (.42f + .58f * cl01(u / .62f)) - std::fabs(v), u + .2f);
      const float c = .31f - r;
      s = mdEnamel(ell, .055f, MD_GOLD, P[i], .20f, .13f);
      s.d = std::max(ell, c);
      if (c > 0) { const MdSpot k = mdEnamel(c, .07f, MD_GOLD, {1.f, .95f, .80f}, .20f, .10f); s.h = k.h + .05f; s.c = k.c; s.metal = k.metal; }
      return s;
    }
    case 4: {   // a heart, with a smaller one cut into it
      static const std::initializer_list<std::array<float, 3>> H = {{0, .50f, 1}, {.20f, .76f, 0}, {.52f, .82f, 0}, {.84f, .60f, 0}, {.90f, .22f, 0}, {.68f, -.20f, 0}, {.34f, -.56f, 0}, {0, -.88f, 1}, {-.34f, -.56f, 0}, {-.68f, -.20f, 0}, {-.90f, .22f, 0}, {-.84f, .60f, 0}, {-.52f, .82f, 0}, {-.20f, .76f, 0}};
      static const MdLine o(H), i(H, .56f, 0, .03f);
      const float e = i.in(x, y), g = cl01((y + .8f) / 1.6f);
      s = mdEnamel(o.in(x, y), .085f, {1.f, .84f, .74f}, mixv({.82f, .08f, .32f}, {1.f, .32f, .56f}, g), .30f, .15f);
      if (e > 0) s.c = mixv({1.f, .34f, .58f}, {1.f, .66f, .80f}, g), s.h = .20f + .34f * std::min(e, .16f);
      return s;
    }
    case 5: {   // two rings of gold and a round heart
      const float r = std::hypot(x, y), d = .88f - r; s.d = d; s.metal = 1; s.c = MD_GOLD;
      if (d < .15f) s.h = .16f * mdHump(d, .15f);
      else if (d < .25f) s.h = .03f, s.c = {.62f, .30f, .04f}, s.metal = .25f;
      else if (d < .42f) s.h = .05f + .10f * mdHump(d - .25f, .17f), s.c = {1.f, .84f, .48f};
      else if (d < .49f) s.h = .04f, s.c = {.62f, .30f, .04f}, s.metal = .25f;
      else s.h = .06f + .20f * mdDome(d - .49f, .36f), s.c = {1.f, .80f, .38f};
      return s;
    }
    case 6: {   // a flame in a flame
      static const MdLine o({{0, -.88f, 0}, {.42f, -.78f, 0}, {.72f, -.44f, 0}, {.80f, .02f, 0}, {.74f, .62f, 1}, {.52f, .30f, 0}, {.36f, .26f, 1}, {.30f, .58f, 0}, {.02f, .96f, 1}, {-.14f, .62f, 0}, {-.34f, .30f, 1}, {-.50f, .34f, 0}, {-.76f, .66f, 1}, {-.80f, .02f, 0}, {-.72f, -.44f, 0}, {-.42f, -.78f, 0}});
      static const MdLine i({{0, -.62f, 0}, {.32f, -.52f, 0}, {.42f, -.22f, 0}, {.26f, .10f, 0}, {.04f, .46f, 1}, {-.10f, .16f, 0}, {-.36f, -.06f, 0}, {-.42f, -.30f, 0}, {-.28f, -.54f, 0}});
      const float e = i.in(x, y), g = cl01((y + .8f) / 1.6f);
      s = mdEnamel(o.in(x, y), .080f, MD_GOLD, mixv({1.f, .26f, .08f}, {.86f, .06f, .08f}, g), .28f, .15f);
      if (e > 0) s.c = mixv({1.f, .86f, .26f}, {1.f, .46f, .10f}, cl01((y + .6f) / 1.f)), s.h = std::max(s.h, .17f) + .06f * mdDome(e, .10f);
      return s;
    }
    default: {   // a leaf with a rib of gold, both halves folded
      const float T = 2.32f, u = x * std::cos(T) + y * std::sin(T), v = -x * std::sin(T) + y * std::cos(T);
      static const MdLine o({{-1.02f, .055f, 0}, {-.62f, .075f, 1}, {-.50f, .34f, 0}, {-.22f, .47f, 0}, {-.10f, .33f, 1}, {.06f, .50f, 0}, {.36f, .47f, 0}, {.42f, .31f, 1}, {.62f, .33f, 0}, {.82f, .17f, 0}, {1.0f, 0, 1}, {.84f, -.19f, 0}, {.60f, -.36f, 0}, {.36f, -.32f, 1}, {.24f, -.49f, 0}, {-.04f, -.51f, 0}, {-.16f, -.34f, 1}, {-.32f, -.47f, 0}, {-.54f, -.34f, 0}, {-.62f, -.075f, 1}, {-1.02f, -.055f, 0}});
      const float d = o.in(u, v), rib = .040f * (1 - .5f * cl01((u + .6f) / 1.4f)) - std::fabs(v);
      s = mdEnamel(d, .062f, MD_GOLD, v > 0 ? V3{.20f, .74f, .26f} : V3{.08f, .54f, .22f}, .10f, .05f);
      if (d >= .062f) s.h += .20f * std::fabs(v) * mdDome(d - .062f, .12f);
      if ((rib > 0 && u < .74f) || u < -.62f) s.h = std::max(s.h, .06f + .08f * mdHump(rib + .0f, .08f)), s.c = MD_GOLD, s.metal = 1;
      return s;
    }
  }
}

static MdPic mdBake(int id) {
  const int N = MD_N; MdPic o;
  o.d.resize(N * N); o.h.resize(N * N); o.dir.resize(N * N * 4); o.col.resize(N * N * 4);
  std::vector<V3> c(N * N); std::vector<float> m(N * N);
  for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) {
    MdSpot s = mdAt(id, ((i + .5f) / N * 2 - 1) * MD_EXT, ((j + .5f) / N * 2 - 1) * MD_EXT);
    const int q = j * N + i; o.d[q] = s.d; o.h[q] = s.d > 0 ? s.h : 0; c[q] = s.c; m[q] = s.metal;
  }
  // corners and grooves catch less light
  std::vector<float> b = o.h, t(N * N);
  for (int k = 0; k < 4; k++) { const int R = 5, dx = k & 1 ? N : 1; for (int q = 0; q < N * N; q++) { float a = 0; int n = 0; for (int r = -R; r <= R; r++) { const int z = q + r * dx; if (z >= 0 && z < N * N) a += b[z], n++; } t[q] = a / n; } b.swap(t); }
  const float cell = 2 * MD_EXT / N;
  for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) {
    const int q = j * N + i, l = j * N + std::max(0, i - 1), r = j * N + std::min(N - 1, i + 1), u = std::min(N - 1, j + 1) * N + i, d = std::max(0, j - 1) * N + i;
    V3 n{-(o.h[r] - o.h[l]) / (2 * cell), -(o.h[u] - o.h[d]) / (2 * cell), 1}; n = n * (1 / std::sqrt(dot(n, n)));
    const float ao = std::clamp(1 - 9.f * (b[q] - o.h[q]), .35f, 1.f);
    const float D[4] = {n.x * .5f + .5f, n.y * .5f + .5f, n.z * .5f + .5f, m[q]}, K[4] = {c[q].x, c[q].y, c[q].z, ao};
    for (int k = 0; k < 4; k++) { o.dir[q * 4 + k] = (u8)(std::clamp(D[k], 0.f, 1.f) * 255 + .5f); o.col[q * 4 + k] = (u8)(std::clamp(K[k], 0.f, 1.f) * 255 + .5f); }
  }
  o.h = b;   // the body itself only follows the large forms
  return o;
}
