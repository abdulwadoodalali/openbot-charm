// Internal Halo interfaces for LilyGO T-Watch S3.
#pragma once

#include "Halo.h"

// LilyGO T-Watch S3 pinout (verified against arduino-esp32 variants/lilygo_twatch_s3)
#define HALO_PIN_MOSI      13
#define HALO_PIN_MISO      -1
#define HALO_PIN_SCLK      18
#define HALO_PIN_CS        12
#define HALO_PIN_DC        38
#define HALO_PIN_RST       -1
#define HALO_PIN_BL        45
#define HALO_PIN_TP_SDA    39
#define HALO_PIN_TP_SCL    40
#define HALO_PIN_TP_INT    16
#define HALO_PIN_PMU_INT   21
#define HALO_PIN_IMU_INT1  14

// ---------- Display (halo_display.cpp, ST7789V 240x240 SPI3 DMA) ----------
bool hd_begin(uint32_t hz, int buffers, uint8_t brightness);
uint16_t *hd_buffer();
void hd_send(int x0, int y, int w, int rows);
void hd_wait_idle();
bool hd_wait_te(uint32_t count, uint32_t timeout_ms);
void hd_te_snapshot(uint32_t *count, uint32_t *rise);
uint32_t hd_te_count();
uint32_t hd_te_period();
uint32_t hd_te_rise();
uint32_t hd_te_blank();
void hd_set_brightness(uint8_t level);
void hd_set_power(bool on);
int hd_buffers();
void hd_state(int *fly, int *queued, int *free_bufs);
void hd_regs(char *out, int n);

// ---------- Touch & Board Bus Lock (halo_touch.cpp) ----------
void ht_bus_lock();
void ht_bus_unlock();
void ht_kick();
bool ht_begin();

// ---------- Sleep & Motion (halo_power.cpp) ----------
void hp_frame_end();
void hu_swallow_touch();
void hf_swallow_boot();
void hp_set_motion_init(HaloMotionInitFn fn);

// ---------- UI (halo_ui.cpp) ----------
void hu_begin();
extern uint32_t hf_finger_t;

#define HP_PARTS 10
#define HP_CLEAR 8
extern volatile bool hp_on;
extern uint32_t hp_cyc[2][HP_PARTS];

// ---------- Core (halo_core.cpp) ----------
void hc_begin(const char *name);
void hc_trace_setup();
void hc_loop();
void hc_send_image(const uint16_t *px, int w, int h);
void hc_stage(int s);
bool hc_safe_mode();
void hc_boot_done();
