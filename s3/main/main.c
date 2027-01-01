#include <time.h>
#include <stdlib.h>
#include <string.h>
#include "esp_iris.h"
#include "esp_ota_ops.h"
#include "esp_wifi.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "esp_rom_sys.h"
#include "nvs_flash.h"
#include "mdns.h"
#include "driver/i2c_master.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "panel.h"
#define OK(x) ESP_ERROR_CHECK(x)
#define wait_ms(n) vTaskDelay(pdMS_TO_TICKS(n))
static esp_lcd_panel_handle_t lcd;
static esp_lcd_panel_io_handle_t io;
static i2c_master_dev_handle_t touch;
static volatile bool online;
static bool mdns_ok;
static i2c_master_bus_handle_t buses[2];
static i2c_master_dev_handle_t haptic_dev,pmic_dev;
static i2c_master_dev_handle_t device(int port,int sda,int scl,int addr){
 i2c_master_bus_config_t cfg={.i2c_port=port,.sda_io_num=sda,.scl_io_num=scl,.clk_source=I2C_CLK_SRC_DEFAULT,.glitch_ignore_cnt=7,.flags.enable_internal_pullup=true};
 if(!buses[port])OK(i2c_new_master_bus(&cfg,&buses[port]));
 i2c_device_config_t d={.device_address=addr,.scl_speed_hz=port?400000:100000};
 i2c_master_dev_handle_t dev;
 OK(i2c_master_bus_add_device(buses[port],&d,&dev));
 return dev;
}
static void hardware(void){
 i2c_master_dev_handle_t pm=device(0,10,11,0x34);
 uint8_t r=3,id;
 OK(i2c_master_transmit_receive(pm,&r,1,&id,1,100));
 if((id&0xcf)!=0x4a) {esp_rom_printf("Unexpected PMIC %02x\n",id); return;}
 uint8_t regs[]={0x93,0x94,0x97,0x90}; // backlight, screen and touch, vibration, enable
 for(int i=0;i<4;i++){
  uint8_t p[2]={regs[i],0};
  OK(i2c_master_transmit_receive(pm,p,1,p+1,1,100));
  p[1]=i==3?(p[1]|0x26):((p[1]&0xe0)|28);
  OK(i2c_master_transmit(pm,p,2,100));
 }
 wait_ms(180);
 touch=device(1,39,40,0x38);pmic_dev=pm;haptic_dev=device(0,10,11,0x5a);
 spi_bus_config_t bus={.mosi_io_num=13,.miso_io_num=-1,.sclk_io_num=18,.quadwp_io_num=-1,.quadhd_io_num=-1,.max_transfer_sz=7680};
 OK(spi_bus_initialize(SPI3_HOST,&bus,SPI_DMA_CH_AUTO));
 esp_lcd_panel_io_spi_config_t c={.cs_gpio_num=12,.dc_gpio_num=38,.pclk_hz=80000000,.trans_queue_depth=2,.lcd_cmd_bits=8,.lcd_param_bits=8};
 OK(esp_lcd_new_panel_io_spi(SPI3_HOST,&c,&io));
 esp_lcd_panel_dev_config_t panel={.reset_gpio_num=-1,.bits_per_pixel=16,.rgb_ele_order=LCD_RGB_ELEMENT_ORDER_RGB};
 OK(esp_lcd_new_panel_st7789(io,&panel,&lcd));
 OK(esp_lcd_panel_reset(lcd)); OK(esp_lcd_panel_init(lcd));
 for(int i=0;i<sizeof(cmds)/sizeof(*cmds);i++){
  OK(esp_lcd_panel_io_tx_param(io,cmds[i].cmd,cmds[i].data,cmds[i].len&127));
  if(cmds[i].len&128)wait_ms(120);
 }
 OK(esp_lcd_panel_invert_color(lcd,true)); OK(esp_lcd_panel_set_gap(lcd,0,80));
 OK(esp_lcd_panel_mirror(lcd,true,true)); OK(esp_lcd_panel_disp_on_off(lcd,true));
}
void halo_damage_all_c(void);
#include "board.h"
static void events(void *arg,esp_event_base_t base,int32_t id,void *data){
 if(base==WIFI_EVENT && (id==WIFI_EVENT_STA_START||id==WIFI_EVENT_STA_DISCONNECTED)){
  online=false;esp_wifi_connect();
 }else if(base==IP_EVENT && id==IP_EVENT_STA_GOT_IP){
  ip_event_got_ip_t *ip=data;
  online=true;
  if(mdns_ok)esp_iris_mdns_register(NULL);
  esp_rom_printf("IRIS_IP " IPSTR "\n",IP2STR(&ip->ip_info.ip));
 }
}
void app_main(void){
  esp_rom_printf("Charm %s (build %s)\n",CHARM_VERSION,CHARM_BUILD);
 OK(nvs_flash_init());
 setenv("TZ","EST5EDT,M3.2.0,M11.1.0",1);tzset(); hardware();if(!lcd||!touch)abort();pmic=pmic_dev;haptic=haptic_dev;board_begin();ui_begin();
 wifi_config_t w={0};
 nvs_handle_t h;
 OK(nvs_open("watch",NVS_READONLY,&h));
 size_t len=sizeof(w.sta.password);
 OK(nvs_get_blob(h,"wifi",w.sta.password,&len));
 len=sizeof(w.sta.ssid);
 OK(nvs_get_blob(h,"ssid",w.sta.ssid,&len)); nvs_close(h);
 w.sta.threshold.authmode=WIFI_AUTH_WPA2_PSK;
 OK(esp_netif_init());OK(esp_event_loop_create_default());
 esp_netif_create_default_wifi_sta();
 wifi_init_config_t cfg=WIFI_INIT_CONFIG_DEFAULT();
 OK(esp_wifi_init(&cfg)); OK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
 OK(esp_wifi_set_mode(WIFI_MODE_STA)); OK(esp_wifi_set_config(WIFI_IF_STA,&w));
 memset(&w,0,sizeof(w));
 OK(esp_event_handler_register(WIFI_EVENT,ESP_EVENT_ANY_ID,events,NULL));
 OK(esp_event_handler_register(IP_EVENT,IP_EVENT_STA_GOT_IP,events,NULL));
 mdns_ok=mdns_init()==ESP_OK && mdns_hostname_set("iris-watch")==ESP_OK;
 OK(esp_iris_rpc_register(0x2310,1,remote,NULL)); OK(esp_iris_start()); OK(esp_wifi_start());esp_wifi_set_ps(WIFI_PS_NONE);
 esp_ota_img_states_t ota;
 bool pending=esp_ota_get_state_partition(esp_ota_get_running_partition(),&ota)==ESP_OK && ota==ESP_OTA_IMG_PENDING_VERIFY;
 for(int tick=0;;tick++){
  esp_iris_status_t status={0};
  bool iris=esp_iris_get_status(&status)==ESP_OK;
  link_state=online?(status.session_ready?2:1):0;
  bool ready=frames>0;
  if(tick%50==0)esp_rom_printf("WATCH display=%d touch=%d wifi=%d iris=%d paired=%d heap=%lu\n",lcd!=NULL,tp,online,iris,status.session_ready,(unsigned long)esp_get_free_heap_size());
  if(pending && tick>=100 && ready && lcd && tp && online && iris && status.session_ready){
   OK(esp_ota_mark_app_valid_cancel_rollback());pending=false;
  }
  if(pending && tick>=1200)esp_ota_mark_app_invalid_rollback_and_reboot();
  wait_ms(100);
 }
}
