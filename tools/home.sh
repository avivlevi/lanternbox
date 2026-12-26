#!/bin/zsh
# usage: tools/home.sh state   the app's "Main screen" in the simulated Duo, one start for each step: the menu, the question, the list, the way back. Pictures: shots/qa/home_*.png
[[ -n $SIMLOCK_HELD ]] || exec "${0:A:h}/simlock" run --device "$(tail -1 "${0:A:h}/../build/simid")" -- "${0:A}" "$@"
cd "${0:A:h}/.."; ID=$(tail -1 build/simid); B=io.github.avivlevi.lanternbox; D=$(xcrun simctl get_app_container $ID $B data); S="$D/Library/Application Support"; mkdir -p "$S" shots/qa; rm -f "$S"/kept.state*(N) "$D/Documents/log.txt"
cp build/$1.state "$S/resume.state"
go(){ xcrun simctl terminate $ID $B 2>/dev/null; SIMCTL_CHILD_LB_KEYS=_9 xcrun simctl launch $ID $B >/dev/null; sleep ${W:-12}; xcrun simctl io $ID screenshot --display=1 shots/qa/home_$1.png >/dev/null 2>&1; }
SIMCTL_CHILD_LB_HOME=ask go ask; SIMCTL_CHILD_LB_HOME=go go list; ls "$S" | grep kept; SIMCTL_CHILD_LB_MENU=1 go menu; SIMCTL_CHILD_LB_HOME=back go back; ls "$S" | grep kept
xcrun simctl terminate $ID $B 2>/dev/null; grep "main screen\|kept\|way back" "$D/Documents/log.txt"
