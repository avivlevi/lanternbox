#!/usr/bin/env python3
"""Several versions of a repair at once, side by side: one look instead of one round each.
  try.py FILE AREA:x,y[,size] ...   FILE holds the versions: a line "== name", below it lines as in assets/rules.txt ("- line" takes a line of the file away)
                                    -> shots/try/sheet.png: original | now | every version, a row per place; and in words what each version changes
  try.py keep FILE name             writes that version into assets/rules.txt and draws every area again that it touches (check.py look touched)
All versions are drawn at the same time from their own rule files (HD_RULES); assets/rules.txt stays as it is until "keep"."""
import os,shutil,subprocess,sys,time
from concurrent.futures import ProcessPoolExecutor,ThreadPoolExecutor
import numpy as np
from PIL import Image,ImageDraw
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')); sys.path.insert(0,'tools')
import pairs,shapes
R='assets/rules.txt'; O='shots/try'; B=os.environ.get('HD_BIN','./build/hd2d-look')
def versions(f):
    V={}; n=None
    for l in open(f):
        if l.startswith('=='): n=l[2:].strip(); V[n]=[]
        elif n and l.strip(): V[n].append(l.rstrip('\n'))
    return V
def rules(v):
    away={l[1:].strip() for l in v if l.startswith('-')}; old=[l for l in open(R).read().splitlines() if l.strip() not in away]; return '\n'.join(old+[l for l in v if not l.startswith('-')])+'\n'
def draw(job):
    n,text,areas=job; d=f'{O}/{n}'; shutil.rmtree(d,ignore_errors=True); [os.makedirs(f'{d}/{a}') for a in areas]; open(f'{d}/rules.txt','w').write(text)
    r=subprocess.run([B,'--mute','--check','look','--each','--areas',','.join(areas),'--out',d],capture_output=True,text=True,timeout=100,env={**os.environ,'HD_RULES':f'{d}/rules.txt'}); said=[l for l in (r.stdout+r.stderr).splitlines() if l.startswith('rules:')]
    for a in areas:
        for f in os.listdir(f'{d}/{a}'):
            if f.endswith('.bmp'): Image.open(f'{d}/{a}/{f}').convert('RGB').save(f'{d}/{a}/{f[:-4]}'+('.png' if f=='map.bmp' else '.jpg'),**({'compress_level':1} if f=='map.bmp' else {'quality':92})); os.remove(f'{d}/{a}/{f}')
    return n,said,{a:shapes.faults(f'{d}/{a}') for a in areas}
def cut(folder,a,x,y,size,W,H):
    pairs.D=folder+'/'; pairs._v={}; return pairs.pair(a,x+.5,y+.5,size,W,H,'')
def main():
    if sys.argv[1]=='keep':
        V=versions(sys.argv[2])[sys.argv[3]]; t=rules(V); open(R,'w').write(t); sys.exit(subprocess.run([sys.executable,'tools/check.py','look','touched'],env={**os.environ,'HD_BIN':B}).returncode)
    t0=time.time(); V=versions(sys.argv[1]); P=[]
    for q in sys.argv[2:]: a,p=q.split(':'); v=[float(c) for c in p.split(',')]; P.append((a,v[0],v[1],v[2] if len(v)>2 else 4))
    areas=list(dict.fromkeys(p[0] for p in P)); J=[('now',open(R).read(),areas)]+[(n,rules(v),areas) for n,v in V.items()]
    with ProcessPoolExecutor(8) as p: D={n:(s,f) for n,s,f in p.map(draw,J)}
    W,H=(300,210) if len(J)>4 else (400,280); im=Image.new('RGB',((W+4)*(len(J)+1),(H+16)*len(P)),(40,0,60)); t=ImageDraw.Draw(im)
    for r,(a,x,y,s) in enumerate(P):
        for c,(n,_,_) in enumerate(J):
            i=cut(f'{O}/{n}',a,x,y,s,W,H)
            if not c: im.paste(i.crop((0,14,W,14+H)),(0,r*(H+16)+15)); t.text((2,r*(H+16)+1),f'{a}:{x:g},{y:g}',fill='yellow')
            im.paste(i.crop((W+2,14,2*W+2,14+H)),((c+1)*(W+4),r*(H+16)+15)); t.text(((c+1)*(W+4)+2,r*(H+16)+1),n,fill='yellow')
    im.save(f'{O}/sheet.png')
    for n,_,_ in J[1:]:
        said,F=D[n]; w=[]
        for a in areas:
            g0,g1=(np.fromfile(f'{O}/{k}/{a}/area.geo',np.float32) for k in ('now',n)); L=[shapes.load(f'{O}/{k}/{a}') for k in ('now',n)]
            d=np.abs(L[0].geo-L[1].geo).max(2)>.5; d|=L[0].L!=L[1].L; Q=sorted({(int(x)//16,int(y)//16) for y,x in np.argwhere(d)}); w.append(f"{a}: {int(d.sum())} dots in "+(' '.join('%d,%d'%q for q in Q[:14])+(' ...' if len(Q)>14 else '') or 'nothing'))
            k0,k1=({(f[0],f[1],f[2]) for f in X[a]} for X in (D['now'][1],F)); new,gone=k1-k0,k0-k1
            if new: w.append('  NEW findings '+' '.join('%s@%d,%d'%q for q in sorted(new)))
            if gone: w.append('  gone '+' '.join('%s@%d,%d'%q for q in sorted(gone)))
        print(f'{n}: '+'; '.join(w)); [print('   ',l) for l in said]
    print(f'{O}/sheet.png  {time.time()-t0:.1f} s')
if __name__=='__main__': main()
