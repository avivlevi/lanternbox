// After a gym leader is beaten and the list of prizes was read: the case of the badges opens, and the new one goes into its place.
// The game stands still meanwhile, as it does behind the list. Included by ceremony.h; the hooks are in realtime.h (cerCount, rtEnd, rtGL),
// ceremony.h (cerList, cerOver) and fightui.h. HD_NOBADGE=1 leaves it out, HD_BADGES=mask pretends earlier badges.
// A press before the badge has landed goes there at once, a press after that closes the case; it also closes by itself.
#include <atomic>
#include <memory>
#include <thread>
#include "medals.h"

// one thing to draw: which shape, where (in halves of the height of the screen, 0 = the middle), how it is turned
struct BdThing { int shape; V3 at, size; Quat turn; V3 dye{1, 1, 1}; float mode = 0; float glint = -9; };
enum { BS_BADGE = 0, BS_BOX = 8, BS_LID, BS_SHADE, BS_N };

static struct Badge {
  bool on = false, rang = false;
  int n = 0, mask = 0, count = 0;     // the new one 0..7; all that are owned, with it; how many
  float t = 0, out = -1, quiet = 0;   // seconds; when it began to close; since the last press
  std::string owner;
  std::vector<BdThing> things;
} bd;
static struct { int n = -1, mask = 0; bool landed = false; } bdLast;   // what was shown, for the checks

// one light colour for each, for the chips that fly off
static const V3 BD_TINT[8] = {{.80f, .80f, .84f}, {.36f, .66f, 1.f}, {1.f, .70f, .20f}, {.52f, .86f, .50f}, {1.f, .46f, .66f}, {.97f, .80f, .32f}, {1.f, .38f, .24f}, {.40f, .78f, .42f}};
static const char* BD_NAME[8] = {"Boulder", "Cascade", "Thunder", "Rainbow", "Soul", "Marsh", "Volcano", "Earth"};

// ---------- shapes ----------
struct BdMesh { GLuint vao = 0, vbo = 0; int n = 0; };
static BdMesh bdMesh[BS_N];
static GLuint bdProg, bdTexProg, bdFbo[2], bdCol[2], bdDepth, bdPics[2], bdDots;
static int bdW = 0, bdH = 0;

static void bdUpload(int id, const Mesh& o) {
  BdMesh& m = bdMesh[id];
  if (!m.vao) { glGenVertexArrays(1, &m.vao); glGenBuffers(1, &m.vbo); }
  glBindVertexArray(m.vao);
  glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
  glBufferData(GL_ARRAY_BUFFER, o.size() * sizeof(Vtx), o.data(), GL_STATIC_DRAW);
  attribs();
  m.n = (int)o.size();
}
static V3 bdUnit(V3 v) { const float l = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z); return l > 1e-6f ? v * (1 / l) : V3{0, 0, 1}; }
// kind: 0 plain, 1 metal, 2 velvet, 3 shines by itself
static void bdTri(Mesh& o, V3 a, V3 b, V3 c, V3 na, V3 nb, V3 nc, V3 ca, V3 cb, V3 cc, float kind) {
  const V3 p[3] = {a, b, c}, n[3] = {na, nb, nc}, k[3] = {ca, cb, cc};
  for (int i = 0; i < 3; i++) o.push_back({{p[i].x, p[i].y, p[i].z}, {n[i].x, n[i].y, n[i].z}, {0, 0}, {k[i].x, k[i].y, k[i].z, kind}});
}
// the outline of a badge as a thin body; its fine relief is in the two pictures of medals.h
struct BdMade { MdPic pic; Mesh body; };
static BdMade bdMake(int id) {   // on any thread
  BdMade r; r.pic = mdBake(id); const MdPic& m = r.pic; const int N = MD_N;
  auto get = [&](const std::vector<float>& f, float x, float y) {
    x = std::clamp(x, 0.f, N - 1.01f); y = std::clamp(y, 0.f, N - 1.01f);
    const int X = (int)x, Y = (int)y; const float u = x - X, v = y - Y;
    return (f[Y * N + X] * (1 - u) + f[Y * N + X + 1] * u) * (1 - v) + (f[(Y + 1) * N + X] * (1 - u) + f[(Y + 1) * N + X + 1] * u) * v;
  };
  const float TH = .07f; const int step = 4;
  const V3 rim = id == 0 ? V3{.74f, .77f, .83f} : id == 1 ? MD_SILVER : id == 4 ? V3{1.f, .84f, .74f} : MD_GOLD;
  auto spot = [&](float x, float y) { return V3{((x + .5f) / N * 2 - 1) * MD_EXT, ((y + .5f) / N * 2 - 1) * MD_EXT, TH + std::max(0.f, std::min(get(m.h, x, y), .9f * get(m.d, x, y)))}; };
  Mesh o; const V3 up{0, 0, 1}, dn{0, 0, -1}, none{1, 1, 1};
  for (int y = 0; y + step < N; y += step)
    for (int x = 0; x + step < N; x += step) {
      const float X[4] = {(float)x, (float)x + step, (float)x + step, (float)x}, Y[4] = {(float)y, (float)y, (float)y + step, (float)y + step};
      float f[4]; int n = 0;
      for (int i = 0; i < 4; i++) { f[i] = get(m.d, X[i], Y[i]); n += f[i] > 0; }
      if (!n) continue;
      V3 v[8]; bool cut[8]; int k = 0;
      for (int i = 0; i < 4; i++) {
        const int j = (i + 1) & 3;
        if (f[i] > 0) { v[k] = spot(X[i], Y[i]); cut[k++] = false; }
        if ((f[i] > 0) != (f[j] > 0)) { const float u = f[i] / (f[i] - f[j]); v[k] = spot(X[i] + (X[j] - X[i]) * u, Y[i] + (Y[j] - Y[i]) * u); v[k].z = TH; cut[k++] = true; }
      }
      auto back = [](V3 q) { return V3{q.x, q.y, -q.z}; };   // the same relief on the other side, so it is a medal from everywhere
      for (int i = 1; i + 1 < k; i++) { bdTri(o, v[0], v[i], v[i + 1], up, up, up, none, none, none, 4); bdTri(o, back(v[0]), back(v[i + 1]), back(v[i]), dn, dn, dn, none, none, none, 4); }
      for (int i = 0; i < k; i++) {
        const int j = (i + 1) % k;
        if (!cut[i] || !cut[j]) continue;
        const V3 a = v[i], b = v[j], c = back(b), d = back(a), q = bdUnit({b.y - a.y, a.x - b.x, 0});
        bdTri(o, a, d, c, q, q, q, rim, rim, rim, 1); bdTri(o, a, c, b, q, q, q, rim, rim, rim, 1);
      }
    }
  r.body = std::move(o); r.pic.d.clear(); r.pic.h.clear();
  return r;
}

static void bdMedal(int id, const BdMade& m) {
  const int N = MD_N;
  if (!bdPics[0]) for (int k = 0; k < 2; k++) {
    glGenTextures(1, &bdPics[k]); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D_ARRAY, bdPics[k]);
    for (int l = 0; N >> l; l++) glTexImage3D(GL_TEXTURE_2D_ARRAY, l, GL_RGBA8, N >> l, N >> l, 8, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    for (int q : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T}) glTexParameteri(GL_TEXTURE_2D_ARRAY, q, GL_CLAMP_TO_EDGE);
  }
  for (int k = 0; k < 2; k++) {
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D_ARRAY, bdPics[k]);
    std::vector<u8> a = k ? m.pic.col : m.pic.dir;   // the smaller sizes by hand: the driver would work out all eight again every time
    for (int l = 0, n = N; n; l++, n >>= 1) {
      glTexSubImage3D(GL_TEXTURE_2D_ARRAY, l, 0, 0, id, n, n, 1, GL_RGBA, GL_UNSIGNED_BYTE, a.data());
      const int h = n / 2; std::vector<u8> b(std::max(1, h * h * 4));
      for (int y = 0; y < h; y++) for (int x = 0; x < h; x++) for (int c = 0; c < 4; c++) b[(y * h + x) * 4 + c] = (u8)((a[(2 * y * n + 2 * x) * 4 + c] + a[(2 * y * n + 2 * x + 1) * 4 + c] + a[((2 * y + 1) * n + 2 * x) * 4 + c] + a[((2 * y + 1) * n + 2 * x + 1) * 4 + c] + 2) / 4);
      a.swap(b);
    }
  }
  bdUpload(BS_BADGE + id, m.body);
}

// ---------- the case ----------
// kinds in the shader: 1 metal, 2 velvet, 4 badge, 7 wood, 10 soft shadow
struct BdRing { std::vector<V3> p, n; };   // an outline, and which way is out
static BdRing bdOval(V3 mid, float w, float h, float r, float in, int each = 8) {
  BdRing o; w -= in; h -= in; r = std::max(.004f, r - in);
  for (int q = 0; q < 4; q++) for (int i = 0; i <= each; i++) {
    const float a = 1.5708f * (q + i / (float)each); const V3 n{std::cos(a), std::sin(a), 0};
    o.p.push_back(mid + V3{(q == 0 || q == 3 ? 1 : -1) * (w - r) + n.x * r, (q < 2 ? 1 : -1) * (h - r) + n.y * r, 0}); o.n.push_back(n);
  }
  return o;
}
static void bdLoft(Mesh& o, const BdRing& A, float za, const BdRing& B, float zb, float in, V3 ca, V3 cb, float kind) {   // from A up (or down) to B, which lies `in` further inside
  const int N = (int)A.p.size(); const float l = std::max(1e-5f, std::hypot(zb - za, in));
  for (int i = 0; i < N; i++) {
    const int j = (i + 1) % N;
    V3 a = A.p[i], b = A.p[j], c = B.p[j], d = B.p[i]; a.z += za; b.z += za; c.z += zb; d.z += zb;
    const V3 m = A.n[i] * ((zb - za) / l) + V3{0, 0, in / l}, n = A.n[j] * ((zb - za) / l) + V3{0, 0, in / l};
    bdTri(o, a, b, c, m, n, n, ca, ca, cb, kind); bdTri(o, a, c, d, m, n, m, ca, cb, cb, kind);
  }
}
static void bdFill(Mesh& o, const BdRing& A, float z, V3 mid, V3 c, float kind) {
  const V3 n{0, 0, 1}; mid.z += z;
  for (size_t i = 0; i < A.p.size(); i++) { V3 a = A.p[i], b = A.p[(i + 1) % A.p.size()]; a.z += z; b.z += z; bdTri(o, mid, a, b, n, n, n, c, c, c, kind); }
}
static void bdTurn(Mesh& o, size_t from, Quat q, V3 by) {
  for (size_t i = from; i < o.size(); i++) { const V3 p = turned(q, {o[i].p[0], o[i].p[1], o[i].p[2]}) + by, n = turned(q, {o[i].n[0], o[i].n[1], o[i].n[2]}); o[i].p[0] = p.x; o[i].p[1] = p.y; o[i].p[2] = p.z; o[i].n[0] = n.x; o[i].n[1] = n.y; o[i].n[2] = n.z; }
}
struct BdLook { V3 skin, trim, cloth; float kind; };
// one half of the case: a rounded tray with a lip of metal and a lined bed
static void bdTray(Mesh& o, V3 mid, float w, float h, float r, float low, float high, float bed, const BdLook& k) {
  struct St { float in, z; V3 c; float kind; } S[] = {{0, low, k.skin * .7f, k.kind}, {0, high - .022f, k.skin, k.kind}, {.022f, high, k.skin, k.kind}, {.036f, high, k.skin, k.kind}, {.036f, high + .006f, k.trim, 1}, {.050f, high + .006f, k.trim, 1}, {.050f, high, k.skin, k.kind}, {.070f, high, k.skin, k.kind},
                                                           {.070f, high + .004f, k.trim, 1}, {.082f, high - .008f, k.trim, 1}, {.088f, bed, k.cloth * .30f, 2}, {.150f, bed, k.cloth * .92f, 2}};
  const int N = sizeof S / sizeof *S;
  for (int i = 0; i + 1 < N; i++) { const St &a = S[i], &b = S[i + 1]; const float kind = b.kind; bdLoft(o, bdOval(mid, w, h, r, a.in), a.z, bdOval(mid, w, h, r, b.in), b.z, b.in - a.in, a.kind == b.kind ? a.c : b.c, b.c, kind); }
  bdFill(o, bdOval(mid, w, h, r, .150f), bed, mid, k.cloth, 2);
}
// the outside of it: a smooth back with the sign of a ball in metal
static void bdBack(Mesh& o, V3 mid, float w, float h, float r, float z, const BdLook& k, float sign) {
  const size_t from = o.size(); const V3 m{0, 0, 0};
  bdLoft(o, bdOval(m, w, h, r, 0), 0, bdOval(m, w, h, r, .025f), .022f, .025f, k.skin, k.skin, k.kind);
  bdFill(o, bdOval(m, w, h, r, .025f), .022f, m, k.skin, k.kind);
  for (float e : {.07f}) { bdLoft(o, bdOval(m, w, h, r, e), .022f, bdOval(m, w, h, r, e + .006f), .030f, .006f, k.trim, k.trim, 1); bdLoft(o, bdOval(m, w, h, r, e + .006f), .030f, bdOval(m, w, h, r, e + .012f), .022f, .006f, k.trim, k.trim, 1); }
  auto ring = [&](float R, float th) { bdLoft(o, bdOval(m, R, R, R, 0, 12), .022f, bdOval(m, R, R, R, .007f, 12), .036f, .007f, k.trim, k.trim, 1); bdLoft(o, bdOval(m, R, R, R, .007f, 12), .036f, bdOval(m, R, R, R, th - .007f, 12), .036f, th, k.trim, k.trim, 1); bdLoft(o, bdOval(m, R, R, R, th - .007f, 12), .036f, bdOval(m, R, R, R, th, 12), .022f, .007f, k.trim, k.trim, 1); };
  ring(sign, sign * .13f); ring(sign * .34f, sign * .11f);
  for (float s : {-1.f, 1.f}) { const V3 q{s * sign * .61f, 0, 0}; const float x = sign * .29f, y = sign * .06f; bdLoft(o, bdOval(q, x, y, .006f, 0, 2), .022f, bdOval(q, x, y, .006f, .005f, 2), .036f, .005f, k.trim, k.trim, 1); bdFill(o, bdOval(q, x, y, .006f, .005f, 2), .036f, q, k.trim, 1); }
  bdTurn(o, from, about(AX, 3.14159f), mid + V3{0, 0, z});
}
static const float CASE_W = 1.04f, CASE_H = .62f, PLATE_Y = .325f, PLATE_W = .30f;
static void bdMakeCase() {
  const BdLook k{{.34f, .185f, .105f}, {1.f, .80f, .44f}, {.42f, .060f, .110f}, 7};
  Mesh o;
  bdTray(o, {0, 0, 0}, CASE_W, CASE_H, .11f, -.17f, .085f, 0, k);
  bdLoft(o, bdOval({0, -CASE_H, 0}, .11f, .055f, .02f, 0), .02f, bdOval({0, -CASE_H, 0}, .11f, .055f, .02f, .012f), .098f, .012f, k.trim, k.trim, 1); bdFill(o, bdOval({0, -CASE_H, 0}, .11f, .055f, .02f, .012f), .098f, {0, -CASE_H, 0}, k.trim, 1);
  bdUpload(BS_BOX, o);
  // the lid: its own foot is the hinge, its inside looks at us when it stands
  o.clear();
  const V3 m{0, CASE_H, 0};
  bdTray(o, m, CASE_W, CASE_H, .11f, -.09f, .045f, .006f, k);
  for (int q = 0; q < 2; q++) { const float e = .19f + .028f * q, g = q ? .004f : .009f; bdLoft(o, bdOval(m, CASE_W, CASE_H, .11f, e), .006f, bdOval(m, CASE_W, CASE_H, .11f, e + g / 2), .013f, g / 2, k.trim, k.trim, 1); bdLoft(o, bdOval(m, CASE_W, CASE_H, .11f, e + g / 2), .013f, bdOval(m, CASE_W, CASE_H, .11f, e + g), .006f, g / 2, k.trim, k.trim, 1); }
  bdBack(o, m, CASE_W, CASE_H, .11f, -.09f, k, .26f);
  // a small plate for the owner's name
  const V3 p{0, PLATE_Y, 0}; bdLoft(o, bdOval(p, PLATE_W, .062f, .02f, 0), .006f, bdOval(p, PLATE_W, .062f, .02f, .010f), .022f, .010f, k.trim, k.trim, 1); bdFill(o, bdOval(p, PLATE_W, .062f, .02f, .010f), .022f, p, V3{.10f, .045f, .03f}, 1);
  bdUpload(BS_LID, o);
}
static void bdMakeShade() { Mesh o; const V3 n{0, 0, 1}, z{0, 0, 0}; bdTri(o, {-1, -1, 0}, {1, -1, 0}, {1, 1, 0}, n, n, n, z, z, z, 10); bdTri(o, {-1, -1, 0}, {1, 1, 0}, {-1, 1, 0}, n, n, n, z, z, z, 10); bdUpload(BS_SHADE, o); }

// ---------- drawing ----------
static const char* BDV = R"(layout(location=0) in vec3 p;layout(location=1) in vec3 n;layout(location=3) in vec4 c;uniform vec3 at,size;uniform vec4 turn;uniform float asp;
out vec3 N,P,L;out vec4 C;
vec3 rot(vec4 q,vec3 v){vec3 t=2.*cross(q.xyz,v);return v+t*q.w+cross(q.xyz,t);}
void main(){vec3 w=at+rot(turn,p*size);N=rot(turn,n/max(size,vec3(1e-4)));P=w;L=p;C=c;float D=4.6;gl_Position=vec4(w.x*D/asp,w.y*D,-w.z*D*.25,D-w.z);})";
static const char* BDF = R"(precision highp sampler2DArray;in vec3 N,P,L;in vec4 C;uniform vec3 dyed;uniform vec4 turn;uniform float mode,glint,layer;uniform sampler2DArray dirs,cols;uniform sampler2D dots;out vec4 o;
vec3 rot(vec4 q,vec3 v){vec3 t=2.*cross(q.xyz,v);return v+t*q.w+cross(q.xyz,t);}
float ns(vec2 p){return texture(dots,(p+.5)/256.).r;}   // chance from a small picture: worked out dot by dot it cost most of the time
// a photographer's room: a warm floor, a big window up left, a narrow one on the right
vec3 room(vec3 r){vec3 lo=mix(vec3(.36,.31,.31),vec3(.12,.12,.15),smoothstep(0.,.7,-r.y)),hi=mix(vec3(.80,.85,.93),vec3(.28,.34,.44),smoothstep(0.,.8,r.y)),c=mix(lo,hi,smoothstep(-.14,.12,r.y));
 float a=smoothstep(-.82,-.68,r.x)*(1.-smoothstep(-.14,0.,r.x))*smoothstep(.28,.40,r.y)*(1.-smoothstep(.84,.95,r.y)),b=smoothstep(.58,.69,r.x)*(1.-smoothstep(.79,.89,r.x))*smoothstep(-.4,-.2,r.y)*(1.-smoothstep(.5,.7,r.y));
 return c+vec3(1.,.96,.88)*a+vec3(.45,.52,.62)*b;}
void main(){vec3 v=normalize(vec3(0,0,4.6)-P),l=normalize(vec3(-.45,.68,.75)),n=normalize(N),c;float k=C.a;
if(k>9.5){float a=1.-smoothstep(.35,1.,length(L.xy));o=vec4(dyed,a*a*mode);return;}      // a soft shadow, or a soft light
if(mode>1.5){o=vec4(dyed,1);return;}                                                      // an empty place: only the shape
if(k>3.5&&k<4.5){vec3 q=vec3(L.xy/2.1+.5,layer);vec4 e=texture(dirs,q),f=texture(cols,q);vec3 m=e.rgb*2.-1.;if(L.z<0.)m.z=-m.z;n=normalize(rot(turn,m));
 float d=max(dot(n,l),0.),g=pow(1.-max(dot(n,v),0.),4.);vec3 r=room(reflect(-v,n)),bare=f.rgb*(.12+1.05*r),enamel=f.rgb*(.38+.76*d)+r*(.07+.45*g);
 enamel+=vec3(.6)*pow(max(dot(n,normalize(l+v)),0.),90.);c=mix(enamel,bare,e.a)*f.a;float s=L.x*.8+L.y*.6-glint;c+=vec3(1.,.98,.92)*exp(-s*s*70.)*.42*(.35+f.rgb);}
else{float d=max(dot(n,l),0.);vec3 r=room(reflect(-v,n));
 if(k<1.5)c=C.rgb*(.12+r);
 else if(k<2.5){float f=pow(1.-max(dot(n,v),0.),2.),w=ns(L.xy*150.)*.5+ns(L.xy*18.)*.5;c=C.rgb*(.62+.50*d)*(.86+.28*w)+C.rgb*f*.9;}
 else{vec2 p=vec2(L.x*1.6,L.y*13.+ns(L.xy*vec2(1.7,3.))*3.5);float w=ns(p*2.)*.6+ns(p*vec2(5.,9.))*.4,s=smoothstep(.55,.85,ns(L.xy*vec2(9.,150.)));c=C.rgb*mix(.62,1.32,w)*(1.-.22*s)*(.40+.72*d)+r*(.045+.30*pow(1.-max(dot(n,v),0.),4.));}}
o=vec4(c,1);})";
static const char* BDTV = R"(layout(location=0) in vec3 p;out vec2 q;void main(){q=p.xy*.5+.5;gl_Position=vec4(p.xy,0,1);})";
static const char* BDTF = R"(in vec2 q;uniform sampler2D a;out vec4 o;void main(){o=texture(a,q);})";

// The badges are worked out beside the game while the list of prizes is read, and handed to the graphics chip one per picture.
struct BdWork { BdMade made[8]; std::atomic<int> done{0}; };
static std::shared_ptr<BdWork> bdWork;
static void bdForget() { for (auto& m : bdMesh) m = BdMesh(); bdProg = bdTexProg = bdDepth = bdDots = 0; for (int k : {0, 1}) bdFbo[k] = bdCol[k] = bdPics[k] = 0; bdW = bdH = 0; bdWork.reset(); }   // a new graphics context: the old numbers mean nothing there
static void bdNeed(int id) {
  if (bdMesh[id].vao) return;
  if (id < 8) { if (bdWork && bdWork->done > id) bdMedal(id, bdWork->made[id]); else bdMedal(id, bdMake(id)); }
  else if (id == BS_SHADE) bdMakeShade();
  else bdMakeCase();
}
static void bdRoom(int W, int H) {   // where it is drawn, with smooth edges
  if (bdW == W && bdH == H) return;
  if (!bdFbo[0]) { glGenFramebuffers(2, bdFbo); glGenRenderbuffers(1, &bdDepth); glGenRenderbuffers(1, &bdCol[0]); glGenTextures(1, &bdCol[1]); }
  bdW = W; bdH = H;
  const int fine = H > 1100 ? 2 : 4;   // the dots of a phone are small, and the memory is not
  glBindRenderbuffer(GL_RENDERBUFFER, bdCol[0]); glRenderbufferStorageMultisample(GL_RENDERBUFFER, fine, GL_RGBA8, W, H);
  glBindRenderbuffer(GL_RENDERBUFFER, bdDepth); glRenderbufferStorageMultisample(GL_RENDERBUFFER, fine, GL_DEPTH_COMPONENT24, W, H);
  glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, bdCol[1]);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
  for (int q : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) glTexParameteri(GL_TEXTURE_2D, q, GL_NEAREST);
  glBindFramebuffer(GL_FRAMEBUFFER, bdFbo[0]);
  glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, bdCol[0]);
  glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, bdDepth);
  glBindFramebuffer(GL_FRAMEBUFFER, bdFbo[1]);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, bdCol[1], 0);
}
static void bdDrop() {   // everything goes when the case is closed: about 40 MB on the open phone
  for (auto& m : bdMesh) if (m.vao) { glDeleteVertexArrays(1, &m.vao); glDeleteBuffers(1, &m.vbo); }
  if (bdPics[0]) glDeleteTextures(2, bdPics);
  if (bdDots) glDeleteTextures(1, &bdDots);
  if (bdFbo[0]) { glDeleteFramebuffers(2, bdFbo); glDeleteRenderbuffers(1, &bdCol[0]); glDeleteRenderbuffers(1, &bdDepth); glDeleteTextures(1, &bdCol[1]); }
  if (bdProg) { glDeleteProgram(bdProg); glDeleteProgram(bdTexProg); }
  bdForget();
}
static void bdPrograms() {
  if (bdProg) return;
  bdProg = prog(BDV, BDF); bdTexProg = prog(BDTV, BDTF);
  std::vector<u8> d(256 * 256); u32 r = 7; for (auto& v : d) { r = r * 1664525 + 1013904223; v = r >> 24; }
  glGenTextures(1, &bdDots); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, bdDots); glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, 256, 256, 0, GL_RED, GL_UNSIGNED_BYTE, d.data()); glGenerateMipmap(GL_TEXTURE_2D);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
}
// everything in bd.things, over the picture so far
static void bdFlush(GLuint fin, int W, int H) {
  if (bd.things.empty()) return;
  bdPrograms();
  for (auto& t : bd.things) bdNeed(t.shape);
  bdRoom(W, H);
  glBindFramebuffer(GL_FRAMEBUFFER, bdFbo[0]);
  glViewport(0, 0, W, H);
  glDisable(GL_BLEND); glDisable(GL_CULL_FACE); glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); glDepthMask(GL_TRUE);
  glClearColor(0, 0, 0, 0); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  glUseProgram(bdProg);
  glUniform1f(U(bdProg, "asp"), W / (float)H);
  for (int k = 0; k < 2; k++) { glActiveTexture(GL_TEXTURE0 + k); glBindTexture(GL_TEXTURE_2D_ARRAY, bdPics[k]); }
  glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, bdDots);
  glUniform1i(U(bdProg, "dots"), 2); glUniform1i(U(bdProg, "dirs"), 0); glUniform1i(U(bdProg, "cols"), 1);
  // what lies on top first: whatever it covers need not be worked out; the soft things after all the others
  std::vector<const BdThing*> order;
  for (size_t i = bd.things.size(); i--;) if (bd.things[i].shape != BS_SHADE) order.push_back(&bd.things[i]);
  for (auto& t : bd.things) if (t.shape == BS_SHADE) order.push_back(&t);
  for (auto* q : order) {
    const BdThing& t = *q; const bool soft = t.shape == BS_SHADE;
    if (soft) { glEnable(GL_BLEND); glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE); glDepthMask(GL_FALSE); }
    glUniform1f(U(bdProg, "layer"), (float)t.shape);
    glUniform3f(U(bdProg, "at"), t.at.x, t.at.y, t.at.z); glUniform3f(U(bdProg, "size"), t.size.x, t.size.y, t.size.z);
    glUniform4f(U(bdProg, "turn"), t.turn.x, t.turn.y, t.turn.z, t.turn.w); glUniform3f(U(bdProg, "dyed"), t.dye.x, t.dye.y, t.dye.z);
    glUniform1f(U(bdProg, "mode"), t.mode); glUniform1f(U(bdProg, "glint"), t.glint);
    glBindVertexArray(bdMesh[t.shape].vao);
    glDrawArrays(GL_TRIANGLES, 0, bdMesh[t.shape].n);
    if (soft) { glDisable(GL_BLEND); glDepthMask(GL_TRUE); }
  }
  glActiveTexture(GL_TEXTURE0);
  glDisable(GL_DEPTH_TEST);
  glBindFramebuffer(GL_READ_FRAMEBUFFER, bdFbo[0]); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, bdFbo[1]);
  glBlitFramebuffer(0, 0, W, H, 0, 0, W, H, GL_COLOR_BUFFER_BIT, GL_NEAREST);
#ifdef GL_ES_VERSION_3_0
  const GLenum gone[2] = {GL_COLOR_ATTACHMENT0, GL_DEPTH_ATTACHMENT}; glInvalidateFramebuffer(GL_READ_FRAMEBUFFER, 2, gone);   // the phone need not keep the fine picture
#endif
  glBindFramebuffer(GL_FRAMEBUFFER, fin); glViewport(0, 0, W, H);
  glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
  glUseProgram(bdTexProg); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, bdCol[1]);
  glUniform1i(U(bdTexProg, "a"), 0);
  Mesh o(6);
  const float X[6] = {-1, 1, 1, -1, 1, -1}, Y[6] = {-1, -1, 1, -1, 1, 1};
  for (int i = 0; i < 6; i++) { o[i] = Vtx{}; o[i].p[0] = X[i]; o[i].p[1] = Y[i]; }
  glBindVertexArray(fxVao); glBindBuffer(GL_ARRAY_BUFFER, fxVbo);
  glBufferData(GL_ARRAY_BUFFER, o.size() * sizeof(Vtx), o.data(), GL_STREAM_DRAW);
  glDrawArrays(GL_TRIANGLES, 0, 6);
  glDisable(GL_BLEND);
  bd.things.clear();
}

// ---------- the clock ----------
static const float BD_LAND = 3.0f;   // when the new badge lies in its place
static bool bdLeader() { static const bool no = getenv("HD_NOBADGE"); return !no && rt.won && rt.trainer && leadOf(r16(0x020386AE)); }   // by the number of the leader: only Brock says "received the ..." while the fight still goes on
static bool bdWants() { return !bd.on && bdLeader(); }
static bool bdAll() { return bd.count == 8; }
static float bdLong() { return bdAll() ? 9.4f : 7.4f; }
static void bdStart() {
  bd = Badge();
  bd.on = true;
  bd.n = leadOf(r16(0x020386AE)) - 1;
  static const char* had = getenv("HD_BADGES");
  bd.mask = (had ? atoi(had) : r8(r32(SB1) + 0xEE0 + 0x104)) | 1 << bd.n;   // the game marks the new one only after the talk
  for (int i = 0; i < 8; i++) bd.count += bd.mask >> i & 1;
  bd.owner = cerMe();
  bdLast.n = bd.n; bdLast.mask = bd.mask; bdLast.landed = false;
  if (getenv("HD_RTDBG")) printf("badge %d, all %x, of %s\n", bd.n, bd.mask, bd.owner.c_str());
  rt.stop = false;
}
static void bdEnd() { bd.on = false; }
// true: over, the walk goes on
static bool bdTick(float dt, bool press, bool leave) {
  bd.t += dt; bd.quiet += dt;
  static const char* tp = getenv("HD_BDPRESS"); static int said = 0;   // tests: presses, one each so many seconds
  if (tp && bd.t < .1f) said = 0;
  if (tp && bd.quiet > atof(tp)) press = true, said++;
  if (bd.out < 0 && (press || leave)) {
    const bool calm = bd.quiet > .4f; bd.quiet = 0;   // whoever still hammers on the buttons does not lose the moment
    if (calm && bd.t > .5f) { if (bd.t < BD_LAND - .30f) bd.t = BD_LAND - .30f; else if (bd.t > BD_LAND + .3f) bd.out = bd.t; }
  }
  if (!bd.rang && bd.t > BD_LAND) { bd.rang = bdLast.landed = true; rtSE(17); rt.buzz = 1; }
  if (bd.out < 0 && bd.t > bdLong()) bd.out = bd.t;
  return bd.out >= 0 && bd.t > bd.out + .35f;
}

// ---------- the pictures ----------
static std::string bdLeft() { const int n = 8 - bd.count; return n ? std::to_string(n) + (n == 1 ? " badge" : " badges") + " to the Pok\u00e9mon League" : "The Pok\u00e9mon League awaits you"; }
static void bdSpark(float x, float y, float r, float t, V3 c, bool ring) {   // a few flat chips fly off, no glare
  if (t < 0 || t > .7f) return;
  const float f = cerOut(t / .7f), a = 1 - cl01((t - .25f) / .45f);
  if (ring) ui.diaRim(x, y, r * (1 + .8f * f), 3, 6 * (1 - f) + .6f, MD_WHITE, a * .8f);
  for (int i = 0; i < 12; i++) { const float w = i * .5236f + .2f, d = r * (1 + (1.5f + .5f * (i % 3)) * f); ui.dia(x + std::cos(w) * d, y + std::sin(w) * d, r * .10f * (1.3f - f), 1, i % 2 ? c : MD_WHITE, a); }
}
struct BdPose { float k; V3 o; Quat lie; };
static V3 bdSeat(int i) { return {(i % 4 - 1.5f) * .455f, i < 4 ? .235f : -.235f, .012f}; }
static BdPose bdPose(float A, float t) {   // as large as the screen allows, narrow or wide
  const float k = std::min(.79f, (A - .03f) / 1.10f);
  return {k, {0, -.345f + (.79f - k) * .42f, -.15f}, about(AX, -.50f - .05f * std::sin(t * .8f)) * about(AY, .05f * std::sin(t * .6f))};
}
static Quat bdLidTurn(float open) { return about(AX, 3.1416f * .5f * (2 - open * 1.32f)); }
static const V3 BD_HINGE{0, CASE_H - .01f, .088f};
static float bdHop(int i) { return bdAll() ? std::max(0.f, std::sin(3.1416f * cl01((bd.t - BD_LAND - .9f - .13f * i) / .42f))) : 0; }   // all eight: they greet one after the other

static void bdCase(float w, float h, float out) {
  const float t = bd.t, A = w / h, in = cerBack(cl01((t - .15f) / .7f)), shut = ease(out);
  const float open = ease((t - .65f) / .7f) + .035f * std::sin(6.283f * cl01((t - 1.30f) / .45f)) * (1 - cl01((t - 1.30f) / .45f));   // the lid swings a little when it stops
  BdPose P = bdPose(A, t); const float k = P.k, hit = std::max(0.f, .5f - std::fabs(t - BD_LAND - .1f) * 4) * .02f;
  P.o.y -= 2.3f * (1 - in) + 2.3f * shut;
  const Quat lie = P.lie; auto at = [&](V3 p) { return P.o + turned(lie, p * k); };
  std::vector<BdThing>& T = bd.things;
  T.push_back({BS_BOX, at({0, 0, -hit}), {k, k, k}, lie});
  T.push_back({BS_LID, at(BD_HINGE), {k, k, k}, lie * bdLidTurn(open)});
  const float R = .190f, r = R * k; const V3 cloth{.42f, .060f, .110f};
  const float e = ease((t - 2.45f) / .55f);
  for (int i = 0; i < 8; i++) {
    const V3 p = bdSeat(i); const bool mine = bd.mask >> i & 1, fresh = i == bd.n; const float hop = bdHop(i);
    // the bed: a hollow of the same shape, its lower edge catches light
    T.push_back({BS_BADGE + i, at({p.x, p.y - .008f, p.z - .007f}), {r * 1.09f, r * 1.09f, .001f}, lie, cloth * 1.75f, 2});
    T.push_back({BS_BADGE + i, at({p.x, p.y, p.z - .003f}), {r * 1.08f, r * 1.08f, .001f}, lie, cloth * .34f, 2});
    if (!mine) continue;
    if (fresh && t > BD_LAND) { const float q = t - BD_LAND, g = cl01(q / .12f) * (1 - cl01((q - .12f) / 1.1f)); if (g > 0) T.push_back({BS_SHADE, at({p.x, p.y, p.z + .003f}), {r * (1.7f + q), r * (1.7f + q), 1}, lie, {1.f, .72f, .42f}, .55f * g}); }
    const float near_ = fresh ? cl01((e - .35f) / .65f) : 1;   // its shadow gathers as it comes down
    if (near_ > 0) T.push_back({BS_SHADE, at({p.x + .035f + .05f * hop + .10f * (1 - near_), p.y - .05f - .05f * hop - .10f * (1 - near_), p.z + .004f}), {r * (1.45f + .8f * (1 - near_)), r * (1.45f + .8f * (1 - near_)), 1}, lie, {0, 0, 0}, .60f * near_ * (1 - .35f * hop)});
    if (fresh) continue;
    // a light runs over them as the lid opens, later now and then; when all are there, with the greeting
    const float first = 3.2f * (t - 1.0f - .10f * (i % 4)) - 1.6f, all = 3.2f * (t - BD_LAND - .9f - .13f * i) - 1.2f, again = std::fmod(t * 1.4f + 9 - i * .35f, 6.f) - 2;
    T.push_back({BS_BADGE + i, at(p + V3{0, 0, .018f + .16f * hop}), {r * (1 + .10f * hop), r * (1 + .10f * hop), r}, lie * about(AY, .16f * std::sin(t * 1.3f - i * .6f)), {1, 1, 1}, 0, t < 2.2f ? first : bdAll() && t > BD_LAND + .5f ? all : again});
  }
  if (t > 1.0f) {
    const float up = cerBack(cl01((t - 1.0f) / .45f)), big = std::min(.31f, .52f * k), hop = bdHop(bd.n);
    const V3 a{0, P.o.y + .60f * k + 2.3f * shut, .75f}, b = at(bdSeat(bd.n) + V3{0, 0, .018f + .16f * hop});
    V3 p = mixv(a, b, e); p.z += .30f * std::sin(3.14f * e);
    const float q = (big + (r - big) * e) * up * (1 + .10f * hop);
    const Quat turn = e >= 1 ? lie * about(AY, .16f * std::sin(t * 1.3f - bd.n * .6f) * cl01((t - 3.2f) / .5f)) : about(AX, -.50f * e) * about(AY, 6.283f * 2 * cerOut((t - 1.f) / 1.4f) + .30f * std::sin(std::max(0.f, t - 1.6f) * 2) * (1 - e));
    const float all = 3.2f * (t - BD_LAND - .9f - .13f * bd.n) - 1.2f;
    T.push_back({BS_BADGE + bd.n, p, {q, q, q}, turn, {1, 1, 1}, 0, t > BD_LAND ? bdAll() && t > BD_LAND + .8f ? all : 3.f * (t - BD_LAND - .1f) - 1.6f : 3.f * (t - 1.7f) - 1.6f});
  }
}
static void bdCaseWords(float w, float h, float out) {
  const float t = bd.t, A = w / h, g = 1 - cl01(out * 2); BdPose P = bdPose(A, t); P.o.y -= 2.3f * ease(out);
  auto see = [&](V3 p, float& x, float& y) { const float d = 4.6f / (4.6f - p.z); x = (p.x * d / A * .5f + .5f) * w; y = (.5f - p.y * d * .5f) * h; return d; };
  auto lid = [&](V3 p) { return P.o + turned(P.lie, (BD_HINGE + turned(bdLidTurn(1), p)) * P.k); };   // a place on the inside of the lid
  float x, y; const float u = P.k * h * .5f;   // one unit of the case in the units of the panels
  const float a = cerOut((t - 1.25f) / .4f) * g, b = cerOut((t - BD_LAND - .25f) / .4f) * g, f = 1 - cl01((t - BD_LAND) / .2f);
  const float whole = bdAll() ? cerOut((t - BD_LAND - .95f) / .4f) : 0, away = bdAll() ? cl01((t - BD_LAND - .7f) / .22f) : 0;   // one goes before the other comes
  see(lid({0, .80f, .02f}), x, y);
  const std::string name = std::string(BD_NAME[bd.n]) + " Badge"; const float drop = .05f * u * (1 - a), size = .168f * u, room = 1.60f * u;
  if (away < 1) cerText(name, x, y + drop, size, MD_WHITE, a * (1 - away), 1, room);
  if (whole > 0) cerText("All eight badges", x, y, size, {1.f, .86f, .52f}, whole * g, 1, room);
  see(lid({0, .665f, .02f}), x, y);
  cerText(b > 0 ? bdLeft() : "from " + letterCase(rt.bossName), x, y, .078f * u, {.98f, .84f, .66f}, b > 0 ? b : a * f, 1, room);
  // the owner's name, in gold on the plate; the new badge covers it while it turns
  if (t > BD_LAND - .35f && !bd.owner.empty()) { see(lid({0, PLATE_Y - .026f, .03f}), x, y); ui.text(bd.owner, x, y, .088f * u, {1.f, .88f, .60f}, cl01((t - BD_LAND + .35f) / .3f) * g, 1, 0, FBOLD); }
  // where the new one has landed; with all eight, chips over each as it greets
  auto chips = [&](int i, float when, float r, bool ring) { see(P.o + turned(P.lie, bdSeat(i) * P.k), x, y); bdSpark(x, y, r * u, when, BD_TINT[i], ring); };
  chips(bd.n, t - BD_LAND, .21f, true);
  if (bdAll()) for (int i = 0; i < 8; i++) chips(i, t - BD_LAND - 1.0f - .13f * i, .15f, false);
}

static void bdIdle() { if (!rt.on && (bdWork || bdProg)) bdDrop(); }   // the fight is over: no panels are drawn any more
// called for every picture of the fight's panels: prepares it while the list is read, draws it, and gives the memory back
static void bdPicture(GLuint fin, int W, int H, float w, float h) {
  if (rt.phase != P_WIN || (!bd.on && !bdLeader())) { if (bdWork || bdProg) bdDrop(); return; }
  if (!bdWork) { bdWork = std::make_shared<BdWork>(); std::thread([k = bdWork] { for (int i = 0; i < 8; i++) { k->made[i] = bdMake(i); k->done = i + 1; } }).detach(); }
  if (!bd.on) {   // one piece per picture
    if (!bdProg) { bdPrograms(); return; }
    for (int i = 0; i < BS_N; i++) if (!bdMesh[i].vao) { if (i < 8 && bdWork->done <= i) continue; bdNeed(i); return; }
    // then each kind once out of sight, one per picture, while the list stands still: the graphics chip gets its programs ready at the first use, and that takes a moment
    static int step = 0; static GLuint of = 0;
    if (of != bdProg || (bdW && (bdW != W || bdH != H))) { of = bdProg; step = 0; }
    if (rt.winT > 3.65f && step < 4) {
      if (step == 0) bdRoom(W, H);
      else { bd.things.assign(1, {step == 1 ? 0 : step == 2 ? (int)BS_BOX : (int)BS_SHADE, {0, -9, 0}, {.1f, .1f, .1f}, Quat{0, 0, 0, 1}}); bdFlush(fin, W, H); }
      step++;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, fin);
    return;
  }
  const float out = bd.out < 0 ? 0 : cl01((bd.t - bd.out) / .35f);
  bd.things.clear(); ui.o.clear();
  ui.rect(-5, -5, w + 5, h + 5, {.030f, .060f, .095f}, .80f * cl01(bd.t / .45f) * (1 - out), 0, .0001f, 1);
  uiFlush(fin, W, H, true); ui.o.clear();
  bdCase(w, h, out);
  bdFlush(fin, W, H);
  bdCaseWords(w, h, out);
  uiFlush(fin, W, H, true);
}
