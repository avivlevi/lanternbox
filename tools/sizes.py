#!/usr/bin/env python3
# Do the sizes follow the public lists the way he wants it? usage: tools/sizes.py
# 1. heights and weights in his game file are those of the public list. 2. whoever is taller in the list is never shorter in the game. 3. Charmander is about as tall as
# the hero, and only the tiny ones (up to 0.3 m) are clearly smaller than that. 4. from 2.5 m on the height is the true one, up to the cap.
# Those whose stated height is their length (coiled or lying down) may stand lower than their length, never higher.
import csv,os,subprocess
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'))
LYING={11,23,24,95,129,130,147,148,162,206,208,268,289,321,329,336,350,367,368,382,384}; HERO=1.46; CAP=3.4/(19/16)
want={int(r['number']):(int(r['decimetres'])/10,int(r['hectograms'])/10) for r in csv.DictReader(open('tools/heights.csv'))}
os.makedirs('build/check',exist_ok=True)
out=subprocess.run([os.environ.get('HD_BIN','./build/hd2d'),'--mute','--check','sizes','--areas','3.0','--out','build/check'],capture_output=True,text=True,errors='replace',timeout=60).stdout
bad=[];n=0;S={}
for l in out.splitlines():
    if not l.startswith('size '): continue
    k,h,t,w=l.split()[1:]; k=int(k); S[k]=float(h); T,W=want[k]; n+=1
    if (float(t),float(w))!=(T,W): bad.append(f'{k}: the game file says {t} m {w} kg, the list {T} m {W} kg')
up=sorted((want[k][0],S[k],k) for k in S if k not in LYING)
for (a,s,i),(b,r,j) in zip(up,up[1:]):
    if r<s-.004 or (a==b and abs(r-s)>.004): bad.append(f'{i} is {a} m and {j} is {b} m, but they stand {s:.2f} and {r:.2f} heroes tall')
for t,s,k in up:
    if t>=2.6 and abs(s-min(t/HERO,CAP))>.02: bad.append(f'{k}: {s:.2f} heroes tall, should be {min(t/HERO,CAP):.2f}')
    if t>.3 and s<.75: bad.append(f'{k}: {t} m is not tiny, but it stands only {s:.2f} heroes tall')
    if t<=.3 and not .3<s<.7: bad.append(f'{k}: {t} m is tiny, but it stands {s:.2f} heroes tall')
for k in LYING&set(S):
    if not .3<S[k]<=max([s for t,s,_ in up if t<=want[k][0]]+[.7])+.01: bad.append(f'{k}: lies or is coiled, but stands {S[k]:.2f} heroes tall')
if not .88<S.get(4,0)<1.04: bad.append(f'4: should be about as tall as the hero, is {S.get(4,0):.2f}')
print('\n'.join(bad)); print(f'sizes: {n} creatures, open findings: {len(bad)+(n!=386)}')
