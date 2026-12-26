#!/usr/bin/env python3
"""Every finding of the shape checks, once per drawing instead of once per place, and only those nobody has looked at yet.
A finding is either repaired or written into tools/looked_ok.txt; nothing can drown in a long list any more.
A note counts only for the shape that was looked at: when a later change makes something else out of the drawing, it is open again.
  review.py [KIND …]              what is open, by kind
  review.py sheet OUT.png KIND …  original beside ours for each open finding, with its number
  review.py ok KIND n,n-n         these were looked at and are fine (numbers of the last sheet)
  review.py places OUT.png        all kinds together, as few pictures as possible: each shows a piece of a room with several open drawings (framed)
                                  PART=16-31 draws only those, PART=all draws everything into OUT0.png, OUT1.png … of 16 pictures each
  review.py okplaces n,n-n        what is framed in these pictures is fine (numbers of the last "places")
  review.py prune                 forgets every note whose shape does not occur any more: if an old fault ever comes back, it is open again
There is no "all", and only what has been drawn since the last change can be noted: look at the picture first, then name the numbers.
"""
import sys,os,json,subprocess,hashlib
from concurrent.futures import ProcessPoolExecutor
import numpy as np
os.chdir(os.path.dirname(os.path.abspath(__file__))+'/..');sys.path.insert(0,'tools')
import shapes
LOOK=os.environ.get('LOOK','shots/check/look')+'/';OK='tools/looked_ok.txt';LAST='shots/check/review.json';PLACES='shots/check/places.json';SHEET='shots/check/sheet.json'
def shape(r,x,y):
    """a short name for what has been made of this square: which dots are front, top or floor, how high and how far back"""
    s=(slice(y*16,y*16+16),slice(x*16,x*16+16));L=r.L[s]
    if r.geo is None: return '0'
    g=r.geo[s];on=L>0;Y=np.where(on,np.round(g[...,0]),0).astype(np.int16);Z=np.where(on,np.round((g[...,1]-y*16)/2),0).astype(np.int16)
    return hashlib.md5(L.astype(np.int16).tobytes()+Y.tobytes()+Z.tobytes()).hexdigest()[:5]
def one(a):
    try: f=shapes.cached(LOOK+a);r=shapes.load(LOOK+a);J=r.J
    except Exception as e: return []
    w=J['w'];out=[]
    for k,x,y,t in f:
        n=J['cells'][y*w+x][0];out.append((k,f"{J['ts'][0 if n<640 else 1]}:{n:03x}",a,x,y,t,shape(r,x,y)))
    return out
def okay():
    s={}
    for l in open(OK) if os.path.exists(OK) else []:
        q=l.split('#')[0].split()
        if q and q[0]=='afloat' and '#' not in l: continue   # a figure sunk into a stool was once ticked away among many others: such a note counts only with its reason
        for t in q[1:]: n,_,h=t.partition('=');s.setdefault((q[0],n),set()).update(h.split(',') if h else ['*'])
    return s
def note(L):
    """L: findings; every shape in which the drawing occurs is noted"""
    for q in L:
        if q['kind']=='afloat': print(f"afloat {q['tile']}={','.join(q['shapes'])}  # why is this right?   <- not noted: write this line into {OK} by hand, with the reason")
    L=[q for q in L if q['kind']!='afloat']
    c=[(q['kind'],f"{q['tile']}={','.join(q['shapes'])}") for q in L]
    with open(OK,'a') as f:
        for k in sorted({q[0] for q in c}):
            t=[q[1] for q in c if q[0]==k]
            for i in range(0,len(t),8): f.write(k+' '+' '.join(t[i:i+8])+'\n')
    print(len(c),'noted')
def gather(everything=False):
    since=os.path.getmtime(LOOK+'sweep') if os.path.exists(LOOK+'sweep') else 0   # what the last sweep did not draw again shows an older program: not looked at
    A=[a for a in os.listdir(LOOK) if a[0].isdigit() and not a.startswith('0.') and os.path.exists(LOOK+a+'/area.json') and (os.path.getmtime(LOOK+a+'/area.json')>=since or not json.load(open(LOOK+a+'/area.json'))['indoor'])];d={};ok={} if everything else okay()
    with ProcessPoolExecutor(8) as ex:
        for l in ex.map(one,sorted(A,key=lambda a:[int(v) for v in a.split('.')]),chunksize=8):
            for k,t,a,x,y,w,h in l:
                o=ok.get((k,t),())
                if h not in o and '*' not in o: d.setdefault((k,t),[]).append((a,x,y,w,h))
    return [dict(kind=k,tile=t,n=len(v),area=v[0][0],x=v[0][1],y=v[0][2],text=v[0][3],shapes=sorted({p[4] for p in v}),all=[p[:3] for p in v]) for (k,t),v in sorted(d.items())]
def prune():
    now={}
    for q in gather(True): now.setdefault((q['kind'],q['tile']),set()).update(q['shapes'])
    o=[];had=kept=0
    for l in open(OK):
        q=l.split('#')[0].split();c=' #'+l.partition('#')[2].rstrip('\n') if '#' in l else ''
        if not q: o.append(l.rstrip('\n'));continue
        w=[]
        for t in q[1:]:
            n,_,h=t.partition('=');H=h.split(',') if h else [];k=[x for x in H if x in now.get((q[0],n),())];had+=len(H) or 1;kept+=len(k) if H else 1
            if k or not H: w.append(n+('='+','.join(k) if k else ''))
        if w: o.append(q[0]+' '+' '.join(w)+c)
    open(OK,'w').write('\n'.join(o)+'\n');print(f'{had-kept} of {had} notes were about shapes that are gone')
def nums(s,n):
    """n: the numbers that were drawn"""
    if s=='all': sys.exit('name the numbers you have looked at')
    o=[]
    for p in s.split(','): a,_,b=p.partition('-');o+=range(int(a),int(b or a)+1)
    bad=[i for i in o if i not in n]
    if bad: sys.exit(f'never drawn, so never looked at: {bad}')
    return o
def cover(L,w=4,h=2):
    """as few pieces of rooms as possible that show every open drawing at least once"""
    import pairs
    at={}
    for i,q in enumerate(L):
        for a,x,y in q['all']: at.setdefault(a,[]).append((x,y,i))
    left=set(range(len(L)));P=[];C=[]
    for a,v in at.items():
        for x,y in {(p[0],p[1]) for p in v}: C.append((a,x,y,{i for X,Y,i in v if abs(X-x)<=w and abs(Y-y)<=h},pairs.best(a,x+.5,y+.5) is not None))
    while left:
        b=max(C,key=lambda c:(len(c[3]&left)*(1 if c[4] else .2)));g=b[3]&left
        if not g: break
        left-=g;P.append(dict(area=b[0],x=b[1],y=b[2],what=sorted(g)))
    return sorted(P,key=lambda p:([int(v) for v in p['area'].split('.')],p['y'],p['x']))
if __name__=='__main__':
    a=sys.argv[1:]
    if a and a[0]=='ok':
        L=[q for q in json.load(open(LAST)) if q['kind']==a[1]];S=json.load(open(SHEET)) if os.path.exists(SHEET) else {};note([L[i] for i in nums(a[2],S.get(a[1],[]))]);sys.exit()
    if a==['prune']: prune();sys.exit()
    if a and a[0]=='okplaces':
        L=json.load(open(LAST));P=json.load(open(PLACES));note([L[i] for n in nums(a[1],P['drawn']) for i in P['P'][n]['what']]);sys.exit()
    if a and a[0]=='stamp':   # old notes without a shape: they count for what the drawings look like now
        ok=okay();L=[q for q in gather(True) if '*' in ok.get((q['kind'],q['tile']),())];os.remove(OK);note(L);sys.exit()
    L=gather();same=os.path.exists(LAST) and json.load(open(LAST))==json.loads(json.dumps(L));json.dump(L,open(LAST,'w'))
    for f in (SHEET,PLACES):
        if os.path.exists(f) and not same: os.remove(f)   # something has changed: what was drawn before no longer counts
    part=os.environ.get('PART','0-15');lo,hi=(0,10**6) if part=='all' else [int(v) for v in part.split('-')]
    if a and a[0]=='places':
        import pairs
        from PIL import ImageDraw
        P=cover(L);old=json.load(open(PLACES)) if os.path.exists(PLACES) else {};had=old['drawn'] if old.get('P')==json.loads(json.dumps(P)) else []   # drawn in parts: they add up as long as the list is the same
        json.dump(dict(P=P,drawn=sorted(set(had)|set(list(range(len(P)))[lo:hi+1]))),open(PLACES,'w'));o=[];print(len(L),'open findings in',len(P),'pictures');W,H,S=420,290,9.5
        for n,p in list(enumerate(P))[lo:hi+1]:
            i=pairs.pair(p['area'],p['x']+.5,p['y']+.5,S,W,H,f"{n}: {p['area']} {p['x']},{p['y']}");d=ImageDraw.Draw(i);c=W/S;sq={}
            for q in p['what']:
                for A,x,y in L[q]['all']:
                    if A==p['area']: sq.setdefault((x,y),set()).add(L[q]['kind'])
            for (x,y),k in sq.items():
                X,Y=W/2+(x-p['x']-.5)*c,14+H/2+(y-p['y']-.5)*c
                if 0<=X<W-8 and 14<=Y<H: d.rectangle((X,Y,min(W-1,X+c-1),Y+c-1),outline='red');d.text((X+2,Y),' '.join(t[:2] for t in sorted(k)),fill='red')
            o.append(i);print(n,p['area'],f"{p['x']},{p['y']}",' '.join(f"{L[q]['kind']}:{L[q]['tile']}" for q in p['what'])[:150])
        if part=='all':
            for k in range(0,len(o),16): pairs.sheet(o[k:k+16],a[1].replace('.png',f'{k//16}.png'),2)
        elif o: pairs.sheet(o,a[1],2)
    elif a and a[0]=='sheet':
        size=os.environ.get('SIZE','5');json.dump({k:list(range(sum(p['kind']==k for p in L)))[lo:hi+1] for k in a[2:]},open(SHEET,'w'))
        for k in a[2:]:
            q=[p for p in L if p['kind']==k]
            for i,p in enumerate(q[lo:hi+1],lo): print(i,p['tile'],p['area'],f"{p['x']},{p['y']}",'x'+str(p['n']),p['text'])
            subprocess.run([sys.executable,'tools/pairs.py',a[1]]+[f"{p['area']}:{p['x']},{p['y']},{size}" for p in q[lo:hi+1]])
    else:
        c={}
        for p in L: c.setdefault(p['kind'],[]).append(p)
        for k,v in sorted(c.items(),key=lambda q:len(q[1])): print(f'{k:9} {len(v):4} drawings, {sum(p["n"] for p in v):4} places')
        for k in a:
            for i,p in enumerate(c.get(k,[])): print(i,p['tile'],p['area'],f"{p['x']},{p['y']}",'x'+str(p['n']),p['text'])
