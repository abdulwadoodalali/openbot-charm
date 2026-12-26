// Halo frame engine for LilyGO T-Watch S3 (240x240 square ST7789V SPI3 async-DMA):
// Dual-core 16-row banded dirty-rect renderer paced by a 60 Hz hardware timer.
// Idle frames draw nothing and send zero SPI traffic.
#include "halo_internal.h"

#pragma GCC optimize("O3", "fast-math")

__thread HaloBand hb;
uint32_t hf_finger_t;

static HaloConfig cfg;
static HaloUpdate m_update;
static HaloDraw m_draw;

static int16_t dmg_x0[HALO_BANDS], dmg_x1[HALO_BANDS];
static portMUX_TYPE dmg_mux = portMUX_INITIALIZER_UNLOCKED;
static int16_t chord_x0[HALO_BANDS], chord_x1[HALO_BANDS];

static void chords() {
#if HALO_ROUND
  const float c = (HALO_W - 1) / 2.0f, R = HALO_W / 2.0f;
  for (int b = 0; b < HALO_BANDS; b++) {
    const int y = b * HALO_ROWS, rows = min(HALO_ROWS, HALO_H - y);
    const float dy = (y <= c && y + rows >= c) ? 0 : fminf(fabsf(y - c), fabsf(y + rows - c));
    const float half = halo_sqrt(fmaxf(0, R * R - dy * dy)) + 2;
    chord_x0[b] = max(0, (int)(c - half)) & ~1;
    chord_x1[b] = min(HALO_W - 1, (int)(c + half)) | 1;
    dmg_x0[b] = HALO_W, dmg_x1[b] = -1;
  }
#else
  for (int b = 0; b < HALO_BANDS; b++) {
    chord_x0[b] = 0;
    chord_x1[b] = HALO_W - 1;
    dmg_x0[b] = HALO_W, dmg_x1[b] = -1;
  }
#endif
}

void halo_damage(int x0, int y0, int x1, int y1) {
  x0 = max(x0, 0), y0 = max(y0, 0), x1 = min(x1, HALO_W - 1), y1 = min(y1, HALO_H - 1);
  if (x0 > x1 || y0 > y1) return;
  portENTER_CRITICAL(&dmg_mux);
  for (int b = y0 / HALO_ROWS; b <= y1 / HALO_ROWS; b++) {
    if (x0 < dmg_x0[b]) dmg_x0[b] = x0;
    if (x1 > dmg_x1[b]) dmg_x1[b] = x1;
  }
  portEXIT_CRITICAL(&dmg_mux);
}

void halo_damage_f(float x0, float y0, float x1, float y1) {
  halo_damage(halo_floor(x0) - 1, halo_floor(y0) - 1, halo_floor(x1) + 2, halo_floor(y1) + 2);
}

void halo_damage_all() {
  halo_damage(0, 0, HALO_W - 1, HALO_H - 1);
}

static uint64_t m_clock = 0;
uint32_t halo_us() { return (uint32_t)m_clock; }
uint32_t halo_ms() { return (uint32_t)(m_clock / 1000); }

// Core 0 helper task for dual-core band rasterization
static SemaphoreHandle_t half_go = nullptr, half_done = nullptr;
static volatile int job_y, job_rows, job_x0, job_x1, job_bx, job_w;
static uint16_t *volatile job_buf;
static volatile uint32_t job_us;

static void clear_part() {
  for (int r = 0; r < hb.rows; r++) memset(hb.buf + r * hb.w + (hb.x0 - hb.bx), 0, (hb.x1 - hb.x0 + 1) * 2);
}

static void helper_task(void *) {
  for (;;) {
    xSemaphoreTake(half_go, portMAX_DELAY);
    const uint32_t t0 = trace_now();
    hb = {job_buf, job_y, job_rows, job_x0, job_x1, job_bx, job_w};
    clear_part();
    m_draw();
    job_us = trace_now() - t0;
    xSemaphoreGive(half_done);
  }
}

static volatile int bright_req = -1, power_req = -1;
static volatile bool disp_on = true, boot_cmd = false;
static int16_t split[HALO_BANDS];
static uint32_t split_seq[HALO_BANDS], frame_seq = 0;

static void frame_task(void *) {
  chords();
  halo_damage_all();
  halo_subpixel = false;
  m_update(1.0f / 60);

  uint32_t plan_te = hd_te_count() + 1;
  uint32_t show_t = trace_now();
  float lead_avg = 16000;
  bool first = true;

  for (;;) {
    hd_wait_te(plan_te, 50);
    const uint32_t te = hd_te_count();
    if(first) first=false;

    
    

    int16_t fx0[HALO_BANDS], fx1[HALO_BANDS];
    portENTER_CRITICAL(&dmg_mux);
    memcpy(fx0, dmg_x0, sizeof(fx0));
    memcpy(fx1, dmg_x1, sizeof(fx1));
    for (int b = 0; b < HALO_BANDS; b++) dmg_x0[b] = HALO_W, dmg_x1[b] = -1;
    portEXIT_CRITICAL(&dmg_mux);

    int bands = 0;
    frame_seq++;
    for (int b = 0; b < HALO_BANDS; b++) {
      if (fx0[b] > fx1[b]) continue;
      const int x0 = max((int)fx0[b], (int)chord_x0[b]);
      const int x1 = min((int)fx1[b], (int)chord_x1[b]);
      if (x0 > x1) continue;

      const int y = b * HALO_ROWS, rows = min(HALO_ROWS, HALO_H - y), w = x1 - x0 + 1;
      uint16_t *buf = hd_buffer();
      const uint32_t c0 = trace_now();
      if (cfg.two_cores && w >= 120) {
        const bool fresh = frame_seq - split_seq[b] <= 3;
        int sx = fresh && split[b] > x0 + 24 && split[b] < x1 - 24 ? split[b] : ((x0 + x1) / 2) & ~1;
        job_buf = buf; job_y = y; job_rows = rows; job_x0 = sx; job_x1 = x1; job_bx = x0; job_w = w;
        xSemaphoreGive(half_go);
        hb = {buf, y, rows, x0, sx - 1, x0, w};
        clear_part();
        m_draw();
        const uint32_t c1 = trace_now();
        xSemaphoreTake(half_done, portMAX_DELAY);
        const int left = c1 - c0, right = job_us, tot = left + right;
        const int step = tot > 0 ? constrain((int)((left - right) * (float)w / (2.0f * tot)), -48, 48) : 0;
        split[b] = constrain(sx - step, x0 + 24, x1 - 24) & ~1;
        split_seq[b] = frame_seq;
      } else {
        hb = {buf, y, rows, x0, x1, x0, w};
        clear_part();
        m_draw();
      }
      hd_send(x0, y, w, rows);
      bands++;
    }
    if (bands) hd_wait_idle();
    

    const uint32_t p0 = trace_now();
    uint32_t te_now, te_now_t;
    hd_te_snapshot(&te_now, &te_now_t);
    plan_te = te_now != te ? te_now : te_now + 1;
    const uint32_t te_per = hd_te_period(), show_prev = show_t;
    show_t = te_per ? te_now_t + (plan_te - te_now) * te_per : p0;
    lead_avg += (constrain((int32_t)(show_t - p0), 0, 50000) - lead_avg) * 0.05f;
    hf_finger_t = show_t - (uint32_t)(lead_avg + 6000);

    const float dt = constrain((int32_t)(show_t - show_prev) / 1e6f, 0.001f, 0.1f);
    m_clock += (uint32_t)(dt * 1e6f + 0.5f);
    halo_subpixel = false;
    m_update(dt);
  }
}

void halo_brightness(uint8_t level) { bright_req = level; }
void halo_display_on(bool on) { disp_on = on; power_req = on; }
bool halo_display_is_on() { return disp_on; }

static bool boot_swallow = false;
void hf_swallow_boot() { boot_swallow = true; }
bool halo_boot_click() {
  if (boot_cmd) { boot_cmd = false; return true; }
  if (boot_swallow) boot_swallow = false;
  return false;
}

bool halo_begin(HaloUpdate update, HaloDraw draw, const HaloConfig &c) {
  cfg = c;
  m_update = update;
  m_draw = draw;
  half_go = xSemaphoreCreateBinary();
  half_done = xSemaphoreCreateBinary();
  if (cfg.two_cores) xTaskCreatePinnedToCore(helper_task, "halo_helper", 6144, nullptr, 8, nullptr, 0);
  xTaskCreatePinnedToCore(frame_task, "halo_frames", 8192, nullptr, 5, nullptr, 1);
  return true;
}

#include "model.h"
static SemaphoreHandle_t pulse;
static volatile uint32_t seq,stamp;
// Two bands: one is on the wire while the next is drawn.
static uint16_t buffer[2][HALO_ROWS*HALO_W] __attribute__((aligned(4)));
static int which;
uint16_t *hd_buffer(){return buffer[which^=1];}
void hd_send(int x,int y,int w,int h){send_band(x,y,w,h,buffer[which]);}
void hd_wait_idle(){did_draw();}
extern "C" void halo_damage_all_c(void){halo_damage_all();}
uint32_t hd_te_count(){return seq;}
uint32_t hd_te_period(){return 16667;}
void hd_te_snapshot(uint32_t *a,uint32_t *b){*a=seq;*b=stamp;}
bool hd_wait_te(uint32_t,uint32_t){return xSemaphoreTake(pulse,portMAX_DELAY)==pdTRUE;}
static void vsync(void*){stamp=trace_now();seq=seq+1;xSemaphoreGive(pulse);}
extern void paint_screen();
extern void update_screen(float);
void ui_begin(){
 pulse=xSemaphoreCreateBinary();
 esp_timer_create_args_t args={};args.callback=vsync;args.name="halo";args.skip_unhandled_events=true;
 esp_timer_handle_t timer;
 ESP_ERROR_CHECK(esp_timer_create(&args,&timer));
 ESP_ERROR_CHECK(esp_timer_start_periodic(timer,16667));
 halo_begin(update_screen,paint_screen);
}
