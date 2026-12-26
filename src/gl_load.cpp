#include "os.h"
#if !defined(__APPLE__)
#include <SDL3/SDL.h>
#ifdef _WIN32
#include <windows.h>
bool putInPlace(const char* from, const char* to) { return MoveFileExA(from, to, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH); }
#endif
#define F(n, t) t lb_##n;
LB_GL(F)
#undef F
bool glLoad(std::string& missing) {
#define F(n, t) if (!(lb_##n = (t)SDL_GL_GetProcAddress(#n))) missing += " " #n;
  LB_GL(F)
#undef F
  return missing.empty();
}
#endif
