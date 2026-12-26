# Bakes Inter Display and the OpenBot eyes into font.h
from PIL import Image,ImageDraw,ImageFont
from pathlib import Path
F=str(Path.home()/'Library/Fonts/InterDisplay-%s.otf')
extra=['…','°','·','’']           # bytes 127..130
full=[chr(i) for i in range(32,127)]+extra
digits=[chr(i) for i in range(45,59)]
with open('font.h','w') as f:
 def arr(t,n,v):
  print('static const %s %s[]={'%(t,n),file=f)
  for i in range(0,len(v),120):print(','.join(map(str,v[i:i+120]))+',',file=f)
  print('};',file=f)
 for tag,face,n,chars in [('f13','SemiBold',13,full),('f15','Medium',15,full),('f19','SemiBold',19,full),('f27','SemiBold',27,full),('f56','SemiBold',56,full)]:
  font=ImageFont.truetype(F%face,n)
  if n>50:
   try:font=ImageFont.truetype(F%face,n,layout_engine=ImageFont.Layout.BASIC)
   except Exception:pass
  h=round(n*1.22);base=round(n*.95);data=[];w=[];off=[]
  num=round(max(font.getlength(c) for c in '0123456789'))
  for c in chars:
   a=font.getlength(c);k=num if c.isdigit() else max(1,round(a))
   w.append(k);off.append(len(data))
   im=Image.new('L',(k,h));ImageDraw.Draw(im).text(((k-a)/2,base),c,255,font,anchor='ls')
   data+=list(im.tobytes())
  arr('uint8_t',tag+'w',w);arr('uint32_t',tag+'o',off);arr('uint8_t',tag+'d',data)
  print('static const Font %s={%d,%d,%d,%sw,%so,%sd};'%(tag,h,ord(chars[0]),len(chars),tag,tag,tag),file=f)
 eyes=["43.55 93.61 64.69 81.41 36.48 108.04 79.67 83.11 35.93 122.88 91.58 90.74 38.9 132.69 97.66 98.76 42.44 138.88 100.43 105.4 46.9 143.83 101.97 112.04 55.08 149.51 101.83 122.52 73.01 152.43 94.14 140.23","145.65 93.61 166.79 81.41 140.83 101.52 175.58 81.46 138.3 109.53 183.18 83.63 137.55 117.43 189.67 87.33 139.67 129.39 197.88 95.78 142.92 136.32 201.52 102.48 149.03 143.86 204.07 112.08 159.14 150.37 203.51 124.75 169.28 152.61 199.82 134.98"]
 for tag,W in [('eye_s',34),('eye_l',62)]:
  S=8;k=W*S/182;H=round(84*W/182)
  im=Image.new('L',(W*S,H*S));d=ImageDraw.Draw(im)
  for e in eyes:
   v=list(map(float,e.split()));p=[((x-29)*k,(y-75)*k) for x,y in zip(v[::2],v[1::2])]
   lw=9.5*k;d.line(p,255,round(lw),joint='curve')
   for x,y in (p[0],p[-1]):d.ellipse((x-lw/2,y-lw/2,x+lw/2,y+lw/2),255)
  im=im.resize((W,H),Image.LANCZOS);arr('uint8_t',tag,list(im.tobytes()))
  print('static const int %s_w=%d,%s_h=%d;'%(tag,W,tag,H),file=f)
