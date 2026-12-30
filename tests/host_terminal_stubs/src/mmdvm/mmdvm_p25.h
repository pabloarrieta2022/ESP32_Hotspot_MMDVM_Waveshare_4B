#pragma once
#include <stdint.h>
struct p25HostLink {struct {uint32_t reflId=0;} s;bool linked()const{return false;}bool pendingChange()const{return false;}};
inline p25HostLink p25Link;
