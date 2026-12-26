#!/usr/bin/env python3
"""dots.py area x,y [x,y ...] : what the builder made of every dot of these squares (after `check.py look area`).
Per dot: '.' floor, a letter for the height of a top (0-9a-z..., 36 and more = '#'), and lower case 'f' line below = front. Two blocks per square: kind and height."""
import sys, json, array, os
LOOK=os.environ.get("LOOK","shots/check/look")   # LOOK=folder: an older set of pictures
area=sys.argv[1]; J=json.load(open(f'{LOOK}/{area}/area.json')); w=J['w']*16
g=array.array('f'); g.frombytes(open(f'{LOOK}/{area}/area.geo','rb').read())
D='0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ'
for a in sys.argv[2:]:
    x,y=map(int,a.split(',')); print(f'--- {area} {x},{y} drawing {J["cells"][y*J["w"]+x][0]:x}   left: kind (F front, T top, . floor), middle: height, right: how near')
    for r in range(16):
        k=h=n=''
        for c in range(16):
            i=(y*16+r)*w+x*16+c; l=J['lab'][i]; k+='.' if not l else 'F' if g[i*3+2]==0 else 'T'
            v=int(round(g[i*3])); h+='.' if not l else D[max(0,min(v,61))]; z=int(round(g[i*3+1]-(y*16+r))); n+='.' if not l else D[max(0,min(z,61))]
        print(f'{r:2}',k,h,n)
