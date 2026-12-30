#pragma once
#include <stdint.h>
namespace W4BDirectory {
enum Kind:uint8_t { YSF,FCS,DSTAR,M17,P25,NXDN,DMR,BACKUP,FILES,XLX,TG };
enum Command:uint8_t { Browse,Refresh,Favorite };
struct Entry { char id[40],name[48],host[96]; uint16_t port; bool favorite; };
struct Results { Entry rows[5]; unsigned count,total,page; uint8_t status; };
// status: 0 empty, 1 loading, 2 ready, 3 failed
bool request(Kind kind,const char* query,unsigned page,Command cmd=Browse,uint32_t favorite=0);
bool pending();
bool result(Results &out);
void service(); // existing web task; never retain directory pointers between calls
}
