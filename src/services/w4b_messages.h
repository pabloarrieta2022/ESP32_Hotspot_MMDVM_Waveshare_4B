#pragma once
#include "src/services/w4b_message_wire.h"
namespace W4BMsg {
enum Status:uint8_t {EMPTY,QUEUED,PUBLISHED,DELIVERED,NO_ACK,EXPIRED,RECEIVED,DMR_EVENT};
struct Config {uint8_t version,enabled,ip,monitor,alert;char node[MSG_NAME_MAX+1],group[MSG_NAME_MAX+1];};
struct Entry {uint32_t id,seq,ms;Status status;bool ackPending;char peer[MSG_NAME_MAX+1],text[MSG_TEXT_MAX+1];};
struct Summary {bool ready,connected;uint8_t count,pending;uint32_t stamp,incoming,dropped;};
struct Broker {uint8_t enabled;uint16_t port;char host[65],user[49],password[65];};
bool brokerConfig(Broker& b,bool& pending);
bool stageBroker(const Broker& b);
bool cancelBroker();
void applyBrokerOnBoot();
void begin();
Config config();
bool save(Config c);
Summary summary();
bool item(unsigned index,Entry& e);
bool send(const char* to,const char* text);
bool clear();
const char* statusName(Status s);
void observeDmr(bool network,uint32_t src,uint32_t dst,bool group,uint8_t dpf,uint8_t blocks);
class Transport; // implemented against existing MQTT task only
}
class PubSubClient;
namespace W4BMsg {
bool mqttReceive(const char* topic,const uint8_t* payload,unsigned len);
void mqttService(PubSubClient& client,bool connected);
}
