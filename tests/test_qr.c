#include "src/display/qr/qrcodegen.h"
#include <stdio.h>
#include <assert.h>
int main(void){
 uint8_t temp[qrcodegen_BUFFER_LEN_FOR_VERSION(12)],qr[qrcodegen_BUFFER_LEN_FOR_VERSION(12)];
 const char*s="WIFI:T:WPA;S:MMDVM-4B-Setup;P:mmdvm1234;;";
 assert(qrcodegen_encodeText(s,temp,qr,qrcodegen_Ecc_MEDIUM,1,12,qrcodegen_Mask_AUTO,true));
 int n=qrcodegen_getSize(qr);assert(n>=21&&n<=65);
 printf("P1\n%d %d\n",(n+8)*6,(n+8)*6);
 for(int y=-4;y<n+4;y++)for(int k=0;k<6;k++){for(int x=-4;x<n+4;x++)for(int j=0;j<6;j++)printf("%d ",qrcodegen_getModule(qr,x,y)?1:0);puts("");}
 return 0;
}
