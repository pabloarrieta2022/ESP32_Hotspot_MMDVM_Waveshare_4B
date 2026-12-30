#include "src/display/w4b_keyboard.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <set>
#include <vector>
using namespace W4BKeyboard;
int main(){
 std::set<char> all;
 for(auto layout:{Lower,Upper,Symbols,Numeric,Signed,Hex,Decimal}){
  std::vector<Key> keys;
  visit(layout,[&](const Key&k){keys.push_back(k);});
  assert(!keys.empty());
  for(const Key&k:keys){
   assert(k.x>=0&&k.x+k.w<=480&&k.y>=151&&k.y+k.h<=373);
   assert(hit(layout,k.x+k.w/2,k.y+k.h/2)==k.code);
   for(const Key&j:keys)if(&k!=&j)assert(k.x+k.w<=j.x||j.x+j.w<=k.x||k.y+k.h<=j.y||j.y+j.h<=k.y);
   if(layout<=Symbols&&k.code>=32)all.insert(k.code);
   if(layout==Numeric)assert((k.code>='0'&&k.code<='9')||k.code==Clear||k.code==Delete);
   if(layout==Signed)assert((k.code>='0'&&k.code<='9')||k.code=='-'||k.code==Delete);
   if(layout==Decimal)assert((k.code>='0'&&k.code<='9')||k.code=='.'||k.code==Delete);
   if(layout==Hex)assert((k.code>='0'&&k.code<='9')||(k.code>='A'&&k.code<='F'));
  }
 }
 for(int c=32;c<127;c++)assert(all.count(char(c)));
 // Conventional visually staggered QWERTY and 3x4 numeric layout.
 assert(hit(Lower,25,210)=='q'&&hit(Lower,50,254)=='a'&&hit(Upper,95,300)=='Z');
 assert(hit(Lower,70,342)=='.'&&hit(Decimal,40,332)=='.'&&hit(Numeric,240,332)=='0');
 assert(hit(Lower,51,165)==0&&hit(Numeric,161,165)==0);
 assert(control(45,390)==0&&control(95,390)==-1&&control(430,390)==4);
 assert(numericControl(155,390)==0&&numericControl(161,390)==-1&&numericControl(390,390)==2);
 puts("PASS: shared QWERTY stagger, all printable ASCII symbols, 3x4 integer/signed/decimal and hex keyboards, no overlapping targets or gap activations");
}
