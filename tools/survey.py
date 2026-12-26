# Reads the user's own file and lists the areas reachable in the first hour, with the tile sets and behaviours each one uses.
import struct,sys
from collections import Counter
d=open('rom/game.gba','rb').read()
R=lambda a:struct.unpack_from('<I',d,a-0x08000000)[0]
H=lambda a:struct.unpack_from('<H',d,a-0x08000000)[0]
B=lambda a:d[a-0x08000000]
ok=lambda a:0x08000000<=a<0x09000000
G=0x083526A8
def hdr(g,n): return R(R(G+4*g)+4*n)
assert R(hdr(3,0))==0x082dd4c0,'map table not where expected'
seen={};todo=[(3,0,0)]
while todo:
    g,n,dep=todo.pop(0)
    if (g,n) in seen or dep>7: continue
    h=hdr(g,n)
    if not ok(h) or not ok(R(h)): continue
    L=R(h);w,ht,_,mp,t1,t2=[R(L+4*i) for i in range(6)];ev=R(h+4);con=R(h+12)
    at=lambda m:R((R(t1+0x14)+4*m) if m<640 else (R(t2+0x14)+4*(m-640)))
    cells=[H(mp+2*i) for i in range(w*ht)]
    seen[(g,n)]=dict(dep=dep,w=w,h=ht,t1=t1,t2=t2,type=B(h+0x17),npc=B(ev),beh=Counter(at(c&1023)&0x1ff for c in cells),tiles=len({c&1023 for c in cells}))
    if con:
        for i in range(R(con)):
            c=R(con+4)+12*i; todo.append((B(c+8),B(c+9),dep+1))
    for i in range(B(ev+1)):
        a=R(ev+8)+8*i; mg,mn=B(a+7),B(a+6)
        if mg<43: todo.append((mg,mn,dep+(0 if B(h+0x17) in(8,) else 1)))
for (g,n),m in sorted(seen.items(),key=lambda k:(k[1]['dep'],k[0])):
    if m['dep']<=6: print(f"{g}.{n} step{m['dep']} type{m['type']} {m['w']}x{m['h']} sets {m['t1']:08x}/{m['t2']:08x} tiles {m['tiles']} people {m['npc']} beh {[(hex(b),c) for b,c in m['beh'].most_common(7) if b]}")
