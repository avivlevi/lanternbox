# Labelled charts of the tiles each early area uses, decoded from the user's own file. Private QA output only (shots/ is ignored by git).
import struct,sys
from multiprocessing import Pool
from PIL import Image,ImageDraw
d=open('rom/game.gba','rb').read()
R=lambda a:struct.unpack_from('<I',d,a-0x08000000)[0]
H=lambda a:struct.unpack_from('<H',d,a-0x08000000)[0]
def lz(a):
    o=a-0x08000000; n=R(a)>>8; o+=4; out=bytearray()
    while len(out)<n:
        f=d[o];o+=1
        for b in range(8):
            if len(out)>=n:break
            if f>>(7-b)&1:
                x=d[o]<<8|d[o+1];o+=2;l=(x>>12)+3;p=(x&0xfff)+1
                for _ in range(l):out.append(out[-p])
            else:out.append(d[o]);o+=1
    return bytes(out[:n])
def gfx(t,n): a=R(t+4); return lz(a) if d[t-0x08000000] else d[a-0x08000000:a-0x08000000+n]
def chart(job):
    name,maps=job; use={}
    for g,n in maps:
        h=R(R(0x083526A8+4*g)+4*n); L=R(h); w,ht,_,mp,t1,t2=[R(L+4*i) for i in range(6)]
        for i in range(w*ht):
            v=H(mp+2*i); k=v&1023; s=use.setdefault(k,[0,0]); s[0]+=1; s[1]+=bool(v>>10&3)
    v=bytearray(0x8000); a=gfx(t1,0x5000)[:0x5000]; b=gfx(t2,0x3000)[:0x3000]; v[:len(a)]=a; v[0x5000:0x5000+len(b)]=b
    pal=d[R(t1+8)-0x08000000:][:7*32]+d[R(t2+8)-0x08000000+7*32:][:6*32]
    C=[((c&31)<<3,(c>>5&31)<<3,(c>>10&31)<<3) for c in struct.unpack('<%dH'%(len(pal)//2),pal)]
    ids=sorted(use); N=22;S=52; im=Image.new('RGB',(N*S,((len(ids)+N-1)//N)*(S+20)),(50,20,50)); dr=ImageDraw.Draw(im)
    for i,m in enumerate(ids):
        base=(R(t1+12)+16*m) if m<640 else (R(t2+12)+16*(m-640)); at=R((R(t1+0x14)+4*m) if m<640 else (R(t2+0x14)+4*(m-640)))
        t=Image.new('RGB',(16,16),(255,0,255))
        for q in range(8):
            e=H(base+2*q); T,hf,vf,p=e&1023,e>>10&1,e>>11&1,e>>12
            for y in range(8):
                for x in range(8):
                    c=v[T*32+y*4+x//2]>>(4*(x&1))&15 if T<1024 else 0
                    if c and p*16+c<len(C): t.putpixel(((q&1)*8+(7-x if hf else x),((q&3)>>1)*8+(7-y if vf else y)),C[p*16+c])
        x,y=(i%N)*S,(i//N)*(S+20); im.paste(t.resize((48,48),0),(x+2,y+20)); s=use[m]
        dr.text((x+2,y),'%03x'%m+('#' if s[1]==s[0] else '' if not s[1] else '~'),fill='white'); dr.text((x+2,y+10),'%x/%d'%(at&0x1ff,at>>29&3),fill=(255,220,120))
    im.save(f'shots/probe/chart_{name}.png'); return name,len(ids),im.size
J=[('viridian',[(3,1),(3,41),(3,20)]),('pewter',[(3,2),(3,21)]),('forest',[(1,0)]),('route1',[(3,19),(3,0)]),('mart_center',[(5,3)]),('center',[(5,4)]),('museum',[(6,0),(6,1)]),('gym',[(6,2)]),('homes',[(6,4),(5,0),(4,2)]),('cave',[(1,39)])]
if __name__=='__main__':
    with Pool(5) as p:
        for r in p.imap(chart,J): print(*r)
