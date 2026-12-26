// AXP2101 power key, active low. Keep the normal shutdown setting outside a hold.
static bool read_reg(uint8_t r,uint8_t *v){
 return i2c_master_transmit_receive(pmic,&r,1,v,1,30)==ESP_OK;
}
static void key_loop(void *arg){
 uint8_t enable=0;
 if(!read_reg(0x41,&enable)||!put(pmic,0x49,15)||!put(pmic,0x41,enable|15)){vTaskDelete(NULL);return;}
 bool down=false,restore=false;
 uint32_t start=0;
 for(;;){
  uint8_t flags=0,mode=0;
  uint32_t t=board_ms();
  if(read_reg(0x49,&flags)&&(flags&15)&&put(pmic,0x49,flags&15)){
   if(!down&&(flags&2)){
    TouchEvent e={3,0,0,t};
    down=xQueueSend(touches,&e,10)==pdTRUE;start=t;
   }
   if(down&&(flags&1)){
    TouchEvent e={4,0,0,t};
    xQueueSend(touches,&e,portMAX_DELAY);down=false;presses++;
   }
  }
  if(down&&t-start>31000){
   TouchEvent e={4,0,0,t};xQueueSend(touches,&e,portMAX_DELAY);down=false;
  }
  if(down&&!restore&&t-start>=350&&read_reg(0x22,&mode)&&(mode&2))restore=put(pmic,0x22,mode&~2);
  if(!down&&restore&&read_reg(0x22,&mode)&&put(pmic,0x22,mode|2))restore=false;
  vTaskDelay(pdMS_TO_TICKS(15)+1);
 }
}
