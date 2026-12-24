#include "draw.h"
#include <stdio.h>
#include <assert.h>
static Scene s;
static U pixels[1024 * 320];
int main(int argc, char **argv) {
  init(&s, 1024, 320, 280, pixels);
  roof(&s, 1, 0, 1024, 280);
  for (int j = 0; j < 256; j++)
    s.roof[0].h[j] = 16 + 4 * sinf(j * .21);
  if (argc == 1) {
    sweep(&s, 130, 270);
    sweep(&s, 200, 270);
    assert(s.held >= 0);
    int k = s.held;
    float r = s.marble[k].r;
    assert(r > 10 && s.roof[0].h[40] == 0);
    sweep(&s, 310, 270);
    assert(s.marble[k].r > r);
    sweep(&s, 310, 160);
    assert(s.held == -1);
    sweep(&s, 310, 270);
    sweep(&s, 313, 270);
    assert(s.held == k);
    r = s.marble[k].r;
    sweep(&s, 240, 270);
    assert(s.marble[k].r == r);
    sweep(&s, 440, 271);
    assert(s.marble[k].r > r);
    int x = s.pet[0].x, y = s.pet[0].y;
    for (int i = 0; i < 3; i++) {
      grab(&s, x, y);
      assert(s.drag == 0);
      drop(&s);
      if (i < 2)
        for (int j = 0; j < 8; j++)
          update(&s, .025);
    }
    assert(s.mood[0].taps == 0 && s.nextFX >= 70);
    for (int j = 0; j < 6; j++)
      assert(s.pet[j].vy < 0);
    for (int i = 0; i < 6; i++)
      cfg[DOG + i] = 3;
    for (int j = 0; j < 400; j++) {
      update(&s, .016);
      if (j % 8 == 0)
        render(&s, 0);
    }
    for (int i = 0; i < P; i++)
      assert(isfinite(s.pet[i].x) && isfinite(s.pet[i].y));
    cfg[BALL] = 0;
    sweep(&s, 50, 270);
    assert(s.held == -1);
    puts("PASS sweep, pickup, empty track, re-roll, taps, group jump, 18 pets");
    return 0;
  }
  cfg[TREE] = cfg[LIGHTS] = 0;
  cfg[DENSITY] = 4;
  for (int frame = 0; frame < 360; frame++) {
    int x = 50, y = 165;
    if (frame >= 35 && frame < 139) {
      x = 50 + (frame - 35) * 5;
      y = 270;
    } else if (frame >= 139 && frame < 165) {
      x = 565;
      y = 270 - (frame - 139) * 5;
    } else if (frame >= 165 && frame < 220) {
      x = s.pet[1].x;
      y = s.pet[1].y;
      if (frame == 170) {
        grab(&s, x, y);
        drop(&s);
      }
    } else if (frame >= 220 && frame < 265) {
      x = s.pet[2].x;
      y = s.pet[2].y;
      if (frame == 225 || frame == 233 || frame == 241) {
        grab(&s, x, y);
        drop(&s);
      }
    } else if (frame >= 265) {
      x = s.pet[4].x;
      y = s.pet[4].y;
      if (frame == 275)
        grab(&s, x, y);
      if (frame >= 276 && frame < 302) {
        x = 700 - (frame - 276) * 6;
        y = 246 - (frame - 276) * 4;
        moveBody(&s, x, y, 1.f / 30);
      }
      if (frame == 302)
        drop(&s);
    }
    sweep(&s, x, y);
    update(&s, 1.f / 30);
    render(&s, 0);
    for (int j = 0; j < 320; j++)
      for (int i = 0; i < 1024; i++) {
        U *p = pixels + j * 1024 + i;
        float a = 1 - (*p >> 24) / 255.f;
        int q = j < 280 ? 22 + j / 13 : 26;
        *p = 0xff000000 | ((*p & 0xffffff) + ((int)(a * q) << 16) +
                           ((int)(a * (q + 18)) << 8) + (int)(a * (q + 46)));
      }
    for (int i = 0; i < 6; i++)
      box(&s, 400 + 40 * i, 290, 21, 21, colors[i % 5]);
    for (int h = 0; h < 20; h++)
      box(&s, x, y + h, h * 2 / 3 + 2, 1, INK);
    for (int h = 2; h < 17; h++)
      box(&s, x + 1, y + h, h * 2 / 3, 1, WHITE);
    fwrite(pixels, 4, 1024 * 320, stdout);
  }
}
