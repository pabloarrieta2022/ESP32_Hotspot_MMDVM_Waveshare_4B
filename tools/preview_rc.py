#!/usr/bin/env python3
"""Preview from exact C++ Globe frames + original images, interface illustrated."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
import numpy as np,sys,re
r=Path(__file__).resolve().parents[1]
p=np.fromfile(sys.argv[1],dtype="<u2").reshape(3,320,320).astype("uint32")
frames=np.uint8(np.stack(((p>>11)*255//31,((p>>5)&63)*255//63,(p&31)*255//31),axis=-1))
BG=(8,19,35);CARD=(17,34,54);CARD2=(26,48,69);INK=(239,247,255);MUTED=(152,177,199);CYAN=(62,213,237);GREEN=(81,221,170);AMBER=(255,197,75);LINE=(42,70,96)
def f(n,b=False):return ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans"+("-Bold" if b else "")+".ttf",n)
def screen(title):
 im=Image.new("RGB",(480,480),BG);d=ImageDraw.Draw(im)
 def t(x,y,s,n=18,c=INK,b=False,anchor="lt"):d.text((x,y),s,fill=c,font=f(n,b),anchor=anchor)
 def rr(x,y,w,h,fill=CARD,rad=10):d.rounded_rectangle((x,y,x+w-1,y+h-1),rad,fill=fill)
 def btn(x,y,w,h,s,on=False,n=14):rr(x,y,w,h,CYAN if on else CARD2);t(x+w/2,y+h/2,s,n,BG if on else INK,True,"mm")
 def nav():
  d.line((0,430,480,430),fill=LINE)
  for i,a in enumerate(["MUNDO","RADIO","RED","SISTEMA"]):btn(4+119*i,437,114,36,a,i==0,13)
 t(15,11,title,30,INK,True);d.line((15,46,465,46),fill=LINE)
 return im,d,t,rr,btn,nav
def world(i):
 im,d,t,r,b,nav=screen("Mundo");b(252,9,102,26,"ORBITAL" if i!=2 else "ATLAS",n=13);b(362,7,106,33,"DEMO",True,n=14)
 im.paste(Image.fromarray(frames[i]),(80,49))
 r(12,371,456,52);t(24,377,"DEMO LU0DEMO / Demo",20,AMBER,True);
 d.rectangle((428,377,451,394),fill='white');d.rectangle((428,377,451,382),fill='#75b6e9');d.rectangle((428,389,451,394),fill='#75b6e9');d.ellipse((438,383,442,387),fill='#e3b023');t(24,403,"Argentina"+(" / Santa Fe" if i else ""),14,MUTED);t(450,409,"DMR / TG 722",13,CYAN,True,"rm");nav();return im
def logo(im,num,sz,xy):
 a=Image.open(r/f"tools/branding/{num}.webp").convert("RGBA");a.thumbnail(sz,Image.Resampling.LANCZOS);im.paste(a,(xy[0]+(sz[0]-a.width)//2,xy[1]+(sz[1]-a.height)//2),a)
def boot():
 im,d,t,rr,b,nav=screen("MMDVM Hotspot");logo(im,1,(224,224),(128,65));t(240,310,"ESP32 MMDVM Hotspot",23,INK,True,"mt");t(240,342,"Waveshare 4B / v0.9.0",18,CYAN,True,"mt");t(240,367,"Original: PD2EMC y PD8JO",13,MUTED,False,"mt");rr(80,392,320,6);rr(80,392,107,6,CYAN);return im
def about():
 im,d,t,rr,b,nav=screen("Acerca de");logo(im,1,(160,160),(160,58));t(240,228,"ESP32 MMDVM Hotspot",20,CYAN,True,"mt");t(240,256,"PD2EMC y PD8JO",18,INK,False,"mt");t(240,284,"Adaptación Waveshare 4B: Pablo Arrieta",13,MUTED,False,"mt");logo(im,2,(96,96),(192,314));d.rectangle((474,54,476,420),fill=CARD2);d.rectangle((474,54,476,250),fill=CYAN);b(10,430,460,42,"VOLVER");return im
def qr():
 im,d,t,rr,b,nav=screen("Conectar Wi-Fi")
 q=Image.open(sys.argv[2]).convert("RGB");q.thumbnail((240,240),Image.Resampling.NEAREST);im.paste(q,((480-q.width)//2,59))
 t(240,312,"MMDVM-4B-Setup",21,CYAN,True,"mt");t(240,345,"192.168.4.1",20,INK,True,"mt");t(240,370,"DHCP activo · Ejemplo de fábrica",14,GREEN,False,"mt");b(12,389,456,34,"BUSCAR REDES",True);b(10,430,460,42,"VOLVER");return im
def rows(title, pairs, bottom=None):
 im,d,t,rr,b,nav=screen(title)
 for i,(key,value,active) in enumerate(pairs):
  y=56+i*44;rr(12,y,456,40)
  t(22,y+12,key,16,INK,True);b(310,y+4,150,32,value,active,n=12)
 if bottom:
  for i,(label,active) in enumerate(bottom):b(12+i*153,373,148,44,label,active,n=13)
 b(10,430,460,42,"VOLVER");return im
def desk():
 im,d,t,rr,b,nav=screen("Escritorio")
 for i,label in enumerate(["Audio","Pulsadores","Apariencia","Clima","Nocturno","Desarrollo","Avisos","Utilidades"]):
  b(12+i%2*232,64+i//2*82,224,70,label,i==5,n=20)
 b(10,430,460,42,"VOLVER");return im
def dev():
 im,d,t,rr,b,nav=screen("Desarrollo");b(12,61,456,54,"MODO DEBUG ON",True)
 for i,label in enumerate(["MÓDULOS","TRAZABILIDAD","HARDWARE","AVISOS"]):b(12+i%2*232,127+i//2*70,224,62,label,n=15)
 b(12,267,456,52,"LABORATORIO LCD",True,n=18)
 t(18,335,"RAM / PSRAM · diagnóstico en vivo",19,CYAN,True)
 t(18,367,"MMDVM protegido. UART 115200.",17,GREEN)
 t(18,395,"Log: web y Serie.",16,MUTED);b(10,430,460,42,"VOLVER");return im
def lcdlab():
 im,d,t,rr,b,nav=screen("Laboratorio LCD");t(16,61,"PCLK 7 MHz / DMA 5 filas",22,CYAN,True)
 for i in range(3):b(12+i*153,96,147,48,f"{i+6} MHz",i==1,n=20)
 t(16,155,"Prueba temporal: confirmar",16,INK);t(16,178,"Retorno: 24 s / VSYNC ~7000 kHz",16,MUTED)
 b(12,205,224,48,"CONFIRMAR",True,n=19);b(244,205,224,48,"REPARAR LCD",n=17)
 b(12,261,456,48,"PATRONES LCD / TOUCH",n=18);b(12,319,456,48,"REINICIAR EQUIPO",n=18)
 t(18,381,"Confirmar guarda. Base de fabrica 6 MHz.",15,MUTED);b(10,430,460,42,"VOLVER");return im
def climate():
 im,d,t,rr,b,nav=screen("Clima")
 for i,(k,v) in enumerate([("Servicio","ON"),("Ciudad","Rosario"),("Frecuencia","15 min"),("Origen","PULL")]):
  y=56+i*50;rr(12,y,456,46);t(22,y+14,k,18,INK,True);b(310,y+6,150,34,v,True,n=13)
 b(12,265,456,49,"ACTUALIZAR AHORA",True);t(20,331,"Caché lista · ejemplo",22,CYAN,True);t(20,365,"24.0 °C / Cache / 3 min",16,MUTED);t(20,395,"HTTP 200 TLS 0 / RAM 23 K / bloque 12 K",14,MUTED);b(10,430,460,42,"VOLVER");return im
out=Image.new("RGB",(1496,1610),(15,27,40));d=ImageDraw.Draw(out)
screens=[("Mundo · Argentina",world(0)),("Zoom · Santa Fe orbital",world(1)),("Zoom · Santa Fe atlas",world(2)),("Arranque · Logo y progreso",boot()),("Escritorio · Opciones",desk()),("Audio · Avisos independientes",rows("Audio",[("Audio habilitado","ON",True),("Touch","ON",True),("Entrada desde red","ON",True),("Actividad RF","OFF",False),("Fin de llamada","ON",True),("Enlace digital","OFF",False),("Grupo favorito","ON",True)],[("PRUEBA",True),("TONO",True),("MEDIO",True)])),("Clima · Caché anticipada",climate()),("Laboratorio LCD · Experimental",lcdlab()),("Créditos · Scroll manual",about())]
for i,(label,im) in enumerate(screens):
 x=12+i%3*496;y=12+i//3*520;d.text((x+240,y),label,font=f(18,True),fill=INK,anchor="mt");out.paste(im,(x,y+30))
d.text((748,1586),"v0.9.0 · Globos C++ reales en PC · Pantallas ilustrativas, no captura de la placa · Datos de clima de ejemplo",font=f(14),fill=MUTED,anchor="mm")
out.save(r/"docs/images/interfaz.png")
qr().save(r/"docs/images/qr-ejemplo.png")

im,d,t,rr,b,nav=screen("Modos de radio")
t(16,56,"ACTIVO: C4FM > DMR / ENLACE OK",14,CYAN,True)
modes=["DMR","YSF","D-Star","M17","NXDN","P25","C4FM > DMR","DMR > YSF","NXDN > DMR","DMR > NXDN","C4FM > NXDN","NXDN > YSF","C4FM > P25","P25 > YSF"]
for i,label in enumerate(modes):
 y=80+(i//2)*42;b(12+i%2*232,y,224,38,label,i==6,n=17)
t(16,373,"Nuevos Cross Mode: experimentales / ajustar en web.",12,MUTED)
b(12,394,124,30,"RF OFF",False,n=14)
b(10,430,460,42,"VOLVER")
im.save(r/"docs/images/crossmode.png")
