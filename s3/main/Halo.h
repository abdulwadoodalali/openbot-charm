// Halo — lightweight dirty-rect dual-core 60 fps UI engine ported to LilyGO T-Watch S3
// (240x240 ST7789V SPI DMA, FT6336U touch, BMA423 accel, AXP2101 PMIC).
// Originally written by PopaSpinka/HaloWatch for Waveshare ESP32-S3-Touch-AMOLED-1.75C.
#pragma once

#include "port.h"

#ifndef HALO_SERIAL_ENABLE
#define HALO_SERIAL_ENABLE 0
#endif

#pragma GCC push_options
#pragma GCC optimize("O3", "fast-math")

#define HALO_W 240
#define HALO_H 240
#define HALO_ROUND 0
#define HALO_ROWS 16
#define HALO_BANDS ((HALO_H + HALO_ROWS - 1) / HALO_ROWS)
#define HALO_HOT __attribute__((noinline))

// ---------- Startup ----------
struct HaloConfig {
  const char *name = "ano-halo";
  uint8_t brightness = 180;
  uint32_t bus_hz = 80000000;
  uint8_t buffers = 3;
  bool two_cores = true;
  bool touch = true;
  uint16_t report_ms = 0;
};
typedef void (*HaloUpdate)(float dt);
typedef void (*HaloDraw)();
bool halo_begin(HaloUpdate update, HaloDraw draw, const HaloConfig &cfg = HaloConfig());
void halo_loop();
void halo_brightness(uint8_t level);
void halo_display_on(bool on);
bool halo_display_is_on();
bool halo_boot_click();

enum : uint8_t { HALO_PWR_CLICK = 1, HALO_PWR_LONG = 2 };
uint8_t halo_pwr_event();

struct HaloBattery {
  bool ok;
  bool present;
  bool usb;
  bool charging;
  int8_t percent;
  uint16_t mv;
};
HaloBattery halo_battery();

// Board hardware hooks (wired by twatch_hw.cpp for AXP2101 PMIC + BMA423 motion)
typedef bool (*HaloBatteryPollFn)(HaloBattery *out);
typedef uint8_t (*HaloPwrPollFn)();
typedef bool (*HaloMotionInitFn)(int mg);
void halo_set_board_hooks(HaloBatteryPollFn batt_fn, HaloPwrPollFn pwr_fn, HaloMotionInitFn motion_fn);
void halo_notify_motion_isr();

void halo_touch_on(bool on);
bool halo_touch_is_on();
bool halo_finger_blocked();

// ---------- Light Sleep & Wake ----------
enum : uint8_t { HALO_WAKE_TOUCH = 1, HALO_WAKE_BOOT, HALO_WAKE_MOTION, HALO_WAKE_TIMER };
void halo_sleep(uint32_t ms = 0);
uint8_t halo_woke();
bool halo_asleep();
void halo_sleep_on_usb(bool on);
void halo_stay_awake(bool hold);
bool halo_motion_begin(int mg = 150);
uint32_t halo_motion_count();

// ---------- Dirty Rects ----------
void halo_damage(int x0, int y0, int x1, int y1);
void halo_damage_f(float x0, float y0, float x1, float y1);
void halo_damage_all();

// ---------- Active Render Band ----------
struct HaloBand {
  uint16_t *buf;
  int y, rows;
  int x0, x1;
  int bx, w;
};
extern __thread HaloBand hb;
static inline uint16_t *halo_row(int y) {
  return hb.buf + (y - hb.y) * hb.w - hb.bx;
}
static inline bool halo_hits(float x0, float y0, float x1, float y1) {
  return y1 >= hb.y && y0 < hb.y + hb.rows && x1 >= hb.x0 && x0 <= hb.x1;
}

// ---------- Color (big-endian RGB565 for ST7789V SPI) ----------
static inline uint16_t halo_565(uint32_t rgb) {
  const uint16_t c = ((rgb >> 8) & 0xF800) | ((rgb >> 5) & 0x07E0) | ((rgb >> 3) & 0x001F);
  return __builtin_bswap16(c);
}
static inline uint32_t halo_dim(uint32_t rgb, int k) {
  return (((rgb >> 16 & 255) * k >> 8) << 16) | (((rgb >> 8 & 255) * k >> 8) << 8) | ((rgb & 255) * k >> 8);
}
static inline void halo_blend(uint16_t *p, int r5, int g6, int b5, int a) {
  const uint32_t v = __builtin_bswap16(*p);
  int R = v >> 11, G = (v >> 5) & 63, B = v & 31;
  R += ((r5 - R) * a + 128) >> 8;
  G += ((g6 - G) * a + 128) >> 8;
  B += ((b5 - B) * a + 128) >> 8;
  *p = __builtin_bswap16((R << 11) | (G << 5) | B);
}
static inline void halo_span(uint16_t *row, int x0, int x1, uint16_t c) {
  if (x0 > x1) return;
  uint16_t *p = row + x0, *e = row + x1 + 1;
  if ((uintptr_t)p & 2) *p++ = c;
  const uint32_t cc = c | ((uint32_t)c << 16);
  uint32_t *q = (uint32_t *)p;
  int n = (e - p) >> 1;
  for (; n >= 8; n -= 8, q += 8) q[0] = cc, q[1] = cc, q[2] = cc, q[3] = cc, q[4] = cc, q[5] = cc, q[6] = cc, q[7] = cc;
  for (; n > 0; n--) *q++ = cc;
  if ((uint16_t *)q < e) *(uint16_t *)q = c;
}

// ---------- Drawing Primitives (draw callback only) ----------
void halo_rect(int x0, int y0, int x1, int y1, uint32_t rgb);
void halo_rrect(float x0, float y0, float x1, float y1, float r, uint32_t rgb, float alpha = 1);
void halo_circle(float cx, float cy, float r, uint32_t rgb, float alpha = 1);
void halo_ring(float cx, float cy, float r, float w, float frac, uint32_t rgb, uint32_t track = 0, float alpha = 1);
void halo_arc(float cx, float cy, float r, float hw, float a0, float a1, uint32_t rgb, float alpha = 1);
void halo_edge(float cx, float cy, float R, float top, float hw, float rc, float pad, float f, uint32_t rgb,
               float alpha = 1);
void halo_line(float x0, float y0, float x1, float y1, float w, uint32_t rgb, float alpha = 1);
void halo_diamond(float cx, float cy, float r, uint32_t rgb, float alpha = 1);
void halo_clip_circle(float cx, float cy, float r);
void halo_fade_circle(float cx, float cy, float r, float k);

// ---------- Fonts, Masks, Images ----------
struct HaloMask {
  int16_t w, h;
  int16_t ox, oy, adv;
  const uint8_t *bits;
  const uint8_t *ext;
};
struct HaloFont {
  int16_t size, line, ascent;
  uint16_t count;
  const uint32_t *codes;
  const HaloMask *glyphs;
};
struct HaloImage {
  int16_t w, h;
  const uint16_t *px;
  const uint8_t *alpha;
  const uint8_t *ext;
};
const HaloMask *halo_glyph(const HaloFont &f, uint32_t code);
uint32_t halo_utf8_next(const char *&s);
int halo_text_width(const HaloFont &f, const char *s, int spacing = 0);
void halo_text(const HaloFont &f, const char *s, float x, float y, uint32_t rgb, float alpha = 1, int align = 0,
               float scale = 1, int spacing = 0, int32_t bg = -1);
void halo_mask(const HaloMask &m, float x, float y, uint32_t rgb, float alpha = 1, float scale = 1, int32_t bg = -1);
void halo_image(const HaloImage &im, float x, float y, float alpha = 1, float scale = 1);
float halo_text_mid(const HaloFont &f, const char *s);
extern bool halo_subpixel;
bool halo_text_arc(HaloMask &m, const HaloFont &f, const char *s, float mid, float rad, float angle, bool bottom = false,
                   int spacing = 0, float *x = nullptr, float *y = nullptr);

// ---------- Touch & Finger ----------
struct HaloTouchSample {
  int16_t x, y;
  uint32_t t_us;
};
int halo_touch_samples(HaloTouchSample *out, int max);

enum : uint8_t { HALO_EDGE_NONE, HALO_EDGE_TOP, HALO_EDGE_BOTTOM, HALO_EDGE_LEFT, HALO_EDGE_RIGHT };
struct HaloFinger {
  bool down;
  bool pressed;
  bool released;
  bool tap;
  bool dragging;
  bool drag_start;
  bool horiz;
  uint8_t edge;
  float x, y, x0, y0;
  float vx, vy;
  uint32_t t0;
  const void *owner;
};
extern HaloFinger halo_finger;
void halo_finger_update();
static inline bool halo_finger_claim(const void *who) {
  if (!halo_finger.owner) halo_finger.owner = who;
  return halo_finger.owner == who;
}

// ---------- Springs & Easing ----------
struct HaloSpring {
  float x, v, target;
};
struct HaloSpringK {
  float m00, m01, m10, m11;
};
HaloSpringK halo_spring(float response, float damping);
void halo_spring_run(HaloSpring &s, const HaloSpringK &k, float dt);
static inline void halo_spring_set(HaloSpring &s, float v) {
  s.x = s.target = v, s.v = 0;
}
#define HALO_M3_DEFAULT 0.281f, 1.0f
#define HALO_M3_FAST 0.168f, 1.0f
#define HALO_M3_SLOW 0.390f, 1.0f
#define HALO_M3X_DEFAULT 0.336f, 0.75f
#define HALO_M3X_FAST 0.222f, 0.70f
#define HALO_M3X_SLOW 0.444f, 0.80f
#define HALO_M3_PAGER 0.1405f, 1.0f
static inline float halo_stiff(float k) {
  return 2 * 3.14159265f / sqrtf(k);
}

struct HaloEase {
  float v[65];
};
void halo_ease_make(HaloEase &e, float x1, float y1, float x2, float y2);
static inline float halo_ease(const HaloEase &e, float t) {
  t = (t < 0 ? 0 : t > 1 ? 1 : t) * 64;
  const int i = (int)t;
  return i >= 64 ? e.v[64] : e.v[i] + (e.v[i + 1] - e.v[i]) * (t - i);
}
float halo_rubber(float d, float k = 0.55f);

// ---------- Retained Dirty-Tracked Items ----------
enum : uint8_t { HI_TEXT, HI_MASK, HI_IMAGE, HI_RRECT, HI_CIRCLE, HI_RING, HI_ARC, HI_EDGE };
struct HaloItem {
  uint8_t kind = HI_TEXT;
  float x = 0, y = 0;
  float scale = 1, alpha = 1;
  uint32_t color = 0xFFF8EE;
  uint32_t color2 = 0;
  const HaloFont *font = nullptr;
  const char *text = nullptr;
  int8_t align = 1, spacing = 0;
  const HaloMask *mask = nullptr;
  const HaloImage *image = nullptr;
  float w = 0, h = 0, r = 0, v = 0;
  float a0 = 0, a1 = 0;
  bool on_black = false;
  const HaloItem *on = nullptr;
  float b[4] = {0, 0, -1, -1};
  uint32_t hash = 0;
  bool shown = false;
};
void halo_item_commit(HaloItem &it);
void halo_item_draw(const HaloItem &it);
extern const HaloItem halo_black;

// ---------- Pager ----------
struct HaloPager {
  int count = 1, page = 0;
  HaloSpring off = {0, 0, 0};
  bool drag = false;
  HaloItem dots[8];
};
void halo_pager_begin(HaloPager &p, int count);
void halo_pager_update(HaloPager &p, float dt, bool enabled = true);
static inline float halo_pager_x(const HaloPager &p, int i) {
  return (i - p.off.x) * HALO_W;
}
static inline bool halo_pager_visible(const HaloPager &p, int i) {
  return fabsf(i - p.off.x) < 0.999f;
}
void halo_pager_go(HaloPager &p, int page);
void halo_pager_draw(const HaloPager &p);

// ---------- Wear OS TransformingLazyColumn ----------
#define HALO_LIST_MAX 24
struct HaloListFx {
  float top, s, a_bg, a_c;
};
struct HaloList {
  int n;
  float h[HALO_LIST_MAX], cum[HALO_LIST_MAX], total;
  float top, bottom;
  float gap, edge;
  bool header;
  float scroll;
  float fling_v;
  bool flinging, back_on, moving;
  HaloSpring back;
  HaloSpringK back_k;
  float g_start, g_ref, last;
  HaloListFx fx[HALO_LIST_MAX];
};
void halo_list_init(HaloList &l, const float *heights, int n, float top, float bottom, bool header = false);
void halo_list_reset(HaloList &l);
void halo_list_update(HaloList &l, float dt, bool take_touch = true);
static inline float halo_list_min(const HaloList &l) {
  return l.bottom - l.total;
}
float halo_list_progress(const HaloList &l);
float halo_list_visible(const HaloList &l);
static inline bool halo_list_item_visible(const HaloList &l, int i) {
  return l.h[i] > 0.5f && l.fx[i].a_bg > 0.004f && l.fx[i].top < HALO_H && l.fx[i].top + l.h[i] * l.fx[i].s > 0;
}
int halo_list_hit(const HaloList &l, float y);

// ---------- Rolling Odometer Text ----------
#define HALO_ROLL_MAX 16
struct HaloView;
struct HaloRollCell {
  uint32_t code, old;
  HaloSpring x;
  HaloSpring t;
  float wait;
  HaloItem in, out;
};
struct HaloRoll {
  const HaloFont *font = nullptr;
  int8_t align = 1, spacing = 0;
  float mid = 0;
  float rise = 0;
  float stagger = 0.07f;
  bool tabular = false;
  float cell = 0;
  int n = 0;
  HaloSpring w;
  HaloRollCell c[HALO_ROLL_MAX];
};
void halo_roll_init(HaloRoll &r, const HaloFont &f, const char *mid_ref, int align = 1, int spacing = 0);
void halo_roll_set(HaloRoll &r, const char *s, bool animate = true);
void halo_roll_update(HaloRoll &r, float dt);
void halo_roll_layout(HaloRoll &r, float x, float y, uint32_t color, float alpha, const HaloItem *on, const HaloView &v);
void halo_roll_draw(const HaloRoll &r);
static inline float halo_roll_width(const HaloRoll &r) {
  return r.w.x;
}
bool halo_roll_busy(const HaloRoll &r);
bool halo_roll_ink(const HaloRoll &r, float &x0, float &x1, int from = 0, int to = HALO_ROLL_MAX);

// ---------- Navigation (Wear OS 6) ----------
struct HaloView {
  float x = 0, y = 0, s = 1, a = 1;
  bool over = false;
};
static inline float halo_view_x(const HaloView &v, float x) {
  return HALO_W / 2.0f + v.x + (x - HALO_W / 2.0f) * v.s;
}
static inline float halo_view_y(const HaloView &v, float y) {
  return HALO_H / 2.0f + v.y + (y - HALO_H / 2.0f) * v.s;
}
void halo_view_commit(HaloItem &it, const HaloView &v);
struct HaloScreen {
  void (*enter)();
  void (*update)(float dt);
  void (*layout)(const HaloView &v);
  void (*draw)();
  bool opaque;
  uint8_t home;
};
enum : uint8_t {
  HALO_HOME_DOWN = 1,
  HALO_HOME_UP = 2,
  HALO_HOME_BOTH = 3,
};
void halo_nav_begin(const HaloScreen &home);
void halo_nav_face(const HaloScreen &face, float zone = 46);
bool halo_nav_on_face();
void halo_nav_to_face(bool face);
bool halo_nav_is_over();
void halo_nav_face_close();
enum : uint8_t {
  HALO_FX_ZOOM,
  HALO_FX_FADE,
  HALO_FX_SLIDE,
  HALO_FX_COUNT
};
extern const char *const HALO_FX_NAME[HALO_FX_COUNT];
void halo_nav_face_open(const HaloScreen &screen, uint8_t fx, float x, float y, float w, float h);
float halo_nav_pull();
void halo_nav_open(const HaloScreen &screen);
void halo_nav_back();
void halo_nav_back_zone(float x);
void halo_nav_update(float dt);
void halo_nav_draw();
bool halo_nav_at_home();

// ---------- Animation Clock ----------
uint32_t halo_us();
uint32_t halo_ms();

// ---------- Commands & Logging ----------
void halo_command(const char *name, void (*fn)(const char *args));
extern volatile bool halo_quiet;
void halo_logf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
#define LOG(...) halo_logf(__VA_ARGS__)
void halo_serial_binary(bool on);

// ---------- Trace ----------
enum : uint8_t {
  TR_TE = 1, TR_SCAN, TR_DMA, TR_WIN, TR_BLIT_WAIT, TR_TOUCH, TR_TOUCH_READ, TR_LVGL, TR_LVGL_FLUSH, TR_CMD,
  TR_HEAP = 12, TR_HEAP_BLOCK, TR_PSRAM, TR_LOAD0, TR_LOAD1, TR_TEMP,
  TR_FRAME = 20, TR_PREPARE, TR_BAND, TR_WAIT_HALF, TR_FINISH, TR_REC, TR_STEP, TR_CLOCK, TR_FINGER,
  TR_USER = 40, TR_LAST = 63,
};
extern volatile bool halo_trace_on;
void halo_trace_put(uint8_t ev, uint32_t t, uint16_t a, uint16_t b);
#define HALO_INLINE static inline __attribute__((always_inline))
HALO_INLINE uint32_t trace_now() {
  return (uint32_t)esp_timer_get_time();
}
HALO_INLINE void trace_mark(uint8_t ev, uint16_t a = 0, uint16_t b = 0) {
  if (halo_trace_on) halo_trace_put(ev, trace_now(), a, b);
}
HALO_INLINE void trace_span(uint8_t ev, uint32_t t0, uint16_t b = 0, uint32_t t1 = 0) {
  if (!halo_trace_on) return;
  const uint32_t d = (t1 ? t1 : trace_now()) - t0;
  halo_trace_put(ev, t0, d > 65535 ? 65535 : d, b);
}
HALO_INLINE void trace_count(uint8_t ev, uint16_t v) {
  if (halo_trace_on) halo_trace_put(ev, trace_now(), v, 0);
}
void halo_trace_name(uint8_t ev, const char *name, char kind);
void halo_trace_pump();

// ---------- Fast Math ----------
#define HALO_PI 3.14159265f
static inline float halo_sqrt(float x) {
  if (x <= 0) return 0;
  union {
    float f;
    uint32_t i;
  } u = {x};
  u.i = 0x5f3759df - (u.i >> 1);
  float y = u.f;
  y = y * (1.5f - 0.5f * x * y * y);
  y = y * (1.5f - 0.5f * x * y * y);
  return x * y;
}
static inline int halo_floor(float x) {
  const int i = (int)x;
  return i - (x < i);
}
static inline float halo_clamp01(float v) {
  return v < 0 ? 0 : v > 1 ? 1 : v;
}

#pragma GCC pop_options
