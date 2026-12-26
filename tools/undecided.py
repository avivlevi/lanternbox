"""Outdoors: solid squares that no kind and no rule decided about: they lie flat ('.') or became a plain block ('B', right for buildings only).
Everything seen by eye and found right is listed in tools/block_ok.txt; whatever is not there is reported by check.py look as "undecided".
   undecided.py page out.png [areas...]   one picture of every connected group with something unknown in it, numbered
   undecided.py test                       does the check still find a sunk column and an unknown drawing (needs photos of 3.4 and 3.8)
   undecided.py ok [areas...] [--not N,N]  put all drawings of these groups on the list, except those of the groups N"""
import os,sys,json
from PIL import Image,ImageDraw
D='shots/check/look/'; KIND='.TWCBtFwVSEOHhHrRLKlMAGX'; OK='tools/block_ok.txt'
def known():
    s=set()
    if os.path.exists(OK):
        for l in open(OK):
            if l.startswith(('step ','lies ')): continue
            v=l.split('#')[0].split()
            for t in v[1:]: a,_,b=t.partition('-'); s|={(v[0],n) for n in range(int(a,16),int(b or a,16)+1)}
    return s
def water(J,i): return KIND[J['cells'][i][3]]=='W'
def unknown(a,ok=None):
    """squares of an area nobody has looked at: [(x,y,(set,tile))]"""
    ok=known() if ok is None else ok; J=json.load(open(D+a+'/area.json')); w=J['w']
    if J['ts'][0]!='4a94' or 'lab' in J and J['lab']: return J,[]
    v=[]
    for i,c in enumerate(J['cells']):
        k=KIND[c[3]]; key=(J['ts'][1] if c[0]>=640 else J['ts'][0],c[0])
        if ((k=='.' and c[1]) or k=='B') and key not in ok: v.append((i%w,i//w,key))
    return J,v
def stepped(a,J=None):
    """buildings whose columns stand on different lines although their roof runs on without a border: [(x,y,columns differ by)]"""
    J=J or json.load(open(D+a+'/area.json')); B=J.get('base') or []; w,h=J['w'],J['h']; out=[]
    if not B: return out
    fine={t for l in open(OK) if l.startswith('step ') for t in l.split('#')[0].split()[1:]} if os.path.exists(OK) else set()   # two buildings side by side that only look like one
    P=Image.open(D+a+('/map.png' if os.path.exists(D+a+'/map.png') else '/map.bmp')).convert('RGB').load()
    for x in range(w-1):
        run=[]
        for y in range(h+1):
            i=y*w+x; bad=False
            if y<h and B[i]>=0 and B[i+1]>=0 and B[i]!=B[i+1] and min(B[i],B[i+1])-y>=1:
                jump=lambda c: sum(sum(abs(p-q) for p,q in zip(P[c,y*16+r],P[c+1,y*16+r])) for r in range(16))/16; c=x*16+15
                bad=J['cells'][i][0]==J['cells'][i+1][0] or jump(c)<=1.3*max([46]+[jump(c+q) for q in (-4,-3,-2,-1,1,2,3,4)])   # no bigger than the jumps inside the pattern of the roof
            if bad: run.append(y)
            elif run:
                if len(run)>=2 and f'{a}:{x}' not in fine: out.append((x,run[0],B[run[0]*w+x]-B[run[0]*w+x+1]))
                run=[]
    return out
GROUND={1,8,9,10,11,16,17}   # grass
def lying(a,J=None):
    """squares drawn flat on the ground although the wall right behind them goes on in their drawing: the foot of a house front, with its sign, on the floor: [(x,y,(set,tile))]"""
    J=J or json.load(open(D+a+'/area.json')); w,h=J['w'],J['h']; out=[]; C=J['cells']
    if J['ts'][0]!='4a94' or J.get('lab'): return out
    ok={(v[1],int(t,16)) for l in open(OK) if l.startswith('lies ') for v in [l.split('#')[0].split()] for t in v[2:]}
    P=Image.open(D+a+('/map.png' if os.path.exists(D+a+'/map.png') else '/map.bmp')).convert('RGB').load()
    for y in range(1,h):
        for x in range(w):
            i=y*w+x
            if KIND[C[i][3]]!='.' or KIND[C[i-w][3]]!='B' or not C[i-w][1]: continue
            key=(J['ts'][1] if C[i][0]>=640 else J['ts'][0],C[i][0])
            if key in ok: continue
            if key[0]=='4a94' and key[1] in GROUND: continue
            wall={P[x*16+q,y*16-r] for q in range(16) for r in range(1,17)}
            if sum(sum(P[x*16+q,y*16+r] in wall for q in range(16))>=10 for r in range(8))>=6: out.append((x,y,key))
    return out
def groups(areas):
    ok=known(); seen=set(); G=[]
    for a in areas:
        if not os.path.exists(D+a+'/area.json'): continue
        J,v=unknown(a,ok); w,h=J['w'],J['h']; new={(x,y):t for x,y,t in v}; solid={(i%w,i//w) for i,c in enumerate(J['cells']) if (KIND[c[3]]=='.' and c[1]) or KIND[c[3]]=='B'}; done=set()
        for p in new:
            if p in done: continue
            q=[p]; done.add(p)
            for x,y in q:
                for n in ((x+1,y),(x-1,y),(x,y+1),(x,y-1)):
                    if n in solid and n not in done: done.add(n); q.append(n)
            t={new[c] for c in q if c in new}
            if t-seen: seen|=t; G.append((a,min(x for x,y in q),min(y for x,y in q),max(x for x,y in q)+1,max(y for x,y in q)+1,t))
    return G
def test():
    """does the check still see what it once missed? A door column that sinks in, a drawing nobody looked at, on real maps"""
    J=json.load(open(D+'3.4/area.json')); w=J['w']; col=18
    for y in range(J['h']):
        if J['base'][y*w+col]==6: J['base'][y*w+col]=5
    a={q[0] for q in stepped('3.4',J)}; ok=known(); b=unknown('3.8',{k for k in ok if k!=('4b6c',0x2b1)})[1]; c=unknown('3.8',ok)[1]+stepped('3.8')
    r=[('a sunk door column',{17,18}<=a),('an unknown drawing',len(b)>=1),('nothing where all is right',not c)]
    J=json.load(open(D+'3.3/area.json')); w=J['w']
    for c in J['cells']:
        if c[0] in (0x158,0x159,0x15d,0x15e): c[3]=0
    f={q[2][1] for q in lying('3.3',J)}; r+=[('the foot of a wall on the floor',{0x158,0x159,0x15d,0x15e}<=f),('no wall on the floor now',not lying('3.3'))]
    for t,v in r: print('ok    ' if v else 'MISSED',t)
    return all(v for _,v in r)
if __name__=='__main__':
    m=sys.argv[1]; no=set()
    if m=='test': sys.exit(0 if test() else 1)
    if '--not' in sys.argv: i=sys.argv.index('--not'); no={int(n) for n in sys.argv[i+1].split(',')}; del sys.argv[i:i+2]
    A=sys.argv[3 if m=='page' else 2:] or sorted(d for d in os.listdir(D) if os.path.isdir(D+d)); G=groups(A)
    if m=='ok':
        L={}
        for n,g in enumerate(G):
            if n in no: continue
            for s,t in g[5]: L.setdefault((s,g[0]),set()).add(t)
        with open(OK,'a') as f:
            for (s,a),t in sorted(L.items()): f.write(s+' '+' '.join('%03x'%q for q in sorted(t))+f'   # {a}\n')
        print(sum(len(t) for t in L.values()),'drawings added')
    else:
        S=150; n=12; print(len(G),'groups',sum(len(g[5]) for g in G),'drawings'); o=Image.new('RGB',(n*S,max(1,(len(G)+n-1)//n)*(S+14)),(40,0,60)); d=ImageDraw.Draw(o)
        for k,(a,x0,y0,x1,y1,t) in enumerate(G):
            i=Image.open(D+a+'/map.png').convert('RGB').crop((x0*16-16,y0*16-16,x1*16+16,y1*16+16)); i.thumbnail((S-4,S-2)); f=max(1,min((S-4)//i.width,(S-2)//i.height)); i=i.resize((i.width*f,i.height*f),0); o.paste(i,(k%n*S,k//n*(S+14)+14)); d.text((k%n*S,k//n*(S+14)),f'{k}: {a} {x0},{y0} {min(t)[1]:03x}',fill='yellow')
        o.save(sys.argv[2]); print(o.size)
