#pragma once
#include "scene.h"
// Premultiplied BGRA for UpdateLayeredWindow.
#define WHITE 0xfffbf0
#define ICE 0xc3e7ff
#define INK 0x182747
#define RED 0xed4156
#define GOLD 0xffbd3d
#define MINT 0x3adac4
static U colors[] = {RED, GOLD, MINT, 0x86bfff, 0xff91c5};
#ifdef _WIN32
void *gpuCreate(unsigned, unsigned);
void gpuFree(void *);
void gpuBegin(void *, int);
int gpuEnd(void *, U *);
void gpuCircle(void *, float, float, float, U, int);
void gpuRect(void *, int, int, int, int, U, int);
void gpuLine(void *, float, float, float, float, float, U);
#define ACCEL(fn)                                                              \
  if (d->gpu) {                                                                \
    fn;                                                                        \
    return;                                                                    \
  }
#else
#define ACCEL(fn)
#endif
static void dot(Scene *d, int x, int y, U c, int a) {
  if ((unsigned)x >= (U)d->w || (unsigned)y >= (U)d->h || a <= 0)
    return;
  ACCEL(gpuRect(d->gpu, x, y, 1, 1, c, a));
  U *p = d->pix + y * d->w + x;
  if (a >= 255) {
    *p = c | 0xff000000;
    return;
  }
  U t = *p, m = 255 - a;
  *p = ((a + ((t >> 24) * m) / 255) << 24) |
       ((((c & 0xff00ff) * a + (t & 0xff00ff) * m) >> 8) & 0xff00ff) |
       ((((c & 0xff00) * a + (t & 0xff00) * m) >> 8) & 0xff00);
}
static void disk(Scene *d, float x, float y, float r, U c, int a) {
  ACCEL(gpuCircle(d->gpu, x, y, r, c, a));
  for (int j = floorf(y - r); j <= y + r + 1; j++)
    for (int i = floorf(x - r); i <= x + r + 1; i++) {
      float q = (x - i) * (x - i) + (y - j) * (y - j);
      if (q < (r + .5) * (r + .5))
        dot(d, i, j, c, a * fminf(1, r + .5f - sqrtf(q)));
    }
}
static void box(Scene *d, int x, int y, int w, int h, U c) {
  ACCEL(gpuRect(d->gpu, x, y, w, h, c, 255));
  for (int j = y; j < y + h; j++)
    for (int i = x; i < x + w; i++)
      dot(d, i, j, c, 255);
}
static void stroke(Scene *d, float x, float y, float X, float Y, float r, U c) {
  ACCEL(gpuLine(d->gpu, x, y, X, Y, r, c));
  int n = 1 + fmaxf(fabsf(X - x), fabsf(Y - y));
  for (int i = 0; i <= n; i++)
    disk(d, x + (X - x) * i / n, y + (Y - y) * i / n, r, c, 255);
}
#define D(x, y, r, c) disk(d, x, y, r, c, 255)
#define L(x, y, X, Y, r, c) stroke(d, x, y, X, Y, r, c)
#define Q(x, y, w, h, c) box(d, x, y, w, h, c)
static void cap(Scene *d, int x, int y) {
  for (int i = 0; i < 15; i++)
    Q(x - 15 + i, y - i, 30 - i, 2, RED);
  L(x - 15, y, x + 15, y, 3, WHITE);
  D(x + 14, y - 14, 4, WHITE);
}
static void face(Scene *d, int x, int y) {
  for (int s = -1; s <= 1; s += 2) {
    D(x + s * 7, y, 2.6, INK);
    D(x + s * 7 + 1, y - 1, .9, WHITE);
    D(x + s * 12, y + 5, 2.5, 0xffac96);
  }
  D(x, y + 4, 2, INK);
}
#include "rig.h"
#include "friends.h"
static void render(Scene *d, int active) {
  int w = d->w, h = d->h, y = d->floor, x;
  if (d->gpu) {
  } else if (d->bg)
    memcpy(d->pix, d->bg, (size_t)w * h * 4);
  else if (active)
    for (int i = 0; i < w * h; i++)
      d->pix[i] = 0x01000000;
  else
    memset(d->pix, 0, (size_t)w * h * 4);
  for (int i = 0; i < d->n; i++) {
    Flake *f = d->f + i;
    float r = f->s * (.25 + cfg[SCALE] * .006), a = f->a * 255;
    if(cfg[SEASON]==1){
      U c=(i%2)?0xffb8ce:0xffdbe5;float wobble=sinf(d->time*2+f->p)*r;
      disk(d,f->x-wobble*.25,f->y,r*.8,c,a*.88);disk(d,f->x+wobble*.25,f->y-1,r*.65,WHITE,a*.65);
    } else if(cfg[SEASON]==2){
      disk(d,f->x,f->y,r*2.2,0xffdf72,(int)(a*.12));disk(d,f->x,f->y,r*.65,0xffef95,(int)(a*(.45+.4*sinf(d->time*3+f->p))));
    } else if(cfg[SEASON]==3){
      U c=(i%3==0)?0xf4b84e:(i%3==1)?0xe66d46:0xca7943;
      L(f->x-r,f->y-r*.3,f->x+r,f->y+r*.3,r*.75,c);
    } else if(cfg[SEASON]==4 || cfg[SEASON]==5){
      U c=cfg[SEASON]==4?0xffbd48:0xff9458;
      disk(d,f->x,f->y,r*1.1,c,a);L(f->x,f->y-r,f->x,f->y+r,.7,RED);
    } else if (!f->ice) {
      if (f->s > 6)
        disk(d, f->x, f->y, r * 1.91, ICE, a * .064);
      disk(d, f->x, f->y, r * 1.4, 0xffebc0, a * .15);
      disk(d, f->x, f->y, r * .72, WHITE, a * .89);
    } else {
      for (int j = 0; j < 6; j++) {
        float an = f->p + d->time * (.16 + .46 * sinf(f->p)) + j * 1.047198,
              dx = cosf(an) * r * 2, dy = sinf(an) * r * 2;
        L(f->x, f->y, f->x + dx, f->y + dy, .69, WHITE);
        for (int s = -1; s <= 1; s += 2)
          L(f->x + dx * .53, f->y + dy * .53, f->x + dx * .78 + s * dy * .24,
            f->y + dy * .78 - s * dx * .24, .62, ICE);
      }
      D(f->x, f->y, 1.45, GOLD);
    }
  }
  for (int i = 0; i < R; i++) {
    Roof *r = d->roof + i;
    if (!r->id)
      continue;
    for (int j = 0; j < B && j * 4 + r->x < r->end; j++) {
      float a = r->h[j];
      if (a < .5)
        continue;
      for (int k = 0; k < 4 && j * 4 + r->x + k < r->end; k++) {
        int z = a;
        if (j + 1 < B && r->h[j + 1] > 0)
          z += roundf((r->h[j + 1] - a) * k * .25);
#ifdef _WIN32
        if (d->gpu) {
          int px = r->x + 4 * j + k;
          if (z > 3)
            gpuRect(d->gpu, px, r->y - z + 3, 1, z - 3, ICE, 235);
          if (z > 0)
            gpuRect(d->gpu, px, r->y - z, 1, z < 3 ? z : 3, WHITE, 235);
          continue;
        }
#endif
        for (int b = 1; b <= z; b++)
          dot(d, r->x + j * 4 + k, r->y - b, b > z - 3 ? 0xffffff : ICE, 235);
      }
    }
  }
  if(cfg[SEASON]==0) for(int j=0;j<128;j++) if(d->tracks[j].r>0){
    Body*t=&d->tracks[j];disk(d,t->x,t->y-2,2.2,0x8eb4d3,(int)(fminf(1,t->r)*120));}
  if(cfg[CURSOR_SNOW]&&d->mx>=0&&d->mx<d->w&&d->my>=0&&d->my<d->h && d->cursor_snow>0){
    disk(d,d->mx+5,d->my-1,d->cursor_snow,WHITE,220);}
  if(cfg[WINDOW_DECOR]) for(int j=0;j<R;j++){Roof*rf=&d->roof[j];if(rf->id<=1)continue;
    for(int a=rf->x+12;a<rf->end-8;a+=42){
      L(a,rf->y-3,a+20,rf->y-1,.6,0x395d57);
      disk(d,a,rf->y-3,2,colors[(a/42)%5],180);}}
  if(cfg[CABIN]){
    int bx=d->w-100, by=d->floor;
    Q(bx-42,by-59,84,59,0x794a3a);Q(bx-45,by-59,90,4,0x54332c);
    for(int j=0;j<33;j++){int a=(33-j)*1.45; Q(bx-a,by-91+j,a*2,2,0x7b3542);}
    Q(bx-28,by-48,19,20,(cfg[NIGHT_AUTO]&&(d->hour>=17||d->hour<7))?0xffcf76:0x97c9d0);
    Q(bx+12,by-48,19,20,(cfg[NIGHT_AUTO]&&(d->hour>=17||d->hour<7))?0xffcf76:0x97c9d0);
    Q(bx-7,by-34,14,34,0x473334);Q(bx+22,by-92,8,18,0x54332c);
    disk(d,bx+26+5*sin(d->time),by-104-fmod(d->time*7,20),4,0xb0bac6,65);
  }
  if (cfg[LIGHTS])
    for (int i = 0; i <= w + 48; i += 48) {
      int a = 10 + 7 * sin(i * .024), b = 10 + 7 * sin((i + 48) * .024);
      L(i, a, i + 48, b, 1.3, INK);
      disk(d, i, a + 6, 13, palettes[cfg[THEME]][i / 48 % 5],
           54 + 33 * sinf(d->time * (.6 + cfg[FLASH] * .09) + i));
      D(i, a + 6, 5, palettes[cfg[THEME]][i / 48 % 5]);
      D(i - 1, a + 4, 1.4, WHITE);
    }
  if (cfg[TREE])
    for (int jx = 0; jx < cfg[FOREST]; jx++) {
      x = 55 + (int)(jx * 0.618034 * (w - 110)) % (w > 110 ? w - 110 : 1);
      y = cfg[PLACE] == 1 || (cfg[PLACE] == 2 && jx % 2) ? h : d->floor;
      Q(x - 6, y - 26, 13, 26, 0x88442a);
      for (int k = 0; k < 3; k++)
        for (int j = 0; j < 45; j++) {
          int a = j * (.54 + .14 * k);
          Q(x - a, y - 110 + k * 26 + j, 2 * a + 1, 1,
            k == 0   ? 0x1abb99
            : k == 1 ? 0x128869
                     : 0x086453);
        }
      for (int k = 0; k < 11; k++)
        D(x + sin(k * 4) * (.9 + k * 1.8), y - 86 + k * 6, 3, colors[k % 5]);
      for (int j = 0; j < 5; j++)
        L(x, y - 108, x + 10 * sin(1.2566 * j), y - 108 - 10 * cos(1.2566 * j),
          2, GOLD);
    }
  y = d->floor;
  for (int i = 0; i < 12; i++) {
    Body *b = d->man + i;
    if (!b->r)
      continue;
    float r = b->r;
    x = b->x;
    if(d->nm>=3)x+=(int)(4*sinf(d->time*3+i));
    D(x, y - r, r, ICE);
    D(x, y - r - 2, r - 2, WHITE);
    D(x, y - 2.5 * r, .72 * r, WHITE);
    for (int s = -1; s <= 1; s += 2) {
      D(x + s * .28 * r, y - 2.6 * r, 2, INK);
      L(x+s*.8*r,y-r,x+s*1.42*r,y-(1.7+(d->manJoy[i]>0&&s>0?.35*sin(d->time*11):0))*r,2,0x955728);
    }
    L(x, y - 2.41 * r, x + .4 * r, y - 2.34 * r, 2, 0xff8129);
    L(x - .65 * r, y - 1.94 * r, x + .65 * r, y - 1.94 * r, 3, RED);
    L(x - .65 * r, y - 1.94 * r, x + .65 * r, y - 1.94 * r, 3, RED);
    L(x + .35 * r, y - 1.94 * r, x + .57 * r, y - 1.35 * r, 3, RED);
    D(x, y - r, 2, INK);
    D(x, y - r * 1.45, 2, INK);
    cap(d, x, y - 3 * r);
  }
  extras(d);
  if (d->drag == P)
    D(d->ball.x, d->ball.y, d->ball.r, WHITE);
  if (d->truck > -400) {
    x = d->truck;
    U c = ((U[]){GOLD, RED, 0xc27f4c, 0x61bfee})[cfg[SKIN]];
    Q(x - 42, y - 32, 74, 22, c);
    Q(x - 25, y - 57, 38, 28, c);
    Q(x - 20, y - 53, 28, 19, INK);
    Q(x - 8, y - 53, 3, 19, c);
    D(x - 5, y - 61, 5, RED);
    L(x + 21, y - 17, x + 49, y - 9, 4, INK);
    L(x + 37, y - 32, x + 51, y - 4, 5, c);
    for (int s = -1; s <= 1; s += 2) {
      D(x + s * 23, y - 12, 13, INK);
      D(x + s * 23, y - 12, 6, ICE);
    }
    for (int j = 0; j < 14; j++)
      D(x + 54 + 12 * sin(j + d->time * 10),
        y - 5 - fmod(j * 7 + d->time * 92, 48), 3, WHITE);
  }
  if (d->santa > -400)
    sleigh(d);
  for (int i = 0; i < d->ng; i++) {
    Body *b = d->gift + i;
    if (b->r <= 0)
      continue;
    float a = b->type == 4 ? 0 : d->time * 3 + i;
    float c = cosf(a), s = sinf(a);
    x = b->x;
    y = b->y;
    for (int j = -8; j <= 8; j++) {
      U color = i % 2 ? RED : 0x179973;
      L(x - 8 * c - j * s, y - 8 * s + j * c, x + 8 * c - j * s,
        y + 8 * s + j * c, 1, abs(j) < 2 ? GOLD : color);
    }
    L(x - 9 * s, y + 9 * c, x + 9 * s, y - 9 * c, 1.6, GOLD);
    for (int q = -1; q <= 1; q += 2)
      D(x + 10 * s + 3 * q * c, y - 10 * c + 3 * q * s, 2.7, GOLD);
  }
}
