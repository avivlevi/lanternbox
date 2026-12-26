#!/bin/zsh
# plays written scenes as on the phone: modern windows, real-time fights, creatures. usage: tools/play.sh [scene...]   (nothing named = all of tools/play, about a minute and a half)
# Each scene gets ${HD_SHOTS:-shots/play}/<scene>/sheet.png (ours beside the original), to be LOOKED AT; by itself it only finds: STUCK, WRONG (a real-time fight where none belongs, or none), a crash.
cd "${0:A:h}/.."; L=($@); (( $#L )) || L=(tools/play/[^_]*.txt(:t:r)); B=${HD_BIN:-./build/hd2d-walk}
one(){ local n=$1 d=${HD_SHOTS:-shots/play}/$1; rm -rf $d; mkdir -p $d; HD_PLAY=tools/play/$n.txt timeout 150 $B --mute --check play --out $d > $d/out.txt 2>&1; local c=$?; (( c )) && echo "line 0: WRONG, ended with $c" >> $d/out.txt
python3 - $d <<'P'
import sys,glob
from PIL import Image
d=sys.argv[1];F=sorted(glob.glob(d+'/*.bmp'));c=3;w,h=600,282
if F:
    o=Image.new('RGB',(c*w,h*((len(F)+c-1)//c)))
    for i,f in enumerate(F):o.paste(Image.open(f).convert('RGB').resize((w,h)),(i%c*w,i//c*h))
    o.save(d+'/sheet.png')
P
}
for n in $L; do while (( ${#jobstates} >= ${HD_JOBS:-6} )); do sleep .2; done; one $n & done; wait
bad=0; for n in $L; do R=$(grep -E "STUCK|WRONG|could not go|no grass|nobody|unknown|does not end|no real-time" ${HD_SHOTS:-shots/play}/$n/out.txt) && { bad=$((bad+1)); echo "$n: $R"; }; done
echo "play  $#L scenes, wrong: $([[ $bad == 0 ]] && echo none || echo $bad)"
