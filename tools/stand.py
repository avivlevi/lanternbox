#!/usr/bin/env python3
"""Creatures that stand on the map and are met by talking to them: won, run away, lost and caught, each once in real time and once by turns as in the original.
What the story remembers afterwards (every mark, the outcome, where the hero is, how many creatures) must be the same.
  stand.py [win run lose catch]     about two minutes; pictures in shots/play/_o_*   HD_NOSPECIAL=1: the old fault, whoever falls "got away" and the creature is gone for good"""
import subprocess,os,re,sys
os.chdir(os.path.dirname(os.path.abspath(__file__))+'/..')
BIN=os.environ.get('HD_BIN','./build/hd2d-walk')
from concurrent.futures import ThreadPoolExecutor
C={'snorlaxA':'3 30 5','snorlaxB':'3 34 10','mewtwo':'1 74 3','articuno':'1 87 3','zapdos':'1 95 6','moltres':'1 101 1','electrode':'1 95 7','hypno':'1 109 1'}
STRONG='mon 6,100,2000,300,53,17,163,89';WEAK='mon 4,3,10,1,10'
def scene(c,o,m):
    L=['state build/ui_kit.state','badges','item 350 1','item 1 3','flag 0x23d',WEAK if o=='lose' else STRONG,'only','rt 1' if o in('run','catch') else 'rt 2','talk '+C[c]+' 2']
    if m=='rt':
        L+=['until 1500','k _450']   # the meeting of a legendary creature takes six seconds; a press during it only skips it
        L+={'win':['fight 9000'],'lose':['fight 9000'],'run':['press run','fight 1500'],'catch':['press bag','k _200 R3 _80 R3 _80 D3 _20 A3 _60 A3 _300','mash 1500 3']}[o]
    else:
        L+=['menu 3000']
        L+={'win':['mash 2500'],'lose':['mash 2500'],'run':['k D3 _10 R3 _10 A3 _200'],'catch':['k R3 _10 A3 _200 R3 _80 R3 _80 D3 _20 A3 _60 A3 _300','mash 1500 3']}[o]
    L+=['mash 900 3','hurry 3000','free','pic end','marks x']
    return '\n'.join(L)+'\n'
def one(a):
    c,o,m=a;n=f'_o_{c}_{o}_{m}';open(f'tools/play/{n}.txt','w').write(scene(*a));d=f'shots/play/{n}';os.makedirs(d,exist_ok=True)
    e={**os.environ,'HD_PLAY':f'tools/play/{n}.txt','HD_RTDBG':'1'}
    if m=='turns':e['HD_STANDTURNS']='1'
    t=subprocess.run([BIN,'--mute','--check','play','--out',d],env=e,capture_output=True,text=True).stdout
    open(d+'/out.txt','w').write(t);os.remove(f'tools/play/{n}.txt')
    k=re.search(r'marks: x (.*?) \|(.*)',t);w=[l for l in t.splitlines() if re.search('WRONG|STUCK|no real|does not end',l)]
    return a,(k.group(1) if k else None),set(k.group(2).split()) if k else set(),w
A=[(c,o,m) for c in C for o in(sys.argv[1:] or ['win','run','lose','catch']) for m in('rt','turns')]
with ThreadPoolExecutor(8) as p:R={r[0]:r[1:] for r in p.map(one,A)}
bad=0
for c,o,m in A:
    if m=='turns':continue
    x,y=R[c,o,'rt'],R[c,o,'turns'];tie=lambda t:(t or '').replace('outcome 3','outcome 2')   # it blew itself up and took the last one along: lost as well
    if x[0] and tie(x[0])==tie(y[0]) and x[1]==y[1] and not x[2] and not y[2]:continue
    bad+=1;print('  ',c,o,'| real time:',x[0],'| by turns:',y[0],'| marks only here',sorted(x[1]-y[1]),'only there',sorted(y[1]-x[1]),x[2],y[2])
print(f'standing: {len(A)//2} endings like the original, wrong: {bad or "none"}')
