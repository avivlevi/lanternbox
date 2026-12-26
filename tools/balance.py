#!/usr/bin/env python3
"""Thousands of fights without a picture: moving the trainer (0), moving the creature (1), the original by turns (2).

usage: tools/balance.py [fights per question] [name=value,... (numbers of PlayTune in src/playas.h)]
       tools/balance.py 400 --json out.json      keeps the numbers for the page
Needs rom/game.gba and three saved states on open ground (PLACES). About a minute with 400.
"""
import collections, json, os, statistics as st, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

args = [a for i, a in enumerate(sys.argv[1:]) if not a.startswith('--') and sys.argv[i] not in ('--json', '--only')]
N = int(args[0]) if args else 400
TUNE = args[1] if len(args) > 1 and '=' in args[1] else ''
OUT = sys.argv[sys.argv.index('--json') + 1] if '--json' in sys.argv else None
JOBS = int(os.environ.get('JOBS', 7))
BIN = os.environ.get('HD_BIN', './build/hd2d')
rom = open('rom/game.gba', 'rb').read()
PLACES = ['build/area_3.19.state', 'build/lass.state', 'build/viridian.state', 'build/qa_wild.state']   # the parts of a question take turns
BASE = lambda sp: rom[0x254784 + 28 * sp:0x254784 + 28 * sp + 28]


def run(way, skill, kind, seed, n):
    env = dict(os.environ, HD_PACK='none', HD_TUNE=TUNE, HD_BALANCE=f'{way},{skill},{kind},{seed},{n}')
    out = subprocess.run([BIN, '--mute', '--state', PLACES[seed % len(PLACES)], '--size', '64x64', '--shot', '/dev/null'],
                         env=env, capture_output=True, text=True, timeout=300).stdout
    rows = []
    for l in out.splitlines():
        if not l.startswith('B '):
            continue
        f = l.split()
        us, them = l.split(' us ')[1].split(' them ')
        rows.append(dict(way=way, skill=skill, kind=kind, id=int(f[4]), won=int(f[6]), time=float(f[8]), left=int(f[10]),
                         fell=int(f[14]), us=[tuple(map(int, x.split(','))) for x in us.split()],
                         them=[tuple(map(int, x.split(','))) for x in them.split()]))
    if len(rows) < n * .9:
        sys.exit(f'only {len(rows)} of {n} fights: {out[-300:]} {PLACES[seed % len(PLACES)]}')
    return rows


def ask(plan):
    jobs = []
    for way, skill, kind, n in plan:
        parts = max(4, n // 300)
        jobs += [(way, skill, kind, s + 1, n // parts) for s in range(parts)]
    with ThreadPoolExecutor(JOBS) as ex:
        return [r for rows in ex.map(lambda j: run(*j), jobs) for r in rows]


def rate(rows):
    return 100 * sum(r['won'] for r in rows) / max(1, len(rows))


ONLY = [int(c) for c in sys.argv[sys.argv.index('--only') + 1]] if '--only' in sys.argv else [0, 1, 2]
WAYS = {0: 'trainer', 1: 'creature', 2: 'by turns'}
plan = [(w, s, k, N) for w in ONLY for s in (0, 50, 100) for k in ('wild', 'trainer', 'leader', 'special')]
plan += [(w, 50, 'pair', N * 12) for w in ONLY] + [(w, 50, 'level', N) for w in ONLY]
R = ask(plan)
pick = lambda **q: [r for r in R if all(r[k] == v for k, v in q.items())]
res = {'fights': len(R), 'tune': TUNE, 'rate': {}, 'time': {}, 'level': {}, 'corr': {}, 'kind': {}, 'mon': {}}
print(f'{len(R)} fights {TUNE}\nwon % (median seconds, longest tenth from)   beginner        ordinary        very good')
for k in ("wild", "trainer", "leader", "special"):
    for w in ONLY:
        line = f'  {k:8} {WAYS[w]:9}'
        for s in (0, 50, 100):
            q = pick(way=w, skill=s, kind=k)
            t = sorted(r['time'] for r in q)
            res['rate'][f'{k},{w},{s}'] = rate(q)
            res['time'][f'{k},{w},{s}'] = [st.median(t), t[len(t) * 9 // 10]]
            line += f'   {rate(q):4.0f} ({st.median(t):4.0f},{t[len(t) * 9 // 10]:4.0f})'
        print(line)
print('other side higher by      ' + ''.join(f'{d:6d}' for d in (-8, -4, 0, 4, 8)))
for w in ONLY:
    v = [rate(pick(way=w, kind='level', id=d)) for d in (-8, -4, 0, 4, 8)]
    res['level'][w] = v
    print(f'  {WAYS[w]:22}' + ''.join(f'{x:6.0f}' for x in v))

# what decides a fight between two of the same level: which own value goes together with winning
names = ['health', 'attack', 'defence', 'speed', 'sp.att', 'sp.def']


def corr(a, b):
    ma, mb = st.mean(a), st.mean(b)
    s = (sum((x - ma) ** 2 for x in a) * sum((y - mb) ** 2 for y in b)) ** .5
    return sum((x - ma) * (y - mb) for x, y in zip(a, b)) / s if s else 0


print('goes together with winning ' + ''.join(f'{n:>9}' for n in names + ['weight']))
import math
kilo = lambda sp: math.log10(max(1, int.from_bytes(rom[0x44E850 + 36 * sp + 14:0x44E850 + 36 * sp + 16], 'little') / 10))
for w in ONLY:
    q = pick(way=w, kind='pair')
    c = []
    for i in range(6):
        c.append(corr([BASE(r['us'][0][0])[i] - BASE(r['them'][0][0])[i] for r in q], [r['won'] for r in q]))
    c.append(corr([kilo(r['us'][0][0]) - kilo(r['them'][0][0]) for r in q], [r['won'] for r in q]))
    res['corr'][w] = c
    print(f'  {WAYS[w]:25}' + ''.join(f'{x:9.2f}' for x in c))


def group(sp):
    b = BASE(sp)
    kg = 10 ** kilo(sp)
    out = []
    out.append('fast' if b[3] >= 90 else 'slow' if b[3] <= 45 else 'middling')
    if kg >= 80: out.append('heavy')
    if 2 in (b[6], b[7]): out.append('flying')
    return out


print('own creature is            ' + ''.join(f'{g:>10}' for g in ('fast', 'middling', 'slow', 'heavy', 'flying')))
for w in ONLY:
    line = f'  {WAYS[w]:25}'
    for g in ('fast', 'middling', 'slow', 'heavy', 'flying'):
        q = [r for r in pick(way=w, kind='pair') if g in group(r['us'][0][0])]
        res['kind'][f'{w},{g}'] = rate(q)
        line += f'{rate(q):10.0f}'
    print(line)
# single creatures, enough fights each: the best and the worst
for w in ONLY:
    d = collections.defaultdict(list)
    for r in pick(way=w, kind='pair'):
        d[r['us'][0][0]].append(r['won'])
    v = {sp: 100 * sum(x) / len(x) for sp, x in d.items() if len(x) >= 8}
    res['mon'][w] = v
    if v:
        s = sorted(v, key=v.get)
        print(f'  {WAYS[w]:9} spread {st.pstdev(v.values()):.0f}, always win {sum(x > 97 for x in v.values())}, never {sum(x < 3 for x in v.values())} of {len(v)}; best {[(x, round(v[x])) for x in s[-6:]]} worst {[(x, round(v[x])) for x in s[:6]]}')
long_ = [r for r in R if r['way'] < 2 and r['time'] > 400]
if long_ and '--long' in sys.argv:
    print('\n'.join(f"  {r['way']} {r['kind']} {r['us']} {r['them']}" for r in long_[:25]))
print('never ended:', {WAYS[w]: sum(r['way'] == w for r in long_) for w in (0, 1)})
if OUT:
    json.dump(res, open(OUT, 'w'))
