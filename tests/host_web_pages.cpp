// Produce the real C++ page shell and static markup, including shared theme,
// menu, footer and original client scripts, on a desktop.
#include <cassert>
#include <cstdio>
#include <string>
#include <algorithm>
#include "src/web/include/w4b_page_layout.h"
String userCallsign="N0CALL",settingsSaveFailedKey="";
bool sdcardEnabled=true,fwBannerEnabled=false;
int settingsSaveFailures=0;
static std::string output;
static size_t largest=0;
namespace htmlstream {
bool active=false;String buf;
void flush(){largest=std::max(largest,buf.length());output+=buf.c_str();buf=String();}
}
static void emit(String(*fn)(),const std::string& path){
 output.clear();largest=0;htmlstream::active=true;
 String rest=fn();htmlstream::active=false;htmlstream::flush();output+=rest.c_str();
 assert(largest<=6144); // 4096 threshold plus at most one 2048-byte slice
 auto f=fopen(path.c_str(),"wb");assert(f);assert(fwrite(output.data(),1,output.size(),f)==output.size());fclose(f);
 printf("PASS %s: %zu B response, max streamed chunk %zu B\n",path.c_str(),output.size(),largest);
}
int main(int argc,char** argv){
 assert(argc==2);std::string dir=argv[1];emit(getW4BDesktopPageHTML,dir+"/desktop.html");emit(getW4BMessagesPageHTML,dir+"/messages.html");emit(getW4BPowerPageHTML,dir+"/power.html");
}
