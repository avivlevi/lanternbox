"""Drawings of a set enlarged with a row and column ruler, to write exact "rows" rules.
   zoom.py out.png set num[,num...][/num[,num...]] ...     each argument is one group: "," puts squares side by side, "/" starts the next row"""
import sys,json,glob
from PIL import Image,ImageDraw
out,ts=sys.argv[1:3]; k=11; U={}
want={int(t,16) for g in sys.argv[3:] for r in g.split('/') for t in r.split(',')}
for f in glob.glob('shots/check/look/*/area.json'):
    if want<=U.keys(): break
    J=json.load(open(f))
    if ts not in J['ts']: continue
    im=None
    for i,c in enumerate(J['cells']):
        if c[0] in want and c[0] not in U and (J['ts'][1] if c[0]>=640 else J['ts'][0])==ts or (c[0] in want and c[0] not in U and c[0]<640):
            im=im or Image.open(f.replace('area.json','map.png')).convert('RGB'); X,Y=i%J['w']*16,i//J['w']*16; U[c[0]]=im.crop((X,Y,X+16,Y+16))
G=[[[int(t,16) for t in r.split(',')] for r in g.split('/')] for g in sys.argv[3:]]
s=16*k; size=lambda g:(max(map(len,g))*s+34,len(g)*s+34); x=y=H=0; P=[]
for g in G:
    w,h=size(g)
    if x+w>1690: x,y,H=0,y+H,0
    P.append((x,y)); x+=w; H=max(H,h)
o=Image.new('RGB',(1690,y+H),(40,0,60)); d=ImageDraw.Draw(o)
for g,(x,y) in zip(G,P):
    x+=22; y+=24
    for r,row in enumerate(g):
        for q in range(0,16,2): d.text((x-14,y+r*s+q*k-1),str(q),fill='yellow')
        for c,t in enumerate(row):
            if t in U: o.paste(U[t].resize((s,s),0),(x+c*s,y+r*s))
            if r==0:
                for q in range(0,16,2): d.text((x+c*s+q*k,y-11),str(q),fill='cyan')
            for q in range(0,17,2): d.line((x+c*s,y+r*s+q*k,x+c*s+s,y+r*s+q*k),fill=(255,0,255) if q%16==0 else (120,60,120)); d.line((x+c*s+q*k,y+r*s,x+c*s+q*k,y+r*s+s),fill=(255,0,255) if q%16==0 else (120,60,120))
            d.text((x+c*s+4,y+r*s+3),f'{t:03x}',fill='red')
o.save(out); print(o.size,'missing',[f'{t:03x}' for t in want-U.keys()])
