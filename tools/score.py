"""The video's own music, made from nothing but sine waves and noise: score.py LIST OUT.wav

112 beats a minute; tools/trailer/list.txt puts every cut on a bar of it. It begins thin, under the original's own tune;
when the light goes over the old picture the beat comes in. Bright for the world, darker for the fight, and at the
title the melody comes back with everybody.
"""
import sys
import numpy as np
from scipy.io import wavfile
from scipy.signal import butter, sosfilt, fftconvolve

R = 48000
rng = np.random.default_rng(7)
end, first = 0, True
for l in open(sys.argv[1]):
    f = [x.strip() for x in l.split('|')]
    if l[0] in '#+' or len(f) < 4: continue
    s = dict(x.split('=') for x in (f[5].split() if len(f) > 5 else []))
    end += float(f[3]) - (0 if first else float(s.get('f', .6))); first = False
out = np.zeros((int((end + 4) * R), 2))

def hz(n): return 440 * 2 ** ((n - 69) / 12)
def put(x, t, vol, side=0.):
    i = int(t * R); x = x[:max(0, len(out) - i)]
    out[i:i + len(x), 0] += x * vol * (1 - max(0, side)); out[i:i + len(x), 1] += x * vol * (1 + min(0, side))
def T(s): return np.arange(int(s * R)) / R
def low(x, f): return sosfilt(butter(2, f, 'low', fs=R, output='sos'), x)
def bell(n, t, vol, side=0.):             # a music box
    u = T(3.2); f = hz(n)
    x = sum(a * np.sin(2 * np.pi * f * k * u) * np.exp(-u * d) for k, a, d in ((1, 1, 1.6), (2, .28, 2.6), (3.01, .16, 4.5), (5.4, .07, 9)))
    put(x * np.minimum(1, u / .004), t, vol, side)
def strings(notes, t, long, vol, bright=900, rise=1.4, fall=1.8):
    u = T(long + fall); env = np.minimum(1, u / rise) ** 1.5 * np.clip((long + fall - u) / fall, 0, 1) ** 1.3
    for n in notes:
        for side in (-.5, .5):            # two groups of players, never quite in tune with each other
            x = 0
            for det in rng.uniform(-6, 6, 3):
                f = hz(n) * 2 ** (det / 1200); ph = 2 * np.pi * f * u + .012 * f / 5 * np.sin(2 * np.pi * rng.uniform(4.6, 5.4) * u + rng.uniform(0, 6))
                x = x + sum(np.sin(k * ph) / k ** 1.25 for k in range(1, 9))
            put(low(x, bright) * env, t, vol / 6, side)
def boom(t, vol, f=46):
    u = T(4.5); x = np.sin(2 * np.pi * (f * u + 26 * (1 - np.exp(-u * 16)) / 16)) * np.exp(-u * 1.15)
    x += low(rng.normal(size=len(u)), 260) * np.exp(-u * 7) * 1.6; put(np.tanh(x * 1.5), t, vol)
def rise(t, long, vol):                   # air that comes nearer
    u = T(long); q = u / long; n = rng.normal(size=len(u)); x = np.zeros(len(u)); step = R // 20
    band = [low(n, f) for f in (300, 900, 2600, 7000)]
    k = np.clip(q * 3, 0, 2.999); i = k.astype(int); w = k - i
    x = np.choose(i, band[:3]) * (1 - w) + np.choose(i, band[1:]) * w
    put(x * q ** 2.6 * np.clip((long - u) / .04, 0, 1), t, vol)
def kick(t, vol):
    u = T(.4); put(np.tanh(1.6 * np.sin(2 * np.pi * (48 * u + 90 * (1 - np.exp(-u * 28)) / 28)) * np.exp(-u * 9)), t, vol)
def clap(t, vol):
    u = T(.3); n = rng.normal(size=len(u)); put((low(n, 5200) - low(n, 900)) * np.exp(-u * 19), t, vol, .1)
def hat(t, vol, side):
    u = T(.09); n = rng.normal(size=len(u)); put((n - low(n, 7000)) * np.exp(-u * 60), t, vol, side)
def pluck(n, t, vol, side, bright):
    u = T(.7); f = hz(n); x = sum(np.sin(2 * np.pi * f * k * u) / k * np.exp(-u * (4 + 2.5 * k)) for k in range(1, 7)); put(low(x, bright) * np.minimum(1, u / .003), t, vol, side)
def bass(n, t, vol):
    u = T(.24); x = sum(np.sin(2 * np.pi * hz(n) * k * u) / k for k in range(1, 6)); put(low(x, 420) * np.minimum(1, u / .006) * np.clip((.24 - u) / .05, 0, 1), t, vol)

BEAT = 60 / 112; BAR = 4 * BEAT
def at(bar, beat=0.): return bar * BAR + beat * BEAT
# the bass note and the three notes above it; the fight has its own, darker ones
G, D, Em, C, Am, B = (31, 62, 67, 71), (38, 62, 66, 69), (28, 64, 67, 71), (36, 64, 67, 72), (33, 64, 69, 72), (35, 63, 66, 71)
chords = [G, G, D] + [C, G] + [Em, C] + [G, D] + [Em, C, Am, B, Em] + [C, Am, B] + [G, D, C] + [Em, C, D] + [G, D, C] + [G, G, G]
tune = [(0, 74), (1, 79), (2, 78), (3, 74), (4, 71), (5, 74), (6, 76), (8, 76), (9, 79), (10, 81), (11, 79), (12, 78), (13, 74), (14, 79)]   # in beats
DROP, WALK, FIGHT, LEADER, WORLD, TITLE, LAST = 1.5, 6.5, 9, 14, 17, 23, 26

rise(at(DROP) - 1.6, 1.6, .14); boom(at(DROP), .34)
for i, n in enumerate((67, 71, 74, 79, 83, 86, 91)): bell(n, at(DROP) + i * .067, .07, -.6 + .2 * i)
for b, c in enumerate(chords):
    fight, quiet = FIGHT <= b < WORLD, b < 1 or 5 <= b < 6 or b >= LAST
    if b >= LAST + 1: break
    if b * BAR + .01 >= at(1): strings([c[0] + 12, *c[1:]], at(b), BAR, .055 if fight else .07 if b < TITLE else .10, 900 if fight else 1500, .25, .5)
    for q in range(16):
        t = at(b, q / 4)
        if t < at(DROP) - .01: continue
        if q % 4 == 0 and not quiet: kick(t, .42 if fight else .34)
        if q % 8 == 4 and not quiet: clap(t, .17 if fight else .12)
        if q % 2 and b < LAST and (not quiet or q % 4 == 3): hat(t, .035 if q % 4 == 2 else .05, .3 * (-1) ** (q // 2))
        if q % 2 == 0 and b < LAST and (not quiet or q % 8 == 0): bass(c[0] + 12 + (12 if q % 8 == 6 else 0), t, .30 if fight else .24)
        if b < LAST: pluck(c[1 + (0, 1, 2, 1, 2, 0, 1, 2)[q % 8]] + (0 if fight else 12), t, .05 if quiet else .085, .5 * np.sin(q * 1.7), 1800 if fight else 3200)
for b, n in tune[:9]: bell(n, at(WALK, b), .07, .2)
boom(at(LEADER), .40); boom(at(LEADER, 6), .30, 40)           # the leader, and the gym breaks open into an arena
rise(at(FIGHT) - 1.8, 1.8, .16); boom(at(FIGHT), .42); boom(at(FIGHT, 14), .30, 42)
rise(at(WORLD) - 1., 1., .10); boom(at(WORLD), .24)
for b, n in tune: bell(n, at(WORLD, b), .075, -.2)
rise(at(TITLE) - 2., 2., .18); boom(at(TITLE), .46, 43)
for b, n in tune: bell(n, at(TITLE, b), .12, -.15); bell(n - 12, at(TITLE, b), .05, .3)
strings((31, 43, 59, 62, 67, 71, 74), at(LAST), BAR * 1.6, .12, 2200, .2, 1.4); boom(at(LAST), .26)
for i, n in enumerate((79, 83, 86, 91)): bell(n, at(LAST) + .13 * i, .07, .15 * i)

# a big hall around everything
u = T(2.8); hall = rng.normal(size=(len(u), 2)) * np.exp(-u * 2.3)[:, None]; hall[:, 0] = low(hall[:, 0], 5200); hall[:, 1] = low(hall[:, 1], 5200)
wet = np.stack([fftconvolve(out[:, c], hall[:, c])[:len(out)] for c in (0, 1)], 1)
out = out + wet * (.16 * np.abs(out).max() / np.abs(wet).max())
out = out[:int(end * R)]
u = np.arange(len(out)); out *= np.clip((len(out) - u) / (1.2 * R), 0, 1)[:, None]
print('score %.1f s, loudest %.2f' % (end, np.abs(out).max())); out *= .55 / np.abs(out).max()
wavfile.write(sys.argv[2], R, (np.tanh(out) * 32000).astype(np.int16))
