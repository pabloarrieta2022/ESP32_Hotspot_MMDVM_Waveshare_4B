#!/usr/bin/env python3
"""UI layout illustration using the real C++ globe renderer and firmware flag table."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
import tempfile,struct,subprocess
ROOT=Path(__file__).resolve().parents[1]
BG='#081323';CARD='#112236';CARD2='#1a3045';INK='#eff7ff';MUTED='#98b1c7';CYAN='#3ed5ed';GREEN='#51ddaa';AMBER='#ffc54b'
def font(n,b=False):return ImageFont.truetype('DejaVuSans-Bold.ttf' if b else 'DejaVuSans.ttf',n)
def txt(d,p,s,n=15,c=INK,b=False):d.text(p,s,font=font(n,b),fill=c)
def button(d,xy,s,active=False,n=15):
 d.rounded_rectangle(xy,8,fill=CYAN if active else CARD2)
 a,b,c,e=xy;d.text(((a+c)//2,(b+e)//2),s,font=font(n,True),fill=BG if active else INK,anchor='mm')
def bitmap(p,w,h):
 v=struct.unpack('<'+str(w*h)+'H',p.read_bytes());return Image.frombytes('RGB',(w,h),bytes(c for k in v for c in (((k>>11)&31)*255//31,((k>>5)&63)*255//63,(k&31)*255//31)))
def world(t,kind,iso,callsign,name,country,mode,style):
 im=Image.new('RGB',(480,480),BG);d=ImageDraw.Draw(im);txt(d,(15,8),'Mundo',30,b=True);button(d,(252,9,354,35),style,n=12);button(d,(362,7,468,40),'DEMO',n=13);d.line((15,46,465,46),fill='#2a4660')
 im.paste(bitmap(t/(kind+'.rgb565'),320,320),(80,49))
 d.rounded_rectangle((12,371,468,423),11,fill=CARD);txt(d,(24,375),callsign+' / '+name,20,b=True);im.paste(bitmap(t/(iso+'.rgb565'),24,18),(428,377));txt(d,(24,403),country,13,MUTED);txt(d,(295,402),mode,13,CYAN,True)
 d.line((0,430,480,430),fill='#2a4660')
 for i,lab in enumerate(['MUNDO','RADIO','RED','SISTEMA']):button(d,(4+i*119,437,118+i*119,473),lab,i==0,12)
 return im
def selector():
 im=Image.new('RGB',(480,480),BG);d=ImageDraw.Draw(im);txt(d,(15,8),'Modos de radio',27,b=True);d.line((15,46,465,46),fill='#2a4660');txt(d,(16,56),'ACTIVO: DMR / ENLACE OK',13,CYAN)
 modes=['DMR','YSF','D-STAR','M17','NXDN','P25','C4FM > DMR','DMR > YSF','NXDN > DMR','DMR > NXDN','C4FM > NXDN','NXDN > YSF','C4FM > P25','P25 > YSF']
 for i,m in enumerate(modes):
  x=12+i%2*232;y=80+i//2*42;button(d,(x,y,x+224,y+38),m,i==0,17)
 txt(d,(16,373),'Nuevos Cross Mode: experimentales / ajustar en web.',12,MUTED);button(d,(12,394,136,424),'RF OFF',n=13);button(d,(10,430,470,472),'VOLVER',n=17);return im
with tempfile.TemporaryDirectory() as tmp:
 t=Path(tmp);exe=t/'frames'
 subprocess.run(['g++','-std=c++17','-O2','-I.','-Itests/host_globe_stubs','tests/host_touch_frames.cpp','src/display/waveshare_globe.cpp','-o',str(exe)],cwd=ROOT,check=True)
 subprocess.run([str(exe),tmp],check=True)
 a=world(t,'home','AR','LU5FB','Demo','Argentina','DMR TG 7227','Orbital')
 b=world(t,'japan','JP','JA0DEMO','Demo','Japón','C4FM > P25','Atlas')
 c=selector()
 canvas=Image.new('RGB',(1544,620),'#0b1727');d=ImageDraw.Draw(canvas)
 txt(d,(24,18),'Waveshare 4B · v0.9.0',31,CYAN,True);txt(d,(24,60),'Controles sobre el globo · banderas locales · ocho Cross Mode',19,MUTED)
 for i,(m,l) in enumerate([(a,'Orbital / país de reposo'),(b,'Atlas / origen de la llamada'),(c,'Selector de radio')]):
  x=24+i*508;canvas.paste(m,(x,102));txt(d,(x,589),l,17,INK,True)
 canvas.save(ROOT/'docs/images/mundo-touch.png')
 c.save(ROOT/'docs/images/crossmode.png')
