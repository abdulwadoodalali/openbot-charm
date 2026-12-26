// Contract between the interface (face.cpp) and the board (main.c) or the simulator (sim.cpp).
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct { uint8_t kind; int16_t x, y; uint32_t ms; } TouchEvent;  // kind: 0 down, 1 move, 2 up
typedef struct { int link, battery, usb, presses, charging; } Board;                        // link: 0 offline, 1 Wi-Fi, 2 Mac

// Board side
uint32_t board_ms(void);
bool board_touch(TouchEvent *out);
void board_state(Board *out);
#ifdef ESP_PLATFORM
bool board_sound(void);
void board_sound_set(bool on);
bool board_quiet(void);
#else
static inline bool board_sound(void){return true;}
static inline void board_sound_set(bool on){}
static inline bool board_quiet(void){return false;}
#endif
void board_chirp(int i);
void board_buzz(int effect);          // DRV2605 effect number
void board_light(int level);          // backlight 0..255
bool board_voice_start(void);
void board_voice_stop(bool keep);     // keep=false discards
int board_voice_level(void);          // 0..255
bool board_motion(float *g);          // gravity and movement on three axes, in g
void send_band(int x, int y, int w, int h, uint16_t *buf);
void did_draw(void);
int board_take_command(char *buf, int cap);  // 0 when none
void board_reply(const char *text);

// Interface side
void ui_begin(void);
#ifdef __cplusplus
}
#endif
