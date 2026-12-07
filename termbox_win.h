/*
 * termbox_win.h: the few termbox2 calls lavat makes, for the Windows
 * console. termbox2 itself is POSIX only (termios, ioctl, select), so on
 * Windows lavat.c includes this file instead of termbox.h.
 *
 * Output is VT escape sequences (Windows 10 and later, Windows Terminal),
 * drawn from a cell buffer with only changed cells sent; input and resizes
 * come from ReadConsoleInput. Part of the Asciiverse packaging of lavat,
 * MIT like the rest of it.
 */
#ifndef TERMBOX_WIN_H
#define TERMBOX_WIN_H

#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#ifndef DISABLE_NEWLINE_AUTO_RETURN
#define DISABLE_NEWLINE_AUTO_RETURN 0x0008
#endif

typedef uint32_t uintattr_t;

#define TB_OK 0
#define TB_ERR -1

#define TB_BLACK   0x0001
#define TB_RED     0x0002
#define TB_GREEN   0x0003
#define TB_YELLOW  0x0004
#define TB_BLUE    0x0005
#define TB_MAGENTA 0x0006
#define TB_CYAN    0x0007
#define TB_WHITE   0x0008
#define TB_BOLD    0x0100
#define TB_DEFAULT 0x2000
#define TB_TRUECOLOR_DEFAULT 0x20000000

#define TB_OUTPUT_NORMAL    1
#define TB_OUTPUT_256       2
#define TB_OUTPUT_TRUECOLOR 5

#define TB_EVENT_KEY    1
#define TB_EVENT_RESIZE 2

#define TB_KEY_CTRL_C 0x03
#define TB_KEY_ESC    0x1b

struct tb_event {
  uint8_t type;
  uint8_t mod;
  uint16_t key;
  uint32_t ch;
  int32_t w, h;
};

struct tbw_cell {
  char ch[8]; /* one UTF-8 character */
  uintattr_t fg, bg;
};

static struct {
  HANDLE in, out;
  DWORD in_mode, out_mode;
  UINT out_cp;
  int w, h, mode, ready;
  uintattr_t clear_fg, clear_bg;
  struct tbw_cell *back, *front;
  char *buf;
  size_t len, cap;
} tbw;

static void tbw_put(const char *s, size_t n) {
  if (tbw.len + n > tbw.cap) {
    tbw.cap = (tbw.len + n) * 2 + 4096;
    tbw.buf = realloc(tbw.buf, tbw.cap);
    if (!tbw.buf)
      exit(1);
  }
  memcpy(tbw.buf + tbw.len, s, n);
  tbw.len += n;
}

static void tbw_puts(const char *s) { tbw_put(s, strlen(s)); }

static void tbw_flush(void) {
  DWORD done;
  if (tbw.len)
    WriteFile(tbw.out, tbw.buf, (DWORD)tbw.len, &done, NULL);
  tbw.len = 0;
}

static void tbw_size(int *w, int *h) {
  CONSOLE_SCREEN_BUFFER_INFO info;
  if (GetConsoleScreenBufferInfo(tbw.out, &info)) {
    *w = info.srWindow.Right - info.srWindow.Left + 1;
    *h = info.srWindow.Bottom - info.srWindow.Top + 1;
  } else {
    *w = 80;
    *h = 24;
  }
}

static void tbw_blank(struct tbw_cell *c, uintattr_t fg, uintattr_t bg) {
  c->ch[0] = ' ';
  c->ch[1] = 0;
  c->fg = fg;
  c->bg = bg;
}

static void tbw_alloc(void) {
  size_t n = (size_t)tbw.w * tbw.h;
  free(tbw.back);
  free(tbw.front);
  tbw.back = calloc(n ? n : 1, sizeof(struct tbw_cell));
  tbw.front = calloc(n ? n : 1, sizeof(struct tbw_cell));
  if (!tbw.back || !tbw.front)
    exit(1);
  for (size_t i = 0; i < n; i++) {
    tbw_blank(&tbw.back[i], tbw.clear_fg, tbw.clear_bg);
    tbw.front[i].ch[0] = 0; /* never matches: everything is drawn */
  }
  tbw_puts("\x1b[0m\x1b[2J");
}

static int tb_init(void) {
  tbw.in = GetStdHandle(STD_INPUT_HANDLE);
  tbw.out = GetStdHandle(STD_OUTPUT_HANDLE);
  if (!GetConsoleMode(tbw.in, &tbw.in_mode) ||
      !GetConsoleMode(tbw.out, &tbw.out_mode))
    return TB_ERR;
  if (!SetConsoleMode(tbw.out, ENABLE_PROCESSED_OUTPUT |
                                   ENABLE_VIRTUAL_TERMINAL_PROCESSING |
                                   DISABLE_NEWLINE_AUTO_RETURN))
    return TB_ERR;
  /* no line input, no echo, Ctrl+C as a key, resizes as events */
  SetConsoleMode(tbw.in, ENABLE_WINDOW_INPUT | ENABLE_EXTENDED_FLAGS);
  tbw.out_cp = GetConsoleOutputCP();
  SetConsoleOutputCP(CP_UTF8);
  tbw.mode = TB_OUTPUT_NORMAL;
  tbw.clear_fg = tbw.clear_bg = TB_DEFAULT;
  tbw_size(&tbw.w, &tbw.h);
  tbw_puts("\x1b[?1049h");
  tbw_alloc();
  tbw_flush();
  tbw.ready = 1;
  return TB_OK;
}

static int tb_shutdown(void) {
  if (!tbw.ready)
    return TB_ERR;
  tbw_puts("\x1b[0m\x1b[?25h\x1b[?1049l");
  tbw_flush();
  SetConsoleOutputCP(tbw.out_cp);
  SetConsoleMode(tbw.out, tbw.out_mode);
  SetConsoleMode(tbw.in, tbw.in_mode);
  tbw.ready = 0;
  return TB_OK;
}

static int tb_width(void) { return tbw.w; }
static int tb_height(void) { return tbw.h; }
static int tb_has_truecolor(void) { return 1; }

static int tb_hide_cursor(void) {
  tbw_puts("\x1b[?25l");
  tbw_flush();
  return TB_OK;
}

static int tb_set_output_mode(int mode) {
  tbw.mode = mode;
  return TB_OK;
}

static int tb_set_clear_attrs(uintattr_t fg, uintattr_t bg) {
  tbw.clear_fg = fg;
  tbw.clear_bg = bg;
  return TB_OK;
}

static int tb_clear(void) {
  for (int i = 0; i < tbw.w * tbw.h; i++)
    tbw_blank(&tbw.back[i], tbw.clear_fg, tbw.clear_bg);
  return TB_OK;
}

/* Prints UTF-8 text from (x, y) onwards, one character a cell. lavat
   prints whole strings only, never formats, so there is no varargs. */
static int tb_printf(int x, int y, uintattr_t fg, uintattr_t bg,
                     const char *s) {
  if (y < 0 || y >= tbw.h)
    return TB_OK;
  while (*s && x < tbw.w) {
    int n = 1;
    unsigned char c = (unsigned char)*s;
    if (c >= 0xf0)
      n = 4;
    else if (c >= 0xe0)
      n = 3;
    else if (c >= 0xc0)
      n = 2;
    if (x >= 0) {
      struct tbw_cell *cell = &tbw.back[y * tbw.w + x];
      int k;
      for (k = 0; k < n && s[k]; k++)
        cell->ch[k] = s[k];
      cell->ch[k] = 0;
      cell->fg = fg;
      cell->bg = bg;
    }
    for (int k = 0; k < n && *s; k++)
      s++;
    x++;
  }
  return TB_OK;
}

static void tbw_colour(uintattr_t v, int bg) {
  char seq[32];
  if (tbw.mode == TB_OUTPUT_TRUECOLOR) {
    if (v & TB_TRUECOLOR_DEFAULT)
      snprintf(seq, sizeof seq, "\x1b[%dm", bg ? 49 : 39);
    else
      snprintf(seq, sizeof seq, "\x1b[%d;2;%u;%u;%um", bg ? 48 : 38,
               (unsigned)(v >> 16) & 0xff, (unsigned)(v >> 8) & 0xff,
               (unsigned)v & 0xff);
  } else if (tbw.mode == TB_OUTPUT_256) {
    if (v & TB_DEFAULT)
      snprintf(seq, sizeof seq, "\x1b[%dm", bg ? 49 : 39);
    else
      snprintf(seq, sizeof seq, "\x1b[%d;5;%um", bg ? 48 : 38,
               (unsigned)v & 0xff);
  } else {
    unsigned c = v & 0xff;
    if (c == 0 || c > 8 || (v & TB_DEFAULT))
      snprintf(seq, sizeof seq, "\x1b[%dm", bg ? 49 : 39);
    else
      snprintf(seq, sizeof seq, "\x1b[%um", (bg ? 40 : 30) + c - 1);
  }
  tbw_puts(seq);
}

static int tb_present(void) {
  int cx = -1, cy = -1, have = 0;
  uintattr_t lfg = 0, lbg = 0;
  char seq[32];
  for (int y = 0; y < tbw.h; y++) {
    for (int x = 0; x < tbw.w; x++) {
      struct tbw_cell *b = &tbw.back[y * tbw.w + x];
      struct tbw_cell *f = &tbw.front[y * tbw.w + x];
      if (b->fg == f->fg && b->bg == f->bg && strcmp(b->ch, f->ch) == 0)
        continue;
      if (cy != y || cx != x) {
        snprintf(seq, sizeof seq, "\x1b[%d;%dH", y + 1, x + 1);
        tbw_puts(seq);
      }
      if (!have || b->fg != lfg || b->bg != lbg) {
        tbw_puts("\x1b[0m");
        if (tbw.mode == TB_OUTPUT_NORMAL && (b->fg & TB_BOLD))
          tbw_puts("\x1b[1m");
        tbw_colour(b->fg, 0);
        tbw_colour(b->bg, 1);
        lfg = b->fg;
        lbg = b->bg;
        have = 1;
      }
      tbw_puts(b->ch);
      *f = *b;
      cx = x + 1;
      cy = y;
    }
  }
  tbw_flush();
  return TB_OK;
}

/* Waits up to timeout_ms for one key press or a change of window size. */
static int tb_peek_event(struct tb_event *ev, int timeout_ms) {
  DWORD start = GetTickCount();
  memset(ev, 0, sizeof *ev);
  for (;;) {
    int w, h;
    tbw_size(&w, &h);
    if (w != tbw.w || h != tbw.h) {
      tbw.w = w;
      tbw.h = h;
      tbw_alloc();
      ev->type = TB_EVENT_RESIZE;
      ev->w = w;
      ev->h = h;
      return TB_OK;
    }
    DWORD waited = GetTickCount() - start;
    DWORD left = waited >= (DWORD)timeout_ms ? 0 : (DWORD)timeout_ms - waited;
    if (WaitForSingleObject(tbw.in, left) != WAIT_OBJECT_0)
      return TB_ERR;
    INPUT_RECORD rec;
    DWORD got = 0;
    if (!ReadConsoleInputW(tbw.in, &rec, 1, &got) || !got)
      return TB_ERR;
    if (rec.EventType == KEY_EVENT && rec.Event.KeyEvent.bKeyDown) {
      WCHAR c = rec.Event.KeyEvent.uChar.UnicodeChar;
      if (rec.Event.KeyEvent.wVirtualKeyCode == VK_ESCAPE)
        c = 0x1b;
      if (c) {
        ev->type = TB_EVENT_KEY;
        if (c < 0x20 || c == 0x7f)
          ev->key = c;
        else
          ev->ch = c;
        return TB_OK;
      }
    }
    /* other records (key releases, focus, mouse) are passed over; a
       resize is picked up by the size check at the top */
  }
}

#endif
