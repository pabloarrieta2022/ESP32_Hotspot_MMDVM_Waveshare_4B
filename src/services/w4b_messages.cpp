#include "src/services/w4b_messages.h"
#include <Arduino.h>
#include <Preferences.h>
#include <PubSubClient.h>
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <atomic>
#include "include/config.h"
#include "src/display/w4b_ui_settings.h"
#include "src/system/w4b_ota.h"
namespace W4BMsg {
namespace {
constexpr unsigned CAP=16,PENDING=4;
struct Store {Entry rows[CAP];uint32_t seq;};
Store* store=nullptr;Config cfg{};
portMUX_TYPE mux=portMUX_INITIALIZER_UNLOCKED;
std::atomic_flag saving=ATOMIC_FLAG_INIT;
uint32_t stamp=0,incoming=0,dropped=0;
bool online=false;
const char PREFIX[]="w4b/msg/v1/";
struct Lock {Lock(){portENTER_CRITICAL(&mux);}~Lock(){portEXIT_CRITICAL(&mux);}};
bool valid(const Config& c){return c.version==1&&c.enabled<=1&&c.ip<=1&&c.monitor<=1&&c.alert<=1&&memchr(c.node,0,sizeof(c.node))&&memchr(c.group,0,sizeof(c.group))&&nameOK(c.node)&&nameOK(c.group);}
Store* allocate(){return static_cast<Store*>(heap_caps_calloc(1,sizeof(Store),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));}
void expire(uint32_t now){if(!store)return;for(auto &e:store->rows){if(e.status==QUEUED&&now-e.ms>=600000u){e.status=EXPIRED;stamp++;}if(e.status==PUBLISHED&&now-e.ms>=60000u){e.status=NO_ACK;stamp++;}}}
Entry* slot(){if(!store)return nullptr;Entry* oldest=nullptr;for(auto &e:store->rows){if(e.status==EMPTY)return &e;if(e.status!=QUEUED&&(!oldest||e.seq<oldest->seq))oldest=&e;}return oldest;}
void put(Entry& e,Status st,uint32_t id,const char* peer,const char* text,uint32_t now){memset(&e,0,sizeof(e));e.status=st;e.id=id;e.seq=++store->seq;e.ms=now;strlcpy(e.peer,peer,sizeof(e.peer));strlcpy(e.text,text,sizeof(e.text));stamp++;}
void topicFor(char* out,size_t n,const Config& c,const char* node){snprintf(out,n,"%s%s/%s",PREFIX,c.group,node);}
bool busy(){return W4BUI::radioBusy()||W4BOta::state()!=W4BOta::Idle;}
}
namespace {
bool bounded(const char* s,size_t n,bool host=false){const char* end=(const char*)memchr(s,0,n);if(!end||(host&&end==s))return false;for(;s<end;s++){unsigned c=(uint8_t)*s;if(host?!(c>='0'&&c<='9'||c>='A'&&c<='Z'||c>='a'&&c<='z'||c=='.'||c=='-'||c==':'||c=='_'):c<32||c>126)return false;}return true;}
bool validBroker(const Broker& b){return b.enabled<=1&&b.port&&bounded(b.host,sizeof(b.host),true)&&bounded(b.user,sizeof(b.user))&&bounded(b.password,sizeof(b.password));}
bool staged(Broker& b){Preferences p;if(!p.begin("w4b_msg10",true))return false;bool ok=p.getBytesLength("broker")==sizeof(b)&&p.getBytes("broker",&b,sizeof(b))==sizeof(b)&&validBroker(b);p.end();return ok;}
}
bool brokerConfig(Broker& b,bool& pending){
 memset(&b,0,sizeof(b));pending=staged(b);if(pending)return true;
 Preferences p;if(!p.begin("mmdvm",true))return false;
 b.enabled=p.getBool("mqtt_en",MQTT_ENABLED);b.port=p.getUShort("mqtt_port",MQTT_PORT);
 String h=p.getString("mqtt_broker",MQTT_BROKER),u=p.getString("mqtt_user",MQTT_USER),pw=p.getString("mqtt_pass",MQTT_PASSWORD);p.end();
 if(h.length()>=sizeof(b.host)||u.length()>=sizeof(b.user)||pw.length()>=sizeof(b.password))return false;
 strlcpy(b.host,h.c_str(),sizeof(b.host));strlcpy(b.user,u.c_str(),sizeof(b.user));strlcpy(b.password,pw.c_str(),sizeof(b.password));return validBroker(b);
}
bool stageBroker(const Broker& b){if(busy()||!validBroker(b)||saving.test_and_set())return false;Preferences p;bool ok=p.begin("w4b_msg10",false);if(ok){ok=p.putBytes("broker",&b,sizeof(b))==sizeof(b);p.end();}saving.clear();return ok;}
bool cancelBroker(){if(busy()||saving.test_and_set())return false;Preferences p;bool ok=p.begin("w4b_msg10",false);if(ok){ok=!p.isKey("broker")||p.remove("broker");p.end();}saving.clear();return ok;}
void applyBrokerOnBoot(){
 Broker b{};if(!staged(b))return;Preferences p;
 if(!p.begin("mmdvm",false))return;
 bool ok=p.putBool("mqtt_en",b.enabled)==1&&p.putUShort("mqtt_port",b.port)==2;
 // putString returns the length; empty values are valid too.
 ok=ok&&p.putString("mqtt_broker",b.host)==strlen(b.host)&&p.putString("mqtt_user",b.user)==strlen(b.user)&&p.putString("mqtt_pass",b.password)==strlen(b.password);
 p.end();if(ok){Preferences q;if(q.begin("w4b_msg10",false)){q.remove("broker");q.end();}}
}
void begin(){
 Config c{};c.version=1;c.ip=1;c.alert=1;snprintf(c.node,sizeof(c.node),"W4B-%06lX",(unsigned long)(ESP.getEfuseMac()&0xffffff));strcpy(c.group,"local");
 Preferences p;if(p.begin("w4b_msg10",true)){Config saved{};if(p.getBytesLength("cfg")==sizeof(saved)&&p.getBytes("cfg",&saved,sizeof(saved))==sizeof(saved)&&valid(saved))c=saved;p.end();}
 Store* s=c.enabled?allocate():nullptr;Lock g;cfg=c;store=s;stamp++;
}
Config config(){Lock g;return cfg;}
bool save(Config c){
 if(!valid(c)||busy()||saving.test_and_set())return false;
 bool ok=false;Store* tmp=nullptr,*old=nullptr;
 if(c.enabled){bool needs;{Lock g;needs=!store;}if(needs){tmp=allocate();if(!tmp){saving.clear();return false;}}}
 Preferences p;if(p.begin("w4b_msg10",false)){ok=p.putBytes("cfg",&c,sizeof(c))==sizeof(c);p.end();}
 if(ok){Lock g;bool identity=strcmp(cfg.node,c.node)||strcmp(cfg.group,c.group);cfg=c;if(!c.enabled){old=store;store=nullptr;}else if(tmp){store=tmp;tmp=nullptr;}if(identity&&store)memset(store,0,sizeof(Store));if(identity||!cfg.enabled||!cfg.ip)online=false;if(store&&!cfg.ip)for(auto &e:store->rows){if(e.status==QUEUED)e.status=EXPIRED;e.ackPending=false;}stamp++;}
 free(old);free(tmp);saving.clear();return ok;
}
Summary summary(){uint32_t now=millis();Lock g;expire(now);Summary s{store!=nullptr,online,0,0,stamp,incoming,dropped};if(store)for(auto &e:store->rows){if(e.status!=EMPTY)s.count++;if(e.status==QUEUED)s.pending++;}return s;}
bool item(unsigned index,Entry& out){Lock g;if(!store||index>=CAP)return false;uint32_t bound=UINT32_MAX;const Entry* found=nullptr;for(unsigned k=0;k<=index;k++){found=nullptr;for(auto &e:store->rows)if(e.status!=EMPTY&&e.seq<bound&&(!found||e.seq>found->seq))found=&e;if(!found)return false;bound=found->seq;}out=*found;return true;}
bool send(const char* to,const char* text){if(!nameOK(to)||!textOK(text)||W4BOta::state()!=W4BOta::Idle)return false;uint32_t now=millis(),id=esp_random();if(!id)id=1;Lock g;if(!cfg.enabled||!cfg.ip||!store||!strcmp(cfg.node,to))return false;expire(now);unsigned n=0;for(auto&e:store->rows)if(e.status==QUEUED)n++;if(n>=PENDING)return false;Entry* e=slot();if(!e)return false;put(*e,QUEUED,id,to,text,now);return true;}
bool clear(){if(W4BOta::state()!=W4BOta::Idle)return false;Lock g;if(store){memset(store,0,sizeof(Store));stamp++;}return true;}
const char* statusName(Status s){switch(s){case QUEUED:return "En cola";case PUBLISHED:return "Publicado";case DELIVERED:return "Acuse nodo";case NO_ACK:return "Sin acuse";case EXPIRED:return "Vencido";case RECEIVED:return "Recibido IP";case DMR_EVENT:return "Datos DMR";default:return "-";}}
void observeDmr(bool network,uint32_t src,uint32_t dst,bool group,uint8_t dpf,uint8_t blocks){
 {Lock g;if(!cfg.enabled||!cfg.monitor||!store)return;}
 char peer[17],body[85];snprintf(peer,sizeof(peer),"%lu",(unsigned long)src);snprintf(body,sizeof(body),"%s > %s %lu / DPF %u / %u bloques",network?"RED":"RF",group?"TG":"ID",(unsigned long)dst,dpf,blocks);
 uint32_t now=millis();Lock g;if(!store||!cfg.enabled||!cfg.monitor)return;for(auto&e:store->rows)if(e.status==DMR_EVENT&&now-e.ms<2000&&!strcmp(e.peer,peer)&&!strcmp(e.text,body))return;Entry* e=slot();if(e)put(*e,DMR_EVENT,0,peer,body,now);else dropped++;
}
bool mqttReceive(const char* topic,const uint8_t* payload,unsigned len){
 if(strncmp(topic,PREFIX,sizeof(PREFIX)-1))return false; // never feed a messaging packet to command parser
 auto c=config();char expected[64];topicFor(expected,sizeof(expected),c,c.node);if(!c.enabled||!c.ip||strcmp(topic,expected)||W4BOta::state()!=W4BOta::Idle)return true;
 Wire w{};if(!decode(payload,len,w)||!strcmp(w.from,c.node))return true;
 uint32_t now=millis();Lock g;if(!store||!cfg.enabled||!cfg.ip||strcmp(cfg.node,c.node)||strcmp(cfg.group,c.group))return true;
 if(w.ack){for(auto&e:store->rows)if(e.id==w.id&&!strcmp(e.peer,w.from)&&(e.status==PUBLISHED||e.status==NO_ACK)){e.status=DELIVERED;stamp++;break;}return true;}
 for(auto&e:store->rows)if(e.status==RECEIVED&&e.id==w.id&&!strcmp(e.peer,w.from)){e.ackPending=true;return true;}
 Entry* e=slot();if(!e){dropped++;stamp++;return true;}put(*e,RECEIVED,w.id,w.from,w.text,now);e->ackPending=true;incoming++;return true;
}
void mqttService(PubSubClient& client,bool connected){
 static char subscribed[64]{};static uint32_t retryAt=0,publishAt=0;
 if(!connected){subscribed[0]=0;Lock g;if(online){online=false;stamp++;}return;}
 auto c=config();char desired[64]{};if(c.enabled&&c.ip)topicFor(desired,sizeof(desired),c,c.node);
 if(!desired[0]&&!subscribed[0])return;
 if(busy())return;
 uint32_t now=millis();
 if(strcmp(desired,subscribed)){
  if(retryAt&&now-retryAt<1000)return;retryAt=now;
  if(subscribed[0]){client.unsubscribe(subscribed);subscribed[0]=0;}
  if(desired[0]&&client.subscribe(desired))strlcpy(subscribed,desired,sizeof(subscribed));
 }
 bool ready=desired[0]&&!strcmp(desired,subscribed);Wire w{};char dst[MSG_NAME_MAX+1]{};uint32_t seq=0;
 {Lock g;ready=ready&&store;if(online!=ready){online=ready;stamp++;}if(!ready||!store||!cfg.enabled||!cfg.ip||strcmp(c.node,cfg.node)||strcmp(c.group,cfg.group))return;expire(now);
  Entry* e=nullptr;for(auto& x:store->rows)if(x.status==RECEIVED&&x.ackPending){e=&x;break;}
  if(!e)for(auto& x:store->rows)if(x.status==QUEUED&&(!e||x.seq<e->seq))e=&x;
  if(!e)return;seq=e->seq;w.ack=e->status==RECEIVED;w.id=e->id;strlcpy(w.from,c.node,sizeof(w.from));strlcpy(w.text,e->text,sizeof(w.text));strlcpy(dst,e->peer,sizeof(dst));}
 if(publishAt&&now-publishAt<500)return;publishAt=now;
 char out[MSG_WIRE_MAX],target[64];topicFor(target,sizeof(target),c,dst);if(busy()||!encode(out,sizeof(out),w)||!client.publish(target,out,false))return;
 {Lock g;if(store&&!strcmp(cfg.node,c.node)&&!strcmp(cfg.group,c.group))for(auto&e:store->rows)if(e.seq==seq&&e.id==w.id&&!strcmp(e.peer,dst)){if(w.ack)e.ackPending=false;else if(e.status==QUEUED){e.status=PUBLISHED;e.ms=now;stamp++;}break;}}
}
}
