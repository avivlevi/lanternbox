"""The squares of an area as text: drawing number, kind, "o" = can be walked on.   grid.py area x0,y0,x1,y1 [area x0,y0,x1,y1 ...]"""
import json,sys
KIND='.TWCBtFwVSEOHhHrRLKlMAGX'
for a,b in zip(sys.argv[1::2],sys.argv[2::2]):
    x0,y0,x1,y1=map(int,b.split(',')); J=json.load(open(f'shots/check/look/{a}/area.json')); w,h=J['w'],J['h']; B=J.get('base') or []; x0,y0,x1,y1=max(0,x0),max(0,y0),min(w,x1),min(h,y1)
    print(a,*J['ts'],f'{w}x{h}'); print('    '+' '.join('%-5d'%x for x in range(x0,x1)))
    for y in range(y0,y1): print('%3d '%y+' '.join('%03x%s%s'%(J['cells'][y*w+x][0],KIND[J['cells'][y*w+x][3]],' ' if J['cells'][y*w+x][1] else 'o') for x in range(x0,x1))+('   base '+' '.join('%3s'%(B[y*w+x] if B[y*w+x]>=0 else '.') for x in range(x0,x1)) if B else ''))
