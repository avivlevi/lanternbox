"""Original and our picture side by side, for every group of undecided squares outdoors or for places given by hand.
   pairs.py out groups [areas...]        pages out0.png, out1.png ... with every group of tools/undecided.py
   pairs.py out area:x,y[,size] ...      the photo that shows square x,y best, cut around it (size = squares across, 13)"""
import sys,os,json
sys.path.insert(0,'tools'); import undecided
from PIL import Image,ImageDraw
import os;D=os.environ.get('LOOK','shots/check/look')+'/'; _v={}
def views(a):
    if a not in _v: _v[a]=[(l.split()[0],[float(t) for t in l.split()[1:17]]) for l in open(D+a+'/views.txt')]
    return _v[a]
def at(M,x,y,z):
    r=[sum(M[c*4+i]*t for c,t in enumerate((x,z,y,1))) for i in range(4)]; return (r[0]/r[3],r[1]/r[3]) if r[3]>0 else None
def best(a,x,y):
    """the photo in which square x,y is nearest to the middle, with its place in it and how wide a square is there"""
    b=None
    for n,M in views(a):
        p,q=at(M,x,y,0),at(M,x+1,y,0)
        if p and q and abs(p[0])<.95 and abs(p[1])<.95:
            s=abs(p[0])+abs(p[1]+.1)
            if b is None or s<b[0]: b=(s,n,(p[0]+1)/2,(1-p[1])/2,abs(q[0]-p[0])/2)
    return b
def pair(a,x,y,size,W,H,text):
    o=Image.new('RGB',(W*2+4,H+14),(40,0,60)); d=ImageDraw.Draw(o); b=best(a,x,y); d.text((2,1),text+('' if b else '  not in any photo'),fill='yellow')
    w,h=size*8,size*8*H/W; o.paste(Image.open(D+a+'/map.png').convert('RGB').crop((int(x*16-w),int(y*16-h),int(x*16+w),int(y*16+h))).resize((W,H)),(0,14))
    if b:
        i=Image.open(D+a+'/'+b[1]+'.jpg').convert('RGB'); w=size*b[4]*i.width/2; h=w*H/W; cx,cy=b[2]*i.width,b[3]*i.height-h*.15; o.paste(i.crop((int(cx-w),int(cy-h),int(cx+w),int(cy+h))).resize((W,H)),(W+2,14))
    return o
def sheet(P,out,n):
    w,h=P[0].size; o=Image.new('RGB',(n*(w+6),(len(P)+n-1)//n*(h+4)))
    for k,p in enumerate(P): o.paste(p,(k%n*(w+6),k//n*(h+4)))
    o.save(out); print(out,o.size)
if __name__=='__main__':
    out,q=sys.argv[1],sys.argv[2:]
    if q[0]=='groups':
        A=q[1:] or sorted(d for d in os.listdir(D) if os.path.exists(D+d+'/views.txt')); G=undecided.groups(A)
        P=[pair(a,(x0+x1)/2,(y0+y1)/2,max(7,min(18,max(x1-x0,(y1-y0)*1.4)+3)),210,150,f'{k}: {a} {x0},{y0}') for k,(a,x0,y0,x1,y1,t) in enumerate(G)]
        for k in range(0,len(P),40): sheet(P[k:k+40],f'{out}{k//40}.png',4)
    else:
        P=[]
        for t in q:
            a,p=t.split(':'); v=[float(c) for c in p.split(',')]; P.append(pair(a,v[0]+.5,v[1]+.5,v[2] if len(v)>2 else 13,420,290,t))
        sheet(P,out,2)
