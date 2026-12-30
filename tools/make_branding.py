from pathlib import Path
from PIL import Image
import numpy as np
p=Path(__file__).resolve().parents[1]
out=['#pragma once','#include <stdint.h>','namespace W4BBrand {']
for i,sz,name,w,h in [(1,(224,224),"LOGO1","W1","H1"),(1,(160,160),"ABOUT1","AW1","AH1"),(2,(96,96),"LOGO2","W2","H2"),(3,(320,122),"LOGO3","W3","H3")]:
 im=Image.open(p/f'tools/branding/{i}.webp').convert('RGBA')
 im.thumbnail(sz, Image.Resampling.LANCZOS)
 bg=Image.new('RGBA',sz,(8,19,35,255));bg.alpha_composite(im,((sz[0]-im.width)//2,(sz[1]-im.height)//2))
 a=np.asarray(bg.convert('RGB')).astype(np.uint16); c=((a[:,:,0]&248)<<8)|((a[:,:,1]&252)<<3)|(a[:,:,2]>>3)
 out += [f'constexpr int {w}={sz[0]},{h}={sz[1]};',f'const uint16_t {name}[]={{']
 v=c.flatten();out+= [','.join(f'0x{x:04x}' for x in v[j:j+16])+',' for j in range(0,len(v),16)];out+=['};']
out+=['}'];(p/'src/display/w4b_branding.h').write_text('\n'.join(out)+'\n')
