// Test real touch menu + real shared adapter using a fake RF web handler, not radio hardware.
#include "tests/host_touch_menu.cpp"
#include "src/display/w4b_ui_settings.h"
#include "src/system/w4b_ota.h"
#include <cassert>
static String vals[]={"434300000","434300000","1","80","-100","0","180"};
static W4BAdmin::Field rfFields[]={
 {"rxfreq",{"RX","RX","RX"},W4BAdmin::N,10000000,2000000000,[]()->String{return vals[0];}},
 {"txfreq",{"TX","TX","TX"},W4BAdmin::N,10000000,2000000000,[]()->String{return vals[1];}},
 {"colorcode",{"CC","CC","CC"},W4BAdmin::N,0,15,[]()->String{return vals[2];}},
 {"rfpower",{"Power","Power","Power"},W4BAdmin::N,0,255,[]()->String{return vals[3];}},
 {"rxoffset",{"RX offset","RX offset","RX offset"},W4BAdmin::N,-100000,100000,[]()->String{return vals[4];}},
 {"txoffset",{"TX offset","TX offset","TX offset"},W4BAdmin::N,-100000,100000,[]()->String{return vals[5];}},
 {"tot",{"TOT","TOT","TOT"},W4BAdmin::N,0,3600,[]()->String{return vals[6];}}
};
static W4BAdmin::Field ysfFields[]={
 {"id",{"ID","ID","ID"},W4BAdmin::N,0,999999,[]()->String{return "79776";}},
 {"host",{"Host","Host","Host"},W4BAdmin::T,0,47,[]()->String{return "old.test";}},
 {"port",{"Port","Port","Port"},W4BAdmin::N,1,65535,[]()->String{return "42000";}},
 {"name",{"Name","Name","Name"},W4BAdmin::T,0,16,[]()->String{return "";}}
};
namespace W4BAdmin {const Form forms[FORM_COUNT]={{},{},{"/api/save-rf-settings",{"RF","RF","RF"},rfFields,7},{},{},{},{"/api/ysf-link",{"YSF","YSF","YSF"},ysfFields,4}};}
namespace W4BUI {bool radioBusy(){return !hostIdle;}bool resources(size_t,size_t,size_t){return true;}}
namespace W4BOta {int state(){return 0;}}
namespace W4BDirectory {
static bool waiting=false;static String searched;static unsigned requests=0;
bool request(Kind k,const char*q,unsigned,Command,uint32_t){assert(k==YSF);searched=q;waiting=true;++requests;return true;}
bool pending(){return waiting;}
bool result(Results&out){if(!waiting)return false;waiting=false;out={};out.status=2;out.count=out.total=1;
 strcpy(out.rows[0].id,"79776");strcpy(out.rows[0].name,"AR-ARG-LINK");strcpy(out.rows[0].host,"example.test");out.rows[0].port=42000;return true;}
}
static unsigned saved=0,linked=0,manualLinked=0;
static void linkHandler(W4BAdmin::Request&r){
 if(r.arg("id")=="0"){assert(r.arg("host")=="192.168.1.22"&&r.arg("port")=="42001"&&r.arg("name")=="LAB");++manualLinked;}
 else{assert(r.arg("id")=="79776"&&r.arg("name")=="AR-ARG-LINK"&&r.arg("port")=="42000");++linked;}
 r.send(200,"text/plain","OK");
}
static void handler(W4BAdmin::Request&r){for(unsigned i=0;i<7;i++)vals[i]=r.arg(rfFields[i].key);++saved;r.send(200,"text/plain","OK");}
static void tapKey(char c){
 const char*k="123456789.0<";const char*p=strchr(k,c);assert(p);unsigned i=p-k;TouchAdmin::tap(12+(i%3)*152+30,151+(i/3)*54+20);
}
static void typeKey(W4BKeyboard::Layout layout,char ch){
 bool found=false;W4BKeyboard::visit(layout,[&](const W4BKeyboard::Key&k){if(k.code==ch&&!found){found=true;TouchAdmin::tap(k.x+k.w/2,k.y+k.h/2);}});assert(found);
}
static void typeString(W4BKeyboard::Layout layout,const char*s){for(;*s;s++)typeKey(layout,*s);}
int main(){
 using namespace W4BAdmin;
 WebServer web;bind(web,"/api/save-rf-settings",handler);bind(web,"/api/ysf-link",linkHandler);
 page=RADIO;TouchAdmin::quickFrequency(RADIO);assert(page==ADMIN_FORM);service();TouchAdmin::poll();TouchAdmin::draw();
 assert(editable()&&strcmp(editable()->value[0],"434300000")==0);
 TouchAdmin::tap(430,121);assert(!strcmp(editable()->value[0],"434312500"));
 TouchAdmin::tap(210,121);assert(page==ADMIN_EDIT);
 TouchAdmin::tap(80,395);for(const char*c="145.5625";*c;c++)tapKey(*c);
 TouchAdmin::tap(360,395);assert(page==ADMIN_FORM&&!strcmp(editable()->value[0],"145562500"));
 TouchAdmin::tap(350,315);assert(!strcmp(editable()->value[1],"145562500"));
 TouchAdmin::tap(210,365);assert(TouchAdmin::formPage==1);TouchAdmin::draw();
 TouchAdmin::tap(210,375);assert(TouchAdmin::formPage==0);
 TouchAdmin::tap(340,451);assert(page==ADMIN_CONFIRM);
 hostIdle=false;TouchAdmin::tap(210,305);service();assert(saved==0&&page==ADMIN_FORM);
 hostIdle=true;TouchAdmin::tap(340,451);TouchAdmin::tap(210,305);service();TouchAdmin::poll();assert(state()==SAVED&&saved==1);
 assert(vals[0]=="145562500"&&vals[1]=="145562500"&&vals[4]=="-100"&&vals[2]=="1");
 TouchAdmin::tap(210,340);assert(hostReboots==0);hostIdle=false;TouchAdmin::tap(210,340);assert(hostReboots==0);
 hostIdle=true;TouchAdmin::tap(210,340);TouchAdmin::tap(210,340);assert(hostReboots==1);
 TouchAdmin::tap(80,450);assert(page==RADIO&&state()==CLOSED);
 go(ADMIN_HOME);TouchAdmin::tap(350,96);assert(page==TERMINAL);TouchAdmin::tap(80,450);assert(page==ADMIN_HOME);TouchAdmin::tap(90,330);assert(page==ADMIN_GROUP&&TouchAdmin::group==6);TouchAdmin::tap(80,450);assert(page==ADMIN_HOME);
 TouchAdmin::tap(90,400);assert(page==ADMIN_FORM);service();TouchAdmin::tap(80,450);assert(page==ADMIN_HOME);
 TouchAdmin::tap(350,155);assert(page==ADMIN_GROUP&&TouchAdmin::group==1);TouchAdmin::tap(80,450);assert(page==ADMIN_HOME);
 TouchAdmin::openNative(MODULES,ADMIN_HOME);assert(TouchAdmin::inNativeMenu());go(OPTIONS);TouchAdmin::tap(80,450);assert(page==MODULES);TouchAdmin::tap(80,450);assert(page==ADMIN_HOME&&!TouchAdmin::inNativeMenu());
 go(ADMIN_HOME);TouchAdmin::tap(110,96);assert(page==ADMIN_FORM);service();TouchAdmin::poll();assert(page==ADMIN_DIR&&W4BDirectory::requests==1);
 TouchAdmin::poll();assert(TouchAdmin::directory.count==1);
 TouchAdmin::tap(110,410);assert(page==ADMIN_QUERY);TouchAdmin::tap(25,213);TouchAdmin::tap(430,392);assert(page==ADMIN_DIR&&W4BDirectory::searched.length()==1);TouchAdmin::poll();
 TouchAdmin::tap(100,96);assert(page==ADMIN_CONFIRM&&linked==0);TouchAdmin::tap(210,305);assert(page==ADMIN_FORM);service();TouchAdmin::poll();assert(linked==1&&state()==SAVED);TouchAdmin::tap(80,450);assert(page==ADMIN_HOME);
 puts("PASS: direct YSF directory, search, result, explicit confirmation and return");
 // Manual entry must not use previously linked directory ID.
 TouchAdmin::quickReflector(ADMIN_HOME);service();TouchAdmin::poll();TouchAdmin::poll();assert(page==ADMIN_DIR);
 TouchAdmin::tap(350,451);assert(page==ADMIN_FORM&&TouchAdmin::manualYsf&&editable()&&!strcmp(editable()->value[0],"0")&&!editable()->value[1][0]);
 TouchAdmin::tap(350,451);assert(page==ADMIN_FORM&&TouchAdmin::invalid&&manualLinked==0);
 TouchAdmin::tap(140,94);assert(page==ADMIN_EDIT);typeString(W4BKeyboard::Lower,"192.168.1.22");TouchAdmin::tap(430,390);assert(page==ADMIN_FORM&&!strcmp(editable()->value[1],"192.168.1.22"));
 TouchAdmin::tap(140,151);assert(page==ADMIN_EDIT&&TouchAdmin::fieldLayout(ysfFields[2])==W4BKeyboard::Numeric);TouchAdmin::tap(60,395);typeString(W4BKeyboard::Numeric,"42001");TouchAdmin::tap(390,395);assert(page==ADMIN_FORM&&!strcmp(editable()->value[2],"42001"));
 TouchAdmin::tap(140,207);assert(page==ADMIN_EDIT);typeKey(W4BKeyboard::Lower,W4BKeyboard::Shift);typeString(W4BKeyboard::Upper,"LAB");TouchAdmin::tap(430,390);assert(page==ADMIN_FORM);
 hostYsfMode=false;TouchAdmin::tap(350,451);assert(page==ADMIN_CONFIRM);TouchAdmin::tap(210,305);assert(page==ADMIN_CONFIRM&&hostYsfActivations==1&&manualLinked==0);TouchAdmin::tap(210,305);assert(hostYsfActivations==1&&manualLinked==0);
 hostYsfSwitch=false;hostYsfMode=true;TouchAdmin::tap(210,305);service();TouchAdmin::poll();assert(page==ADMIN_FORM&&state()==SAVED&&manualLinked==1&&TouchAdmin::ysfTargetId==0&&TouchAdmin::ysfTargetPort==42001);
 hostYsfLink=3;hostTick+=600;TouchAdmin::poll();assert(TouchAdmin::ysfStatusSeen==3);hostYsfLink=4;hostTick+=600;TouchAdmin::poll();assert(TouchAdmin::ysfStatusSeen==4);TouchAdmin::draw();TouchAdmin::tap(80,450);assert(page==ADMIN_HOME&&state()==CLOSED);
 puts("PASS: manual YSF from old directory ID, host/port/name editing, explicit mode change, submitted request and real-link state polling");
 puts("PASS: menu shortcuts, MHz keypad, simplex, unchanged RF fields, guard, confirm and return");
}
