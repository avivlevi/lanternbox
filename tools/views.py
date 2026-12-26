#!/usr/bin/env python3
"""views.py OUT AREA:x,y[,height] …: the same square in every photo of the check that shows it (tools/pairs.py shows only the nearest one)."""
import sys,os,numpy as np
from PIL import Image,ImageDraw
D=os.environ.get('LOOK','shots/check/look')+'/';R=[]
for q in sys.argv[2:]:
    a,_,p=q.partition(':');p=[float(v) for v in p.split(',')]+[0];n=0
    for l in open(D+a+'/views.txt'):
        t=l.split();m=np.array(t[1:17],float).reshape(4,4).T;v=m@np.array([p[0]+.5,p[2]/16,p[1]+.5,1])
        f=next((g for g in (f'{D}{a}/n{t[0][1:]}.jpg',f'{D}{a}/{t[0]}.jpg',f'{D}{a}/n{t[0][1:]}.bmp',f'{D}{a}/{t[0]}.bmp') if os.path.exists(g)),None)
        if not f or v[3]<=0 or abs(v[0]/v[3])>.98 or abs(v[1]/v[3])>.98: continue
        I=Image.open(f).convert('RGB');x=(v[0]/v[3]*.5+.5)*I.width;y=(.5-v[1]/v[3]*.5)*I.height;s=I.width/11
        c=I.crop((int(x-s),int(y-s*.7),int(x+s),int(y+s*.7))).resize((480,336),Image.LANCZOS);ImageDraw.Draw(c).text((4,2),f'{q} {t[0]}',fill='yellow',stroke_width=2,stroke_fill='black');R.append(c);n+=1
    if not n: print(q,'is in no photo')
if R:
    k=4;o=Image.new('RGB',(484*k,340*((len(R)+k-1)//k)))
    for i,c in enumerate(R): o.paste(c,(i%k*484,i//k*340))
    o.save(sys.argv[1]);print(sys.argv[1],o.size)
