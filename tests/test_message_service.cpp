#include "src/services/w4b_messages.h"
#include "Arduino.h"
#include <PubSubClient.h>
#include <esp_heap_caps.h>
#include "src/display/w4b_ui_settings.h"
#include "src/system/w4b_ota.h"
#include <cassert>
#include <cstdio>
using namespace W4BMsg;
int main(){
 begin();assert(!summary().ready&&!send("other","hello"));auto c=config();c.enabled=1;c.monitor=1;failPSRAM=true;assert(!save(c));failPSRAM=false;assert(save(c)&&summary().ready);
 PubSubClient client;mqttService(client,true);assert(summary().connected&&client.sub=="w4b/msg/v1/local/W4B-ABCDEF");
 for(int i=0;i<4;i++)assert(send("other","hello"));assert(!send("other","queue full")&&summary().pending==4);
 W4BUI::testBusy=true;clockMs+=1000;mqttService(client,true);assert(client.publishes==0);W4BUI::testBusy=false;
 mqttService(client,true);assert(client.publishes==1&&summary().pending==3);
 Wire w{};assert(decode((const uint8_t*)client.payload.data(),client.payload.size(),w));char b[MSG_WIRE_MAX];w.ack=true;strcpy(w.from,"other");assert(encode(b,sizeof(b),w));assert(mqttReceive(client.sub.c_str(),(uint8_t*)b,strlen(b)));bool got=false;Entry e{};for(unsigned i=0;item(i,e);i++)got|=e.id==w.id&&e.status==DELIVERED;assert(got);
 w.ack=false;w.id=42;strcpy(w.text,"hola");assert(encode(b,sizeof(b),w));assert(mqttReceive(client.sub.c_str(),(uint8_t*)b,strlen(b)));assert(mqttReceive(client.sub.c_str(),(uint8_t*)b,strlen(b)));assert(summary().incoming==1);
 clockMs+=1000;mqttService(client,true);assert(decode((const uint8_t*)client.payload.data(),client.payload.size(),w)&&w.ack&&w.id==42);
 W4BOta::testOta=1;assert(!send("other","OTA")&&!save(c));clockMs+=1000;mqttService(client,true);assert(client.publishes==2);W4BOta::testOta=0;
 observeDmr(true,123,456,false,13,4);assert(item(0,e)&&e.status==DMR_EVENT);
 clockMs+=600001;assert(summary().pending==0);assert(clear()&&summary().count==0);
 Broker br{};bool pending=false;assert(brokerConfig(br,pending)&&!pending);br.enabled=1;strcpy(br.host,"broker.lan");br.port=1884;assert(stageBroker(br));assert(brokerConfig(br,pending)&&pending);applyBrokerOnBoot();assert(brokerConfig(br,pending)&&!pending&&br.port==1884);
 c.enabled=0;assert(save(c)&&!summary().ready);mqttService(client,true);assert(client.sub.empty());
 puts("PASS: PSRAM fail/disable, queue limit, idle/OTA, broker staging, publish/ACK/dedup, timeout, DMR metadata");
}
