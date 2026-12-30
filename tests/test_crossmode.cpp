// Deterministic, synthetic and optional upstream real-vector verification. No Arduino/board required.
#include "src/mmdvm/mmdvm_mode_logic.h"
#include "src/mmdvm/ysf2dmr_codec.h"
#include "src/mmdvm/nxdn2dmr_codec.h"
#include "src/mmdvm/nxdn_codec.h"
#include "src/mmdvm/ysf_codec.h"
#include <array>
#include <vector>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <filesystem>
#include <algorithm>
using Frame=Ambe49;
using Burst=std::array<uint8_t,33>;
using Ysf=std::array<uint8_t,120>;
using Nx=std::array<uint8_t,33>;
static std::vector<Frame> decodeDmr(const std::vector<Burst>& b){
 std::vector<Frame> out;for(auto &p:b){uint8_t a[3][9];dmrBurstGetVoice(p.data(),a);for(auto &f:a){Frame x;assert(dmrAmbeDecode(f,x));out.push_back(x);}}return out;
}
static std::vector<Frame> decodeYsf(const std::vector<Ysf>& a){
 std::vector<Frame> out;for(auto &p:a){uint8_t v[5][13];ysfDnGetVoice(p.data(),v);for(auto &f:v){Frame x;ysfVchDecode(f,x);out.push_back(x);}}return out;
}
static std::vector<Frame> decodeNx(const std::vector<Nx>& a){
 std::vector<Frame> out;for(auto &p:a)for(int i=0;i<4;i++)out.push_back(nxdnNetGetAmbe(p.data()+(i<2?5:19),i%2));return out;
}
static void prefix(const std::vector<Frame>& expected,const std::vector<Frame>& actual){
 size_t n=std::min(expected.size(),actual.size());
 assert(std::equal(expected.begin(),expected.begin()+n,actual.begin()));
 auto sil=ambeSilence();
 for(size_t i=n;i<expected.size();i++)assert(expected[i]==sil);
 for(size_t i=n;i<actual.size();i++)assert(actual[i]==sil);
}
static std::vector<Ysf> dmrYsf(const std::vector<Burst>& input){
 Dmr2YsfDown d;d.start();std::vector<Ysf> result;
 auto drain=[&](bool end){uint8_t v[5][13],fn;while(d.nextFrame(v,fn,end)){Ysf f{};ysf2dmrBuildVoice(f.data(),fn,"TEST","ALL","TG 9",v,false);result.push_back(f);}};
 for(auto &b:input){assert(d.putBurst(b.data())==0);drain(false);}drain(true);return result;
}
static std::vector<Burst> ysfDmr(const std::vector<Ysf>& input){
 Ysf2DmrUp u;u.start(1000001,9,1);std::vector<Burst> result;
 auto drain=[&](bool end){Burst b{};uint8_t flags;while(u.nextBurst(b.data(),flags,end)){assert(flags==(result.size()%6?result.size()%6:0x10));result.push_back(b);}};
 for(auto &y:input){u.putFrame(y.data());drain(false);}drain(true);return result;
}
static std::vector<Nx> dmrNx(const std::vector<Burst>& input){
 Dmr2NxdnDown d;d.startCall(1001,10,1);std::vector<Nx> result;
 auto drain=[&](bool end){Nx n{};while(d.nextRecord(n.data(),end))result.push_back(n);};
 for(auto &b:input){assert(d.putBurst(b.data())==0);drain(false);}drain(true);return result;
}
static std::vector<Burst> nxDmr(const std::vector<Nx>& input){
 Nxdn2DmrUp u;u.start(1000001,9,1);std::vector<Burst> result;
 auto drain=[&](bool end){Burst b{};uint8_t flags;while(u.nextBurst(b.data(),flags,end))result.push_back(b);};
 for(auto &n:input){assert(u.putNet(n.data()));drain(false);}drain(true);return result;
}
static std::vector<Nx> ysfNx(const std::vector<Ysf>& input){
 Ysf2NxdnUp d;d.startCall(1001,10,1);std::vector<Nx> out;
 auto drain=[&](bool end){Nx n{};while(d.nextRecord(n.data(),end))out.push_back(n);};
 for(auto &f:input){d.putFrame(f.data());drain(false);}drain(true);return out;
}
static std::vector<Ysf> nxYsf(const std::vector<Nx>& input){
 Nxdn2YsfDown d;d.start();std::vector<Ysf> out;
 auto drain=[&](bool end){uint8_t v[5][13],fn;while(d.nextFrame(v,fn,end)){Ysf f{};ysf2dmrBuildVoice(f.data(),fn,"TEST","ALL","TG 9",v,false);out.push_back(f);}};
 for(auto &f:input){assert(d.putNet(f.data()));drain(false);}drain(true);return out;
}
static void testModes(){
 const uint8_t x[]={MMDVM_MODE_YSF2DMR,MMDVM_MODE_DMR2YSF,MMDVM_MODE_NXDN2DMR,MMDVM_MODE_DMR2NXDN,MMDVM_MODE_YSF2NXDN,MMDVM_MODE_NXDN2YSF,MMDVM_MODE_YSF2P25,MMDVM_MODE_P252YSF};
 const uint8_t rf[]={MMDVM_MODE_YSF,MMDVM_MODE_DMR,MMDVM_MODE_NXDN,MMDVM_MODE_DMR,MMDVM_MODE_YSF,MMDVM_MODE_NXDN,MMDVM_MODE_YSF,MMDVM_MODE_P25};
 uint16_t mask=mmdvmModeBit(MMDVM_MODE_DMR);for(int i=0;i<8;i++){mask|=mmdvmModeBit(x[i]);assert(mmdvmCrossMode(x[i]));assert(mmdvmModemMode(x[i])==rf[i]);assert(mmdvmModeFromName(mmdvmModeKey(x[i]))==x[i]);
 MmdvmConfigInput cfg;cfg.mode=x[i];uint8_t bytes[23];assert(mmdvmBuildConfig(cfg,bytes)==23);assert(bytes[1]==mmdvmModeBit(rf[i]));assert(bytes[3]==rf[i]);cfg.pocsag=true;mmdvmBuildConfig(cfg,bytes);assert(bytes[1]==(mmdvmModeBit(rf[i])|MMDVM_POCSAG_BIT));}
 for(auto m:x)assert(mmdvmChooseBootMode(m,true,mask)==m);
 assert(mmdvmChooseBootMode(6,true,mmdvmModeBit(MMDVM_MODE_DMR))==MMDVM_MODE_DMR);
}
template<size_t N> static std::vector<std::array<uint8_t,N>> load(const std::filesystem::path& p){
 std::ifstream s(p,std::ios::binary);assert(s);std::vector<std::array<uint8_t,N>> out;std::array<uint8_t,N> b;
 while(s.read((char*)b.data(),N))out.push_back(b);assert(s.gcount()==0);return out;
}
int main(int argc,char**argv){
 testModes();uint32_t seed=0x12345678;auto rng=[&](){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;};
 std::vector<Frame> src;std::vector<Burst> bursts;
 for(int j=0;j<300;j++){Burst b{};uint8_t a[3][9];for(auto &f:a){Frame x; x.a=rng()&4095;x.b=rng()&4095;x.c=rng()&0x1ffffff;src.push_back(x);dmrAmbeEncode(x,f);}dmrBurstPutVoice(b.data(),a);bursts.push_back(b);}
 assert(decodeDmr(bursts)==src);
 auto ys=dmrYsf(bursts);auto nx=dmrNx(bursts);
 prefix(src,decodeYsf(ys));prefix(src,decodeNx(nx));prefix(src,decodeDmr(ysfDmr(ys)));prefix(src,decodeDmr(nxDmr(nx)));
 prefix(src,decodeNx(ysfNx(ys)));prefix(src,decodeYsf(nxYsf(nx)));
 printf("PASS: six AMBE+2 bridge streams, 900 synthetic frames, eight mode masks, RF mappings and POCSAG bits\n");
 if(argc==2){namespace fs=std::filesystem;fs::path root=argv[1];unsigned cnt=0;size_t frames=0;
 for(auto&e:fs::directory_iterator(root/"dmr")){if(e.path().extension()!=".dmr")continue;
 auto raw=load<33>(e.path());assert(raw.size()>2);std::vector<Burst> d(raw.begin()+1,raw.end()-1);auto expected=decodeDmr(d);frames+=expected.size();
 auto y=load<120>(root/"ysf-dn"/(e.path().stem().string()+".ysf"));auto n=load<33>(root/"nxdn"/(e.path().stem().string()+".nxdn"));assert(y.size()>2&&n.size()>2);
 y.erase(y.begin());y.pop_back();n.erase(n.begin());n.pop_back();
 prefix(expected,decodeYsf(dmrYsf(d)));prefix(expected,decodeNx(dmrNx(d)));
 prefix(expected,decodeDmr(ysfDmr(y)));prefix(expected,decodeDmr(nxDmr(n)));prefix(expected,decodeNx(ysfNx(y)));prefix(expected,decodeYsf(nxYsf(n)));cnt++;
 }assert(cnt==65);printf("PASS: 65 upstream recordings, %zu DMR AMBE+2 frames, all six AMBE+2 stream conversions bit exact (silence padding allowed)\n",frames);}
}
