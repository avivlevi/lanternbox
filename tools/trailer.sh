#!/bin/zsh
# Films the pieces of the feature video into shots/promo, makes its music and cuts it together (pictures of the game: never into git).
#   tools/trailer.sh [piece...]   films all pieces, or only these; HD_BIN = the program, HD_JOBS = how many at once
cd "${0:A:h}/.."; mkdir -p shots/promo; L=($@); (( $#L )) || L=(brock dodge heal home menu move night road roam); export HD_RATE=${HD_RATE:-30000000}
one(){ HD_PLAY=$2 timeout ${LONG:-280} ${HD_BIN:-./build/hd2d} --mute --check play --out shots/promo/$1 > shots/promo/$1.log 2>&1; echo "$1 $?: $(grep -E 'WRONG|could not|video' shots/promo/$1.log | tr '\n' ' ')"; }
for n in $L; do
  while (( ${#jobstates} >= ${HD_JOBS:-3} )); do sleep .2; done; mkdir -p shots/promo/$n; one $n tools/trailer/$n.txt &
  if [[ $n == (home|heal) ]]; then   # the same steps once more in the original's picture, with its own tune
    mkdir -p shots/promo/${n}_old; grep -v '^music\|^#' tools/trailer/$n.txt | sed "s#$n.mp4#${n}_old.mp4#" > shots/promo/${n}_old.txt; HD_RECOLD=1 one ${n}_old shots/promo/${n}_old.txt &
  fi
done; wait
[[ -f shots/promo/duo/land.png ]] || { echo "shots/promo/duo/land.png and closed1.png are missing: two screens of the phone, taken in the simulator"; exit 1; }
swiftc -O tools/cut.swift -o build/cut && python3 tools/score.py tools/trailer/list.txt shots/promo/score.wav && HD_RATE=16000000 build/cut tools/trailer/list.txt shots/promo/trailer.mp4 shots/promo/score.wav
