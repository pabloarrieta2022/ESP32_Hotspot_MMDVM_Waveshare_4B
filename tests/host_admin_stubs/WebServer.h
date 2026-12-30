#pragma once
#include "Arduino.h"
#include <functional>
#include <map>
enum {HTTP_POST};
struct WebServer{
 std::map<std::string,String> args;
 std::map<std::string,std::function<void()>> callbacks;
 int code=0;String body;
 bool hasArg(const char*k){return args.count(k);}
 String arg(const char*k){return hasArg(k)?args[k]:String();}
 void send(int c,const char*,const String&b){code=c;body=b;}
 void on(const char*p,int,std::function<void()>cb){callbacks[p]=cb;}
};
