#pragma once
#include <string>
#include <vector>
class PubSubClient {public:std::string sub,topic,payload;unsigned publishes=0;bool fail=false;bool subscribe(const char*s){sub=s;return !fail;}bool unsubscribe(const char*){sub.clear();return true;}bool publish(const char*t,const char*p,bool retained){if(fail||retained)return false;topic=t;payload=p;publishes++;return true;}};
