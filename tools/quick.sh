#!/bin/zsh
# The check before an upload, about 10 minutes at most.   usage: tools/quick.sh [--nosim] [REF]    (REF: compare with this instead of origin/main)
# Plays the scenes that belong to the files changed since main, and always a small fixed set: start, save, a walk, doors,
# a wild fight, a trainer's fight, a catch, random keys with the memory check, and the iPhone app once in the simulated Duo.
# Ends with 0 when nothing is wrong. Look at the pictures it names. The whole check is tools/all.sh, now and then in the background.
cd "${0:A:h}/.."; setopt null_glob; zmodload zsh/datetime
began=$SECONDS; T=$(mktemp -d); SIM=1; REF=origin/main
for a in "$@"; do [[ $a == --nosim ]] && SIM=0 || REF=$a; done

# --- what a fresh working folder lacks: saved states, the creatures' steps, the simulator's name. They are taken from a sister folder.
for w in $(git worktree list --porcelain | sed -n 's/^worktree //p'); do
  [[ $w -ef $PWD ]] || cp -n $w/build/*.state $w/build/*.state.sav $w/build/creatures.pack $w/build/simid build/ 2>/dev/null
done

# --- what changed, and which scenes belong to it ---
B=$(git merge-base HEAD $REF) || exit 1
changed=($(git diff --name-only $B; git ls-files --others --exclude-standard))
scenes=(mainscreen wildprize prize caught town)   # always
typeset -A more                                   # further checks
for f in $changed; do case $f in
  tools/play/_*) ;;
  tools/play/*.txt) [[ -e $f ]] && scenes+=(${f:t:r});;
  src/(engine.cpp|engine.h|check.cpp|main.cpp|jobs.h|clock.h|calm.h|steady.h|shapes.h|pack.h)|build.sh|assets/*.mesh)   # the middle of everything: one scene of each subject
    scenes+=(first heal evo leader legends1 loose ledges surf bike pc rival selfwild strollers1 newlists trainerway shade); more[look]=1; more[hours]=1;;
  src/(world|scenery|houses|homes|room|bodies|decor|around|folk).h|assets/rules.txt) scenes+=(shade standnext rest newrock surf town loose); more[look]=1; more[steady]=1;;
  src/(free|playstep).h) scenes+=(loose loosebike looseledge loosesurf loosetalk loosetrainer ledges ledgebike shoes bike surf push cut trainerway); more[loose]=1;;
  src/(wild|strollers|newcomers).h) scenes+=(wildrun wildhurry wildlearn wildevo ledges strollers1 strollers2 strollers3 newback newnight newrock newlists heal); more[wild]=1;;
  src/(realtime|balance|playas).h) scenes+=(wildrun lose wildlearn double0 double1 trainerloss trainerway rival leader legends1 selfcatch selffall selfrun selftrainer selfwild prizetwo ghost safarifight); more[fights]=1; more[bout]=1;;
  src/(fightui|ceremony|signs).h) scenes+=(lose double0 trainerloss prizeevo prizelearn prizetwo wildrun wildlearn wildhurry rival leader); more[bout]=1;;
  src/(arena|leaders|gyms|elite|legroom|legend|legends).h) scenes+=(brock leader leaderlearn giovanni hall legends1 legends2 legends3 legendbag legendcatch legendfight legendskip snorlax); more[leaders]=1;;
  src/(catch|catchui).h) scenes+=(catch catchfree catchnew catchpc catchteam caught legendcatch selfcatch);;
  src/(badge|medals).h) scenes+=(leader brock giovanni leaderlearn);;
  src/(hall|hallui).h) scenes+=(hall healleague);;
  src/(heal|healui).h) scenes+=(tools/play/heal*.txt(:t:r) lose);;
  src/(evolve|evoui).h) scenes+=(tools/play/evo*.txt(:t:r) candy stone wildevo prizeevo newevo);;
  src/starter.h) scenes+=(starter starterloss first firstalone firstload firstname rival);;
  src/(steps|glyphs).h) scenes+=(selfwild strollers1 evo);;
  src/meadow.h) scenes+=(alive1 alive2 selfwild wildprize ledges wildrun loose); more[wild]=1;;
  src/doorway.h) scenes+=(doors standnext loose town);;
  src/rest.h) scenes+=(rest tools/play/heal*.txt(:t:r));;
  src/(choose|chooseui).h) scenes+=(choose selftrainer selfwild trainerway double0);;
  src/perfect.h) scenes+=(selfwild selftrainer wildrun trainerway leader); more[fights]=1;;
  src/band.h) scenes+=(tune prize prizetwo catch mainfight);;
  src/tutor.h) scenes+=(tutor behind catch catchfree);;
  src/touch.h) scenes+=(tools/play/touch*.txt(:t:r)); more[menu]=1;;
  src/(hand|handui).h) scenes+=(tools/play/hand*.txt(:t:r) mainscreen legendbag legendcatch); more[hand]=1;;                 # the menus made for a hand
  src/(settings|deskui|desk|os).(h|cpp)) more[menu]=1; echo "           $f: look at it with tools/ui.sh";;   # the settings and the window on the computer
  src/(caplight|legendui).h) scenes+=(catch legendcatch legends1 legendfight);;
  src/(inspect.h|rec.mm)) ;;                                          # only the checks and the films use them
  src/(modern|letters|decor|minimap|title).h) scenes+=(shop pc tm windowpic question candy tickets newlists firstname mainfight); more[menu]=1;;
  src/*) echo "           $f: no scenes of its own in tools/quick.sh, a sample of all is played"; scenes+=(first heal evo leader legends1 loose surf pc rival);;
esac; done
S=(); for s in ${(u)scenes}; do [[ -e tools/play/$s.txt ]] && S+=($s) || echo "           scene $s: not there any more"; done
echo "since $REF: $#changed files changed, $#S scenes"

# --- build: the program, the one with the memory check, and beside them the app for the simulator ---
sim(){   # runs inside simlock: the simulator is on, and nobody else uses it
  tools/simapp.sh install || return 1
  mkdir -p shots/qa; local o=$(tools/duo.sh quick area_3.19 "_3,d9" 30 closed 2>&1); echo $o
  [[ $o == *"frames "[1-9]* ]]
}
SAFE=1 ./build.sh build/hd2d-safe > $T/build-safe 2>&1 & Q=$!
./build.sh build/hd2d-walk > $T/build-walk 2>&1 || { grep -E "error" $T/build-walk; echo "build failed"; exit 1; }
wait $Q || { grep -E "error" $T/build-safe; echo "build failed"; exit 1; }
echo "build      $((SECONDS-began)) s"
(( SIM )) && { { id=$(tail -1 build/simid 2>/dev/null); [[ -n $id ]] || { echo "no simulator named in build/simid"; false; } && tools/simapp.sh build && tools/simlock run --device $id -- zsh -c "$(functions sim); sim"; } > $T/sim 2>&1; echo $? > $T/sim.code; } &   # after the two builds, not beside them; the simulator only once its app is built
SP=$!

# --- everything side by side, in three rows ---
bad=0; export HD_BIN=./build/hd2d-walk
run(){ local n=$1 s=$SECONDS; shift; touch $T/$n.began; "$@" > $T/$n 2>&1; local c=$?
  printf '%-10s %4d s  %s%s\n' $n $((SECONDS-s)) "$(grep -E '^[a-z ]+:.*(findings|wrong|won|with room)|^play |fights of the leaders' $T/$n | tail -1)" "$([[ $c != 0 ]] && echo "  FAILED ($c)")" | tee -a $T/result; }
( HD_JOBS=8 run scenes tools/play.sh $S ) & R=($!)
( export JOBS=4
  run save python3 tools/check.py save
  run walk python3 tools/check.py walk 3.0 3.19 3.20 4.1 5.4 1.2
  run doors python3 tools/check.py doors 3.0 3.3 4.0 4.3
  (( ${+more[loose]} )) && run loose python3 tools/check.py loose 3.19 3.20 3.21 3.22 3.33 1.2 --frames=1500
  (( ${+more[wild]} )) && run wild python3 tools/check.py wild 3.19 3.20 3.21 3.33 1.0 1.2 --frames=900
  (( ${+more[fights]} )) && run fights python3 tools/check.py fights 16
  (( ${+more[leaders]} )) && run leaders python3 tools/arena.py leaders
  (( ${+more[menu]} )) && run menu python3 tools/check.py menu ) & R+=($!)
( export JOBS=4
  HD_BIN=./build/hd2d-safe run monkey python3 tools/check.py monkey 3.0 3.19 3.3 4.1 5.4 1.2 3.21 6.2
  (( ${+more[hand]} )) && HD_HAND=1 HD_BIN=./build/hd2d-safe run handmonkey python3 tools/check.py monkey 3.0 3.3 5.4 6.2 1.2
  (( ${+more[look]} )) && { run rooms python3 tools/check.py look roomart; run land python3 tools/check.py look landart; }
  (( ${+more[bout]} )) && run bout python3 tools/check.py bout 1.0 1.59 3.22 3.19 --frames=3600
  (( ${+more[hours]} )) && HD_STEADY=hours HD_SHAPE=480x676 run hours python3 tools/check.py steady 3.0 3.1 3.19 1.0   # the light must not jump while the day goes by
  if (( ${+more[steady]} )); then HD_STEADY=flick HD_SHAPE=960x1356 run steady python3 tools/check.py steady 3.0 3.1 3.3 3.19 3.20 --frames=300; fi ) & R+=($!)
for p in $R; do wait $p; done; (( SIM )) && { wait $SP; echo "simulator  $(tail -1 $T/sim)"; [[ $(<$T/sim.code) == 0 ]] || { echo "simulator  WRONG, the app was not seen running:"; tail -4 $T/sim; bad=1; }; }

for f in $T/*.began; do n=${f:t:r}; grep -q "^$n " $T/result || { echo "$n: WRONG, it did not come to its end"; bad=1; }; done
grep -E "WRONG|STUCK|no real-time|does not end|could not go" $T/scenes
# rooms: one room can never be entered alone, that is no fault
grep -vE "findings: none|wrong: none|to look at: none|13 of 13|findings: \{'unreachable': 1\}" $T/result && bad=1; grep -q FAILED $T/result && bad=1
C=$(python3 tools/crashes.py $(( (SECONDS-began)/60+1 ))); echo "crashes    $C" | head -5; [[ $C == *"no crash"* ]] || bad=1
echo "pictures   shots/play/<scene>/sheet.png$( (( SIM )) && echo ', shots/qa/quick.png')"
echo "$( (( bad )) && echo 'SOMETHING IS WRONG' || echo 'nothing wrong')   $(( (SECONDS-began)/60 )) min $(( (SECONDS-began)%60 )) s   details in $T"; exit $bad
