// OpenBot Mini: a pair of eyes that take the color of whoever is working.
// All interface state belongs to the frame task. Commands and touches arrive through queues.
#include "halo_internal.h"
#include "model.h"
#include "spring.inc"
struct Font { int h, first, count; const uint8_t *w; const uint32_t *o; const uint8_t *d; };
#include "font.h"

#pragma GCC optimize("O3", "fast-math")
static const uint32_t WHITE = 0xffffff, INK = 0x0b0b0b, MUTED = 0x96969b, PANEL = 0x212121, PANEL2 = 0x343436,
                      MINT = 0x6fffc4, PEACH = 0xffb875;
static const uint32_t WASH[6] = {0x6fffc4, 0x6db8ff, 0xbb66ff, 0xff66c0, 0xffb875, 0x6fffc4};

// ---------- State ----------
static const int LIVE = 0, HOME = 1, INBOX = 2;
static const int O_NONE = 0, O_MSG = 1, O_FOCUS = 2, O_VOICE = 3;
struct Msg { int id, ans, nbtn, lines; bool screen, big, md, question; uint32_t at; char from[20], body[420], btn[3][14]; uint8_t brk[8]; };
struct Feed { bool on; char label[16], value[12]; float pct, hist[44]; int n; uint32_t at; };
struct Op { char k; int a[5]; int32_t color; char s[28]; float v[24]; int n; };

static int replyId;
static Msg inbox[3], cur;
static int nmsg;
static Feed feed[4];
static int hero;
static Op ops[20];
static int nops, ops_id = -1;
struct Job { char who[20], what[34]; int st; float pct; uint32_t at; };   // st: 0 idle, 1 working, 2 done
static Job job, jobs[5];                                                  // job is the one on stage
static int njobs, stage;
static int asks; static char asker[20];                                   // questions waiting inside the OpenBot app
static const float REST_X = 50, REST_Y = 102;
static struct { int st, total, left; uint32_t end; } focus = {0, 1500, 1500, 0};
static struct { int st; uint32_t t; uint8_t lv[36]; bool cancel; } voice;  // 0 none 1 listening 2 saved 3 too short 4 failed
static char clk[8] = "", clk_old[8] = "", date[24] = "";
static bool h24 = false;
static Board board;

static HaloSpring pager = {HOME, 0, HOME}, sheet = {0, 0, 0}, grow = {1, 0, 1}, swap_ = {1, 0, 1}, 
                  pressed = {0, 0, 0}, chosen = {0, 0, 0}, ring_v = {0, 0, 0}, ring_a = {0, 0, 0}, dimmer = {0, 0, 255};
static HaloSpringK K_PAGE, K_SHEET, K_GROW, K_FAST, K_SLOW, K_WIPE;
static int over;
static struct { bool down; int x0, y0, x, y, axis; uint32_t t0, tm; float vx, vy, off0; int hit; bool held; } fin;
static int press_id;
static uint32_t now, awake_until, close_at, attention_until, blink_at = 3000;
static float eye_open = 1, spin, ring_th = 4;
static int edge_mode;  // 0 off, 1 progress, 2 comet, 3 full
static bool paint_all = true;

// One color per name, first come first served, so an agent keeps its color.
static const uint32_t TINT[8] = {0x6db8ff, 0x6fffc4, 0xbb8bff, 0xff7ec4, 0xffb875, 0xffe066, 0xb8f06a, 0xff8a7a};
static uint32_t tint(const char *who) {
  static char seen[8][20];
  static int n;
  uint32_t h = 5381;
  for (const char *p = who; *p; p++) h = h * 33 + *p;
  static uint8_t slot[8]; static uint8_t used;
  for (int i = 0; i < n; i++) if (!strcmp(seen[i], who)) return TINT[slot[i]];
  int k = h % 8;
  if (n == 8) return TINT[k];
  while (used >> k & 1) k = (k + 1) % 8;
  used |= 1 << k, slot[n] = k, strlcpy(seen[n++], who, 20);
  return TINT[k];
}
static uint32_t mix(uint32_t a, uint32_t b, float t) {
  const int k = halo_clamp01(t) * 256;
  uint32_t o = 0;
  for (int s = 0; s < 24; s += 8) o |= (uint32_t)((int)(a >> s & 255) + (((int)(b >> s & 255) - (int)(a >> s & 255)) * k >> 8)) << s;
  return o;
}
enum { QUIET, OFFLINE, FOCUS, PLUGGED, WORK, DONE, NEEDS };
static struct { int kind; uint32_t color, from; char tag[20], line[60]; int pct, need; } home = {OFFLINE, 0, 0, {}, {}, -1, 0};
static HaloSpring wipe = {1, 0, 1}, fill = {1, 0, 1}, badge = {1, 0, 1};
static uint32_t poke_until, dizzy_until, curious_until, plug_until, done_until;

// ---------- Drawing helpers ----------
static __thread int ox, oy;
static __thread float oa;
static int glyph(const Font &f, char c) { int k = (uint8_t)c - f.first; return k < 0 || k >= f.count ? 0 : k; }
static int tw(const Font &f, const char *s, int n = 999) {
  int w = 0;
  for (; *s && n--; s++) w += f.w[glyph(f, *s)];
  return w;
}
// align: 0 left, 1 centre, 2 right. lo/hi clip rows (screen space before offset).
static void text(const Font &f, const char *s, int x, int y, uint32_t rgb, int align = 0, float alpha = 1, int maxw = 999,
                 int n = 999, int lo = -999, int hi = 999) {
  x += ox, y += oy, lo += oy, hi += oy;
  alpha *= oa;
  if (alpha < .01f || !halo_hits(0, y, 239, y + f.h)) return;
  int full = tw(f, s, n);
  const bool cut = full > maxw;
  const int dots = f.w[glyph(f, 127)];
  if (cut) full = maxw;
  if (align) x -= align == 1 ? full / 2 : full;
  const int stop = x + maxw - (cut ? dots : 0), al = alpha * 256;
  const int r5 = rgb >> 19, g6 = rgb >> 10 & 63, b5 = rgb >> 3 & 31;
  const uint16_t solid = halo_565(rgb);
  bool last = false;
  for (; *s && n-- && !last; s++) {
    int k = glyph(f, *s);
    if (cut && x + f.w[k] > stop) k = glyph(f, 127), last = true;
    const int w = f.w[k];
    const int u0 = max(x, hb.x0), u1 = min(hb.x1, x + w - 1);
    if (u0 <= u1) {
      const uint8_t *a = f.d + f.o[k];
      for (int v = max(max(hb.y, y), lo), e = min(min(hb.y + hb.rows, y + f.h), hi); v < e; v++) {
        const uint8_t *src = a + (v - y) * w - x;
        uint16_t *row = halo_row(v);
        for (int u = u0; u <= u1; u++) {
          const int c = src[u];
          if (!c) continue;
          if (c == 255 && al == 256) row[u] = solid;
          else halo_blend(row + u, r5, g6, b5, (c + 1) * al >> 8);
        }
      }
    }
    x += w;
  }
}
static void eyes(const uint8_t *m, int w, int h, int cx, int cy, uint32_t rgb, float open = 1, float alpha = 1) {
  cx += ox, cy += oy;
  alpha *= oa;
  const float half = max(1.2f, h * open / 2);
  if (!halo_hits(cx - w / 2, cy - half, cx + w / 2, cy + half)) return;
  for (int v = max(hb.y, (int)(cy - half)); v < min(hb.y + hb.rows, (int)(cy + half + 1)); v++) {
    const int sy = (v - cy + half) / (2 * half) * h;
    if (sy < 0 || sy >= h) continue;
    for (int u = max(hb.x0, cx - w / 2); u <= min(hb.x1, cx - w / 2 + w - 1); u++) {
      const int c = m[sy * w + u - cx + w / 2];
      if (c) halo_blend(halo_row(v) + u, rgb >> 19, rgb >> 10 & 63, rgb >> 3 & 31, (int)((c + 1) * alpha));
    }
  }
}
static void box(float x, float y, float w, float h, float r, uint32_t c, float alpha = 1) {
  halo_rrect(x + ox, y + oy, x + w - 1 + ox, y + h - 1 + oy, r, c, alpha * oa);
}
static void line(float x, float y, float a, float b, uint32_t c, float w = 3, float alpha = 1) {
  halo_line(x + ox, y + oy, a + ox, b + oy, w, c, alpha * oa);
}
static uint32_t wash(float t) {
  t = (t - halo_floor(t)) * 5;
  const int i = min((int)t, 4), k = (t - i) * 256;
  const uint32_t a = WASH[i], b = WASH[i + 1];
  uint32_t o = 0;
  for (int s = 0; s < 24; s += 8) o |= (uint32_t)((int)(a >> s & 255) + (((int)(b >> s & 255) - (int)(a >> s & 255)) * k >> 8)) << s;
  return o;
}

// ---------- Edge light ----------
// Path runs clockwise from top centre along an outer rounded rectangle. s is 0..1 along it.
static const float E0 = 2, E1 = 237, ER = 34, ES = (E1 - E0) - 2 * ER, EA = HALO_PI / 2 * ER, EP = 4 * (ES + EA);
static void edge_point(float t, float &x, float &y) {
  t = (t - halo_floor(t)) * EP + ES / 2;
  const float seg = ES + EA;
  int side = 0;
  while (t >= seg) t -= seg, side++;
  side &= 3;
  float u, v;
  if (t < ES) u = E0 + ER + t, v = E0;
  else {
    const float a = (t - ES) / ER;
    u = E1 - ER + sinf(a) * ER, v = E0 + ER - cosf(a) * ER;
  }
  const float c = (E0 + E1) / 2, du = u - c, dv = v - c;
  if (side == 0) x = c + du, y = c + dv;
  else if (side == 1) x = c - dv, y = c + du;
  else if (side == 2) x = c - du, y = c - dv;
  else x = c + dv, y = c - du;
}
static float fast_atan(float y, float x) {  // first quadrant
  if (y > x) return HALO_PI / 2 - fast_atan(x, y);
  const float z = x > 0 ? y / x : 0;
  return z * (0.7854f + 0.273f * (1 - z));
}
static void edge_draw() {
  const float A = ring_a.x;
  if (A < .01f) return;
  static const uint8_t bayer[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
  const float th = ring_th, glow = edge_mode == 3 ? 13 : 8, reach = th + glow + 1, c = (E0 + E1) / 2;
  const float val = ring_v.x, comet = .27f;
  for (int y = hb.y; y < hb.y + hb.rows; y++) {
    uint16_t *row = halo_row(y);
    const bool cap = y < E0 + reach || y > E1 - reach;
    const bool corner_row = y < E0 + ER || y > E1 - ER;
    const int in = corner_row ? E0 + ER : E0 + reach;
    for (int x = hb.x0; x <= hb.x1; x++) {
      if (!cap && x > in && x < 239 - in) { x = 239 - in; if (x > hb.x1) break; }
      const float dx = x - c, dy = y - c, ax = fabsf(dx), ay = fabsf(dy), k = ES / 2;
      float d, s;
      // Rotate into the top-side frame.
      if (ax > k && ay > k) {
        const float px = ax - k, py = ay - k, rr = halo_sqrt(px * px + py * py);
        d = ER - rr;
        if (d > reach || d < -1) continue;
        const float a = fast_atan(px, py) * ER;  // 0 at the horizontal side, EA at the vertical side
        if (dx > 0) s = dy < 0 ? k + a : k + ES + EA + (EA - a);
        else s = dy > 0 ? k + 2 * (ES + EA) + a : k + 3 * (ES + EA) + (EA - a);
      } else if (ay >= ax) {
        d = c - E0 - ay;
        s = dy < 0 ? (dx < 0 ? EP + dx : dx) : 2 * (ES + EA) - dx;
      } else {
        d = c - E0 - ax;
        s = dx > 0 ? ES + EA + dy : 3 * (ES + EA) - dy;
      }
      if (d > reach || d < -1) continue;
      s /= EP;
      float lit = 1, track = 0;
      if (edge_mode == 1) {
        lit = halo_clamp01((val - s) * EP + .5f);
        track = .13f;
      } else if (edge_mode == 2) {
        float b = val - s;
        b -= halo_floor(b);
        lit = b < comet ? (1 - b / comet) * (1 - b / comet) : halo_clamp01(1 - (1 - b) * EP / 3);
      }
      const float body = halo_clamp01(d + .5f) * halo_clamp01(th - d + .5f);
      float g = d > th ? 1 - (d - th) / glow : 1;
      g = g < 0 ? 0 : g * g * .34f * halo_clamp01(d + .5f);
      const float k1 = max(body, g) * lit * A, k0 = body * track * (1 - lit) * A;
      if (k1 < .004f && k0 < .004f) continue;
      const uint32_t rgb = wash(s + spin);
      const int q = bayer[(y & 3) * 4 + (x & 3)];
      const uint32_t was = __builtin_bswap16(row[x]);
      int R = (was >> 11) + ((int)(((rgb >> 16) * k1 + 255 * k0)) * 2 + q) / 16;
      int G = (was >> 5 & 63) + ((int)(((rgb >> 8 & 255) * k1 + 255 * k0)) * 4 + q) / 16;
      int B = (was & 31) + ((int)(((rgb & 255) * k1 + 255 * k0)) * 2 + q) / 16;
      R = min(R, 31), G = min(G, 63), B = min(B, 31);
      row[x] = __builtin_bswap16(R << 11 | G << 5 | B);
    }
  }
}

// ---------- Content ----------
static int pending() { int n = 0; for (int i = 0; i < nmsg; i++) n += inbox[i].ans < 0; return n; }
static int first_pending() { for (int i = 0; i < nmsg; i++) if (inbox[i].ans < 0) return i; return -1; }
static void ago(char *o, uint32_t at) {
  const uint32_t m = (now - at) / 60000;
  if (!m) strcpy(o, "now");
  else if (m < 60) sprintf(o, "%um", (unsigned)m);
  else sprintf(o, "%uh", (unsigned)(m / 60 % 1000));
}
static void mmss(char *o, int s) { sprintf(o, "%d:%02d", s / 60 % 1000, s % 60); }
static float squeeze(int id) { return press_id == id ? pressed.x : 0; }


// ---------- The eyes ----------
// The logo's two scribbles, kept as strokes so they can blink, look around, smile and wobble.
static const float SCRIBBLE[2][36] = {
  {43.55,93.61,64.69,81.41,36.48,108.04,79.67,83.11,35.93,122.88,91.58,90.74,38.9,132.69,97.66,98.76,42.44,138.88,100.43,105.4,46.9,143.83,101.97,112.04,55.08,149.51,101.83,122.52,73.01,152.43,94.14,140.23},
  {145.65,93.61,166.79,81.41,140.83,101.52,175.58,81.46,138.3,109.53,183.18,83.63,137.55,117.43,189.67,87.33,139.67,129.39,197.88,95.78,142.92,136.32,201.52,102.48,149.03,143.86,204.07,112.08,159.14,150.37,203.51,124.75,169.28,152.61,199.82,134.98}};
static const int DOTS[2] = {16, 18};
struct Look { float x, y, w, h, smile, sleep, dizzy, pen; };
static Look look = {0, 0, 1, .4f, 0, 0, 0, 10};
static float eye_p[2][18][2], eye_pen = 10, eye_box[4];
static int boil;
static void shape_eyes() {
  float x0 = 999, y0 = 999, x1 = -999, y1 = -999;
  static const float mid[2] = {69, 170.8f};
  const float hop = (int32_t)(poke_until - now) > 0 ? fabsf(sinf((poke_until - now) * .0105f)) * 9 : 0;
  for (int e = 0; e < 2; e++)
    for (int i = 0; i < DOTS[e]; i++) {
      const float t = 2.f * i / (DOTS[e] - 1) - 1, bow = 1 - t * t;
      float x = (SCRIBBLE[e][2 * i] - mid[e]) * look.w, y = (SCRIBBLE[e][2 * i + 1] - 117) * look.h * eye_open;
      const uint32_t r = (boil * 131 + e * 17 + i) * 2654435761u;   // hand-drawn wobble
      x += ((r >> 24) / 255.f - .5f) * 2.6f, y += ((r >> 16 & 255) / 255.f - .5f) * 2.6f * eye_open;
      x += (t * 31 - x) * look.smile, y += (11 - 27 * bow - y) * look.smile;
      x += (t * 29 - x) * look.sleep, y += (6 + 9 * bow - y) * look.sleep;
      if (look.dizzy > .01f) {
        const float a = i * .82f + now * .009f, q = 3 + i * 2;
        x += (cosf(a) * q - x) * look.dizzy, y += (sinf(a) * q - y) * look.dizzy;
      }
      x = 120 + (e ? REST_X : -REST_X) + look.x + x * 1.06f, y = REST_Y + look.y - hop + y * 1.06f;
      eye_p[e][i][0] = x, eye_p[e][i][1] = y;
      x0 = min(x0, x), y0 = min(y0, y), x1 = max(x1, x), y1 = max(y1, y);
    }
  eye_pen = look.pen;
  const float m = eye_pen / 2 + 2;
  eye_box[0] = x0 - m, eye_box[1] = y0 - m, eye_box[2] = x1 + m, eye_box[3] = y1 + m;
}
[[maybe_unused]] static void draw_eyes(uint32_t rgb, int dy = 0) {
  if (!halo_hits(eye_box[0] + ox, eye_box[1] + oy + dy, eye_box[2] + ox, eye_box[3] + oy + dy)) return;
  rgb = mix(0, rgb, oa);   // strokes overlap, so fade the color and not the coverage
  for (int e = 0; e < 2; e++)
    for (int i = 0; i < DOTS[e] - 1; i++)
      halo_line(eye_p[e][i][0] + ox, eye_p[e][i][1] + oy + dy, eye_p[e][i + 1][0] + ox, eye_p[e][i + 1][1] + oy + dy, eye_pen, rgb, 1);
}
// Moves the eyes toward their mood. Returns true when they changed.
static bool move_eyes(float dt) {
  static uint32_t glance_at, boil_at; static float gx, gy; static int step;
  Look g = {0, 0, 1, 1, 0, 0, 0, 10};
  const int k = home.kind;
  const bool voice_on = over == O_VOICE && sheet.target > 0, bright = (int32_t)(awake_until - now) > 0;
  const auto on = [](uint32_t t) { return (int32_t)(t - now) > 0; };
  if ((int32_t)(now - glance_at) > 0) {
    const uint32_t r = (now ^ ++step * 40503u) * 2654435761u >> 8;
    if (k == WORK) { static const int8_t path[6] = {-13, -5, 6, 12, 2, -9}; gx = path[step % 6], gy = step % 6 == 3 ? 5 : 1; glance_at = now + 420 + r % 500; }
    else if (k == NEEDS || home.need) gx = step % 3 ? 7 : -4, gy = step % 3 ? 0 : 4, glance_at = now + 900 + r % 900;
    else { gx = step & 1 ? 0 : (int)(r % 29) - 14, gy = step & 1 ? 0 : (int)(r / 64 % 13) - 6; glance_at = now + (step & 1 ? 2400 + r % 3600 : 700 + r % 700); }
  }
  g.x = gx, g.y = gy;
  if (voice_on) {
    g.x = g.y = 0;
    if (voice.st == 1) g.w = g.h = 1.06f + board_voice_level() * .0006f; else if (voice.st == 2) g.smile = 1, g.pen = 15; else g.h = .45f, g.y = 6;
    if (voice.cancel) g.h = .5f, g.y = -8;
  } else if (on(dizzy_until)) g.dizzy = 1, g.pen = 7, g.x = g.y = 0;
  else if (on(poke_until) || k == DONE || k == PLUGGED) g.smile = 1, g.pen = 15, g.x = 0, g.y = 0;
  else if (on(curious_until)) g.w = g.h = 1.16f, g.x = g.y = 0;
  else if (k == OFFLINE) g.sleep = 1, g.pen = 11, g.x = 0, g.y = 0;
  else if (k == FOCUS) g.h = .5f, g.w = 1.04f, g.y = 0, g.x *= .4f;
  else if (k == NEEDS) g.w = g.h = 1.04f, g.y += 3;
  else if (k == QUIET && !bright && now - awake_until > 240000) g.sleep = 1, g.pen = 11, g.x = 0, g.y = sinf(now * .0012f) > 0 ? 3 : 0;
  bool moved = false;
  float *f = &look.x; const float *t = &g.x;
  static const float rate[8] = {16, 16, 14, 14, 13, 6, 9, 13}, snap[8] = {.15f, .15f, .003f, .003f, .004f, .004f, .004f, .05f};
  for (int i = 0; i < 8; i++) {
    if (f[i] == t[i]) continue;
    f[i] += (t[i] - f[i]) * min(1.f, dt * rate[i]);
    if (fabsf(t[i] - f[i]) < snap[i]) f[i] = t[i];
    moved = true;
  }
  const int every = k == WORK ? 110 : bright ? 260 : 0;   // the line stays alive, and rests when the screen dims
  if (every && look.sleep < .5f && now - boil_at > (uint32_t)every) boil_at = now, boil++, moved = true;
  static float last_open = 1; static bool hopping;
  const bool hop = on(poke_until);
  if (last_open != eye_open || look.dizzy > 0 || hop || hopping) moved = true;
  last_open = eye_open, hopping = hop;
  if (!moved && eye_box[2]) return false;
  shape_eyes();
  return true;
}

// ---------- Home ----------
static int spaced(const char *s) { int w = 0; for (; *s; s++) w += f13.w[glyph(f13, *s)] + 1; return w; }
// A small capsule with a name in capitals, then a dot for every other agent at work.
static void tag(const char *who, int cx, int y, uint32_t bg, uint32_t fg, int pct = -1, bool others = false) {
  char s[40]; int n = 0;
  for (; who[n] && n < 19; n++) s[n] = who[n] >= 'a' && who[n] <= 'z' ? who[n] - 32 : who[n];
  s[n] = 0;
  if (pct >= 0) sprintf(s + n, "  %d%%", pct);
  int extra = 0;
  if (others) for (int i = 0; i < njobs; i++) extra += jobs[i].st == 1 && strcmp(jobs[i].who, who);
  const int w = spaced(s) + 22 + extra * 13;
  int x = cx - w / 2;
  box(x, y, w, 25, 12.5f, bg);
  x += 11;
  for (const char *p = s; *p; p++) { text(f13, p, x, y + 5, fg, 0, 1, 999, 1); x += f13.w[glyph(f13, *p)] + 1; }
  if (others) for (int i = 0; i < njobs; i++) if (jobs[i].st == 1 && strcmp(jobs[i].who, who)) { x += 13; halo_circle(x - 4 + ox, y + 12.5f + oy, 4, tint(jobs[i].who), oa); }
}
[[maybe_unused]] static void flood() {
  if (!home.color && !home.from) return;
  const float R = wipe.x * 196, up = 240 - fill.x * 240;
  const uint16_t was = halo_565(mix(0, home.from, oa)), full = halo_565(mix(0, home.color, oa)), low = halo_565(mix(0, home.color, oa * .7f));
  const int a = max(hb.x0, ox), b = min(hb.x1, ox + 239);
  for (int y = hb.y; y < hb.y + hb.rows; y++) {
    const float d = y - oy - REST_Y, q = R * R - d * d;
    const int half = wipe.x >= 1 ? 999 : q > 0 ? halo_sqrt(q) : -1;
    const uint16_t c = y - oy >= up ? full : low;
    uint16_t *row = halo_row(y);
    for (int x = a; x <= b; x++) row[x] = abs(x - ox - 120) <= half ? c : was;
  }
}
static void mdDrawStr(const char *s, uint32_t accent, int viewTop, int viewBot, float q, bool centerShort);
static void mdLayoutStr(const char *s, int viewH, bool scrollBottom);
#include "pile.inc"
static void buzzIfOn(int e){if(haptics)board_buzz(e);}
static void chirpIfOn(int i){if(sounds)board_chirp(i);}
// Decides what Home shows. Returns true when the picture has to change as a whole.
static bool direct(bool bright) {
  auto was = home;
  const auto on = [](uint32_t t) { return (int32_t)(t - now) > 0; };
  static uint32_t turn;
  if (njobs) {
    if (stage >= njobs) stage = 0;
    int n = 0; for (int i = 0; i < njobs; i++) n += jobs[i].st == 1;
    if (now - turn > 4500 || !jobs[stage].st) { turn = now; if (n > 1 || jobs[stage].st != 1) for (int i = 1; i <= njobs; i++) if (jobs[(stage + i) % njobs].st == 1) { stage = (stage + i) % njobs; break; } }
    if (on(done_until)) for (int i = 0; i < njobs; i++) if (jobs[i].st == 2) stage = i;
    job = jobs[stage];
  } else job.st = 0;
  home.need = pending() + asks;
  home.tag[0] = home.line[0] = 0, home.pct = -1, home.color = 0;
  const int p = first_pending();
  if (job.st == 2 && on(done_until)) home.kind = DONE, home.color = tint(job.who), strlcpy(home.tag, job.who, 20), strlcpy(home.line, job.what[0] ? job.what : "Done", 60);
  else if (focus.st) { home.kind = FOCUS; strcpy(home.tag, focus.st == 1 ? "Focus" : "Paused"); mmss(home.line, focus.left); }
  else if (on(plug_until)) { home.kind = PLUGGED, home.color = MINT; strcpy(home.tag, "Charging"); if (board.battery >= 0) sprintf(home.line, "%d%%", board.battery); }
  else if (job.st == 1) {
    home.kind = WORK, home.color = tint(job.who), strlcpy(home.tag, job.who, 20), strlcpy(home.line, job.what, 60);
    if (job.pct >= 0) home.pct = job.pct * 100 + .5f;
  } else if (home.need) {
    home.kind = NEEDS;
    const char *who = p >= 0 ? inbox[p].from : asker;
    home.color = tint(who), strlcpy(home.tag, who, 20);
    strlcpy(home.line, p < 0 ? "Needs app review" : inbox[p].screen ? "Made you a screen" : inbox[p].body, 60);
  } else if (board.link == 0) home.kind = OFFLINE, strcpy(home.line, "Offline");
  else { home.kind = QUIET; if (bright) strcpy(home.line, "Hold to talk"); }
  if (home.color != was.color) {
    home.from = was.color; halo_spring_set(wipe, 0), wipe.target = 1;
    if (home.pct >= 0) halo_spring_set(fill, 0); else halo_spring_set(fill, 1);
  }
  fill.target = home.pct >= 0 ? job.pct : 1;
  if(home.need>was.need&&botId(asker)>=0)chirpIfOn(botId(asker));
  if (home.need > was.need) halo_spring_set(badge, .4f), badge.target = 1;
  return memcmp(&was, &home, sizeof home);
}
static void spark(const float *v, int n, float x, float y, float w, float h, int32_t color, float p) {
  if (n < 2) return;
  float lo = v[0], hi = v[0];
  for (int i = 1; i < n; i++) lo = min(lo, v[i]), hi = max(hi, v[i]);
  if (hi - lo < 1e-3f) lo -= 1, hi += 1;
  float px = 0, py = 0;
  for (int i = 0; i < n; i++) {
    const float a = x + w * i / (n - 1), b = y + h - (v[i] - lo) / (hi - lo) * h * p;
    if (i) line(px, py, a, b, color < 0 ? wash((float)i / n * .8f) : color, 3);
    px = a, py = b;
  }
  halo_circle(px + ox, py + oy, 4.5f, WHITE, oa);
}
static void meter(float x, float y, float w, float h, float v, int32_t color) {
  box(x, y, w, h, h / 2, PANEL2);
  const float f = max(h, w * halo_clamp01(v));
  if (v <= 0) return;
  if (color >= 0) { box(x, y, f, h, h / 2, color); return; }
  // Gradient fill: rounded ends, wash through the middle.
  box(x, y, h, h, h / 2, wash(0));
  box(x + f - h, y, h, h, h / 2, wash(.8f * f / w));
  for (int u = max((int)hb.x0, (int)(x + h / 2) + ox); u <= min((int)hb.x1, (int)(x + f - h / 2) + ox); u++) {
    const uint16_t c = halo_565(wash((u - ox - x) / w * .8f));
    for (int r = max(hb.y, (int)y + oy); r < min(hb.y + hb.rows, (int)(y + h) + oy); r++) halo_row(r)[u] = c;
  }
}
static int feeds() { int n = 0; for (auto &f : feed) n += f.on; return n; }
static int chip(int slot) { for (int i = 0; i < 4; i++) if (feed[i].on && i != hero && !slot--) return i; return -1; }
static void draw_live() {
  if (!feeds()) {
    eyes(eye_l, eye_l_w, eye_l_h, 120, 82, WHITE, eye_open);
    text(f19, "Nothing live yet", 120, 124, WHITE, 1);
    text(f15, "Agents pin numbers here", 120, 150, MUTED, 1);
    return;
  }
  const Feed &f = feed[hero];
  const float s = swap_.x, keep = oa;
  const int others = feeds() - 1, yo = others ? 0 : 22;
  text(f19, f.label, 22, 20 + yo, MUTED, 0, 1, 130);
  if (now - f.at > 120000) { char t[12], u[20]; ago(t, f.at); sprintf(u, "%s ago", t); text(f15, u, 218, 23 + yo, PEACH, 2); }
  oa = keep * halo_clamp01(s);
  const int slide = (1 - s) * 26;
  text(f56, f.value, 20, 40 + yo + slide, WHITE, 0, 1, 204);
  oa = keep;
  if (f.n > 1) spark(f.hist, f.n, 24, 114 + yo, 190, 36, -1, halo_clamp01(s));
  else if (f.pct >= 0) meter(22, 128 + yo, 196, 12, f.pct * s, -1);
  const int w = others ? (204 - 8 * (others - 1)) / others : 0;
  for (int i = 0; i < others; i++) {
    const Feed &g = feed[chip(i)];
    const int x = 18 + i * (w + 8);
    const float q = squeeze(20 + i) * 3;
    box(x + q, 166 + q, w - 2 * q, 52 - 2 * q, 17, PANEL);
    text(f15, g.label, x + 11, 172, MUTED, 0, 1, w - 18);
    text(f19, g.value, x + 11, 190, WHITE, 0, 1, w - 18);
  }
}
#include "md.inc"
static void draw_inbox() {
  if (!nmsg) {
    eyes(eye_l, eye_l_w, eye_l_h, 120, 82, WHITE, eye_open);
    text(f19, "All caught up", 120, 124, WHITE, 1);
    text(f15, "Questions land here", 120, 150, MUTED, 1);
    return;
  }
  text(f19, "Inbox", 22, 16, WHITE);
  for (int i = 0; i < nmsg; i++) {
    const Msg &m = inbox[i];
    const int y = 46 + i * 58;
    const bool open = m.ans < 0;
    const float q = squeeze(30 + i) * 3;
    char t[16]; ago(t, m.at);
    box(18 + q, y + q, 204 - 2 * q, 52 - 2 * q, 17, open ? tint(m.from) : PANEL);
    text(f19, m.from, 30, y + 5, open ? INK : WHITE, 0, 1, 138);
    text(f15, t, 210, y + 8, open ? 0x2c2c30 : MUTED, 2);
    char prev[64];
    if (!m.screen) mdPlain(m.body, prev, sizeof prev);
    text(f15, open ? (m.screen ? "Made you a screen" : prev) : m.nbtn ? m.btn[max(0, m.ans - 1)] : "Read", 30, y + 28,
         open ? 0x2c2c30 : tint(m.from), 0, 1, 180);
  }
}
static void draw_dots() {
  for (int i = 0; i < 3; i++) {
    const float on = 1 - halo_clamp01(fabsf(pager.x - i)), w = 5 + on * 9;
    float x = 120 + (i - 1) * 13;
    if (pager.x > i) x -= 4.5f * halo_clamp01(pager.x - i) ;
    if (pager.x < i) x += 4.5f * halo_clamp01(i - pager.x);
    const bool hot = i == INBOX && pending();
    const uint32_t c = home.color ? mix(WHITE, INK, 1 - fabsf(pager.x - HOME)) : WHITE;
    halo_rrect(x - w / 2, 226, x + w / 2, 230, 2.5f, hot && on < .5f && !home.color ? PEACH : c, .3f + .7f * on);
  }
}
static void tick_mark(float x, float y, uint32_t c, float p) {
  const float a = halo_clamp01(p * 2), b = halo_clamp01(p * 2 - 1);
  line(x - 9, y, x - 9 + 6 * a, y + 6 * a, c, 3.5f);
  if (b > 0) line(x - 3, y + 6, x - 3 + 12 * b, y + 6 - 13 * b, c, 3.5f);
}
static void chevron() { line(204, 24, 211, 31, MUTED, 3); line(211, 31, 218, 24, MUTED, 3); }
static void button(int id, float x, float w, const char *s, bool strong, uint32_t c = WHITE) {
  const float q = squeeze(id) * 3;
  const int d=roundf(64-2*q),cx=roundf(x+w/2),cy=194;
  const bool yes=!strcasecmp(s,"yes"),no=!strcasecmp(s,"no");
  uint32_t dye=yes?MINT:no?WHITE:strong?mix(c,WHITE,.55f):0xdcdce2;
  int width=max(d,min(int(w-2*q),tw(f15,s,strlen(s))+26));
  int l=cx-width/2+ox,t=cy-d/2+oy;
  if(!halo_hits(l,t,l+width,t+d))return;
  for(int y=max(t,hb.y);y<min(t+d,hb.y+hb.rows);y++){
    auto dst=halo_row(y);auto src=fur[13]+128*((y-t)*128/d);
    for(int u=max(l,hb.x0);u<=min(l+width-1,hb.x1);u++){
      int a=src[(u-l)*128/width];if(a<16)continue;
      int k=145+10*(a&15);
      halo_blend(dst+u,min(31,(int)(dye>>16)*k>>11),min(63,(int)(dye>>8&255)*k>>10),min(31,(int)(dye&255)*k>>11),(a>>4)*17*oa);
    }
  }
  if(yes){line(cx-12,194,cx-4,202,INK,5);line(cx-4,202,cx+12,185,INK,5);}
  else if(no){line(cx-9,185,cx+9,203,INK,5);line(cx-9,203,cx+9,185,INK,5);}
  else text(f15,s,cx,185,INK,1,1,width-12);
}
static void slot(const Msg &m, int i, float &x, float &w) {
  const int n = max(1, m.nbtn);
  w = (204.f - 8 * (n - 1)) / n;
  x = 18 + i * (w + 8);
}
static void draw_ops(float p) {
  for (int i = 0; i < nops; i++) {
    const Op &o = ops[i];
    const float *v = o.v;
    const float keep = oa;
    const float q = halo_clamp01(p * 1.5f - i * .5f / max(1, nops));
    oa *= q;
    const uint32_t c = o.color < 0 ? wash(o.a[0] / 300.f) : o.color;
    if (o.k == 'T') {
      const Font &f = o.a[2] >= 50 ? f56 : o.a[2] >= 25 ? f27 : o.a[2] >= 18 ? f19 : f15;
      text(f, o.s, o.a[0], o.a[1] + (1 - q) * 10, c, o.a[3], 1, o.a[3] == 0 ? 226 - o.a[0] : 212);
    } else if (o.k == 'M') meter(o.a[0], o.a[1], o.a[2], o.a[3], v[0] * q, o.color);
    else if (o.k == 'S') spark(v, o.n, o.a[0], o.a[1], o.a[2], o.a[3], o.color, q);
    else if (o.k == 'B') {
      float hi = 1e-6f;
      for (int k = 0; k < o.n; k++) hi = max(hi, v[k]);
      const float w = (float)o.a[2] / max(1, o.n);
      for (int k = 0; k < o.n; k++) {
        const float h = max(4.f, o.a[3] * v[k] / hi * q);
        box(o.a[0] + k * w, o.a[1] + o.a[3] - h, w - 4, h, min(5.f, (w - 4) / 2), o.color < 0 ? wash(k * .8f / o.n) : o.color);
      }
    } else if (o.k == 'R') {
      halo_ring(o.a[0] + ox, o.a[1] + oy, o.a[2], max(4, o.a[2] / 6), .999f, PANEL2, 0, oa);
      const int seg = 40;
      const float r = o.a[2], end = halo_clamp01(v[0]) * q * seg;
      for (int k = 0; k < end; k++) {
        const float a = k * 2 * HALO_PI / seg, b = min((float)k + 1, end) * 2 * HALO_PI / seg;
        line(o.a[0] + sinf(a) * r, o.a[1] - cosf(a) * r, o.a[0] + sinf(b) * r, o.a[1] - cosf(b) * r,
             o.color < 0 ? wash(k * .8f / seg) : o.color, max(4, o.a[2] / 6));
      }
    } else if (o.k == 'P') box(o.a[0], o.a[1], o.a[2], o.a[3], o.a[4], c);
    oa = keep;
  }
}
static void draw_msg() {
  const Msg &m = cur;
  const int bi = botId(m.from);
  const uint32_t accent = bi >= 0 ? colors[bi] : tint(m.from);
  if (m.screen) draw_ops(grow.x);
  else if (m.md) {
    tag(m.from, 120, 15, mix(0, accent, .28f), accent);
    mdDraw(m, accent);
  } else {
    tag(m.from, 120, 17, mix(0, accent, .28f), accent);
    const Font &f = m.big ? f27 : f19;
    const int lh = m.big ? 33 : 24, top = 50 + (112 - m.lines * lh) / 2;
    int a = 0;
    for (int i = 0; i < m.lines; i++) {
      const float q = halo_clamp01(grow.x * 1.6f - i * .15f);
      text(f, m.body + a, 120, top + i * lh + (1 - q) * 12, WHITE, 1, q, 999, m.brk[i] - a);
      a = m.brk[i];
      while (m.body[a] == ' ') a++;
    }
  }
  if (!m.screen) chevron();
  if(!m.screen&&m.ans<0&&m.nbtn==2&&botId(m.from)>=0&&
     !strcasecmp(m.btn[0],"yes")&&!strcasecmp(m.btn[1],"no")){
    plush(botId(m.from),120,226+3*sinf(now*.006f),96,true);
  }
  if (m.ans < 0) {
    if(m.question&&botId(m.from)>=0){
      box(0,0,240,44,0,0);text(f15,m.from,12,12,accent,0,1,104);text(f15,"Hold to reply",174,12,MINT,1);chevron();
    }
    if (!m.nbtn) button(40, 18, 204, m.question?"Hold to reply":"Got it", true, accent);
    else for (int i = 0; i < m.nbtn; i++) { float x, w; slot(m, i, x, w); button(40 + i, x, w, m.btn[i], !i, accent); }
  } else {
    // The chosen answer grows to fill the row and confirms itself.
    float x, w; slot(m, max(0, m.ans - 1), x, w);
    const float p = halo_clamp01(chosen.x), l = x + (18 - x) * p, ww = w + (204 - w) * p;
    box(l, 168, ww, 54, 20, accent);
    const char *s = m.nbtn ? m.btn[max(0, m.ans - 1)] : "Got it";
    const int sw = min(tw(f19, s), 140);
    text(f19, s, l + ww / 2 + 14 * p, 183, INK, 1, 1, 140);
    tick_mark(l + ww / 2 - sw / 2 - 5 * p, 194, INK, p);
  }
}
static void draw_focus() {
  char t[12]; mmss(t, focus.left);
  text(f19, focus.st == 1 ? "Focus" : focus.st == 2 ? "Paused" : "Focus for", 22, 17, MUTED);
  chevron();
  text(f56, t, 120, 66, WHITE, 1);
  if (!focus.st) {
    text(f15, "Tap - or + for five minutes", 120, 134, MUTED, 1);
    for (int i = 0; i < 2; i++) {
      const float q = squeeze(50 + i) * 3, x = i ? 168 : 18;
      box(x + q, 168 + q, 54 - 2 * q, 54 - 2 * q, 20, PANEL2);
      line(x + 19, 195, x + 35, 195, WHITE);
      if (i) line(x + 27, 187, x + 27, 203, WHITE);
    }
    button(52, 80, 80, "Start", true);
  } else {
    text(f15, focus.st == 1 ? "The edge drains as you go" : "Take your time", 120, 134, MUTED, 1);
    button(52, 18, 126, focus.st == 1 ? "Pause" : "Resume", true);
    button(53, 152, 70, "End", false);
  }
}
#include "captions.inc"
void paint_screen() {
  ox = oy = 0, oa = 1;
  const float up = sheet.x;
  if (up < .999f || !over) {
    const float back = halo_clamp01(up);
    for (int i = 0; i < 3; i++) {
      const float d = i - pager.x;
      if (fabsf(d) > .997f) continue;
      ox = lroundf(d * 240), oy = -back * 18, oa = (1 - .5f * fabsf(d)) * (1 - .8f * back);
      if (i == HOME) draw_home(); else if (i == LIVE) draw_live(); else draw_inbox();
    }
    ox = oy = 0, oa = 1 - back;
    if (oa > .02f && pager.x!=HOME) draw_dots();
    oa = 1;
  }
  if (over && up > .001f) {
    ox = 0, oy = lroundf((1 - up) * 240), oa = 1;
    if (oy > 0) halo_rrect(0, oy, 239, 300, min(34, oy), over == O_VOICE ? voice_color() : 0);
    else if (up < .999f || over == O_VOICE) halo_rect(0, 0, 239, 239, over == O_VOICE ? voice_color() : 0);
    if (over == O_MSG) draw_msg(); else if (over == O_FOCUS) draw_focus(); else draw_voice();
  }
  ox = oy = 0, oa = 1;
  if(!over&&(arriving||appArrival())){
    halo_rect(0,0,239,239,0);text(f15,clk,18,14,WHITE,0,.84f);drawArrival();
  }else if(!over&&asks&&(int32_t)(askUntil-now)>0){
    box(8,72,224,96,24,PANEL);
    text(f19,asker,120,92,WHITE,1,1,206);
    text(f15,"Open app to review",120,128,MINT,1);
  }else if(over!=O_MSG&&(!chiefEyes||over))edge_draw();
}

// ---------- Behaviour ----------
static void wake(uint32_t ms = 45000) {
  if (sleeping) { sleeping = false; paint_all = true; halo_spring_set(dimmer, 40); dimmer.target = 255; }
  if ((int32_t)(now + ms - awake_until) > 0) awake_until = now + ms;
}
static void open_sheet(int kind) {
  over = kind; sheet.target = 1; close_at = 0;
  halo_spring_set(grow, 0), grow.target = 1;
  halo_spring_set(chosen, 0);
}
static void close_sheet() { sheet.target = 0; close_at = 0; }
static void go_sleep() {
  if (voice.st == 1) return;
  sleeping = true;
  fin = {};
  if (over) close_sheet();
  settings = peek = arriving = false;
  powerUntil = 0;
  awake_until = now;
  halo_spring_set(dimmer, 0); dimmer.target = 0;
  board_light(0);
}
static void wrap(Msg &m) {
  m.md = mdHas(m.body);
  if (m.md) return;
  for (int big = 1; big >= 0; big--) {
    const Font &f = big ? f27 : f19;
    const int cap = big ? 3 : 4;
    int a = 0, n = 0;
    while (m.body[a] && n < 8) {
      int e = a, good = a;
      while (m.body[e] && tw(f, m.body + a, e - a + 1) <= 198) { e++; if (!m.body[e] || m.body[e] == ' ') good = e; }
      if (good == a) good = max(e, a + 1);
      m.brk[n++] = good, a = good;
      while (m.body[a] == ' ') a++;
    }
    m.big = big, m.lines = n;
    if (n <= cap && !m.body[a]) return;
    if (!big) {  // Too long for the screen: end the last visible line with an ellipsis.
      m.lines = cap;
      int e = m.brk[cap - 1];
      const int s = m.brk[cap - 2] + 1;
      while (e > s && tw(f, m.body + s, e - s) > 180) e--;
      for (int k = e; k > s + 6; k--) if (m.body[k] == ' ') { e = k; break; }
      m.body[e] = 127, m.body[e + 1] = 0, m.brk[cap - 1] = e + 1;
    }
  }
}
static void show(const Msg &m) { arriving=false; cur = m; msgScroll = 0; msgMaxScroll = 0; if (cur.md) mdLayout(cur); open_sheet(O_MSG); if (cur.ans >= 0) halo_spring_set(chosen, 1); }
static void push(Msg &m) {
  m.at = now, m.ans = -1;
  if (!m.screen) wrap(m);
  if(m.question)m.md=true;
  int at = -1;
  for (int i = 0; i < nmsg; i++) if (inbox[i].id == m.id || (m.screen && inbox[i].screen)) at = i;
  if (at < 0 && nmsg == 3) { at = 2; for (int i = 2; i >= 0; i--) if (inbox[i].ans >= 0) { at = i; break; } }
  if (at < 0) at = nmsg++;
  for (int i = at; i > 0; i--) inbox[i] = inbox[i - 1];
  inbox[0] = m;
  buzzIfOn(m.nbtn ? 14 : 7);
  wake(); attention_until = now + 6000;
  if(!over&&!fin.down&&!m.screen){
    arriving=true;arrivalAt=now;arrivalId=m.id;paint_all=true;return;
  }
  if (!(over == O_VOICE && (voice.st == 1 || voice.st == 2)) && !(over == O_MSG && cur.ans < 0 && cur.id != m.id && sheet.target > 0)) show(m);
}
static void answer(int n) {
  cur.ans = n;
  for (int i = 0; i < nmsg; i++) if (inbox[i].id == cur.id) inbox[i].ans = n;
  halo_spring_set(chosen, 0), chosen.target = 1;
  buzzIfOn(1);
  attention_until = 0, close_at = now + 950;
}
static int hit(int x, int y) {
  if (over && sheet.target > 0) {
    if (over == O_VOICE) return 0;
    if (y < 52 && x > 176 && !(over == O_MSG && cur.screen)) return 60;
    if (over == O_MSG) {
      if (cur.ans >= 0) return 60;
      if (y < 156) return 0;
      const int n = max(1, cur.nbtn);
      return 40 + min(n - 1, max(0, x) * n / 240);
    }
    if (y < 156) return 0;
    if (focus.st) return x > 148 ? 53 : 52;
    return x < 76 ? 50 : x > 164 ? 51 : 52;
  }
  if(arriving||appArrival())return 86;
  if(asks&&(int32_t)(askUntil-now)>0)return 85;
  const int page = pager.target;
  if (page == HOME) return pileHit(x,y);
  if (page == LIVE) { const int n = feeds() - 1; return n > 0 && y > 156 ? 20 + min(n - 1, x * n / 240) : 0; }
  if (page == INBOX && y > 40) { const int i = (y - 43) / 58; return i >= 0 && i < nmsg ? 30 + i : 0; }
  return 0;
}
static void activate(int id) {
  if (!id) return;
  if(id>=80){
    if(id==86){
      if(arriving&&nmsg&&inbox[0].id==arrivalId)show(inbox[0]);
      else if(appArrival())askUntil=now+4700;
    }
    if(id==85)askUntil=0;
    if(id==80){sounds=!sounds;board_sound_set(sounds);chirpIfOn(4);}
    if(id==81)haptics=!haptics;
    if(id==82){h24=!h24;clk[0]=0;}
    if(id==87)autoSleep=!autoSleep;
    if(id==83)powerUntil=now+5000;
    if(id==84)settings=false;
    buzzIfOn(1);paint_all=true;return;
  }
  if(id>=70){
    buzzIfOn(1);paint_all=true;pickedAt=now;offsetTrail=0;
    if(id==78||id==79)chiefEyes=id==78&&chiefIndex()>=0;
    else if(id==77)powerUntil=0;
    else if(id==76){peek=false;picked=-1;}
    else if(id==75){peek=true;peekTab=0;mdLayoutStr(chatBuf[picked],180,true);}
    else {chiefEyes=false;picked=id-70;peek=true;peekTab=0;mdLayoutStr(chatBuf[picked],180,true);chirpIfOn(picked);}
    return;
  }
  if (id == 60) { close_sheet(); return; }
  if (id >= 40 && id < 43) { if(cur.question&&!cur.nbtn)return; if (cur.ans < 0) answer(cur.nbtn ? id - 39 : 1); return; }
  buzzIfOn(1);
  if(id==10&&asks&&first_pending()<0)askUntil=now+6000;
  else if (id == 10 && first_pending() >= 0) show(inbox[first_pending()]);
  else if (id == 10 && focus.st) open_sheet(O_FOCUS);
  else if (id == 11) open_sheet(O_FOCUS);
  else if (id == 12 || id == 10) poke_until = now + 900;
  else if (id >= 20 && id < 23) { const int c = chip(id - 20); if (c >= 0) hero = c, halo_spring_set(swap_, 0), swap_.target = 1; }
  else if (id >= 30 && id < 33 && id - 30 < nmsg) show(inbox[id - 30]);
  else if (id == 50 || id == 51) focus.total = focus.left = constrain(focus.total + (id == 50 ? -300 : 300), 300, 5400);
  else if (id == 52) {
    if (focus.st == 1) focus.st = 2;
    else { focus.end = now + focus.left * 1000; if (!focus.st) close_at = now + 700; focus.st = 1; }
  } else if (id == 53) focus.st = 0, focus.left = focus.total, close_sheet();
}
static void voice_end(bool keep) {
  const bool brief = now - voice.t < 700;
  board_voice_stop(keep && !brief);
  if (!keep) { voice.st = 0; close_sheet(); buzzIfOn(1); return; }
  voice.st = brief ? 3 : 2, close_at = now + (brief?1900:45000);
  buzzIfOn(brief ? 1 : 10);
}
static bool questionOpen(){return over==O_MSG && sheet.target>0 && cur.question && cur.ans<0;}
#include "dial.inc"
static void touch(const TouchEvent &e) {
  static bool consumed=false;
  if(e.kind==0)consumed=board_quiet();
  if(e.kind==5||e.kind==3)board_quiet();
  if(consumed&&e.kind<=2){if(e.kind==2)consumed=false;return;}
  if (e.kind == 5) { go_sleep(); return; }
  if (sleeping) {
    if (e.kind == 0 || e.kind == 3) { wake(25000); buzzIfOn(1); }
    return;
  }
  if(e.kind>=3){keyEvent(e);return;}
  if(dialRecording||dialDown)return;
  wake();
  if (e.kind == 0) {
    fin = {};
    fin.down = true, fin.x0 = fin.x = e.x, fin.y0 = fin.y = e.y, fin.t0 = fin.tm = e.ms;
    fin.off0 = pager.x, fin.hit = press_id = hit(e.x, e.y);
    pressed.target = 1;
    return;
  }
  if (!fin.down) return;
  const float dt = max(1, (int)(e.ms - fin.tm)) / 1000.f;
  if (e.x != fin.x || e.y != fin.y) {
    fin.vx += ((e.x - fin.x) / dt - fin.vx) * .5f, fin.vy += ((e.y - fin.y) / dt - fin.vy) * .5f;
    fin.x = e.x, fin.y = e.y, fin.tm = e.ms;
  } else if (e.ms - fin.tm > 80) fin.vx = fin.vy = 0;
  const int dx = fin.x - fin.x0, dy = fin.y - fin.y0;
  if (fin.held) {
    voice.cancel = abs(dy)>55;
    if (e.kind == 2) { voice_end(!voice.cancel); fin.down = false; }
    return;
  }
  if (!fin.axis && (abs(dx) > 9 || abs(dy) > 9)) fin.axis = abs(dx) > abs(dy) ? 1 : 2, pressed.target = 0;
  if (e.kind == 1) return;
  fin.down = false, pressed.target = 0;
  if(fin.hit==86){if(!fin.axis)activate(86);else {arriving=false;askUntil=0;}paint_all=true;return;}
  const bool up = over && sheet.target > 0;
  if(!up&&fin.axis&&chiefEyes){chiefEyes=false;paint_all=true;return;}
  if(!up&&fin.axis&&settings){settings=false;powerUntil=0;paint_all=true;return;}
  if(!up&&fin.axis==1&&picked<0&&pager.target==HOME&&abs(dx)>32&&((dx<0&&groupNo+1<groups)||(dx>0&&groupNo>0))){
    wanted=groupNo+(dx<0?1:-1);selectAfter=-1;paint_all=true;return;
  }
  if(!up&&fin.axis==2&&picked<0&&pager.target==HOME&&abs(dy)>42){
   switchView(dy>0?3:1);return;
  }
  if(!up&&fin.axis&&picked>=0&&pager.target==HOME){
    if(peek){
     if(fin.axis==1){
      peekTab=(peekTab+(dx<0?1:2))%3;
      if(peekTab==0)mdLayoutStr(chatBuf[picked],180,true);
      else if(peekTab==1){activity=false;firstTask=0;}
      else {activity=true;offsetTrail=0;}
     }
     else if(peekTab==0){
      if(msgMaxScroll>0){
       if(dy<-18)msgScroll=min(msgMaxScroll,msgScroll+90);
       else if(dy>18){if(msgScroll>0)msgScroll=max(0,msgScroll-90);else if(dy>72){peek=false;picked=-1;}}
      }else if(dy>72){peek=false;picked=-1;}
     }
     else if(peekTab==1)firstTask=constrain(firstTask+(dy<0?3:-3),0,max(0,(counts[picked]-1)/3*3));
     else offsetTrail=dy<0&&trail[picked][5][0]?5:0;
    }
    else if(fin.axis==1){cycleBot(dx<0?1:-1);chirpIfOn(picked);}
    else if(dy<0){peek=true;peekTab=0;mdLayoutStr(chatBuf[picked],180,true);}else picked=-1;
    pickedAt=now;paint_all=true;return;
  }
  if (!fin.axis) activate(fin.hit);
  else if (up) {
    if (over == O_MSG && cur.md && msgMaxScroll > 0 && fin.axis == 2) {
      if (dy < -20) { msgScroll = min(msgMaxScroll, msgScroll + 76); paint_all = true; }
      else if (dy > 20) {
        if (msgScroll > 0) { msgScroll = max(0, msgScroll - 76); paint_all = true; }
        else if (dy > 64 || fin.vy > 450) close_sheet();
      }
      sheet.target = 1;
    } else if (fin.axis == 2 && (dy > 64 || fin.vy > 450)) close_sheet();
    else sheet.target = 1;
  }
  else if (fin.axis == 1) {
    int to = lroundf(pager.x - fin.vx * .16f / 240);
    const int from = lroundf(fin.off0);
    pager.target = constrain(constrain(to, from - 1, from + 1), 0, 2);
    pager.v = -fin.vx / 240;
  }
}
static void copy(char *d, const char *s, size_t n) { strlcpy(d, s ? s : "", n); }
static void command(char *c) {
  const char type = *c++;
  char *f[36] = {};
  int n = 0;
  if (type != 'X') { char *p = c; while (p && n < 36) { f[n++] = p; p = strchr(p, '\t'); if (p) *p++ = 0; } }
  char out[900];
  strcpy(out, "ok");
  if(type=='R'&&n>=2&&n<=22&&(n-2)%4==0){
    if(fin.down||dialDown||voice.st||clicks){board_reply("busy");return;}
    int page=atoi(f[0]),total=max(1,atoi(f[1]));
    if(page!=min(wanted,total-1)){board_reply("busy");return;}
    seededBots=-1;groupNo=wanted=page;groups=total;numBots=(n-2)/4;
    picked=selectAfter<0?-1:min(selectAfter,numBots-1);selectAfter=-1;
    pickedAt=now;peek=false;njobs=0;
    memset(counts,0,sizeof counts);memset(trail,0,sizeof trail);memset(keys,0,sizeof keys);
    for(int i=0;i<numBots;i++){
     char **v=f+2+4*i;
     copy(keys[i],v[0],sizeof keys[i]);copy(names[i],v[1],sizeof names[i]);
     colors[i]=strtoul(v[2],nullptr,16);shape[i]=constrain(atoi(v[3]),0,12);
    }
    if(chiefIndex()<0)chiefEyes=false;
  }
  else if(type=='C' &&n==3){if(strtoul(f[0],nullptr,10)==voice.t)setCaption(f[2],atoi(f[1]));}
  else if(type=='K'&&n>=1)readTasks(atoi(f[0]),f+1,n-1);
  else if(type=='H'&&n>=2){
    int bi=atoi(f[0]);
    if(bi>=0&&bi<5){
      copy(chatBuf[bi],f[1],sizeof chatBuf[bi]);
      if(peek&&picked==bi&&peekTab==0){mdLayoutStr(chatBuf[bi],180,true);paint_all=true;}
    }
  }
  else if ((type == 'M'||type=='Q') && n >= 3) {
    Msg m = {};
    m.question=type=='Q'; m.id = atoi(f[0]); copy(m.from, f[1], sizeof m.from); copy(m.body, f[2], sizeof m.body);
    for (int i = 3; i < n && m.nbtn < 3; i++) if (*f[i]) copy(m.btn[m.nbtn++], f[i], sizeof m.btn[0]);
    push(m);
  } else if (type == 'X') {  // id \t from \t buttons... \n op lines
    char *body = strchr(c, '\n');
    if (body) *body++ = 0;
    Msg m = {};
    m.screen = true;
    char *p = c;
    for (int i = 0; p && i < 5; i++) {
      char *q = strchr(p, '\t'); if (q) *q++ = 0;
      if (!i) m.id = atoi(p); else if (i == 1) copy(m.from, p, sizeof m.from); else if (*p) copy(m.btn[m.nbtn++], p, sizeof m.btn[0]);
      p = q;
    }
    nops = 0;
    while (body && *body && nops < 20) {
      char *next = strchr(body, '\n'); if (next) *next++ = 0;
      Op &o = ops[nops]; o = {};
      o.k = *body;
      char *t = body + 1; int used = 0;
      if (strchr("TMSBRP", o.k) && sscanf(t, "%d,%d,%d,%d,%d,%d%n", o.a, o.a + 1, o.a + 2, o.a + 3, o.a + 4, (int *)&o.color, &used) == 6) {
        t += used; if (*t == '\t') t++;
        if (o.k == 'T') copy(o.s, t, sizeof o.s);
        else while (*t && o.n < 24) { char *e; const float v = strtof(t, &e); if (e == t) break; o.v[o.n++] = v; t = *e == ',' ? e + 1 : e; }
        nops++;
      }
      body = next;
    }
    ops_id = m.id;
    push(m);
  } else if (type == 'D' && n >= 1) {  // remove a message
    const int id = atoi(f[0]);
    for (int i = 0; i < nmsg; i++) if (inbox[i].id == id) { for (int k = i; k < nmsg - 1; k++) inbox[k] = inbox[k + 1]; nmsg--; break; }
    if (over == O_MSG && cur.id == id) close_sheet();
    if (!pending()) attention_until = 0;
  } else if (type == 'L' && n >= 4) {  // slot label value percent sample
    const int i = atoi(f[0]) & 3;
    Feed &d = feed[i];
    if (!*f[1]) { d = {}; if (hero == i) for (int k = 3; k >= 0; k--) if (feed[k].on) hero = k; }
    else {
      if (strcmp(d.label, f[1])) d.n = 0;
      if (!feeds()) hero = i;
      d.on = true, d.at = now, d.pct = *f[3] ? atof(f[3]) : -1;
      copy(d.label, f[1], sizeof d.label); copy(d.value, f[2], sizeof d.value);
      if (n > 4 && *f[4]) { if (d.n == 44) memmove(d.hist, d.hist + 1, 43 * sizeof(float)), d.n--; d.hist[d.n++] = atof(f[4]); }
    }
  } else if (type == 'A' && n >= 4) {  // state percent who what
    // One job from a single agent (kept for simple clients).
    Job &d = jobs[0];
    const int was = d.st;
    d.st = atoi(f[0]), d.pct = *f[1] ? halo_clamp01(atof(f[1])) : -1, d.at = now;
    copy(d.who, f[2], sizeof d.who), copy(d.what, f[3], sizeof d.what);
    njobs = d.st ? 1 : 0;
    if (d.st == 2 && was == 1) done_until = now + 6000, buzzIfOn(10), wake(20000);
  } else if (type == 'J' && n >= 2) {  // questions in the app, who asks, then state percent who what for up to 4 agents
    if(atoi(f[0])>0&&(atoi(f[0])>asks||strcmp(asker,f[1]))){
      buzzIfOn(14);wake();askUntil=now+6500;attention_until=now+6500;
    }
    asks = atoi(f[0]), copy(asker, f[1], sizeof asker);
    Job next[5] = {};
    int m = 0;
    for (int i = 2; i + 3 < n && m < 5; i += 4) {
      Job &d = next[m++];
      const int st = atoi(f[i]);
      d.st = st == 3 ? 2 : st, d.pct = *f[i + 1] ? halo_clamp01(atof(f[i + 1])) : -1, d.at = now;
      copy(d.who, f[i + 2], sizeof d.who), copy(d.what, f[i + 3], sizeof d.what);
      bool fresh = d.st == 2;
      for (int k = 0; k < njobs; k++) if (!strcmp(jobs[k].who, d.who) && jobs[k].st == 2) fresh = false;
      if (fresh) { done_until = now + 5000; if (st == 2) buzzIfOn(10), wake(20000); }
    }
    // Stay on the same agent when the list changes.
    int keep = 0;
    for (int i = 0; i < m; i++) if (njobs && !strcmp(next[i].who, job.who)) keep = i;
    for(int i=0;i<m;i++)rememberJob(next[i]);
    memcpy(jobs, next, sizeof jobs), njobs = m, stage = keep;
  } else if (type == 'P' && n) {
    const int p = atoi(f[0]);
    if (p < 3) { if (over) close_sheet(); pager.target = max(0, p); } else open_sheet(O_FOCUS);
    wake();
  } else if (type == 'H' && n) h24 = atoi(f[0]), clk[0] = 0;
  else if (type != '?') strcpy(out, "error");
  if (type == '?') {
    int k = sprintf(out, "\"page\":%d,\"sheet\":%d,\"voice\":%d,\"focus\":[%d,%d],\"feeds\":%d,\"msgs\":[", (int)pager.target,
                    sheet.target > 0 ? over : 0, voice.st, focus.st, focus.left, feeds());
    for (int i = 0; i < nmsg; i++) k += sprintf(out + k, "%s[%d,%d]", i ? "," : "", inbox[i].id, inbox[i].ans);
    k+=sprintf(out+k,"],\"reply_id\":%d,\"want\":%d,\"group\":%d,\"bots\":%d,\"dest\":\"%s\",\"take\":%u,\"caption\":%d,\"tasks\":%d,\"settings\":%d,\"picked\":%d,\"peek\":%d,\"to\":%d,\"crumbs\":%d",replyId,wanted,groupNo,numBots,voiceKey,(unsigned)voice.t,caption.len,counts[picked>=0?picked:2],settings,picked,peek,recipient,picked>=0&&trail[picked][0][0]);
    k+=snprintf(out+k,sizeof(out)-k,",\"xy\":[");
    for(int i=0;i<numBots;i++)k+=snprintf(out+k,sizeof(out)-k,"%s[%d,%d]",i?",":"",botX(i),botY(i));
    k+=snprintf(out+k,sizeof(out)-k,"]");
    snprintf(out+k,sizeof(out)-k,",\"eyes\":%d,\"tilt\":[%d,%d],\"shapes\":[%d,%d,%d,%d,%d]",chiefEyes,int(tiltX.x*22),int(tiltY.x*16),shape[0],shape[1],shape[2],shape[3],shape[4]);
  }
  board_reply(out);
  if (type != '?' && type != 'L') paint_all = true;
  if (type == 'L' && (over || pager.target != HOME || pager.x != HOME)) paint_all = true;
}
static bool run(HaloSpring &s, const HaloSpringK &k, float dt) {
  if (s.x == s.target && s.v == 0) return false;
  halo_spring_run(s, k, dt);
  return true;
}
static void damage_arc(float a, float b) {
  for (float t = a; t < b + .008f; t += .009f) {
    float x, y; edge_point(t, x, y);
    halo_damage_f(x - 16, y - 16, x + 16, y + 16);
  }
}
void update_screen(float dt) {
  static bool ready;
  if (!ready) {
    ready = true;
    K_PAGE = halo_spring(.26f, .92f), K_SHEET = halo_spring(.34f, .86f), K_GROW = halo_spring(.6f, 1), K_FAST = halo_spring(.16f, 1),
    K_SLOW = halo_spring(.7f, 1), K_WIPE = halo_spring(.55f, 1);
    sounds=board_sound();now = board_ms(); wake();
  }
  now = board_ms();

  static char cmd[1025];
  if (board_take_command(cmd, sizeof cmd)) command(cmd);
  TouchEvent e;
  bool touched = false, all = false;
  while (board_touch(&e)) touch(e), touched = true;
  dialTick();
  all |= touched && fin.axis;
  all |= paint_all, paint_all = false;   // after commands and taps, so their change is drawn this frame

  if(arriving){
    all=true;
    if(over||!nmsg||inbox[0].id!=arrivalId)arriving=false;
    else if(!fin.down&&!dialDown&&now-arrivalAt>=1700)show(inbox[0]);
  }
  if(askUntil){all=true;if(!asks||(int32_t)(askUntil-now)<=0)askUntil=0;}
  if((!over&&pager.target==HOME)||over==O_VOICE)all=true;
  if(!fin.down&&!over&&!arriving&&picked>=0&&now-pickedAt>(peek?30000u:12000u)){picked=-1;peek=false;all=true;}
  if(pager.target!=HOME){chiefEyes=false;settings=false;picked=-1;peek=false;}
  if(powerUntil&&(int32_t)(powerUntil-now)<=0){powerUntil=0;all=true;}
  if (fin.down && !fin.held && !fin.axis && (questionOpen() || (fin.hit!=85 && fin.hit!=86 && !(over && sheet.target > 0) && pager.target == HOME && !settings && (!peek || peekTab == 0) && !powerUntil)) && now - fin.t0 > 380) {
    int targetBot=questionOpen()?botId(cur.from):chiefEyes?chiefIndex():picked>=0?picked:(fin.hit>=70&&fin.hit<75?fin.hit-70:defaultBot());
    if(targetBot<0||!keys[targetBot][0])return;
    replyId=questionOpen()?cur.id:0;
    fin.held = true, pressed.target = 0;
    caption={};voice = {}; voice.t = now;
    voice.st = board_voice_start() ? 1 : 4;
    if(voice.st==1){recipient=targetBot;strlcpy(voiceKey,keys[targetBot],sizeof voiceKey);}
    if (voice.st == 4) close_at = 0, fin.down = false;
    open_sheet(O_VOICE);
    if (voice.st == 4) close_at = now + 1800;
    buzzIfOn(1);
  }
  if (voice.st == 1) {
    static uint32_t step;
    if (now - step > 45) { step = now; memmove(voice.lv, voice.lv + 1, 35); voice.lv[35] = board_voice_level(); }
    if (now - voice.t > 29500) { voice_end(!voice.cancel); fin.down = false; }
    wake(); all = true;
  }

  // Finger drives position directly; springs take over on release.
  if (fin.down && fin.axis && !fin.held) {
    if (over && sheet.target > 0) {
      if (fin.axis == 2) { const float d = fin.y - fin.y0; sheet.x = 1 - max(d, 0.f) / 240; sheet.v = 0; all = true; }
    } else if (fin.axis == 1 && !settings && !chiefEyes && picked<0) {
      bool switching=(pager.target==HOME&&((fin.x<fin.x0&&groupNo+1<groups)||(fin.x>fin.x0&&groupNo>0)));
      float p = switching ? float(HOME) : fin.off0 - (fin.x - fin.x0) / 240.f;
      if (p < 0) p *= .35f;
      if (p > 2) p = 2 + (p - 2) * .35f;
      pager.x = p, pager.v = 0, all = true;
    }
  } else {
    all |= run(pager, K_PAGE, dt);
    all |= run(sheet, K_SHEET, dt);
  }
  if (sheet.x > 1) { sheet.x = 1; if (sheet.v > 0) sheet.v = 0; }
  if (over && sheet.target == 0 && sheet.x < .004f) { halo_spring_set(sheet, 0); if (over == O_VOICE) voice.st = 0; over = 0; all = true; }
  all |= run(grow, K_GROW, dt); all |= run(chosen, K_SHEET, dt); all |= run(swap_, K_SHEET, dt);
  all |= run(pressed, K_FAST, dt);
  if (close_at && (int32_t)(now - close_at) >= 0) close_sheet();

  // Clock
  const time_t t = time(nullptr);
  static time_t last;
  if (t != last && t > 1700000000) {
    last = t;
    struct tm l; localtime_r(&t, &l);
    char c[16], d[24];
    strftime(c, sizeof c, h24 ? "%H:%M" : "%I:%M", &l);
    const char *p = !h24 && *c == '0' ? c + 1 : c;
    if (strcmp(p, clk)) { strcpy(clk_old, clk); copy(clk, p, sizeof clk); all = true; }
    strftime(d, sizeof d, "%A, %b %e", &l);
    for (char *q = d; *q; q++) if (q[0] == ' ' && q[1] == ' ') memmove(q, q + 1, strlen(q));
    if (strcmp(d, date)) copy(date, d, sizeof date), all = true;
  }
  // Focus
  if (focus.st == 1) {
    const int32_t ms = focus.end - now;
    const int left = ms > 0 ? (ms + 999) / 1000 : 0;
    if (left != focus.left) focus.left = left, all = true;
    if (!left) {
      focus.st = 0, focus.left = focus.total;
      Msg m = {}; m.id = -2; strcpy(m.from, "Focus"); strcpy(m.body, "Time is up. Take a break?"); strcpy(m.btn[0], "Done"); m.nbtn = 1;
      if (over == O_FOCUS) sheet.target = 0;
      push(m);
    }
  }
  for (int i = 0; i < njobs; i++)   // a silent agent is not "working"
    if (now - jobs[i].at > (jobs[i].st == 1 ? 600000 : 7000)) { for (int k = i; k < njobs - 1; k++) jobs[k] = jobs[k + 1]; njobs--; break; }
  static uint32_t slow;
  if (now - slow > 120) {
    slow = now;
    Board b; board_state(&b);
    if (memcmp(&b, &board, sizeof b)) {
      static bool known;
      if (known && b.usb && !board.usb) plug_until = now + 5000, wake(8000);
      known = true, board = b, all = true;
    }
    static uint32_t minute; if (now / 60000 != minute) minute = now / 60000, all = true;
  }
  // Blink
  if ((int32_t)(now - blink_at) > 0) {
    const float p = (now - blink_at) / 190.f, open = p >= 1 ? 1 : fabsf(p - .45f) / .55f;
    if (p >= 1) blink_at = now + 2600 + (now * 7919u >> 5) % 4200;
    eye_open = halo_clamp01(open);
    if (over ? over == O_MSG ? false : over == O_VOICE : pager.x != HOME) all = true;
  }

  // Handling: a shake makes it dizzy, picking it up makes it curious.
  static uint32_t felt;
  float g3[3];
  if (now - felt > 40 && board_motion(g3)) {
    felt = now;
    // S3 bottom-layer mounting swaps X and Y. Screen Y increases downwards.
    gx+=.55f*(-g3[1]-gx);gy+=.55f*(g3[0]-gy);
    tiltX.target=lean(-g3[1]);tiltY.target=lean(g3[0]);
    // Flip face-down to sleep (g3[2] > 0.72 held for 600ms)
    static uint32_t faceDownAt;
    if (!sleeping && autoSleep && voice.st != 1 && g3[2] > .72f) {
      if (!faceDownAt) faceDownAt = now;
      else if (now - faceDownAt > 600) { faceDownAt = 0; go_sleep(); }
    } else faceDownAt = 0;
    static float last[3], calm[3], shake; static bool warm;
    float jolt = 0, turned = 0;
    for (int i = 0; i < 3; i++) {
      jolt += fabsf(g3[i] - last[i]), last[i] = g3[i];
      if (!warm) calm[i] = g3[i];
      turned += fabsf(g3[i] - calm[i]), calm[i] += (g3[i] - calm[i]) * .03f;
    }
    if (!warm) jolt = 0, warm = true;
    shake += (jolt - shake) * .15f;
    if (shake > 1.1f && (int32_t)(dizzy_until - now) < 1200) { if ((int32_t)(dizzy_until - now) < 0) buzzIfOn(14); dizzy_until = now + 2600, wake(8000); }
    else if (turned > .55f && (int32_t)(curious_until - now) < 0 && now - curious_until > 4000) curious_until = now + 1500, wake(10000);
  }

  // Auto-stop long recordings safely at 55s before buffer limit
  if (voice.st == 1 && now - voice.t > 55000) {
    voice_end(true);
    fin.held = fin.down = false;
    dialRecording = false;
    all = true;
  }
  // Auto-sleep when idle to stay cool and save battery
  if (!sleeping && autoSleep && !fin.down && !dialDown && voice.st != 1 && !focus.st &&
      (int32_t)(now - awake_until) > 25000) {
    go_sleep();
  }
  if (sleeping) {
    board_light(0);
    return;
  }
  if(!fin.down){run(tiltX,tiltK,dt);run(tiltY,tiltK,dt);}
  if(!fin.down&&!dialDown&&!over&&!arriving&&!askUntil&&!settings&&!chiefEyes&&picked<0&&pager.target==HOME)fall(dt);
  all |= direct((int32_t)(awake_until - now) > 0);
  all |= run(wipe, K_WIPE, dt); all |= run(fill, K_GROW, dt); all |= run(badge, K_SHEET, dt);
  {
    float was[4]; memcpy(was, eye_box, sizeof was);
    if (move_eyes(dt) && !(over && over != O_VOICE && sheet.x >= 1)) {
      if (over || pager.x != HOME) all |= over || fabsf(pager.x - HOME) < 1;
      else halo_damage_f(was[0], was[1], was[2], was[3]), halo_damage_f(eye_box[0], eye_box[1], eye_box[2], eye_box[3]);
    }
  }

  // Edge light: voice > attention > focus > job > off
  const float old_v = ring_v.x;
  const int old_mode = edge_mode;
  float want_a = 1, want_th = 4;
  int mode = 0;
  const bool attention = (int32_t)(attention_until - now) > 0;
  const bool face = !over && pager.target == HOME;   // the eyes and the color tell the story there
  if (over == O_VOICE) mode = 0;
  else if (attention && !face) { mode = 3; spin -= dt * .35f; want_a = .72f + .28f * sinf(now * .0055f); all = true; }
  else if (focus.st) mode = 1, ring_v.target = (float)focus.left / max(1, focus.total);
  else if (!face && job.st == 1 && job.pct >= 0) mode = 1, ring_v.target = job.pct;
  else if (!face && job.st == 1) mode = 2;
  else if (!face && pending()) mode = 3, want_a = .55f;
  if (mode) {
    if (mode != old_mode) { all = true; if (mode == 1) halo_spring_set(ring_v, 0), ring_v.target = focus.st ? (float)focus.left / max(1, focus.total) : job.pct; }
    edge_mode = mode;
  } else want_a = 0;
  if (edge_mode != 2 || !mode) { if (edge_mode == 1) all |= run(ring_v, K_GROW, dt); }
  ring_a.target = want_a;
  all |= run(ring_a, K_SHEET, dt);
  if (fabsf(want_th - ring_th) > .05f) ring_th += (want_th - ring_th) * .35f, all = true;
  if (mode == 2) {
    ring_v.x += dt / 3.4f, ring_v.v = 0;
    if (ring_v.x > 1) ring_v.x -= 1;
    ring_v.target = ring_v.x;
    float a = old_mode == 2 ? old_v : ring_v.x;
    if (a > ring_v.x) a -= 1;
    if (!all) damage_arc(a - .28f, ring_v.x + .006f);
  }

  // Backlight
  const bool bright = (int32_t)(awake_until - now) > 0 || fin.down;
  dimmer.target = bright ? 255 : 70;
  static int lit = -1;
  run(dimmer, bright ? K_FAST : K_SLOW, dt);
  const int level = constrain((int)dimmer.x, 0, 255);
  if (level != lit) board_light(lit = level);
  if (all) halo_damage_all();
}
