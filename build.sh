#!/bin/zsh
# ./build.sh [output]   only what changed is compiled again, all changed files at the same time
# SAFE=1 ./build.sh build/hd2d-safe   the same program, but it stops and tells where when memory is used wrongly (slower);
# PLAIN=1 ./build.sh build/hd2d-plain   the way other systems get it (threads and letters without Apple), to try that on a Mac
# SAFE=thread ./build.sh build/hd2d-threads   the same for parts that run at the same time and disturb each other
set -e
cd "${0:A:h}"
O=build/obj; X=(-O2); [[ -n $PLAIN ]] && O=build/obj-plain; [[ -n $SAFE ]] && { O=build/obj-safe; Z=address,undefined; [[ $SAFE == thread ]] && { O=build/obj-threads; Z=thread; }; X=(-O1 -g -fsanitize=$Z -fno-omit-frame-pointer); [[ $Z == thread ]] || X+=(-fno-sanitize=shift,signed-integer-overflow,alignment); }
mkdir -p $O
FLAGS=(-std=c++17 $X ${=PLAIN:+-DLB_PLAIN} @mgba.rsp -Ithird_party/mgba/include -Ithird_party/mgba-build/include $(pkg-config --cflags sdl3))
jobs_=()
for f in main.cpp desk.cpp engine.cpp check.cpp rec.mm; do
  o=$O/$f.o; d=$O/$f.d; new=0
  if [[ ! -f $o || ! -f $d || src/$f -nt $o || build.sh -nt $o ]]; then new=1
  else for h in $(sed -e 's/\\$//' -e 's/^[^:]*://' $d | tr -s ' \n' '\n\n' | grep '^src/' || true); do [[ $h -nt $o ]] && new=1; done; fi
  if (( new )); then
    x=(); [[ $f == *.mm ]] && x=(-fobjc-arc)
    ( clang++ $FLAGS $x -MMD -MF $d -c src/$f -o $o.new && mv $o.new $o ) & jobs_+=($!)
  fi
done
for j in $jobs_; do wait $j || { echo "build failed"; exit 1; }; done
clang++ ${SAFE:+-fsanitize=$Z} $O/{main.cpp,desk.cpp,engine.cpp,check.cpp,rec.mm}.o third_party/mgba-build/libmgba.a $(pkg-config --libs sdl3) -framework OpenGL -framework CoreFoundation -framework CoreText -framework CoreGraphics -framework Foundation -framework AVFoundation -framework CoreMedia -framework CoreVideo -fobjc-arc -o ${1:-build/hd2d}
