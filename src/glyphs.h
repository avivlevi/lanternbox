// One letter or drawn sign as a small grey picture on the sheet of letters (included by realtime.h).
#if defined(__APPLE__) && !defined(LB_PLAIN)
static CTFontRef rtFont(float px,int face){static std::map<std::pair<int,int>,CTFontRef> f;auto k=std::make_pair((int)px,face);auto i=f.find(k);if(i!=f.end())return i->second;static const CFStringRef N[4]={CFSTR("AvenirNext-DemiBold"),CFSTR("AvenirNext-Regular"),CFSTR("AvenirNextCondensed-Medium"),CFSTR("AvenirNext-BoldItalic")};return f[k]=CTFontCreateWithName(N[face],px,nullptr);}
static CGPathRef signPath(int id,float px);
static const Glyph& glyphOf(int ch,int px,int fat,int face=FHEAVY){std::array<int,4> key{ch,px,fat,face};auto it=glyphs.find(key);if(it!=glyphs.end())return it->second;const int pad=2+fat;CGRect b;CGSize ad{0,0};CTFontRef f=nullptr;CGGlyph g=0;CGPathRef sp=nullptr;
  if(face==FICON){sp=signPath(ch,px);b=CGPathGetPathBoundingBox(sp);ad.width=px;}
  else{f=rtFont(px,face);UniChar u=ch;if(!CTFontGetGlyphsForCharacters(f,&u,&g,1)){CFStringRef one=CFStringCreateWithCharacters(nullptr,&u,1);static std::map<std::pair<int,int>,CTFontRef> alt;CTFontRef&o=alt[{ch,px}];if(!o)o=CTFontCreateForString(f,one,CFRangeMake(0,1));CFRelease(one);f=o;CTFontGetGlyphsForCharacters(f,&u,&g,1);}CTFontGetBoundingRectsForGlyphs(f,kCTFontOrientationHorizontal,&g,&b,1);CTFontGetAdvancesForGlyphs(f,kCTFontOrientationHorizontal,&g,&ad,1);}
  {const double l=std::floor(b.origin.x),d=std::floor(b.origin.y);b.size.width+=b.origin.x-l;b.size.height+=b.origin.y-d;b.origin.x=l;b.origin.y=d;}   // the line they stand on is a whole row of dots, the same for every letter
  int w=(int)std::ceil(b.size.width)+2*pad+1,h=(int)std::ceil(b.size.height)+2*pad+1;
  std::vector<u8> bm(w*h,0);CGColorSpaceRef cs=CGColorSpaceCreateDeviceGray();CGContextRef c=CGBitmapContextCreate(bm.data(),w,h,8,w,cs,kCGImageAlphaNone);CGColorSpaceRelease(cs);CGContextSetGrayFillColor(c,1,1);CGContextSetGrayStrokeColor(c,1,1);CGContextTranslateCTM(c,pad-b.origin.x,pad-b.origin.y);if(fat){CGContextSetLineWidth(c,fat*2);CGContextSetLineJoin(c,kCGLineJoinRound);CGContextSetTextDrawingMode(c,kCGTextFillStroke);}
  if(sp){CGContextAddPath(c,sp);CGContextDrawPath(c,fat?kCGPathEOFillStroke:kCGPathEOFill);CGPathRelease(sp);}else{CGPoint z=CGPointZero;CTFontDrawGlyphs(f,&g,&z,1,c);}CGContextRelease(c);
  return putGlyph(key,bm,w,h,ad.width,b.origin.x-pad,b.origin.y-pad);}
#else
// ---------- the letters of Lato (fonts/, the same on every computer) through stb_truetype, filled by shapes.h ----------
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"
#endif
#include "stb_truetype.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
#include "shapes.h"
static void signOutline(int id, float px, Outline& p);

struct Face { std::vector<u8> file; stbtt_fontinfo info{}; bool ok = false; float squeeze = 1; };
static Face& faceOf(int face) {
  static Face f[4];
  static bool tried[4];
  static const char* names[4] = {"Lato-Bold.ttf", "Lato-Regular.ttf", "Lato-Bold.ttf", "Lato-BoldItalic.ttf"};
  Face& o = f[face];
  if (tried[face]) return o;
  tried[face] = true;
  for (const char* dir : {"/fonts/", "/../fonts/"}) {   // beside the scenery in the finished program, beside its folder in the project
    FILE* q = fopen((assetDir + dir + names[face]).c_str(), "rb");
    if (!q) continue;
    o.file.clear();
    u8 b[65536];
    for (size_t k; (k = fread(b, 1, sizeof b, q)) > 0;) o.file.insert(o.file.end(), b, b + k);
    fclose(q);
    const int at = o.file.empty() ? -1 : stbtt_GetFontOffsetForIndex(o.file.data(), 0);
    if (at >= 0 && stbtt_InitFont(&o.info, o.file.data(), at)) { o.ok = true; break; }
  }
  if (!o.ok) printf("no letters: %s\n", names[face]);
  if (face == FCOND) o.squeeze = .82f;
  return o;
}

// Marks that the font does not have: the buttons of a PlayStation controller, arrows, male and female. Returns how thick its line is, 0 for a filled one, -1: not one of these
static float markOutline(int ch, float px, Outline& p) {
  const float m = px * .36f, y = px * .35f, r = px * .3f;   // the middle, and how far it reaches
  auto poly = [&](std::initializer_list<std::pair<float, float>> l) { bool one = true; for (auto& q : l) { const float a = m + q.first * r, b = y + q.second * r; if (one) p.move(a, b); else p.line(a, b); one = false; } p.shut(); };
  switch (ch) {
    case 0x2715: p.sides = {{m - r, y - r, m + r, y + r}, {m - r, y + r, m + r, y - r}}; return px * .05f;
    case 0x25CB: p.circle(m, y, r); return px * .05f;
    case 0x25A1: poly({{-.9f, -.9f}, {.9f, -.9f}, {.9f, .9f}, {-.9f, .9f}}); return px * .05f;
    case 0x25B3: poly({{-1, -.8f}, {1, -.8f}, {0, .95f}}); return px * .05f;
    case 0x25B2: poly({{-1, -.8f}, {1, -.8f}, {0, .95f}}); return 0;
    case 0x25BC: poly({{-1, .8f}, {1, .8f}, {0, -.95f}}); return 0;
    case 0x25B6: poly({{-.8f, -1}, {.95f, 0}, {-.8f, 1}}); return 0;
    case 0x25C0: poly({{.8f, -1}, {-.95f, 0}, {.8f, 1}}); return 0;
    case 0x2642: p.circle(m - r * .25f, y - r * .3f, r * .65f); p.sides.push_back({m + r * .22f, y + r * .17f, m + r, y + r}); p.sides.push_back({m + r, y + r, m + r * .35f, y + r}); p.sides.push_back({m + r, y + r, m + r, y + r * .35f}); return px * .05f;
    case 0x2640: p.circle(m, y + r * .4f, r * .65f); p.sides.push_back({m, y - r * .25f, m, y - r * 1.2f}); p.sides.push_back({m - r * .45f, y - r * .75f, m + r * .45f, y - r * .75f}); return px * .05f;
  }
  return -1;
}

static const Glyph& glyphOf(int ch, int px, int fat, int face = FHEAVY) {
  std::array<int, 4> key{ch, px, fat, face};
  auto it = glyphs.find(key);
  if (it != glyphs.end()) return it->second;
  Outline p;
  float adv = px;
  float line = -1;
  if (face == FICON) signOutline(ch, px, p);
  else if ((line = markOutline(ch, px, p)) >= 0) adv = px * .72f;
  else if (Face& f = faceOf(face); f.ok) {
    const float k = stbtt_ScaleForMappingEmToPixels(&f.info, px), kx = k * f.squeeze;
    const int g = stbtt_FindGlyphIndex(&f.info, ch);
    int a = 0, lsb = 0;
    stbtt_GetGlyphHMetrics(&f.info, g, &a, &lsb);
    adv = a * kx;
    stbtt_vertex* v = nullptr;
    const int n = stbtt_GetGlyphShape(&f.info, g, &v);
    for (int i = 0; i < n; i++) {
      const stbtt_vertex& q = v[i];
      if (q.type == STBTT_vmove) p.move(q.x * kx, q.y * k);
      else if (q.type == STBTT_vline) p.line(q.x * kx, q.y * k);
      else if (q.type == STBTT_vcurve) p.round(q.cx * kx, q.cy * k, q.x * kx, q.y * k);
      else p.curve(q.cx * kx, q.cy * k, q.cx1 * kx, q.cy1 * k, q.x * kx, q.y * k);
    }
    p.shut();
    stbtt_FreeShape(&f.info, v);
  }
  const int pad = 2 + fat + (line > 0 ? (int)std::ceil(line) : 0);
  float l, b, r, t;
  p.box(l, b, r, t);
  l = std::floor(l); b = std::floor(b);   // whole dots, as above
  const int w = (int)std::ceil(r - l) + 2 * pad + 1, h = (int)std::ceil(t - b) + 2 * pad + 1;
  std::vector<u8> bm = p.fill(w, h, pad - l, pad - b, fat + std::max(line, 0.f), face == FICON, line > 0);
  return putGlyph(key, bm, w, h, adv, l - pad, b - pad);
}
#endif
