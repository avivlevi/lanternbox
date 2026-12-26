#!/usr/bin/env python3
"""How many of the other side's attacks land on a test player, and what that does to the chance to win.

usage: tools/dodge.py [fights per question] [name=value,... (numbers of PlayTune in src/playas.h)]
HD_BIN picks the program. The habits: "" dodges when it sees an attack in time, "round" only ever runs around the other one, "careful" sees every attack and times its hop as well as a hand can.
"""
import collections, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

N = int(sys.argv[1]) if len(sys.argv) > 1 else 200
TUNE = sys.argv[2] if len(sys.argv) > 2 else ''
BIN = os.environ.get('HD_BIN', './build/hd2d')
PLACES = ['build/area_3.19.state', 'build/lass.state', 'build/viridian.state', 'build/qa_wild.state']
ASK = [('', 0), ('', 50), ('', 100), ('round', 50), ('careful', 50)]
if os.environ.get('ASK'):   # only these habits, to compare numbers quickly
    ASK = [a for a in ASK if a[0] in os.environ['ASK'].split(',')]
STYLES = ['blow', 'shot', 'beam', 'round']


def run(job):
    habit, skill, kind, seed = job
    env = dict(os.environ, HD_PACK='none', HD_TUNE=TUNE, HD_HABIT=habit, HD_BALANCE=f'1,{skill},{kind},{seed},{N // 4}')
    out = subprocess.run([BIN, '--mute', '--state', PLACES[seed % 4], '--size', '64x64', '--shot', '/dev/null'],
                         env=env, capture_output=True, text=True, timeout=300).stdout
    hits, won, n = collections.Counter(), 0, 0
    for l in out.splitlines():
        f = l.split()
        if l.startswith('H 0'):
            hits[f[2], 0] += int(f[4]); hits[f[2], 1] += float(f[6])
        elif l.startswith('B '):
            won += int(f[6]); n += 1
    return job[:3], hits, won, n


jobs = [(h, s, k, seed) for k in ('wild', 'trainer', 'leader') for h, s in ASK for seed in range(1, 5)]
total = collections.defaultdict(lambda: [collections.Counter(), 0, 0])
with ThreadPoolExecutor(int(os.environ.get('JOBS', 7))) as ex:
    for key, hits, won, n in ex.map(run, jobs):
        t = total[key]
        t[0].update(hits); t[1] += won; t[2] += n
print(f'{TUNE or "as it is"}\nof 100 attacks that land    all  ' + ''.join(f'{s:>7}' for s in STYLES) + '     won %')
for (habit, skill, kind), (h, won, n) in total.items():
    rate = lambda S: 100 * sum(h[s, 1] for s in S) / max(1, sum(h[s, 0] for s in S))
    print(f'  {kind:8}{habit or "skill " + str(skill):12} {rate(STYLES):6.0f}  ' + ''.join(f'{rate([s]):7.0f}' for s in STYLES) + f'  {100 * won / max(1, n):7.0f}')
