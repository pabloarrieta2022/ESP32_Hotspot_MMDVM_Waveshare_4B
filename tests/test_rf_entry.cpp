#include "src/display/w4b_rf_entry.h"
#include "src/display/w4b_audio_gain.h"
#include <cassert>
#include <cstring>
#include <cstdio>
int main(){
 using namespace W4BRfEntry;
 uint32_t v=0;char b[24];
 assert(parseMHz("434.300",v)&&v==434300000);
 assert(parseMHz("145,5625",v)&&v==145562500);
 assert(parseMHz("430.000001",v)&&v==430000001);
 formatMHz(v,b,sizeof b);assert(!strcmp(b,"430.000001"));
 assert(parseMHz("10",v)&&v==MIN_HZ);assert(!adjust(v,3,false));
 assert(parseMHz("2000.000000",v)&&v==MAX_HZ);assert(!adjust(v,3,true));
 assert(!parseMHz("2000.000001",v));assert(!parseMHz("9.999999",v));
 assert(!parseMHz("434.3000001",v));assert(!parseMHz("434.",v));
 assert(!parseMHz(".4",v));assert(!parseMHz("434..3",v));
 assert(!parseMHz("434.3MHz",v));assert(!parseMHz("-434.3",v));assert(!parseMHz("999999999999",v));
 assert(parseMHz("434.300",v));assert(adjust(v,3,true)&&v==434312500);
 assert(adjust(v,2,false)&&v==434306250);assert(!adjust(v,STEP_COUNT,true));
 assert(W4BAudioGain::codec(0)==0&&W4BAudioGain::codec(100)==100);
 assert(W4BAudioGain::amplitude(100)>20000&&W4BAudioGain::amplitude(100)*128/104<32768&&W4BAudioGain::amplitude(50)==11000);
 assert(W4BAudioGain::saturate(40000)==32767&&W4BAudioGain::saturate(-40000)==-32768);
 puts("PASS: MHz conversion, tuning steps, limits and bounded PCM/codec gain");
}
