// The doors of the new houses: they open and close when the game opens and closes them.
// While a door moves, the game puts eight small drawings at the very end of its store (numbers 1016 to 1023) and lays them on the square of the door.
struct DoorNow { int area, home; float open; };
static std::vector<DoorNow> doorsNow;   // only those not shut

static bool gameOpensDoor(float x, float z) {
  const u16* map = (const u16*)gba()->video.vram;
  const float left = (x - .5f) * 16 - camX, top = (z - 2) * 16 - camY;   // on the small screen
  for (int layer = 1; layer < 4; layer++) {
    const u16* m = map + (io(8 + 2 * layer) >> 8 & 31) * 0x400;
    for (int r = 0; r < 4; r++) for (int c = 0; c < 2; c++) {
      const int tx = (int)std::floor((left + io(0x10 + 4 * layer)) / 8 + .5f) + c, ty = (int)std::floor((top + io(0x12 + 4 * layer)) / 8 + .5f) + r;
      if ((m[(ty & 31) * 32 + (tx & 31)] & 1023) >= 1016) return true;
    }
  }
  return false;
}

static void doorsDraw(Mesh& out, V3 foc, double now) {
  static double last = 0;
  const float dt = (float)std::min(.1, std::max(0., now - last));
  last = now;
  for (auto& s : stand) {
    if (!s.a->ready) continue;
    for (size_t i = 0; i < s.a->homes.size(); i++) {
      const auto& h = s.a->homes[i];
      if (h.door < 0 || h.style == 9) continue;
      const int own = h.b - s.a->EXT, col = h.x - s.a->EXT;
      if (own < 0 || own >= s.a->mapH || col < 0 || col >= s.a->mapW) continue;   // the margin of an area holds a copy of its neighbour's houses
      const float x = h.x - s.a->EXT + h.door + s.x, z = h.b - s.a->EXT + 1.f + s.y;
      if (std::fabs(x - foc.x) > 24 || std::fabs(z - foc.z) > 26) continue;
      auto d = std::find_if(doorsNow.begin(), doorsNow.end(), [&](const DoorNow& q) { return q.area == s.a->id && q.home == (int)i; });
      const bool on = s.a == here && std::fabs(x - foc.x) < 8 && gameOpensDoor(x, z);
      if (on && d == doorsNow.end()) d = doorsNow.insert(d, {s.a->id, (int)i, 0});
      float open = 0;
      if (d != doorsNow.end()) {
        open = d->open = std::max(0.f, std::min(1.f, d->open + (on ? 7.f : -4.f) * dt));
        if (!on && open <= 0) doorsNow.erase(d);
      }
if(getenv("DD")&&std::fabs(x-foc.x)<2)printf("D %.2f on %d open %.2f x %.2f z %.1f cam %.1f %.1f reg %d %d\n",now,on,open,x,z,camX,camY,io(0x1c),io(0x1e));
      const size_t from = out.size();
      s.a->doorLeaf(out, h, open * open * (3 - 2 * open));
      for (size_t k = from; k < out.size(); k++) { out[k].p[0] += s.x; out[k].p[2] += s.y; }
    }
  }
}
