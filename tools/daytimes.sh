#!/bin/zsh
# usage: tools/daytimes.sh [state...]   a whole day in one sheet for each place: shots/day_<state>.png, to be looked at (bright enough? no jump between neighbours?)
cd "${0:A:h}/.."; mkdir -p shots; M=(2 9 10 11 20 34 35 36 40 44 44.8 45.2 46 52 58 58.8 59.2 60.5); B=${HD_BIN:-./build/hd2d}
for s in ${@:-town forest route1}; do
  for m in $M; do while (( ${#jobstates} >= 6 )); do sleep .05; done; $B --state build/$s.state --mute --size 640x420 --clock $m --shot shots/_d_${s}_$m.bmp >/dev/null 2>&1 & done; wait
  python3 - $s $M <<'P'
import sys
from PIL import Image,ImageDraw,ImageStat
s,*M=sys.argv[1:];o=Image.new('RGB',(6*400,3*263));d=ImageDraw.Draw(o);l=[]
for i,m in enumerate(M):
    a=Image.open(f'shots/_d_{s}_{m}.bmp').convert('RGB');l.append(round(ImageStat.Stat(a.convert('L')).mean[0]));o.paste(a.resize((400,263)),(i%6*400,i//6*263));d.text((i%6*400+5,i//6*263+4),m,fill='white')
o.save(f'shots/day_{s}.png');print(s,'brightness',*[f'{m}:{x}' for m,x in zip(M,l)])
P
done; rm -f shots/_d_*
