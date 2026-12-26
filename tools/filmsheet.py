"""one sheet of pictures for each film of tools/filmself.sh, to be looked at"""
import sys, glob, os
from PIL import Image
for name in sys.argv[1:]:
    F = sorted(glob.glob(f'shots/films/s_{name}_*.bmp'))
    if not F: continue
    o = Image.new('RGB', (4 * 480, 270 * ((len(F) + 3) // 4)))
    for i, f in enumerate(F): o.paste(Image.open(f).convert('RGB').resize((480, 270)), (i % 4 * 480, i // 4 * 270))
    o.save(f'shots/films/{name}.jpg')
    for f in F: os.remove(f)
