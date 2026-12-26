#include "driver/i2s_std.h"
static volatile int tone=-1,speaker_ok;
static volatile int amp_on,amp_test;
static bool amp_power(bool on){
 uint8_t reg=0x90,v;
 if(i2c_master_transmit_receive(pmic,&reg,1,&v,1,50)!=ESP_OK)return false;
 uint8_t enable[]={reg,on?(v|128):(v&127)};
 if(on){
  uint8_t voltage[]={0x99,28}; // AXP2101 DLDO1, 3300 mV
  if(i2c_master_transmit(pmic,voltage,2,50)!=ESP_OK)return false;
 }
 if(i2c_master_transmit(pmic,enable,2,50)!=ESP_OK)return false;
 wait_ms(on?30:2);
 if(i2c_master_transmit_receive(pmic,&reg,1,&v,1,50)!=ESP_OK)return false;
 amp_on=(v>>7)&1;
 return amp_on==on;
}
static void chirp(void);
#include "talk.inc"
void board_chirp(int i){tone=i;}
static void chirp(void){
 int i=tone;tone=-1;
 if(voice_busy||!audible||(!draining&&(i<0||i>4)))return;
 static const int hz[]={392,330,440,294,262};
 i2s_chan_handle_t tx=NULL;
 i2s_chan_config_t cc=I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_1,I2S_ROLE_MASTER);
 cc.auto_clear=true;cc.dma_frame_num=128;cc.dma_desc_num=3;
 i2s_std_config_t cfg={.clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(16000),
 .slot_cfg=I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_STEREO),
 .gpio_cfg={.mclk=-1,.bclk=48,.ws=15,.dout=46,.din=-1}};
 if(i2s_new_channel(&cc,&tx,NULL)!=ESP_OK)return;
 if(i2s_channel_init_std_mode(tx,&cfg)==ESP_OK&&i2s_channel_enable(tx)==ESP_OK){
  amp_test=amp_power(true);
  static int16_t pcm[256];size_t written;
  if(draining)play_audio(tx);else for(int n=0;n<16;n++){
   for(int a=0;a<128;a++){
    int k=n*128+a;float t=k/1600.f;
    pcm[a*2]=pcm[a*2+1]=k<1600?1400*sinf(3.14159f*t)*sinf(.000392699f*k*(hz[i]+40*(1-t))):0;
   }
   speaker_ok=i2s_channel_write(tx,pcm,sizeof pcm,&written,100)==ESP_OK&&written==sizeof pcm;
  }
  if(!amp_power(false)){wait_ms(10);amp_power(false);}
  i2s_channel_disable(tx);
 }
 i2s_del_channel(tx);
}
