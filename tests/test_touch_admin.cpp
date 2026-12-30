#include "src/display/w4b_touch_admin.h"
#include "src/display/w4b_ui_settings.h"
#include "src/system/w4b_ota.h"
#include <esp_heap_caps.h>
#include <cassert>
#include <cstdio>
using namespace W4BAdmin;
static bool onAir=false,ota=false,lowMem=false;
namespace W4BUI {bool radioBusy(){return onAir;}bool resources(size_t,size_t,size_t){return !lowMem;}}
namespace W4BOta {int state(){return ota?1:0;}}
static String value="123",password="secret";
static int calls=0;
static Field f[]={{"num",{"Numero","Number","Nummer"},N,0,1000,[]()->String{return value;}},{"pass",{"Clave","Password","Passwort"},S,1,96,[]()->String{return password;}}};
namespace W4BAdmin {const Form forms[FORM_COUNT]={{"/api/demo",{"Demo","Demo","Demo"},f,2}};}
static void handler(Request&r){
 assert(r.hasArg("num")&&r.hasArg("pass"));assert(!r.hasArg("bad"));
 if(r.arg("num")=="999"){r.send(400,"text/plain","Rejected");return;}
 value=r.arg("num");password=r.arg("pass");calls++;r.send(200,"text/plain","OK");
}
int main(){
 WebServer web; // test the actual forwarding wrapper and original web path
 // The unused test forms are zero-filled; bind matches first and never dereferences their route.
 bind(web,"/api/demo",handler);web.args["num"]="123";web.args["pass"]="secret";web.callbacks["/api/demo"]();assert(web.code==200&&calls==1);
 assert(validate(f[0],"0")&&validate(f[0],"1000"));assert(!validate(f[0],"1001")&&!validate(f[0],"1foo")&&!validate(f[0],"")&&!validate(f[0],"999999999999"));
 assert(open(0));assert(state()==LOADING&&!editable());service();assert(state()==READY);
 auto d=editable();assert(d&&strcmp(d->value[0],"123")==0);
 strcpy(d->value[0],"124");assert(submit());onAir=true;service();assert(state()==BUSY&&calls==1);
 onAir=false;ota=true;assert(submit());service();assert(state()==BUSY&&calls==1);
 ota=false;lowMem=true;assert(submit());service();assert(state()==BUSY&&calls==1);
 lowMem=false;assert(submit());service();assert(state()==SAVED&&calls==2&&value=="124"&&password=="secret");close();
 assert(open(0));service();strcpy(editable()->value[0],"999");assert(submit());service();assert(state()==FAILED&&calls==2);close();
 assert(open(0));service();strcpy(editable()->value[0],"125");value="222";assert(submit());service();assert(state()==CONFLICT&&calls==2);close();
 assert(open(0));close();service();assert(state()==CLOSED&&calls==2);
 failAlloc=true;assert(!open(0)&&state()==CLOSED);failAlloc=false;
 begin();assert(language()==0);assert(setLanguage(2));assert(strcmp(tr(f[0].label),"Nummer")==0);assert(!setLanguage(3));begin();assert(language()==2);
 printf("PASS: shared web/native callback, bounds, secret preservation, conflict, radio/OTA/RAM guards, PSRAM failure, language\n");
}
