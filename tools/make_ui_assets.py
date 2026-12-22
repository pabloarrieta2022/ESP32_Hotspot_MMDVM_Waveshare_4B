#!/usr/bin/env python3
from pathlib import Path
from PIL import Image
root=Path(__file__).resolve().parents[1];src=root/'tools/visual_assets';out=root/'src/display/w4b_ui_assets.h'
def rgb565(x):r,g,b=x;return ((r&248)<<8)|((g&252)<<3)|(b>>3)
earth=Image.open(src/'bluemarble-1024.png').convert('RGB').resize((512,256),Image.Resampling.LANCZOS)
earth=earth.quantize(colors=256,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE)
pal=earth.getpalette()
logo=Image.open(src/'original_mmdvm_logo.png').convert('RGBA')
logo.thumbnail((192,192),Image.Resampling.LANCZOS)
bg=Image.new('RGBA',(192,192),(8,19,35,255));bg.alpha_composite(logo,((192-logo.width)//2,(192-logo.height)//2))
def emit(name,data,kind,n=24):
 return ['static const '+kind+' '+name+'['+str(len(data))+']={']+['  '+','.join(str(x) for x in data[i:i+n])+',' for i in range(0,len(data),n)]+['};']
lines=['#pragma once','#include <stdint.h>','// Earth: NASA/Goddard Space Flight Center Scientific Visualization Studio; Reto Stockli / Earth Observatory.','// https://svs.gsfc.nasa.gov/2915/','// Logo: upstream PD2EMC & PD8JO, same project license.','namespace W4BAssets {','constexpr int EARTH_W=512, EARTH_H=256, LOGO_D=192;']
lines+=emit('EARTH_PAL',[rgb565(pal[i:i+3]) for i in range(0,768,3)],'uint16_t')
lines+=emit('EARTH_TEX',list(earth.getdata()),'uint8_t',32)
lines+=emit('BOOT_LOGO',[rgb565(p) for p in bg.convert('RGB').getdata()],'uint16_t')
lines+=['}'];out.write_text('\n'.join(lines)+'\n')
print('Earth texture',512*256+512,'bytes; logo',192*192*2,'bytes')
