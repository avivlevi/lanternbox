#!/bin/zsh
# every check in one go; ends with one line per check. usage: tools/all.sh quick   (pictures of all areas, about 1.5 minutes)
#                                                             tools/all.sh         (everything. What has not changed since the last time is not worked out again)
cd "${0:A:h}/.."; T=$(mktemp -d); setopt null_glob; before=(~/Library/Logs/DiagnosticReports/{,Retired/}hd2d*.ips); began=$SECONDS
# Before an upload run tools/quick.sh. This one takes 35 to 50 minutes: run it now and then in the background, no release waits for it.
# The faults made on purpose show that a check still sees. They are made again only after the checks or scenes changed, or with: tools/all.sh self
H=$(cat src/check.cpp src/inspect.h src/probe.cpp tools/*.py tools/all.sh tools/play.sh tools/play/*.txt | shasum | cut -c1-40); [[ $1 == self || $H != "$(cat build/selfok 2>/dev/null)" ]] && SELF=1 || SELF=0
blind(){ touch $T/blind; echo "$1"; }
[[ $1 == quick ]] && L=(look) || L=(look walk safe threads)
build(){ case $1 in safe) SAFE=1 ./build.sh build/hd2d-safe;; threads) SAFE=thread ./build.sh build/hd2d-threads;; *) ./build.sh build/hd2d-$1;; esac > $T/build-$1 2>&1 || grep -q . $T/build-$1; grep -E "error|build failed" $T/build-$1 && touch $T/broken; }
P=(); for v in $L; do [[ $v == (safe|threads) ]] && { build $v & P+=($!); } || build $v; done; (( $#P )) && wait $P; [[ -e $T/broken ]] && { echo "build failed"; exit 1; }   # look and walk share their parts, the other two have their own
run(){ local n=$1 b=$2; shift 2; local s=$SECONDS; HD_BIN=./build/hd2d-$b python3 "$@" > $T/$n 2>&1; local c=$?; print -r -- "$(printf '%-10s %4d s  ' $n $((SECONDS-s)))$(grep -E "^(look|walk|doors|menu|stay|monkey|fights|save|bout|loose|lean|folk|pop|pace|edge|cut|wild|sizes|houses|steady|steadyroom|standing)|fights of the leaders|open findings|all known|MISSED|original screen|ground of the fights" $T/$n | tail -1)$([[ $c != 0 ]] && echo "  FAILED ($c)")"; }
# first as it is played, with the new look; then without it (HD_LOOK=0): the lists of open drawings and the house check compare with the original drawing, and the new houses are not made of it
run newrooms look tools/check.py look roomart; run newland look tools/check.py look landart
export HD_LOOK=0; run rooms look tools/check.py look roomart; run list look tools/review.py; tail -8 $T/list | awk '{n+=$2} END {print "           open drawings: " n+0}'; run known look tools/shapes.py known; run land look tools/check.py look landart; run kinds look tools/undecided.py test; run houses look tools/houses.py open; unset HD_LOOK; run ground look tools/ground.py; run bout look tools/check.py bout 1.0 1.59 1.90 3.22 1.45 3.19 --frames=3600; run pop look tools/check.py pop 3.0 3.19 3.35 3.42 --frames=600
run sizes look tools/sizes.py; run edge look tools/check.py edge linked; run cut look tools/check.py cut 3.3 3.6 3.16 3.20 3.25 3.33
# nothing may flash on and off while the hero runs, in a picture as sharp as the phone's; up to build 26 roofs, flowers and grass did
export HD_STEADY=flick HD_SHAPE=960x1356 JOBS=7; run steady look tools/check.py steady linked --frames=300; HD_STEADY=hours HD_SHAPE=480x676 run hours look tools/check.py steady 3.0 3.1 3.3 3.19 3.20 1.0; run steadyroom look tools/check.py steady roomart --frames=200; HD_STILL=1 run standing look tools/check.py steady 3.0 3.1 3.19 --frames=300; HD_CALM=0 HD_BIN=./build/hd2d-look python3 tools/check.py steady 3.0 3.7 --frames=300 | grep -q "dots flash" && echo "           made on purpose, found: yes (things that flash)" || blind "           made on purpose, found: NO, nobody sees things flash"; unset HD_STEADY HD_SHAPE JOBS
# the border check must still see the fault it was made for: an area that does not know its neighbours
A=$(HD_ALONE=1 HD_BIN=./build/hd2d-look python3 tools/check.py edge 3.1 3.19 2>&1 | grep -cE "appears|vanishes"); (( A > 5 )) && echo "           made on purpose, found: yes ($A)" || blind "           made on purpose, found: NO, the border check is blind"
# the ground check must still see the fault it was made for: houses that stand in the sea
mkdir -p $T/sea; HD_NOLAND=1 ./build/hd2d-look --mute --check look --areas 3.64 --out $T/sea > /dev/null 2>&1; B=$(python3 -c "import json;print(len(json.load(open('$T/sea/area.json'))['sea']))"); (( B > 100 )) && echo "           houses in the sea, found: yes ($B squares)" || echo "           houses in the sea, found: NO"
run leaders look tools/arena.py leaders; HD_LEADER=0 HD_BIN=./build/hd2d-look python3 tools/arena.py leaders | grep -q " 0 of 13" && echo "           made on purpose, found: yes (leaders without their ground)" || blind "           made on purpose, found: NO, nobody measures the leaders' grounds"
# the house check must still see the fault it was made for: houses as plain boxes, with the ground and the grey shadow of the drawing on their walls
mkdir -p $T/boxy/3.1; HD_LOOK=0 HD_BOXY=1 ./build/hd2d-look --mute --check look --each --areas 3.1 --out $T/boxy > /dev/null 2>&1; C=$(python3 tools/houses.py $T/boxy/ 3.1 | grep -cE "shadow|patch"); (( C > 4 )) && echo "           made on purpose, found: yes ($C corners of houses)" || blind "           made on purpose, found: NO, the house check is blind"
[[ $1 == quick ]] && exit
run walk walk tools/check.py walk sets; run doors walk tools/check.py doors doors; run menu walk tools/check.py menu; run save walk tools/check.py save; run opening walk tools/check.py opening 16; run fights walk tools/check.py fights 64
echo "$(HD_BIN=./build/hd2d-walk tools/play.sh | tail -5)"
# the scenes must still see the fault they were made for: two against two as a real-time fight
 if (( SELF )); then
 HD_NODOUBLE=1 HD_BIN=./build/hd2d-walk tools/play.sh double0 | grep -q WRONG && echo "           made on purpose, found: yes (two against two)" || blind "           made on purpose, found: NO, the scenes are blind"
 HD_GHOST=1 HD_BIN=./build/hd2d-walk tools/play.sh prize | grep -q "flashes up" && echo "           made on purpose, found: yes (somebody flashes up after a fight)" || blind "           made on purpose, found: NO, the scenes are blind"
 HD_NOWAIT=1 HD_BIN=./build/hd2d-walk tools/play.sh prize | grep -q "WRONG, the list" && echo "           made on purpose, found: yes (the list goes away by itself)" || blind "           made on purpose, found: NO, the scenes are blind"
fi
S=(env HD_SHAPE=466x678 HD_FREE=.01,.04,.99,.62 HD_SHOTS=shots/playclosed HD_BIN=./build/hd2d-walk); echo "closed: $($S tools/play.sh _wildclosed)"
 if (( SELF )); then
 HD_BLINDMID=1 $S tools/play.sh _wildclosed | grep -q "behind the strip" && echo "           made on purpose, found: yes (the hero behind the strip)" || blind "           made on purpose, found: NO, the scenes are blind"
 HD_NOWILDCER=1 HD_BIN=./build/hd2d-walk tools/play.sh wildprize | grep -q "WRONG, the list" && echo "           made on purpose, found: yes (no list after a wild fight)" || blind "           made on purpose, found: NO, the scenes are blind"
 HD_OLDFADE=1 HD_BIN=./build/hd2d-walk tools/play.sh candy | grep -q "the original is seen" && echo "           made on purpose, found: yes (the original's white boxes while a screen goes dark)" || blind "           made on purpose, found: NO, the scenes are blind"
 HD_CTNEAR=1 HD_BIN=./build/hd2d-walk tools/play.sh catchfree | grep -q "a head fills" && echo "           made on purpose, found: yes (the camera in the hero's cap)" || blind "           made on purpose, found: NO, the scenes are blind"
 HD_CTHID=1 HD_LOOSE=1 HD_BIN=./build/hd2d-walk tools/play.sh caught | grep -q "in front of the ball" && echo "           made on purpose, found: yes (the ball behind somebody)" || blind "           made on purpose, found: NO, the scenes are blind"
 HD_NOBADGE=1 HD_BIN=./build/hd2d-walk tools/play.sh leader | grep -q "WRONG, badge" && echo "           made on purpose, found: yes (a leader without the case of the badges)" || blind "           made on purpose, found: NO, the scenes are blind"
 HD_HALFEXP=1 HD_BIN=./build/hd2d-walk tools/play.sh prize | grep -q "list of prizes" && echo "           made on purpose, found: yes (half the points in the list)" || blind "           made on purpose, found: NO, the scenes are blind"
 HD_OLDPICS=1 HD_LOSTMATE=1 HD_BIN=./build/hd2d-walk tools/play.sh caught | grep -q "WRONG, companion" && echo "           made on purpose, found: yes (unseen companion)" || blind "           made on purpose, found: NO, the scenes are blind"
 HD_SHINE=1 HD_BIN=./build/hd2d-walk tools/play.sh catchteam | grep -q "WRONG, the ball shines" && echo "           made on purpose, found: yes (a ball that shines while it rocks)" || blind "           made on purpose, found: NO, the scenes are blind"
 HD_NOBAND=1 HD_BIN=./build/hd2d-walk tools/play.sh tune | grep -q "WRONG, the music hurries" && echo "           made on purpose, found: yes (the music hurries at the end of a fight)" || blind "           made on purpose, found: NO, the scenes are blind"
 HD_CTHID=1 HD_BIN=./build/hd2d-walk tools/play.sh behind | grep -q "WRONG, the ball is hidden" && echo "           made on purpose, found: yes (the ball behind a tree)" || blind "           made on purpose, found: NO, the scenes are blind"
 HD_FROZENLIST=1 HD_BIN=./build/hd2d-walk tools/play.sh prize | grep -q "WRONG" && echo "           made on purpose, found: yes (the picture frozen behind the list)" || blind "           made on purpose, found: NO, the scenes are blind"
 HD_OLDMAN=1 HD_BIN=./build/hd2d-walk tools/play.sh tutor | grep -q "WRONG, the ball is not thrown" && echo "           made on purpose, found: yes (the lesson on the old screen)" || blind "           made on purpose, found: NO, the scenes are blind"
 HD_NOLEAP=1 HD_BIN=./build/hd2d-walk tools/play.sh ledges | grep -q "WRONG, the hero comes to a stop" && echo "           made on purpose, found: yes (stuck at a ledge)" || blind "           made on purpose, found: NO, the scenes are blind"
 HD_NOSHOES=1 HD_BIN=./build/hd2d-walk tools/play.sh shoes | grep -q "WRONG" && echo "           made on purpose, found: yes (no shoes, the helper waits)" || blind "           made on purpose, found: NO, the scenes are blind"
 HD_NOPICS=1 HD_BIN=./build/hd2d-walk tools/play.sh windowpic | grep -q "WRONG, only" && echo "           made on purpose, found: yes (an empty window)" || blind "           made on purpose, found: NO, the scenes are blind"
 HD_LESSON=1 HD_BIN=./build/hd2d-walk tools/play.sh starter | grep -qE "WRONG, real-time|no real-time" && echo "           made on purpose, found: yes (the first fight by turns)" || blind "           made on purpose, found: NO, the scenes are blind"
 HD_SLOWDOORS=1 HD_BIN=./build/hd2d-walk tools/play.sh doors | grep -q "WRONG, a passage" && echo "           made on purpose, found: yes (standing in the dark at every door)" || blind "           made on purpose, found: NO, the scenes are blind"
 HD_POP=1 HD_BIN=./build/hd2d-walk tools/play.sh alive1 | grep -q "WRONG, the meadow" && echo "           made on purpose, found: yes (creatures appear before his eyes)" || blind "           made on purpose, found: NO, the scenes are blind"
 (for i in 1 2 3; do HD_AROUND=0 HD_GHOST=1 HD_BIN=./build/hd2d-walk tools/play.sh snorlax | grep -q "flashes up" && exit; done; exit 1) && echo "           made on purpose, found: yes (pieces of somebody else where Snorlax lay)" || blind "           made on purpose, found: NO, the scenes are blind"
# Snorlax, the birds, Mewtwo: each ending in real time and by turns, and the story must remember the same
fi
echo "$(HD_BIN=./build/hd2d-walk python3 tools/stand.py)"
 if (( SELF )); then
 HD_NOSPECIAL=1 HD_BIN=./build/hd2d-walk python3 tools/stand.py lose | grep -q "wrong: none" && blind "           made on purpose, found: NO, stand.py is blind" || echo "           made on purpose, found: yes (whoever falls got away)"
 HD_BLINK=1 HD_BIN=./build/hd2d-walk tools/play.sh selfwild | grep -q "goes dark in a real" && echo "           made on purpose, found: yes (a fight goes black for a moment)" || blind "           made on purpose, found: NO, the scenes are blind"
 HD_HEALMATE=1 HD_BIN=./build/hd2d-walk tools/play.sh healmate | grep -q "did not go into its ball" && echo "           made on purpose, found: yes (the companion stands there while it is healed)" || blind "           made on purpose, found: NO, the scenes are blind"
 HD_HEALSTUCK=1 HD_BIN=./build/hd2d-walk tools/play.sh healload | grep -qE "not healed|only .* frames later|STUCK" && echo "           made on purpose, found: yes (a healing that never ends)" || blind "           made on purpose, found: NO, the scenes are blind"
 HD_OLDEVO=1 HD_BIN=./build/hd2d-walk tools/play.sh candy | grep -q "nobody changes the shape" && echo "           made on purpose, found: yes (a new shape without its ceremony)" || blind "           made on purpose, found: NO, the scenes are blind"
 HD_NOFIRST=1 HD_BIN=./build/hd2d-walk tools/play.sh first | grep -q "WRONG, the first" && echo "           made on purpose, found: yes (the first creature never comes out)" || blind "           made on purpose, found: NO, the scenes are blind"
 HD_LOSTGROUND=1 HD_BIN=./build/hd2d-walk tools/play.sh legendbag | grep -q "WRONG, the ground" && echo "           made on purpose, found: yes (the creature's ground is gone after a look into the bag)" || blind "           made on purpose, found: NO, the scenes are blind"
 HD_FLASH=1 HD_BIN=./build/hd2d-walk tools/play.sh shade | grep -q "goes dark" && echo "           made on purpose, found: yes (the hero goes dark in the shade)" || blind "           made on purpose, found: NO, the scenes are blind"
# without the DS file the still drawings stay, and all goes on working
fi
echo "still: $(HD_OLDPICS=1 HD_SHOTS=shots/playstill HD_BIN=./build/hd2d-walk tools/play.sh caught prize town rival splash | tail -5)"
echo "$(tools/moves.sh ./build/hd2d-safe)"
run wild walk tools/check.py wild creatures --frames=900
# creatures must walk round what stands between them, and the companion must come back after a fight; up to build 27 neither did always
found(){ grep -q "$2" $T/$1 && echo "           made on purpose, found: yes ($3)" || blind "           made on purpose, found: NO, $4"; }
 if (( SELF )); then
for i in 1 2 3; do HD_AROUND=0 HD_BIN=./build/hd2d-walk python3 tools/check.py fights 32 > $T/around 2>&1; grep -q "'scene.*apart" $T/around && break; done   # how a fight goes depends a little on how busy the computer is
 HD_LOST=1 HD_MATE=0 HD_BIN=./build/hd2d-walk python3 tools/check.py wild 3.19 3.1 --frames=900 > $T/lost 2>&1
found around "'scene.*apart" "a fight with a rock between the two" "the fights are blind"; found lost "alone" "the companion stays away after a fight" "nobody misses the companion"
fi
run allbouts walk tools/check.py bout battles --frames=3600; HD_PUSH=4 run pushed walk tools/check.py bout 1.49 1.42 1.44 1.50 1.58 1.62 3.20 3.41 --frames=3600; HD_LAZY=1 run lazypop walk tools/check.py pop linked --frames=700 --fresh; run pace walk tools/check.py pace borders --frames=700
# how long a picture of the phone's true size takes, alone on the computer; pace draws far smaller ones
 HD_STEADY=time HD_SHAPE=1920x2712 HD_RS=.55 JOBS=1 run speed walk tools/check.py steady 3.0 3.1 3.3 3.19 1.0 --frames=300 --fresh
run loose walk tools/check.py loose sets --frames=1500
# nobody may stand inside a table, a shelf or a house, in any area; build 21 let the hero walk into Oak's table
run lean walk tools/check.py lean all; HD_NOBODIES=1 HD_BIN=./build/hd2d-walk python3 tools/check.py lean 4.3 | grep -q "are inside" && echo "           made on purpose, found: yes (the hero inside a table)" || blind "           made on purpose, found: NO, nobody sees who stands in a table"
# the walk in every direction must still see the fault it was made for: over a border the hero lands a square off
 if (( SELF )); then
 HD_NOHOP=1 HD_BIN=./build/hd2d-walk python3 tools/check.py loose 3.60 --frames=1500 | grep -q snag && echo "           made on purpose, found: yes (a square off behind a border)" || blind "           made on purpose, found: NO, the free walk is blind"
# everybody else must stay where they are while the hero runs about, in every area under the sky; build 17 made them tremble
fi
run folk safe tools/check.py folk linked --frames=1500; HD_STALE=1 HD_BIN=./build/hd2d-walk python3 tools/check.py folk 3.2 --frames=1200 | grep -q trembles && echo "           made on purpose, found: yes (people who tremble)" || blind "           made on purpose, found: NO, nobody watches the people"
 if (( SELF )); then
 HD_CATCH=1 HD_BIN=./build/hd2d-walk python3 tools/check.py folk 3.1 3.2 4.3 | grep -q "does not move" && echo "           made on purpose, found: yes (caught at the corner of a table)" || blind "           made on purpose, found: NO, nobody sees a hero who is caught"
# all the scenes once more, with the hero who walks in every direction
fi
echo "free: $(HD_LOOSE=1 HD_SHOTS=shots/playfree HD_BIN=./build/hd2d-walk tools/play.sh | tail -5)"
run monkey safe tools/check.py monkey sets; export TSAN_OPTIONS="log_path=$T/race abort_on_error=0"; run stay-in threads tools/check.py stay roomart; run stay-out threads tools/check.py stay landart
r=($T/race*(N)); if (( $#r )); then echo "races      $(cat $r | grep -c SUMMARY) times two parts of the program used the same thing at once:"; cat $r | grep SUMMARY | sed 's/.*data race /   /' | sort | uniq -c | sort -rn | head -5 | cut -c1-160; else echo "races      none"; fi
 HD_BIN=./build/hd2d-walk python3 tools/smooth.py area_3.0 area_3.19 area_3.20 > $T/smooth 2>&1; echo "smooth     $(grep -c 'camera jumps 0 shaking characters 0' $T/smooth) of 6 without a jump"
after=(~/Library/Logs/DiagnosticReports/{,Retired/}hd2d*.ips); echo "crashes    $(( $#after - $#before )) new"; (( $#after > $#before )) && python3 tools/crashes.py $(( (SECONDS-began)/60+1 )); echo "details in $T"
(( SELF )) && [[ $1 != quick && ! -e $T/blind ]] && echo $H > build/selfok; true
