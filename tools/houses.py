"""Do the houses stand as they are drawn? The original paints them over the ground: in the corners of their squares lies grass or path, round their walls a thin grey shadow. None of that may stand up in the air
as a part of the house. Asks the original drawing alone what is ground (it is reached from outside through the colours of the ground), and compares with what really stands there (area.house, written by check.py look).
  patch    ground or water of the drawing stands on a house: a green or grey corner on a roof, a jagged edge along a wall
  shadow   the grey shadow the original paints round a house stands up as a strip of the wall
  gap      a part of the house's drawing is nowhere on the house
  hangs    the foot of a front hangs in the air, though the drawing has ground right below it
usage: tools/houses.py [folder] AREA ...   (the known ones: tools/shapes.py known)"""
import json,os,sys
import numpy as np
from collections import deque
from scipy import ndimage as nd
from PIL import Image
LINE,SHADE=0x424a6b,0x7b7b84;FOUR=[[0,1,0],[1,1,1],[0,1,0]]
def load(D):
    if not os.path.exists(D+'/area.house'): raise SystemExit('no measurements in '+D)
    J=json.load(open(D+'/area.json'));w,h=J['w'],J['h'];C=np.array([[c[0],c[1],c[3]] for c in J['cells']]).reshape(h,w,3);p=D+'/map.png' if os.path.exists(D+'/map.png') else D+'/map.bmp';I=np.asarray(Image.open(p).convert('RGB')).astype(int)
    on=np.zeros((h*16,w*16),np.uint8);low=np.full((h,w*16),999)
    for l in open(D+'/area.house'):
        q=l.split();x,y=int(q[0]),int(q[1]);on[y*16:y*16+16,x*16:x*16+16]=(np.frombuffer(q[2].encode(),np.uint8)-48).reshape(16,16);low[y,x*16:x*16+16]=[int(v) for v in q[3:19]]
    return J,C,I[...,0]<<16|I[...,1]<<8|I[...,2],on,low
def outside(C,K):
    """for every dot of a house: 0 ground seen from outside, 1..3 the shadow beside it, 99 the house"""
    h,w=C.shape[:2];kind,solid=C[...,2],C[...,1];B=np.kron(kind==4,np.ones((16,16),bool));S={}
    dark=np.maximum(np.maximum(K>>16,K>>8&255),K&255)<0x78
    def near(c):
        s=set();y,x=c
        for b in(-1,0,1):
            for a in(-1,0,1):
                Y,X=y+b,x+a
                if 0<=Y<h and 0<=X<w and kind[Y,X]==0 and not solid[Y,X] and dark[Y*16:Y*16+16,X*16:X*16+16].sum()<=3 and (K[Y*16:Y*16+16,X*16:X*16+16]==SHADE).sum()<=24: s|=set(np.unique(K[Y*16:Y*16+16,X*16:X*16+16]).tolist())
        return s-{SHADE,LINE,0}
    def ground(y,x):
        c=(y//16,x//16)
        if c not in S: S[c]=near(c)
        return int(K[y,x]) in S[c]
    D=np.full(B.shape,99);Q=deque();out=nd.binary_dilation(~B,FOUR)&B
    for y,x in zip(*np.nonzero(out)):
        if ground(y,x): D[y,x]=0;Q.append((y,x))
    while Q:
        y,x=Q.popleft()
        for b,a in((y+1,x),(y-1,x),(y,x+1),(y,x-1)):
            if 0<=b<B.shape[0] and 0<=a<B.shape[1] and B[b,a] and D[b,a] and ground(b,a): D[b,a]=0;Q.append((b,a))
    for cy,cx in zip(*np.nonzero(kind==4)):   # a square in the middle of a house that would nearly vanish only has the colours of the ground
        c=D[cy*16:cy*16+16,cx*16:cx*16+16]
        if cy and kind[cy-1,cx]==4 and (c==0).sum()>150: c[:]=99
    rim=(~B)|(D==0)
    for d in(1,2,3): rim=nd.binary_dilation(rim,FOUR)&B&(K==SHADE)|rim;D[rim&(D==99)&B]=d
    return D,B
def faults(D):
    J,C,K,on,low=load(D)
    if J['indoor']: return []
    d,B=outside(C,K);out=[]
    def groups(m,least,name,say):
        l,n=nd.label(m,np.ones((3,3)))
        for i,s in enumerate(nd.find_objects(l)):
            c=(l[s]==i+1).sum()
            if c>=least(l[s]==i+1): out.append((name,(s[1].start+s[1].stop)//32,(s[0].start+s[0].stop)//32,say%c))
    groups((d==0)&(on==1),lambda m:8,'patch','%d dots of ground stand on the house')
    dark=(np.maximum(np.maximum(K>>16,K>>8&255),K&255)<0x78)&(K>0);back=nd.binary_dilation(dark,np.ones((1,7)))   # a real shadow lies outside a dark outline; where the grey is the outline itself it belongs to the house
    groups((d>0)&(d<9)&(on==1)&back,lambda m:20 if m.shape[0]>=10 or m.shape[1]<6 else 999,'shadow','%d dots of the painted shadow stand on the wall')
    kind=C[...,2];roof=np.zeros(B.shape,bool)   # in the first square of a roof whatever lies above its outline is behind the house
    for y,x in zip(*np.nonzero(kind==4)):
        if y and kind[y-1,x]==4: continue
        o=on[y*16:y*16+16,x*16:x*16+16]
        for q in range(16):
            r=np.nonzero(o[:,q]==1)[0];roof[y*16:y*16+(r[0] if len(r) else 16),x*16+q]=True
    groups((d==99)&(on!=1)&B&~roof&~np.kron(C[...,1]==0,np.ones((16,16),bool)),lambda m:14 if m.shape[0]>2 else 999,'gap','%d dots of the house are missing')
    h,w=C.shape[:2];kind=C[...,2]
    for y in range(h):
        for x in range(w):
            if kind[y,x]!=4: continue
            c=d[y*16:y*16+16,x*16:x*16+16];under=(c[-1]<9)if y+1>=h or kind[y+1,x]!=0 else np.ones(16,bool)
            foot=(c[-4:]<9).any(0)&under&(c<99).any(0);l=low[y,x*16:x*16+16];bad=foot&(l<999)&(l>5)&~np.array([(c[:,q]==0).sum()>8 for q in range(16)])
            if bad.sum()>=8: out.append(('hangs',x,y,'the foot of the front is %d dots above the ground'%int(np.median(l[bad]))))
    return out
OK='tools/house_ok.txt'
def noted():
    """places somebody looked at, original beside ours: area kind x,y dots"""
    return {(q[0],q[1],q[2]):int(q[3]) for q in (l.split('#')[0].split() for l in (open(OK) if os.path.exists(OK) else [])) if len(q)>3}
def size(f): return int(''.join(c for c in f[3].split(' dots')[0] if c.isdigit()) or 0)
def one(D):
    a=os.path.basename(D)
    try: return a,faults(D)
    except (Exception,SystemExit) as e: return a,[('broken',0,0,str(e))]
def every(R='shots/check/look'):
    """what is open in all the outdoor areas that were drawn: a note counts only as long as the finding does not grow"""
    from concurrent.futures import ProcessPoolExecutor
    N=noted();A=[R+'/'+a for a in sorted(os.listdir(R)) if a[0].isdigit() and not a.startswith('0.') and os.path.exists(f'{R}/{a}/area.house')]
    with ProcessPoolExecutor(8) as p: F=dict(p.map(one,A))
    return len(A),[(a,)+tuple(f) for a,l in F.items() for f in l if size(f)>N.get((a,f[0],f'{f[1]},{f[2]}'),-9)+4]
if __name__=='__main__':
    a=sys.argv[1:];R='shots/check/look'
    if a==['open']:
        n,F=every()
        for f in F: print(*f)
        print(f'houses: {n} areas, open findings: {len(F)}');sys.exit()
    if a and '/' in a[0]: R=a.pop(0)
    for q in a:
        for f in faults(R+'/'+q): print(q,*f)
