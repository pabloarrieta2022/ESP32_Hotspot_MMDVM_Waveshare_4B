#include "src/mmdvm/ysfp25_codec.h"
#include <array>
#include <vector>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <filesystem>
using Voice=std::array<uint8_t,P25_IMBE_BYTES>;
static void check(const std::vector<Voice>& src){
 ImbeToYsfVw vw;vw.start();ImbeToP25 p25;P25Lc lc{};lc.src=12345;lc.dst=123;p25.start(lc,0x293);
 ImbeFifo fromVw,fromP25;std::vector<Voice> a,b;
 auto drain=[&](bool flush){
  uint8_t y[120],p[P25_LDU_BYTES];
  while(vw.nextFrame(y,flush)){YsfFich f{};assert(ysfFichDecode(y,f));ysfVwGetImbe(y,f,fromVw);while(fromVw.count){Voice v{};assert(fromVw.pop(v.data()));a.push_back(v);}}
  while(p25.nextLdu(p,flush)){p25LduGetImbe(p,fromP25);while(fromP25.count){Voice v{};assert(fromP25.pop(v.data()));b.push_back(v);}}
 };
 for(auto &v:src){assert(vw.fifo.push(v.data()));assert(p25.fifo.push(v.data()));drain(false);}drain(true);
 for(size_t i=0;i<src.size();i++){assert(a[i]==src[i]&&b[i]==src[i]);}
 for(size_t i=src.size();i<a.size();i++)assert(!memcmp(a[i].data(),P25_NULL_IMBE,P25_IMBE_BYTES));
 for(size_t i=src.size();i<b.size();i++)assert(!memcmp(b[i].data(),P25_NULL_IMBE,P25_IMBE_BYTES));
}
int main(int argc,char**argv){
 std::vector<Voice> v;uint32_t seed=0x12345;
 for(int i=0;i<900;i++){Voice a;for(auto&b:a){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;b=seed;}v.push_back(a);}check(v);
 puts("PASS: 900 synthetic IMBE voice frames, VW/P25 bit-exact with silence padding");
 if(argc==2){unsigned files=0;size_t total=0;
 for(auto&e:std::filesystem::directory_iterator(argv[1]))if(e.path().extension()==".imbe"){
 std::ifstream in(e.path(),std::ios::binary);assert(in);std::vector<Voice> v;Voice a;
 while(in.read((char*)a.data(),a.size()))v.push_back(a);assert(in.gcount()==0);assert(!v.empty());check(v);total+=v.size();files++;}
 assert(files==65);printf("PASS: %u upstream IMBE files, %zu frames both ways\n",files,total);}
}
