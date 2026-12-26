#!/bin/zsh
# Packs the program as a normal Mac app: build-mac/Lanternbox.app and Lanternbox-mac.zip. Usage: tools/macapp.sh [version]
# Opens on Intel and Apple Macs from macOS 11 on; SDL is inside, so nothing has to be installed to play. Once before: tools/setup.sh macapp
# There is no game inside. A look over everything in the app makes sure of it at the end.
set -e; cd "${0:A:h}/.."
V=${1:-0.1}; O=build-mac; A=$O/Lanternbox.app; C=$A/Contents; K=third_party/kits/sdl-mac; mkdir -p $O
F=(-std=c++17 -O2 -arch arm64 -arch x86_64 -mmacosx-version-min=11.0 @mgba.rsp -Ithird_party/mgba/include -Ithird_party/mgba-macapp/include -F$K -Wno-deprecated-declarations -Wno-empty-body)
j=(); for f in play desk engine; do if [[ ! -f $O/$f.o || -n $(find src tools/macapp.sh -newer $O/$f.o -print -quit) ]]; then ( clang++ $F -c src/$f.cpp -o $O/$f.new.o && mv $O/$f.new.o $O/$f.o ) & j+=($!); fi; done
for i in $j; do wait $i || { echo "build failed"; exit 1; }; done
rm -rf $A $O/Lanternbox-mac.zip; mkdir -p $C/{MacOS,Resources/licenses,Frameworks}
clang++ -arch arm64 -arch x86_64 -mmacosx-version-min=11.0 $O/{play,desk,engine}.o third_party/mgba-macapp/libmgba.a -F$K -framework SDL3 -framework OpenGL -framework CoreFoundation -framework CoreText -framework CoreGraphics -framework Foundation -Wl,-rpath,@executable_path/../Frameworks -o $C/MacOS/Lanternbox; strip -x $C/MacOS/Lanternbox
cp -R $K/SDL3.framework $C/Frameworks/; rm -rf $C/Frameworks/SDL3.framework/{Headers,Versions/A/Headers}; cp -R assets $C/Resources/assets
cp $K/LICENSE.txt $C/Resources/licenses/SDL.txt; cp third_party/mgba/LICENSE $C/Resources/licenses/mGBA.txt
I=$O/icon.iconset; rm -rf $I; mkdir -p $I
for s in 16 32 128 256 512; do for k in 1 2; do x=; (( k == 2 )) && x=@2x; sips -z $((s*k)) $((s*k)) ios/Assets.xcassets/AppIcon.appiconset/icon.png --out $I/icon_${s}x$s$x.png >/dev/null; done; done
iconutil -c icns $I -o $C/Resources/icon.icns; rm -rf $I
cat > $C/Info.plist <<P
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>CFBundleName</key><string>Lanternbox</string>
<key>CFBundleIdentifier</key><string>io.github.avivlevi.lanternbox</string>
<key>CFBundleExecutable</key><string>Lanternbox</string>
<key>CFBundleIconFile</key><string>icon</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>CFBundleShortVersionString</key><string>$V</string>
<key>CFBundleVersion</key><string>$V</string>
<key>LSMinimumSystemVersion</key><string>11.0</string>
<key>LSApplicationCategoryType</key><string>public.app-category.games</string>
<key>NSHighResolutionCapable</key><true/>
<key>GCSupportsControllerUserInteraction</key><true/>
</dict></plist>
P
codesign --force -s - $C/Frameworks/SDL3.framework; codesign --force -s - $A; codesign --verify --strict $A
bad=$(find $A -type f | grep -iE '\.(gba|nds|sav|state|pack|mp4|mov|bmp|png|jpe?g|pdf)$' || true); [[ -z $bad ]] || { echo "does not belong in the app: $bad"; exit 1; }
! grep -rlaE "$HOME|@gmail" $A || { echo "personal details inside"; exit 1; }
P=$O/pack/Lanternbox; rm -rf $O/pack; mkdir -p $P; ditto $A $P/Lanternbox.app; cp PLAY.txt "$P/How to play.txt"
ditto -c -k --norsrc --noextattr --noacl --keepParent $P $O/Lanternbox-mac.zip; rm -rf $O/pack
echo "$A, $(du -sh $A | cut -f1), zip $(du -h $O/Lanternbox-mac.zip | cut -f1), $(lipo -archs $C/MacOS/Lanternbox)"
