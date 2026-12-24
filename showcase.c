#include "draw.h"
#include <stdio.h>
static Scene s;
static U pix[1120 * 510];
int main() {
  init(&s, 1120, 510, 475, pix);
  roof(&s, 1, 0, 1120, 475);
  for (int j = 0; j < 280; j++)
    s.roof[0].h[j] = 12 + 3 * sinf(j * .26);
  cfg[DENSITY] = 10;
  visit(&s);
  cfg[AUTO] = 0;
  for (int f = 0; f < 480; f++) {
    int x = -500, y = 260;
    if (f < 85) {
      x = 40 + 5 * f;
      y = 470;
    }
    if (f == 28) {
      s.pet[4].y = 140;
      s.mood[4].chute = 1;
    }
    if (f == 62) {
      s.pet[5].x = 1097;
      s.pet[5].y = 240;
      s.mood[5].wall = 2.1;
    }
    if (f == 107 || f == 115 || f == 123)
      react(&s, 2);
    if (f == 142)
      shot(&s, 1, 3, 1);
    if (f == 215)
      plow(&s);
    if (f == 335) {
      s.marble[3] = (Body){335, 435, 0, 0, 40};
      s.marble[4] = (Body){690, 452, 0, 0, 23};
    }
    if (f == 345) {
      s.lifted = 4;
      s.drag = P;
      s.ball = s.marble[4];
    }
    if (f >= 345 && f < 392) {
      float p = (f - 345) / 46.f;
      s.ball.x = 690 - 355 * p;
      s.ball.y = 452 - 82 * p - 163 * sinf(p * 3.14159);
      x = s.ball.x;
      y = s.ball.y;
    }
    if (f == 392)
      drop(&s);
    sweep(&s, x, y);
    update(&s, 1 / 30.f);
    render(&s, 0);
    for (int j = 0; j < 510; j++)
      for (int i = 0; i < 1120; i++) {
        U *p = pix + j * 1120 + i;
        float a = 1 - (*p >> 24) / 255.f;
        int q = j < 475 ? 12 + j / 12 : 22;
        *p = 0xff000000 | ((*p & 0xffffff) + ((int)(a * q) << 16) +
                           ((int)(a * (q + 20)) << 8) + (int)(a * (q + 50)));
      }
    for (int i = 0; i < 6; i++)
      box(&s, 450 + 40 * i, 482, 21, 21, colors[i % 5]);
    if (x > 0) {
      for (int h = 0; h < 20; h++)
        box(&s, x, y + h, h * 2 / 3 + 2, 1, INK);
      for (int h = 2; h < 17; h++)
        box(&s, x + 1, y + h, h * 2 / 3, 1, WHITE);
    }
    fwrite(pix, 4, 1120 * 510, stdout);
  }
}
