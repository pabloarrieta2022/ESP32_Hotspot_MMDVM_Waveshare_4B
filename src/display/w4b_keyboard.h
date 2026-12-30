#pragma once
#include <stdint.h>

// Fixed 480 x 480 logical touch geometry. One iterator serves both rendering
// and hit-testing, so displayed keys and taps cannot diverge.
namespace W4BKeyboard {
enum Layout : uint8_t { Lower, Upper, Symbols, Numeric, Signed, Hex, Decimal };
constexpr char Shift=1, Clear=2, Delete=8;
struct Key { int16_t x,y,w,h; char code; };
constexpr bool contains(const Key &k,int x,int y){
 return x>=k.x&&x<k.x+k.w&&y>=k.y&&y<k.y+k.h;
}
template<class F> void visit(Layout layout,F emit) {
 auto key=[&](int x,int y,int w,int h,char c){if(c)emit(Key{int16_t(x),int16_t(y),int16_t(w),int16_t(h),c});};
 auto row=[&](const char *s,int x,int y,int pitch,int w,int h){for(int i=0;s[i];++i)key(x+i*pitch,y,w,h,s[i]);};
 if(layout==Numeric||layout==Signed||layout==Decimal){
  const char *chars=layout==Decimal?"123456789.0\b":layout==Signed?"123456789-0\b":"123456789\0020\b";
  for(int i=0;i<12;i++)key(12+(i%3)*152,151+(i/3)*54,148,49,chars[i]);
  return;
 }
 if(layout==Hex){
  const char*chars="123A456B789C0DEF";
  for(int i=0;i<16;i++)key(12+(i%4)*114,151+(i/4)*54,110,49,chars[i]);
  return;
 }
 const bool upper=layout==Upper;
 row("1234567890",5,151,47,45,39);
 if(layout==Symbols){
  row("!\"#$%&'()*",5,194,47,45,39);
  row("+,-./:;<=>",5,237,47,45,39);
  row("?@[\\]^_`{|",5,280,47,45,39);
  key(5,323,45,39,'}');key(52,323,45,39,'~');
  key(100,323,276,39,' ');key(379,323,94,39,Delete);
  return;
 }
 row(upper?"QWERTYUIOP":"qwertyuiop",5,194,47,45,39);
 row(upper?"ASDFGHJKL":"asdfghjkl",28,237,47,45,39);
 key(5,280,65,39,Shift);row(upper?"ZXCVBNM":"zxcvbnm",74,280,47,44,39);key(403,280,72,39,Delete);
 key(4,323,43,39,',');key(51,323,43,39,'.');key(98,323,43,39,'-');
 key(145,323,190,39,' ');key(339,323,43,39,'/');key(386,323,43,39,'@');key(433,323,43,39,'_');
}
inline char hit(Layout l,int x,int y){char c=0;visit(l,[&](const Key&k){if(contains(k,x,y))c=k.code;});return c;}
inline Layout alphabet(uint8_t mode){return mode==1?Upper:mode==2?Symbols:Lower;}
inline uint8_t toggleCase(uint8_t mode){return mode==1?0:1;}
inline uint8_t toggleSymbols(uint8_t mode){return mode==2?0:2;}
inline bool isNumeric(Layout l){return l>=Numeric;}
// Five consistent control buttons, with dead zones matching the artwork.
inline int control(int x,int y){
 if(y<373||y>=413||x<4)return -1;
 int i=(x-4)/96;return i<5&&(x-4)%96<90?i:-1;
}
inline int numericControl(int x,int y){
 if(y<373||y>=415||x<12)return -1;
 int i=(x-12)/152;return i<3&&(x-12)%152<148?i:-1;
}
}
