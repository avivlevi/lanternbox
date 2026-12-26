#!/bin/zsh
# builds the iPhone app for the simulated Duo and installs exactly that build (once an old one was picked by mistake and the pictures showed yesterday's app)
# usage: tools/simapp.sh [build|install]   without a word: both. Building needs no simulator, installing switches it on
set -e; ME=${0:A}; cd "${ME:h}/../ios"; ID=$(tail -1 ../build/simid); A=build-sim/Build/Products/Release-iphonesimulator/Lanternbox.app
if [[ $1 != install ]]; then
xcodegen generate >/dev/null; rm -rf build-sim/Build/Products/*/Lanternbox.app(N)
xcodebuild -project Lanternbox.xcodeproj -scheme Lanternbox -configuration Release -sdk iphonesimulator -destination "id=$ID" -derivedDataPath build-sim build 2>&1 | grep -E "error:|\*\* BUILD" || true
[[ -d $A ]]   # no app: the build failed
fi
if [[ $1 == build ]]; then exit 0; fi
[[ -n $SIMLOCK_HELD ]] || exec "${ME:h}/simlock" run --device $ID -- $ME install
xcrun simctl terminate $ID io.github.avivlevi.lanternbox 2>/dev/null || true; xcrun simctl install $ID $A
B=$(xcrun simctl get_app_container $ID io.github.avivlevi.lanternbox); cmp $A/Lanternbox $B/Lanternbox && echo "installed: $(stat -f '%Sm' $B/Lanternbox)"
