#!/bin/zsh
# The Windows program, built on the Mac: build-win/Lanternbox/ and Lanternbox-windows.zip. Usage: tools/windows.sh [version]   (once before: tools/setup.sh windows)
# Unpack it and open Lanternbox.exe. 64 bit, Windows 10 of 2019 (1903) or later: older ones do not know UTF-8 file names (src/windows.manifest).
set -e; cd "${0:A:h}/.."; V=${1:-0.1}; K=$PWD/third_party/kits; O=build-win; A=$O/Lanternbox; S=$K/sdl-win/x86_64-w64-mingw32; mkdir -p $O
D=(-DBUILD_STATIC -DHAVE_LOCALE -DHAVE_SETLOCALE -DHAVE_STRDUP -DHAVE_STRNDUP -DHAVE_VASPRINTF -DM_CORE_GBA -D_GNU_SOURCE -D_WIN32_WINNT=0x0A00 -D_USE_MATH_DEFINES -DNOMINMAX -DWIN32_LEAN_AND_MEAN)
F=(-target x86_64-windows-gnu -std=c++17 -O2 $D -Ithird_party/mgba/include -Ithird_party/mgba-windows/include -I$S/include)
j=(); for f in play desk engine gl_load; do if [[ ! -f $O/$f.o || -n $(find src tools/windows.sh -newer $O/$f.o -print -quit) ]]; then ( $K/zig/zig c++ $F -c src/$f.cpp -o $O/$f.new.o && mv $O/$f.new.o $O/$f.o ) & j+=($!); fi; done
for i in $j; do wait $i || { echo "build failed"; exit 1; }; done
python3 - <<'P'
from PIL import Image
Image.open('ios/Assets.xcassets/AppIcon.appiconset/icon.png').convert('RGBA').save('build-win/icon.ico',sizes=[(s,s) for s in (16,32,48,64,128,256)])
P
printf '1 ICON "icon.ico"\n1 24 "../src/windows.manifest"\n' > $O/app.rc; ( cd $O; $K/zig/zig rc /:no-preprocess app.rc app.res )
rm -rf $A $O/Lanternbox-windows.zip; mkdir -p $A
$K/zig/zig c++ -target x86_64-windows-gnu -O2 -s -Wl,--subsystem,windows $O/{play,desk,engine,gl_load}.o $O/app.res third_party/mgba-windows/mgba.lib $S/lib/libSDL3.dll.a -lopengl32 -lws2_32 -lshlwapi -lole32 -lshell32 -o $A/Lanternbox.exe
cp $S/bin/SDL3.dll $A/; cp -R assets $A/assets; mkdir $A/assets/fonts; cp fonts/*.ttf $A/assets/fonts/; rm -f $A/*.pdb(N)
sed 's/$/\r/' PLAY.txt > "$A/How to play.txt"; mkdir -p $A/licenses; cp $K/sdl-win/LICENSE.txt $A/licenses/SDL.txt; cp third_party/mgba/LICENSE $A/licenses/mGBA.txt; cp fonts/OFL.txt $A/licenses/Lato.txt
bad=$(find $A -type f | grep -iE '\.(gba|nds|sav|state|pack|mp4|mov|bmp|png|jpe?g|pdf)$' || true); [[ -z $bad ]] || { echo "does not belong in it: $bad"; exit 1; }
! grep -rlaE "$HOME|@gmail" $A || { echo "personal details inside"; exit 1; }
( cd $O; zip -qr Lanternbox-windows.zip Lanternbox ); echo "$A $V, $(du -sh $A | cut -f1), zip $(du -h $O/Lanternbox-windows.zip | cut -f1)"
