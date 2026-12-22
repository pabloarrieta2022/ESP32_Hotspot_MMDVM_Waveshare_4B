#!/usr/bin/env python3
"""Static illustration of 480px UI; same atlas and orthographic equations.
Not a screenshot of a physical LCD. Requires numpy and Pillow."""
import re, numpy as np
from PIL import Image,ImageDraw,ImageFont
from pathlib import Path
root=Path(__file__).resolve().parents[1]
s=(root/'src/display/globe_atlas.h').read_text()
codes=re.findall(r'"([A-Z]{2})"',s.split('ATLAS_ISO')[1].split('};')[0])
rle=np.array([int(x) for x in re.findall(r'\d+',s.split('ATLAS_RLE')[1].split('{')[1].split('}')[0])],dtype=np.int32)
tex=np.repeat(rle[1::2],rle[::2]).reshape(720,1440)
def rgb565(v): return np.array([(v>>11)*255//31,((v>>5)&63)*255//63,(v&31)*255//31])
BG=(8,19,35);CARD=(17,34,54);CARD2=(26,48,69);INK=(239,247,255);MUTED=(152,177,199);CYAN=(62,213,237);GREEN=(81,221,170);GOLD=(255,197,75)
def globe(lat,lon,code):
 n=160
 y,x=np.mgrid[:n,:n];u=(x+.5-n/2)/(n/2-.5);v=(n/2-y-.5)/(n/2-.5)
 valid=u*u+v*v<1;z=np.sqrt(np.maximum(0,1-u*u-v*v))
 sc,cc=np.sin(np.deg2rad(lat)),np.cos(np.deg2rad(lat))
 ty=np.clip(((np.pi/2-np.arcsin(np.clip(v*cc+z*sc,-1,1)))*720/np.pi).astype(int),0,719)
 tx=((np.arctan2(u,z*cc-v*sc)+np.deg2rad(lon)+np.pi)*1440/2/np.pi).astype(int)%1440
 ids=tex[ty,tx].copy();ids[~valid]=0
 target=codes.index(code)+1;selected=(ids==target)&valid
 edge=np.zeros_like(valid)
 edge[1:,:]|=ids[1:,:]!=ids[:-1,:];edge[:-1,:]|=ids[1:,:]!=ids[:-1,:]
 edge[:,1:]|=ids[:,1:]!=ids[:,:-1];edge[:,:-1]|=ids[:,1:]!=ids[:,:-1]
 pal=np.array([rgb565(c) for c in [0x5CC9,0x7D6B,0x8D6A,0xA5EA,0x4D6D,0x7D8E,0xA60E,0x548A]])
 color=pal[(ids*37)%8].astype(float);color[ids==0]=rgb565(0x2499);color[ids==255]=rgb565(0xA5F1)
 light=np.clip(125+100*z-35*u+32*v,75,255)
 light[(ids!=0)&edge]*=.66;color*=light[:,:,None]/255
 color[selected]=rgb565(0xFE20)*np.maximum(170,light[selected])[:,None]/255
 color[selected&edge]=rgb565(0xFFFB);color[(z<.075)&valid&~selected]=rgb565(0x651A);color[~valid]=BG
 im=Image.fromarray(np.uint8(color)).resize((320,320),Image.Resampling.NEAREST);d=ImageDraw.Draw(im)
 d.ellipse((153,153,167,167),outline=(255,255,230),width=2);d.ellipse((158,158,162,162),fill=(255,255,230))
 return im
def font(size,bold=False):
 return ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans'+('-Bold' if bold else '')+'.ttf',size)
def panel(page):
 im=Image.new('RGB',(480,480),BG);d=ImageDraw.Draw(im)
 def t(x,y,s,size=17,c=INK,b=False,anchor='la'):d.text((x,y),s,font=font(size,b),fill=c,anchor=anchor)
 def pill(x,y,w,h,label,on=False,c=CYAN):
  d.rounded_rectangle((x,y,x+w,y+h),10,fill=c if on else CARD2);t(x+w/2,y+h/2,label,14,BG if on else INK,True,'mm')
 def tile(x,y,w,h,lab,val):
  d.rounded_rectangle((x,y,x+w,y+h),14,fill=CARD);t(x+13,y+8,lab,15,MUTED);t(x+13,y+33,val,22,CYAN,True)
 if page==1:
  t(15,7,'Mundo',30,INK,True);pill(264,9,94,30,'AUTO',True);pill(368,9,100,30,'DEMO')
  im.paste(globe(-33.5,-64.2,'AR'),(80,49));pill(5,184,73,38,'GIRAR');pill(402,184,73,38,'FOCO',True)
  d.rounded_rectangle((12,371,468,423),11,fill=CARD);t(24,376,'LU0DEMO  /  TG 722',16,CYAN,True);t(24,399,'Argentina  ·  DEMO',15,MUTED)
 else:
  t(15,7,'Radio',30,INK,True);pill(350,9,116,30,'Wi-Fi OK',True,GREEN)
  t(16,42,'LU4FXXX / 7221001',19,MUTED)
  d.rounded_rectangle((12,76,468,282),17,fill=CARD)
  pill(24,88,178,30,'NET > RF',True,GOLD)
  t(24,122,'LU0DEMO',42,INK,True);t(26,180,'Argentina',23,MUTED,True);t(26,210,'Origen estimado',16,MUTED)
  d.line((26,233,456,233),fill=(42,70,96));t(26,242,'DMR / TG 722',20,GOLD,True);t(452,242,'0:08',20,INK,True,'ra')
  tile(12,293,224,70,'RX MHz','434.3000');tile(244,293,224,70,'TX MHz','434.3000')
  d.rounded_rectangle((12,373,468,418),10,fill=CARD2);t(25,386,'DMR / CC 1',16,INK,True);t(454,386,'MASTER ONLINE',15,GREEN,True,'ra')
 d.line((0,430,480,430),fill=(42,70,96))
 for n,label in enumerate(['RADIO','MUNDO','RED','SISTEMA']):
  x=4+n*119
  if n==page:d.rounded_rectangle((x,437,x+114,473),9,fill=CARD2);d.rounded_rectangle((x+42,471,x+72,474),1,fill=CYAN)
  t(x+57,454,label,15,CYAN if n==page else MUTED,True,'mm')
 return im
out=Image.new('RGB',(988,514),(229,237,244))
out.paste(panel(0),(8,8));out.paste(panel(1),(500,8))
d=ImageDraw.Draw(out);d.text((494,501),'Vista conceptual a escala 480 × 480 · DEMO, no captura de hardware',font=font(12),fill=(40,55,75),anchor='mm')
(root/'docs').mkdir(exist_ok=True);out.save(root/'docs/preview_ui_v020.png')
print('Preview generated')
