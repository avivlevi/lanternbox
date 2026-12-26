// The band: a second, silent-pictured copy of the game that does nothing but play the music of a fight.
// The original's own fight runs unseen behind ours and hurries there, ten pictures at a time. Its sound was cut up with it: the song of victory
// was heard in shreds, and then the song of the place broke in while the list was still being read. Now the band plays on at its own pace from
// the first moment the original hurries, until the walk goes on; then one song fades into the other. Included by realtime.h after rtSE's callGame().
// HD_NOBAND=1: as it was (for the checks).
static struct Band {
  mCore* c = nullptr;
  bool tried = false, on = false, leaving = false;
  float mine = 0, game = 1;                  // how loud the band and the game itself are, 0..1
  float toMine = 0, toGame = 1, quick = .03f; // where that is going, and how much of the way in one sixtieth of a second
  u32 song = 0;                              // the song the game itself played last
  std::vector<u8> state;
} band;

static void dropSound() {                    // what the hurrying game would say about this picture
  static int16_t none[2 * 4096];
  for (int i = 0; i < 2; i++) blip_read_samples(C->getAudioChannel(C, i), none, 4096, 0);
}
static bool bandReady() {
  static const bool off = getenv("HD_NOBAND");
  if (off || !C) return false;
  if (band.tried) return band.c != nullptr;
  band.tried = true;
  mCore* c = mCoreCreate(mPLATFORM_GBA);
  if (!c) return false;
  c->init(c); mCoreInitConfig(c, nullptr);                              // no place for a picture: then none is drawn, which is most of the work
  if (!mCoreLoadFile(c, romPath.c_str())) { c->deinit(c); return false; }
  c->reset(c); c->setAudioBufferSize(c, 2048);
  for (int i = 0; i < 2; i++) blip_set_rates(c->getAudioChannel(c, i), c->frequency(c), 48000);
  static const bool heavy = getenv("HD_BANDHEAVY");
  GBA* g = (GBA*)c->board; if (!heavy) { g->idleOptimization = IDLE_LOOP_REMOVE; g->idleLoop = 0x080008AA; }   // it does not wait for the next picture either
  band.c = c;
  return true;
}
// everything called in here happens in the band's copy, not in the game
struct WithBand { mCore* was = C; WithBand() { C = band.c; } ~WithBand() { C = was; } };

static void bandClear(mCore* c) { for (int i = 0; i < 2; i++) blip_clear(c->getAudioChannel(c, i)); }
static void bandOff() { band.on = band.leaving = false; band.mine = band.toMine = 0; band.game = band.toGame = 1; }
// from this moment on the band plays what the game plays now, from the same note on
static void bandStart() {
  if (band.on || !bandReady()) return;
  band.state.resize(C->stateSize(C));
  if (!C->saveState(C, band.state.data()) || !band.c->loadState(band.c, band.state.data())) return;
  band.song = r32(0x03007300);
  { WithBand w; C->busWrite32(C, CB2 - 4, 0); C->busWrite32(C, CB2, 0); C->setKeys(C, 0); }   // its game stands still
  bandClear(band.c);
  band.on = true; band.leaving = false; band.mine = 0; band.game = 1; band.toMine = 1; band.toGame = 0; band.quick = .34f;
}
static bool bandPlays() { return band.on && !band.leaving && band.toMine > 0; }
static void bandSong(int id) { WithBand w; callGame(0x080722A0, id); }
static void bandLeave(float seconds) {       // the walk goes on
  if (!band.on || band.leaving) return;
  band.leaving = true; band.toMine = 0; band.quick = 1 / (60 * seconds);
}
static void bandLend(bool away) {            // while the game's own screens are up (the bag) the game itself is heard, with the sounds of its lists
  if (!band.on || band.leaving) return;
  band.toMine = away ? 0 : 1; band.toGame = away ? 1 : 0; band.quick = .06f;
}
// the songs of victory begin when the original begins them: 310 a wild creature, 311 a leader and the like, 309 a trainer
static void bandFollow() {
  if (!bandPlays()) return;
  const u32 now = r32(0x03007300);
  if (now == band.song) return;
  band.song = now;
  for (int id = 309; id <= 311; id++) if (r32(0x084A32CC + 8 * id) == now) bandSong(id);
}
static void bandStep(bool open) {            // once for every picture. open: the game is back where it plays by itself again
  if (band.leaving) band.toGame = open ? 1 : 0;
  auto go = [](float& a, float to) { a = a < to ? std::min(to, a + band.quick) : std::max(to, a - band.quick); };
  go(band.mine, band.toMine); go(band.game, band.toGame);
  static const bool time = getenv("HD_BANDMS"); const auto t0 = std::chrono::steady_clock::now();
  band.c->runFrame(band.c);
  if (time) { static double sum = 0; static int n = 0; sum += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); if (++n % 200 == 0) { printf("the band: %.3f ms a picture\n", sum / 200); sum = 0; } }
  if (band.leaving && band.mine <= 0 && band.game >= 1) bandOff();
}
static int bandMix(int16_t* out, int most) {  // the game's own sound and the band's, each as loud as it should be now
  static int16_t a[2 * 4096], b[2 * 4096];
  auto take = [](mCore* c, int16_t* to, int n) { blip_read_samples(c->getAudioChannel(c, 0), to, n, 1); blip_read_samples(c->getAudioChannel(c, 1), to + 1, n, 1); };
  const int na = blip_samples_avail(C->getAudioChannel(C, 0)), nb = blip_samples_avail(band.c->getAudioChannel(band.c, 0));
  const int n = std::min({nb, most, 4096}), m = std::min(na, n);
  take(band.c, b, n); take(C, a, m);
  if (na - m > 200) bandClear(C);            // it has run further than was heard
  for (int i = 0; i < 2 * n; i++) {
    static float gb = 0, gm = 1;
    if (!(i & 1)) { gb += (band.mine - gb) * .004f; gm += (band.game - gm) * .004f; }
    out[i] = (int16_t)std::max(-32768.f, std::min(32767.f, b[i] * gb + (i < 2 * m ? a[i] * gm : 0)));
  }
  return n;
}
static void bandClose() { bandOff(); if (band.c) band.c->deinit(band.c); band = Band(); }
