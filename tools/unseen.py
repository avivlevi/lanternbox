#!/usr/bin/env python3
"""unseen.py [AREA…]: squares of the rooms that no photo of the check shows (a fault there can not be found). Reads shots/check/look; nothing else is started."""
import sys,os,json,numpy as np
D='shots/check/look/'
def unseen(a,everything=False):
    J=json.load(open(D+a+'/area.json'));w,h=J['w'],J['h']
    if not J.get('indoor') and not everything: return []   # outdoors one walks past everything; the borders have a check of their own
    seen=np.zeros((h,w),bool);ys,xs=np.mgrid[0:h,0:w];P=np.stack([xs+.5,np.zeros((h,w)),ys+.5,np.ones((h,w))],-1).reshape(-1,4).T
    for l in open(D+a+'/views.txt'):
        q=l.split()
        try: v=np.array(q[1:17],float)
        except ValueError: continue
        if len(v)<16: continue
        v=v.reshape(4,4).T@P;seen|=((np.abs(v[0]/v[3])<.97)&(np.abs(v[1]/v[3])<.97)&(v[3]>0)).reshape(h,w)
    return [(x,y) for y in range(h) for x in range(w) if not seen[y,x] and J['cells'][y*w+x][3]!=8]
if __name__=='__main__':
    n=0
    for a in sys.argv[1:] or sorted((d for d in os.listdir(D) if os.path.exists(D+d+'/views.txt')),key=lambda s:[int(t) for t in s.split('.')]):
        u=unseen(a,bool(sys.argv[1:]));n+=len(u)
        if u: print(a,len(u),' '.join(f'{x},{y}' for x,y in u[:14]))
    print(n,'squares are in no photo')
