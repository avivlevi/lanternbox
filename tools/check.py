#!/usr/bin/env python3
"""The self-check: plays the game by itself in many areas at once and lists what is wrong.
  check.py walk sets|first|ok|all|3.19 5.4 ...   walks over every kind of ground and looks at every frame
  check.py bout battles                          a real wild fight and a real trainer fight in every area that has them
  check.py edge linked                           every border along its whole length, also over water: does the world look the same from both sides? (HD_ALONE=1 makes the fault on purpose: it must be found)
  check.py cut 3.3 3.6 3.16 3.20 3.25 3.33       cuts down the small trees near a border and walks away over it: do they stay down while one can see the place?
  check.py pop linked                            walks through every open area and over every border: does anything appear out of nothing?
  check.py pace borders                          the same walks at full speed: how long does the slowest picture take?
  check.py look touched                          after a change of the rules: draws only the areas it touches (any check: what has not changed since is not worked out again; --fresh does)
  HD_STEADY=flick HD_SHAPE=960x1356 check.py steady linked     the hero runs about: does anything flash on and off? (HD_CALM=0 makes the fault on purpose)
  HD_STEADY=hours HD_SHAPE=480x676 check.py steady 3.0 3.19     the hero stands still while the day goes by: does the light ever jump?
  HD_STEADY=time HD_SHAPE=1920x2712 JOBS=1 check.py steady 3.0     how long does a picture of the phone's true size take? Run it alone
  check.py list                                  the findings of the last run again
Findings: lifted, jumped, hidden, gone, effect, blink, dark, rebuild, stuck. Pictures and report.json in shots/check/<mode>/ (never committed: they hold game art)."""
import glob,hashlib,json,os,shutil,subprocess,sys,time
from collections import Counter,defaultdict
from concurrent.futures import ThreadPoolExecutor,ProcessPoolExecutor
from PIL import Image,ImageDraw
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'))
import importlib.util
sys.argv,av=[sys.argv[0],'status'],sys.argv[1:]
sys.path.insert(0,'tools'); import shapes, undecided, houses
sys.stdout,out=open(os.devnull,'w'),sys.stdout
spec=importlib.util.spec_from_file_location('pipeline','tools/pipeline.py'); P=importlib.util.module_from_spec(spec); spec.loader.exec_module(P); sys.stdout=out
def room(k): return any(q in str(P.A[k]['sets']) for q in ('4bb4','4d94','50ac'))   # rooms, and the ship below deck
def fromfile(what):   # areas read from his own file: "battles" = with wild creatures or a trainer, "linked" = joined to another area without a door
    import struct
    rom=open('rom/game.gba','rb').read(); u=lambda a:struct.unpack_from('<I',rom,a-0x8000000)[0]; b=lambda a:rom[a-0x8000000]; G=0x083526A8; a=0x083C9CB8; wild=set(); o=[]
    while b(a)!=255:
        if u(a+4) or (what=='creatures' and u(a+8)): wild.add((b(a),b(a+1)))
        a+=20
    if what=='creatures': return [k for k in (f'{g}.{n}' for g,n in sorted(wild)) if k in P.A]
    groups=[u(G+4*i) for i in range(43)]
    for g,q in enumerate(groups):
        for n in range((min([x for x in groups if x>q]+[G])-q)//4):
            m=u(q+4*n); k=f'{g}.{n}'
            if not g or m>>25!=4 or k not in P.A: continue
            ev=u(m+4); t=u(ev+4) if ev else 0; c=u(m+12)
            fight=(g,n) in wild or any(u(t+24*i+16)>>25==4 and struct.unpack_from('<H',rom,t+24*i+12-0x8000000)[0] and b(u(t+24*i+16))==0x5C for i in range(b(ev) if t else 0))
            if fight if what=='battles' else c and u(c): o.append(k)
    return o
def pick(w):
    if w in (['battles'],['linked'],['creatures']): return fromfile(w[0])
    if w==['borders']: return ['3.0','3.1','3.3','3.19','3.20','3.4','3.35','3.42']
    if w==['all']: return list(P.A)
    if w==['touched']: return [d for d in os.listdir('shots/check/look') if d in P.A and os.path.exists(f'shots/check/look/{d}/area.json')]   # whatever was ever drawn; only what a change of the rules or the program touches is drawn again
    if w==['first']: return P.FIRST
    if w==['ok']: return P.S['ok']
    if w==['sets']: return list(dict.fromkeys([max(v,key=lambda k:P.A[k]['w']*P.A[k]['h']) for v in P.sets.values()]+['1.91','2.14','2.20']))   # one of each kind, and the ones full of fog
    if w in (['rooms'],['land']): return [k for k in pick(['sets'])+(['5.4','4.1','4.3'] if w==['rooms'] else []) if k in P.A and room(k)==(w==['rooms'])]
    if w in (['art'],['landart'],['roomart']):   # the fewest areas in which every drawing of the game (outdoors, indoors) is seen
        K=[k for k in P.A if w==['art'] or room(k)==(w==['roomart'])]; T={k:{(P.A[k]['sets'].split('+')[t>=640],t) for t in P.A[k]['tiles']} for k in K}; need={q for v in T.values() for q in v}; o=[]
        while need: b=max(T,key=lambda k:len(T[k]&need)-P.A[k]['w']*P.A[k]['h']/4000); o.append(b); need-=T[b]
        return o
    if w==['weather']: return [k for k in P.A if P.A[k].get('wx',0)>2]
    if w==['doors']: return [k for k in P.A if P.A[k]['warps']]
    return w
_h={}
def sha(*f):   # of files, whatever their date
    k=tuple(f)
    if k not in _h:
        h=hashlib.sha1()
        for x in f: h.update(x.encode()); h.update(open(x,'rb').read() if os.path.exists(x) else b'-')
        _h[k]=h.hexdigest()
    return _h[k]
def key(mode,a,extra):
    """everything a result depends on: the program's source, the models, the game, the rules (for pictures only those of the area's own drawings) and what was asked. Same key, same result: it is not worked out again (--fresh does it anyway)"""
    base=sha(*sorted(glob.glob('src/*')),'build.sh',*sorted(q for q in glob.glob('assets/**',recursive=True) if os.path.isfile(q) and not q.endswith('rules.txt')),'rom/game.gba')
    if 'R' not in _h: _h['R']=[l.split('#')[0].split() for l in open(os.environ.get('HD_RULES','assets/rules.txt')) if l.split('#')[0].strip()]; _h['land']={t for k in P.A if not room(k) for t in str(P.A[k]['sets']).split('+')}
    if mode=='look' and a in P.A:
        T=set(str(P.A[a]['sets']).split('+'))|(_h['land'] if not room(a) else set()); n=lambda q:[int(v) for v in q.split('.')]
        def mine(q):
            if '.' not in q: return q in T
            u=q.split('-'); return not room(a) or n(u[0])<=n(a)<=n(u[-1])
        r=[l for l in _h['R'] if mine(l[0])]
    else: r=_h['R']
    return hashlib.sha1(repr((mode,a,base,r,list(extra),os.environ.get('HD_BIN','./build/hd2d'),sorted((k,v) for k,v in os.environ.items() if k.startswith('HD_') and k!='HD_BIN'))).encode()).hexdigest()
def spelling():
    """cut and slant rules the program would misread without a word (it knows whole numbers only)"""
    import re
    n=r'-?\d+'; one=rf'{n}-{n}([<>]{n})*(\|{n}(-{n})?([<>]{n})*)?'
    for i,l in enumerate(open(os.environ.get('HD_RULES','assets/rules.txt')),1):
        q=l.split('#')[0].split()
        for w,v in zip(q,q[1:]):
            if w in ('cut','slant') and not all(re.fullmatch(rf'[\w.?~]+|[\w.]:{one}',p) for p in v.rstrip('!').split(',')): print(f'rules.txt:{i}: cannot be read: {v}')
def run(mode,areas,extra=(),jobs=int(os.environ.get('JOBS','14')),limit=170):
    fresh='--fresh' in extra; extra=[q for q in extra if q!='--fresh']
    D=f'shots/check/{mode}'; os.makedirs(D,exist_ok=True)
    if mode=='look': spelling()
    if mode=='look' and len(areas)>40 and sum(k in P.A and room(k) for k in areas)*2>len(areas): open(f'{D}/sweep','w').close()   # review.py looks at nothing drawn before the last sweep
    areas=sorted(set(areas),key=lambda k:-(P.A[k]['w']*P.A[k]['h'] if k in P.A else 0))   # the big ones first, so nothing long is left for the end
    B=os.environ.get('HD_BIN','./build/hd2d'); size=lambda k:P.A[k]['w']*P.A[k]['h']+400 if k in P.A else 900
    def read(a):
        o=f'{D}/{a}'; L=[json.loads(l) for f in os.listdir(o) if f.endswith('.jsonl') for l in open(f'{o}/{f}') if l.strip().endswith('}')]
        for q in L:
            if q.get('pic'):
                b=f"{o}/{q['pic']}.bmp"
                if os.path.exists(b): Image.open(b).convert('RGB').save(b[:-3]+'jpg',quality=88); os.remove(b); q['pic']=b[:-3]+'jpg'
        return L
    def known(a):
        try: k,L=json.load(open(f'{D}/{a}/result.json'))
        except (OSError,ValueError): return None
        if k!=key(mode,a,extra) or fresh or (mode=='look' and not os.path.exists(f'{D}/{a}/map.png')): return None
        [os.utime(f'{D}/{a}/{f}') for f in os.listdir(f'{D}/{a}')]; return L   # the date says: this is how it looks now
    old={a:L for a in areas for L in [known(a)] if L is not None}; todo=[a for a in areas if a not in old]
    if old: print(f'{len(old)} areas as before, {len(todo)} worked out again')
    def ends(L): return any(q['kind'] in ('done','unreachable') for q in L)
    def go(group):   # one run of the program does a whole group of areas; if it dies, the ones it did not finish are tried again alone
        for a in group: shutil.rmtree(f'{D}/{a}',ignore_errors=True); os.makedirs(f'{D}/{a}')
        try: r=subprocess.run([B,'--mute','--check',mode,'--each','--areas',','.join(group),'--out',D,*extra],capture_output=True,text=True,timeout=limit); (os.environ.get('HD_RTDBG') and open('build/dbg_'+group[0]+'.txt','w').write(r.stdout)); err='' if r.returncode==0 else f'program ended with {r.returncode}: {(r.stderr or r.stdout)[-300:]}'
        except subprocess.TimeoutExpired: err='took too long'
        out=[]
        for a in group:
            L=read(a)
            if err and not ends(L):
                if len(group)>1: L=go([a])
                else: L.append(dict(area=a,kind='crash',text=err,key='',pic=''))
            elif ends(L): json.dump([key(mode,a,extra),L],open(f'{D}/{a}/result.json','w'))
            out+=L
        return out
    n=min(len(todo),jobs*3); G=[[] for _ in range(n)]
    for a in todo: min(G,key=lambda g:sum(map(size,g))).append(a)
    with ThreadPoolExecutor(jobs) as p: R=[q for L in p.map(go,G) for q in L]
    R+=[q for L in old.values() for q in L]
    json.dump(R,open(f'{D}/report.json','w'),indent=0); return R
KIND='. T W C B t F w V S E O H h H r R L K l M A G X'.replace(' ','')   # letters in the order of KINDS in engine.cpp
COL={'C':(255,120,60),'B':(70,140,255),'w':(170,170,190),'S':(255,80,200),'M':(255,220,60),'A':(90,230,120),'G':(60,160,90),'V':(0,0,0),'X':(120,255,255)}
def one_page(a):
    D=f'shots/check/look/{a}'; t=sha('tools/shapes.py','tools/undecided.py','tools/houses.py','tools/house_ok.txt','tools/flat_ok.txt','tools/block_ok.txt','tools/check.py',D+'/result.json')
    try: k,b=json.load(open(D+'/faults.json'))
    except (OSError,ValueError): k=b=None
    if k==t and not os.path.exists(D+'/map.bmp'): return a,[tuple(q) for q in b]
    if os.path.exists(D+'/area.json') and not os.path.exists(D+'/map.bmp'):   # same pictures, new questions
        J=json.load(open(D+'/area.json')); a,b=a,(shapes.cached(D) if J.get('lab') else land_faults(a))
    else: a,b=draw_page(a)
    if os.path.exists(D): json.dump([t,b],open(D+'/faults.json','w'),default=int)
    return a,b
def land_faults(a): return houses.faults(f'shots/check/look/{a}')+[('sea',x,y,'stands on land, the sea is drawn under it') for x,y in json.load(open(f'shots/check/look/{a}/area.json')).get('sea',[])]+[('lies',x,y,'%s %03x: the foot of the wall behind it is drawn flat on the ground'%t) for x,y,t in undecided.lying(a)]+[('undecided',x,y,'%s %03x'%t) for x,y,t in undecided.unknown(a)[1]]+[('stepped',x,y,n) for x,y,n in undecided.stepped(a)]
def draw_page(a):
    """one page for an area: the original, the same with every dot marked (blue front, green top, pink upright, orange stands on a top), then our pictures of it"""
    D=f'shots/check/look/{a}'
    if not os.path.exists(f'{D}/area.json'): return a,[('missing',0,0,'no picture')]
    V=sorted(f for f in os.listdir(D) if f.startswith('v_')); ims=[Image.open(f'{D}/{f}').convert('RGB') for f in V]; m=Image.open(f'{D}/map.bmp').convert('RGB'); J=json.load(open(f'{D}/area.json')); k=max(1,min(4,900//m.width or 1,1300//m.height or 1)); room=bool(J.get('lab'))
    n=shapes.page(D,k) if room else old_marks(J,m,k); m2=m.resize((m.width*k,m.height*k),Image.NEAREST); bad=shapes.cached(D) if room else land_faults(a)
    t=ImageDraw.Draw(n)
    for q in bad: x,y=q[1]*16*k,q[2]*16*k; t.rectangle((x+1,y+1,x+16*k-2,y+16*k-2),outline=(255,40,40),width=3); t.text((x+3,y+16*k-13),q[0],fill=(255,90,90),stroke_width=1,stroke_fill='black')
    cols=1 if len(ims)<3 else 2; vw=1000 if cols==1 else 720; vh=vw*676//960; rows=(len(ims)+cols-1)//cols; W=m2.width+vw*cols+20; H=max(m2.height*2+30,vh*rows)+20; im=Image.new('RGB',(W,H),(24,24,30)); ImageDraw.Draw(im).text((4,4),f"{a}  sets {J['ts'][0]}+{J['ts'][1]}  {J['w']}x{J['h']}  type {J['type']}",fill='white'); im.paste(n,(0,20)); im.paste(m2,(0,m2.height+30))
    for i,v in enumerate(ims): im.paste(v.resize((vw,vh),Image.LANCZOS),(m2.width+20+i%cols*vw,20+i//cols*vh)); v.save(f'{D}/{V[i][:-4]}.jpg',quality=92); os.remove(f'{D}/{V[i]}')
    for f in os.listdir(D):
        if f.startswith('n_') and f.endswith('.bmp'): Image.open(f'{D}/{f}').convert('RGB').save(f'{D}/{f[:-4]}.jpg',quality=92); os.remove(f'{D}/{f}')
    im.save(f'shots/check/look/{a}.jpg',quality=86); m.save(f'{D}/map.png',compress_level=1); os.remove(f'{D}/map.bmp'); return a,bad
def old_marks(J,m,k):
    n=m.resize((m.width*k,m.height*k),Image.NEAREST); t=ImageDraw.Draw(n); c=16*k
    for i,(tile,solid,beh,kind,el,layer) in enumerate(J['cells']):
        x,y=i%J['w']*c,i//J['w']*c; q=KIND[kind]
        if q!='.': t.rectangle((x+1,y+1,x+c-2,y+c-2),outline=COL.get(q,(255,255,0)),width=1)
        elif solid: t.rectangle((x+1,y+1,x+c-2,y+c-2),outline=(255,0,0),width=2)          # solid, yet it lies flat
        if k>=2: t.text((x+3,y+2),f'{tile:03x}',fill=(255,255,255),stroke_width=1,stroke_fill=(0,0,0)); t.text((x+3,y+c-13),q+(f'{beh:x}' if beh else ''),fill=(255,255,120),stroke_width=1,stroke_fill=(0,0,0))
    return n
def looks(areas):
    with ProcessPoolExecutor(8) as p: R=dict(p.map(one_page,list(dict.fromkeys(areas))))
    n=Counter(q[0] for v in R.values() for q in v); print('shapes:',dict(n) or 'nothing wrong'); json.dump(R,open('shots/check/look/shapes.json','w'))
    for a,v in R.items():
        if v: J=json.load(open(f'shots/check/look/{a}/area.json')) if v[0][0]!='missing' else None; print(f'  {a:6}',' '.join(f"{q[0]}@{q[1]},{q[2]}"+(f":{J['cells'][q[2]*J['w']+q[1]][0]:03x}" if J else '') for q in v)[:300])
def saves(areas):
    """saves inside the game, closes the program, opens it again: the hero must stand where he stood"""
    B=os.environ.get('HD_BIN','./build/hd2d'); D='shots/check/save'; os.makedirs(D,exist_ok=True)
    def one(a):
        f=f'{D}/{a}.sav'; os.makedirs(f'{D}/{a}',exist_ok=True)
        if os.path.exists(f): os.remove(f)
        o=[subprocess.run([B,'--mute','--save',f,'--check',m,'--areas',a,'--out',f'{D}/{a}'],capture_output=True,text=True,timeout=170).stdout for m in ('save','load')]; w=[[l.split(': ',1)[1] for l in x.splitlines() if l.startswith(k)] for x,k in zip(o,('saved','loaded'))]; os.path.exists(f) and os.remove(f); return a,w
    with ThreadPoolExecutor(8) as p: R=list(p.map(one,areas))
    bad=[(a,w) for a,w in R if not w[0] or w[0]!=w[1]]; print(f'save and reopen: {len(R)} places, wrong: {bad or "none"}')
def fights(n):
    """whole fights on autopilot in real time, many seeds and creatures; a fight must end, and end alike in the game; nothing in between keeps the two from hitting each other for long"""
    B=os.environ.get('HD_BIN','./build/hd2d'); S=[f'build/{s}.state' for s in ('bf_field','bf_forest','bf_cave','route1','forest','cave','route3')]; S=[s for s in S if os.path.exists(s)]; M=['4,8','7,12','1,20','25,30','6,45','9,60','150,70','143,50']
    def one(i): r=subprocess.run([B,'--mute','--rt','--bot','--rec','-','--scene',f'{S[i%len(S)]}|{i+1}|0|70|{M[i%8]}:{[16,19,41,74,95,129,130,144][i//3%8]},{5+i*7%60}'],capture_output=True,text=True,timeout=170,env={**os.environ,'HD_APART':'1'}); L=[l for l in r.stdout.splitlines() if l.startswith('scene')]; return i,r.returncode,(L or ['nothing'])[-1]+max([f', apart {l[6:]} s' for l in r.stdout.splitlines() if l.startswith('apart')],default='')
    with ThreadPoolExecutor(8) as p: R=list(p.map(one,range(n)))
    longest=max([float(q[2].split('apart ')[1].split()[0]) for q in R if 'apart ' in q[2]]+[0])
    bad=[q for q in R if q[1] or 'CUT OFF' in q[2] or 'apart ' in q[2] and float(q[2].split('apart ')[1].split()[0])>8 or 'fights 0' in q[2] or q[2]=='nothing']; print(f'fights: {n}, won {sum("won 1" in q[2] for q in R)}, longest kept apart {longest} s, to look at: {bad or "none"}')
def opening(n):
    """fights on the original fight screen: no flat layer may end where the old, narrower screen ended"""
    B=os.environ.get('HD_BIN','./build/hd2d'); S=[s for s in ('encounter','trainer','lass','gymfight','wild','bf_field','bf_forest','bf_cave') if os.path.exists(f'build/{s}.state')]
    def one(i): s=S[i%len(S)]; r=subprocess.run([B,'--mute','--rec','-','--scene',f'build/{s}.state|{i+1}|0|50|'],capture_output=True,text=True,timeout=170,env={**os.environ,'HD_MASH':'1','HD_SEEK':'1'}); return s,r.returncode,[l for l in r.stdout.splitlines() if l.startswith('cut')][:4]
    with ThreadPoolExecutor(8) as p: R=list(p.map(one,range(n)))
    bad=[q for q in R if q[1] or q[2]]; print(f'fights on the original screen: {n}, to look at: {len(bad) or "none"}'); [print('  ',*q) for q in bad]
FLICKER,PHONE=1.0,7.0   # hundredths of the dots that flash while the hero runs (2.4 and more was seen as flicker on the phone); milliseconds on the Mac, whose graphics chip is about twice as fast as the phone's
def show(mode):
    R=json.load(open(f'shots/check/{mode}/report.json')); bad=[q for q in R if q['kind']!='done' and not(q['kind']=='flicker' and q['bad']<FLICKER) and not(q['kind']=='time' and q['p99']<PHONE) and not(q['kind']=='pace' and max(q['border'],q['elsewhere'])<16.7) and not(q['kind']=='hours' and not q['jumps'])]   # a picture lasts 16.7 ms
    if not R: print(f'{mode}: NOTHING WAS CHECKED, does the program know this check?'); sys.exit(1)
    print(f"{mode}: {len({q['area'] for q in R})} areas, {sum(q.get('frames',0) for q in R if q['kind']=='done')} frames, findings: {dict(Counter(q['kind'] for q in bad)) or 'none'}")
    for q in bad: print(f"  {q['area']:6} {q['kind']:8} {q.get('text') or ('%s of 100 dots flash, at worst %s'%(q['bad'],q['worst']) if q['kind']=='flicker' else 'usually %s ms, 99 of 100 pictures under %s'%(q['usual'],q['p99']) if q['kind']=='time' else '') or ('slowest picture %s ms at a border, %s elsewhere'%(q['border'],q['elsewhere']) if q['kind']=='pace' else '')}{'the light jumps %s times, at worst %s of 100 places at minute %s'%(q['jumps'],q['worst'],q['minute']) if q['kind']=='hours' else ''}  {os.path.basename(q.get('pic') or '')}")
    P_=[q for q in bad if q.get('pic')]
    for s in range(0,min(len(P_),48),8):
        im=Image.new('RGB',(1440,360*4),(20,20,24)); t=ImageDraw.Draw(im)
        for i,q in enumerate(P_[s:s+8]): a=Image.open(q['pic']).resize((720,338)); x,y=(i%2)*720,(i//2)*360; im.paste(a,(x,y+20)); t.text((x+4,y+4),f"{q['area']} {q['kind']}: {q['text']}"[:115],fill='white')
        im.save(f'shots/check/{mode}/sheet{s//8}.jpg',quality=85)
if __name__=='__main__':
    m=av[0] if av else 'list'
    if m=='list':
        for d in sorted(os.listdir('shots/check')):
            if os.path.exists(f'shots/check/{d}/report.json'): show(d)
    else:
        w=[b for a in av[1:] if not a.startswith('--') for b in a.split(',')]; t=time.time(); 
        if m=='opening': opening(int(w[0]) if w else 16); print(f'{time.time()-t:.0f} s'); sys.exit()
        if m in('save','fights'): saves(pick(w or ['first'])) if m=='save' else fights(int(w[0]) if w else 48); print(f'{time.time()-t:.0f} s'); sys.exit()
        run(m,pick(w or ['first']),[a for q in av[1:] if q.startswith('--') for a in q.split('=')]); looks(pick(w or ['first'])) if m=='look' else None; show(m); print(f'{time.time()-t:.0f} s')
