// Through doors, over mats, up stairs and into caves without standing still. Included by engine.cpp before engineStep.
//
// The original waits for the door, takes a slow step, closes the door, fades, loads, brightens and only then listens again: two seconds in
// which the hero stands and the stick does nothing. All of that still happens, in the same order and by the original's own rules, but several
// of its frames pass for one picture: few while something is to be seen, many while the picture is dark. The light is our own meanwhile.
//
// Only the original's own tasks for a passage are hurried. A story that begins behind a door, escalators, flying and falling keep their time.
namespace doorway {
enum { LEAVES_BY_DOOR = 0x0807E80D, LEAVES = 0x0807E719, LEAVES_BY_STAIRS = 0x0807E981,
       COMES_BY_DOOR = 0x0807DFBD, COMES_FROM_HOLE = 0x0807E20D, COMES = 0x0807E2CD, COMES_BY_STAIRS = 0x0807EC35 };
enum { TASKS = 0x03005090, LOCK = 0x03000F9C, CAVE_PICTURES = 0x080C9BD1 };
static const float STEP = .125f;       // squares the hero may move in one picture: as quick as he runs
static const float DIM = 1 / 8.f;      // light lost or won in one picture
static const int DARK = 8, SEEN = 3;   // frames of the original for one picture
static const int LIMIT = 900;          // more of its frames than this no passage needs

static struct State {
  bool on = false;       // on the way from one place to another
  bool dims = false;     // the picture gets darker; else it gets brighter once the new place is there
  bool there = false;    // the new place has begun
  float light = 1;
  float walked = 0;      // squares the picture has moved since it began
  int frames = 0;        // of the original, in all
  int pictures = 0;      // in all, for the checks
  int shown = 0;         // pictures of the new place that were drawn in the dark: the first one is slow, nobody should see that
} now;
static bool wanted = !getenv("HD_SLOWDOORS");   // the old way on purpose, for the check
static int last[2];      // pictures and frames of the last passage, for the checks

// the task that is running, and where it stands (0: none)
static u32 task(int& state) {
  for (int i = 0; i < 16; i++) {
    const u32 t = TASKS + 40 * i, f = r32(t);
    if (!r8(t + 4)) continue;
    switch (f) {
      case LEAVES_BY_DOOR: case LEAVES: case LEAVES_BY_STAIRS: case COMES_BY_DOOR: case COMES_FROM_HOLE: case COMES: case COMES_BY_STAIRS:
        state = (int16_t)r16(t + 8);
        return f;
    }
  }
  return 0;
}
static bool leaves(u32 t) { return t == LEAVES_BY_DOOR || t == LEAVES || t == LEAVES_BY_STAIRS; }

// ---------- sound ----------
// What the hurried frames sound like waits in a line and is played at its own speed, so the door sounds like a door. When the passage is
// over there is one soft change to what the original plays then, instead of many small cuts.
static std::vector<int16_t> line;
static bool keeps = false;
static void keep() {
  static int16_t part[2 * 4096];
  blip_t* L = C->getAudioChannel(C, 0); blip_t* R = C->getAudioChannel(C, 1);
  for (int n; (n = std::min(blip_samples_avail(L), 4096)) > 0;) {
    blip_read_samples(L, part, n, 1); blip_read_samples(R, part + 1, n, 1);
    line.insert(line.end(), part, part + 2 * n);
  }
}
// takes the place of the plain way in engineAudio while there is a line; returns how much it gave
static int sound(int16_t* out, int most) {
  static double due = 0;
  keep();
  const size_t have = line.size() / 2;
  if (now.on) {
    due += 48000 / 59.7275;
    const int n = std::min({(int)due, most, (int)have});
    due = std::min(due - n, 4096.);
    std::copy(line.begin(), line.begin() + 2 * n, out);
    line.erase(line.begin(), line.begin() + 2 * n);
    return n;
  }
  const int n = std::min((int)have, std::min(most, 804)), at = (int)have - n;
  for (int i = 0; i < n; i++) for (int c = 0; c < 2; c++) {
    const float q = (i + .5f) / n;
    out[2 * i + c] = (int16_t)(line[2 * i + c] * (1 - q) + line[2 * (at + i) + c] * q);
  }
  line.clear(); keeps = false; due = 0;
  return n;
}

// ---------- the pace ----------
static void end() {
  if (now.on) { last[0] = now.pictures; last[1] = now.frames; }
  now = State();
}
// after the first frame of a picture: how many more?
static int more(bool seen) {
  int state = 0;
  const u32 t = wanted ? task(state) : 0, cb = r32(CB2);
  if (!now.on) {
    if (!t || !leaves(t) || cb != CB2_WORLD) return 0;   // whoever comes from elsewhere (a loaded game, a flight) comes as always
    now.on = keeps = true; now.light = lightNow;
  }
  if (cb == CB2_WORLD && !t && (now.there || !r8(LOCK) || now.frames > 60)) {   // the original listens again: he walks on while it still gets brighter
    now.pictures++;
    if ((now.light += DIM) >= 1) end();
    return 0;
  }
  if (now.frames > LIMIT) { end(); return 0; }
  now.pictures++;
  if (cb != CB2_WORLD) {   // between two places. The picture of a cave's name is there to be read
    now.dims = true; now.light = 0; now.shown = 0;
    if (cb == CAVE_PICTURES && (taskRuns(0x080CA190) || taskRuns(0x080CA004))) return 0;
    return DARK - 1;
  }
  if (leaves(t)) {
    // the hero is seen going in before it gets dark; over a mat he is there already
    if (t == LEAVES || (t == LEAVES_BY_DOOR && now.walked > .5f) || (t == LEAVES_BY_STAIRS && now.pictures > 4)) now.dims = true;
    if (now.dims) now.light = std::max(0.f, now.light - DIM);
    if (now.light <= 0) return DARK - 1;
    if (t == LEAVES_BY_DOOR) return now.walked > 0 ? SEEN : DARK - 1;   // the door opens at once
    return now.dims ? 1 : SEEN - 1;   // the original's own fade takes 22 frames: ours must be over first
  }
  now.there = true;
  if (seen) now.shown++;
  // a door outside opens a while after the place is there, and nobody stands before a shut door and waits
  if (now.shown < 2 || (t == COMES_BY_DOOR && state < 7)) return DARK - 1;
  now.dims = false; now.light = std::min(1.f, now.light + DIM);
  return DARK - 1;   // he steps out no quicker than he runs (STEP); only the waiting is short, also that for the door behind him
}
}  // namespace doorway

void engineDoorways(bool on) { doorway::wanted = on; if (!on) doorway::end(); }
#if !TARGET_OS_IPHONE
void engineTestPassage(int o[3]) { o[0] = doorway::last[0]; o[1] = doorway::last[1]; o[2] = doorway::now.on; }
#endif
