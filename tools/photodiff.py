import glob,os,sys,numpy as np
from PIL import Image
from scipy import ndimage as nd
from concurrent.futures import ProcessPoolExecutor as P
A,B=sys.argv[1:3]
def one(d):
    a=os.path.basename(d);o=[]
    for l in open(f'{B}/{a}/views.txt'):
        t=l.split()[0];p=[next((f'{D}/{a}/{n}{e}' for n in ('n'+t[1:],t) for e in ('.bmp','.jpg') if os.path.exists(f'{D}/{a}/{n}{e}')),None) for D in (A,B)]
        if None in p: continue
        i,j=(np.asarray(Image.open(q).convert('RGB').resize((480,338))).astype(int) for q in p)
        m=nd.binary_opening(np.abs(i-j).max(2)>40);lb,n=nd.label(m)
        if n:
            k=nd.sum(m,lb,range(1,n+1));q=int(np.argmax(k));s=nd.find_objects(lb)[q]
            if k[q]>=40: o.append((int(k[q]),a,t,s[1].start*2,s[0].start*2,s[1].stop*2,s[0].stop*2,p))
    return o
if __name__=='__main__':
    ds=[os.path.dirname(f) for f in glob.glob(B+'/*/views.txt') if os.path.exists(f'{A}/{os.path.basename(os.path.dirname(f))}/views.txt')]
    with P(6) as p: r=sorted(sum(p.map(one,ds),[]),reverse=True)
    best={}
    for q in r: best.setdefault(q[1],q)
    L=list(best.values());print(len(L),[(q[0],q[1],q[2]) for q in L])
    C=[]
    for q in L[:40]:
        cx,cy=(q[3]+q[5])//2,(q[4]+q[6])//2;b=(cx-130,cy-90,cx+130,cy+90);c=Image.new('RGB',(530,200))
        for n,f in enumerate(q[7]): c.paste(Image.open(f).convert('RGB').crop(b),(n*262,18))
        from PIL import ImageDraw;ImageDraw.Draw(c).text((3,3),f'{q[1]} {q[2]} {q[0]}',fill='yellow');C.append(c)
    k=3;o=Image.new('RGB',(530*k,200*((len(C)+k-1)//k)))
    for i,c in enumerate(C): o.paste(c,(i%k*530,i//k*200))
    o.save(sys.argv[3]) if o.height else None
