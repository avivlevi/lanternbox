// The game on a computer (desk.cpp)
#pragma once
#include <string>
struct DeskStart {
  std::string home, assets;       // the folder for everything that is kept (ends with a slash); the scenery
  std::string game, save, pack;   // empty: in home
  int w = 0, h = 0;
  bool mute = false;
};
int deskMain(const DeskStart& s);
