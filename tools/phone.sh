#!/bin/zsh
# usage: tools/phone.sh state "keys,comma,separated" seconds out   runs the phone app in its own simulator and pictures both screens (software drawing: slow, layout only)
[[ -n $SIMLOCK_HELD ]] || exec "${0:A:h}/simlock" run --device "$(tail -1 "${0:A:h}/../build/simid")" -- "${0:A}" "$@"
cd "${0:A:h}/.."; ID=$(tail -1 build/simid); B=io.github.avivlevi.lanternbox; xcrun simctl terminate $ID $B 2>/dev/null; sleep .5
D=$(xcrun simctl get_app_container $ID $B data); mkdir -p "$D/Library/Application Support"; cp build/$1.state "$D/Library/Application Support/resume.state"
rm -f "$D/Documents/log.txt"
SIMCTL_CHILD_LB_KEYS="${2:-_9}" xcrun simctl launch $ID $B >/dev/null; sleep $3
for n in 1 3; do xcrun simctl io $ID screenshot --display=$n shots/qa/$4_$n.png >/dev/null 2>&1; done
wc -l < "$D/Documents/log.txt"; tail -1 "$D/Documents/log.txt" 2>/dev/null
