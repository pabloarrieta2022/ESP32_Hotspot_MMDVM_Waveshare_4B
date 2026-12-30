#pragma once
#include <stdint.h>
struct nxdnHostLink {struct {uint32_t reflId=0;} s;bool linked()const{return false;}bool pendingChange()const{return false;}};
inline nxdnHostLink nxdnLink;
