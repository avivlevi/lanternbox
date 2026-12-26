import struct,sys,numpy as np
from PIL import Image,ImageDraw
R=open(__import__('os').path.dirname(__import__('os').path.abspath(__file__))+'/../rom/game.gba','rb').read()
r32=lambda a:struct.unpack_from('<I',R,a-0x08000000)[0]
def unlz(a):
    n=r32(a)>>8;o=bytearray();a=a-0x08000000+4
    while len(o)<n:
        f=R[a];a+=1
        for b in range(7,-1,-1):
            if len(o)>=n:break
            if f>>b&1:
                p,q=R[a],R[a+1];a+=2;l=(p>>4)+3;d=((p&15)<<8|q)+1
                for _ in range(l):o.append(o[-d])
            else:o.append(R[a]);a+=1
    return bytes(o[:n])
def pic(sp,k):
    pl=np.frombuffer(unlz(r32(0x0823730C+8*sp)),'<u2');d=np.frombuffer(unlz(r32((0x0823654C if k else 0x082350AC)+8*sp)),np.uint8)
    im=np.zeros((64,64,4),np.uint8);ix=np.zeros((64,64),int)
    for y in range(64):
        for x in range(64):
            t=(y>>3)*8+(x>>3);v=int(d[t*32+(y&7)*4+((x&7)>>1)]>>(4*(x&1))&15);ix[y,x]=v
            if v:
                c=int(pl[v]);im[y,x]=[(c&31)*255//31,(c>>5&31)*255//31,(c>>10&31)*255//31,255]
    return im,ix
if __name__=='__main__':
    L=[int(v) for v in sys.argv[1].split(',')];Z=4;c=4
    o=Image.new('RGBA',(c*2*64*Z,64*Z*-(-len(L)//c)),(120,150,120,255))
    for i,s in enumerate(L):
        for k in range(2):
            I=Image.fromarray(pic(s,k)[0]);I.save(f'art/{s}_{k}.png');J=I.resize((64*Z,)*2,0);o.paste(J,((i%c*2+k)*64*Z,i//c*64*Z),J)
            ImageDraw.Draw(o).text(((i%c*2+k)*64*Z+3,i//c*64*Z+3),str(s),fill='white')
    o.save(sys.argv[2])
