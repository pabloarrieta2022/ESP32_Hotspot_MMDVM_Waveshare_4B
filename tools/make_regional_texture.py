"""Regional rendering asset from bundled NASA Blue Marble 1024 and Natural Earth 50m coastlines.
Resampling is interpolation, not additional satellite data. Accurate province mask is separate.
"""
from pathlib import Path
from PIL import Image,ImageDraw
import json,gzip
r=Path(__file__).resolve().parents[1]
W=H=640; west,east,south,north=-98,-38,-68,-8
base=Image.open(r/'tools/visual_assets/bluemarble-1024.png').convert('RGB')
box=((west+180)*base.width/360,(90-north)*base.height/180,(east+180)*base.width/360,(90-south)*base.height/180)
# PIL transform extent yields smooth interpolation of native texture at actual source resolution.
base=base.transform((W,H),Image.Transform.EXTENT,box,Image.Resampling.BICUBIC)
mask=Image.new('L',(W,H));d=ImageDraw.Draw(mask)
data=json.load(gzip.open(r/'tools/geodata/ne_50m_admin_0_countries.geojson.gz'))
def transform(ring):return [((x-west)*W/(east-west),(north-y)*H/(north-south)) for x,y in ring]
for idx,f in enumerate(data['features']):
 g=f['geometry'];ps=g['coordinates'];ps=[ps] if g['type']=='Polygon' else ps if g['type']=='MultiPolygon' else []
 color=1+idx%8
 for poly in ps:
  # avoid distant polygons and projection wrap
  if not poly or not any(west-10<x<east+10 and south-10<y<north+10 for x,y in poly[0]):continue
  d.polygon(transform(poly[0]),fill=color)
  for hole in poly[1:]:d.polygon(transform(hole),fill=0)
# Keep land colors from source, make water clean without claiming new terrain details.
# Palette is 256 colors in flash; shader applies illumination on device.
p=base.load();m=mask.load()
for y in range(H):
 for x in range(W):
  if not m[x,y]:
   rgb=p[x,y];p[x,y]=(max(6,rgb[0]//2),max(16,rgb[1]//2+10),max(42,rgb[2]//2+32))
base=base.quantize(colors=256,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE)
pal=base.getpalette()
def arr(name,kind,x):
 return [f'static const {kind} {name}[]={{']+[','.join(map(str,x[i:i+64]))+',' for i in range(0,len(x),64)]+['};']
out=['#pragma once','#include <stdint.h>','namespace W4BGlobe {','constexpr int RG_W=640,RG_H=640;constexpr float RG_WEST=-98.f,RG_NORTH=-8.f,RG_STEP=60.f/640;']
out+=arr('RG_PALETTE','uint16_t',[((pal[i]&248)<<8)|((pal[i+1]&252)<<3)|(pal[i+2]>>3) for i in range(0,768,3)])
out+=arr('RG_TEXTURE','uint8_t',list(base.getdata()))
out+=arr('RG_LAND','uint8_t',list(mask.getdata()))
out+=['}']
(r/'src/display/w4b_region_texture.h').write_text('\n'.join(out)+'\n')
print('Regional texture+land mask:',W*H*2,'bytes flash')
