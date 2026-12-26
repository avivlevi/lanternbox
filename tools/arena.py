#!/usr/bin/env python3
"""How much room does a fight have? Begins the real fight with every trainer who can be spoken to, in the place where they stand.
  arena.py leaders        the eight gym leaders, the four and the champion: does each ground open, is there room, does the camera see it? (part of all.sh; HD_LEADER=0 closes them all: that must be found)
  arena.py all [0..8]     every trainer of the game, as it is or with one leader's ground for everybody (HD_LEADER)
Pictures and numbers in shots/arena/<which>/ (never committed: they hold game art)."""
import json, os, subprocess, sys, time
from collections import Counter
from concurrent.futures import ThreadPoolExecutor

os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
GYMS = {414: ('6.2', 'rock'), 415: ('7.5', 'water'), 416: ('9.6', 'lightning'), 417: ('10.16', 'grass'),
        418: ('11.3', 'poison'), 420: ('14.3', 'mind'), 419: ('12.0', 'fire'), 350: ('5.1', 'earth'),
        410: ('1.75', 'the first of the four'), 411: ('1.76', 'the second'), 412: ('1.77', 'the third'), 413: ('1.78', 'the fourth'), 438: ('1.75+13', 'the champion')}

# these cannot be begun from here (one wants a story first, somebody else's fight comes before the other): their ground is opened for the other trainer of the gym
STAND_IN = {'6.2': '1', '7.5': '2', '1.75+13': '13'}   # the champion speaks first and at length: his ground is opened for the first of the four


def battles():
    code = open('tools/check.py').read().split('\ndef run(')[0]
    args, sys.argv = sys.argv, ['x', 'status']
    G = {'__name__': 'check', '__file__': os.path.abspath('tools/check.py')}
    exec(compile(code, 'check', 'exec'), G)
    sys.argv = args
    return G['fromfile']('battles')


def fights(area, which, env):
    d = f'shots/arena/{which}/{area}'
    os.makedirs(d, exist_ok=True)
    if os.path.exists(d + '/log.jsonl'):
        os.remove(d + '/log.jsonl')
    try:
        subprocess.run([os.environ.get('HD_BIN', './build/hd2d'), '--mute', '--check', 'arena', '--areas', area.split('+')[0], '--out', d],
                       env=env, capture_output=True, text=True, timeout=150, check=True)
    except (subprocess.TimeoutExpired, subprocess.CalledProcessError) as e:
        print('  trouble in', area, type(e).__name__)
    L = [json.loads(l) for l in open(d + '/log.jsonl') if l.strip().endswith('}')] if os.path.exists(d + '/log.jsonl') else []
    return [q for q in L if q['kind'] == 'room']


def main():
    began, what, env = time.time(), sys.argv[1] if len(sys.argv) > 1 else 'leaders', dict(os.environ)
    areas = [a for a, _ in GYMS.values()] if what == 'leaders' else battles()
    if len(sys.argv) > 2:
        env['HD_LEADER'] = sys.argv[2]
    which = 'leaders' if what == 'leaders' else 'all' + env.get('HD_LEADER', '')
    with ThreadPoolExecutor(int(os.environ.get('JOBS', '10'))) as p:
        ask = lambda a: {'HD_LEADER': STAND_IN[a], **env} if what == 'leaders' and a in STAND_IN else env
        R = [{**q, 'area': a} for a, L in zip(areas, p.map(lambda a: fights(a, which, ask(a)), areas)) for q in L]
    if what == 'leaders':
        bad = 0
        for t, (area, name) in GYMS.items():
            q = next((q for q in R if q['area'] == area and q['pic'] and (q['trainer'] == t or area in STAND_IN)), None)
            ok = q and q['pic'] and q['room'] >= 50 and q['seen'] >= (.75 if area.startswith('1.') else .85)
            bad += not ok
            if not ok:
                print(f'  {area} the ground of {name}:', f"room {q['room']}, seen {q['seen']} {q['text']}" if q else 'no fight stood')
        print(f'fights of the leaders: {len(GYMS) - bad} of {len(GYMS)} with room ({time.time() - began:.0f} s)')
        sys.exit(bad > 0)
    L = [q for q in R if q['pic']]
    small, seen = (lambda n: sum(q['room'] < n for q in L)), (lambda n: sum(q['seen'] < n for q in L))
    print(f"{len(R)} trainers, {len(L)} fights stood; room under 25 squares: {small(25)}, under 35: {small(35)}; "
          f"seen under 80%: {seen(.8)}, under 65%: {seen(.65)}; {dict(Counter(q['text'] for q in R if q['text']))}; {time.time() - began:.0f} s")


main()
