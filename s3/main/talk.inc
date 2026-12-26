#include <stdatomic.h>
#include "nvs.h"
#define TALK_MAX 240000
static uint8_t *speech;
static atomic_bool draining;
static atomic_int total,received,played;
static atomic_bool audible=true;
static nvs_handle_t prefs;
static void talk_init(void){
 speech=heap_caps_malloc(TALK_MAX,MALLOC_CAP_SPIRAM);
 uint8_t on=1;
 if(nvs_open("talk",NVS_READWRITE,&prefs)==ESP_OK)nvs_get_u8(prefs,"on",&on);
 audible=on!=0;
}
bool board_sound(void){return audible;}
bool board_quiet(void){return atomic_exchange(&total,0)!=0;}
void board_sound_set(bool on){
 audible=on;if(!on)board_quiet();
 if(prefs){nvs_set_u8(prefs,"on",on);nvs_commit(prefs);}
}
static bool accept_audio(uint32_t off,const uint8_t *data,size_t len){
 if(!speech||voice_busy||!audible)return false;
 if(len==0){
  if(off==0){board_quiet();return true;}
  if(draining||total||off>TALK_MAX)return false;
  received=played=0;total=off;return true;
 }
 if(!total||off!=received||off+len>total)return false;
 memcpy(speech+off,data,len);received=off+len;return true;
}
static void play_audio(i2s_chan_handle_t tx){
 int16_t buf[512];int idle=0;
 while(total&&!voice_busy&&audible){
  int k=played,n=received-k;
  if(n<128&&received<total){if(++idle>300)break;wait_ms(10);continue;}
  if(n<=0)break;
  idle=0;if(n>128)n=128;
  for(int j=0;j<n;j++){
   int u=255-speech[k+j],a=(((u&15)*8+132)<<((u>>4)&7))-132;
   for(int h=0;h<4;h++)buf[4*j+h]=(u&128?-a:a)*4/5;
  }
  size_t wrote=0;
  speaker_ok=i2s_channel_write(tx,buf,n*8,&wrote,150)==ESP_OK&&wrote==n*8;
  if(!speaker_ok)break;
  played=k+n;
 }
 wait_ms(26);board_quiet();
}
static void talk_loop(void *arg){
 int last=0,idle=0;
 for(;;){
  wait_ms(20);
  if(!total){idle=last=0;if(tone>=0)chirp();continue;}
  if(received!=last){last=received;idle=0;}
  if(++idle>200||voice_busy||!audible){board_quiet();continue;}
  if(received>=8000||received==total){
   draining=true;chirp();board_quiet();draining=false;
  }
 }
}
