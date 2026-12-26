#!/bin/zsh
# usage: tools/duo.sh sheet state ["key,script"] [seconds] ["closed tall wide laptop book"]   folds the simulated Duo for real and pictures the app closed, open tall, open wide, half folded both ways (software drawing: slow, layout only)
[[ -n $SIMLOCK_HELD ]] || exec "${0:A:h}/simlock" run --device "$(tail -1 "${0:A:h}/../build/simid")" -- "${0:A}" "$@"
cd "${0:A:h}/.."; ID=$(tail -1 build/simid); B=io.github.avivlevi.lanternbox; H=(hinge -d $ID); D=$(xcrun simctl get_app_container $ID $B data); mkdir -p "$D/Library/Application Support"; T=$(mktemp -d)
go(){ xcrun simctl terminate $ID $B 2>/dev/null; $H orient $2 >/dev/null 2>&1; $H $3 >/dev/null 2>&1; sleep 1; cp build/$S.state "$D/Library/Application Support/resume.state"; rm -f "$D/Documents/log.txt"; SIMCTL_CHILD_LB_KEYS="$K" xcrun simctl launch $ID $B >/dev/null; sleep $W; $H screenshot $T/$1.png >/dev/null 2>&1; echo "$1: $(grep 'LB fit' "$D/Documents/log.txt" | tail -1)  frames $(grep -c 'LB frame' "$D/Documents/log.txt")"; }
S=$2; K="${3:-_9}"; W=${4:-6}
P=" ${5:-closed tall wide laptop book} "
[[ $P == *" closed "* ]] && go 0closed portrait close; [[ $P == *" tall "* ]] && go 1tall landscape-left open; [[ $P == *" wide "* ]] && go 2wide portrait open; [[ $P == *" laptop "* ]] && go 3laptop landscape-left 110; [[ $P == *" book "* ]] && go 4book portrait 110; $H close >/dev/null 2>&1; xcrun simctl terminate $ID $B 2>/dev/null
python3 - $T shots/qa/$1.png <<'P'
import sys,glob
from PIL import Image
im=Image.new('RGB',(3000,1310),(90,90,90)); x=0; y=0
for n,f in enumerate(sorted(glob.glob(sys.argv[1]+'/*.png'))):
    a=Image.open(f).convert('RGB'); a=a.resize((int(a.width*650/a.height),650),Image.LANCZOS)
    if n==3: x=0;y=660
    im.paste(a,(x,y)); x+=a.width+10
im.crop((0,0,2300,1310)).save(sys.argv[2])
P
