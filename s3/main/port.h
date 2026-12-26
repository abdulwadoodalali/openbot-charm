#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdio.h>
#include <time.h>
#ifdef ESP_PLATFORM
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_timer.h"
#else
#define esp_timer_get_time() 0
#define xPortGetCoreID() 0
#endif
using byte=uint8_t;
template<class T,class U> inline auto min(T a,U b){return a<b?a:b;}
template<class T,class U> inline auto max(T a,U b){return a>b?a:b;}
template<class T,class U,class V> inline auto constrain(T a,U b,V c){return min(max(a,b),c);}
