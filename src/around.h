// The way round things in a fight. A creature used to walk straight at the other one; with a wall, a pond or a rock
// in between both pushed against it from their two sides and struck at the air, for a minute and longer.
#pragma once

static bool straight(V3 from, V3 to) {
  const int n = (int)std::ceil(flat(from, to) / .2f);
  for (int i = 1; i <= n; i++) {
    const V3 at = mixv(from, to, i / (float)n);
    if (flat(from, at) > .3f && flat(at, to) > .3f && blocked(at, .24f, true)) return false;   // its own feet and the other's may stand close to a wall
  }
  return true;
}

// where to walk now on the way from one place to another: a corner of the shortest way round, or the place itself
static V3 cornerTo(V3 from, V3 to) {
  static const float STEP = .5f, EDGE = 5;
  const float x0 = std::min(from.x, to.x) - EDGE, z0 = std::min(from.z, to.z) - EDGE;
  const int w = (int)((std::fabs(from.x - to.x) + 2 * EDGE) / STEP) + 1, h = (int)((std::fabs(from.z - to.z) + 2 * EDGE) / STEP) + 1;
  if (w * h > 6000) return to;
  // the squares lie so that the creature stands on one of them
  const int sx = (int)((from.x - x0) / STEP), sz = (int)((from.z - z0) / STEP), start = sz * w + sx;
  auto place = [&](int i) { return from + V3{(i % w - sx) * STEP, 0, (i / w - sz) * STEP}; };
  std::vector<signed char> open(w * h, -1);
  auto isOpen = [&](int i) { if (open[i] < 0) open[i] = i == start || !blocked(place(i), .24f, true); return open[i] == 1; };
  std::vector<int> back(w * h, -1);
  std::vector<int> line{start};
  back[start] = start;
  int best = start;
  float nearest = flat(from, to);
  for (size_t q = 0; q < line.size() && nearest > STEP * .75f; q++) {
    const int at = line[q], x = at % w, z = at / w;
    static const int DX_[8] = {1, -1, 0, 0, 1, 1, -1, -1}, DZ_[8] = {0, 0, 1, -1, 1, -1, 1, -1};
    for (int d = 0; d < 8; d++) {
      const int nx = x + DX_[d], nz = z + DZ_[d], next = nz * w + nx;
      if (nx < 0 || nz < 0 || nx >= w || nz >= h || back[next] >= 0 || !isOpen(next)) continue;
      if (d > 3 && (!isOpen(z * w + nx) || !isOpen(nz * w + x))) continue;   // not across a corner
      back[next] = at;
      line.push_back(next);
      const float left = flat(place(next), to);
      if (left < nearest - 1e-3f) { nearest = left; best = next; }
    }
  }
  for (int at = best; at != start; at = back[at]) if (straight(from, place(at)) || back[at] == start) return place(at);
  return to;
}

static bool oldWay() { static const bool old = getenv("HD_AROUND") && !atoi(getenv("HD_AROUND")); return old; }   // test: as it was

// the same, worked out anew only now and then
static V3 roundTo(RtMon& m, V3 to, float dt) {
  if (oldWay() || straight(m.p, to)) { m.viaT = 0; return to; }
  m.viaT -= dt;
  if (m.viaT <= 0 || flat(m.p, m.via) < .15f) { m.via = cornerTo(m.p, to); m.viaT = .35f; }
  return m.via;
}

// a leap ends at the wall in between, and so does whatever is thrown; a beam and a wave pass over it
static bool inVain(const RtMon& m, const RtMove& q, V3 target) {
  if (oldWay()) return false;
  if (q.style == MELEE) return !straight(m.p, target);
  if (q.style != SHOT) return false;
  const int n = (int)std::ceil(flat(m.p, target) / .2f);
  for (int i = 1; i < n; i++) {
    const V3 at = mixv(m.p, target, i / (float)n);
    const int x = (int)std::floor(at.x), y = (int)std::floor(at.z - .05f);
    if (cellSolid(x, y) && cellKind(x, y) != 17) return true;
  }
  return false;
}

// for the checks: the longest time in a row that something stood between the two and nobody was hit, in seconds
static float apartNow = 0, apartLongest = 0;
static void countApart(RtMon& a, RtMon& b, float dt) {
  static float health = 0;
  const float now = a.hp + b.hp;
  apartNow = rt.t < 2 * dt || now != health || straight(a.p, b.p) ? 0 : apartNow + dt;
  health = now;
  apartLongest = std::max(apartLongest, apartNow);
}
