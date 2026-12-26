#!/bin/zsh
# Fetches mGBA 0.10.5 and builds the three libraries this project links. Run once after cloning. Usage: tools/setup.sh [mac] [phone] [simulator]   (no word = these three)   |   tools/setup.sh windows   |   tools/setup.sh macapp
# macapp: for an app that opens on other Macs too (Intel and Apple, macOS 11 and later): the official SDL 3.4.22 and an mGBA for both kinds
# windows: the Windows program is built on the Mac too, with Zig as the compiler. Fetches Zig 0.17.1 and SDL 3.4.22 (about 60 MB) and compares their checksums
# Needs Xcode and: brew install cmake ninja pkg-config sdl3 xcodegen
set -e; cd "${0:A:h}/.."; mkdir -p third_party; cd third_party
[[ -d mgba ]] || git clone --quiet --depth 1 --branch 0.10.5 https://github.com/mgba-emu/mgba.git mgba
OFF=(); for o in BUILD_{CINEMA,DOCGEN,EXAMPLE,GL,GLES2,GLES3,LIBRETRO,OPENEMU,PERF,PGO,PYTHON,QT,ROM_TEST,SDL,SHARED,SUITE,TEST,UPDATER} ENABLE_SCRIPTING M_CORE_GB USE_{DEBUGGERS,DISCORD_RPC,EDITLINE,ELF,EPOXY,FFMPEG,GDB_STUB,LIBZIP,LUA,LZMA,MINIZIP,PNG,SQLITE3,ZLIB}; do OFF+=(-D$o=OFF); done
lib(){ local d=$1; shift; cmake -S mgba -B $d -G Ninja -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DCMAKE_BUILD_TYPE=Release -DBUILD_STATIC=ON -DM_CORE_GBA=ON $OFF "$@" >$d.log 2>&1 && ninja -C $d >>$d.log 2>&1 || { tail -20 $d.log; echo "$d: failed"; exit 1; }; rm $d.log; echo "$d: ready"; }
IOS=(-DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=17.0)
(( $# )) || set -- mac phone simulator
kits(){ mkdir -p kits; cd kits
  got(){ curl -sSfL -o $1 $2 && [[ $(shasum -a 256 $1 | cut -d' ' -f1) == $3 ]] || { echo "$1: not the expected file"; exit 1; }; }
  [[ -d zig ]] || { got zig.txz https://ziglang.org/download/0.17.1/zig-aarch64-macos-0.17.1.tar.xz 75f1bc7a1e9852f17ec9a0c1895f767c4ec56d46bc8a834920eece1d0359dd8d; mkdir zig; tar xf zig.txz -C zig --strip-components 1; rm zig.txz; }
  [[ -d sdl-win ]] || { got sdl.tgz https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-devel-3.4.22-mingw.tar.gz ae41d22d9ce52214e9d691415caaa1205d9e3eedd0a903a87b0202dba73975c0; mkdir sdl-win; tar xf sdl.tgz -C sdl-win --strip-components 1; rm sdl.tgz; }
  for t in "cc cc -target x86_64-windows-gnu" "ar ar" "ranlib ranlib" "rc rc"; do printf '#!/bin/sh\nexec "%s" %s "$@"\n' $PWD/zig/zig "${t#* }" > ${t%% *}; chmod +x ${t%% *}; done; cd ..; }
for w in "$@"; do case $w in
  macapp) mkdir -p kits; ( cd kits; [[ -d sdl-mac ]] || { curl -sSfL -o sdl.dmg https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22.dmg; [[ $(shasum -a 256 sdl.dmg | cut -d' ' -f1) == 9f5e89a9280b25ed82fc74f647d56fc75e5aac10da3e79851db43c9725365231 ]] || { echo "sdl.dmg: not the expected file"; exit 1; }
      hdiutil attach -quiet -nobrowse -readonly -mountpoint $PWD/mnt sdl.dmg; mkdir sdl-mac; cp -R mnt/SDL3.xcframework/macos-*/SDL3.framework mnt/LICENSE.txt sdl-mac/; hdiutil detach -quiet mnt; rm sdl.dmg; } )
    lib mgba-macapp "-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0;;
  windows) kits; K=$PWD/kits; lib mgba-windows -DLIBMGBA_ONLY=ON -DCMAKE_SYSTEM_NAME=Windows -DCMAKE_SYSTEM_PROCESSOR=x86_64 -DCMAKE_{C,ASM}_COMPILER=$K/cc -DCMAKE_AR=$K/ar -DCMAKE_RANLIB=$K/ranlib -DCMAKE_RC_COMPILER=$K/rc;;
  mac) lib mgba-build;;
  phone) lib mgba-iphoneos $IOS -DCMAKE_OSX_SYSROOT=iphoneos;;
  simulator) lib mgba-iphonesimulator $IOS -DCMAKE_OSX_SYSROOT=iphonesimulator;;
  *) echo "unknown: $w"; exit 1;; esac; done
