"""Finds things in a room that look wrong, without asking the builder what it meant. It looks at three things only: the original drawing, where every dot
of it really stands in space (area.geo) and the photos. Used by check.py look; `python3 tools/shapes.py known` tests the checks themselves on faults that a person marked.
  flat     a closed drawing that has no height          broken   an even surface or a straight edge that jumps in the middle
  painted  the same, on top of a table or a counter     spike    a sliver that sticks out above both its sides
  tall     higher than the walls of the room            line     a long thin strip that stands on the floor
  cut      the outline runs through one even colour     dirty    a wall or a top that is darker in the photo than its colour should be
  ragged   crumbs beside a thing, or bits of it left on the floor
  stuck    dots of the floor or the carpet lifted together with a thing
  folded   an edge that runs across a top               covered  a strip over the floor that the drawing does not have
  lying    the upper part of a standing thing lies on the floor
  box      a piece of plain floor stands up
  step     the back wall jumps forward
  board    something wide that has only a front
  hole     black where the drawing is not
  lip      the rim of a top lies on the floor behind it
  hollow   a wall or a thing without a back: from the side one sees into it (area.back)
  fallen   the end of a top goes on in the same colour on the floor beside it
  sunk     a seat one can walk onto that has no height
  drop     right below the foot of a front another, lower front begins: the upper part of a thing was taken for the wall
  slit     a few dots of floor in the middle of a top
  higher   a piece of the outer wall is higher than the wall beside it
  buried   floor one walks on that a nearer wall hides from the camera
  nosteps  a staircase that goes up without steps, or one that goes down and stands up like a block
  left     dots in the colours of a thing lie on the floor beside it
  glued    the upper end of a thing stayed on the wall behind it as a flat picture
  brim     a line of floor along the edge of a high top was lifted with it
  teeth    a straight edge stands high and lies low by turns
  behind   the far end of a top lies on the floor behind it: the same colours go on there, and the floor has nothing like it
  basin    a big area of one colour lies at the height of the floor inside a high rim: a roof or a table top that sank
  afloat   a person or a thing whose feet touch nothing (area.feet)
  hop      whoever steps on this square is lifted, but there is nothing under the feet"""
import json,os,sys
import numpy as np
from scipy import ndimage as nd
from PIL import Image,ImageDraw
TINT={1:(60,110,255),2:(60,220,90),4:(255,70,200),5:(160,160,180),6:(255,160,40)}
class Room: pass
def load(D):
    r=Room();J=r.J=json.load(open(D+'/area.json'));r.D=D;p=D+('/map.png' if os.path.exists(D+'/map.png') else '/map.bmp');M=r.M=np.asarray(Image.open(p).convert('RGB')).astype(int);r.w,r.h=J['w'],J['h'];W,H=r.w*16,r.h*16
    L=np.frombuffer(J.get('lab','').encode(),dtype=np.uint8)-48 if J.get('lab') else np.zeros(W*H,np.uint8);r.L=L.reshape(H,W);r.lum=(M*[.3,.59,.11]).sum(2)
    g=np.fromfile(D+'/area.geo',np.float32) if os.path.exists(D+'/area.geo') else np.zeros(0,np.float32);r.geo=g.reshape(H,W,3) if g.size==W*H*3 else None
    c=np.array([[q[0],q[1],q[2],q[3]] for q in J['cells']]).reshape(r.h,r.w,4);r.tile,r.solid,r.beh,r.kind=c[...,0],c[...,1],c[...,2],c[...,3];return r
def page(D,k=3):
    r=load(D);J,M,L=r.J,r.M,r.L;A=M.astype(float)*.55
    for v,c in TINT.items(): A[L==v]=A[L==v]*.75+np.array(c)*.42
    im=Image.fromarray(A.clip(0,255).astype(np.uint8)).resize((M.shape[1]*k,M.shape[0]*k),0);d=ImageDraw.Draw(im)
    for i,c in enumerate(J['cells']):
        x,y=i%J['w']*16*k,i//J['w']*16*k
        if (L[i//J['w']*16:i//J['w']*16+16,i%J['w']*16:i%J['w']*16+16]>0).any(): d.rectangle((x,y,x+16*k-1,y+16*k-1),outline=(90,90,90)); d.text((x+2,y+1),'%03x'%c[0],fill='white',stroke_width=1,stroke_fill='black')
    return im
def okay():
    """squares of art that are meant to be flat: papers, stains, floor patterns. Each line was looked at by eye."""
    s=set()
    for l in open('tools/flat_ok.txt') if os.path.exists('tools/flat_ok.txt') else []:
        q=l.split('#')[0].split()
        for t in q[1:]: a,_,b=t.partition('-'); s|={(q[0],int(v)) for v in range(int(a,16),int(b or a,16)+1)}
    return s
def rim(m): return m&~nd.binary_erosion(m)
def floor_diff(r):
    """dots that differ from the floor around them, found from the drawing alone"""
    walk=(r.solid==0)&(r.kind!=7)&(r.kind!=8);n={}
    for t in r.tile[walk]: n[t]=n.get(t,0)+1
    top=sorted(n,key=lambda t:-n[t])[:14];art={}
    for y in range(r.h):
        for x in range(r.w): art.setdefault(r.tile[y,x],r.M[y*16:y*16+16,x*16:x*16+16])
    diff=np.zeros(r.L.shape,bool);edge=np.zeros((16,16),bool);edge[:2]=edge[-2:]=True;edge[:,:2]=edge[:,-2:]=True;memo={}
    # a floor square with something drawn on it is no floor to compare with
    def dif(a,b): d=np.abs(a-b).sum(2);k=(a+8)/(b+8);return (d>=24)&~((k.max(2)<1.04)&(k.min(2)>.66)&(k.max(2)-k.min(2)<.13))
    good=[]
    for f in top:
        if all(not(.12<dif(art[f],art[g]).mean()<.85 and (~dif(art[f],art[g]))[edge].mean()>.3) for g in good): good.append(f)
    def one(t):
        a=art[t]
        if t in good and n[t]>=4: return np.zeros((16,16),bool)
        best=None
        for f in good:
            if f==t: continue
            m=dif(a,art[f]);s=(m&edge).sum()*3+m.sum()
            if best is None or s<best[0]: best=(s,m)
        if best is not None and (best[1]&edge).sum()<edge.sum()*.5: return best[1]
        # no such floor lies bare anywhere in the room: what most of the rim shows is the floor
        l=(a*[.3,.59,.11]).sum(2);c=a[edge&(l>=130)]
        if len(c)<30: return best[1] if best is not None else np.zeros((16,16),bool)
        v,k=np.unique(c,axis=0,return_counts=True);keep=v[k>=max(8,k.max()*.3)];return np.abs(a[:,:,None]-keep[None,None]).sum(-1).min(-1)>20
    for y in range(r.h):
        for x in range(r.w):
            if r.kind[y,x] in (7,8): continue
            t=r.tile[y,x]
            if t not in memo: memo[t]=one(t)
            diff[y*16:y*16+16,x*16:x*16+16]=memo[t]
    return diff
def faults(D,skip=()):
    """list of (kind, square x, square y, words)"""
    r=load(D);L,M,lum,geo,J=r.L,r.M,r.lum,r.geo,r.J;H,W=L.shape;out=[];seen=set();ok=okay();ts=J['ts']
    def add(k,x,y,t):
        q=(k,int(x)//16,int(y)//16)
        if q in seen or not(0<=q[1]<r.w and 0<=q[2]<r.h) or k in skip: return
        seen.add(q);out.append(q+(t,))
    if geo is None or not J.get('lab'): return out
    Y,Z,dp=geo[...,0],geo[...,1],geo[...,2];thing=(L>0)&(L!=3);dark=lum<130
    fine=np.array([[(ts[0 if t<640 else 1],t) in ok or 0x60<=b<=0x71 for t,b in zip(a,c)] for a,c in zip(r.tile,r.beh)]);fineD=np.kron(fine,np.ones((16,16),bool)).astype(bool)
    # --- flat: closed drawings on the floor
    diff=floor_diff(r)&~fineD;lb,n=nd.label(diff)
    for i,s in enumerate(nd.find_objects(lb),1):
        m=lb[s]==i;h,w=m.shape;a=m.sum()
        if a<50 or h<7 or w<7: continue
        e=rim(np.pad(m,1))[1:-1,1:-1];dk=(dark[s]&e).sum()/max(1,e.sum());up=(thing[s]&m).sum()/a
        if up<.4 and dk>.42 and w<=44 and h<=60 and (lum[s][m]<12).mean()<.15:
            for y in range(s[0].start//16,(s[0].stop-1)//16+1):
                for x in range(s[1].start//16,(s[1].stop-1)//16+1):
                    q=m[max(0,y*16-s[0].start):y*16+16-s[0].start,max(0,x*16-s[1].start):x*16+16-s[1].start]
                    if q.sum()>40: add('flat',x*16,y*16,f'a drawing of {w}x{h} dots with a closed outline lies flat on the floor')
    # --- stray: a surface that really stands in the room before a wall or a front where the drawing has nothing (from the engine itself, so neither light nor colour matters)
    if os.path.exists(D+'/area.stray'):
        S=np.zeros((H,W,2));S[...,0]=-99
        for l in open(D+'/area.stray'):
            q=l.split();S[int(q[1]),int(q[0])]=float(q[2]),float(q[3])
        top=np.zeros((H,W),bool)   # the top of a wall that reaches further back is no fault
        for dy in range(-2,3):
            for dx in (-1,0,1): top|=(np.roll(L,(dy,dx),(0,1))==2)&(np.abs(np.roll(Y,(dy,dx),(0,1))-S[...,0])<=2)
        lb,n=nd.label((S[...,0]>-9)&~top&(S[...,1]-Z>2.5)&((L==1)|(L==3)))
        for i,s in enumerate(nd.find_objects(lb),1):
            b=lb[s]==i;k=int(b.sum());hh,ww=b.shape
            if k>=6 and max(hh,ww)>=4: yy,xx=np.nonzero(b);add('stray',s[1].start+int(np.median(xx)),s[0].start+int(np.median(yy)),f'{ww}x{hh} dots stand {(S[...,1]-Z)[s][b].mean():.0f} dots before it, {S[s][b][:,0].mean():.0f} high')
    # --- gap: the drawing goes on over a wall, but the top ends before the wall; seen steeply the floor shines through as a line
    up1=np.zeros_like(L);up1[1:]=L[:-1];up16=np.zeros_like(L);up16[16:]=L[:-16];yu=np.full(L.shape,-1.);yu[1:]=Y[:-1];y16=np.full(L.shape,-1.);y16[16:]=Y[:-16];zu=np.zeros(L.shape);zu[1:]=Z[:-1]
    g=(L==2)&(up1==1)&(up16==1)&(np.abs(yu)<.1)&(np.abs(y16-15)<.1)&(Y>=3)&(Y<=20)&(Z-dp-zu>2.5);sm=np.zeros(L.shape,bool);sm[1:]=(np.abs(M[1:].astype(int)-M[:-1].astype(int)).sum(2)<60)&(lum[1:]>125);lb,n=nd.label(g)
    for i,s in enumerate(nd.find_objects(lb),1):
        k=(lb[s]==i).sum()
        if k>=4 and s[0].start%16==0 and sm[s][lb[s]==i].mean()>=.6: add('gap',(s[1].start+s[1].stop)//2,s[0].start,f'{k} dots wide: the top ends {(Z-dp-zu)[s].max():.0f} dots before the wall it is drawn against')
    # --- lump: the black that only means "here the room ends" stands up as a solid thing and eats the floor beside it
    bk=(L>0)&(Y>1.5)&(M.max(2)<=6);lb,n=nd.label(bk);fl=(L==0)&(M.max(2)>6)
    for i,s in enumerate(nd.find_objects(lb),1):
        k=(lb[s]==i).sum()
        if k>=30 and (lb[s]==i).any(0).sum()>=5 and (lb[s]==i).any(1).sum()>=5 and Y[s][lb[s]==i].max()>4 and (nd.binary_dilation(lb==i)&(fl|((L>0)&(Y<1.5)&(M.max(2)>6)))).sum()>=6: yy,xx=np.nonzero(lb[s]==i);add('lump',s[1].start+int(np.median(xx)),s[0].start+int(np.median(yy)),f'{k} black dots outside the room stand {Y[s][lb[s]==i].max():.0f} dots high')
    # --- painted: the same on a top
    tops,n=nd.label((L==2)|(L==6))
    for i,s in enumerate(nd.find_objects(tops),1):
        m=tops[s]==i
        if m.sum()<150: continue
        c=M[s][m];v,k=np.unique(c.reshape(-1,3),axis=0,return_counts=True);o=np.argsort(-k);base=v[o[0]][None];sub=m&(np.abs(M[s][...,None,:]-base).sum(-1).min(-1)>20);sub&=nd.binary_erosion(m,iterations=2)
        sub=nd.binary_opening(nd.binary_closing(sub,np.ones((3,3))),np.ones((4,4)));q,_=nd.label(sub)
        for j,t in enumerate(nd.find_objects(q),1):
            b=q[t]==j;h,w=b.shape;ex=rim(np.pad(b,1))[1:-1,1:-1];dk=dark[s][t][ex].mean();st=(L[s][t]==6)[b].mean();yy,xx=s[0].start+t[0].start,s[1].start+t[1].start
            many=(np.unique(M[s][t][b],axis=0,return_counts=True)[1]>=5).sum()
            if b.sum()>=60 and 8<=w<=30 and 8<=h<=28 and (dk>.3 or many>=5) and st<.7 and not fineD[yy+h//2,xx+w//2] and k[o[0]]>m.sum()*.3: add('painted',xx+w//2,yy+h//2,f'a drawing of {w}x{h} dots is only painted on the top it stands on')
    # --- broken: the drawing goes on evenly but the shape jumps
    A=(L==1)|(L==2);same=A[:,1:]&A[:,:-1]&(np.abs(M[:,1:]-M[:,:-1]).sum(2)<10)&(lum[:,1:]>70);jump=same&((np.abs(Y[:,1:]-Y[:,:-1])>=2)|(np.abs(Z[:,1:]-Z[:,:-1])>=3)|((L[:,1:]!=L[:,:-1])&(np.abs(Y[:,1:]-Y[:,:-1])>=1)))
    q,_=nd.label(jump,[[0,1,0],[0,1,0],[0,1,0]])
    for i,s in enumerate(nd.find_objects(q),1):
        k=(q[s]==i).sum()
        if k>=5: add('broken',s[1].start+1,(s[0].start+s[0].stop)//2,f'an even surface jumps along {k} dots')
    same=A[1:]&A[:-1]&(np.abs(M[1:]-M[:-1]).sum(2)<10)&(lum[1:]>70);jump=same&(L[1:]==2)&(L[:-1]==1);q,_=nd.label(jump,[[0,0,0],[1,1,1],[0,0,0]])
    for i,s in enumerate(nd.find_objects(q),1):
        k=(q[s]==i).sum()
        if k>=7: add('broken',(s[1].start+s[1].stop)//2,s[0].start+1,f'a surface rises in the middle for {k} dots')
    u4=L==4;j4=u4[:,1:]&u4[:,:-1]&(np.abs(Z[:,1:]-Z[:,:-1])>=3);q,_=nd.label(j4,[[0,1,0],[0,1,0],[0,1,0]])
    for i,s in enumerate(nd.find_objects(q),1):
        if (q[s]==i).sum()>=3: add('broken',s[1].start+1,s[0].start,'parts of one standing thing are at different depths')
    # --- board: something wide and high that shows only a front, each depth for itself. Under a top (2) or against the back wall (3) a front is complete
    f=(L==1)|(L==4);zz=np.where(f,Z,-1)
    for zv in np.unique(zz[f]):
        q,_=nd.label(zz==zv)
        for i,s in enumerate(nd.find_objects(q),1):
            m=q[s]==i;h,w=m.shape
            if h<22 or w<24 or m.sum()<300: continue
            x0,y0=s[1].start,s[0].start
            t=np.array([y0+np.nonzero(m[:,x])[0][0] if m[:,x].any() else -1 for x in range(w)])
            ab=np.array([L[y-1,x0+x] if y>0 else 0 for x,y in enumerate(t)])
            bare=(ab!=2)&(t>=0);open_=bare&(ab!=3)
            climbs=(t>=0).all() and abs(int(t[-1])-int(t[0]))>=12 and abs(np.corrcoef(np.arange(w),t)[0,1])>.95 and bare.sum()>=20
            if climbs or (h>=26 and w>=27 and open_.sum()>=20):
                x=np.nonzero(bare if climbs else open_)[0]
                for k in range(x[0],x[-1]+1,16): add('board',x0+k,y0+h//2,f'{w}x{h} dots stand like a flat board'+(' with a climbing edge' if climbs else '')+', without any depth')
    # --- box: a square that shows nothing but floor, lit or in shadow, stands up
    code=(M[...,0].astype(int)<<16)|(M[...,1].astype(int)<<8)|M[...,2].astype(int);walk=np.kron(np.array([[c[1]==0 for c in J['cells'][y*r.w:(y+1)*r.w]] for y in range(r.h)]),np.ones((16,16),bool)).astype(bool)
    v,k=np.unique(code[(L==0)&walk],return_counts=True);isf=np.isin(code,v[k>=80])
    for y in range(r.h):
        for x in range(r.w):
            q=(slice(y*16,y*16+16),slice(x*16,x*16+16));m=((L[q]==1)|(L[q]==2))&walk[q]
            if m.sum()>=100 and (isf[q]&m).sum()>=m.sum()*.85 and (lum[q][m]<100).mean()<.05: add('box',x*16,y*16,f'{int(m.sum())} dots of plain floor stand up as a box')
    # --- step: the back wall begins at the same row in two columns but ends at different depths
    w3=L==3;top3=np.where(w3.any(0),w3.argmax(0),-1);zb3=np.where(w3.any(0),Z[np.maximum(top3,0),np.arange(L.shape[1])],-1)
    for x in range(1,L.shape[1]):
        if top3[x]>=0 and top3[x]==top3[x-1] and abs(int(zb3[x])-int(zb3[x-1]))>=8: add('step',x,int(min(zb3[x],zb3[x-1]))-8,f'the back wall jumps {abs(int(zb3[x])-int(zb3[x-1]))} dots here')
    # --- empty: a square that is left out as if it were black, although the drawing shows something there
    for y in range(r.h):
        for x in range(r.w):
            if r.kind[y,x]==8 and (lum[y*16:y*16+16,x*16:x*16+16]>40).mean()>.3: add('empty',x*16,y*16,'the square is left empty, but the drawing is not black here')
    # --- post: one or two columns that stand up at the edge of a thing, although nothing stands there: the outline of the thing was taken for something of its own
    seg={}
    for x in range(W):
        c=np.nonzero(np.diff(np.concatenate([[0],(L[:,x]==1).astype(int),[0]])))[0]
        for a,b in zip(c[::2],c[1::2]):
            if b-a>=8 and Z[b-1,x]==Z[a,x]: seg.setdefault(x,[]).append((a,b,int(Z[a,x])))
    body=(L==1)|(L==2)|(L==4)|(L==6)
    for x,v in seg.items():
        for a,b,z in v:
            for side in (-1,1):
                for wd in (1,2):   # side: where the thing is, the other side is empty
                    o,t=x-side,x+side*wd
                    if not(0<=o<W and 0<=t<W) or body[a:b,o].mean()>.3 or body[a:b,t].mean()<.7: continue
                    if wd==2 and not any(abs(q[2]-z)<=1 and min(b,q[1])-max(a,q[0])>=6 for q in seg.get(x+side,[])): continue
                    m=body[a:min(H,b+10),t]&(L[a:min(H,b+10),t]==1)
                    if m.any() and Z[a:min(H,b+10),t][m].max()-z>=5 and lum[a:b,x].mean()<130: add('post',x,(a+b)//2,f'the edge of a thing, {b-a} dots high and {wd} wide, stands {int(Z[a:min(H,b+10),t][m].max()-z)} dots behind the rest of it');break
    # --- the same for a line of one or two columns that rises out of something low on both sides: the rim of a carpet, a crack in the floor
    up=np.where(thing&((L==1)|(L==4)),Y,0)
    for wd in (1,2):
        m=np.zeros_like(up,bool); m[:,1:W-wd]=(up[:,1:W-wd]>=4)&(np.where(L==3,99,np.where(thing,Y,0))[:,:W-wd-1]<=2)&(np.where(L==3,99,np.where(thing,Y,0))[:,1+wd:]<=2)
        if wd==2: m[:,1:W-2]&=up[:,2:W-1]>=4
        lb,n=nd.label(m,np.ones((3,3)))
        for i,q in enumerate(nd.find_objects(lb),1):
            if q[0].stop-q[0].start>=5 and q[1].stop-q[1].start<=2: add('post',q[1].start,(q[0].start+q[0].stop)//2,f'a line {wd} wide and {int(up[q].max())} dots high rises out of something flat')
    # --- pit: dots in the middle of a thing that lie on the floor, although they do not look like the floor around it (its colour only comes back somewhere else in the room)
    lb,n=nd.label((L==0)&~np.kron((r.kind==7)|(r.kind==8),np.ones((16,16),bool)).astype(bool));sz=np.bincount(lb.ravel());key=(r.M.reshape(H,W,-1)[...,:3].astype(int)*[1,256,65536]).sum(-1)
    for i,q in enumerate(nd.find_objects(lb),1):
        if not 8<=sz[i]<=200 or q[0].start==0 or q[1].start==0 or q[0].stop>=H or q[1].stop>=W: continue
        g=tuple(slice(max(0,k.start-1),k.stop+1) for k in q);m=lb[g]==i;e=nd.binary_dilation(m)&~m
        if not thing[g][e].all() or (Y[g][e]>=3).mean()<.6: continue
        v=(slice(max(0,q[0].start-28),q[0].stop+28),slice(max(0,q[1].start-28),q[1].stop+28));near,k=np.unique(key[v][(sz[lb[v]]>300)&(lb[v]>0)],return_counts=True);near=near[k>=max(20,k.sum()*.012)]
        if len(near) and np.isin(key[g][m],near).mean()<.3: add('pit',(q[1].start+q[1].stop)//2,(q[0].start+q[0].stop)//2,f'{sz[i]} dots in the middle of a thing lie on the floor')
    # --- tall, spike, line
    wall=(L==3)|(L==0)&np.kron(r.kind==7,np.ones((16,16),bool)).astype(bool);top=max(32,float(Y[L==3].max()) if (L==3).any() else 32)
    for y,x in zip(*np.nonzero(thing&(Y>top+7))): add('tall',x,y,f'{int(Y[y,x])} dots high, the wall is {int(top)}')
    hi=np.where(thing,Y,0).max(0)
    lb,n=nd.label(thing)
    for i,s in enumerate(nd.find_objects(lb),1):
        m=lb[s]==i;h,w=m.shape
        if w>=8:
            for base in np.unique(Z[s][m&(L[s]==1)])[-6:] if (m&(L[s]==1)).any() else []:
                f=m&(L[s]==1)&(Z[s]==base);t=np.where(f,Y[s],-1).max(0);t=np.where(t<0,np.nan,t);xs=np.nonzero(~np.isnan(t))[0]
                for x in xs:
                    for wd in (1,2):
                        a=t[x-1] if x>0 else np.nan;b=t[x+wd] if x+wd<w else np.nan;v=[z for z in (a,b) if z==z]
                        if v and t[x]>=max(v)+6 and (len(v)==2 or x in (xs[0],xs[-wd] if len(xs)>wd else -1)) and (wd==1 or (x+1<w and t[x+1]==t[x+1] and t[x+1]>=max(v)+6)):
                            yy=np.nonzero(f[:,x])[0];add('spike',s[1].start+x,s[0].start+yy.min(),f'a sliver sticks out by {int(t[x]-max(v))} dots')
    L2=thing&~nd.binary_opening(thing,np.ones((1,4)));q,_=nd.label(L2,[[0,1,0],[1,1,1],[0,1,0]])
    for i,s in enumerate(nd.find_objects(q),1):
        m=q[s]==i;h,w=m.shape
        if h>=26 and m.sum()>=26 and w<=8: 
            for y in range(s[0].start,s[0].stop,16): add('line',s[1].start,y,f'a strip {h} dots long and {w} wide stands on the floor')
    # --- cut
    for dy,dx in ((0,1),(1,0)):
        a,b=thing[:H-dy,:W-dx],thing[dy:,dx:];s_=(a!=b)&(np.abs(M[:H-dy,:W-dx]-M[dy:,dx:]).sum(2)<8)&(lum[:H-dy,:W-dx]>90)&(L[:H-dy,:W-dx]!=3)&(L[dy:,dx:]!=3);q,_=nd.label(s_,[[0,1,0]]*3 if dx else [[0,0,0],[1,1,1],[0,0,0]])
        for i,s in enumerate(nd.find_objects(q),1):
            k=(q[s]==i).sum()
            if k>=8: add('cut',(s[1].start+s[1].stop)//2,(s[0].start+s[0].stop)//2,f'the outline runs through one colour for {k} dots')
    # --- ragged: crumbs beside a thing and holes in it, where the drawing has one closed shape
    solidD=np.kron(r.solid>0,np.ones((16,16),bool)).astype(bool)&(L!=3)&~wall
    key=M@[1,256,65536];u,c=np.unique(key[thing],return_counts=True);u2,c2=np.unique(key[solidD],return_counts=True);tot=dict(zip(u2.tolist(),c2.tolist()));ink=np.isin(key,[a for a,b in zip(u.tolist(),c.tolist()) if b>=30 and b>.6*tot.get(a,b)])&(lum<115)
    for mask,word in ((thing,'crumbs stand beside it'),(~thing&solidD&ink,'dark dots of the drawing are left on the floor')):
        q,_=nd.label(mask,np.ones((3,3)) if word[0]=='c' else None);S_=nd.find_objects(q);k=np.bincount(q.ravel());near={}
        for i,s in enumerate(S_,1):
            if 1<=k[i]<=(14 if word[0]=='c' else 60):
                y,x=(s[0].start+s[0].stop)//2//16,(s[1].start+s[1].stop)//2//16
                if thing[max(0,s[0].start-3):s[0].stop+3,max(0,s[1].start-3):s[1].stop+3].sum()>(k[i] if word[0]=='c' else 4): near[(x,y)]=near.get((x,y),0)+k[i]
        for (x,y),v in near.items():
            if v>=5: add('ragged',x*16,y*16,f'{v} dots: {word}')
    # --- speck: single darker dots around a thing that the bare floor does not have: bits of its outline that were taken for floor
    some=np.kron(thing.reshape(r.h,16,r.w,16).sum((1,3))>=30,np.ones((16,16),bool)).astype(bool)&(L!=3)&~wall;q,_=nd.label(floor_diff(r)&~thing&some&(lum<170));k=np.bincount(q.ravel());by=nd.binary_dilation(thing);near={}
    for i,s in enumerate(nd.find_objects(q),1):
        if k[i]<=4 and (by[s]&(q[s]==i)).any(): z=(s[1].start//16,s[0].start//16);near[z]=near.get(z,0)+k[i]
    for (x,y),v in near.items():
        if v>=6: add('speck',x*16,y*16,f'{v} single dots of the outline lie on the floor')
    # --- stuck: dots of the floor or the carpet that were lifted together with the thing beside them
    walk=np.kron((r.solid==0)&(r.kind!=7)&(r.kind!=8),np.ones((16,16),bool)).astype(bool);u,c=np.unique(key[walk&~thing],return_counts=True);bare=np.isin(key,u[c>=16])&(lum>=130);out_=nd.binary_dilation(~thing,np.ones((3,3)))
    q,_=nd.label(bare&thing);S_=nd.find_objects(q);k=np.bincount(q.ravel());inkD=nd.binary_dilation(thing&dark,np.ones((3,3)))
    for i,s in enumerate(S_,1):
        m=q[s]==i
        if 3<=k[i]<=40 and (m&out_[s]).sum()>=.5*k[i] and Y[s][m].max()>=2:
            ring=nd.binary_dilation(np.pad(m,1))[1:-1,1:-1]&~m;touch=nd.binary_dilation(m)&~m if m.shape[0]>2 else ring
            y0,x0=s[0].start,s[1].start;big=(slice(max(0,y0-1),s[0].stop+1),slice(max(0,x0-1),s[1].stop+1));mb=q[big]==i;ed=nd.binary_dilation(mb)&~mb
            if (ed&~thing[big]).sum()>=2 and (ed&thing[big]&dark[big]).sum()>=.6*max(1,(ed&thing[big]).sum()): add('stuck',(s[1].start+s[1].stop)//2,(s[0].start+s[0].stop)//2,f'{k[i]} dots of the floor were lifted with it')
    # --- folded
    t2=L==2;d1=np.zeros_like(t2);d1[2:-2]=t2[:-4]&t2[1:-3]&t2[2:-2]&t2[3:-1]&t2[4:]&(lum[2:-2]<115)&(np.maximum(lum[:-4],lum[1:-3])-lum[2:-2]>45)&(np.maximum(lum[4:],lum[3:-1])-lum[2:-2]>45);q,_=nd.label(d1,[[0,0,0],[1,1,1],[0,0,0]])
    for i,s in enumerate(nd.find_objects(q),1):
        k=(q[s]==i).sum()
        if k>=14 and not fineD[s[0].start,s[1].start]: add('folded',s[1].start,s[0].start,f'an edge {k} dots long runs across a top')
    walkable=(r.solid==0)&(r.kind!=7)&(r.kind!=8);cnt={}
    for t in r.tile[walkable]: cnt[t]=cnt.get(t,0)+1
    for y in range(r.h-1):
        for x in range(r.w):
            if not walkable[y,x] or cnt[r.tile[y,x]]>max(12,walkable.sum()*.05): continue
            b=y*16+15;xs_=slice(x*16,x*16+16);up_=diff[b,xs_]&(L[b,xs_]==0);dn=((L[b+1:b+11,xs_]>0)&np.logical_and.accumulate(diff[b+1:b+11,xs_],0)).any(0);k=(up_&dn).sum();n=(diff[y*16:y*16+16,xs_]&(L[y*16:y*16+16,xs_]==0)).sum()
            if k>=4 and n>=40: add('lying',x*16,y*16,f'{n} dots lie on the floor, the thing they belong to stands in front of them')
    # the top of a wall or of a table goes on in the same colour on the square behind it, but there it lies on the floor
    for y in range(16,H,16):
        same=(np.abs(M[y-1]-M[y]).sum(1)<=6)&(L[y]==2)&(Y[y]>=9)&(L[y-1]==0)&(M[y].sum(1)>60)
        for x in range(r.w):
            k=int(same[x*16:x*16+16].sum())
            if k>=9 and r.kind[y//16-1,x] not in (7,8): add('lip',x*16,y-1,f'the top {int(Y[y,x*16:x*16+16].max())} dots high goes on for {k} dots on the floor behind it')
    inspace(r,add,D);photos(r,add);return out
def inspace(r,add,D=''):
    """the kinds that only the place in space shows"""
    for k,c in enumerate(r.J['cells']):   # --- hop
        x,y=k%r.w,k//r.w;e=c[4]*16
        if c[1] or c[3] in (7,8) or e<1.5 or 0x60<=c[2]<=0x71: continue
        n=0
        for q in range(x*16+4,x*16+12): j=np.nonzero((np.abs(r.geo[:,q,1]-y*16-14)<=1)|((r.geo[:,q,1]>=y*16+13)&(r.geo[:,q,1]-r.geo[:,q,2]<=y*16+15)))[0];n+=len(j)>0 and bool((np.abs(r.geo[j,q,0]-e)<=2).any())
        if n<4: add('hop',x*16,y*16,f'whoever stands here is lifted {e:.0f} dots, under the feet there is nothing')
    if r.geo is None or not r.J.get('indoor'): return
    L,M,lum=r.L,r.M,r.lum;Y,Z=r.geo[...,0],r.geo[...,1];H,W=L.shape;void=np.kron(r.kind==8,np.ones((16,16),bool));key=M@np.array([65536,256,1])
    if os.path.exists(r.D+'/area.back'):
        for l in open(r.D+'/area.back'):
            x,z,h,_,n=l.split()
            if int(n)>=20: add('hollow',int(x)*16+8,int(z)*16+8,f'{n} dots of a surface {h} high can be seen from behind')
    hi=(L==2)&(Y>=14);lo=(L==0)&~void&(lum>60)&(Z>0)
    for dy,dx in ((0,1),(0,-1),(1,0),(-1,0)):
        lb,_=nd.label(lo&np.roll(hi,(dy,dx),(0,1))&(np.roll(key,(dy,dx),(0,1))==key),np.ones((3,3)))
        for i,s in enumerate(nd.find_objects(lb),1):
            k=(lb[s]==i).sum()
            if k>=6: add('fallen',s[1].start,s[0].start,f'a top goes on for {k} dots on the floor')
    for y in range(r.h):
        for x in range(r.w):
            if not r.solid[y,x] and r.beh[y,x]&0xf8==48:
                q=slice(y*16,y*16+16),slice(x*16,x*16+16);n=int((lum[q]<110).sum())
                if n>=12 and (Y[q][L[q]>0]>1).sum()<40: add('sunk',x*16+8,y*16+8,f'a seat without height, {n} dots of outline')
    F=L==1;up=np.zeros_like(F);up[1:]=F[1:]&F[:-1]&(Y[:-1]<Y[1:]-3);lb,_=nd.label(up,np.ones((3,3)))
    for i,s in enumerate(nd.find_objects(lb),1):
        k=(lb[s]==i).any(0).sum()
        if k>=8: add('drop',(s[1].start+s[1].stop)//2,s[0].start,f'over {k} dots a front {int(Y[s].max())+1} high begins below the foot of another')
    for x in range(W):
        c=L[:,x];ch=np.nonzero(np.diff(np.concatenate([[9],c,[9]])))[0]
        for a,b in zip(ch[:-1],ch[1:]):
            if c[a]!=0 or not 2<=b-a<=6 or a<1 or b>=H or c[a-1]!=2 or c[b]!=2 or abs(Y[a-1,x]-Y[b,x])>1 or Y[b,x]<8: continue
            if any(0<=x+d<W and (L[a:b,x+d]==2).all() and (abs(Y[a:b,x+d]-Y[b,x])<=1).all() for d in (-1,1)): add('slit',x,a,f'{b-a} dots of floor in a top {int(Y[b,x])} high')
    # the square in front of a staircase says which way it goes: 6c up to the right, 6d up to the left, 6e down to the right, 6f down to the left
    for y in range(r.h):
        for x in range(r.w):
            b=r.beh[y,x];xx=x+(1 if b in (0x6c,0x6e) else -1)
            if b==0x6b:   # moving stairs down: beside the square one steps on they sink
                for xx in (x-1,x+1):
                    if 0<=xx<r.w and r.solid[y,xx] and r.kind[y,xx]!=8:
                        q=slice(y*16,y*16+16),slice(xx*16,xx*16+16);n=((L[q]>0)&(Y[q]>1)).mean()
                        if n>=.4: add('nosteps',xx*16+8,y*16+8,f'{n:.0%} of moving stairs down stands up')
            if not 0x6c<=b<=0x6f or r.kind[y,x]==8 or not 0<=xx<r.w: continue
            if b<0x6e:
                q=slice(max(0,y*16-16),y*16+16),slice(max(0,x*16-16),x*16+32);n=(np.unique(np.round(Y[q][(L[q]==2)&(Y[q]>1)]),return_counts=True)[1]>=8).sum()
                if n<4: add('nosteps',xx*16+8,y*16+8,f'a staircase up with {n} steps')
            else:
                q=slice(y*16,y*16+16),slice(xx*16,xx*16+16);n=((L[q]>0)&(Y[q]>1)).mean()
                if n>=.4: add('nosteps',xx*16+8,y*16+8,f'{n:.0%} of a staircase down stands up')
    # the camera looks down at such an angle that a wall h high hides 1.25 h of the floor behind it
    hid=np.zeros((H+80,W),bool);ys,xs=np.nonzero((L>0)&(Y>=2));a=np.round(Z[ys,xs]-1.25*Y[ys,xs]).astype(int);b=np.round(Z[ys,xs]).astype(int)-1
    for d in range(int((b-a).max()) if len(a) else 0):
        q=a+d;ok=(q>=0)&(q<b)&(q<H+80);hid[q[ok],xs[ok]]=True
    for y in range(r.h):
        for x in range(r.w):
            q=slice(y*16,y*16+16),slice(x*16,x*16+16)
            if not r.solid[y,x] and r.kind[y,x] not in (7,8) and (L[q]>0).mean()<=.3 and hid[q].mean()>=.7: add('buried',x*16+8,y*16+8,f'{hid[q].mean():.0%} of this square is behind something')
    wall=np.kron(r.kind==7,np.ones((16,16),bool))&(L>0);t=np.where(wall,Y,-1).max(0)
    if (t>=20).sum()>32:
        v,n=np.unique(t[t>=20].astype(int),return_counts=True);v=v[n>=min(n.max(),32)].max();k7=r.kind==7;side=(r.kind==23)&(np.pad(k7,((0,0),(1,0)))[:,:-1]|np.pad(k7,((0,0),(0,1)))[:,1:]);lb,_=nd.label((wall|(np.kron(side,np.ones((16,16),bool))&(L>0)))&(Y>v+1.5))   # no column of the wall may rise above what most of it reaches
        for i,s in enumerate(nd.find_objects(lb),1):
            k=(lb[s]==i).sum()
            if k>=6: add('higher',(s[1].start+s[1].stop)//2,(s[0].start+s[0].stop)//2,f'{k} dots up to {int(Y[s][lb[s]==i].max())} high beside a wall of {v}')
    # dots of a thing's own colours on the floor beside it: colours no plain square of floor has
    has=(L>0).reshape(r.h,16,r.w,16).any((1,3));own=set()
    for y in range(r.h):
        for x in range(r.w):
            if y+1<r.h and (L[y*16+16:y*16+18,x*16:x*16+16]==2).any(0).sum()>=4: continue   # right behind a top: what lies there may be its far end
            if not has[y,x] and r.kind[y,x]!=8: own.update(np.unique(key[y*16:y*16+16,x*16:x*16+16]).tolist())
    own=np.isin(key,np.array(sorted(own)));lb,_=nd.label((L==0)&(lum>95)&~own&(Z>0)&~void,np.ones((3,3)))
    for i,s in enumerate(nd.find_objects(lb),1):
        k=(lb[s]==i).sum()
        if k>=8: add('left',(s[1].start+s[1].stop)//2,(s[0].start+s[0].stop)//2,f'{k} dots of a thing lie on the floor')
    # a straight edge that looks the same all the way down lies on the floor for a stretch between two stretches that stand high
    low=(L==0)&~void&(Z>0);k7=np.kron((r.kind==7)|(r.kind==8),np.ones((16,16),bool))
    for x in range(W):
        c=low[:,x];ch=np.nonzero(np.diff(np.concatenate([[0],c.astype(int),[0]])))[0];n=[]
        for a,b in zip(ch[::2],ch[1::2]):
            if 3<=b-a<=14 and a>=3 and b+3<=H and (np.isin(L[a-3:a,x],(1,2))).all() and (np.isin(L[b:b+3,x],(1,2))).all() and max(Y[a-1,x],Y[a-3,x])>=2 and Y[b,x]>=2 and not k7[a,x] and len(set(key[a-3:b+3,x].tolist()))==1: n.append(a)
        if n: add('teeth',x,n[0],f'a straight edge lies on the floor {len(n)} times between parts that stand high')
    # the far end of a top lies on the floor behind it. The hole of a staircase that goes down is no top
    void=np.kron((r.kind==8)|(r.kind==7),np.ones((16,16),bool)).astype(bool);lb,_=nd.label((L==0)&~void&(M.sum(2)>0)&floor_diff(r));hi=(L==2)&(Y>=3)
    for i,s in enumerate(nd.find_objects(lb),1):
        q=lb[s]==i;k=q.sum();y0,x0=s[0].start,s[1].start
        if k<16 or y0+q.shape[0]>=H: continue
        q2=np.vstack([q,np.zeros((1,q.shape[1]),bool)]);t=q2[:-1]&hi[y0+1:y0+1+q.shape[0],s[1]]&(key[s]==key[y0+1:y0+1+q.shape[0],s[1]])
        if t.sum()<6: continue
        ys,xs=np.nonzero(q);b=r.beh[np.unique((ys+y0)//16*r.w+(xs+x0)//16)//r.w,np.unique((ys+y0)//16*r.w+(xs+x0)//16)%r.w]
        if ((b>=0x60)&(b<=0x71)).any() or k>2000: continue
        ys,xs=np.nonzero(t);add('behind',int(np.median(xs))+x0,int(np.median(ys))+y0,f'{k} dots behind the top are left on the floor')
    ok2=(Y<=.5)&~void&np.kron(r.solid>0,np.ones((16,16),bool)).astype(bool)&(M.sum(2)>0);v,n=np.unique(key[ok2],return_counts=True)
    for c in v[n>=1200]:
        lb,_=nd.label(ok2&(key==c))
        for i,s in enumerate(nd.find_objects(lb),1):
            k=(lb[s]==i).sum()
            if k<1200: continue
            q=lb==i;e=nd.binary_dilation(q,iterations=2)&~q&~void;h=(Y[e]>=5).mean()
            if h>=.35: add('basin',(s[1].start+s[1].stop)//2,(s[0].start+s[0].stop)//2,f'{k} dots of one colour at floor height, {h:.0%} of their edge stands high')
    if os.path.exists(D+'/area.feet') and r.J['indoor']:
        for l in open(D+'/area.feet'):
            who,x,u,z,w,h=l.split();x,u,z=float(x)*16,float(u)*16,float(z)*16;c=int(x)
            if who.endswith('ff') and r.solid[min(int(z)//16,r.h-1),min(c//16,r.w-1)]>0: continue   # the hero, put there by the check itself, where nobody can stand
            if not 1<=c<W-1: continue
            hs=[float(t) for q in (c-1,c,c+1) for t in Y[np.abs(Z[:,q]-z)<=1.5,q]]
            if hs and min(abs(t-u) for t in hs)>1.6: add('afloat',x,z-1,f'the feet of a figure of {w}x{h} are {u:.0f} high, the ground there {min(hs):.0f}')
    # the same light colour goes on over the line where a thing meets the wall: its upper end was left on the wall
    on=(L==3)|((L==1)&np.kron(r.kind==7,np.ones((16,16),bool))&(Y>=12));b=np.zeros((H,W),bool);b[1:]=((L[1:]==1)|(L[1:]==2))&on[:-1]&(np.abs(Y[1:]-Y[:-1])>=4)|(L[1:]==2)&on[:-1]
    for y in np.nonzero(b.any(1))[0]:
        xs=np.nonzero(b[y])[0]
        for g in np.split(xs,np.nonzero(np.diff(xs)>1)[0]+1):
            if len(g)<5: continue
            a=key[max(0,y-4):y,g];c=key[y:y+4,g];da=lum[max(0,y-4):y,g]>110;dc=lum[y:y+4,g]>110;best=0
            for k in np.unique(c[dc]):
                if any(0<=q<W-4 and (key[max(0,y-4):y,q:q+4]==k).mean()>.05 for q in (g[0]-6,g[-1]+3)): continue
                best=max(best,int((((a==k)&da).any(0)&((c==k)&dc).any(0)).sum()))
            if best>=4: add('glued',int(g[0]),y-1,f'{best} columns go on in the same colour on the wall')
    # the outermost line of a high top has the colour of the floor right beside it, and the dark outline comes only after it
    for d in (1,-1):
        top=(L==2)&(Y>=8);low=np.roll((L==0)&~void&(Z>0),d,1);e=top&low&(lum>130);e[:,0 if d>0 else -1]=False
        col=np.zeros((H,W),bool);nb=np.roll(key,d,1)
        for q in range(-8,9): col|=np.roll(nb,q,0)==key
        e&=col&own&(lum>np.roll(lum,-d,1)+30)   # floor, then the dark outline
        for x in np.nonzero(e.sum(0)>=8)[0]:
            lb,_=nd.label(nd.binary_closing(np.pad(e[:,x],3),np.ones(5))[3:-3])
            for i,s in enumerate(nd.find_objects(lb),1):
                k=int(e[s[0],x].sum())
                if k>=10: add('brim',x,s[0].start+k//2,f'{k} dots of floor along the edge of a top {int(np.median(Y[s[0],x]))} high')
LIKE=.3
def photos(r,add):
    """the photos against the drawing: every dot is looked up in the photo, dots of the same colour must look alike"""
    if not os.path.exists(r.D+'/views.txt'): return
    H,W=r.L.shape;ys,xs=np.mgrid[0:H,0:W];L=r.L.ravel();g=r.geo.reshape(-1,3);open_=(L==0)&(np.kron(r.kind!=8,np.ones((16,16),bool)).astype(bool).ravel())&(g[:,1]>0);C1=np.zeros(H*W,bool);use=((L==2)|(L==3)|(L==1)|(L==5)|open_);X=(xs.ravel()+.5)/16;Yy=np.where(L==2,g[:,0],g[:,0]+.5)/16;Yy=np.where(open_,0,Yy);Zz=np.where((L==2)|open_,g[:,1]-g[:,2]/2,g[:,1])/16
    col=(r.M.reshape(-1,3)//8*[1,32,1024]).sum(1);D1=np.zeros(H*W,bool);D2=np.zeros(H*W,bool);seen=np.zeros(H*W,bool);soft=nd.gaussian_filter(r.lum.astype(float),.6);like=np.full(H*W//64,-2.)
    line=np.zeros((H,W),bool);lm=r.M.astype(float)
    def shift(a,dy,dx): return np.roll(a,(dy,dx),(0,1))
    pairs_=[(dy,dx,(r.L>0)&(r.lum>50)&(r.L==shift(r.L,dy,dx))&(r.L==shift(r.L,-dy,-dx))&(np.abs(lm-shift(lm,dy,dx)).max(2)<14)&(np.abs(lm-shift(lm,-dy,-dx)).max(2)<14)) for dy,dx in ((0,1),(1,0))]
    for l in open(r.D+'/views.txt'):
        q=l.split();m=np.array(q[1:],float).reshape(4,4).T;f=[p for p in (f'{r.D}/n{q[0][1:]}.bmp',f'{r.D}/n{q[0][1:]}.jpg',f'{r.D}/{q[0]}.bmp',f'{r.D}/{q[0]}.jpg') if os.path.exists(p)]   # without the characters where there is such a photo
        if not f: continue
        P=np.asarray(Image.open(f[0]).convert('RGB')).astype(float);h,w=P.shape[:2];v=m@np.stack([X,Yy,Zz,np.ones_like(X)]);sx=((v[0]/v[3]*.5+.5)*w);sy=((.5-v[1]/v[3]*.5)*h);zz=v[3];inn=(sx>3)&(sy>3)&(sx<w-4)&(sy<h-4)
        zb=np.full((h//3+2,w//3+2),1e9);ix,iy=(sx/3).astype(int),(sy/3).astype(int);k=np.nonzero(inn&((L>0)|open_))[0]
        for a in (-1,0,1):
            for b in (-1,0,1): np.minimum.at(zb,((iy[k]+a).clip(0,h//3+1),(ix[k]+b).clip(0,w//3+1)),zz[k])
        vis=inn&use;vis[inn]&=zz[inn]<=zb[iy[inn],ix[inn]]+.35;k=np.nonzero(vis)[0]
        if not len(k): continue
        pl=(P*[.3,.59,.11]).sum(2);pl=nd.uniform_filter(pl,3);val=pl[sy[k].astype(int),sx[k].astype(int)];key=col[k]*8+L[k];u,inv=np.unique(key,return_inverse=True);o=np.argsort(val);med=np.zeros(len(u));cnt=np.bincount(inv)
        for i in np.nonzero(cnt>=24)[0]: med[i]=np.percentile(val[inv==i],60)
        e=med[inv];ra=np.where(e>40,val/np.maximum(e,1),1);D1[k]|=(ra<.74)&(L[k]!=1)&(L[k]!=0);o0=np.nonzero(L[k]==0)[0]
        if len(o0)>200:
            sm=np.stack([nd.uniform_filter(P[...,c],3) for c in range(3)],-1)[sy[k[o0]].astype(int),sx[k[o0]].astype(int)];ch=sm/np.maximum(sm.sum(1,keepdims=True),1);u0,i0=np.unique(key[o0],return_inverse=True);mc=np.zeros((len(u0),3));mv=np.zeros(len(u0));n0=np.bincount(i0)
            allc=np.stack([nd.uniform_filter(P[...,c],3) for c in range(3)],-1)[sy[k].astype(int),sx[k].astype(int)];dc=r.M.reshape(-1,3)[k].astype(float)+4;T=np.median((allc/np.maximum(allc.sum(1,keepdims=True),1))/(dc/dc.sum(1,keepdims=True)),0)   # the light of this room, from everything in the photo
            for i in np.nonzero(n0>=24)[0]:
                w0=i0==i;mc[i]=np.median(ch[w0],0);mv[i]=np.percentile(val[o0][w0],60);c0=(r.M.reshape(-1,3)[k[o0[np.nonzero(w0)[0][0]]]]+4.)*T;c0/=c0.sum()
                if np.abs(mc[i]-c0).sum()>.10:   # the usual colour is not the colour of the drawing in this light: strips may hide most of this floor, so look for the dots that do fit
                    d0=np.abs(ch[w0]-c0).sum(1)
                    if (d0<.07).mean()>.12: mc[i]=np.median(ch[w0][d0<.07],0)
            C1[k[o0]]|=(n0[i0]>=24)&((np.abs(ch-mc[i0]).sum(1)>.11)|(val[o0]>mv[i0]*1.4+12)|((np.abs(ch-mc[i0]).sum(1)>.06)&(np.abs(ch-mc[i0]).sum(1)/.11+np.maximum(val[o0]/np.maximum(mv[i0],1)-1,0)/.4>1.15)))&(val[o0]>30)
        D2[k]|=(val<16)&(r.lum.ravel()[k]>70)
        # a thin line in the photo where the drawing is even: two pieces of one face that do not meet
        V=np.full(H*W,np.nan);V[k]=(P*[.3,.59,.11]).sum(2)[sy[k].astype(int),sx[k].astype(int)];V=V.reshape(H,W)
        for dy,dx,ev in pairs_:
            a_,b_=shift(V,dy,dx),shift(V,-dy,-dx)
            with np.errstate(invalid='ignore'): line|=ev&(V>25)&((V<np.minimum(a_,b_)*.9)|(V>np.maximum(a_,b_)*1.12))
        # does the photo show what the drawing shows? Square by square, fronts, tops and floor each for themselves
        T_=(k//W//16)*(W//16)*4+(k%W//16)*4+np.where(L[k]==0,0,np.where(L[k]==2,1,np.where(L[k]==3,2,3)));best=np.full(H*W//64,-1.);cntT=np.bincount(T_,minlength=H*W//64);dl=soft.ravel()[k];sd=np.zeros(H*W//64)
        def corr(v,d):
            n=np.maximum(cntT,1);mv_=np.bincount(T_,v,H*W//64)/n;md=np.bincount(T_,d,H*W//64)/n;cv=np.bincount(T_,(v-mv_[T_])*(d-md[T_]),H*W//64);vv=np.bincount(T_,(v-mv_[T_])**2,H*W//64);dd=np.bincount(T_,(d-md[T_])**2,H*W//64);sd[:]=np.sqrt(dd/n);return cv/np.sqrt(np.maximum(vv*dd,1e-6))
        px_=np.abs(v[0]).max()*0+(w/ max(1,(X[k].max()-X[k].min())*16))
        for oy in (-px_,0,px_):
            for ox in (-px_,0,px_): best=np.maximum(best,corr(pl[(sy[k]+oy).clip(0,h-1).astype(int),(sx[k]+ox).clip(0,w-1).astype(int)],dl))
        ok_=(cntT>=np.where(np.arange(len(cntT))%4==0,150,70))&(sd>=14);like[ok_]=np.maximum(like[ok_],best[ok_])
    q,_=nd.label(nd.binary_dilation(line,np.ones((3,3))))
    for i,s in enumerate(nd.find_objects(q),1):
        k=(line[s]&(q[s]==i)).sum()
        if k>=9: yy,xx=np.nonzero(q[s]==i);add('scratch',s[1].start+int(np.median(xx)),s[0].start+int(np.median(yy)),f'{k} dots of a thin line that the drawing does not have')
    for D,name,n,t in ((D1,'dirty',26,'darker in the photo than its colour'),(D2,'hole',12,'black in the photo, not in the drawing')):
        q,_=nd.label(nd.binary_opening(D.reshape(H,W),np.ones((2,2))))
        for i,s in enumerate(nd.find_objects(q),1):
            k=(q[s]==i).sum()
            if k>=n: add(name,(s[1].start+s[1].stop)//2,(s[0].start+s[0].stop)//2,f'{k} dots {t}')
    for i in np.nonzero((like>-2)&(like<LIKE))[0]: add('unlike',(i//4)%(W//16)*16,(i//4)//(W//16)*16,f'the {("floor","top","wall","front")[i%4]} in the photo does not look like the drawing ({like[i]:.2f})')
    C1=C1.reshape(H,W);C1=nd.binary_closing(C1,np.ones((7,1)))|nd.binary_closing(C1,np.ones((1,7)));q,_=nd.label(nd.binary_opening(C1,np.ones((3,3))))   # something lies over the floor that the drawing does not have; whoever stands there covers less
    far=nd.distance_transform_cdt(r.L==0)>3
    for i,s in enumerate(nd.find_objects(q),1):
        h,w=q[s].shape;k=(q[s]==i).sum()
        if k<110 or max(h,w)<40 or min(h,w)<4: continue
        if (far[s][q[s]==i]).mean()<(.7 if min(h,w)<8 else .4): continue   # a thin line along a wall is only the edge of the wall in the photo
        for y in range(s[0].start//16,(s[0].stop-1)//16+1):
            for x in range(s[1].start//16,(s[1].stop-1)//16+1):
                if (q[y*16:y*16+16,x*16:x*16+16]==i).sum()>=40: add('covered',x*16,y*16,f'{w}x{h} dots of the floor have another colour in the photo')
def cached(D):
    """faults(D), worked out again only when the pictures or the questions changed"""
    import hashlib
    h=hashlib.sha1()
    for f in ('tools/shapes.py','tools/flat_ok.txt',D+'/area.json',D+'/area.geo'): h.update(open(f,'rb').read() if os.path.exists(f) else b'-')
    try:
        k,b=json.load(open(D+'/shape_faults.json'))
        if k==h.hexdigest(): return [tuple(q) for q in b]
    except (OSError,ValueError): pass
    b=faults(D);json.dump([h.hexdigest(),b],open(D+'/shape_faults.json','w'),default=int);return b
def known():
    """the checks must find by themselves everything a person ever marked: tools/known_faults.txt, kept as it looked then in shots/known"""
    from concurrent.futures import ProcessPoolExecutor
    bad=0;rows=[l.split('#')[0].split() for l in open(os.environ.get('KNOWN','tools/known_faults.txt'))];A=sorted({'shots/known/'+q[0] for q in rows if q and os.path.exists('shots/known/'+q[0])})
    with ProcessPoolExecutor(8) as p: memo={d[12:]:f for d,f in zip(A,p.map(cached,A))}
    import houses
    for d in A:
        if os.path.exists(d+'/area.house'): memo[d[12:]]=houses.faults(d)   # outdoors: does what is drawn round a house stand on it
    for l in open(os.environ.get('KNOWN','tools/known_faults.txt')):
        q=l.split('#')[0].split()
        if not q: continue
        a,box=q[0],[int(v) for v in q[1].split(',')];D='shots/known/'+a
        if not os.path.exists(D): print('no pictures kept for',a);continue
        hit=sorted({f[0] for f in memo[a] if box[0]<=f[1]<=box[2] and box[1]<=f[2]<=box[3]});bad+=not hit;print('found ' if hit else 'MISSED',a,q[1],l.partition('#')[2].strip(),'->',' '.join(hit) or '-')
    if os.path.exists('tools/known_missed.txt'): print(f"{sum(l[:1] not in '#' and bool(l.strip()) for l in open('tools/known_missed.txt'))} more are still only seen by eye (tools/known_missed.txt)")
    print('all known faults are found' if not bad else f'{bad} known faults are missed');return bad
if __name__=='__main__':
    if sys.argv[1:]==['known']: sys.exit(known()>0)
    for a in sys.argv[1:]:
        for f in faults('shots/check/look/'+a): print(a,*f)
