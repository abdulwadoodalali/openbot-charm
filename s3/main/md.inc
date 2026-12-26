// Compact Markdown renderer and vertical scroll for watch messages and live chat.
struct MdLine {
  uint8_t kind;     // 0=body, 1=heading, 2=quote, 3=bullet, 4=bullet-cont, 5=rule, 6=blank
  uint8_t initSty;  // bitmask: 1=bold, 2=italic, 4=code, 8=link
  uint16_t off, len;
  int16_t y, h;
};

static MdLine mdLines[44];
static int mdCount, msgScroll, msgMaxScroll;

static bool mdHas(const char *s) {
  for (; *s; s++) {
    unsigned char c = (unsigned char)*s;
    if (c == '\n' || c < 0x20) return true;
  }
  return false;
}

static void mdPlain(const char *s, char *dst, size_t cap) {
  size_t o = 0;
  bool sp = false;
  for (; *s && o + 1 < cap; s++) {
    unsigned char c = (unsigned char)*s;
    if (c == '\n') {
      if (o && !sp) dst[o++] = ' ', sp = true;
    } else if (c >= 0x20) {
      dst[o++] = (char)c;
      sp = (c == ' ');
    }
  }
  while (o && dst[o - 1] == ' ') o--;
  dst[o] = 0;
}

static inline void mdApplyCtrl(unsigned char c, uint8_t &sty) {
  if (c == 0x0e) sty |= 1;
  else if (c == 0x0f) sty &= ~1;
  else if (c == 0x10) sty |= 2;
  else if (c == 0x11) sty &= ~2;
  else if (c == 0x12) sty |= 4;
  else if (c == 0x13) sty &= ~4;
  else if (c == 0x06) sty |= 8;
  else if (c == 0x07) sty &= ~8;
}

static void mdLayoutStr(const char *s, int viewH = 114, bool scrollBottom = false) {
  mdCount = 0;
  msgScroll = 0;
  msgMaxScroll = 0;
  int y = 0;
  int pos = 0;
  while (s[pos] && mdCount < 44) {
    int lineEnd = pos;
    while (s[lineEnd] && s[lineEnd] != '\n') lineEnd++;
    int p = pos;
    uint8_t kind = 0;
    if (p == lineEnd) {
      mdLines[mdCount++] = {6, 0, (uint16_t)p, 0, (int16_t)y, 7};
      y += 7;
      pos = s[lineEnd] ? lineEnd + 1 : lineEnd;
      continue;
    }
    unsigned char lead = (unsigned char)s[p];
    if (lead == 0x01 || lead == 0x02 || lead == 0x03 || lead == 0x05) {
      kind = lead;
      p++;
    }
    if (kind == 5) {
      mdLines[mdCount++] = {5, 0, (uint16_t)p, 0, (int16_t)y, 12};
      y += 12;
      pos = s[lineEnd] ? lineEnd + 1 : lineEnd;
      continue;
    }
    const Font &f = (kind == 1) ? f19 : f15;
    const int lh = (kind == 1) ? 23 : 19;
    const int maxW = (kind == 3) ? 186 : (kind == 2) ? 190 : 200;
    uint8_t sty = 0;
    bool firstWrapped = true;
    while (p < lineEnd && mdCount < 44) {
      while (p < lineEnd && s[p] == ' ') p++;
      if (p >= lineEnd) break;
      int start = p;
      uint8_t startSty = sty;
      int w = 0, good = -1;
      uint8_t goodSty = sty;
      int i = p;
      while (i < lineEnd) {
        unsigned char c = (unsigned char)s[i];
        if (c < 0x20) {
          mdApplyCtrl(c, sty);
          i++;
          continue;
        }
        int cw = f.w[glyph(f, (char)c)] + ((sty & 1) ? 1 : 0);
        if (w + cw > maxW && i > start) break;
        w += cw;
        i++;
        if (i == lineEnd || s[i] == ' ') {
          good = i;
          goodSty = sty;
        }
      }
      int end;
      if (i == lineEnd) {
        end = lineEnd;
      } else if (good > start) {
        end = good;
        sty = goodSty;
      } else {
        end = max(i, start + 1);
      }
      uint8_t rowKind = (kind == 3 && !firstWrapped) ? 4 : kind;
      mdLines[mdCount++] = {rowKind, startSty, (uint16_t)start, (uint16_t)(end - start), (int16_t)y, (int16_t)lh};
      y += lh;
      firstWrapped = false;
      p = end;
      while (p < lineEnd && s[p] == ' ') p++;
    }
    if (kind == 1) y += 2;
    pos = s[lineEnd] ? lineEnd + 1 : lineEnd;
  }
  msgMaxScroll = max(0, y - viewH);
  msgScroll = scrollBottom ? msgMaxScroll : 0;
}

static void mdLayout(const Msg &m) { mdLayoutStr(m.body, 114, false); }

static void mdDrawStr(const char *s, uint32_t accent, int viewTop, int viewBot, float q, bool centerShort = true) {
  const int baseY = viewTop + (centerShort && msgMaxScroll == 0 && mdCount > 0
      ? max(0, (viewBot - viewTop - (mdLines[mdCount - 1].y + mdLines[mdCount - 1].h)) / 2)
      : 0);

  for (int li = 0; li < mdCount; li++) {
    const MdLine &ln = mdLines[li];
    const int y = baseY + ln.y - msgScroll + (int)((1 - q) * 10);
    if (y + ln.h <= viewTop || y >= viewBot) continue;
    if (ln.kind == 6) continue;
    if (ln.kind == 5) {
      int ry = y + 5;
      if (ry >= viewTop && ry < viewBot) box(18, ry, 200, 2, 1, PANEL2);
      continue;
    }
    const Font &f = (ln.kind == 1) ? f19 : f15;
    int x = 18;
    if (ln.kind == 2) {
      // Solid continuous vertical bar across all wrapped quote lines
      int by0 = max(viewTop, y), by1 = min(viewBot, y + ln.h);
      if (by1 > by0) box(18, by0, 3, by1 - by0, 0, accent);
      x = 28;
    } else if (ln.kind == 3) {
      if (y + 6 >= viewTop && y + 11 <= viewBot) box(20, y + 6, 5, 5, 2, accent);
      x = 32;
    } else if (ln.kind == 4) {
      x = 32;
    }

    uint8_t sty = ln.initSty;
    const char *p = s + ln.off;
    const char *end = p + ln.len;
    while (p < end) {
      unsigned char c = (unsigned char)*p;
      if (c < 0x20) {
        mdApplyCtrl(c, sty);
        p++;
        continue;
      }
      const char *run = p;
      while (p < end && (unsigned char)*p >= 0x20) p++;
      int rlen = (int)(p - run);
      int rw = tw(f, run, rlen);
      bool bold = (sty & 1) != 0;
      bool italic = (sty & 2) != 0;
      bool code = (sty & 4) != 0;
      bool link = (sty & 8) != 0;
      uint32_t col = (ln.kind == 1) ? WHITE
                   : code ? MINT
                   : link ? 0x6db8ff
                   : bold ? WHITE
                   : italic ? PEACH
                   : (ln.kind == 2) ? 0xd0d0da
                   : 0xe6e6ee;
      if (code) {
        int py0 = max(viewTop, y - 1), py1 = min(viewBot, y + f.h);
        if (py1 > py0) box(x - 2, py0, rw + 4, py1 - py0, 4, PANEL);
      }
      text(f, run, x, y, col, 0, q, 999, rlen, viewTop, viewBot);
      if (bold) {
        text(f, run, x + 1, y, col, 0, q * .85f, 999, rlen, viewTop, viewBot);
        rw += rlen;
      }
      if (link) {
        int uy = y + f.h - 2;
        if (uy >= viewTop && uy < viewBot) box(x, uy, rw, 1, 0, 0x6db8ff);
      }
      x += rw;
    }
  }

  if (msgMaxScroll > 0) {
    const int trackH = viewBot - viewTop - 8;
    const int totalH = (viewBot - viewTop) + msgMaxScroll;
    const int thumbH = max(16, trackH * (viewBot - viewTop) / max(1, totalH));
    const int thumbY = viewTop + 4 + (trackH - thumbH) * msgScroll / max(1, msgMaxScroll);
    box(231, viewTop + 4, 3, trackH, 1, PANEL);
    box(231, thumbY, 3, thumbH, 1, MUTED);
  }
}

static void mdDraw(const Msg &m, uint32_t accent) {
  mdDrawStr(m.body, accent, 46, 160, halo_clamp01(grow.x * 1.4f), true);
}
