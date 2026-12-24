#include "draw.h"
#include "scene.h"
#include <assert.h>
#include <stdio.h>
static Scene s;
static U pix[1280 * 720];
int main() {
  init(&s, 1280, 720, 686, pix);
  roof(&s, 1, 0, 1280, 686);
  roof(&s, 2, 230, 960, 260);
  prune(&s);
  for (int i = 0; i < 1300; i++)
    update(&s, .033);
  assert(s.roof[1].h[42] > 0 && s.roof[0].h[0] > 0);
  int n = s.n;
  roof(&s, 2, 232, 970, 260);
  assert(s.n > n && s.roof[1].h[42] == 0);
  grab(&s, 100, 450);
  moveBody(&s, 420, 450, .05);
  drop(&s);
  assert(men == 1);
  grab(&s, s.pet[0].x, s.pet[0].y);
  assert(s.drag == 0);
  moveBody(&s, s.pet[0].x + 60, 300, .04);
  drop(&s);
  assert(s.pet[0].vx > 0);
  visit(&s);
  plow(&s);
  s.storm = 8;
  for (int i = 0; i < 125; i++)
    update(&s, .033);
  assert(s.ng > 0 && s.truck > 0);
  render(&s, 0);
  FILE *f = fopen("frame.ppm", "wb");
  fprintf(f, "P6\n1280 720\n255\n");
  for (int i = 0; i < 1280 * 720; i++) {
    U a = pix[i] >> 24;
    for (int j = 2; j >= 0; j--) {
      U c = (pix[i] >> (8 * j)) & 255;
      assert(c <= a);
      fputc(c + (255 - a) * (28 + (2 - j) * 25) / 255, f);
    }
  }
  fclose(f);
  for (int i = 0; i < 7200; i++) {
    if (!(i % 100))
      render(&s, i % 200 == 0);
    update(&s, .05);
  }
  assert(runs >= 2);
  printf("PASS %llu flakes, %llu plows\n", fallen, runs);
}
