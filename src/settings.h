// The program's own settings, one and the same on the phone and on the computer: what is in them, and how one moves about.
// Fingers, mouse, controller and keyboard all work everywhere. How it looks: deskui.h. Where the values are kept and what
// only one system has (files, full screen): the program around it fills in the functions at the top.
#pragma once
#include <algorithm>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
#include "engine.h"

struct Settings {
  // ---- filled in by the program ----
  std::function<float(const std::string&)> get;
  std::function<void(const std::string&, float)> set;
  std::function<bool()> creatures = [] { return false; }, keptPlace = [] { return false; }, playing = [] { return true; };
  std::function<void()> goHome, goBack, pickGame, pickCreatures, quit, closed;
  std::function<void(Settings&)> more = [](Settings&) {};              // adds rows to the open tab
  std::function<std::vector<std::array<std::string, 2>>()> buttons;    // what each button does, for the page about it
  std::function<std::string()> foot = [] { return std::string(); };    // the buttons of the controller or the keys, if one is used

  struct Item {
    DeskRow row;
    std::string help;
    std::function<void()> press;
    std::function<void(int)> turn;
  };
  enum Tab { GAME, CONTROLS, BATTLES, WORLD, PICTURE, FILES, TABS };

  bool open = false;
  std::string page;          // empty: the tabs; else a page of its own: home, buttons, first, creatures, tell
  int tab = GAME, at = 0;
  std::string title, note;
  std::vector<Item> items;
  std::function<void()> back;
  float in = 0;
  bool letters = false;      // the program knows what is written on the controller
  int most = 5;              // the panel keeps room for that many rows, so that it does not jump from tab to tab

  // ---- rows ----
  bool on(const std::string& k) const { return get(k) != 0; }
  void action(const std::string& t, std::function<void()> f, const std::string& help = "", const std::string& v = "") {
    Item i;
    i.row.text = t;
    i.row.value = v;
    i.press = f;
    i.help = help;
    items.push_back(i);
  }
  void flip(const std::string& t, const std::string& k, const std::string& help) { flip(t, on(k), [this, k] { set(k, !on(k)); }, help); }
  void flip(const std::string& t, bool is, std::function<void()> f, const std::string& help) {
    Item i;
    i.row.text = t;
    i.row.kind = DeskRow::SWITCH;
    i.row.on = is;
    i.row.value = is ? "On" : "Off";
    i.press = [this, f] { f(); build(); };
    i.turn = [this, f, is](int d) { if ((d > 0) != is) { f(); build(); } };   // to the right is on
    i.help = help;
    items.push_back(i);
  }
  void choose(const std::string& t, const std::string& k, const std::vector<std::string>& names, const std::string& help, std::vector<int> values = {}) {
    if (values.empty()) for (size_t i = 0; i < names.size(); i++) values.push_back((int)i);
    const int n = (int)names.size(), v = (int)get(k);
    int now = 0;
    for (int i = 0; i < n; i++) if (values[i] == v) now = i;
    Item i;
    i.row.text = t;
    i.row.kind = DeskRow::CHOICE;
    i.row.value = names[now];
    i.turn = [this, k, values, now, n](int d) { set(k, values[(now + d + n) % n]); build(); };
    i.press = [t = i.turn] { t(1); };
    i.help = help;
    items.push_back(i);
  }
  void steps(const std::string& t, const std::string& k, float lo, float one, int n, bool other, const std::string& help) {   // other: more to the right means a smaller number
    const int now = std::clamp((int)std::lround((get(k) - lo) / one), 0, n - 1);
    Item i;
    i.row.text = t;
    i.row.kind = DeskRow::STEPS;
    i.row.steps = n;
    i.row.step = (other ? n - 1 - now : now) + 1;
    i.turn = [this, k, lo, one, n, now, other](int d) { set(k, lo + one * std::clamp(now + (other ? -d : d), 0, n - 1)); build(); };
    i.press = [this, i_ = i.turn, now, n, other] { if ((other ? now : n - 1 - now) > 0) i_(1); };
    i.help = help;
    items.push_back(i);
  }
  void plain(const std::string& t, const std::string& v) {
    Item i;
    i.row = {t, v, DeskRow::PLAIN};
    items.push_back(i);
  }

  // ---- what is where ----
  void build() {
    items.clear();
    note = "";
    title = "Settings";
    back = [this] { show("", tab); };
    if (page == "home") {
      title = "Main screen";
      note = keptPlace() ? "This place is kept: \"Back to where I was\" in the settings. It takes the place of the one kept before." : "This place is kept: \"Back to where I was\" in the settings.";
      action("Stay here", [this] { close(); });
      action("Go to the main screen", [this] { close(); goHome(); });
    } else if (page == "first") {
      title = "Lanternbox";
      note = told.empty() ? "Choose your own FireRed file once. It stays here, on this device. No game is included." : told;
      back = nullptr;
      action("Choose game file", [this] { pickGame(); });
      action("What each button does", [this] { show("buttons"); });
      if (quit) action("Quit", quit);
    } else if (page == "buttons") {
      title = "What each button does";
      for (auto& q : buttons()) plain(q[0], q[1]);
      if (!playing()) back = [this] { show("first"); };
      action("Back", back);
    } else if (page == "creatures") {
      title = "Walking Pokémon";
      note = told.empty() ? "With your own Explorers of Sky file (.nds) every Pokémon walks and fights with its own movements. Without it they stay still drawings. You only have to do this once." : told;
      back = [this] { close(); };
      action("Choose file", [this] { pickCreatures(); });
      action("Not now", [this] { close(); });
    } else if (page == "tell") {
      title = toldTitle;
      note = told;
      back = [this] { close(); };
      action("OK", [this] { close(); });
    } else {
      back = [this] { close(); };
      tabs();
      more(*this);
    }
    at = std::clamp(at, items.empty() || !page.empty() ? 0 : -1, std::max(0, (int)items.size() - 1));
    if (at >= 0) while (at < (int)items.size() - 1 && !items[at].press) at++;
  }
  void tabs() {
    switch (tab) {
      case GAME:
        action("Back to game", [this] { close(); });
        action("Main screen", [this] { show("home", tab); }, "Continue or a new game. This place is kept for you");
        if (keptPlace()) action("Back to where I was", [this] { close(); goBack(); }, "The place that was kept when you went to the main screen");
        break;
      case CONTROLS:
        if (letters) choose("Controller", "buttons", {"By its letters", "A below, B right", "A right, B below"}, "Which button says yes (A) and which goes back (B)");
        else choose("Controller", "buttons", {"A below, B right", "A right, B below"}, "Which button says yes (A) and which goes back (B)", {1, 2});
        choose("Run", "run", {"Hold the button", "Always"}, "Always: B walks instead. The left stick, pressed, changes it");
        flip("Walk in every direction", "free", "Off: up, down, left and right only, as in the original");
        action("What each button does", [this] { show("buttons", tab); });
        break;
      case BATTLES:
        flip("Real-time battles", "live", "Off: the original battles, by turns");
        choose("You move", "self", {"The trainer", "Your Pokémon"}, "From the next battle on");
        flip("Names of buttons", "hints", "On the attacks, while a controller or a keyboard is used");
        break;
      case WORLD:
        choose("Time of day", "time", {"Time passes", "Morning", "Day", "Evening", "Night"}, "When time passes, a day lasts 24 minutes of play", {3, 4, 0, 1, 2});
        flip("Wild Pokémon in the grass", "roam", "You see them before you meet them");
        flip("Pokémon walks with you", "mate", "The first of your team");
        flip("Small map", "map", "In the corner. Tap it to see the whole area");
        break;
      case PICTURE:
        steps("Closeness", "zoom", .6f, .1f, 11, true, "How near the camera is");
        flip("New look", "look", "Light, water, houses and detail");
        flip("Original picture", "classic", "The game exactly as it was");
        flip("Show speed", "speed", "Pictures per second");
        break;
      case FILES:
        action("Walking Pokémon", [this] { pickCreatures(); }, "From your own Explorers of Sky file (.nds)", creatures() ? "On" : "Choose file");
        action("Another game file", [this] { pickGame(); }, "Begins with that file. FireRed in English, version 1.0");
        break;
    }
  }

  // ---- opening and closing ----
  std::string told, toldTitle;
  void show(const std::string& p, int t = -1, const std::string& what = "", const std::string& head = "") {
    const bool same = open && p == page && (t < 0 || t == tab);
    const int was = tab;
    if (!open) { in = 0; held = ~0u; }   // what is still pressed from the game does nothing here
    if (t >= 0) tab = t;
    told = what;
    toldTitle = head;
    if (!same) at = 0;
    if (p.empty() && page == "buttons" && was == tab) at = 3;   // back on the row one came from
    if (p.empty() && page == "home") at = 1;
    page = p;
    open = true;
    build();
  }
  void close() {
    if (page == "first") return;
    open = false;
    page = "";
    if (closed) closed();
  }
  void go(int d) { tab = (tab + d + TABS) % TABS; const bool bar = at < 0; build(); at = bar ? -1 : 0; if (at >= 0) build(); }

  // ---- buttons: the game's own (A 1, B 2, start 8, right 16, left 32, up 64, down 128, R 256, L 512), once for every picture ----
  uint32_t held = 0;
  int since = 0;
  void keys(uint32_t k) {
    const uint32_t fresh = k & ~held, ARROWS = 240;
    uint32_t act = fresh;
    if (k != held) since = 0;
    else if (k & ARROWS && ++since > 22 && since % 5 == 0) act |= k & ARROWS;
    held = k;
    const int n = (int)items.size();
    const bool bar = page.empty();
    if (act & 64) { int a = at; do a--; while (a >= 0 && !items[a].press); if (a >= 0 || bar) at = a; else step(-1); }
    if (act & 128) { if (at + 1 < n) { int a = at; do a++; while (a < n && !items[a].press); if (a < n) at = a; } else if (bar) at = -1; else step(1); }
    if (act & (32 | 16)) { const int d = act & 16 ? 1 : -1; if (at < 0) go(d); else if (items[at].turn) { auto f = items[at].turn; f(d); } }
    if (bar && fresh & (256 | 512)) go(fresh & 256 ? 1 : -1);
    if (fresh & 1) { if (at < 0) at = 0; else if (items[at].press) { auto f = items[at].press; f(); } }
    else if (fresh & 2) { auto f = back; if (f) f(); }
    else if (fresh & 8) close();
  }
  void step(int d) { const int n = (int)items.size(); for (int i = 0, a = at; i < n; i++) { a = (a + d + n) % n; if (items[a].press) { at = a; break; } } }

  // ---- a finger or the mouse, in pixels ----
  void tap(float x, float y) {
    const DeskHit h = engineDeskAt(x, y);
    if (h.tab >= 0) { tab = h.tab; at = 0; build(); return; }
    if (h.row >= 0 && h.row < (int)items.size()) {
      at = h.row;
      auto t = items[at].turn;
      auto p = items[at].press;
      if (h.side && t) t(h.side); else if (p) p();
      return;
    }
    if (h.close) { auto f = back; if (f) f(); }
  }
  void over(float x, float y) { const DeskHit h = engineDeskAt(x, y); if (h.row >= 0 && h.row < (int)items.size() && items[h.row].press) at = h.row; }   // the mouse passes

  DeskPanel panel() {
    if (in < 1) in = std::min(1.f, in + 1 / 11.f);
    DeskPanel p;
    p.title = title;
    p.note = note;
    p.at = at;
    p.foot = foot();
    p.in = page == "first" ? 1 : in;
    for (auto& i : items) p.rows.push_back(i.row);
    if (page.empty()) {
      p.tabs = {{"Game", DESK_HOME}, {"Controls", DESK_PAD}, {"Battles", DESK_FIGHT}, {"World", DESK_WORLD}, {"Picture", DESK_PICTURE}, {"Files", DESK_FILES}};
      p.tab = tab;
      p.most = most;
      if (at >= 0 && at < (int)items.size()) p.help = items[at].help;
    }
    return p;
  }
};
