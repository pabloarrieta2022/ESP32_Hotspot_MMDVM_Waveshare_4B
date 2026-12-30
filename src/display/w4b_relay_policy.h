#pragma once
#include <stdio.h>
#include <stdint.h>
namespace W4BUI {
// No URL, path, DNS name, external or loopback address; digits only. Normalize default port.
inline bool normalizeRelay(const char* in,char* out,size_t cap){
 if(!out||cap<24||!in)return false;
 out[0]=0;if(!*in)return true;
 unsigned oct[4]={},port=8088;const char*p=in;
 for(int i=0;i<4;i++){unsigned n=0,d=0;while(*p>='0'&&*p<='9'){if(++d>3)return false;n=n*10+(*p++-'0');}if(!d||n>255)return false;oct[i]=n;if(i<3&&*p++!='.')return false;}
 if(*p==':'){++p;port=0;unsigned d=0;while(*p>='0'&&*p<='9'){if(++d>5)return false;port=port*10+(*p++-'0');}if(!d||!port||port>65535)return false;}
 if(*p||oct[3]==0||oct[3]==255||!(oct[0]==10||(oct[0]==172&&oct[1]>=16&&oct[1]<=31)||(oct[0]==192&&oct[1]==168)))return false;
 int n=snprintf(out,cap,"%u.%u.%u.%u:%u",oct[0],oct[1],oct[2],oct[3],port);return n>0&&size_t(n)<cap;
}
}
