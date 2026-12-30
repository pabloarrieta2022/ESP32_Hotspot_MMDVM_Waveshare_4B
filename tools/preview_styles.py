#!/usr/bin/env python3
"""Generate an honest preview from the actual firmware renderer on a host PC."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
import struct, subprocess,tempfile
root=Path(__file__).resolve().parents[1]
names=['Orbital','Atlas','Radar','Nocturno','Minimal','Neón']
with tempfile.TemporaryDirectory() as temp:
 p=Path(temp);exe=p/'styles'
 subprocess.run(['g++','-std=c++17','-O2','-I.','-Itests/host_globe_stubs','tests/host_style_frames.cpp','src/display/waveshare_globe.cpp','-o',str(exe)],cwd=root,check=True)
 subprocess.run([str(exe),temp],check=True)
 bg=Image.new('RGB',(1128,850),'#081423');d=ImageDraw.Draw(bg)
 try:
  bold=ImageFont.truetype('DejaVuSans-Bold.ttf',29);small=ImageFont.truetype('DejaVuSans.ttf',18)
 except OSError: bold=small=ImageFont.load_default()
 d.text((24,17),'Mundo inteligente · seis estilos',font=bold,fill='#dcecf9')
 d.text((24,54),'Renderizados del motor C++ en PC · Argentina resaltada · datos geográficos locales',font=small,fill='#9cb3c8')
 for i,name in enumerate(names):
  x=24+(i%3)*368;y=88+(i//3)*376
  d.rounded_rectangle((x,y,x+344,y+356),radius=16,fill='#142639',outline='#29455d')
  d.text((x+14,y+8),name,font=small,fill='#7fe5ec')
  px=struct.unpack('<102400H',(p/f'style{i}.rgb565').read_bytes());rgb=bytes(c for v in px for c in (((v>>11)&31)*255//31,((v>>5)&63)*255//63,(v&31)*255//31))
  im=Image.frombytes('RGB',(320,320),rgb);bg.paste(im,(x+12,y+30))
 bg.save(root/'docs/images/estilos-mundo.png')
