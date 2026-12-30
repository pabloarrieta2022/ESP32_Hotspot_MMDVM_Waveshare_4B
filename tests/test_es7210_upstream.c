#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "es7210_adc.h"
static uint8_t regs[256];
static unsigned reads,writes;
static bool opened=true,fail=false;
static bool is_open(const audio_codec_ctrl_if_t* x){return opened;}
static int read_reg(const audio_codec_ctrl_if_t*x,int r,int rl,void*d,int n){
 assert(rl==1&&n==1&&r>=0&&r<256);++reads;
 if(fail)return ESP_CODEC_DEV_READ_FAIL;
 *(uint8_t*)d=regs[r];return 0;
}
static int write_reg(const audio_codec_ctrl_if_t*x,int r,int rl,void*d,int n){
 assert(rl==1&&n==1&&r>=0&&r<256);++writes;
 if(fail)return ESP_CODEC_DEV_WRITE_FAIL;
 regs[r]=*(uint8_t*)d;return 0;
}
int main(void){
 const audio_codec_ctrl_if_t ctrl={NULL,is_open,read_reg,write_reg,NULL};
 es7210_codec_cfg_t cfg={.ctrl_if=&ctrl,.master_mode=false,.mic_selected=ES7210_SEL_MIC1|ES7210_SEL_MIC2,.mclk_src=ES7210_MCLK_FROM_PAD,.mclk_div=256};
 esp_codec_dev_sample_info_t fs={.sample_rate=16000,.bits_per_sample=16,.channel=2,.channel_mask=3,.mclk_multiple=256};
 opened=false;assert(!es7210_codec_new(&cfg));opened=true;fail=true;assert(!es7210_codec_new(&cfg));fail=false;
 for(int i=0;i<3;i++){
  regs[0x14]=3;regs[0x15]=3;
  const audio_codec_if_t*h=es7210_codec_new(&cfg);assert(h);
  assert(!h->set_fs(h,&fs));assert(!h->enable(h,true));assert(!h->set_mic_gain(h,30.0f));assert(!h->mute_mic(h,false));
  assert(regs[0x40]==0x43&&(regs[0x11]&0x63)==0x60&&regs[0x12]==0);
  assert((regs[0x43]&0x1f)==0x1a&&(regs[0x44]&0x1f)==0x1a&&!(regs[0x45]&0x10)&&!(regs[0x46]&0x10));
  assert(!(regs[0x14]&3)&&!(regs[0x15]&3)&&regs[0x4b]==0&&regs[0x4c]==0xff);
  assert(!audio_codec_delete_codec_if(h));assert(regs[0x40]==0xc0&&regs[0x06]==7&&regs[0x4b]==0xff);
 }
 printf("PASS: original ES7210 driver on simulated I2C: 3 start/stop cycles, register format/gain/mute, failure path (%u reads, %u writes)\n",reads,writes);
}
