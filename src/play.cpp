// The program for systems other than the Mac: only the game with its menu (desk.cpp). On the Mac main.cpp does the same and has the tests and films besides.
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "desk.h"
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
int main(int argc, char** argv) {
  DeskStart d{};
  const char* base = SDL_GetBasePath();
  d.assets = std::string(base ? base : "") + "assets";
  for (int i = 1; i < argc; i++) {
    const std::string a = argv[i];
    if (a == "--mute") d.mute = true;
    else if (a == "--home" && i + 1 < argc) { d.home = argv[++i]; if (!d.home.empty() && d.home.back() != '/' && d.home.back() != '\\') d.home += '/'; }
    else if (a == "--size" && i + 1 < argc) sscanf(argv[++i], "%dx%d", &d.w, &d.h);
  }
  if (d.home.empty()) { char* p = SDL_GetPrefPath("", "Lanternbox"); d.home = p ? p : ""; SDL_free(p); }
  if (getenv("HD_DESK")) { if (!freopen((d.home + "log.txt").c_str(), "w", stdout)) return 2; setvbuf(stdout, nullptr, _IONBF, 0); }   // a test: a program with a window has no console
  const int r = deskMain(d);
#ifdef _WIN32   // Everything is saved and closed here. The threads that still wait for work can hold up the usual way out (seen once: the program stayed in memory without a window).
  fflush(nullptr);
  TerminateProcess(GetCurrentProcess(), (UINT)r);
#endif
  return r;
}
