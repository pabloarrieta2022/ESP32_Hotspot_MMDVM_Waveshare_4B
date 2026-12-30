#pragma once
#define WL_CONNECTED 3
struct MockWiFi {int connected=0;int status(){return connected;}};
extern MockWiFi WiFi;
