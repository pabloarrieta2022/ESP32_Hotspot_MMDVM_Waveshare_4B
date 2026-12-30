// SPDX-License-Identifier: GPL-2.0-or-later
// Separate LAN process: IMBE and Codec2 use their own upstream licenses.
// No codec implementation is bundled into the non-commercial hotspot firmware.
#include <cstdint>
#include <iostream>
#include <string>
#include <memory>
#include <cstring>
#include <vector>
#ifdef WITH_IMBE
#include "imbe_vocoder_api.h"
#endif
#include <codec2/codec2.h>
bool hex(const std::string&s, uint8_t*p,size_t n){
 if(s.size()!=2*n)return false;auto nib=[](char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;};
 for(size_t i=0;i<n;i++){int a=nib(s[2*i]),b=nib(s[2*i+1]);if(a<0||b<0)return false;p[i]=a*16+b;}return true;
}
std::string out(const uint8_t*p,size_t n){const char*h="0123456789abcdef";std::string s(n*2,'0');for(size_t i=0;i<n;i++){s[i*2]=h[p[i]>>4];s[i*2+1]=h[p[i]&15];}return s;}
int main(){
 using C2=std::unique_ptr<CODEC2,decltype(&codec2_destroy)>;
 C2 rx3200(codec2_create(CODEC2_MODE_3200),codec2_destroy),rx1600(codec2_create(CODEC2_MODE_1600),codec2_destroy),tx3200(codec2_create(CODEC2_MODE_3200),codec2_destroy);
 if(!rx3200||!rx1600||!tx3200)return 2;
#ifdef WITH_IMBE
 auto txIMBE=std::make_unique<imbe_vocoder>(),rxIMBE=std::make_unique<imbe_vocoder>();
#endif
 std::string line;
 while(std::getline(std::cin,line)){
  if(line=="CAPS"){
#ifdef WITH_IMBE
   std::cout<<"14 5"<<std::endl;
#else
   std::cout<<"6 4"<<std::endl;
#endif
   continue;
  }
  if(line=="RESET_TX"){
   tx3200.reset(codec2_create(CODEC2_MODE_3200));
#ifdef WITH_IMBE
   txIMBE=std::make_unique<imbe_vocoder>();
#endif
   std::cout<<"OK"<<std::endl;continue;
  }
  if(line=="RESET_RX"){
   rx3200.reset(codec2_create(CODEC2_MODE_3200));rx1600.reset(codec2_create(CODEC2_MODE_1600));
#ifdef WITH_IMBE
   rxIMBE=std::make_unique<imbe_vocoder>();
#endif
   std::cout<<"OK"<<std::endl;continue;
  }
  if(line.size()<4||line[2]!=' '){std::cout<<"ERR"<<std::endl;continue;}
  char op=line[0],c=line[1];std::string data=line.substr(3);
  int16_t pcm[320]={};uint8_t bits[11]={};
  if(op=='E'){
   if(!hex(data,reinterpret_cast<uint8_t*>(pcm),320)){std::cout<<"ERR"<<std::endl;continue;}
   if(c=='1'&&tx3200){codec2_encode(tx3200.get(),bits,pcm);std::cout<<out(bits,8)<<std::endl;continue;}
#ifdef WITH_IMBE
   if(c=='3'&&txIMBE){txIMBE->encode_4400(pcm,bits);std::cout<<out(bits,11)<<std::endl;continue;}
#endif
  }else if(op=='D'){
   if((c=='1'||c=='2')&&hex(data,bits,8)){
    CODEC2* st=c=='1'?rx3200.get():rx1600.get();if(st){codec2_decode(st,pcm,bits);std::cout<<out(reinterpret_cast<uint8_t*>(pcm),2*codec2_samples_per_frame(st))<<std::endl;continue;}
   }
#ifdef WITH_IMBE
   if(c=='3'&&rxIMBE&&hex(data,bits,11)){rxIMBE->decode_4400(pcm,bits);std::cout<<out(reinterpret_cast<uint8_t*>(pcm),320)<<std::endl;continue;}
#endif
  }
  std::cout<<"ERR"<<std::endl;
 }
}
