#include "draw.h"
#include <assert.h>
#include <stdio.h>
static Scene s;
static U p[1280 * 720];
static void start() {
  init(&s, 1280, 720, 668, p);
  roof(&s, 1, 0, 1280, 668);
  cfg[PETS] = 0;
}
int main() {
  assert(cfg[GPU] && cfg[FPS] == 1 && cfg[CLICKFX]);
  start();
  s.marble[0] = (Body){440, 632, 0, 0, 36};
  s.marble[1] = (Body){240, 648, 0, 0, 20};
  grab(&s, 240, 648);
  assert(s.lifted == 1);
  moveBody(&s, 440, 576, .03);
  drop(&s);
  assert(men == 1 && !s.marble[1].r && !s.marble[0].r);
  s.marble[2] = (Body){620, 640, 0, 0, 28};
  grab(&s, 620, 640);
  moveBody(&s, 620, 148, .016);
  moveBody(&s, 620, 148, .016);
  drop(&s);
  for (int i = 0; i < 100; i++)
    update(&s, .016);
  assert(!s.marble[2].r);
  s.marble[3] = (Body){300, 648, 0, 0, 20};
  s.marble[4] = (Body){379, 648, 0, 0, 20};
  s.physics[3].speed = 340;
  for (int i = 0; i < 24; i++)
    ballStep(&s, .016);
  assert(s.marble[4].x > 379);
  start();
  cfg[PETS] = 1;
  Body *b = s.pet;
  grab(&s, b->x, b->y);
  moveBody(&s, 19, 195, .02);
  drop(&s);
  assert(s.mood[0].wall > 3);
  for (int i = 0; i < 243; i++)
    update(&s, .016);
  assert(s.mood[0].chute);
  start();
  cfg[PETS] = 1;
  b = s.pet;
  grab(&s, b->x, b->y);
  moveBody(&s, 250, 180, .02);
  moveBody(&s, 250, 180, .02);
  drop(&s);
  assert(s.mood[0].chute);
  for (int i = 0; i < 65; i++)
    update(&s, .016);
  assert(b->vy <= 90 && b->y < 350);
  s.gift[0] = (Body){s.pet[1].x, 659, 0, 0, 8};
  s.ng = 1;
  update(&s, .016);
  assert(s.gift[0].r == 0 && s.mood[1].carry > 0);
  puts("PASS stacking, shatter, momentum, wall, parachute, unwrapping");
  for (int i = 0; i < 6; i++)
    cfg[DOG + i] = 3;
  for (int f = 0; f < 24000; f++) {
    if (f % 117 == 0)
      visit(&s);
    if (f % 339 == 0)
      plow(&s);
    if (f % 99 == 0)
      react(&s, f % P);
    if (f % 83 == 0)
      cfg[LEGACY] ^= 1;
    if (f % 19 == 0)
      render(&s, 0);
    sweep(&s, rand() % 1280, 660);
    update(&s, 1.f / (30 << (f % 3)));
    for (int i = 0; i < P; i++)
      assert(isfinite(s.pet[i].x) && isfinite(s.pet[i].y));
    for (int i = 0; i < 12; i++)
      assert(isfinite(s.marble[i].x) && s.marble[i].r <= 62);
  }
  printf("PASS 24000 mixed simulation ticks, %.1fs, %llu flakes\n", s.time,
         fallen);
}
