from PIL import Image,ImageDraw
from pathlib import Path
im=Image.new('RGBA',(512,512))
d=ImageDraw.Draw(im)
d.rounded_rectangle((0,0,511,511),118,'#171040')
for i in range(-134,135):
    w=(134**2-i*i)**.5
    d.line((256-w,250+i,256+w,250+i),(255,158-i//2,117+i//5))
for i in [0,1,2,3]:
    d.rectangle((120,286+i*22,392,289+i*23),'#171040')
ring=Image.new('RGBA',im.size)
ImageDraw.Draw(ring).ellipse((34,204,478,308),outline='#6cfbf9',width=19)
ring=ring.rotate(24,resample=Image.Resampling.BICUBIC)
im.alpha_composite(ring)
d.ellipse((111,295,193,377),fill='#fdf5db',outline='#ed5484',width=10)
for x,y in [(96,153),(380,87),(360,409)]:
    d.polygon([(x-20,y),(x-4,y-4),(x,y-24),(x+4,y-4),(x+20,y),(x+4,y+4),(x,y+24),(x-4,y+4)],fill='white')
for n in (86,108,128,172):
    p=Path('icons')/f'{n}x{n}'
    p.mkdir(parents=True,exist_ok=True)
    im.resize((n,n),Image.Resampling.LANCZOS).save(p/'orbite.png')
