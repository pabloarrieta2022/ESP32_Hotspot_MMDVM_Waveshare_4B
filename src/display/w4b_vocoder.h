#pragma once
#include <stdint.h>
#include <stddef.h>
// Native speech engine. Only the audio worker may call these functions.
namespace W4BVocoder {
struct State;
State* create(unsigned codec,bool encode);
void destroy(State*);
unsigned decode(State*,const uint8_t* frame,int16_t out[320]);
bool encode(State*,const int16_t in[160],uint8_t out[16]);
unsigned bytes(unsigned codec);
}
