#!/bin/zsh
# films the same three fights both ways, the test player plays: shots/films/<creature>_<0 trainer|1 creature>.mp4 (game pictures: never into git)
cd "${0:A:h}/.."; mkdir -p shots/films
typeset -A F; F=(pikachu "25,26,85,98,86,21:17,28,16,17,98,28" snorlax "143,25,34,29,111,33:67,27,2,67,43,116" pidgeotto "17,25,17,98,16,28:20,28,98,158,116,39")
one(){ local s=(HD_SELF=$2); env $s HD_RATE=${HD_RATE:-2600000} HD_WILD=0 timeout 170 ./build/hd2d --mute --rt --bot --size 1280x720 --stills 90 --shot shots/films/s_$1_$2 --rec shots/films/$1_$2.mp4 --scene "build/${STATE:-area_3.19}.state|${SEED:-5}|60|${SECS:-40}|$F[$1]" > shots/films/$1_$2.txt 2>&1; echo "$1 $2: $(grep -E 'phase [12]|frames,' shots/films/$1_$2.txt | tr '\n' ';' | cut -c1-200)"; }
L=($@); (( $#L )) || L=(pikachu snorlax pidgeotto)
for n in $L; do for w in 0 1; do one $n $w & done; done; wait
python3 tools/filmsheet.py ${^L}_{0,1}
