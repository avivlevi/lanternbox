// How a piece of scenery lies on the graphics chip. Included by engine.cpp before scenery.h.
// Every corner once and in 36 bytes instead of 48, the triangles as a list of numbers, in groups the camera can leave out: four quarters of a piece,
// and apart from each other what is closed all over (models, leaves, blades) and what has holes in its drawing. The chip draws closed things only where they are really seen,
// but as soon as a shader may throw a dot away it has to work out everything that lies one behind the other.
struct PackVtx { float p[3]; u16 n[4]; float uv[2]; u16 c[4]; };
struct PackGroup { int from = 0, count = 0; bool closed = false, thin = false, blades = false; V3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f}; };
struct Pack { std::vector<PackVtx> v; std::vector<u32> i; std::vector<PackGroup> g; };

static u16 packHalf(float f) { __fp16 h = f; u16 u; memcpy(&u, &h, 2); return u; }
static bool packClosed(float kind) { const int k = (int)(kind + .5f); return k == 1 || k == 3 || k == 8 || k == 9 || k == 15 || k == 16; }

static void packMesh(Pack& o, const Mesh& solid, const Mesh& thin) {
  const size_t all = solid.size() + thin.size(); if (!all) return;
  size_t room = 1024; while (room < all * 2) room *= 2;
  std::vector<u32> table(room, 0); o.v.reserve(all * 2 / 3); o.i.reserve(all);
  V3 lo{1e9f, 0, 1e9f}, hi{-1e9f, 0, -1e9f};
  for (const Mesh* m : {&solid, &thin}) for (auto& v : *m) { lo.x = std::min(lo.x, v.p[0]); hi.x = std::max(hi.x, v.p[0]); lo.z = std::min(lo.z, v.p[2]); hi.z = std::max(hi.z, v.p[2]); }
  const float mx = (lo.x + hi.x) / 2, mz = (lo.z + hi.z) / 2;
  auto put = [&](const Vtx& s) {
    PackVtx q; memcpy(q.p, s.p, 12); memcpy(q.uv, s.uv, 8);
    for (int k = 0; k < 3; k++) q.n[k] = packHalf(s.n[k]); q.n[3] = 0;
    for (int k = 0; k < 4; k++) q.c[k] = packHalf(s.c[k]);
    u32 w[sizeof(PackVtx) / 4]; memcpy(w, &q, sizeof q); u32 h = 2166136261u; for (u32 x : w) { h = (h ^ x) * 16777619u; h ^= h >> 15; }
    for (size_t at = h & (room - 1);; at = (at + 1) & (room - 1)) {
      if (!table[at]) { o.v.push_back(q); table[at] = (u32)o.v.size(); return table[at] - 1; }
      if (!memcmp(&o.v[table[at] - 1], &q, sizeof q)) return table[at] - 1;
    } };
  // 0-15 without holes, 16-31 with; blades of grass apart, because nothing ever cuts an opening into them
  std::vector<std::vector<u32>> part(48); std::vector<PackGroup> box(48);
  for (const Mesh* m : {&solid, &thin}) for (size_t t = 0; t + 2 < m->size(); t += 3) {
    const Vtx* v = &(*m)[t]; const float x = (v[0].p[0] + v[1].p[0] + v[2].p[0]) / 3, z = (v[0].p[2] + v[1].p[2] + v[2].p[2]) / 3;
    const bool closed = packClosed(v[0].c[3]), blades = (int)(v[0].c[3] + .5f) == 8; const int k = (closed ? blades ? 1 : 0 : 2) * 16 + (m == &thin) * 8 + (x > mx) * 2 + (z > mz);
    auto& b = box[k]; b.closed = closed; b.blades = blades; b.thin = m == &thin;
    for (int c = 0; c < 3; c++) { part[k].push_back(put(v[c])); const float* p = v[c].p; b.lo = {std::min(b.lo.x, p[0]), std::min(b.lo.y, p[1]), std::min(b.lo.z, p[2])}; b.hi = {std::max(b.hi.x, p[0]), std::max(b.hi.y, p[1]), std::max(b.hi.z, p[2])}; }
  }
  for (int k = 0; k < 48; k++) if (part[k].size()) { box[k].from = (int)o.i.size(); box[k].count = (int)part[k].size(); o.i.insert(o.i.end(), part[k].begin(), part[k].end()); o.g.push_back(box[k]); }
}
static void packAttribs() {
  const int s = sizeof(PackVtx); for (int i = 0; i < 4; i++) glEnableVertexAttribArray(i);
  glVertexAttribPointer(0, 3, GL_FLOAT, 0, s, (void*)0); glVertexAttribPointer(1, 3, GL_HALF_FLOAT, 0, s, (void*)12);
  glVertexAttribPointer(2, 2, GL_FLOAT, 0, s, (void*)20); glVertexAttribPointer(3, 4, GL_HALF_FLOAT, 0, s, (void*)28);
}
// the same settings for a second version of a shader
static void sameSettings(GLuint from, GLuint to) {
  struct One { GLint a, b; GLenum t; }; static std::map<std::pair<GLuint, GLuint>, std::vector<One>> known; auto it = known.find({from, to});
  if (it == known.end()) {
    std::vector<One> L; GLint n = 0; glGetProgramiv(to, GL_ACTIVE_UNIFORMS, &n);
    for (int i = 0; i < n; i++) { char name[80]; GLint size; GLenum t; glGetActiveUniform(to, i, 80, 0, &size, &t, name); std::string s = name; const size_t cut = s.find('['); if (cut != s.npos) s.resize(cut);
      for (int k = 0; k < size; k++) { const std::string e = size > 1 ? s + "[" + std::to_string(k) + "]" : s; One o{glGetUniformLocation(from, e.c_str()), glGetUniformLocation(to, e.c_str()), t}; if (o.a >= 0 && o.b >= 0) L.push_back(o); } }
    it = known.insert({{from, to}, L}).first;
  }
  glUseProgram(to);
  for (auto& o : it->second) { float f[16]; GLint i; switch (o.t) {
    case GL_FLOAT: glGetUniformfv(from, o.a, f); glUniform1fv(o.b, 1, f); break;
    case GL_FLOAT_VEC2: glGetUniformfv(from, o.a, f); glUniform2fv(o.b, 1, f); break;
    case GL_FLOAT_VEC3: glGetUniformfv(from, o.a, f); glUniform3fv(o.b, 1, f); break;
    case GL_FLOAT_VEC4: glGetUniformfv(from, o.a, f); glUniform4fv(o.b, 1, f); break;
    case GL_FLOAT_MAT4: glGetUniformfv(from, o.a, f); glUniformMatrix4fv(o.b, 1, 0, f); break;
    default: glGetUniformiv(from, o.a, &i); glUniform1i(o.b, i); } }
}
