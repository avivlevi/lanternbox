#!/usr/bin/env python3
"""Area pipeline: turns "does this part of the game look right?" into a repeatable loop.
  scan first|next|all|3.1 6.0 ...   visit areas, picture them in 3D next to the original, list doubtful tiles
  ok 3.1 6.0 ...                    mark areas as looked at and approved
  status                            how much of the whole game is covered
Fixes go in assets/rules.txt (no code). Pictures land in shots/pipeline/, progress in tools/pipeline_status.json. Needs rom/game.gba."""
import json,os,struct,subprocess,sys
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from PIL import Image,ImageDraw
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'))
OUT='shots/pipeline'; DB='tools/pipeline_status.json'; START='build/after.state'
FIRST='3.0 3.19 3.1 3.41 3.20 1.0 3.2 3.21 4.0 4.1 4.3 5.0 5.2 5.3 5.4 15.0 6.0 6.1 6.2 6.4'.split()
d=open('rom/game.gba','rb').read(); r32=lambda a:struct.unpack_from('<I',d,a-0x08000000)[0]; r16=lambda a:struct.unpack_from('<H',d,a-0x08000000)[0]; ok=lambda a:0x08000000<=a<0x09000000
def areas():
    T=0x083526A8; g=[]
    while ok(r32(T+4*len(g))): g.append(r32(T+4*len(g)))
    out={}
    for i,p in enumerate(g):
        end=min([q for q in g if q>p]+[T])
        for n in range((end-p)//4):
            h=r32(p+4*n)
            if not ok(h) or not ok(r32(h)): break
            L=r32(h); ev=r32(h+4); o=r32(L+12)-0x08000000; out[f'{i}.{n}']=dict(tiles=sorted({(d[o+2*q]|d[o+2*q+1]<<8)&0x3ff for q in range(r32(L)*r32(L+4))}),w=r32(L),h=r32(L+4),sets=f'{r32(L+16)&0xffff:04x}+{r32(L+20)&0xffff:04x}',warps=d[ev-0x08000000+1] if ok(ev) else 0,wx=d[h-0x08000000+0x16])
    return out
def run(*a): return subprocess.run(a,capture_output=True,text=True,timeout=60).stdout
def state(k):
    s=f'build/area_{k}.state'
    if not os.path.exists(s): run('./build/probe','rom/game.gba',f'shots/probe/x_{k}','0',f"T{k}.{0 if A[k]['warps'] else 255} B8 _60",START,s)
    return s
def shoot(j): k,i,a=j; f=f'{OUT}/{k}_{i}.bmp'; run('./build/hd2d','--state',f'build/area_{k}.state','--keys','_30','--size','960x600','--shot',f,*a); return Image.open(f).convert('RGB').resize((640,400),Image.LANCZOS) if os.path.exists(f) else Image.new('RGB',(640,400))
def scan(keys):
    os.makedirs(OUT,exist_ok=True)
    with ThreadPoolExecutor(6) as p: list(p.map(state,keys))
    jobs=[]
    for k in keys:
        w,h=A[k]['w'],A[k]['h']; far=[(0,0)]+[(x,z) for z,x in ((-9,0),(0,-13),(0,13)) if (h>12 if x==0 else w>18)]
        jobs+=[(k,'orig',['--classic'])]+[(k,i,['--pan',f'{x},{z}']+(['--report',f'{OUT}/{k}.json'] if i==0 else [])) for i,(x,z) in enumerate(far)]
    with ThreadPoolExecutor(4) as p: pics=list(p.map(shoot,jobs))
    by=defaultdict(list)
    for j,im in zip(jobs,pics): by[j[0]].append(im)
    for k in keys:
        try: rep=json.load(open(f'{OUT}/{k}.json'))
        except Exception: rep=dict(map='?',doubts=[['','no 3D picture was made',1]])
        note=[f'{t}: {why} x{n}' for t,why,n in rep['doubts']]; ims=by[k]; H=400*((len(ims)+1)//2); im=Image.new('RGB',(1280,H+24+14*((len(note)+1)//2)),(24,24,30)); t=ImageDraw.Draw(im)
        t.text((6,6),f"{k}  sets {A[k]['sets']}  {A[k]['w']}x{A[k]['h']}   first picture = original",fill='white')
        for i,a in enumerate(ims): im.paste(a,((i%2)*640,24+(i//2)*400))
        for i,s in enumerate(note): t.text((6+640*(i%2),26+H+14*(i//2)),s,fill=(255,190,90))
        im.save(f'{OUT}/{k}.png')
        S['seen'][k]=dict(sets=A[k]['sets'],reached=rep['map']==k,doubts=sum(n for *_,n in rep['doubts'])); print(k,A[k]['sets'],'reached' if rep['map']==k else 'NOT REACHED',f'{len(note)} doubtful tiles')
        for i in ('orig',0,1,2,3):
            f=f'{OUT}/{k}_{i}.bmp'; os.path.exists(f) and os.remove(f)
A=areas(); S=json.load(open(DB)) if os.path.exists(DB) else dict(seen={},ok=[])
c,rest=(sys.argv[1:2] or ['status'])[0],sys.argv[2:]
sets=defaultdict(list)
for k,v in A.items(): sets[v['sets']].append(k)
done={A[k]['sets'] for k in S['ok']}
if c=='scan':
    if rest==['first']: rest=FIRST
    elif rest==['all']: rest=[max(v,key=lambda k:A[k]['w']*A[k]['h']) for v in sets.values()]
    elif rest==['next']: rest=[max(v,key=lambda k:A[k]['w']*A[k]['h']) for s,v in sorted(sets.items(),key=lambda q:-len(q[1])) if s not in done][:6]
    scan(rest)
elif c=='ok': S['ok']=sorted(set(S['ok'])|set(rest))
if c in ('scan','ok'):   # nobody else writes: other tools load this file from many processes at once
    json.dump(S,open(DB+'.new','w'),indent=0,sort_keys=True); os.replace(DB+'.new',DB)
done={A[k]['sets'] for k in S['ok']}; cov=sum(len(sets[s]) for s in done)
print(f"{len(S['ok'])} areas approved; their art covers {cov} of {len(A)} areas ({len(done)} of {len(sets)} art sets)")
