// The new look, each part with a switch of its own, so that every one can be shown alone and measured (HD_LOOK, a sum of the numbers below).
#pragma once
enum { L_LIGHT = 1, L_EDGE = 2, L_BLUR = 4, L_HOUSE = 8, L_STUFF = 16, L_LIFE = 32, L_DRAMA = 64 /* the light, far stronger */, L_SEA = 128 /* water of its own instead of the drawing */, L_LOW = 256 /* the camera nearer to the ground */,
  L_MODEL = 512 /* houses and things built anew instead of the drawing on a box */, L_DECOR = 1024 /* more to look at everywhere */ };
enum { L_ALL = 2047 };
static int lookSet() { const char* e = getenv("HD_LOOK"); return e ? atoi(e) : L_ALL; }
static int lookOn = lookSet();   // changes only while no scenery is being built (engineLook)
static bool looks(int part) { return (lookOn & part) != 0; }

// Lights that a piece of scenery brings with it. They travel in the same list as the street lamps, so the kind is added to the height: 100 per kind.
enum { LAMP_STREET = 0, LAMP_GLASS = 1, LAMP_CRYSTAL = 2, LAMP_DOOR = 3 };
static V3 lampAs(int kind, V3 at) { return {at.x, at.y + 100.f * kind, at.z}; }
static int lampKind(V3 p) { return (int)((p.y + 20) / 100); }
static V3 lampPlace(V3 p) { return {p.x, p.y - 100.f * lampKind(p), p.z}; }
static V3 lampColour(int kind) {
  switch (kind) {
    case LAMP_GLASS: return {.55f, .95f, 1.25f};
    case LAMP_CRYSTAL: return {.30f, 1.05f, 1.9f};
    case LAMP_DOOR: return {1.5f, 1.20f, .80f};
  }
  return {1.7f, 1.02f, .46f};
}
// is this dot of a drawing glass (a window, a screen)? c: 0xAABBGGRR
static bool glassDot(u32 c) { const int r = c & 255, b = c >> 16 & 255; return b > 150 && b - r > 40; }
