// The scenery and the effects of the eight leaders' fights. The floor and the edge of each ground are in gyms.h, the shapes come from tools/leaders.py.
// Everything here is worked out anew for every picture from two clocks: ar.t (seconds since the split screen opened) and rt.T.
static const float PI2 = 6.28319f;

// how a thing comes in, and leaves again when the fight is over
enum { COMES_UP, COMES_DOWN, COMES_OPEN };

struct LeadProp {
  const char* shape;
  V3 at;                 // seen from the middle of the back edge: x to the right, y up, z towards us
  float size = 1, yaw = 0, delay = 0;
  int comes = COMES_UP;
  V3 dye{1, 1, 1};
  bool landed = false;
};
struct LeadLight { V3 at, colour; float power = 1; };

static struct Lead {
  std::vector<LeadProp> props;
  float beat = 0;        // 1 when somebody is hit, then it dies down: the place answers to the fight
  float cheer = 0;       // the same for a creature that is beaten
  float foeHp = 0, meHp = 0, next = 0, arcT = 9;
  int down = 0, arc = 0;
  float party = 0;       // seconds since the victory
} lead;

static bool leadOn() { return ar.on; }
static bool leadHere() { return ar.on && ar.who != LEAD_ELEMENT; }   // a leader's own things and light, not the ground alone
static bool isElite() { return ar.who > LEAD_EARTH; }
static float eliteApron(int);static void elitePlan();static void eliteDraw(bool);static float eliteDark();static void eliteLights(std::vector<LeadLight>&);static void eliteFx(Mesh&,V3,V3,V3);static void eliteBurst(float);static void eliteOften(float);
// plain floor round the ground, for the things that stand there
static float leadApron(int who) {
  if (who > LEAD_EARTH) return eliteApron(who);
  switch (who) {
    case LEAD_ROCK: return 2.4f;
    case LEAD_BOLT: return 1.9f;
    case LEAD_GRASS: return 2.0f;
    case LEAD_POISON: return 2.0f;
    case LEAD_MIND: return 1.6f;
    case LEAD_EARTH: return 2.0f;
  }
  return 0;
}

// ---------- the shapes, each one once in the memory of the graphics chip ----------
struct LeadMesh { GLuint vao = 0, vbo = 0; int n = 0; };
static std::map<std::string, LeadMesh> leadMeshes;
static void leadForget() { leadMeshes.clear(); }   // after a new graphics context: the old numbers mean nothing there

static LeadMesh& leadMesh(const std::string& name) {
  LeadMesh& m = leadMeshes[name];
  if (m.vao) return m;
  if (!models.count(name)) loadModel(assetDir, name.c_str());
  const bool sways = name == "lead_bamboo" || name == "lead_arch";
  Mesh o;
  putModel(o, name, {0, 0, 0}, 1, 0, sways ? 3 : 1);
  for (Vtx& v : o) if (std::max({v.c[0], v.c[1], v.c[2]}) > 1.15f) v.c[3] = 12;   // shines by itself
  glGenVertexArrays(1, &m.vao);
  glGenBuffers(1, &m.vbo);
  glBindVertexArray(m.vao);
  glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
  glBufferData(GL_ARRAY_BUFFER, std::max<size_t>(1, o.size()) * sizeof(Vtx), o.data(), GL_STATIC_DRAW);
  attribs();
  m.n = (int)o.size();
  models.erase(name);
  return m;
}

struct Quat { float x = 0, y = 0, z = 0, w = 1; };
static Quat operator*(Quat a, Quat b) {
  return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
          a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
static Quat about(V3 axis, float angle) {
  const float s = std::sin(angle / 2);
  return {axis.x * s, axis.y * s, axis.z * s, std::cos(angle / 2)};
}
static const V3 AX{1, 0, 0}, AY{0, 1, 0}, AZ{0, 0, 1};
static V3 turned(Quat q, V3 v) {
  const V3 u{q.x, q.y, q.z}, t = cross(u, v) * 2.f;
  return v + t * q.w + cross(u, t);
}

static GLuint leadProg;
static bool leadShade = false;   // drawing the picture of the shadows
static void leadPut(const char* shape, V3 at, float size, Quat q, float high = 1, V3 dye = {1, 1, 1}) {
  if (std::fabs(size) < .01f) return;
  // what stands behind the ground of the Elite Four is taller than a room: its shadow would lie right across the fight
  if (leadShade && isElite() && (strstr(shape, "_wall_") || strstr(shape, "_icefan") || strstr(shape, "_fist") || strstr(shape, "_gong") || strstr(shape, "_banner"))) return;
  LeadMesh& m = leadMesh(shape);
  glUniform4f(glGetUniformLocation(leadProg, "put"), at.x, at.y, at.z, size);
  glUniform4f(glGetUniformLocation(leadProg, "turn"), q.x, q.y, q.z, q.w);
  glUniform1f(glGetUniformLocation(leadProg, "high"), high);
  glUniform3f(glGetUniformLocation(leadProg, "dye"), dye.x, dye.y, dye.z);
  glBindVertexArray(m.vao);
  glDrawArrays(GL_TRIANGLES, 0, m.n);
}

// ---------- where everything stands ----------
static V3 leadBack() { const GymRect f = gymField(); return {(f.x0 + f.x1) / 2, 0, f.z0}; }
static V3 leadAt(V3 p) { return leadBack() + p; }

static void leadPlan() {
  lead = Lead();
    lead.foeHp = rt.foe.hp;
  lead.meHp = rt.me.hp;
  auto& L = lead.props;
  // the same thing on both sides, the right one a moment later
  auto pair = [&](const char* s, float x, float y, float z, float size, float yaw, float delay, int comes = COMES_UP) {
    L.push_back({s, {-x, y, z}, size, yaw, delay, comes});
    L.push_back({s, {x, y, z}, size, -yaw, delay + .09f, comes});
  };
  // what closes the place: behind them, and the back half of both sides
  auto walls = [&](const char* s, V3 dye, float out, float size = 1) {
    const float side = 6.f + out, back = -out - .25f;
    for (int i = 0; i < 6; i++) L.push_back({s, {-7.5f + 3 * i, 0, back}, size, 0, .12f + .05f * std::fabs(i - 2.5f), COMES_UP, dye});
    for (int i = 0; i < 2; i++) for (int s2 : {-1, 1}) L.push_back({s, {s2 * (side + .45f), -1.25f * i, back + 1.6f + 3 * i}, size, -s2 * 1.5708f, .34f + .1f * i, COMES_UP, dye * .85f});
  };
  switch (ar.who) {
    case LEAD_ROCK:
      walls("lead_wall_rock", {.86f, .72f, .58f}, 2.5f);
      pair("lead_fossil", 3.0f, 0, -1.55f, 1.25f, .16f, .75f);
      pair("lead_needle_0", 5.1f, 0, -1.65f, 1.15f, .5f, 1.00f);
      pair("lead_needle_1", 7.2f, 0, .4f, 1.1f, 1.4f, 1.25f);
      pair("lead_needle_2", 7.3f, 0, 2.7f, 1.1f, 2.2f, 1.45f);
      pair("lead_needle_1", 7.4f, 0, 5.3f, .9f, 3.0f, 1.60f);
      pair("lead_amber", 1.45f, 0, -1.35f, 1.0f, .3f, 1.35f, COMES_OPEN);
      pair("lead_amber", 6.6f, 0, 1.6f, .9f, 1.f, 1.65f, COMES_OPEN);
      pair("lead_amber", 6.8f, 0, 4.1f, .8f, 2.f, 1.75f, COMES_OPEN);
      break;
    case LEAD_WATER:
      walls("lead_wall_water", {.92f, .95f, 1.f}, 1.55f);
      pair("lead_shell", 3.3f, -.25f, -.85f, 1.35f, .14f, .70f);
      break;
    case LEAD_BOLT:
      walls("lead_wall_bolt", {1, 1, 1}, 2.0f);
      pair("lead_coil", 5.1f, 0, -1.0f, 1.15f, 0, .55f, COMES_DOWN);
      pair("lead_cells", 2.7f, 0, -.95f, 1.15f, 0, .95f, COMES_DOWN);
      pair("lead_coil", 7.0f, 0, 3.6f, .95f, 0, 1.15f, COMES_DOWN);
      break;
    case LEAD_GRASS:
      walls("lead_wall_grass", {1, 1, 1}, 2.1f);
      L.push_back({"lead_arch", {0, 0, -1.15f}, 1.12f, 0, .55f, COMES_UP});
      break;
    case LEAD_POISON:
      pair("lead_bamboo", 4.3f, 0, -1.35f, 1.10f, .2f, .45f);
      pair("lead_bamboo", 6.0f, 0, -.95f, .95f, 1.9f, .60f);
      pair("lead_bamboo", 7.3f, 0, 2.6f, 1.0f, 2.9f, .80f);
      pair("lead_bamboo", 7.4f, 0, 5.6f, .85f, .9f, .95f);
      pair("lead_lantern", 2.3f, 0, -.85f, 1.2f, 0, .85f);
      pair("lead_lantern", 6.8f, 0, .8f, 1.1f, 0, 1.05f);
      pair("lead_lantern", 6.8f, 0, 4.2f, 1.0f, 0, 1.25f);
      break;
    case LEAD_FIRE:
      walls("lead_wall_rock", {.46f, .27f, .25f}, 2.1f);
      pair("lead_volcano", 5.0f, -.35f, -1.15f, 1.20f, .4f, .75f);
      pair("lead_basalt", 2.3f, -.30f, -.95f, 1.0f, .3f, 1.05f);
      pair("lead_basalt", 7.0f, -.35f, 2.3f, .95f, 1.3f, 1.25f);
      pair("lead_basalt", 7.0f, -.35f, 5.7f, .80f, 2.1f, 1.40f);
      break;
    case LEAD_EARTH:
      walls("lead_wall_rock", {.60f, .50f, .42f}, 2.1f);
      pair("lead_shard", 6.0f, 0, 8.6f, .9f, .4f, 1.55f);
      pair("lead_shard", 4.55f, 0, -.35f, .8f, 1.1f, 1.30f);
      pair("lead_tooth_1", 1.7f, 0, -1.0f, 1.0f, .2f, .75f);
      pair("lead_tooth_0", 3.3f, 0, -1.25f, 1.1f, .5f, .92f);
      pair("lead_column", 5.2f, 0, -1.35f, 1.15f, .3f, 1.10f);
      pair("lead_tooth_0", 7.0f, 0, .5f, 1.0f, 1.2f, 1.25f);
      pair("lead_tooth_2", 6.9f, 0, 2.4f, 1.1f, .2f, 1.38f);
      pair("lead_tooth_1", 7.0f, 0, 4.4f, 1.1f, 2.f, 1.50f);
      pair("lead_tooth_2", 6.6f, 0, 7.0f, 1.0f, 1.f, 1.62f);
      break;
    default: break;
  }
  if (isElite()) elitePlan();
  for (const LeadProp& p : L) leadMesh(p.shape);   // now, while the two pictures cover the screen: a later first look would make the opening stumble
}

// ---------- drawing ----------
static float leadWave(float seed, float speed = 1.6f) { return std::sin(rt.T * speed + seed * 2.4f); }

static void leadStanding(const LeadProp& p) {
  const float k = arenaDone(p.delay, .55f);
  if (k <= 0) return;
  V3 at = leadAt(p.at);
  float size = p.size, high = 1;
  if (p.comes == COMES_UP) at.y -= 3.1f * size * (1 - gymPop(k));
  else if (p.comes == COMES_OPEN) size *= gymPop(k);
  else if (ar.back) at.y -= 3.f * size * (1 - k);
  else {   // drops, and bounces once
    const float t = (ar.t - p.delay) / .55f, u = t < .62f ? 1 - (t / .62f) * (t / .62f) : t < 1 ? .035f * (1 - std::pow((t - .81f) / .19f, 2.f)) : 0;
    at.y += 7.f * u;
    if (t > .62f && t < .82f) high = 1 - .14f * std::sin((t - .62f) / .20f * 3.14f);
  }
  leadPut(p.shape, at, size, about(AY, p.yaw), high, p.dye);
}

// a flower that opens leaf by leaf and looks at us
static void leadBloom(V3 at, float size, float lean, float delay, int leaves) {
  const float grown = gymPop(arenaDone(delay, .45f)), open = gymPop(arenaDone(delay + .22f, .9f));
  if (grown <= 0) return;
  const Quat face = about(AX, lean + .03f * leadWave(at.x));
  size *= std::min(1.f, grown) * (1 + .05f * lead.beat);
  for (int ring = 0; ring < 2; ring++)
    for (int i = 0; i < leaves; i++) {
      const float a = PI2 * (i + ring * .5f) / leaves, shut = ring ? 1.42f : 1.30f, wide = ring ? .78f : .22f;
      const float up = shut + (wide - shut) * open + .035f * leadWave(i + at.x, 2.1f);
      leadPut("lead_petal", at + turned(face, {0, ring * .05f * size, 0}), size * (ring ? .74f : 1.f), face * about(AY, a) * about(AZ, up));
    }
  leadPut("lead_heart", at + turned(face, {0, .03f * size, 0}), size * .95f * open, face);
  for (int i = 0; i < 3; i++) leadPut("lead_leaf", at + turned(face, {0, -.12f * size, 0}), size * 1.15f, face * about(AY, .9f + i * 2.1f) * about(AZ, -.12f));
}

static void leadDraw(GLuint prog, bool shadow) {
  if (!leadHere() || (ar.t <= 0 && !ar.back)) return;
  leadProg = prog; leadShade = shadow;
  const GymRect f = gymField();
  const V3 b = leadBack();
  const float width = (f.x1 - f.x0) / 2;
  for (auto& p : lead.props) leadStanding(p);
  if (isElite()) eliteDraw(shadow);

  if (ar.who == LEAD_WATER) {
    // columns of water, one after the other, and they leap when somebody is hit
    const float X[10] = {-1.45f, 1.45f, -5.5f, 5.5f, -6.75f, 6.75f, -6.75f, 6.75f, -6.7f, 6.7f}, Z[10] = {-.75f, -.75f, -.75f, -.75f, 1.5f, 1.5f, 4.3f, 4.3f, 7.4f, 7.4f};
    for (int i = 0; i < 10; i++) {
      const float k = arenaDone(.35f + .13f * i, .5f);
      if (k <= 0) continue;
      const float burst = ar.back ? 0 : std::max(0.f, 1 - std::fabs(ar.t - .75f - .13f * i) / .45f);
      const float tall = (i < 4 ? 1.5f : 1.15f) * k * (1 + .10f * leadWave(i, 3.1f) + 1.1f * burst + .55f * lead.beat);
      if (!shadow) leadPut("lead_spout", b + V3{X[i], -.26f, Z[i]}, .95f, about(AY, rt.T * (i & 1 ? 1.4f : -1.4f)), std::max(.02f, tall));
    }
    // the ropes of the swimming lanes
    const float k = gymPop(arenaDone(1.1f, .6f));
    auto rope = [&](V3 a, V3 e, float yaw) {
      const int n = (int)(flat(a, e) / 1.04f);
      for (int i = 0; i <= n; i++) {
        V3 p = mixv(a, e, i / (float)n);
        p.y = -.20f + .035f * std::sin(rt.T * 2 + p.x + p.z) - .5f * (1 - k);
        leadPut("lead_float", p, .95f, about(AY, yaw) * about(AZ, .07f * std::cos(rt.T * 2 + p.x + p.z)));
      }
    };
    rope({f.x0 - .7f, 0, f.z1 + .98f}, {f.x1 + .7f, 0, f.z1 + .98f}, 0);
    rope({f.x0 - 1.12f, 0, f.z0 + .4f}, {f.x0 - 1.12f, 0, f.z1 + .3f}, 1.5708f);
    rope({f.x1 + 1.12f, 0, f.z0 + .4f}, {f.x1 + 1.12f, 0, f.z1 + .3f}, 1.5708f);
  }
  if (ar.who == LEAD_GRASS) {
    for (int s : {-1, 1}) {
      leadBloom(b + V3{s * 4.35f, 1.05f, -1.25f}, 1.45f, .95f, 1.0f + .12f * s, 8);
      leadBloom(b + V3{s * 6.75f, .95f, 1.7f}, .72f, .75f, 1.35f + .1f * s, 6);
      leadBloom(b + V3{s * 6.75f, .95f, 5.0f}, .72f, .60f, 1.55f + .1f * s, 6);
    }
    if (!shadow && !ar.back)
      for (int i = 0; i < 7; i++) {   // butterflies: two leaves of a flower that beat
        const float a = rt.T * (.35f + .05f * i) + i * 1.9f, come = smooth01((ar.t - 1.6f - .15f * i) / .8f);
        const V3 p = b + V3{std::sin(a) * (width - .6f), 1.5f + .35f * std::sin(a * 3.1f + i), 2.2f + 2.9f * std::cos(a * .77f + i)};
        const float flap = .25f + .95f * std::fabs(std::sin(rt.T * 9 + i));
        const Quat q = about(AY, a + 1.57f);
        for (int s : {-1, 1}) leadPut("lead_petal", p, .23f * come, q * about(AY, s * 1.2f) * about(AZ, flap));
      }
  }
  if (ar.who == LEAD_POISON) {   // four throwing stars fly out and stay where they hit
    const V3 to[4] = {{-width + .15f, .30f, .1f}, {width - .15f, .30f, .1f}, {-width - .2f, .25f, 6.9f}, {width + .2f, .25f, 6.9f}};
    for (int i = 0; i < 4; i++) {
      const float t = ar.back ? arenaDone(0, .5f) : cl01((ar.t - 1.25f - .10f * i) / .32f);
      if (t <= 0) continue;
      const V3 from = rt.boss + V3{0, 1.f, .1f} - b;
      V3 p = mixv(from, to[i], t);
      p.y += .7f * std::sin(t * 3.14f);
      const Quat stuck = about(AZ, to[i].x < 0 ? .95f : -.95f) * about(AX, .5f);
      leadPut("lead_star", b + p, .62f * (ar.back ? t : 1), t < 1 && !ar.back ? about(AX, .5f) * about(AY, ar.t * 30) : stuck);
    }
  }
  if (ar.who == LEAD_MIND) {
    // three rings that turn in each other, behind the leader
    const float k = gymPop(arenaDone(.75f, .9f)), T = rt.T;
    const V3 c = b + V3{0, 2.35f + .10f * leadWave(1), -1.15f};
    const float quick = 1.f + .25f * lead.cheer;
    if (!shadow) {
      leadPut("lead_ring", c, 1.60f * k, about(AX, 1.25f + .25f * std::sin(T * .5f)) * about(AZ, .15f * std::sin(T * .37f)) * about(AY, T * .7f * quick));
      leadPut("lead_ring", c, 1.26f * k, about(AZ, .9f + T * .55f) * about(AX, 1.1f) * about(AY, -T));
      leadPut("lead_ring", c, .92f * k, about(AY, T * .8f) * about(AX, 1.57f) * about(AY, T * 1.3f));
      leadPut("lead_gem_0", c - V3{0, .42f * k, 0}, .78f * k, about(AY, T * 1.1f));
      // crystals that go round the whole ground, high behind and low in front of us
      for (int i = 0; i < 12; i++) {
        const float a = PI2 * i / 12 + T * .16f, g = arenaDone(.9f + .07f * i, .6f), front = .5f + .5f * std::sin(a);
        const V3 p = b + V3{std::cos(a) * (width + 1.0f), (1.25f - .95f * front) + .16f * leadWave(i) - 1.6f * (1 - g), 3.9f + std::sin(a) * 5.2f};
        leadPut(i % 2 ? "lead_gem_1" : "lead_gem_0", p, .85f * g * (1 + .25f * lead.beat), about(AZ, .22f * leadWave(i, .9f)) * about(AY, T * 1.2f + i));
      }
    }
  }
  glUniform4f(glGetUniformLocation(prog, "put"), 0, 0, 0, 0);
}

// ---------- light ----------
static float leadDark() {
  if (!leadHere()) return 0;
  if (isElite()) return eliteDark();
  const float k = arenaDone(.1f, 1.f), flash = std::max(lead.beat * .5f, lead.arcT < .22f ? .75f : 0.f);
  switch (ar.who) {
    case LEAD_ROCK: return .24f * k;
    case LEAD_WATER: return .14f * k;
    case LEAD_BOLT: return k * (.60f - .36f * flash);
    case LEAD_POISON: return .52f * k;
    case LEAD_MIND: return .46f * k;
    case LEAD_FIRE: return .40f * k;
    case LEAD_EARTH: return .30f * k;
  }
  return 0;
}
static std::vector<LeadLight> leadLights() {
  std::vector<LeadLight> L;
  if (!leadHere()) return L;
  if (isElite()) { eliteLights(L); return L; }
  const float k = arenaDone(.8f, .7f), hit = 1 + .8f * lead.beat, flick = 1 + .10f * std::sin(rt.T * 13) + .07f * std::sin(rt.T * 29);
  auto both = [&](float x, float y, float z, V3 c, float power) { for (int s : {-1, 1}) L.push_back({leadAt({s * x, y, z}), c, power * k}); };
  switch (ar.who) {
    case LEAD_ROCK:
      both(1.45f, .7f, -.9f, {1.7f, .85f, .25f}, .75f * hit);
      both(6.4f, .7f, 1.7f, {1.7f, .85f, .25f}, .8f * hit);
      break;
    case LEAD_WATER:
      both(3.3f, 1.4f, .3f, {.35f, .85f, 1.3f}, .55f * hit);
      break;
    case LEAD_BOLT: {
      const float on = lead.arcT < .25f ? 1.9f : .50f + .10f * std::sin(rt.T * 21);
      both(5.1f, 2.5f, -.5f, {1.2f, 1.25f, .85f}, on * hit);
      both(2.7f, .9f, -.3f, {.35f, 1.35f, 1.2f}, .7f * hit);
      both(6.9f, 2.1f, 3.6f, {1.2f, 1.25f, .85f}, .8f * on);
      break;
    }
    case LEAD_GRASS:
      both(4.3f, 1.7f, .1f, {1.4f, .75f, .85f}, .5f * hit);
      break;
    case LEAD_POISON:
      both(2.3f, 1.3f, -.4f, {.95f, .42f, 1.6f}, .62f * hit * flick);
      both(6.6f, 1.2f, .9f, {.95f, .42f, 1.6f}, .62f * hit * flick);
      both(6.6f, 1.1f, 4.3f, {.95f, .42f, 1.6f}, .55f * hit * flick);
      break;
    case LEAD_MIND:
      L.push_back({leadAt({0, 2.0f, -.8f}), {1.15f, .55f, 1.8f}, 1.5f * k * hit});
      both(5.6f, 1.3f, 1.2f, {.55f, .75f, 1.8f}, .9f * k * hit);
      both(5.6f, .9f, 5.6f, {1.05f, .45f, 1.7f}, .8f * k);
      break;
    case LEAD_FIRE:
      both(4.9f, 2.3f, -.4f, {1.9f, .62f, .16f}, 1.35f * hit * flick);
      both(6.6f, .5f, 3.8f, {1.9f, .55f, .12f}, 1.1f * flick);
      both(2.4f, .4f, 8.5f, {1.9f, .55f, .12f}, .8f * flick);
      L.push_back({leadAt({0, .5f, -.7f}), {1.9f, .55f, .12f}, .9f * k * flick});
      break;
    case LEAD_EARTH:
      both(3.4f, 1.6f, .3f, {1.5f, .95f, .50f}, .45f * hit);
      break;
  }
  return L;
}

// ---------- soft things: fire, water in the air, lightning, light on the floor ----------
static void leadArc(Mesh& o, V3 a, V3 b, float wild, V3 colour, float alpha, float seed, V3 eyeWay) {
  const int n = std::max(4, (int)(flat(a, b) * 2.2f));
  const float when = std::floor(rt.T * 24);
  V3 was = a;
  for (int i = 1; i <= n; i++) {
    const float u = i / (float)n, room = std::sin(u * 3.14f);
    V3 p = mixv(a, b, u);
    if (i < n) p = p + V3{0, wild * room * (rnd(i, (int)(when + seed), 121) - .35f), wild * .4f * room * (rnd(i, (int)(when + seed), 122) - .5f)};
    const V3 d = p - was, side = norm(cross(d, eyeWay));
    fxQuad(o, mixv(was, p, .5f), side * .24f, d * .60f, colour, alpha * .55f, 0, 0, 0);
    fxQuad(o, mixv(was, p, .5f), side * .055f, d * .56f, {2.8f, 2.8f, 2.6f}, alpha, 0, 0, 0);
    was = p;
  }
}

// (the light on the floor also goes with the standing things: what is drawn as "ground" in realtime.h shines a little through the fighters)
static void leadFx(Mesh& o, V3 R, V3 Up) {
  if (!leadHere() || (ar.t <= 0 && !ar.back)) return;
  const GymRect f = gymField();
  const V3 b = leadBack(), way = cross(R, Up), X{1, 0, 0}, Z{0, 0, -1};
  const float k = arenaDone(.8f, .7f), width = (f.x1 - f.x0) / 2;
  if (isElite()) { eliteFx(o, R, Up, way); return; }
  if (k <= 0) return;
  auto fire = [&](V3 p, float size, V3 low, V3 high, float seed) {
    fxQuad(o, p + V3{0, size * .55f, .02f}, R * (size * .55f), Up * size, low, .9f, 3, 0, seed);
    fxQuad(o, p + V3{0, size * .30f, .04f}, R * (size * .30f), Up * (size * .55f), high, .85f, 3, 0, seed + 7);
  };
  switch (ar.who) {
    case LEAD_ROCK:
      for (int s : {-1, 1}) for (V3 p : {V3{1.45f, .45f, -1.2f}, V3{6.6f, .4f, 1.7f}, V3{6.8f, .4f, 4.2f}})
        fxQuad(o, b + V3{s * p.x, p.y, p.z}, R * 1.1f, Up * 1.1f, {1.5f, .62f, .12f}, (.28f + .06f * leadWave(p.x) + .3f * lead.beat) * k, 0, 0, 0);
      break;
    case LEAD_WATER:
      // light that dances over the floor, as at the bottom of a pool
      fxQuad(o, b + V3{0, .05f, 4.f}, X * (width - .1f), Z * 3.9f, {.55f, .95f, 1.25f}, .34f * k, 18, 0, 0);
      for (int s : {-1, 1}) fxQuad(o, b + V3{s * 3.3f, .75f, -.6f}, R * .9f, Up * .9f, {.6f, 1.1f, 1.5f}, .28f * k, 0, 0, 0);
      break;
    case LEAD_BOLT: {
      const V3 top[4] = {b + V3{-5.1f, 2.8f, -1.f}, b + V3{5.1f, 2.8f, -1.f}, b + V3{-7.f, 2.3f, 3.6f}, b + V3{7.f, 2.3f, 3.6f}};
      for (const V3& p : top) fxQuad(o, p, R * .75f, Up * .75f, {1.3f, 1.2f, .45f}, (.40f + .15f * std::sin(rt.T * 23 + p.x) + .4f * lead.beat) * k, 0, 0, 0);
      if (lead.arcT < .34f && k > .5f) {
        const float a = lead.arcT < .22f ? 1.f : 1 - (lead.arcT - .22f) / .12f;
        const V3 c{1.5f, 1.45f, .55f};
        if (lead.arc % 3 == 0) leadArc(o, top[0], top[1], 1.5f, c, a, 0, way);
        else for (int s : {0, 1}) leadArc(o, top[s], lead.arc % 3 == 1 ? b + V3{s ? 2.7f : -2.7f, 1.2f, -.9f} : top[2 + s], .8f, c, a, s * 50.f, way);
      }
      break;
    }
    case LEAD_GRASS:   // the sun falls in through the roof
      for (int i = 0; i < 5; i++) {
        const V3 p = b + V3{-5.2f + i * 2.7f, 1.9f, .2f + (i & 1) * 1.3f};
        fxQuad(o, p, X * .85f + V3{.0f, 0, 0}, V3{.75f, 2.5f, 0}, {1.15f, 1.1f, .65f}, (.13f + .04f * leadWave(i, .8f)) * k, 17, 0, 0);
      }
      break;
    case LEAD_POISON:
      for (int s : {-1, 1}) for (V3 p : {V3{2.3f, 1.12f, -.75f}, V3{6.8f, 1.03f, .9f}, V3{6.8f, .94f, 4.3f}}) {
        const V3 at = b + V3{s * p.x, p.y, p.z};
        fxQuad(o, at + V3{0, .1f, .1f}, R * 1.25f, Up * 1.25f, {.85f, .28f, 1.5f}, (.20f + .04f * leadWave(p.z + s, 9)) * k, 0, 0, 0);
        fire(at + V3{0, -.10f, .18f}, .42f * k * (1 + .5f * lead.beat), {1.2f, .35f, 2.0f}, {2.2f, 1.4f, 2.6f}, p.x * 3 + s);
      }
      break;
    case LEAD_MIND: {
      const V3 c = b + V3{0, 2.35f, -1.0f};
      fxQuad(o, c, R * 2.6f, Up * 2.6f, {.75f, .30f, 1.5f}, (.36f + .25f * lead.beat) * k, 0, 0, 0);
      // a circle of signs on the floor
      const float r = 3.55f * arenaDone(.7f, .9f);
      fxQuad(o, b + V3{0, .05f, 4.1f}, X * r, Z * r, {1.05f, .45f, 1.75f}, (ar.back ? .4f : .32f + .35f * lead.beat + .4f * (1 - smooth01((ar.t - 2.f) / .8f))), 19, 0, rt.T * .22f);
      break;
    }
    case LEAD_FIRE:
      for (int s : {-1, 1}) {
        const V3 top = b + V3{s * 5.f, 1.70f, -1.10f};
        fxQuad(o, top + V3{0, .4f, 0}, R * 1.9f, Up * 1.9f, {1.7f, .50f, .08f}, (.42f + .06f * leadWave(s, 9) + .4f * lead.beat) * k, 0, 0, 0);
        fire(top, (.85f + .9f * lead.beat) * k, {2.2f, .75f, .12f}, {2.8f, 1.9f, .5f}, 5.f + s * 3);
      }
      break;
    default: break;
  }
}

// ---------- one sixtieth of a second ----------
// the place answers: to every blow a little, to a beaten creature with all it has
static void leadBurst(float power) {
  if (isElite()) { eliteBurst(power); return; }
  const GymRect f = gymField();
  const V3 b = leadBack();
  const int n = (int)(14 * power);
  auto over = [&](float y) { return V3{f.x0 + (f.x1 - f.x0) * fr01(), y, f.z0 + (f.z1 - f.z0) * fr01()}; };
  switch (ar.who) {
    case LEAD_ROCK: case LEAD_EARTH:
      rt.shake = std::max(rt.shake, .25f * power);
      for (int i = 0; i < n; i++) part(b + V3{frr(-6.8f, 6.8f), frr(.8f, 2.4f), frr(-1.6f, -.2f)}, {frr(-.4f, .4f), 0, .3f}, .8f, .09f, .06f, {.60f, .48f, .36f}, {.42f, .33f, .26f}, 6, 0, -9);
      for (int i = 0; i < n / 2; i++) puff(b + V3{frr(-6.5f, 6.5f), 0, frr(-1.f, .2f)}, 1, 1.5f);
      break;
    case LEAD_WATER:
      for (int i = 0; i < n * 2; i++) { const float s = fr01() < .5f ? -1 : 1; part(b + V3{s * (fr01() < .5f ? 1.45f : 5.5f), 1.7f, -.7f}, {frr(-1.6f, 1.6f), frr(1.5f, 4.f), frr(-.3f, 1.6f)}, .95f, .10f, .04f, {.8f, 1.3f, 1.7f}, {.4f, .8f, 1.4f}, 0, .5f, -7); }
      break;
    case LEAD_BOLT:
      lead.arcT = 0; lead.arc = 0;
      for (int i = 0; i < n; i++) { const float s = fr01() < .5f ? -1 : 1; part(b + V3{s * 5.1f, 2.7f, -.9f}, {frr(-2.5f, 2.5f), frr(-1, 3), frr(0, 2)}, .6f, .08f, .02f, {2.8f, 2.4f, .8f}, {2.f, 1.2f, .2f}, 0, 1, -5); }
      break;
    case LEAD_GRASS:
      for (int i = 0; i < n * 2; i++) { const float s = fr01() < .5f ? -1 : 1; part(b + V3{s * 4.35f, 1.4f, -.8f}, {frr(-2.6f, 2.6f), frr(1.f, 3.4f), frr(.3f, 3.f)}, 2.4f, .09f, .08f, {1.f, .55f, .70f}, {1.f, .80f, .86f}, 6, 0, -1.6f, 1.1f); }
      break;
    case LEAD_POISON:
      for (int i = 0; i < n; i++) part(over(.2f), {frr(-.3f, .3f), frr(.2f, .7f), 0}, 1.4f, .5f, 1.1f, {.46f, .22f, .62f}, {.24f, .12f, .34f}, 8, 0, 0, .5f, .55f);
      break;
    case LEAD_MIND:
      rt.waves.push_back({b + V3{0, 0, 4.1f}, .4f, 6.5f, 0, .9f, {.50f, .25f, .95f}, 1});
      for (int i = 0; i < n; i++) part(over(.1f), {0, frr(.8f, 2.2f), 0}, 1.f, .09f, .02f, {1.5f, .8f, 2.2f}, {.6f, .3f, 1.5f}, 6, .8f);
      break;
    case LEAD_FIRE:
      rt.shake = std::max(rt.shake, .20f * power);
      for (int i = 0; i < n * 2; i++) { const float s = fr01() < .5f ? -1 : 1; part(b + V3{s * 5.f, 1.8f, -1.f}, {frr(-1.8f, 1.8f), frr(2.5f, 5.5f), frr(-.4f, 1.6f)}, 1.25f, .15f, .05f, {2.8f, 1.5f, .35f}, {1.7f, .25f, .04f}, 0, 1, -7); }
      break;
    default: break;
  }
}

static void leadStep(float dt) {
  if (!leadHere() || (ar.t <= 0 && !ar.back)) return;
  const GymRect f = gymField();
  const V3 b = leadBack();
  const float k = arenaDone(.8f, .7f), width = (f.x1 - f.x0) / 2;
  lead.beat *= std::exp(-dt * 2.6f);
  lead.cheer *= std::exp(-dt * .8f);
  lead.arcT += dt;

  // every thing that lands shakes the floor
  if (!ar.back)
    for (auto& p : lead.props) {
      const float at = p.delay + (p.comes == COMES_DOWN ? .34f : .05f);
      if (p.landed || ar.t < at || p.comes == COMES_OPEN) continue;
      p.landed = true;
      const V3 foot = leadAt({p.at.x, 0, p.at.z + .5f});
      if (ar.who == LEAD_GRASS || ar.who == LEAD_POISON) { for (int i = 0; i < 6; i++) part(foot + V3{frr(-.6f, .6f), .2f, 0}, {frr(-1, 1), frr(.8f, 2.f), .2f}, .8f, .07f, .05f, {.42f, .72f, .30f}, {.30f, .52f, .22f}, 6, 0, -4, 1); }
      else if (ar.who == LEAD_WATER) { for (int i = 0; i < 26; i++) part(foot + V3{frr(-1, 1), 0, 0}, {frr(-1.2f, 1.2f), frr(1.5f, 3.8f), frr(-.3f, .8f)}, .8f, .10f, .04f, {.8f, 1.3f, 1.7f}, {.4f, .8f, 1.4f}, 0, .4f, -7); }
      else if (ar.who == LEAD_FIRE) { rt.shake = std::max(rt.shake, .30f); for (int i = 0; i < 16; i++) part(foot + V3{frr(-1, 1), -.1f, 0}, {frr(-1, 1), frr(1.5f, 3.5f), .2f}, .9f, .12f, .04f, {2.6f, 1.2f, .25f}, {1.6f, .25f, .04f}, 0, 1, -7); }
      else {
        puff(foot, 9, 2.f);
        rt.shake = std::max(rt.shake, p.comes == COMES_DOWN ? .36f : .30f);
        for (int i = 0; i < 8; i++) part(foot + V3{frr(-.6f, .6f), .1f, 0}, {frr(-1.8f, 1.8f), frr(1.5f, 3.4f), frr(-.2f, .9f)}, .8f, .09f, .07f, {.60f, .50f, .40f}, {.42f, .34f, .28f}, 6, 0, -9);
      }
      rtSE(p.comes == COMES_DOWN ? 171 : 150);
    }

  // blows and falls
  if (!ar.back && rt.phase == P_FIGHT) {
    const float lost = std::max(lead.foeHp - rt.foe.hp, lead.meHp - rt.me.hp);
    if (lost > .5f && lead.beat < .35f) { lead.beat = 1; leadBurst(.45f); }
  }
  lead.foeHp = rt.foe.hp;
  lead.meHp = rt.me.hp;
  const bool fell = rt.foe.st == S_FAINT || rt.won;
  if (fell && !lead.down && !ar.back) { lead.beat = lead.cheer = 1; leadBurst(rt.won || !foesLeft() ? 3.f : 1.6f); }
  lead.down = fell;

  // after the last one the whole place celebrates, five times
  if (rt.won && !ar.back) {
    const float was = lead.party;
    lead.party += dt;
    if (lead.party < 2.8f && std::floor(was / .55f) != std::floor(lead.party / .55f)) { lead.beat = std::max(lead.beat, .8f); leadBurst(1.2f); }
  }

  // what goes on all the time
  auto often = [&](float perSecond) { return fr01() < perSecond * dt; };
  if (k < .3f || ar.back) return;
  if (isElite()) { eliteOften(dt); return; }
  switch (ar.who) {
    case LEAD_ROCK:
      if (often(5)) part({f.x0 + (f.x1 - f.x0) * fr01(), frr(.3f, 2.4f), f.z0 + 8 * fr01()}, {.15f, -.10f, 0}, 3.f, .035f, .03f, {1.3f, .85f, .42f}, {.8f, .5f, .25f}, 0, .6f, 0, 0, .5f);
      break;
    case LEAD_WATER:
      if (often(26)) { const float s = fr01() < .5f ? -1 : 1, x = fr01() < .5f ? 1.45f : 5.5f; part(b + V3{s * x + frr(-.4f, .4f), 1.45f, -.6f}, {frr(-.7f, .7f), frr(.5f, 1.7f), frr(0, .8f)}, .9f, .07f, .03f, {.8f, 1.25f, 1.6f}, {.45f, .8f, 1.3f}, 0, .4f, -6); }
      if (often(6)) part({f.x0 + 12 * fr01(), .1f, f.z1 + .6f}, {0, .5f, 0}, .7f, .05f, .12f, {.7f, 1.1f, 1.5f}, {.4f, .7f, 1.2f}, 10, .3f);
      break;
    case LEAD_BOLT:
      if ((lead.next -= dt) < 0) { lead.next = frr(1.1f, 2.4f); lead.arcT = 0; lead.arc = (int)(fr01() * 3); }
      if (often(9)) { const float s = fr01() < .5f ? -1 : 1; part(b + V3{s * 5.1f + frr(-.4f, .4f), frr(2.4f, 3.1f), -.8f}, {0, 0, 0}, .14f, .42f, .22f, {2.6f, 2.3f, .8f}, {2.f, 1.5f, .3f}, 7, 1); }
      break;
    case LEAD_GRASS:
      if (often(9)) part(b + V3{frr(-width, width), 3.0f, frr(-.5f, 7)}, {frr(.1f, .5f), -.45f, .1f}, 4.5f, .075f, .07f, {1.f, .62f, .74f}, {1.f, .84f, .88f}, 6, 0, 0, 0, .95f);
      if (often(7)) part({f.x0 + 12 * fr01(), frr(.2f, 1.8f), f.z0 + 8 * fr01()}, {.12f, .16f, 0}, 3.f, .05f, .03f, {1.5f, 1.35f, .55f}, {1.f, .9f, .35f}, 0, .8f, 0, 0, .55f);
      break;
    case LEAD_POISON:
      if (often(11)) { const bool side = fr01() < .5f; const float s = fr01() < .5f ? -1 : 1; part(b + (side ? V3{s * (width + frr(-.2f, 1.f)), .15f, frr(0, 7.5f)} : V3{frr(-width, width), .15f, frr(-1.f, .2f)}), {frr(-.25f, .25f), .06f, .05f}, 3.4f, .55f, 1.05f, {.34f, .18f, .46f}, {.20f, .11f, .30f}, 8, 0, 0, 0, .42f); }
      break;
    case LEAD_MIND:
      if (often(12)) part({f.x0 + 12 * fr01(), .05f, f.z0 + 8 * fr01()}, {0, frr(.4f, .9f), 0}, 2.f, .05f, .02f, {1.3f, .7f, 2.f}, {.5f, .3f, 1.2f}, 6, .8f);
      break;
    case LEAD_FIRE:
      if (often(20)) { const float s = fr01() < .5f ? -1 : 1; part(b + V3{s * 5.f + frr(-.2f, .2f), 1.8f, -1.f}, {frr(-.9f, .9f), frr(1.8f, 3.6f), frr(-.2f, .8f)}, 1.1f, .09f, .03f, {2.8f, 1.4f, .3f}, {1.6f, .25f, .04f}, 0, 1, -5); }
      if (often(9)) { const float s = fr01() < .5f ? -1 : 1; part(b + V3{s * 5.f, 2.3f, -1.1f}, {frr(-.15f, .25f), .7f, 0}, 2.4f, .4f, 1.1f, {.22f, .16f, .17f}, {.10f, .08f, .09f}, 8, 0, 0, 0, .55f); }
      if (often(10)) part({f.x0 + 12 * fr01(), .1f, f.z0 + 8 * fr01()}, {frr(-.2f, .3f), frr(.5f, 1.1f), 0}, 2.4f, .04f, .02f, {2.4f, 1.1f, .25f}, {1.4f, .3f, .05f}, 0, 1);
      break;
    case LEAD_EARTH:
      if (often(5)) part({f.x0 + 12 * fr01(), 3.2f, f.z0 + 8 * fr01()}, {0, -.8f, 0}, 1.6f, .06f, .05f, {.52f, .42f, .32f}, {.40f, .32f, .25f}, 6, 0, -1.5f);
      if (often(6)) part(b + V3{frr(-width, width), .2f, frr(-1, 7)}, {.3f, .06f, 0}, 3.f, .4f, .8f, {.40f, .34f, .28f}, {.28f, .24f, .20f}, 8, 0, 0, 0, .22f);
      break;
    default: break;
  }
}

#include "elite.h"
