#!/bin/zsh
# usage: tools/ui.sh [name ...]   pictures of the game's own screens in the modern look, one sheet: shots/qa/ui.png. To be LOOKED AT after every change of src/modern.h, src/letters.h or src/fightui.h.
cd "${0:A:h}/.."; T=$(mktemp -d); typeset -A K; ord=(); add(){ ord+=$1; K[$1]="$2|$3"; }
M="S3 _40"; B="$M D3 _20 D3 _20 A3 _150"; P="$M D3 _20 A3 _150"; W="L20 _20 U8 _10 A3 _200"; N="A3 _90 A3 _90 A3 _90 A3 _90 A3 _150"
add menu ui_kit "$M"; add dex ui_kit "$M A3 _200 A3 _200"; add bag ui_kit "$B"; add bagask ui_kit "$B A3 _40"; add bagmove ui_kit "$B D3 _2"; add team ui_kit "$P"; add teamask ui_kit "$P A3 _40"; add info ui_kit "$P A3 _40 A3 _200"; add skills ui_kit "$P A3 _40 A3 _200 R3 _80"; add moves ui_kit "$P A3 _40 A3 _200 R3 _60 R3 _80"; add movedet ui_kit "$P A3 _40 A3 _200 R3 _60 R3 _80 A3 _60 D3 _40"
add machine ui_kit "$B R3 _60 D3 _20 D3 _20 A3 _60 A3 _250 A3 _60"; add berries ui_kit "$B R3 _60 D3 _20 D3 _20 D3 _20 A3 _60 A3 _250"; add card ui_kit "$M D3 _20 D3 _20 D3 _20 A3 _250"; add talk trainer "_700"; add shop ui_mart "$W A3 _250"; add buy ui_mart "$W A3 _250 D3 _20 A3 _200"; add box ui_pc "L20 _20 U8 _10 A3 _120 A3 _120 A3 _200 A3 _200 A3 _200 D4 _30 A3 _300"
add fight ui_fight "_20 A3 _400"; add attacks ui_fight "_20 A3 _400 A3 _30"; add newname ui_new "$N s3 _60"
for t in 1,2,3,4 5,6,7,8 10,11,12,13 14,15,16,17; do add types$t ui_kit "$P D3 _25 D3 _25 A3 _40 A3 _200 R3 _60 R3 _80"; done   # every type label
n=(${@:-$ord}); i=0; for a in $n; do p=(${(s:|:)K[$a]}); ( [[ $a == types* ]] && export HD_TYPES=${a#types}; ${HD_BIN:-./build/hd2d} --mute --state build/$p[1].state --keys "$p[2]" --size 900x600 --shot $T/$a.bmp >/dev/null 2>&1 ) & (( ++i % 6 == 0 )) && wait; done; wait
python3 - $T $n <<'P'
import sys,os
from PIL import Image
T=sys.argv[1];n=sys.argv[2:];c=4;w=500;h=333;o=Image.new('RGB',(c*w,h*((len(n)+c-1)//c)));os.makedirs('shots/qa',exist_ok=True)
for i,a in enumerate(n):
    f=f'{T}/{a}.bmp'
    if os.path.exists(f):o.paste(Image.open(f).resize((w,h),1),(i%c*w,i//c*h))
    else:print('no picture of',a)
o.save('shots/qa/ui.png');print(len(n),'screens: shots/qa/ui.png')
P
