// The game on a computer: window, keyboard, mouse, gamepads, sound, files and the program's own menu around the shared engine.
// Only SDL and the engine are used here, nothing of one system alone. The test modes stay in main.cpp.
#define GL_SILENCE_DEPRECATION
#include <SDL3/SDL.h>
#include "engine.h"
#include "desk.h"
#include "settings.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace {
enum { KA = 1, KB = 2, KSel = 4, KStart = 8, KRight = 16, KLeft = 32, KUp = 64, KDown = 128, KR = 256, KL = 512 };
constexpr uint32_t ARROWS = KRight | KLeft | KUp | KDown;
const char* NAME = "Lanternbox";

// ---------- files ----------
struct Paths { std::string home, game, save, pack, resume, kept, settings; } paths;

bool exists(const std::string& p) { return SDL_GetPathInfo(p.c_str(), nullptr); }

std::vector<uint8_t> readFile(const std::string& p, size_t most = 1u << 30) {
  std::vector<uint8_t> d;
  if (SDL_IOStream* f = SDL_IOFromFile(p.c_str(), "rb")) {
    const Sint64 n = SDL_GetIOSize(f);
    if (n > 0) { d.resize(std::min<size_t>(n, most)); d.resize(SDL_ReadIO(f, d.data(), d.size())); }
    SDL_CloseIO(f);
  }
  return d;
}

// first beside, then in its place: a whole file is there whatever happens
bool writeFile(const std::string& p, const void* d, size_t n) {
  const std::string part = p + ".part";
  SDL_IOStream* f = SDL_IOFromFile(part.c_str(), "wb");
  if (!f) return false;
  const bool whole = SDL_WriteIO(f, d, n) == n;
  return SDL_CloseIO(f) && whole && SDL_RenamePath(part.c_str(), p.c_str());
}

constexpr int EVOLVES = 8;   // engineRtPhase() while a creature changes its shape

// ---------- settings: one "name value" in a line ----------
std::map<std::string, float> settings;
const std::map<std::string, float> STANDARD = {
  {"time", 3}, {"clock", -1}, {"zoom", 1}, {"look", 1}, {"live", 1}, {"self", 1}, {"free", 1}, {"roam", 1}, {"mate", 1}, {"map", 1},
  {"run", 0}, {"volume", 8}, {"speed", 0}, {"full", 0}, {"picture", 0}, {"step", 1}, {"width", 1280}, {"height", 800}, {"hints", 1}, {"asked", 0}, {"buttons", 0}};

float get(const std::string& k) { return settings.count(k) ? settings[k] : STANDARD.at(k); }
bool on(const std::string& k) { return get(k) != 0; }

void loadSettings() {
  const auto d = readFile(paths.settings, 1 << 16);
  const std::string s(d.begin(), d.end());
  for (size_t at = 0; at < s.size();) {
    const size_t q = std::min(s.find('\n', at), s.size());
    char k[32];
    float v;
    if (sscanf(s.substr(at, q - at).c_str(), "%31s %f", k, &v) == 2 && STANDARD.count(k)) settings[k] = v;
    at = q + 1;
  }
}

void set(const std::string& k, float v) {
  settings[k] = v;
  std::string s;
  char b[80];
  for (auto& q : settings) { snprintf(b, sizeof b, "%s %g\n", q.first.c_str(), q.second); s += b; }
  writeFile(paths.settings, s.data(), s.size());
}

// ---------- picture: how finely the inside is drawn. Without the player's own choice the program moves between these by itself ----------
const struct { float scale; int quality; } STEP[] = {{1.5f, 2}, {1, 2}, {.8f, 2}, {.65f, 2}, {.55f, 2}, {.55f, 1}, {.45f, 1}};
constexpr int STEPS = 7;

// ---------- the program ----------
struct Desk {
  SDL_Window* win = nullptr;
  SDL_GLContext gl = nullptr;
  SDL_AudioStream* sound = nullptr;
  std::string assets;
  bool running = true, playing = false, focused = true, test = false;
  bool classic = false, mapUp = false, fastPad = false;
  int mapFor = 0, frame = 0;
  float mouseX = -1, mouseY = -1;
  bool mouseMoved = false;

  std::map<SDL_Scancode, bool> down;        // keys held, from the events, so that tests can press them too
  std::vector<SDL_Gamepad*> pads;
  bool padLast = false, wasd = false;       // what was used last decides which names the buttons carry
  uint32_t shut = 0;                        // buttons still held from the menu press nothing in the game until they are let go
  bool fightShut = false;

  std::string say;                          // a short line in the corner
  float sayT = 0;

  Settings menu;                            // the program's own settings (settings.h)

  // ---- frames ----
  double due = 0, last = 0;
  int late = 0, busy = 0, ticks = 0, shown = 0, bad = 0, quick = 0, secs = 0;
  double second = 0, holdUp = 60, wentDown = -1e9, wentUp = -1e9;
  GLsync fence = nullptr;
  std::string speedLine;

  static double clock() { return SDL_GetTicksNS() / 1e9; }

  void tell(const std::string& s) { say = s; sayT = 4; }

  // ---------- opening a game ----------
  // what is wrong with a file, or nothing
  static std::string fault(const std::string& p) {
    const auto d = readFile(p, 0x200);
    if (d.size() < 0x200) return "That file could not be read.";
    if (memcmp(&d[0xAC], "BPRE", 4)) return "That is not the supported game.\nLanternbox needs FireRed in English, version 1.0.";
    if (d[0xBC]) return "That is version 1.1 of the game.\nLanternbox needs FireRed in English, version 1.0.";
    return "";
  }

  bool start() {
    std::string e = fault(paths.game);
    if (e.empty() && !engineInit(paths.game.c_str(), paths.save.c_str(), assets.c_str(), e)) engineClose();
    if (!e.empty()) { menu.show("first", -1, e); return false; }
    engineMoves(paths.pack.c_str());
    if (exists(paths.resume)) engineState(paths.resume.c_str(), false);
    if (get("clock") >= 0) engineClockSet(get("clock"));
    for (int i = 0; i < 3; i++) engineStep(0);
    engineGL();
    playing = true;
    menu.page = "";
    menu.open = false;
    due = last = 0;
    useStep((int)get("step"));
    if (!engineMovesOn() && !on("asked") && !test) { set("asked", 1); menu.show("creatures"); }
    return true;
  }

  void keep() {
    if (!playing) return;
    endFight();
    if (engineBegun()) set("clock", engineClock());   // the hour of the day waits until the next visit
    engineState(paths.resume.c_str(), true);
  }

  void stop() {
    if (!playing) return;
    keep();
    playing = false;
    if (fence) { glDeleteSync(fence); fence = nullptr; }
    engineClose();
  }

  // a fight that is just ending ends first, so that what is kept is the ordinary game
  void endFight() {
    for (int i = 0; i < 900 && engineRtPhase() >= 2; i++) {
      if (engineRtPhase() == EVOLVES) { RtInput q{}; q.go = i % 20 < 2; engineRtInput(q); }   // its list waits for "Continue"
      engineStep(0);
    }
  }

  // a file that was chosen or dropped on the window: which one it is, its content says
  void take(const std::string& p) {
    const auto head = readFile(p, 0x200);
    if (head.size() >= 0x200 && !memcmp(head.data(), "POKEDUN", 7)) {
      std::string e;
      const bool ok = engineMovesImport(p.c_str(), paths.pack.c_str(), e);
      if (playing) engineMoves(paths.pack.c_str());
      if (ok) { if (playing) menu.close(); tell("The walking Pokémon are in"); }
      else menu.show("creatures", -1, e);
      return;
    }
    if (head.size() < 0x200) { refuse("That file could not be read."); return; }
    SDL_PathInfo info;
    const Uint64 size = SDL_GetPathInfo(p.c_str(), &info) ? info.size : 0;
    if (size >= 0x20000 && size <= 0x20010) { save(p); return; }
    const std::string e = fault(p);
    if (!e.empty()) { refuse(e); return; }
    const auto all = readFile(p);
    stop();
    if (all.size() < 0x1000000 || !writeFile(paths.game, all.data(), all.size())) { menu.show("first", -1, "The file could not be copied. Perhaps the disk is full."); return; }
    forgetPlaces();
    start();
  }

  void refuse(const std::string& e) { if (playing) menu.show("tell", -1, e + "\nYour game continues as before.", "That did not work"); else menu.show("first", -1, e); }
  void forgetPlaces() { for (const std::string& f : {paths.resume, paths.kept, paths.kept + ".sav"}) SDL_RemovePath(f.c_str()); }

  // a saved game from another emulator (128 KB). The one that was here stays beside it.
  void save(const std::string& p) {
    const auto d = readFile(p);
    if (!playing) { menu.show("first", -1, "Choose the game file first, then the saved game."); return; }
    stop();
    const auto old = readFile(paths.save);
    if ((old.empty() || writeFile(paths.save + ".before", old.data(), old.size())) && writeFile(paths.save, d.data(), 0x20000)) { forgetPlaces(); tell("Your saved game is in"); }
    else tell("The saved game could not be copied");
    start();
  }

  static Uint32 chosenEvent;
  static void SDLCALL chosen(void*, const char* const* files, int) {
    if (!files || !*files) return;
    SDL_Event e{};
    e.type = chosenEvent;
    e.user.data1 = SDL_strdup(files[0]);
    SDL_PushEvent(&e);   // the dialog may answer on another thread
  }
  void pick(const char* what, const char* ending) {
    static SDL_DialogFileFilter f[2];
    f[0] = {what, ending};
    f[1] = {"All files", "*"};
    if (SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN) full(false);
    SDL_ShowOpenFileDialog(chosen, nullptr, win, f, 2, nullptr, false);
  }

  int pixels() const { int w = 0, h = 0; SDL_GetWindowSizeInPixels(win, &w, &h); return w; }
  void full(bool want) { if (!SDL_SetWindowFullscreen(win, want)) tell("Full screen did not work"); }   // remembered when the window says that it happened

  // ---------- the settings: what only a computer has ----------
  void setUp() {
    menu.get = [this](const std::string& k) { return k == "classic" ? (float)classic : ::get(k); };
    menu.set = [this](const std::string& k, float v) { if (k == "classic") classic = v; else ::set(k, v); if (k == "volume") volume(); };
    menu.creatures = [] { return engineMovesOn(); };
    menu.keptPlace = [] { return exists(paths.kept); };
    menu.playing = [this] { return playing; };
    menu.goHome = [this] { goHome(); };
    menu.goBack = [this] { goBack(); };
    menu.pickGame = [this] { pick("Game file", "gba"); };
    menu.pickCreatures = [this] { pick("Explorers of Sky", "nds"); };
    menu.closed = [this] { shut = ~0u; fightShut = true; due = last = 0; };
    menu.buttons = [this] { return buttonNames(); };
    menu.foot = [this] { return padLast && !pads.empty() ? padName(KA) + "  choose     " + padName(KB) + "  back" : std::string("Enter  choose     Esc  back"); };
    menu.quit = [this] { running = false; };
    menu.most = 7;
    menu.letters = true;
    menu.more = [this](Settings& m) {
      if (m.page == "first") return;
      if (m.tab == Settings::GAME) m.action("Quit", m.quit);
      if (m.tab == Settings::PICTURE) {
        const bool f = SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN;
        m.flip("Full screen", f, [this, f] { full(!f); SDL_SyncWindow(win); }, "F11 does the same");
        m.choose("Sharpness", "picture", {"By itself", "Highest", "High", "Medium", "Low"}, "By itself: as sharp as this computer can draw smoothly");
        m.steps("Sound", "volume", 0, 1, 11, false, "How loud the game is");
      }
      if (m.tab == Settings::FILES) {
        m.action("Bring a saved game", [this] { pick("Saved game", "sav"); }, "A .sav file of 128 KB. The one that is here stays beside it");
        m.action("Show my files", [] { SDL_OpenURL(("file://" + escaped(paths.home)).c_str()); });
      }
    };
  }
  std::vector<std::array<std::string, 2>> buttonNames() const {
    const bool pad = padLast && !pads.empty();
    auto row = [&](const char* t, const std::string& k, const std::string& p) { return std::array<std::string, 2>{t, pad ? p : k}; };
    return {row("Move", "arrows or W A S D", "left stick or cross"),
            row("Talk, confirm", "Z, K or space", padName(KA)),
            row("Back, run", "X, L or shift", padName(KB)),
            row("Always run, on and off", "caps lock", "press the left stick"),
            row("Game menu, item", "enter, backspace", padName(KStart) + ", " + padName(KSel)),
            row("L and R", "Q and E", name(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) + " and " + name(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)),
            row("Battle: moves", "Z X C V, K L J I or 1 2 3 4", "the four buttons"),
            row("Battle: dodge, next Pokémon", "space, shift", name(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) + ", " + name(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER)),
            row("Battle: bag, flee", "B, R", padName(KSel) + ", " + padName(KStart)),
            row("Map, faster", "M, tab", triggerName(true) + ", " + triggerName(false)),
            row("Settings", "esc", "press the right stick")};
  }

  static std::string escaped(const std::string& s) {
    std::string o;
    char b[4];
    for (unsigned char c : s) if (isalnum(c) || strchr("/._-:", c)) o += c; else { snprintf(b, sizeof b, "%%%02X", c); o += b; }
    return o;
  }

  void goHome() {
    endFight();
    if (engineBegun() && !engineKeep(paths.kept.c_str())) { tell("This place could not be kept, perhaps the disk is full"); return; }
    engineTitle();
    menu.close();
  }
  void goBack() {
    endFight();
    const bool other = engineBegun();
    if (!engineBack(paths.kept.c_str())) { tell("The kept place could not be opened"); return; }
    if (engineState(paths.resume.c_str(), true) && !other) for (const std::string& f : {paths.kept, paths.kept + ".sav"}) SDL_RemovePath(f.c_str());
    menu.close();
  }

  // ---------- gamepads ----------
  SDL_Gamepad* pad() const { return pads.empty() ? nullptr : pads.back(); }

  std::string name(SDL_GamepadButton b) const {
    SDL_Gamepad* p = pad();
    const SDL_GamepadType t = p ? SDL_GetGamepadType(p) : SDL_GAMEPAD_TYPE_STANDARD;
    const bool sony = t == SDL_GAMEPAD_TYPE_PS3 || t == SDL_GAMEPAD_TYPE_PS4 || t == SDL_GAMEPAD_TYPE_PS5;
    const bool nin = t == SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO || t == SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR;
    switch (b) {
      case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: return sony ? "L1" : nin ? "L" : "LB";
      case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: return sony ? "R1" : nin ? "R" : "RB";
      case SDL_GAMEPAD_BUTTON_BACK: return t == SDL_GAMEPAD_TYPE_PS5 ? "Create" : sony ? "Share" : nin ? "-" : "View";
      case SDL_GAMEPAD_BUTTON_START: return sony ? "Options" : nin ? "+" : "Menu";
      default: break;
    }
    switch (p ? SDL_GetGamepadButtonLabel(p, b) : SDL_GAMEPAD_BUTTON_LABEL_UNKNOWN) {
      case SDL_GAMEPAD_BUTTON_LABEL_A: return "A";
      case SDL_GAMEPAD_BUTTON_LABEL_B: return "B";
      case SDL_GAMEPAD_BUTTON_LABEL_X: return "X";
      case SDL_GAMEPAD_BUTTON_LABEL_Y: return "Y";
      case SDL_GAMEPAD_BUTTON_LABEL_CROSS: return "✕";
      case SDL_GAMEPAD_BUTTON_LABEL_CIRCLE: return "○";
      case SDL_GAMEPAD_BUTTON_LABEL_SQUARE: return "□";
      case SDL_GAMEPAD_BUTTON_LABEL_TRIANGLE: return "△";
      default: return b == SDL_GAMEPAD_BUTTON_SOUTH ? "A" : b == SDL_GAMEPAD_BUTTON_EAST ? "B" : b == SDL_GAMEPAD_BUTTON_WEST ? "X" : "Y";
    }
  }
  std::string triggerName(bool right) const {
    const std::string s = name(right ? SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER : SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
    return s == "RB" ? "RT" : s == "LB" ? "LT" : s == "R1" ? "R2" : s == "L1" ? "L2" : s == "R" ? "ZR" : "ZL";
  }
  // "A" of the game is the button that says A (on a PlayStation pad the cross), wherever it lies, unless the player says otherwise
  static bool eastIsA(SDL_Gamepad* p) { if (on("buttons")) return get("buttons") == 2; return SDL_GetGamepadButtonLabel(p, SDL_GAMEPAD_BUTTON_EAST) == SDL_GAMEPAD_BUTTON_LABEL_A; }
  std::string padName(uint32_t k) const {
    const bool e = pad() && eastIsA(pad());
    return name(k == KA ? (e ? SDL_GAMEPAD_BUTTON_EAST : SDL_GAMEPAD_BUTTON_SOUTH) : k == KB ? (e ? SDL_GAMEPAD_BUTTON_SOUTH : SDL_GAMEPAD_BUTTON_EAST) : k == KSel ? SDL_GAMEPAD_BUTTON_BACK : SDL_GAMEPAD_BUTTON_START);
  }

  static void padStick(SDL_Gamepad* p, float& x, float& y) {
    const float a = SDL_GetGamepadAxis(p, SDL_GAMEPAD_AXIS_LEFTX) / 32767.f, b = SDL_GetGamepadAxis(p, SDL_GAMEPAD_AXIS_LEFTY) / 32767.f;
    if (a * a + b * b > .04f) { x = a; y = b; return; }
    auto B = [&](SDL_GamepadButton q) { return SDL_GetGamepadButton(p, q) ? 1.f : 0.f; };
    const float c = B(SDL_GAMEPAD_BUTTON_DPAD_RIGHT) - B(SDL_GAMEPAD_BUTTON_DPAD_LEFT), d = B(SDL_GAMEPAD_BUTTON_DPAD_DOWN) - B(SDL_GAMEPAD_BUTTON_DPAD_UP);
    if (c || d) { x = c; y = d; }
  }
  bool trigger(SDL_GamepadAxis a) const { for (auto* p : pads) if (SDL_GetGamepadAxis(p, a) > 12000) return true; return false; }

  // ---------- what is pressed ----------
  bool key(std::initializer_list<SDL_Scancode> l) { for (SDL_Scancode s : l) if (down[s]) return true; return false; }

  void stick(float& x, float& y) {
    x = (key({SDL_SCANCODE_RIGHT, SDL_SCANCODE_D}) ? 1 : 0) - (key({SDL_SCANCODE_LEFT, SDL_SCANCODE_A}) ? 1 : 0);
    y = (key({SDL_SCANCODE_DOWN, SDL_SCANCODE_S}) ? 1 : 0) - (key({SDL_SCANCODE_UP, SDL_SCANCODE_W}) ? 1 : 0);
    for (auto* p : pads) padStick(p, x, y);
  }

  uint32_t keys() {
    uint32_t k = 0;
    float x, y;
    stick(x, y);
    if (x > .5f) k |= KRight;
    if (x < -.5f) k |= KLeft;
    if (y > .5f) k |= KDown;
    if (y < -.5f) k |= KUp;
    if (key({SDL_SCANCODE_Z, SDL_SCANCODE_K, SDL_SCANCODE_SPACE})) k |= KA;
    if (key({SDL_SCANCODE_X, SDL_SCANCODE_L, SDL_SCANCODE_LSHIFT, SDL_SCANCODE_RSHIFT})) k |= KB;
    if (key({SDL_SCANCODE_RETURN, SDL_SCANCODE_KP_ENTER})) k |= KStart;
    if (key({SDL_SCANCODE_BACKSPACE})) k |= KSel;
    if (key({SDL_SCANCODE_Q})) k |= KL;
    if (key({SDL_SCANCODE_E})) k |= KR;
    for (auto* p : pads) {
      const bool e = eastIsA(p);
      auto B = [&](SDL_GamepadButton b, uint32_t v) { if (SDL_GetGamepadButton(p, b)) k |= v; };
      B(SDL_GAMEPAD_BUTTON_SOUTH, e ? KB : KA);
      B(SDL_GAMEPAD_BUTTON_EAST, e ? KA : KB);
      B(SDL_GAMEPAD_BUTTON_START, KStart);
      B(SDL_GAMEPAD_BUTTON_BACK, KSel);
      B(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, KL);
      B(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, KR);
    }
    return k;
  }

  RtInput fight() {
    RtInput q{};
    stick(q.mx, q.my);
    const float l = std::sqrt(q.mx * q.mx + q.my * q.my);
    if (l > 1) { q.mx /= l; q.my /= l; }
    // where the moves lie on the picture: 1 below, 2 right, 3 left, 4 above. K L J I lie the same way on the keyboard
    if (key({SDL_SCANCODE_1, SDL_SCANCODE_Z, SDL_SCANCODE_K})) q.move = 1;
    if (key({SDL_SCANCODE_2, SDL_SCANCODE_X, SDL_SCANCODE_L})) q.move = 2;
    if (key({SDL_SCANCODE_3, SDL_SCANCODE_C, SDL_SCANCODE_J})) q.move = 3;
    if (key({SDL_SCANCODE_4, SDL_SCANCODE_V, SDL_SCANCODE_I})) q.move = 4;
    q.dodge = key({SDL_SCANCODE_SPACE});
    q.back = key({SDL_SCANCODE_LSHIFT, SDL_SCANCODE_RSHIFT});
    q.bag = key({SDL_SCANCODE_B});
    q.run = key({SDL_SCANCODE_R});
    for (auto* p : pads) {
      auto B = [&](SDL_GamepadButton b) { return SDL_GetGamepadButton(p, b); };
      if (B(SDL_GAMEPAD_BUTTON_SOUTH)) q.move = 1;
      if (B(SDL_GAMEPAD_BUTTON_EAST)) q.move = 2;
      if (B(SDL_GAMEPAD_BUTTON_WEST)) q.move = 3;
      if (B(SDL_GAMEPAD_BUTTON_NORTH)) q.move = 4;
      q.dodge |= B(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
      q.back |= B(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
      q.bag |= B(SDL_GAMEPAD_BUTTON_BACK);
      q.run |= B(SDL_GAMEPAD_BUTTON_START);
    }
    q.dodge |= trigger(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
    q.back |= trigger(SDL_GAMEPAD_AXIS_LEFT_TRIGGER);
    // what is still held from walking or from the menu does nothing until it was let go once
    const bool any = q.move || q.dodge || q.back || q.bag || q.run;
    if (!any) fightShut = false;
    if (fightShut) { q.move = 0; q.dodge = q.back = q.bag = q.run = false; }
    if (clickFor > 0 && clickFor--) {
      if (clickFight < 4) q.move = clickFight + 1;
      q.dodge |= clickFight == 4;
      q.back |= clickFight == 5;
      q.run |= clickFight == 6;
      q.bag |= clickFight == 7;
    }
    if (engineRtPhase() == EVOLVES || engineChoosing()) {   // no moves here, only yes and no: the same keys as in the game's own questions
      const uint32_t k = fightShut ? 0 : keys();
      q.move = k & KB ? 2 : k & (KA | KStart) ? 1 : 0;
      q.dodge = q.back = q.run = false;
    }
    return q;
  }

  // ---------- where the buttons of a fight stand, in the picture's own units ----------
  void look(int w, int h, const RtInput& q) {
    const float k = std::min(w / 951.f, h / 669.f), W = w / k, H = h / k, X = W - 145, Y = H - 165, s = 58, r = 52;
    RtLook l{};
    l.k = k;
    const float at_[8][3] = {{X, Y + s, r}, {X + s, Y, r}, {X - s, Y, r}, {X, Y - s, r}, {X - 160, Y + 82, 35}, {X - 152, Y - 46, 31}, {W - 60, 34, 38}, {W - 150, 34, 38}};
    for (int i = 0; i < 8; i++) { l.bx[i] = at_[i][0] * k; l.by[i] = at_[i][1] * k; l.br[i] = at_[i][2] * k; }
    l.plateX = l.plateY = 18 * k;
    l.toastX = w / 2.f;
    l.toastY = 34 * k;
    l.fromA[0] = l.fromB[0] = X * k;
    l.fromA[1] = l.fromB[1] = (H + 60) * k;
    l.held = (q.move ? 1 << (q.move - 1) : 0) | q.dodge << 4 | q.back << 5 | q.run << 6 | q.bag << 7;
    engineRtLook(&l);
    spots = l;
    std::string n[8];
    if (on("hints")) {
      if (padLast && !pads.empty()) {
        const std::string p[8] = {name(SDL_GAMEPAD_BUTTON_SOUTH), name(SDL_GAMEPAD_BUTTON_EAST), name(SDL_GAMEPAD_BUTTON_WEST), name(SDL_GAMEPAD_BUTTON_NORTH), name(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER), name(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER), padName(KStart), padName(KSel)};
        std::copy(p, p + 8, n);
      } else {
        const std::string p[8] = {wasd ? "K" : "Z", wasd ? "L" : "X", wasd ? "J" : "C", wasd ? "I" : "V", "space", "shift", "R", "B"};
        std::copy(p, p + 8, n);
      }
    }
    if (engineRtPhase() == EVOLVES) n[1] = padLast && !pads.empty() ? padName(KB) : wasd ? "L" : "X";   // stands on "Stop"
    const char* c[8];
    for (int i = 0; i < 8; i++) c[i] = n[i].c_str();
    engineDeskHints(c);
  }

  // ---------- sound ----------
  void volume() { if (sound) SDL_SetAudioStreamGain(sound, get("volume") / 10); }
  void hear() {
    static int16_t b[8192];
    const int n = engineAudio(b, 4096);
    if (!sound || fast()) return;
    const int store = SDL_GetAudioStreamQueued(sound) / 4, want = 3000;
    if (store < 9600) SDL_PutAudioStreamData(sound, b, n * 4);
    // the speaker and the screen never agree on what a second is: up to 1.2 % faster or slower keeps them together
    SDL_SetAudioStreamFrequencyRatio(sound, 1 + std::clamp((store - want) / (float)want * .012f, -.012f, .012f));
  }
  bool fast() { return !menu.open && engineRtPhase() < 0 && (key({SDL_SCANCODE_TAB}) || trigger(SDL_GAMEPAD_AXIS_LEFT_TRIGGER)); }

  // ---------- one step of the game ----------
  void step() {
    if (engineRtPhase() >= 0) {
      RtInput q = fight();
      static bool was = false;
      const bool yes = q.move == 1 || q.dodge || key({SDL_SCANCODE_RETURN}) || (keys() & KA);
      q.go = (yes && !was) || clickGo;   // "Continue" under the list of prizes
      was = yes;
      q.back |= clickStop;
      q.dodge |= clickOn;
      q.name = clickName;
      q.pick = clickPick;
      q.no = clickNo;
      clickGo = clickStop = clickName = clickOn = clickNo = false;
      clickPick = 0;
      if (classic || !on("live")) q.bag = true;
      engineRtInput(q);
    } else fightShut = true;
    float x = 0, y = 0;
    uint32_t k = mapUp ? 0 : keys();
    if (!mapUp) stick(x, y);
    engineStick(x, y);
    shut &= k;
    k &= ~shut;
    if (engineRtPhase() >= 0) k = 0;
    if (on("run") && (engineFreeNow() || (k & ARROWS)) && engineWalking() == 2) k ^= KB;   // then the button walks instead
    engineStep(k);
    hear();
  }

  // ---------- in the settings ----------
  void menuStep() {
    uint32_t k = keys();
    if (key({SDL_SCANCODE_RETURN})) k = (k & ~KStart) | KA;
    if (key({SDL_SCANCODE_BACKSPACE})) k = (k & ~KSel) | KB;
    menu.keys(k);
  }

  // ---------- events ----------
  void toggleMenu() {
    if (!playing) return;
    if (menu.open) menu.close();
    else menu.show("");
  }
  void toggleRun() {
    if (menu.open || !playing || engineRtPhase() >= 0) return;
    set("run", !on("run"));
    tell(on("run") ? "Always running" : "Running only while the button is held");
  }
  void toggleMap() {
    float o[4];
    if (mapUp) mapUp = false;
    else if (!menu.open && on("map") && !classic && engineMapSeen(o)) { mapUp = true; mapFor = 0; }
  }

  void event(const SDL_Event& e) {
    if (e.type == chosenEvent) { const std::string p = (const char*)e.user.data1; SDL_free(e.user.data1); take(p); return; }
    switch (e.type) {
      case SDL_EVENT_QUIT: running = false; break;
      case SDL_EVENT_DROP_FILE: take(e.drop.data); break;
      case SDL_EVENT_WINDOW_FOCUS_LOST: if (!test) { focused = false; down.clear(); if (playing && engineRtPhase() < 0) engineState(paths.resume.c_str(), true); if (sound) SDL_PauseAudioStreamDevice(sound); } break;
      case SDL_EVENT_WINDOW_FOCUS_GAINED: focused = true; due = last = 0; if (sound) SDL_ResumeAudioStreamDevice(sound); break;
      case SDL_EVENT_WINDOW_RESIZED: if (!(SDL_GetWindowFlags(win) & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED))) { settings["width"] = e.window.data1; settings["height"] = e.window.data2; } break;
      case SDL_EVENT_WINDOW_ENTER_FULLSCREEN: case SDL_EVENT_WINDOW_LEAVE_FULLSCREEN: set("full", e.type == SDL_EVENT_WINDOW_ENTER_FULLSCREEN); if (menu.open) menu.build(); break;
      case SDL_EVENT_GAMEPAD_ADDED: if (SDL_Gamepad* p = SDL_OpenGamepad(e.gdevice.which)) { pads.push_back(p); padLast = true; const char* n = SDL_GetGamepadName(p); tell(std::string("Controller: ") + (n ? n : "connected")); if (menu.open) menu.build(); } break;
      case SDL_EVENT_GAMEPAD_REMOVED:
        for (size_t i = 0; i < pads.size(); i++) if (SDL_GetGamepadID(pads[i]) == e.gdevice.which) { SDL_CloseGamepad(pads[i]); pads.erase(pads.begin() + i); if (playing && !menu.open) toggleMenu(); if (menu.open) menu.build(); break; }
        break;
      case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        padLast = true;
        SDL_HideCursor();
        if (e.gbutton.button == SDL_GAMEPAD_BUTTON_LEFT_STICK) toggleRun();
        if (e.gbutton.button == SDL_GAMEPAD_BUTTON_RIGHT_STICK || e.gbutton.button == SDL_GAMEPAD_BUTTON_GUIDE) toggleMenu();
        if (mapUp && (e.gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH || e.gbutton.button == SDL_GAMEPAD_BUTTON_EAST)) { mapUp = false; shut = ~0u; }
        break;
      case SDL_EVENT_KEY_UP: down[e.key.scancode] = false; break;
      case SDL_EVENT_KEY_DOWN: pressed(e.key); break;
      case SDL_EVENT_MOUSE_MOTION: { const float d = SDL_GetWindowPixelDensity(win); mouseX = e.motion.x * d; mouseY = e.motion.y * d; mouseMoved = true; SDL_ShowCursor(); if (playing && !menu.open) engineTouch(1, mouseX, mouseY); break; }
      case SDL_EVENT_MOUSE_BUTTON_DOWN:
        if (e.button.button == SDL_BUTTON_LEFT) click();
        else if (e.button.button == SDL_BUTTON_RIGHT) { if (menu.open) { if (menu.back) { auto f = menu.back; f(); } } else if (playing) engineTouchBack(); }   // one step back, everywhere
        break;
      case SDL_EVENT_MOUSE_BUTTON_UP: if (e.button.button == SDL_BUTTON_LEFT && playing) engineTouch(2, mouseX, mouseY); break;
      case SDL_EVENT_MOUSE_WHEEL: if (playing && !menu.open) engineWheel(e.wheel.y, mouseX, mouseY); break;
      default: break;
    }
  }

  void pressed(const SDL_KeyboardEvent& k) {
    if (k.repeat) return;
    const SDL_Scancode s = k.scancode;
    if (k.mod & SDL_KMOD_GUI) { if (s == SDL_SCANCODE_F) full(!(SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN)); return; }   // Cmd+Q and the like belong to the system
    padLast = false;
    for (SDL_Scancode q : {SDL_SCANCODE_W, SDL_SCANCODE_A, SDL_SCANCODE_S, SDL_SCANCODE_D}) if (s == q) wasd = true;
    for (SDL_Scancode q : {SDL_SCANCODE_UP, SDL_SCANCODE_LEFT, SDL_SCANCODE_DOWN, SDL_SCANCODE_RIGHT}) if (s == q) wasd = false;
    if (s == SDL_SCANCODE_F11 || (s == SDL_SCANCODE_RETURN && (k.mod & SDL_KMOD_ALT))) { full(!(SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN)); return; }
    if (s == SDL_SCANCODE_ESCAPE) { if (mapUp) mapUp = false; else if (playing && !menu.open && engineHandOn()) engineTouchBack(); else if (menu.open) { if (menu.back) { auto f = menu.back; f(); } } else toggleMenu(); return; }
    if (s == SDL_SCANCODE_CAPSLOCK) { toggleRun(); return; }
    if (s == SDL_SCANCODE_M && !menu.open) { toggleMap(); return; }
    if (mapUp && (s == SDL_SCANCODE_Z || s == SDL_SCANCODE_X || s == SDL_SCANCODE_SPACE || s == SDL_SCANCODE_RETURN)) { mapUp = false; shut = ~0u; }
    if (!menu.open && playing && s == SDL_SCANCODE_MINUS) set("zoom", std::min(1.6f, get("zoom") + .1f));
    if (!menu.open && playing && s == SDL_SCANCODE_EQUALS) set("zoom", std::max(.6f, get("zoom") - .1f));
    down[s] = true;
  }

  void click() {
    if (menu.open) { menu.tap(mouseX, mouseY); return; }
    float o[4];
    if (mapUp || (playing && engineMapSeen(o) == 1 && mouseX >= o[0] && mouseX < o[0] + o[2] && mouseY >= o[1] && mouseY < o[1] + o[3])) { toggleMap(); return; }
    if (!playing) return;
    if (engineHealing() || engineStarting()) { engineHealSkip(); engineStarterSkip(); return; }   // a click shortens these two
    int dw = 1, dh = 1;
    SDL_GetWindowSizeInPixels(win, &dw, &dh);
    RtPadInfo i;
    engineRtPad(i);
    if (i.phase < 0) { if (backThere && mouseX < 104 * unit() && mouseY < 54 * unit()) engineTouchBack(); else engineTouch(0, mouseX, mouseY); return; }   // the game's own windows
    if (i.phase == 1 && !i.choosing) {   // in the middle of a fight: the drawn buttons, moves and small ones are diamonds, bag and flee wide
      for (int b = 0; b < 8; b++) {
        const float x = std::fabs(mouseX - spots.bx[b]), y = std::fabs(mouseY - spots.by[b]), r = spots.br[b];
        if (b < 6 ? x + y <= r * 1.1f : x <= r && y <= r * .6f) { clickFight = b; clickFor = 4; }
      }
      return;
    }
    if (i.phase != 2 && i.phase != EVOLVES && !i.choosing) return;
    auto in = [&](const float* g) { return g[2] > 0 && mouseX >= g[0] * dw && mouseX < g[2] * dw && mouseY >= g[1] * dh && mouseY < g[3] * dh; };
    if (i.choosing) {
      for (int c = 0; c < i.cards; c++) if (in(i.card[c])) clickPick = c + 1;
      clickNo = in(i.cardBack);
    }
    else if (in(i.stop)) clickStop = true;
    else if (in(i.name)) clickName = true;
    else if (in(i.go)) clickGo = true;
    else clickOn = true;   // anywhere else shows all of a list at once
  }
  bool clickGo = false, clickStop = false, clickName = false, clickOn = false, clickNo = false;
  int clickPick = 0;
  RtLook spots{};                     // where the buttons of the fight were drawn last
  int clickFight = -1, clickFor = 0;  // the one that was clicked, held for a few pictures like a key
  bool backThere = false;   // the button "Back" is on the screen
  float unit() const { int w = 0, h = 0; SDL_GetWindowSizeInPixels(win, &w, &h); return std::max(.6f, h / 669.f); }

  // ---------- picture ----------
  void useStep(int n) {
    const int own = (int)get("picture");
    n = own ? own - 1 : std::clamp(n, 0, STEPS - 1);
    if (!own && n != (int)get("step")) set("step", n);
    at_ = n;
    engineQuality(STEP[n].quality);
    secs = bad = quick = 0;
  }
  int at_ = 1;

  // once a second: did pictures come late, or was the drawing chip still busy when the next one began?
  void judge(double t) {
    char b[120];
    int w, h;
    SDL_GetWindowSizeInPixels(win, &w, &h);
    snprintf(b, sizeof b, "%.0f fps   late %d   busy %d%%   %d x %d   step %d", shown / (t - second), late, ticks ? busy * 100 / ticks : 0, w, h, at_ + 1);
    speedLine = b;
    const bool slow = late >= 3 || busy * 4 > ticks;
    secs++;
    if (!on("picture") && !fast() && secs > 1) {
      bad = slow ? bad + 1 : 0;
      quick = late == 0 && busy == 0 ? quick + 1 : 0;
      if (bad >= 2 && at_ < STEPS - 1) { if (t - wentUp < 30) holdUp = std::min(900., holdUp * 2); wentDown = t; useStep(at_ + 1); }
      else if (quick >= 20 && at_ > 1 && t - wentDown > holdUp) { wentUp = t; useStep(at_ - 1); }   // the finest step only by the player's own choice
    }
    if (getenv("HD_DESK_SHOW")) printf("second: %d pictures, %d late, look %d, focus %d, full %d of %d wide, sound waiting %d ms, volume %d\n", shown, late, at_, focused, on("full"), pixels(), sound ? SDL_GetAudioStreamQueued(sound) / 192 : -1, (int)get("volume"));
    shown = late = busy = ticks = 0;
    second = t;
  }

  // Waits for the next picture and says how many steps of the game belong to it.
  // A screen of 60 decides the time itself: one step for each picture, never none and two in turn. Any other screen goes by the clock.
  int pace() {
    if (test) return 1;
    const SDL_DisplayMode* m = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(win));
    const float hz = m ? m->refresh_rate : 60;
    const bool even = hz > 58.5f && hz < 61.5f;
    const double one = 1 / (even ? (double)hz : 60.);
    double t = clock();
    if (!last) { last = due = t; return 1; }
    if (even) {
      if (t - last < one * .8) { SDL_DelayPrecise((Uint64)((one * .8 - (t - last)) * 1e9)); t = clock(); }   // a hidden window does not wait for the screen
      const int n = std::clamp((int)std::lround((t - last) / one), 1, 4);
      late += n > 1;
      last = t;
      return n;
    }
    due += one;
    if (t < due) { SDL_DelayPrecise((Uint64)((due - t) * 1e9)); t = clock(); }
    int n = 1;
    while (t - due > one && n < 4) { due += one; n++; }
    if (t - due > one) due = t;
    late += n > 1;
    return n;
  }

  void draw() {
    int w, h;
    SDL_GetWindowSizeInPixels(win, &w, &h);
    if (w < 16 || h < 16) return;
    if (playing) {
      if (fence) {
        ticks++;
        if (glClientWaitSync(fence, 0, 0) == GL_TIMEOUT_EXPIRED) busy++;
        glDeleteSync(fence);
        fence = nullptr;
      }
      const float q = std::max(.6f, h / 669.f);
      const MapBox b{w - 14 * q, 14 * q, 168, 132, q, 24 * q, 14 * q, w - 24 * q, h - 20 * q};
      engineMap(classic || !on("map") ? nullptr : &b, mapUp);
      float o[4];
      if (mapUp && ++mapFor > 20 && engineMapSeen(o) != 2) mapUp = false;   // somebody talks or a fight begins
      // never more dots inside than about six million, or a very large screen would cost more than it shows
      const float most = std::sqrt(6e6f / ((float)w * h));
      const EngineView v{w, h, 0, 0, (float)w, (float)h, std::min(std::max(.45f, most), STEP[at_].scale)};
      engineRender(0, v, (int)get("time"), get("zoom"), classic);
    }
    if (menu.open) {
      if (mouseMoved) menu.over(mouseX, mouseY);
      mouseMoved = false;
      DeskPanel p = menu.panel();
      p.solid = !playing;
      engineDeskDraw(0, w, h, p);
    }
    // a mouse has no button "B": while a window of the game is open there is one to click
    backThere = playing && !menu.open && !engineHandOn() && !padLast && SDL_CursorVisible() && engineRtPhase() < 0 && engineTouchCanBack();
    if (backThere) engineDeskBack(0, w, h, 14 * unit(), 14 * unit(), unit());
    if (sayT > 0) { if (!menu.open || !playing) engineDeskLine(0, w, h, say.c_str(), std::min(1.f, sayT * 2), true, 0, engineTouchKind() ? h * .8f : 0); sayT -= 1 / 60.f; }
    else if (on("speed") && playing && !speedLine.empty()) engineDeskLine(0, w, h, speedLine.c_str(), 1);
    if (playing) fence = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
  }

  void rumble() {
    RtPadInfo i;
    engineRtPad(i);
    if (i.buzz && padLast && pad()) SDL_RumbleGamepad(pad(), i.buzz > 1 ? 0x9000 : 0x3000, i.buzz > 1 ? 0x6000 : 0x3000, i.buzz > 1 ? 160 : 70);
  }

  void tick() {
    const int n = pace() * (playing && fast() ? 4 : 1);
    if (menu.open) menuStep();
    if (playing) {
      if (!menu.open) {
        // the right trigger opens the map while walking
        static bool was = false;
        const bool t = trigger(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
        if (t && !was && engineRtPhase() < 0) toggleMap();
        was = t;
        const bool fighting = engineRtPhase() >= 0;
        engineRealtime(on("live") && !classic, false);
        engineRtSelf(on("self"));
        engineHeal(!classic);
        engineStarter(!classic);
        engineDoorways(!classic);
        engineFree(!classic && on("free"));
        if (!fighting) engineLook(on("look"));
        engineWild(!classic && on("roam"), !classic && on("mate"));
        const int own = (int)get("picture");
        if (own && at_ != own - 1) useStep(own - 1);
        engineHand(classic ? 0 : 1);
        for (int i = 0; i < n; i++) step();
        if (engineHandSettings()) toggleMenu();
        rumble();
      }
      int w, h;
      SDL_GetWindowSizeInPixels(win, &w, &h);
      look(w, h, engineRtPhase() >= 0 && !menu.open ? fight() : RtInput{});
    }
    draw();
    frame++;
    shown++;
    const double t = clock();
    if (!second) second = t;
    if (t - second >= 1) {
      judge(t);
      static int kept = 0;
      if (playing && !menu.open && ++kept % 60 == 0 && engineRtPhase() < 0) engineState(paths.resume.c_str(), true);
    }
  }
};
Uint32 Desk::chosenEvent = 0;

// ---------- tests: HD_DESK="frame:+key,frame:-key,frame:shot=path,frame:drop=path,frame:pad=2,frame:quit" ----------
// Keys by their SDL names; pad+N and pad-N press the buttons of a pretended controller, "pad=TYPE" connects it.
struct Script {
  struct Do { int at; std::string what; };
  std::vector<Do> list;
  size_t next = 0;
  SDL_Joystick* joy = nullptr;
  explicit Script(const char* s) {
    std::string r = s ? s : "";
    for (size_t p = 0; p < r.size();) {
      const size_t q = std::min(r.find(',', p), r.size()), c = r.find(':', p);
      if (c < q) list.push_back({atoi(r.c_str() + p), r.substr(c + 1, q - c - 1)});
      p = q + 1;
    }
  }
  static void shot(const std::string& path, SDL_Window* win) {
    int w, h;
    SDL_GetWindowSizeInPixels(win, &w, &h);
    SDL_Surface* s = SDL_CreateSurface(w, h, SDL_PIXELFORMAT_BGRA32);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, w, h, GL_BGRA, GL_UNSIGNED_BYTE, s->pixels);
    SDL_FlipSurface(s, SDL_FLIP_VERTICAL);
    SDL_Surface* o = SDL_ConvertSurface(s, SDL_PIXELFORMAT_BGR24);
    SDL_SaveBMP(o, path.c_str());
    SDL_DestroySurface(s);
    SDL_DestroySurface(o);
  }
  void run(Desk& d) {
    for (; next < list.size() && list[next].at <= d.frame; next++) {
      const std::string& w = list[next].what;
      SDL_Event e{};
      if (w == "quit") d.running = false;
      else if (w.rfind("shot=", 0) == 0) { shot(w.substr(5), d.win); printf("frame %d: picture, page %s, menu %d, phase %d\n", d.frame, (d.menu.page + "/" + std::to_string(d.menu.tab)).c_str(), d.menu.open, engineRtPhase()); }
      else if (w.rfind("drop=", 0) == 0) d.take(w.substr(5));
      else if (w.rfind("click=", 0) == 0) {   // click=x;y in hundredths of the picture
        int x = 0, y = 0, W, H;
        sscanf(w.c_str() + 6, "%d;%d", &x, &y);
        SDL_GetWindowSizeInPixels(d.win, &W, &H);
        d.mouseX = x * W / 100.f;
        d.mouseY = y * H / 100.f;
        d.click();
        if (d.playing) engineTouch(2, d.mouseX, d.mouseY);
      }
      else if (w.rfind("wheel=", 0) == 0) { int x = 0, y = 0, u = 0, W, H; sscanf(w.c_str() + 6, "%d;%d;%d", &x, &y, &u); SDL_GetWindowSizeInPixels(d.win, &W, &H); d.mouseX = x * W / 100.f; d.mouseY = y * H / 100.f; e.type = SDL_EVENT_MOUSE_WHEEL; e.wheel.y = u; SDL_PushEvent(&e); }   // wheel=x;y;steps
      else if (w.rfind("press=", 0) == 0 || w.rfind("drag=", 0) == 0) {   // press=x;y, some drag=x;y, release: something is dragged with the mouse
        const bool first = w[0] == 'p';
        int x = 0, y = 0, W, H;
        sscanf(w.c_str() + (first ? 6 : 5), "%d;%d", &x, &y);
        SDL_GetWindowSizeInPixels(d.win, &W, &H);
        d.mouseX = x * W / 100.f;
        d.mouseY = y * H / 100.f;
        if (first) d.click(); else engineTouch(1, d.mouseX, d.mouseY);
      }
      else if (w == "release") engineTouch(2, d.mouseX, d.mouseY);
      else if (w == "right") { e.type = SDL_EVENT_MOUSE_BUTTON_DOWN; e.button.button = SDL_BUTTON_RIGHT; SDL_PushEvent(&e); }
      else if (w.rfind("duel=", 0) == 0) { const size_t c = w.find('/'); std::string a = w.substr(5, c - 5), b = w.substr(c + 1); for (auto* s : {&a, &b}) for (char& q : *s) if (q == ';') q = ','; engineDuel(a.c_str(), b.c_str()); }
      else if (w.rfind("pad=", 0) == 0) {
        SDL_VirtualJoystickDesc v;
        SDL_INIT_INTERFACE(&v);
        v.type = SDL_JOYSTICK_TYPE_GAMEPAD;
        v.naxes = SDL_GAMEPAD_AXIS_COUNT;
        v.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
        const int t = atoi(w.c_str() + 4);   // 1 Xbox, 2 PlayStation, 3 Nintendo
        v.vendor_id = t == 2 ? 0x054c : t == 3 ? 0x057e : 0x045e;
        v.product_id = t == 2 ? 0x0ce6 : t == 3 ? 0x2009 : 0x0b12;
        v.name = "Test controller";
        joy = SDL_OpenJoystick(SDL_AttachVirtualJoystick(&v));
        for (int a : {SDL_GAMEPAD_AXIS_LEFT_TRIGGER, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER}) SDL_SetJoystickVirtualAxis(joy, a, -32768);   // at rest: the middle would be half pressed
      } else if (w.rfind("pad+", 0) == 0 || w.rfind("pad-", 0) == 0) SDL_SetJoystickVirtualButton(joy, atoi(w.c_str() + 4), w[3] == '+');
      else if (w.rfind("axis", 0) == 0) { int a = 0, x = 0; sscanf(w.c_str(), "axis%d=%d", &a, &x); SDL_SetJoystickVirtualAxis(joy, a, (Sint16)x); }
      else if (w[0] == '+' || w[0] == '-') {
        e.type = w[0] == '+' ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
        e.key.scancode = SDL_GetScancodeFromName(w.c_str() + 1);
        e.key.down = w[0] == '+';
        SDL_PushEvent(&e);
      }
    }
  }
};
}  // namespace

// What stops the program is said in a box; a test has nobody to press its button and only writes it down.
static void wrong(const char* what) {
  printf("cannot go on: %s\n", what);
  if (!getenv("HD_DESK")) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, NAME, what, nullptr);
}

int deskMain(const DeskStart& s) {
  Desk d;
  d.test = getenv("HD_DESK") && !getenv("HD_DESK_SHOW");   // HD_DESK_SHOW: the same script in a real window, at the screen's own pace
  d.assets = s.assets;
  paths.home = s.home;
  auto in = [&](const char* n) { return s.home + n; };
  paths = {s.home, s.game.empty() ? in("game.gba") : s.game, s.save.empty() ? in("game.sav") : s.save, s.pack.empty() ? in("creatures.pack") : s.pack, in("resume.state"), in("kept.state"), in("settings.txt")};
  SDL_CreateDirectory(paths.home.c_str());
  loadSettings();

  SDL_SetAppMetadata(NAME, nullptr, "io.github.avivlevi.lanternbox");
  SDL_SetHint(SDL_HINT_VIDEO_MAC_FULLSCREEN_SPACES, "0");   // at once, over the desktop; the Mac's own way moves to another space and sometimes silently does not happen
  if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD)) { wrong(SDL_GetError()); return 1; }
  if (getenv("HD_DESK")) SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");   // the hidden test window never has the focus
  Desk::chosenEvent = SDL_RegisterEvents(1);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
  SDL_WindowFlags f = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
  if (d.test) f |= SDL_WINDOW_HIDDEN;
  else if (on("full")) f |= SDL_WINDOW_FULLSCREEN;
  d.win = SDL_CreateWindow(NAME, s.w ? s.w : (int)get("width"), s.h ? s.h : (int)get("height"), f);
  d.gl = d.win ? SDL_GL_CreateContext(d.win) : nullptr;
  if (!d.gl) { wrong("This computer cannot draw the game: OpenGL 4.1 is needed."); return 1; }
#if !defined(__APPLE__)
  std::string gone;
  if (!glLoad(gone)) { wrong(("The graphics driver of this computer is too old, or missing. Not there:" + gone).c_str()); return 1; }
#endif
  SDL_SetWindowMinimumSize(d.win, 640, 420);
  SDL_GL_SetSwapInterval(d.test ? 0 : 1);
  engineDeskGL(s.assets.c_str());
  if (!s.mute && !d.test) {
    const SDL_AudioSpec sp{SDL_AUDIO_S16, 2, 48000};
    d.sound = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &sp, nullptr, nullptr);
    d.volume();
    if (d.sound) SDL_ResumeAudioStreamDevice(d.sound);
  }
  d.setUp();
  if (exists(paths.game)) d.start();
  else d.menu.show("first");

  Script script(getenv("HD_DESK"));
  while (d.running) {
    SDL_Event e;
    if (!d.focused && !d.test && !getenv("HD_DESK_SHOW")) { if (SDL_WaitEventTimeout(&e, 250)) d.event(e); while (SDL_PollEvent(&e)) d.event(e); if (!d.focused) continue; }
    script.run(d);
    while (SDL_PollEvent(&e)) d.event(e);
    if (!d.running) break;
    d.tick();
    script.run(d);
    SDL_GL_SwapWindow(d.win);
  }
  d.stop();
  set("full", on("full"));
  engineQuiet();
  if (getenv("HD_DESK")) printf("closing\n");
  SDL_Quit();
  if (getenv("HD_DESK")) printf("closed\n");
  return 0;
}
