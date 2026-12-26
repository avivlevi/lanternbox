"""All photos of areas on one page.   sheet.py out.png columns area [area...]   (area:v_1_2 = only that photo)"""
import sys,os,glob
from PIL import Image,ImageDraw
D='shots/check/look/'; F=[]
for a in sys.argv[3:]:
    a,_,v=a.partition(':'); F+=[(a,f) for f in ([f'{D}{a}/{v}.jpg'] if v else sorted(glob.glob(D+a+'/v_*.jpg')))]
n=int(sys.argv[2]); W=1700//n; h=int(W*676/960); o=Image.new('RGB',(n*W,(len(F)+n-1)//n*h)); d=ImageDraw.Draw(o)
for k,(a,f) in enumerate(F):
    i=Image.open(f).convert('RGB').resize((W-4,h-4),Image.LANCZOS); o.paste(i,(k%n*W,k//n*h)); d.text((k%n*W+4,k//n*h+2),a+' '+os.path.basename(f)[2:-4],fill='yellow')
o.save(sys.argv[1]); print(len(F),o.size)
