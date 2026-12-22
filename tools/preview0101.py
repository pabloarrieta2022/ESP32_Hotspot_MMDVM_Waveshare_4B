#!/usr/bin/env python3
"""Real C++ map renderer outputs on PC; layout for release documentation."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
import tempfile,subprocess,struct
ROOT=Path(__file__).resolve().parents[1]
BG='#0b1727';CARD='#11253a';INK='#f4faff';MUTED='#a3b9cd';CYAN='#3ed5ed'
def font(n,b=False):return ImageFont.truetype('DejaVuSans-Bold.ttf' if b else 'DejaVuSans.ttf',n)
def text(d,xy,s,n=18,color=INK,b=False):d.text(xy,s,font=font(n,b),fill=color)
def bmp(path,w,h):
 values=struct.unpack('<'+str(w*h)+'H',path.read_bytes())
 return Image.frombytes('RGB',(w,h),bytes(c for k in values for c in (((k>>11)&31)*255//31,((k>>5)&63)*255//63,(k&31)*255//31)))
with tempfile.TemporaryDirectory() as tmp:
 t=Path(tmp);exe=t/'frames'
 subprocess.run(['g++','-std=c++17','-O2','-I.','-Itests/host_globe_stubs','tests/host_province_frames.cpp','src/display/waveshare_globe.cpp','-o',str(exe)],cwd=ROOT,check=True)
 subprocess.run([str(exe),tmp],check=True)
 im=Image.new('RGB',(1512,870),BG);d=ImageDraw.Draw(im)
 text(d,(24,16),'MMDVM Waveshare 4B  ·  v0.10.1',32,CYAN,True)
 text(d,(24,61),'Zoom provincial por indicativo   |   Render del firmware ejecutado en PC',20,MUTED)
 panels=[
  ('global','1 · Atlas Solar mundial','Argentina  ·  20/12/2026 · 16:00 UTC',448,224),
  ('santa_fe_day','2 · Atlas Solar provincial','LU5FB  ·  Santa Fe · 16:00 UTC',448,224),
  ('santa_fe_night','3 · Atlas Solar nocturno','LU5FB  ·  Santa Fe · 04:00 UTC',448,224),
  ('orbital','Orbital','LU5FB  ·  Santa Fe',320,320),
  ('atlas','Atlas','LU5FB  ·  Santa Fe',320,320),
  ('mendoza','Atlas Solar provincial','LW1MXX  ·  Mendoza (demo)',448,224)]
 for i,(name,title,subtitle,w,h) in enumerate(panels):
  x=24+(i%3)*496;y=103 if i<3 else 441;hh=318 if i<3 else 407
  d.rounded_rectangle((x,y,x+472,y+hh),12,fill=CARD)
  text(d,(x+12,y+10),title,20,INK,True);text(d,(x+12,y+38),subtitle,15,MUTED)
  im.paste(bmp(t/(name+'.rgb565'),w,h),(x+(472-w)//2,y+68+(320-h)//2 if i>=3 else y+68))
 im.save(ROOT/'docs/images/zoom-provincial-0101.png',optimize=True)
