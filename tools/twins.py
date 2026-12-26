#!/usr/bin/env python3
"""The same drawing under another number: every rule that one of them has, the others need too.  twins.py [SET:NUM …]   without words: all drawings with an "up" rule whose twins have none"""
import sys,os,json,re
import numpy as np
from PIL import Image
os.chdir(os.path.dirname(os.path.abspath(__file__))+'/..');LOOK='shots/check/look/'
art={};bare={};where={}
for a in sorted(os.listdir(LOOK)):
    p=LOOK+a+'/area.json'
    if not a[0].isdigit() or a.startswith('0.') or not os.path.exists(p): continue
    J=json.load(open(p));q=LOOK+a+'/map.png'
    if not os.path.exists(q): continue
    M=np.asarray(Image.open(q).convert('RGB')).astype(int);w=J['w']
    for i,c in enumerate(J['cells']):
        k=(J['ts'][0 if c[0]<640 else 1],c[0]);x,y=i%w*16,i//w*16
        if k not in art: art[k]=M[y:y+16,x:x+16];where[k]=(a,i%w,i//w)
K=list(art);A=np.stack([art[k] for k in K])
rules={}
for l in open('assets/rules.txt'):
    q=l.split('#')[0].split()
    if len(q)<3 or not re.fullmatch('[0-9a-f]{4}',q[0]): continue
    b=q[1].rstrip('*').split('-')
    for n in range(int(b[0],16),int(b[-1],16)+1): rules.setdefault((q[0],n),[]).append(' '.join(q[2:]))
def twins(k):
    """squares that have the green and dark dots of this one at the same places, on any floor"""
    a=art[k];l=a.sum(2);v=(a.max(2)-a.min(2)>40)&(a[...,1]>=a.max(2))|(l<330);
    if v.sum()<40: return []
    same=(np.abs(A-a).sum(3)<30)[:,v].mean(1);return [K[i] for i in np.nonzero(same>.93)[0] if K[i]!=k]
if __name__=='__main__':
    L=[(p.split(':')[0],int(p.split(':')[1],16)) for p in sys.argv[1:]] or [k for k in K if any(r.startswith('up') for r in rules.get(k,[]))]
    done=set()
    for k in L:
        for t in twins(k):
            if sys.argv[1:] or (not rules.get(t) and t not in done): done.add(t);print(f'{t[0]} {t[1]:03x} like {k[0]} {k[1]:03x} ({"; ".join(rules.get(k,[]))}) has {"; ".join(rules.get(t,[])) or "-"}  {where[t][0]}:{where[t][1]},{where[t][2]}')
