#!/usr/bin/env python3
# The ground of a fight as the phone shows it: its real sizes and margins (closed, open wide), all four places (field, forest, rock, hall).
# stripes: rows darker or lighter than the rows around them. hole: sky where ground should be. usage: HD_BIN=./build/hd2d tools/ground.py [keep]
import os,sys,glob,subprocess,tempfile
import numpy as np
from PIL import Image
from concurrent.futures import ThreadPoolExecutor
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'))
BIN=os.environ.get('HD_BIN','./build/hd2d');KEEP='shots/check/ground';os.makedirs(KEEP,exist_ok=True);T=tempfile.mkdtemp()
VIEW={'closed':('1398x2034','72,180,72,936'),'wide':('1902x1338','40,40,40,500')};NAME=['field','forest','rock','hall']
def one(job):
    view,k=job;size,inset=VIEW[view];n=f'{NAME[k]}-{view}'
    subprocess.run([BIN,'--mute','--size',size,'--inset',inset,'--rec','-','--stills','150','--shot',f'{T}/{n}','--scene','build/encounter.state|1|0|5|'],env=dict(os.environ,HD_MASH='1',HD_SEEK='1',HD_ARENA=str(k)),stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,timeout=120)
    f=sorted(glob.glob(f'{T}/{n}_*.bmp'))
    if not f: return n,['no picture']
    im=Image.open(f[-1]).convert('RGB');im.save(f'{KEEP}/{n}.png');a=np.asarray(im).astype(float);H=a.shape[0]
    for q in f: os.remove(q)
    g=a[H-int(inset.split(',')[3])+20:H-4];m=np.median(g.sum(2),1);up,mid,dn=m[:-12],m[6:-6],m[12:]        # below the text panel there is only ground
    # a stripe is narrow: both sides, six rows away, agree with each other and not with the row. The edge of a floor tile is a step, not a stripe
    d=np.where(np.abs(up-dn)<8,np.minimum(np.abs(mid-up),np.abs(mid-dn)),0);rows=int((d>7).sum());out=[]
    if rows>8: out.append(f'stripes: {rows} rows, up to {d.max():.0f}')
    if k<3:
        hole=float(((g[...,2]>g[...,1]*.95)&(g.sum(2)>240)).mean())        # grass, earth and sand are never as blue as they are green, the sky is
        if hole>.004: out.append(f'hole: {hole*100:.1f}% of the ground has the colour of the sky')
    return n,out
if __name__=='__main__':
    bad=0
    with ThreadPoolExecutor(4) as p:
        for n,o in p.map(one,[(v,k) for v in VIEW for k in range(4)]):
            bad+=bool(o);[print(f'{n}: {x}') for x in o]
    print(f"ground of the fights: 8 pictures, to look at: {bad or 'none'}")
