#include <initializer_list>
#include "src/mmdvm/p25_codec.h"
#include "src/mmdvm/nxdn2dmr_codec.h"
#include "src/mmdvm/nxdn_codec.h"
#include "src/mmdvm/dstar_codec.h"
#include <cassert>
#include <cstdio>
#include <cstring>
int main(){
 // Single IMBE frame encoded into proper LDU slot then network record, exactly the terminal path.
 P25Lc lc;lc.src=1234567;lc.dst=7227;P25Es es;
 const int at[9]={10,1,5,5,5,5,5,5,4};
 for(unsigned i=0;i<9;++i){
  uint8_t imbe[11];for(unsigned j=0;j<11;j++)imbe[j]=uint8_t(i*17+j*23);
  for(bool second:{false,true}){
   uint8_t ldu[P25_LDU_BYTES]{},rec[22]{};
   p25ImbeEncode(ldu,i,imbe);int n=p25NetBuildRecord(rec,i,second,ldu,lc,es,0,0);
   assert(n>at[i]+10&&rec[0]==(second?0x6b:0x62)+i);assert(!memcmp(rec+at[i],imbe,11));
  }
 }
 // Real network builder: 4 AMBE speech frames/80ms, header and trailer, TG/ID intact.
 Dmr2NxdnDown nx;nx.startCall(1234,7227,1);
 uint8_t net[NXDN_NET_DATA]{},pkt[NXDN_PACKET_LEN]{};
 nxdn2dmrControl(net,NXDN_MSG_VCALL,1234,7227,1);nxdnBuildData(pkt,1234,7227,true,net);
 NxdnPacket np;assert(nxdnParseData(pkt,sizeof pkt,np)&&np.src==1234&&np.dst==7227&&np.group);
 for(unsigned i=0;i<4;++i)assert(nx.fifo.push(ambeSilence()));assert(nx.nextRecord(net,false));assert(!nx.fifo.count);
 nxdnBuildData(pkt,1234,7227,true,net);assert(nxdnParseData(pkt,sizeof pkt,np));
 nxdn2dmrControl(net,NXDN_MSG_TX_REL,1234,7227,1);nxdnBuildData(pkt,1234,7227,true,net);assert(nxdnParseData(pkt,sizeof pkt,np));
 // D-STAR DExtra and DCS carry the actual 9 AMBE bytes and physical release as last.
 uint8_t header[DSTAR_HEADER_LEN],f[DSTAR_FRAME_LEN],de[DEXTRA_FRAME_LEN],dc[DCS_VOICE_LEN];DStarNetFrame parsed{};
 dstarHeaderBuild(header,"XRF001 A","XRF001 G","CQCQCQ","LU1TST","");
 dstarNullFrame(f,0);for(int i=0;i<9;i++)f[i]=uint8_t(i+17);
 dextraBuildFrame(de,123,0,f,false);assert(dextraParse(de,sizeof de,parsed)&&!parsed.last&&!memcmp(parsed.frame,f,9));
 dcsBuildVoice(dc,header,123,0,f,0,nullptr,false);assert(dcsParseVoice(dc,sizeof dc,parsed)&&!parsed.last&&!memcmp(parsed.frame,f,9));
 dextraBuildFrame(de,123,1,DSTAR_END_FRAME,true);assert(dextraParse(de,sizeof de,parsed)&&parsed.last);
 dcsBuildVoice(dc,header,123,1,DSTAR_END_FRAME,1,nullptr,true);assert(dcsParseVoice(dc,sizeof dc,parsed)&&parsed.last);
 puts("PASS native packet framing: P25 records, NXDN voice/control, D-STAR DExtra/DCS/end");
}
