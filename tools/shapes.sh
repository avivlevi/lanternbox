#!/bin/zsh
# usage: tools/shapes.sh sheet worldstate battlestate   draws the phone's screen shapes (closed, open tall, open wide) on the Mac at 2x, with the free area the touch buttons leave
cd "${0:A:h}/.."; T=$(mktemp -d); K="_200 A4 _150 A4 _150"
s(){ ./build/hd2d --state build/$1.state --mute --keys "$2" --size $3 --inset $4 --shot $T/$5.bmp >/dev/null 2>&1; }
s $2 _30 932x1356 12,184,12,616 0 & s $2 _30 1338x1902 12,104,12,618 1 & s $2 _30 1902x1338 12,104,12,578 2 & wait
s $3 "$K" 932x1356 12,184,12,616 3 & s $3 "$K" 1338x1902 12,104,12,618 4 & s $3 "$K" 1902x1338 12,104,12,578 5 & wait
python3 - $T shots/qa/$1.png <<'P'
import sys
from PIL import Image
im=Image.new('RGB',(2000,1410),(60,60,60)); x=0
for i in range(6):
    if i==3: x=0
    a=Image.open(f'{sys.argv[1]}/{i}.bmp').convert('RGB'); a=a.resize((int(a.width*700/a.height),700),Image.LANCZOS); im.paste(a,(x,0 if i<3 else 710)); x+=a.width+10
im.crop((0,0,x,1410)).save(sys.argv[2])
P
