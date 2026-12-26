#!/usr/bin/env python3
"""tools/look.py OUT.jpg STATE[,STATE...] LOOK[,LOOK...] [size] [width]  one row for each state, one column for each value of HD_LOOK"""
import os, subprocess, sys, tempfile
from PIL import Image
out, states, looks = sys.argv[1], sys.argv[2].split(','), sys.argv[3].split(',')
size = sys.argv[4] if len(sys.argv) > 4 else '1424x1000'; width = int(sys.argv[5]) if len(sys.argv) > 5 else 1000
W, H = map(int, size.split('x')); tmp = tempfile.mkdtemp(); jobs = []
for s in states:
    f = f'build/look/{s}.state'; f = f if os.path.exists(f) else f'build/{s}.state'
    for l in looks:
        jobs.append(subprocess.Popen(['./build/hd2d', '--state', f, '--mute', '--size', size, '--time', os.environ.get('TOD', '0'), '--keys', '_90', '--shot', f'{tmp}/{s}_{l}.bmp'], env={**os.environ, 'HD_LOOK': l}, stdout=subprocess.DEVNULL))
        if len(jobs) >= 6: jobs.pop(0).wait()
for j in jobs: j.wait()
h = round(width * H / W); sheet = Image.new('RGB', (width * len(looks), h * len(states)))
for r, s in enumerate(states):
    for c, l in enumerate(looks): sheet.paste(Image.open(f'{tmp}/{s}_{l}.bmp').convert('RGB').resize((width, h), Image.LANCZOS), (c * width, r * h))
sheet.save(out, quality=90)
