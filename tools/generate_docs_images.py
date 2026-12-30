"""Produce original documentation diagrams from the verified board profile and host-rendered UI."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
import math

ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'docs/images'
OUT.mkdir(parents=True,exist_ok=True)
BG='#101e30'; DARK='#0b1524'; CARD='#1b3046'; BORDER='#304d66'; WHITE='#edf6ff'; MUTED='#a3b8cb'; CYAN='#48d5ea'; GREEN='#6ae4b3'; AMBER='#ffca72'; PURPLE='#b6a0f5'; RED='#ff9a92'
FONT='/usr/share/fonts/truetype/dejavu/DejaVuSans'
def f(n,b=False,mono=False):
    return ImageFont.truetype((FONT+'Mono' if mono else FONT)+('-Bold' if b else '')+'.ttf', n)
def canvas(w,h): 
    im=Image.new('RGB',(w,h),DARK); d=ImageDraw.Draw(im)
    for y in range(h):
        x=y/h; d.line((0,y,w,y), fill=(int(10+7*x),int(20+9*x),int(34+12*x)))
    return im,d
def txt(d,x,y,s,n=20,c=WHITE,b=False,anchor='lt',mono=False):
    d.text((x,y),s,font=f(n,b,mono),fill=c,anchor=anchor)
def multiline(d,x,y,lines,n=21,c=MUTED,spacing=8,b=False):
    for i,line in enumerate(lines):txt(d,x,y+i*(n+spacing),line,n,c,b)
def card(d,xy,fill=CARD,r=18,outline=BORDER):
    d.rounded_rectangle(xy,radius=r,fill=fill,outline=outline,width=2)
def arrow(d,a,b,c=CYAN,width=5):
    d.line((a,b), fill=c,width=width)
    ang=math.atan2(b[1]-a[1],b[0]-a[0])
    tri=[b,(b[0]-17*math.cos(ang-.45),b[1]-17*math.sin(ang-.45)),(b[0]-17*math.cos(ang+.45),b[1]-17*math.sin(ang+.45))]
    d.polygon(tri,fill=c)
def header(d,title,subtitle):
    txt(d,35,27,title,36,WHITE,True);txt(d,36,77,subtitle,20,MUTED);d.line((36,113,1324,113),fill=BORDER,width=2)
def foot(d,h,text):
    txt(d,35,h-36,text,17,MUTED)
def save(im,n):im.save(OUT/n,optimize=True)
ui=Image.open(OUT/'interfaz.png')
world=ui.crop((12,42,492,522)); zoom=ui.crop((508,42,988,522))
# Social preview / hero
im,d=canvas(1280,640)
for k in range(15):
    x=690+k*42; d.line((x,0,x-190,640),fill='#152d42',width=2)
logo=Image.open(ROOT/'tools/branding/1.webp').convert('RGBA');logo.thumbnail((166,166),Image.Resampling.LANCZOS)
im.paste(logo,(44,39),logo)
txt(d,230,54,'DESKTOP EVOLUTION',23,CYAN,True)
txt(d,228,99,'ESP32 MMDVM',48,WHITE,True)
txt(d,228,155,'HOTSPOT',48,WHITE,True)
txt(d,45,256,'Waveshare 4B',52,WHITE,True)
txt(d,47,326,'Cross Mode · Touch UI · Modular',24,MUTED)
card(d,(48,385,398,444),'#19374c',15,'#4c879c');txt(d,223,415,'v0.10.0  •  ATLAS SOLAR',17,CYAN,True,'mm')
txt(d,48,489,'Original: PD2EMC & PD8JO',23,WHITE,True)
txt(d,48,526,'Adaptación: Pablo Arrieta',22,MUTED)
txt(d,48,580,'NO COMERCIAL  /  PORT COMUNITARIO',17,AMBER,True)
# actual globe screenshot illustration framed as a device not physical photograph
card(d,(785,128,1228,571),'#080e17',24,'#48607b');d.line((801,146,1212,146),fill='#213b56',width=2)
im.paste(world.resize((410,410),Image.Resampling.LANCZOS),(802,145))
txt(d,1006,594,'Vista ilustrativa · mapa C++',17,MUTED,False,'mt')
save(im,'hero.png')
# Wiring topology
im,d=canvas(1360,707); header(d,'Conexión del hotspot','Esquema funcional · Waveshare ESP32-S3-Touch-LCD-4B + MMDVM UART')
card(d,(30,169,260,522));txt(d,145,197,'PC',29,WHITE,True,'mt')
d.rounded_rectangle((80,251,210,338),6,fill='#0a1424',outline=MUTED,width=3);d.line((145,338,145,370),fill=MUTED,width=5);d.line((104,370,186,370),fill=MUTED,width=4)
multiline(d,51,402,['USB de datos','Programación','Monitor serie'],19,MUTED,7)
card(d,(350,153,760,550));txt(d,374,178,'Waveshare 4B',29,WHITE,True);txt(d,374,219,'ESP32-S3 N16R8',22,MUTED)
im.paste(world.resize((190,190),Image.Resampling.LANCZOS),(384,253));txt(d,479,465,'LCD 480 × 480',19,MUTED,False,'mt')
txt(d,735,274,'IO19 / RX',21,CYAN,True,'rt');txt(d,735,350,'IO20 / TX',21,GREEN,True,'rt');txt(d,735,426,'GND',21,WHITE,True,'rt')
txt(d,368,512,'USB TO UART',19,AMBER,True)
card(d,(1045,153,1330,550));txt(d,1068,179,'MMDVM',29,WHITE,True);txt(d,1068,218,'Módem externo TTL',19,MUTED)
txt(d,1068,272,'TX 3,3 V',21,CYAN,True);txt(d,1068,348,'RX 3,3 V',21,GREEN,True);txt(d,1068,424,'GND',21,WHITE,True)
txt(d,1068,490,'Fuente según modelo',19,AMBER)
arrow(d,(1045,286),(760,286),CYAN);arrow(d,(760,362),(1045,362),GREEN); d.line((760,438,1045,438),fill=WHITE,width=4)
txt(d,900,256,'Módem → ESP',16,CYAN,True,'mt');txt(d,900,334,'ESP → módem',16,GREEN,True,'mt');txt(d,900,410,'Masa común',16,WHITE,True,'mt')
# PC cable connected to lower port, around board
d.line(((260,476),(308,476),(308,525),(350,525)),fill=AMBER,width=5)
txt(d,307,457,'USB',17,AMBER,True,'mt')
card(d,(29,573,1330,650),'#302737',12,'#79525a')
txt(d,49,588,'ATENCIÓN',18,RED,True)
txt(d,190,588,'No conectar el USB nativo al usar GPIO19/20. No aplicar 5 V a UART.',19,WHITE,True)
txt(d,190,619,'Identifica las señales H3 en el esquema de Waveshare; el dibujo no indica la posición física.',17,MUTED)
foot(d,707,'Fuente técnica: Waveshare, esquema ESP32-S3-Touch-LCD-4B; perfil de firmware waveshare-4b.')
save(im,'conexion.png')
# Flash partition
im,d=canvas(1360,560);header(d,'Flash 16 MiB','Layout del firmware · dos slots independientes de 6 MiB para OTA')
x0,x1=35,1325; scale=(x1-x0)/0x1000000
parts=[(0,0x20000,'Inicio',PURPLE),(0x20000,0x600000,'App0',CYAN),(0x620000,0x600000,'App1',GREEN),(0xC20000,0x3D0000,'LittleFS',AMBER),(0xFF0000,0x10000,'Coredump',RED)]
for a,z,n,c in parts:
    xa=x0+int(a*scale);xb=x0+int((a+z)*scale)
    d.rectangle((xa,170,xb,264),fill=c)
    if z>=0x300000:txt(d,(xa+xb)//2,193,n,27,DARK,True,'mt');txt(d,(xa+xb)//2,231,'6 MiB' if n.startswith('App') else '3,8125 MiB',19,DARK,False,'mt')
for a,_,_,_ in parts:
    if a in [0,0x620000,0xC20000]:
        xa=x0+int(a*scale);txt(d,xa,279,f'0x{a:X}',18,MUTED,False,'lt',True)
txt(d,1324,279,'0x1000000',18,MUTED,False,'rt',True)
card(d,(35,330,695,490));txt(d,55,349,'Detalle inicio (no a escala)',23,WHITE,True)
multiline(d,55,387,['Bootloader  0x0000   ·  Tabla  0x8000','NVS  0x9000   ·  OTA data  0x1E000','App0  0x20000'],18,MUTED,9)
card(d,(715,330,1325,490));txt(d,735,349,'Imagen correcta',23,WHITE,True)
multiline(d,735,387,['USB desde cero → firmware.factory.bin @ 0x0','OTA web → firmware.bin (app, sin tabla)','No usar factory.bin por OTA.'],18,MUTED,9)
foot(d,560,'Fuente: boards/waveshare_4b_16MB.csv · gráfico proporcional en la barra superior.')
save(im,'particiones.png')
# Installation flow
im,d=canvas(1360,650);header(d,'Dos rutas, un mismo firmware','Comenzar con la placa exacta, un cable de datos y el puerto USB TO UART')
cards=[(35,155,645,435),(715,155,1325,435)]
for xy in cards:card(d,xy)
txt(d,61,179,'A · Binario precompilado',29,CYAN,True)
multiline(d,61,230,['1. Instalar Python + esptool 5.x','2. Identificar COM y verificar SHA256','3. Respaldar; borrar solo si corresponde','4. Grabar firmware.factory.bin en 0x0'],22,WHITE,16)
txt(d,741,179,'B · Compilar código fuente',29,GREEN,True)
multiline(d,741,230,['1. Instalar Python + PlatformIO 6.1.19','2. Abrir raíz con platformio.ini','3. Compilar -e waveshare-4b','4. Upload por USB-to-UART'],22,WHITE,16)
arrow(d,(340,435),(340,473));arrow(d,(1020,435),(1020,473),GREEN)
card(d,(35,473,1325,578),'#20384c',14)
txt(d,680,493,'Primer arranque → Wi-Fi → web → configurar módem y radio',29,WHITE,True,'mt')
txt(d,680,538,'Monitor 115200 · Contraseñas nuevas · Indicativo e ID válidos',20,MUTED,False,'mt')
foot(d,650,'Con una placa usada: respaldo antes de borrar. Ninguna ruta requiere flashear el módem STM32.')
save(im,'instalacion.png')
# First boot cards.
im,d=canvas(1360,678);header(d,'Primer inicio y Wi-Fi','Ejemplo de fábrica · no representa una conexión real')
qr=Image.open(OUT/'qr-ejemplo.png')
for x in [35,476,917]:card(d,(x,147,x+408,585))
txt(d,239,166,'1 · Abrir configuración',23,WHITE,True,'mt')
im.paste(world.resize((245,245),Image.Resampling.LANCZOS),(116,216))
multiline(d,59,477,['Sistema → Configurar Wi-Fi','Buscar redes 2,4 GHz','Seleccionar y escribir clave'],18,MUTED,7)
txt(d,680,166,'2 · Alternativa SoftAP',23,WHITE,True,'mt')
im.paste(qr.resize((245,245),Image.Resampling.LANCZOS),(558,216))
multiline(d,499,477,['Escanear QR o unir al AP','MMDVM-4B-Setup','Clave inicial: mmdvm1234'],18,MUTED,7)
txt(d,1121,166,'3 · Entrar a la web',23,WHITE,True,'mt')
card(d,(950,225,1292,446),'#10253a',10)
txt(d,1121,248,'http://192.168.4.1',20,CYAN,True,'mt')
txt(d,969,296,'Usuario',17,MUTED);txt(d,1269,296,'admin',20,WHITE,True,'rt')
txt(d,969,345,'Clave inicial',17,MUTED);txt(d,1269,345,'pi-star',20,WHITE,True,'rt')
txt(d,1121,402,'Cambiar credenciales',19,AMBER,True,'mt')
multiline(d,940,477,['Usar IP LAN si ya conectado','Completar el asistente','Configurar indicativo / ID'],18,MUTED,7)
foot(d,678,'Vistas de ejemplo; si el asistente inicial aparece, no requiere el login de fábrica.')
save(im,'primer-inicio.png')
# resource cards
im,d=canvas(1360,573);header(d,'Memoria y diagnóstico','Asignaciones de software, no mediciones de una placa física')
card(d,(35,145,655,474));txt(d,62,170,'RAM interna · prioritaria',29,CYAN,True)
multiline(d,62,224,['Wi-Fi y pila de tareas','DMA de LCD y audio','Bloques contiguos para operación','Comprobar mínimo y mayor bloque'],23,WHITE,18)
txt(d,62,413,'No se reemplaza íntegramente por PSRAM.',18,AMBER,True)
card(d,(705,145,1325,474));txt(d,732,170,'PSRAM · buffers de servicios',29,GREEN,True)
multiline(d,732,224,['460.800 B  framebuffer RGB565','204.800 B globo + 128.000 B scratch','PCM, avisos y Cross Mode','Texturas y logos: FLASH'],23,WHITE,18)
txt(d,732,413,'Liberación de extras según pantalla.',18,GREEN,True)
foot(d,573,'El uso estático de compilación no equivale a RAM libre dinámica ni certifica estabilidad.')
save(im,'recursos.png')
# logical architecture
im,d=canvas(1360,660);header(d,'Arquitectura funcional','Núcleo de radio independiente de los servicios visuales')
card(d,(35,148,312,301));txt(d,173,169,'Módem MMDVM',24,WHITE,True,'mt');txt(d,173,222,'RF / protocolo',20,MUTED,False,'mt');txt(d,173,260,'UART 3,3 V',20,CYAN,True,'mt')
card(d,(385,148,971,301),'#20384e'); txt(d,678,171,'ESP32-S3 · MMDVM Host',32,WHITE,True,'mt');txt(d,678,226,'Núcleo radio / Wi-Fi / red digital',22,GREEN,True,'mt');txt(d,678,266,'Prioridad de operación y OTA',20,MUTED,False,'mt')
card(d,(1044,148,1325,301));txt(d,1184,169,'Red Wi-Fi',24,WHITE,True,'mt');txt(d,1184,220,'Máster / reflector',19,MUTED,False,'mt');txt(d,1184,260,'Web / MQTT',20,CYAN,True,'mt')
arrow(d,(312,229),(385,229));arrow(d,(971,229),(1044,229))
for x,title,body in [(35,'UI / PSRAM',['Siete estilos de mundo','Reloj · touch · IMU']),(476,'Servicios opcionales',['Clima · RTC · audio','Mensajes IP · avisos']),(917,'Diagnóstico',['UART 115200','Web autenticada'])]:
    card(d,(x,407,x+408,571));txt(d,x+204,432,title,26,WHITE,True,'mt');txt(d,x+204,485,body[0],20,MUTED,False,'mt');txt(d,x+204,526,body[1],20,CYAN,False,'mt')
d.line(((678,301),(678,355),(239,355),(239,407)),fill=CYAN,width=4);arrow(d,(678,355),(678,407));d.line(((678,355),(1121,355),(1121,407)),fill=CYAN,width=4)
foot(d,660,'Módulos de escritorio bajo demanda; las pruebas físicas del RC siguen pendientes.')
save(im,'arquitectura.png')
