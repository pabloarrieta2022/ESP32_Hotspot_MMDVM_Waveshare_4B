#pragma once
#include <stdint.h>
// Pure camera policy, shared by LCD and host tests. No allocation or clock access.
namespace W4BUI {
enum GlobeMotion:uint8_t {MOTION_STATIC,MOTION_SMART,MOTION_CONTINUOUS,MOTION_COUNT};
enum GlobeTap:uint8_t {TAP_NONE,TAP_HOME,TAP_LEFT,TAP_RIGHT,TAP_UP,TAP_DOWN};
inline GlobeTap globeTap(int x,int y){
 int dx=x-240,dy=y-209,ax=dx<0?-dx:dx,ay=dy<0?-dy:dy;
 if(ax>160||ay>160||dx*dx+dy*dy>160*160)return TAP_NONE;
 if(dx*dx+dy*dy<=48*48)return TAP_HOME;
 if(ax>=ay)return dx<0?TAP_LEFT:TAP_RIGHT;
 return dy<0?TAP_UP:TAP_DOWN;
}
struct CameraDecision{bool home,spin;};
inline CameraDecision cameraDecision(uint8_t motion,bool hold,bool manualSpin,bool manualHome){
 if(manualSpin)return {false,true};
 if(manualHome||motion==MOTION_STATIC)return {true,false};
 return {!hold&&motion==MOTION_SMART,!hold&&motion==MOTION_CONTINUOUS};
}
}
