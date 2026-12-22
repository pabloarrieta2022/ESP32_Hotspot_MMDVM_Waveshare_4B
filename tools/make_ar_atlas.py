"""Rasterized simplified Natural Earth admin-1 Argentina, public domain. WGS84."""
from PIL import Image,ImageDraw
import json,unicodedata
from pathlib import Path
r=Path(__file__).resolve().parents[1]
features=json.loads((r/'tools/geodata/ar_provincias_ne10.geojson').read_text())['features']
W,H=576,864; WEST,NORTH=-76,-20; STEP=.0425
im=Image.new('L',(W,H)); d=ImageDraw.Draw(im)
def norm(s): return ''.join(c for c in unicodedata.normalize('NFD',s.lower()) if c.isascii() and c.isalnum())
out=['#pragma once','#include <stdint.h>','#include <cstring>','#include <ctype.h>','namespace W4BGlobe {',f'constexpr int AR_W={W},AR_H={H}; constexpr float AR_WEST={WEST}.f,AR_NORTH={NORTH}.f,AR_STEP={STEP}f;', 'struct Province { const char*name; const char*key; const char*code; float lat,lon; };','static const Province PROVINCES[]={{"","","",0,0},']
for i,f in enumerate(features,1):
 p=f['properties'];name=p['name'];polys=f['geometry']['coordinates'];polys=[polys] if f['geometry']['type']=='Polygon' else polys
 def transform(ring):return [((x-WEST)/STEP,(NORTH-y)/STEP) for x,y in ring]
 for poly in polys:
  d.polygon(transform(poly[0]),fill=i)
  for hole in poly[1:]:d.polygon(transform(hole),fill=0)
 # use validated NE province center, no city
 ascii_name=unicodedata.normalize('NFD',name).encode('ascii','ignore').decode()
 out.append(f'{{"{ascii_name}","{norm(name)}","{p["iso_3166_2"]}",{p["latitude"]}f,{p["longitude"]}f}},')
v=list(im.getdata())
# Derive adaptive equirectangular zoom from the existing raster, not a new asset.
ext=[0.]*(len(features)+1)
for idx,pid in enumerate(v):
 if not pid: continue
 p=features[pid-1]['properties']
 lat=NORTH-(idx//W+.5)*STEP; lon=WEST+(idx%W+.5)*STEP
 ext[pid]=max(ext[pid],2*abs(lon-p['longitude'])+2*STEP,4*abs(lat-p['latitude'])+4*STEP)
scales=[1]+[360/max(1.6,1.25*x) for x in ext[1:]]
out+=['};','// Solar viewport scales derived from existing raster bounds, with 25% margin.',
 'static constexpr float PROVINCE_SOLAR_SCALE[]={'+','.join(f'{sc:.3f}f' for sc in scales)+'};',
 'static_assert(sizeof(PROVINCE_SOLAR_SCALE)/sizeof(float)==sizeof(PROVINCES)/sizeof(PROVINCES[0]),"province scale table");',
 'static const uint8_t AR_RASTER[] = {']
out += [','.join(map(str,v[i:i+64]))+',' for i in range(0,len(v),64)]
out += ['};',r'''
inline uint8_t provinceAt(float lat,float lon){
 float x=(lon-AR_WEST)/AR_STEP,y=(AR_NORTH-lat)/AR_STEP;
 return x>=0&&y>=0&&x<AR_W&&y<AR_H?AR_RASTER[int(y)*AR_W+int(x)]:0;
}
inline void geoKey(const char*state,char* key){
 key[0]=0;if(!state||!*state)return;
 int n=0;
 for(size_t i=0;state[i]&&n<79;i++){
  unsigned char c=state[i];
  if(c==0xc3&&state[i+1]){unsigned char a=state[++i];switch(a){case 0x81:case 0xa1:c='a';break;case 0x89:case 0xa9:c='e';break;case 0x8d:case 0xad:c='i';break;case 0x93:case 0xb3:c='o';break;case 0x9a:case 0xba:case 0x9c:case 0xbc:c='u';break;case 0x91:case 0xb1:c='n';break;default:c=0;} }
  if(c<128&&isalnum(c))key[n++]=tolower(c);
 }
 key[n]=0;
}
inline uint8_t provinceByState(const char*state){char key[80];geoKey(state,key);
 const char*k=key;if(!strncmp(k,"provinciade",11))k+=11;
 if(!strcmp(k,"caba")||!strcmp(k,"capitalfederal")||!strcmp(k,"ciudadautonomadebuenosaires")||!strcmp(k,"buenosairescity"))k="ciudaddebuenosaires";
 if(!strcmp(k,"tierradelfuegoantartidaeislasdelatlanticosur"))k="tierradelfuego";
 for(unsigned i=1;i<sizeof(PROVINCES)/sizeof(PROVINCES[0]);i++){
  char code[4]={'a','r',char(tolower(PROVINCES[i].code[3])),0};
  if(!strcmp(k,PROVINCES[i].key)||!strcmp(k,code))return i;
 }return 0;
}
// ENACOM 3635/2017: geographic district from ordinary LU/LW suffix.
// Not a GPS position. Z (Antarctic/South Atlantic region) has no separate raster.
inline char callUpper(char c){return c>='a'&&c<='z'?char(c-'a'+'A'):c;}
inline uint8_t provinceByCallsign(const char*call){
 if(!call)return 0;
 // Fixed-size parsing: reject ambiguous special-event and malformed strings.
 char buf[24]; unsigned n=0;
 while(*call==' '||*call=='\t')++call;
 while(*call&&*call!=' '&&*call!='\t'){
  if(n>=sizeof(buf)-1)return 0;buf[n++]=callUpper(*call++);
 }
 buf[n]=0;
 while(*call==' '||*call=='\t')++call;
 if(*call||n<5||buf[0]!='L'||(buf[1]!='U'&&buf[1]!='W')||buf[2]<'1'||buf[2]>'9')return 0;
 unsigned i=3;while(i<n&&buf[i]>='A'&&buf[i]<='Z')++i;
 if(i<5||i>6)return 0;
 if(i<n){
  if(buf[i]!='/'||(strcmp(buf+i,"/P")&&strcmp(buf+i,"/M")&&strcmp(buf+i,"/MM")&&strcmp(buf+i,"/AM")&&strcmp(buf+i,"/QRP")))return 0;
 }
 // Suffix A..Z -> ISO 3166-2:AR letter. G and X split by second letter.
 // Explicit mapping avoids dependence on province/raster ordering.
 char code=0;
 switch(buf[3]){
  case 'A':case 'B':case 'C':code='C';break;
  case 'D':case 'E':code='B';break;
  case 'F':code='S';break;
  case 'G':code=buf[4]<='O'?'H':'P';break;
  case 'H':code='X';break;
  case 'I':code='N';break;
  case 'J':code='E';break;
  case 'K':code='T';break;
  case 'L':code='W';break;
  case 'M':code='M';break;
  case 'N':code='G';break;
  case 'O':code='A';break;
  case 'P':code='J';break;
  case 'Q':code='D';break;
  case 'R':code='K';break;
  case 'S':code='F';break;
  case 'T':code='Y';break;
  case 'U':code='L';break;
  case 'V':code='R';break;
  case 'W':code='U';break;
  case 'X':code=buf[4]<='O'?'Z':'V';break;
  case 'Y':code='Q';break;
  default:return 0;
 }
 for(unsigned p=1;p<sizeof(PROVINCES)/sizeof(PROVINCES[0]);++p)if(PROVINCES[p].code[3]==code)return p;
 return 0;
}
inline uint8_t provinceFromLocation(const char*state,const char*city,const char*call=nullptr){
 uint8_t p=provinceByState(state);if(p)return p;
 p=provinceByCallsign(call);if(p)return p;
 char key[80];geoKey(city,key);
 struct Place{const char*key;const char*province;};
 static const Place towns[]={
 {"rosario","Santa Fe"},{"santafe","Santa Fe"},{"rafaela","Santa Fe"},{"venadotuerto","Santa Fe"},{"reconquista","Santa Fe"},{"villaconstitucion","Santa Fe"},
 {"mardelplata","Buenos Aires"},{"laplata","Buenos Aires"},{"bahablanca","Buenos Aires"},{"tandil","Buenos Aires"},{"olavarria","Buenos Aires"},{"necochea","Buenos Aires"},
 {"ciudaddebuenosaires","AR-C"},{"caba","AR-C"},{"capitalfederal","AR-C"},
 {"cordobacapital","Cordoba"},{"riocuarto","Cordoba"},{"villacarlospaz","Cordoba"},{"villamaria","Cordoba"},{"altagracia","Cordoba"},
 {"mendozacapital","Mendoza"},{"sanrafael","Mendoza"},{"godoycruz","Mendoza"},{"lujandecuyo","Mendoza"},{"maipumendoza","Mendoza"},
 {"sanmigueldetucuman","Tucuman"},{"tafiviejo","Tucuman"},
 {"sanfernandodelvalledecatamarca","Catamarca"},{"santiagodelestero","Santiago del Estero"},{"labanda","Santiago del Estero"},
 {"sanjuancapital","San Juan"},{"sanluiscapital","San Luis"},{"villamercedes","San Luis"},{"lariojacapital","La Rioja"},
 {"salta","Salta"},{"tartagal","Salta"},{"sansalvadordejujuy","Jujuy"},{"perico","Jujuy"},
 {"posadas","Misiones"},{"obera","Misiones"},{"puertoiguazu","Misiones"},{"corrientescapital","Corrientes"},{"goya","Corrientes"},
 {"resistencia","Chaco"},{"saenzpena","Chaco"},{"formosacapital","Formosa"},{"clorinda","Formosa"},
 {"parana","Entre Rios"},{"gualeguaychu","Entre Rios"},{"concordia","Entre Rios"},
 {"santarosalapampa","La Pampa"},{"generalpico","La Pampa"},
 {"neuquencapital","Neuquen"},{"cutralco","Neuquen"},{"sanmartindelosandes","Neuquen"},
 {"bariloche","Rio Negro"},{"sancarlosdebariloche","Rio Negro"},{"viedma","Rio Negro"},{"generalroca","Rio Negro"},{"cipolletti","Rio Negro"},
 {"comodororivadavia","Chubut"},{"trelew","Chubut"},{"puertomadryn","Chubut"},{"rawsonchubut","Chubut"},{"esquel","Chubut"},
 {"riogallegos","Santa Cruz"},{"caletaolivia","Santa Cruz"},{"elcalafate","Santa Cruz"},{"ushuaia","Tierra del Fuego"},{"riograndetierradelfuego","Tierra del Fuego"}
 };
 for(const auto& t:towns)if(!strcmp(key,t.key))return provinceByState(t.province);
 return 0;
}

}''']
(r/'src/display/w4b_ar_atlas.h').write_text('\n'.join(out))
print('Argentina raster:',W*H,'bytes; provinces',len(features))
