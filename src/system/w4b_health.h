#pragma once
#include <stdint.h>
namespace W4BHealth {
enum Activity:uint8_t{IDLE=0,BOOT=1,PTT=2,OTA=3,PCM=4};
enum Task:uint8_t{MAIN=0,LCD=1,WEB=2,AUDIO=3,WEATHER=4,TASK_COUNT=5};
struct Checkpoint{uint32_t magic,uptime,heap,block,dma,psram;uint8_t activity,step;char version[48];};
struct ResetReport {uint32_t reason,boots;Checkpoint last,fault;uint32_t faultReason,coreDumpBytes;};
struct Slots {int8_t running,boot;uint8_t state[2];char version[2][48];};
void begin();
void poll();
void checkpoint(Activity,uint8_t);
void stackSample(Task);
uint32_t stackMin(Task);
ResetReport resetReport();
Slots slots();
const char* reasonName(uint32_t);
const char* activityName(uint8_t);
const char* stateName(uint8_t);
}
