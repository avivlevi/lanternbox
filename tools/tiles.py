"""All drawings of one tile set as they are used in an area: number, kind letter, o = walkable, how often.
   tiles.py out.png set area [zoom]"""
import sys,json
from PIL import Image,ImageDraw
out,ts,a=sys.argv[1:4]; k=int(sys.argv[4]) if len(sys.argv)>4 else 3
D=f'shots/check/look/{a}/'; J=json.load(open(D+'area.json')); m=Image.open(D+'map.png').convert('RGB'); w=J['w']; KIND='.TWCBtFwVSEOHhHrRLKlMAGX'; U={}
for i,c in enumerate(J['cells']):
    if (J['ts'][1] if c[0]>=640 else J['ts'][0])==ts: U.setdefault(c[0],[0,i,c])[0]+=1
L=sorted(U.items()); n=1640//(16*k+4); s=16*k+4; o=Image.new('RGB',(n*s,(len(L)+n-1)//n*(s+22)),(40,0,60)); d=ImageDraw.Draw(o)
for q,(t,(c,i,e)) in enumerate(L):
    x,y=q%n*s,q//n*(s+22); X,Y=i%w*16,i//w*16; o.paste(m.crop((X,Y,X+16,Y+16)).resize((16*k,16*k),0),(x,y+22)); d.text((x,y),f"{t:03x}{KIND[e[3]]}{'' if e[1] else 'o'}\nx{c}",fill='yellow')
o.save(out); print(o.size,len(L))
