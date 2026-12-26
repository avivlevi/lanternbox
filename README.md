# Lanternbox

Plays your own copy of Pokémon FireRed as a live 3D diorama: pixel characters in a world with real light, shadows and depth. The original game runs underneath, inside mGBA's core, and stays in charge of the story, the numbers and the save file. For Mac, Windows and iPhone; the phone version is made to fit the iPhone Duo.

**There is no game in here, and nobody here will help you find one.** You need your own file of the English FireRed, version 1.0 (`.gba`). The program reads everything from it while it runs. If you also have your own Pokémon Mystery Dungeon: Explorers of Sky (`.nds`), the creatures walk and fight with its movements; without it they stay still drawings.

All the code was written by Claude, Anthropic's AI, to the wishes and the tests of one player.

**This is an alpha.** Expect quite a few bugs.

## What is different from the original
- Fights in real time, against wild creatures and trainers: you move the Pokémon yourself. The original's own turn-based fights can be switched on again.
- Walking in every direction, visible wild creatures, a companion that follows you.
- Morning, day, evening and night; Pokémon that the original knows but never lets you meet.
- New scenes for catching, evolving, healing, badges, legendary creatures, the Elite Four and the Hall of Fame.
- A small map, and the game's windows drawn anew.

## Play
**Mac and Windows:** take the zip from the Releases page and follow [PLAY.txt](PLAY.txt): starting it, the keys, controllers, where your save is.
The Windows version is a first one. It has been tried only through CrossOver on a Mac, not yet on a real Windows computer. Please report what happens.
Controllers (Xbox, PlayStation, Nintendo) have so far been tried only with a simulated one.

**iPhone:** there is no ready download. You build it with Xcode and your own Apple account, see below.

## Build
You need a Mac with Xcode, also for the Windows version. The Windows version needs a Mac with an Apple chip.
1. `brew install cmake ninja pkg-config sdl3 xcodegen`
2. `tools/setup.sh` fetches mGBA 0.10.5 and builds it (`tools/setup.sh mac` for the Mac program only).
3. Put your game file at `rom/game.gba`.
4. `./build.sh`, then `./build/hd2d`. Optional, once: `./build/hd2d --mute --creatures FILE.nds`.

- **The Mac app and the Windows program to give away:** `tools/setup.sh macapp windows`, then `tools/macapp.sh` and `tools/windows.sh`. No game file is needed for that.
- **iPhone:** write `DEVELOPMENT_TEAM = <your Apple team>` into `ios/Local.xcconfig`, put a name of your own in place of `io.github.avivlevi` in `ios/project.yml`, then `cd ios && xcodegen generate` and open the project in Xcode. You pick the game file inside the app.

`PIPELINE.md` tells how more of the game is converted and how it is checked, `CLAUDE.md` where things are. Many checks need saved states that you have to make yourself.

## Bugs, wishes and your own additions
Open an issue for a bug or a wish. Pull requests are welcome; the owner looks at each one and decides what goes in. Please never put anything of a game into them: no game files, saves, pictures, music or texts.

## Credits and licences
- The code and the scenery of this project: MIT, see `LICENSE`. The scenery and the icon are original, made by the scripts in `tools/`.
- Emulation: [mGBA](https://github.com/mgba-emu/mgba) 0.10.5 by Jeffrey Pfau and contributors, Mozilla Public License 2.0, unmodified.
- Window, sound and controllers on a computer: [SDL](https://libsdl.org) 3, zlib licence.
- Letters on a computer: Lato by Łukasz Dziedzic, SIL Open Font License (`fonts/OFL.txt`), read with stb_truetype by Sean Barrett (public domain or MIT).

A fan project, free of charge, not connected with Nintendo, Game Freak or The Pokémon Company.
