// T-Watch S3 board layer: touch, backlight, vibration, microphone, command mailbox, screenshots.
#include <math.h>
#include <sys/time.h>
#include "model.h"
#include "esp_timer.h"
#include "esp_heap_caps.h"
#include "driver/ledc.h"
#include "driver/i2s_pdm.h"
#include "freertos/queue.h"
#define VOICE_CAP (60*8000)
static i2c_master_dev_handle_t haptic,pmic;
static QueueHandle_t touches,buzzes;
static SemaphoreHandle_t mail_lock,mail_done;
static TaskHandle_t touch_task;
static volatile bool tp;
static volatile int frames,taps,link_state,battery=-1,usb_in;
static char mail[1025],answer_text[1000];
static volatile int mail_len;
// Frame statistics: longest gap and average over the last run of consecutive frames.
static volatile int fps10,worst_us;
static int64_t run_start,last_frame;static int run_n,run_worst;
// Voice: 4-bit ADPCM in PSRAM so 30 s fits and transfers quickly.
static uint8_t *voice_buf;
static volatile int voice_live,voice_len,voice_id,level,voice_busy;
static volatile bool recording,voice_keep;
static TaskHandle_t voice_task;
static uint8_t *shot;static volatile int shot_state;

uint32_t board_ms(void){return esp_timer_get_time()/1000;}
void send_band(int x,int y,int w,int h,uint16_t *buf){
 if(shot_state==2&&w==240&&shot)memcpy(shot+y*480,buf,w*h*2);
 OK(esp_lcd_panel_draw_bitmap(lcd,x,y,x+w,y+h,buf)); // waits for the previous band, then queues this one
}
void did_draw(void){
 OK(esp_lcd_panel_io_tx_param(io,-1,NULL,0));
 int64_t t=esp_timer_get_time();int gap=t-last_frame;last_frame=t;frames++;
 if(gap>90000){run_start=t;run_n=0;run_worst=0;}
 else{run_n++;if(gap>run_worst)run_worst=gap;if(run_n>=10){fps10=run_n*10000000LL/(t-run_start);worst_us=run_worst;}if(run_n>=120){run_start=t;run_n=0;run_worst=0;}}
 if(shot_state==2)shot_state=3;
}
bool board_touch(TouchEvent *e){return xQueueReceive(touches,e,0)==pdTRUE;}
#include "chime.inc"
static volatile int presses,charging;
void board_state(Board *b){b->link=link_state;b->battery=battery;b->usb=usb_in;b->presses=presses;b->charging=charging;}
void board_buzz(int e){uint8_t v=e;xQueueSend(buzzes,&v,0);}
void board_light(int l){
 static bool disp_off;
 if(l<=0){
  ledc_set_duty(LEDC_LOW_SPEED_MODE,LEDC_CHANNEL_0,0);
  ledc_update_duty(LEDC_LOW_SPEED_MODE,LEDC_CHANNEL_0);
  if(!disp_off){disp_off=true;esp_lcd_panel_disp_on_off(lcd,false);}
  return;
 }
 if(disp_off){disp_off=false;esp_lcd_panel_disp_on_off(lcd,true);}
 ledc_set_duty(LEDC_LOW_SPEED_MODE,LEDC_CHANNEL_0,l*l*1023/65025);
 ledc_update_duty(LEDC_LOW_SPEED_MODE,LEDC_CHANNEL_0);
}
int board_take_command(char *b,int cap){
 if(shot_state==1){shot_state=2;halo_damage_all_c();}
 int n=mail_len;if(!n)return 0;
 memcpy(b,mail,n);b[n]=0;mail_len=0;return n;
}
void board_reply(const char *t){strlcpy(answer_text,t,sizeof answer_text);xSemaphoreGive(mail_done);}

static void IRAM_ATTR notify_touch(void *arg){
 BaseType_t wake=pdFALSE;vTaskNotifyGiveFromISR(touch_task,&wake);if(wake)portYIELD_FROM_ISR();
}
static void read_touch(void *arg){
 bool held=false,palm=false,palmSent=false;int x=0,y=0,lost=0;uint32_t palmAt=0;
 for(;;){
  ulTaskNotifyTake(pdTRUE,pdMS_TO_TICKS(held||palm?8:200));
  uint8_t reg=2,b[5]={0};
  tp=i2c_master_transmit_receive(touch,&reg,1,b,5,40)==ESP_OK;
  if(!tp){if(!(held||palm)||++lost<10)continue;}else lost=0;
  int cnt=tp?(b[0]&15):0;
  if(cnt>=2){
   uint32_t ms=board_ms();
   if(!palm){palm=true;palmSent=false;palmAt=ms;}
   if(held){TouchEvent e={2,x,y,ms};xQueueSend(touches,&e,pdMS_TO_TICKS(50));held=false;}
   if(!palmSent){palmSent=true;TouchEvent e={5,120,120,ms};xQueueSend(touches,&e,pdMS_TO_TICKS(50));}
   continue;
  }
  if(palm){if(cnt==0)palm=false;continue;}
  bool down=tp&&cnt==1&&(b[1]>>6)!=1;
  if(!held&&!down)continue;
  if(down){x=((b[1]&15)<<8)|b[2];y=((b[3]&15)<<8)|b[4];if(x>239)x=239;if(y>239)y=239;}
  TouchEvent e={down?held?1:0:2,x,y,board_ms()};
  xQueueSend(touches,&e,e.kind==1?0:pdMS_TO_TICKS(50));
  if(e.kind==2)taps++;
  held=down;
 }
}
static bool put(i2c_master_dev_handle_t d,uint8_t r,uint8_t v){uint8_t b[]={r,v};return i2c_master_transmit(d,b,2,50)==ESP_OK;}
static uint8_t get(i2c_master_dev_handle_t d,uint8_t r){uint8_t v=0;i2c_master_transmit_receive(d,&r,1,&v,1,50);return v;}
#include "key.inc"
static void slow_io(void *arg){

 put(haptic,1,0);put(haptic,0x1a,get(haptic,0x1a)|0x80);put(haptic,3,6); // LRA library
 put(pmic,0x68,get(pmic,0x68)|1);put(pmic,0x18,get(pmic,0x18)|8);
 for(;;){
  uint8_t s=get(pmic,0),p=get(pmic,0xa4);

  int phase=get(pmic,1)&7;charging=phase>=1&&phase<=3;
  
  usb_in=s>>5&1;battery=(s&8)&&p<=100?p:-1;
  uint8_t e;
  if(xQueueReceive(buzzes,&e,pdMS_TO_TICKS(120))==pdTRUE){put(haptic,4,e);put(haptic,5,0);put(haptic,12,1);}
 }
}
// BMA423 motion sensor, plain acceleration at 25 reads per second.
static i2c_master_dev_handle_t imu;static volatile bool imu_ok;static volatile float imu_g[3];
static void motion(void *arg){
 put(imu,0x7c,0);wait_ms(2);put(imu,0x40,0xa8);put(imu,0x41,1);put(imu,0x7d,4);wait_ms(50);
 for(;;){
  uint8_t r=0x12,b[6];
  if(i2c_master_transmit_receive(imu,&r,1,b,6,50)==ESP_OK){for(int i=0;i<3;i++)imu_g[i]=(int16_t)(b[2*i]|b[2*i+1]<<8)/8192.f;imu_ok=true;}
  wait_ms(40);
 }
}
bool board_motion(float *g){if(!imu_ok)return false;for(int i=0;i<3;i++)g[i]=imu_g[i];return true;}
static int adpcm(int16_t s,int *pred,int *idx){
 static const int16_t st[89]={7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
 static const int8_t ix[8]={-1,-1,-1,-1,2,4,6,8};
 int step=st[*idx],d=s-*pred,c=0,v=step>>3;
 if(d<0){c=8;d=-d;}
 if(d>=step){c|=4;d-=step;v+=step;}
 if(d>=step>>1){c|=2;d-=step>>1;v+=step>>1;}
 if(d>=step>>2){c|=1;v+=step>>2;}
 int p=*pred+(c&8?-v:v);*pred=p>32767?32767:p<-32768?-32768:p;
 int i=*idx+ix[c&7];*idx=i<0?0:i>88?88:i;return c;
}
static void voice_loop(void *arg){
 static int16_t pcm[256];
 for(;;){
  ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
  // The microphone is only powered and read while the finger is down.
  i2s_chan_handle_t ch=NULL;
  i2s_chan_config_t cc=I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0,I2S_ROLE_MASTER);
  i2s_pdm_rx_config_t pc={.clk_cfg=I2S_PDM_RX_CLK_DEFAULT_CONFIG(16000),.slot_cfg=I2S_PDM_RX_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_MONO),.gpio_cfg={.clk=44,.din=47}};
  bool ok=i2s_new_channel(&cc,NULL,&ch)==ESP_OK&&i2s_channel_init_pdm_rx_mode(ch,&pc)==ESP_OK&&i2s_channel_enable(ch)==ESP_OK;
  int pred=0,idx=0,n=0,skip=8,reads=0;float dc=0,env=0;
  while(ok&&recording&&n<VOICE_CAP){
   size_t got=0;
   if(i2s_channel_read(ch,pcm,sizeof pcm,&got,100)!=ESP_OK)continue;
   if((++reads&7)==0)vTaskDelay(1);
   if(skip){skip--;for(int i=0;i<got/2;i++)dc+=(pcm[i]-dc)*.02f;continue;}
   float peak=0;
   for(int i=0;i+1<got/2&&n<VOICE_CAP;i+=2){
    int c=0;
    for(int k=0;k<2;k++){
     dc+=(pcm[i+k]-dc)*.002f;float v=(pcm[i+k]-dc)*6;
     v=v>32767?32767:v<-32768?-32768:v;if(fabsf(v)>peak)peak=fabsf(v);
     c|=adpcm(v,&pred,&idx)<<(4*k);
    }
    voice_buf[n++]=c;
   }
   voice_live=n;
   env=peak>env?peak:env*.82f;
   float db=env>60?20*log10f(env/60)/54:0;level=db>1?255:db*255;
  }
  if(ch){i2s_channel_disable(ch);i2s_del_channel(ch);}
  level=0;
  while(recording)vTaskDelay(1);
  if(voice_keep&&n>4000){voice_len=n;voice_id++;}
  voice_live=0;voice_busy=0;
 }
}
bool board_voice_start(void){
 if(!voice_buf||voice_busy)return false;
 voice_live=0;voice_busy=1;voice_len=0;voice_keep=false;recording=true;xTaskNotifyGive(voice_task);return true;
}
void board_voice_stop(bool keep){voice_keep=keep;recording=false;}
int board_voice_level(void){return level;}

static void board_begin(void){
 talk_init();xTaskCreatePinnedToCore(talk_loop,"talk",6144,NULL,4,NULL,0);
 touches=xQueueCreate(48,sizeof(TouchEvent));buzzes=xQueueCreate(4,1);
 mail_lock=xSemaphoreCreateMutex();mail_done=xSemaphoreCreateBinary();
 voice_buf=heap_caps_malloc(VOICE_CAP,MALLOC_CAP_SPIRAM);shot=heap_caps_malloc(115200,MALLOC_CAP_SPIRAM);
 ledc_timer_config_t t={.speed_mode=LEDC_LOW_SPEED_MODE,.duty_resolution=LEDC_TIMER_10_BIT,.timer_num=LEDC_TIMER_0,.freq_hz=20000,.clk_cfg=LEDC_AUTO_CLK};
 ledc_channel_config_t c={.gpio_num=45,.speed_mode=LEDC_LOW_SPEED_MODE,.channel=LEDC_CHANNEL_0,.timer_sel=LEDC_TIMER_0,.duty=0};
 OK(ledc_timer_config(&t));OK(ledc_channel_config(&c));
 uint8_t mode[]={0xa4,1};OK(i2c_master_transmit(touch,mode,2,100));
 gpio_config_t g={.pin_bit_mask=1ULL<<16,.mode=GPIO_MODE_INPUT,.pull_up_en=GPIO_PULLUP_ENABLE,.intr_type=GPIO_INTR_NEGEDGE};
 OK(gpio_config(&g));OK(gpio_install_isr_service(0));
 if(xTaskCreatePinnedToCore(read_touch,"touch",4096,NULL,10,&touch_task,0)!=pdPASS)abort();
 OK(gpio_isr_handler_add(16,notify_touch,NULL));
 xTaskCreatePinnedToCore(key_loop,"keys",3072,NULL,4,NULL,0);
 xTaskCreatePinnedToCore(slow_io,"slow_io",3072,NULL,2,NULL,0);
 if(i2c_master_probe(buses[0],0x19,50)==ESP_OK){imu=device(0,10,11,0x19);if(get(imu,0)==0x13)xTaskCreatePinnedToCore(motion,"motion",3072,NULL,2,NULL,0);}
 xTaskCreatePinnedToCore(voice_loop,"voice",6144,NULL,5,&voice_task,0);
}
// Control service 0x2310. Text commands go to the interface; the rest is handled here.
static esp_err_t remote(const esp_iris_rpc_request_t *r,uint8_t *out,size_t cap,size_t *sz,void *ctx){
 const uint8_t *p=r->payload;size_t n=r->payload_size;
 if(!n||n>1024||cap<1000)return ESP_ERR_INVALID_ARG;
 uint32_t v=0;if(n>=5)memcpy(&v,p+1,4);
 if(p[0]=='Y'&&n>=5){out[0]=accept_audio(v,p+5,n-5);*sz=1;return ESP_OK;}
 if(p[0]=='T'&&n==5){struct timeval t={.tv_sec=v};settimeofday(&t,NULL);*sz=0;return ESP_OK;}
 if(p[0]=='W'&&n==5){
  int available=voice_live;
  if(!recording||!voice_buf||v>=available){*sz=0;return ESP_OK;}
  size_t k=available-v;if(k>1000)k=1000;memcpy(out,voice_buf+v,k);*sz=k;return ESP_OK;
 }
 if(p[0]=='V'&&n==5){ // voice bytes from offset
  if(!voice_buf||v>voice_len)return ESP_ERR_INVALID_ARG;
  size_t k=voice_len-v;if(k>1000)k=1000;memcpy(out,voice_buf+v,k);*sz=k;return ESP_OK;
 }
 if(p[0]=='F'&&n==1){if(!shot)return ESP_ERR_NO_MEM;shot_state=1;for(int i=0;i<40&&shot_state!=3;i++)wait_ms(10);*sz=0;return shot_state==3?ESP_OK:ESP_ERR_TIMEOUT;}
 if(p[0]=='F'&&n==5){if(!shot||v>=115200)return ESP_ERR_INVALID_ARG;size_t k=115200-v;if(k>1000)k=1000;memcpy(out,shot+v,k);*sz=k;return ESP_OK;}
 if(p[0]=='I'&&n>=6&&(n-1)%5==0){ // scripted touches for self-test: kind,x,y,delay_ms(u16)
  for(size_t i=1;i<n;i+=5){if(p[i]>5)return ESP_ERR_INVALID_ARG;TouchEvent e={p[i],p[i+1],p[i+2],0};int d=p[i+3]|p[i+4]<<8;if(d)wait_ms(d>400?400:d);e.ms=board_ms();xQueueSend(touches,&e,10);}
  *sz=0;return ESP_OK;
 }
 if(xSemaphoreTake(mail_lock,pdMS_TO_TICKS(800))!=pdTRUE)return ESP_ERR_TIMEOUT;
 xSemaphoreTake(mail_done,0);
 memcpy(mail,p,n);mail_len=n;
 esp_err_t e=xSemaphoreTake(mail_done,pdMS_TO_TICKS(700))==pdTRUE?ESP_OK:ESP_ERR_TIMEOUT;
 if(e==ESP_OK){
  if(p[0]=='?'){
   esp_ota_img_states_t st=ESP_OTA_IMG_UNDEFINED;esp_ota_get_state_partition(esp_ota_get_running_partition(),&st);
   *sz=snprintf((char*)out,cap,"{%s,\"valid\":%d,\"slot\":\"%s\",\"fps\":%.1f,\"worst_ms\":%.1f,\"frames\":%d,\"taps\":%d,\"touch\":%d,\"battery\":%d,\"usb\":%d,\"heap\":%u,\"psram\":%u,\"g\":[%.2f,%.2f,%.2f],\"live_bytes\":%d,\"amp\":%d,\"amp_test\":%d,\"speaker\":%d,\"sound\":%d,\"talk\":%d,\"played\":%d,\"presses\":%d,\"note\":[%d,%d,%d]}",answer_text,st==ESP_OTA_IMG_VALID,esp_ota_get_running_partition()->label,fps10/10.,worst_us/1000.,frames,taps,tp,battery,usb_in,(unsigned)esp_get_free_heap_size()-(unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM),(unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM),imu_g[0],imu_g[1],imu_g[2],voice_live,amp_on,amp_test,speaker_ok,(int)audible,(int)total,(int)played,presses,voice_id,voice_len,voice_busy);
  }else *sz=strlcpy((char*)out,answer_text,cap);
 }
 xSemaphoreGive(mail_lock);return e;
}
