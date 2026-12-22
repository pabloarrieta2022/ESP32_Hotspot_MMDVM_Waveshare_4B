#!/usr/bin/env python3
"""Renderer-based Atlas Solar preview and annotated touchscreen messaging layout."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
import tempfile, struct, subprocess
ROOT=Path(__file__).resolve().parents[1]
BG='#081323';CARD='#112236';CARD2='#1a3045';INK='#eff7ff';MUTED='#98b1c7';CYAN='#3ed5ed';GREEN='#51ddaa';AMBER='#ffc54b'
def font(n,b=False):return ImageFont.truetype('DejaVuSans-Bold.ttf' if b else 'DejaVuSans.ttf',n)
def txt(d,p,s,n=15,c=INK,b=False):d.text(p,s,font=font(n,b),fill=c)
def button(d,xy,s,active=False,n=15):
 d.rounded_rectangle(xy,8,fill=CYAN if active else CARD2)
 a,b,c,e=xy;d.text(((a+c)//2,(b+e)//2),s,font=font(n,True),fill=BG if active else INK,anchor='mm')
def bitmap(p,w,h):
 v=struct.unpack('<'+str(w*h)+'H',p.read_bytes());return Image.frombytes('RGB',(w,h),bytes(c for k in v for c in (((k>>11)&31)*255//31,((k>>5)&63)*255//63,(k&31)*255//31)))
def header(im,title):
 d=ImageDraw.Draw(im);txt(d,(15,8),title,30,b=True);d.line((15,46,465,46),fill='#2a4660');return d
def world(t,index):
 im=Image.new('RGB',(480,480),BG);d=header(im,'Mundo');button(d,(252,9,354,35),'ATLAS SOLAR',n=11);button(d,(362,7,468,40),'DEMO',n=13)
 txt(d,(16,70),'20 DIC 2026  /  '+('04:00 UTC' if index else '16:00 UTC'),14,CYAN)
 im.paste(bitmap(t/f'solar{index}.rgb565',448,224),(16,98));txt(d,(98,336),'DÍA / NOCHE UTC · GREYLINE',15,MUTED)
 d.rounded_rectangle((12,371,468,423),11,fill=CARD);txt(d,(24,375),'LU0DEMO / Demo',20,b=True);txt(d,(24,403),'Argentina',13,MUTED);txt(d,(326,403),'DMR TG 7227',13,GREEN,True)
 d.line((0,430,480,430),fill='#2a4660')
 for i,lab in enumerate(['MUNDO','RADIO','RED','SISTEMA']):button(d,(4+i*119,437,118+i*119,473),lab,i==0,12)
 return im
def messages():
 im=Image.new('RGB',(480,480),BG);d=header(im,'Mensajes');txt(d,(16,55),'Activo / MQTT OK / Cola 0/4',15,GREEN)
 button(d,(12,79,236,121),'NUEVO',True);button(d,(244,79,468,121),'CONFIG',True)
 for i,(status,peer,body) in enumerate([('Recibido IP','PC-TEST','Hola desde Rosario'),('Acuse nodo','LU5FB-02','Mensaje recibido correctamente'),('Datos DMR','7220000','RED > ID 7220001 / DPF 13 / 3 bloques'),('Publicado','PC-TEST','Prueba de enlace')]):
  y=130+58*i;d.rounded_rectangle((12,y,468,y+53),7,fill=CARD);txt(d,(22,y+5),status+'  /  '+peer,14,GREEN if i==0 else CYAN,True);txt(d,(22,y+25),body,15)
 for x,l in [(12,'ANT.'),(170,'BORRAR'),(328,'SIG.')]:button(d,(x,370,x+140,413),l,n=13)
 button(d,(10,430,470,472),'VOLVER');return im
with tempfile.TemporaryDirectory() as tmp:
 t=Path(tmp);exe=t/'frames'
 subprocess.run(['g++','-std=c++17','-O2','-I.','-Itests/host_globe_stubs','tests/host_solar_frames.cpp','src/display/waveshare_globe.cpp','-o',str(exe)],cwd=ROOT,check=True)
 subprocess.run([str(exe),tmp],check=True)
 canvas=Image.new('RGB',(1544,620),'#0b1727');d=ImageDraw.Draw(canvas)
 txt(d,(24,18),'Waveshare 4B · v0.10.0',31,CYAN,True);txt(d,(24,60),'Atlas Solar · terminador UTC local · mensajes IP',19,MUTED)
 for i,(m,l) in enumerate([(world(t,0),'Atlas Solar / tarde UTC'),(world(t,1),'Atlas Solar / madrugada UTC'),(messages(),'Consola / datos ilustrativos')]):
  x=24+i*508;canvas.paste(m,(x,102));txt(d,(x,589),l,17,INK,True)
 canvas.save(ROOT/'docs/images/atlas-solar-mensajes.png')
