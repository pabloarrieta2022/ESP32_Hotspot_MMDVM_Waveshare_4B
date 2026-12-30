#pragma once
#include <cstdint>
#include <cstddef>
#include <cassert>
#include <vector>
struct MockWire {
 uint8_t reg[256]={},ptr=0; bool fail=false; unsigned reads=0; std::vector<uint8_t> tx;std::vector<uint8_t> writes;
 void beginTransmission(uint8_t a){assert(a==0x34);tx.clear();}
 size_t write(uint8_t x){tx.push_back(x);return 1;}
 int endTransmission(bool stop=true){if(fail)return 4;assert(tx.size()>=1&&tx.size()<=2);ptr=tx[0];if(tx.size()==2){assert(stop);reg[ptr]=tx[1];writes.push_back(ptr);}return 0;}
 size_t requestFrom(uint8_t a,size_t n){assert(a==0x34);++reads;return fail?0:n;}
 int read(){return reg[ptr++];}
};
extern MockWire Wire;
