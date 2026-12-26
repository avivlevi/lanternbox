#!/usr/bin/env python3
"""crash reports of the Mac program, one line per cause.   usage: tools/crashes.py [MINUTES back, default 60]"""
import glob,json,os,subprocess,sys,time
from collections import defaultdict
back=float(sys.argv[1]) if len(sys.argv)>1 else 60; C=defaultdict(list); others=0
# only the programs of this folder: other copies of the project work on the same Mac, and their crashes are theirs
here=os.path.dirname(os.path.abspath(__file__))+'/../build/'
mine=set(q.split()[1].lower() for q in subprocess.run(['dwarfdump','--uuid',*glob.glob(here+'hd2d*[!.]')],capture_output=True,text=True).stdout.splitlines() if q.startswith('UUID'))
for f in [f for w in ('','Retired/') for f in glob.glob(os.path.expanduser('~/Library/Logs/DiagnosticReports/'+w+'hd2d*.ips'))]:   # the system moves old reports away
    m=os.path.getmtime(f)
    if time.time()-m>back*60: continue
    try:
        t=open(f).read(); d=json.loads(t[t.index('\n')+1:]); fr=[x for x in d['threads'] if x.get('triggered')][0]['frames']
    except Exception as e: C[('unreadable',str(e),'')].append(m); continue
    if mine and str(d['usedImages'][0].get('uuid')).lower() not in mine: others+=1; continue
    own=[q.get('symbol','?').split('(')[0][:40] for q in fr if q.get('symbol') and not any(w in q['symbol'] for w in ('pthread','abort','sanitizer','terminate','cxa','std::','sigtramp','dispatch','tsan'))]
    C[(d.get('procName'),d['exception'].get('subtype') or d['exception'].get('type'),' < '.join(own[:4]))].append(m)
for k,v in sorted(C.items(),key=lambda q:-len(q[1])): print(f"{len(v):4} x {k[0]}: {k[1]}  in {k[2]}  ({time.strftime('%H:%M:%S',time.localtime(min(v)))} to {time.strftime('%H:%M:%S',time.localtime(max(v)))})")
if not C: print('no crash')
if others: print(f'{others:4} of programs that are not in this folder (another copy, or built anew since)')
