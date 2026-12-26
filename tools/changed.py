"""What a change of rules or code did to the look of the whole game: every square that stands differently or looks different, before and after.
   changed.py OLD NEW OUT [AREA...]     OLD and NEW are two folders shots/check/look; writes OUT0.png, OUT1.png ... (original | before | after), one picture
   for each place, the biggest changes first. Two squares of the same drawing in the same kind of place are shown once."""
import sys,os,json
import numpy as np
from PIL import Image,ImageDraw
sys.path.insert(0,'tools'); import shapes,pairs
def grey(p): return np.asarray(Image.open(p).convert('RGB').resize((Image.open(p).width//2,Image.open(p).height//2),Image.BOX)).astype(int)
def squares(old,new):
    """squares of the area whose dots stand elsewhere"""
    a,b=shapes.load(old),shapes.load(new)
    if a.w!=b.w or a.h!=b.h or a.geo is None or b.geo is None: return b,[]
    d=(np.abs(a.geo-b.geo).max(2)>.3)|((a.L>0)!=(b.L>0)); n=d.reshape(b.h,16,b.w,16).sum((1,3)); return b,[(int(n[y,x]),x,y) for y in range(b.h) for x in range(b.w) if n[y,x]>3]
def main(old,new,out,areas):
    G=[]
    for a in areas or sorted(set(os.listdir(old))&set(os.listdir(new))):
        o,n=old+'/'+a,new+'/'+a
        if not(os.path.exists(o+'/area.geo') and os.path.exists(n+'/area.geo')) or open(o+'/area.geo','rb').read()==open(n+'/area.geo','rb').read(): continue
        r,q=squares(o,n); left={(x,y):k for k,x,y in q}
        while left:                                            # neighbours that changed belong together
            s=[left and next(iter(left))]; g=[]
            while s:
                p=s.pop()
                if p in left: g.append((left.pop(p),)+p); s+=[(p[0]+i,p[1]+j) for i in(-1,0,1) for j in(-1,0,1)]
            key=(r.J['ts'][1],tuple(sorted({int(r.tile[y,x]) for _,x,y in g}))); G.append((sum(k for k,_,_ in g),a,g,key))
    seen={}; 
    for t in sorted(G,key=lambda t:-t[0]): seen.setdefault(t[3],[]).append(t)
    P=[]; print(len(G),'places changed in',len({t[1] for t in G}),'areas,',len(seen),'different ones')
    for i,(key,L) in enumerate(seen.items()):
        n,a,g,_=L[0]; xs=[x for _,x,_ in g]; ys=[y for _,_,y in g]; x,y=(min(xs)+max(xs)+1)/2,(min(ys)+max(ys)+1)/2; z=max(4,min(14,max(max(xs)-min(xs)+1,(max(ys)-min(ys)+1)*1.4)+2.5))
        print(f"{i:3d} {a:6s} {min(xs)},{min(ys)}-{max(xs)},{max(ys)} {n:5d} dots, {len(L)} places  drawings",' '.join('%03x'%t for t in key[1])[:90]); T=[]
        for D in (old,new):
            pairs.D=D+'/'; pairs._v.clear()
            try: T.append(pairs.pair(a,x,y,z,280,200,f'{i}: {a} {min(xs)},{min(ys)}'))
            except Exception as e: T.append(Image.new('RGB',(564,214)))
        o=Image.new('RGB',(846,214)); o.paste(T[0],(0,0)); o.paste(T[1].crop((282,0,564,214)),(566,0)); P.append(o)
    for k in range(0,len(P),14): pairs.sheet(P[k:k+14],f'{out}{k//14}.png',2)
if __name__=='__main__': main(sys.argv[1],sys.argv[2],sys.argv[3],sys.argv[4:])
