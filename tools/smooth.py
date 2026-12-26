#!/usr/bin/env python3
"""usage: tools/smooth.py state [state...]   walks and runs on autopilot and checks every frame: the camera must move by a steady step, the hero must stay still on screen, and characters must not shake against the ground."""
import os,re,subprocess,sys,tempfile
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'))
def one(a):
    s,w=a; env=dict(os.environ,HD_TRACE='1',HD_WALK=w); bmp=tempfile.mktemp(suffix='.bmp')
    t=subprocess.run([os.environ.get('HD_BIN','./build/hd2d'),'--state',f'build/{s}.state','--mute','--size','320x200','--soak','900','--shot',bmp],capture_output=True,text=True,env=env,timeout=100).stdout; os.path.exists(bmp) and os.remove(bmp)
    F=[]
    for l in t.split('\n'):
        m=re.match(r'T (-?\d+) (-?\d+) reg (\d+) (\d+) pos (-?\d+) (-?\d+) map (\S+) light (\S+) \|(.*)',l)
        if m and float(m[8])>.02: F.append((int(m[1]),int(m[2]),int(m[3]),int(m[4]),m[7],[(float(a),float(b),c) for a,b,c in (p.split(',') for p in m[9].split())]))
    steps=Counter(); cam=0; cross=0; shake=0; ex=[]
    for i in range(1,len(F)):
        p,q=F[i-1],F[i]
        d=(q[0]-p[0],q[1]-p[1]); r=[((q[2+k]-p[2+k]+128)%256)-128 for k in (0,1)]
        if p[4]!=q[4]:                                             # walked over into the next area: whole squares only, no half steps
            cross+=1; cam+=any((d[k]-r[k])%16 for k in (0,1)) and max(map(abs,r))<=4; continue
        steps[max(abs(d[0]),abs(d[1]))]+=1
        if d!=tuple(r): cam+=1; ex.append((i,d,tuple(r)))          # the world moved by a different amount than the game's own picture
    # a character that leaves its spot and is back two frames later is shaking (matched to the nearest one of the same size; skipped when the hero itself turns round)
    near=lambda p,L: min((q for q in L if q[2]==p[2] and abs(q[0]-p[0])<=6 and abs(q[1]-p[1])<=6),key=lambda q:abs(q[0]-p[0])+abs(q[1]-p[1]),default=None)
    for i in range(1,len(F)-1):
        a,b,c=F[i-1],F[i],F[i+1]
        if not a[4]==b[4]==c[4] or any((b[k]-a[k])*(c[k]-b[k])<0 for k in (0,1)): continue
        for x in a[5]:
            y=near(x,b[5]); z=y and near(y,c[5])
            if z and any((y[k]-x[k])*(z[k]-y[k])<0 for k in (0,1)): shake+=1; ex.append(('shake',i,x,y,z))
    return f"{s} {'run ' if w=='2' else 'walk'} frames {len(F)} step sizes {dict(sorted(steps.items()))} area changes {cross} camera jumps {cam} shaking characters {shake} {ex[:3]}"
jobs=[(s,w) for s in sys.argv[1:] for w in '12']
with ThreadPoolExecutor(6) as p:
    for r in p.map(one,jobs): print(r)
