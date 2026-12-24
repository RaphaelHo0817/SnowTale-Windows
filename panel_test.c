// Linux visual test of the shared control layout, using Cairo instead of Win32
// fonts.
#include "draw.h"
#include <stdio.h>
#include <wchar.h>
#include <locale.h>
#include <assert.h>
typedef void *HDC;
extern HDC cairo_image_surface_create(int, int, int), cairo_create(HDC);
extern void cairo_set_source_rgb(HDC, double, double, double),
    cairo_set_font_size(HDC, double),
    cairo_select_font_face(HDC, const char *, int, int),
    cairo_arc(HDC, double, double, double, double, double),
    cairo_fill_preserve(HDC), cairo_stroke(HDC),
    cairo_show_text(HDC, const char *), cairo_move_to(HDC, double, double),
    cairo_set_line_width(HDC, double),
    cairo_text_extents(HDC, const char *, double *), cairo_close_path(HDC);
extern int cairo_surface_write_to_png(HDC, const char *);
static void color(HDC a, U c) {
  cairo_set_source_rgb(a, (c >> 16) / 255., (c >> 8 & 255) / 255.,
                       (c & 255) / 255.);
}
static void rect(HDC a, int x, int y, int w, int h, int rad, U c, U e) {
  extern void cairo_new_path(HDC);
  cairo_new_path(a);
  double r = fmin(rad * .5, fmin(w, h) * .5);
  for (int i = 0; i < 4; i++)
    cairo_arc(a, x + (i == 0 || i == 3 ? w - r : r), y + (i < 2 ? h - r : r), r,
              i * M_PI / 2, (i + 1) * M_PI / 2);
  cairo_close_path(a);
  color(a, c);
  cairo_fill_preserve(a);
  color(a, e);
  cairo_stroke(a);
}
static void label(HDC a, int x, int y, int w, int h, const wchar_t *t, U c,
                  int size, int mid) {
  char buf[1024] = {0};
  wcstombs(buf, t, 1023);
  double s = size == 2 ? 25 : size ? 17 : 15;
  cairo_select_font_face(a, "Noto Sans CJK SC", 0, size ? 1 : 0);
  cairo_set_font_size(a, s);
  double metrics[6];
  cairo_text_extents(a, buf, metrics);
  if (metrics[4] > w + 1)
    fprintf(stderr, "width %.1f > %d %s\n", metrics[4], w, buf);
  color(a, c);
  cairo_move_to(a, mid ? x + (w - metrics[4]) / 2 : x, y + h * .5 + s * .37);
  cairo_show_text(a, buf);
}
static int playing, muted, active, paused, startup, musicLen, musicPos;
static double processCpu;static unsigned long long workingMiB;
enum {
  PAUSE = 100,
  INTERACT,
  SHAKE,
  STORM,
  CLEAR,
  BUILD,
  SANTA,
  PLAY,
  PREV,
  NEXT,
  LOCAL,
  QUIT,
  SHOW,
  HIDE,
  ABOUT,
  SLIDE = 200,
  TRACK = 300,
  PAINTJOB = 310,
  MINUTES = 320,
  LAMP = 330,
  FLY = 340,
  LOCATION = 350,
  SUBPET = 360,
  ADDPET = 370,
  RELEASE = 390,
  ADD,
  REMOVE,
  BOOT,
  SAVER,
  STOPAT, SEASON_FIRST=410, PRESET_FIRST=420, SAVE_USER=430, LOAD_USER, PERF_REPORT
};
static const wchar_t *songs[] = {L"We Wish You a Merry Christmas",
                                 L"Jingle Bells · 铃儿响叮当",
                                 L"Deck the Halls · 装饰大厅",
                                 L"Silent Night · 平安夜",
                                 L"糖梅仙子舞曲",
                                 L"本地音乐"};
static int mins[] = {1, 3, 5, 10};
typedef struct {
  int id, x, y, w, h;
} Hit;
static Hit hits[140];
static int nh;
static void tile(HDC dc, int x, int y, int size, U *p) {
  extern HDC cairo_image_surface_create_for_data(unsigned char *, int, int, int,
                                                 int);
  extern void cairo_save(HDC), cairo_translate(HDC, double, double),
      cairo_scale(HDC, double, double),
      cairo_set_source_surface(HDC, HDC, double, double), cairo_paint(HDC),
      cairo_restore(HDC), cairo_surface_destroy(HDC);
  HDC im =
      cairo_image_surface_create_for_data((unsigned char *)p, 0, 64, 64, 256);
  cairo_save(dc);
  cairo_translate(dc, x, y);
  cairo_scale(dc, size / 64., size / 64.);
  cairo_set_source_surface(dc, im, 0, 0);
  cairo_paint(dc);
  cairo_restore(dc);
  cairo_surface_destroy(im);
}

#include "minis.h"
#include "panel.h"
int main() {
  setlocale(LC_ALL, "");
  HDC img = cairo_image_surface_create(0, PW, PH), d = cairo_create(img);
  cairo_set_line_width(d, 1);
  uiTime = 1000;
  nextPlow = 163;
  gpuLive = 1;
  rateNow = 60;
  showStorm = 12;
  truckLive = 1;
  santaLive = 1;
  feedback(STORM);
  paint(d);
  assert(nh < 140);
  for (int i = 0; i < nh; i++) {
    Hit a = hits[i];
    assert(hitTest(a.x + a.w / 2, a.y + a.h / 2) == a.id);
    assert(a.x >= 0 && a.y >= 0 && a.x + a.w <= PW && a.y + a.h <= PH);
    for (int j = 0; j < i; j++) {
      Hit b = hits[j];
      if (a.x < b.x + b.w && a.x + a.w > b.x && a.y < b.y + b.h &&
          a.y + a.h > b.y)
        assert(0);
    }
  }
  assert(disabled(STORM) && disabled(CLEAR) && disabled(SANTA) &&
         !disabled(WIN));
  printf("%d controls\n", nh);
  return cairo_surface_write_to_png(img, "panel.png");
}
