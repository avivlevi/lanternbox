#!/bin/zsh
# usage: tools/scenes.sh sheet_name "name|state|time|keys" ...   captures all scenes at once, then tiles them into one picture
cd "${0:A:h}/.."; out=$1; shift; mkdir -p shots/qa; names=(); pids=()
for s in "$@"; do f=("${(@s:|:)s}"); names+=$f[1]
  ( ./build/hd2d --state build/$f[2].state --time $f[3] --keys "$f[4]" --shot shots/qa/$f[1].bmp >shots/qa/$f[1].log 2>&1 ) & pids+=$!
  (( ${#pids} == 4 )) && { wait $pids; pids=() }
done
(( ${#pids} )) && wait $pids
grep -HvE "UNSUPPORTED" shots/qa/${^names}.log | sed 's|shots/qa/||'
python3 - $out $names <<'P'
import sys
from PIL import Image,ImageDraw
o,*n=sys.argv[1:];r=(len(n)+1)//2;im=Image.new('RGB',(1600,510*r));d=ImageDraw.Draw(im)
for i,k in enumerate(n):
    a=Image.open(f'shots/qa/{k}.bmp').convert('RGB').resize((800,500),Image.LANCZOS);x,y=(i%2)*800,(i//2)*510;im.paste(a,(x,y+10));d.text((x+4,y),k,fill='white')
im.save(f'shots/qa/{o}.png')
P
