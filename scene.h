#pragma once
// SnowTale Windows. Layer ranges adapted from Sources/SnowPhysics.swift (MIT).
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
typedef uint32_t U;
enum {
  WIN = 1,
  GROUND,
  AUTO,
  BALL,
  PETS,
  LIGHTS,
  TREE,
  SCHEDULE,
  ECO,
  MAINONLY,
  DENSITY,
  SCALE,
  WIND,
  DEPTH,
  SPEED,
  SKIN,
  INTERVAL,
  VOL,
  SONG,
  FLIGHT,
  BELL,
  FOREST,
  PLACE,
  LIVE,
  THEME,
  FLASH,
  SHUFFLE,
  SHAKEBAR,
  DIRECT,
  DOG,
  PENGUIN,
  DEER,
  CAKE,
  PANDA,
  ELF,
  TIMEOUT,
  LEGACY,
  GPU,
  FPS,
  CLICKFX,
  SEASON, PRESET, CABIN, WINDOW_DECOR, NIGHT_AUTO, CURSOR_SNOW, MELT,
  COUNT
};
int cfg[COUNT] = {0,  1,  1, 1, 1,  1, 1, 1, 1, 0, 0, 42, 48, 50,
                  22, 45, 0, 3, 45, 0, 2, 0, 1, 0, 1, 0,  23, 0,
                  0,  1,  1, 1, 1,  1, 1, 1, 0, 0, 1, 1,  1, 0,0,1,1,1,1,0};
typedef struct {
  float x, y, v, s, a, p, u, wind;
  int ice;
} Flake;
typedef struct {
  float x, y, vx, vy, r;
  int type;
} Body;
#define N 4000
#define R 64
#define B 4096
typedef struct {
  uintptr_t id;
  int x, y, end, seen;
  float h[B];
} Roof;
#define P 18
typedef struct {
  float wait, target, step, stretch, spring, blink, joy, spin, first, windup,
      gaze;
  int dir, taps, variant, reply, chute;
  uintptr_t support,climb; int climbSide,climbStage; float support_y;
  float wall, greet, carry, rest, special, cool, cannon, replyTime;
} Mood;
typedef struct {
  float speed, fall, lift, quiet; uintptr_t surface;
} BallState;
typedef struct {
  int w, h, floor, n, busy, drag, blocked;
  U *pix, *bg;
  void *gpu;
  BallState physics[12];
  int lifted; uintptr_t sweepRoof;
  float windTime, gust, cursorX, cursorY, lag, dropPose;
  int hour; float cursor_snow, idle_cursor, foot_at[P]; Body tracks[128]; int ntracks;
  int holiday_key;
  int solo;
  float time, storm, truck, santa, nextSnow, nextVisit, roll;
  Flake f[N];
  Roof roof[R];
  Mood mood[P];
  Body marble[12], fx[256];
  int nextFX, nextBall, held, over, mx, my, downx, downy, pulled;
  float pressed, repeatUntil;
  int repeatX, repeatY, repeatID;
  Body pet[P], gift[24], man[12], ball;
  float manJoy[12]; int nm, ng;
} Scene;
unsigned long long fallen, men, runs;
static float rnd(float a, float b) {
  return a + (b - a) * (rand() / (float)RAND_MAX);
}
static int limit(int x, int a, int b) { return x < a ? a : x > b ? b : x; }
static void spawn(Scene *d, Flake *f, int start) {
  static const float layers[][9] = {{2, 3.3, 24, 40, .36, .56, 5, 10, .5},
                                    {3.4, 5.2, 44, 70, .65, .85, 9, 16, .85},
                                    {5.2, 8.2, 75, 115, .88, 1, 14, 24, 1.15}};
  int k = rand() % 3;
  const float *l = layers[k];
  *f = (Flake){rnd(0, d->w),
               start ? rnd(0, d->floor) : rnd(-45, -5),
               rnd(l[2], l[3]),
               rnd(l[0], l[1]),
               rnd(l[4], l[5]),
               rnd(0, 6.28),
               rnd(l[6], l[7]),
               l[8],
               k == 2 && rand() % 4 == 0};
}
static void init(Scene *d, int w, int h, int floorY, U *p) {
  memset(d, 0, sizeof *d);
  d->w = w;
  d->h = h;
  d->floor = floorY;
  d->pix = p;
  d->drag = -1;
  d->truck = d->santa = -500;
  d->nextSnow = cfg[INTERVAL] * 60;
  d->nextVisit = ((int[]){1, 5, 10, 30})[cfg[FLIGHT]] * 60;
  d->lifted = -1;
  d->held = -1;
  d->mx = -500; d->hour=12;
  for (int i = 0; i < P; i++) {
    d->pet[i] = (Body){
        w * (i % 6 + 1) / 7.f + (i / 6) * 54, floorY - 24, 0, 0, 23, i % 6};
    d->mood[i] = (Mood){.special = .7 + i * .81,
                        .wait = rnd(.2, 1.7),
                        .step = rnd(0, 6),
                        .blink = rnd(.3, 3),
                        .dir = i % 2 ? 1 : -1,
                        .variant = i % 3};
  }
}
static void scatter(Scene *d, Roof *r) {
  for (int i = 0; i < B && r->x + i * 4 < r->end; i++) {
    if (r->h[i] > 0 && d->n < N) {
      Flake *f = &d->f[d->n++];
      spawn(d, f, 0);
      f->x = r->x + 4 * i;
      f->y = r->y + 3;
      f->v = rnd(125, 195);
      f->s = fminf(11, r->h[i] + 3);
    }
    r->h[i] = 0;
  }
}
static void roof(Scene *d, uintptr_t id, int x, int end, int y) {
  int slot = -1;
  for (int i = 0; i < R; i++) {
    Roof *r = d->roof + i;
    if (!r->id) {
      if (slot < 0)
        slot = i;
      continue;
    }
    if (r->id != id)
      continue;
    if (r->x != x || r->y != y || r->end != end) {
      for (int p=0;p<P;p++) if(d->mood[p].support==id || d->mood[p].climb==id) {
        d->pet[p].x += x-r->x; d->pet[p].y += y-r->y;
        d->mood[p].support_y=y;
        if(!d->mood[p].climb && (d->pet[p].x<x||d->pet[p].x>end)){d->mood[p].support=0;d->mood[p].climb=0;d->pet[p].vy=1;}
      }
      for(int q=0;q<12;q++)if(d->physics[q].surface==id){
        d->marble[q].x+=x-r->x;d->marble[q].y+=y-r->y;
        if(d->marble[q].x<x||d->marble[q].x>end)d->physics[q].surface=0;
      }
      scatter(d, r);
    }
    slot = i;
    break;
  }
  if (slot < 0)
    return;
  Roof *r = d->roof + slot;
  r->id = id;
  r->x = x;
  r->end = end;
  r->y = y;
  r->seen = 1;
}
static void prune(Scene *d) {
  for (int i = 0; i < R; i++) {
    Roof *r = d->roof + i;
    if (r->id && !r->seen) {
      for(int p=0;p<P;p++) if(d->mood[p].support==r->id||d->mood[p].climb==r->id) {
        d->mood[p].support=0;d->mood[p].climb=0;d->pet[p].vy=1;
      }
      for(int q=0;q<12;q++)if(d->physics[q].surface==r->id){d->physics[q].surface=0;d->physics[q].fall=1;}
      scatter(d, r);
      r->id = 0;
    }
    r->seen = 0;
  }
}
static void snowman(Scene *d, float x, float r) {
  d->man[d->nm++ % 12] = (Body){limit(x, r, d->w - r), d->floor, 0, 0, r};
  men++;
}
#include "motion.h"
static void grab(Scene *d, int x, int y) {
  if (d->time < d->repeatUntil && enabled(d->repeatID) &&
      hypotf(x - d->repeatX, y - d->repeatY) < 19) {
    d->downx = x;
    d->downy = y;
    d->pressed = d->time;
    d->pulled = 0;
    d->drag = d->repeatID;
    return;
  }
  if (cfg[PETS])
    for (int i = P - 1; i >= 0; i--)
      if (enabled(i) && hypotf(x - d->pet[i].x, y - d->pet[i].y) < 34) {
        d->downx = x;
        d->downy = y;
        d->pressed = d->time;
        d->pulled = 0;
        d->mood[i].support=0;d->mood[i].climb=0;
        d->mood[i].spring = -3;
        d->drag = i;
        return;
      }
  if(cfg[BALL]) for(int j=0;j<12;j++){
    Body*m=d->man+j;if(m->r<=0)continue;
    if(hypotf(x-m->x,y-(d->floor-2.5*m->r))<m->r*.8){
      d->manJoy[j]=1.2;for(int n=0;n<12;n++)emit(d,m->x,d->floor-2.5*m->r,rnd(-90,90),rnd(-160,-50),3+n%5,.7);return;}}
  if (cfg[BALL]) {
    for (int i = 11; i >= 0; i--) {
      Body *b = d->marble + i;
      if (b->r > 0 && hypotf(x - b->x, y - b->y) < b->r + 4) {
        d->drag = P;
        d->lifted = i;
        d->held = -1;
        d->ball = *b;
        d->ball.vx = d->ball.vy = 0;
        return;
      }
    }
    d->lifted = -1;
    d->drag = P;
    d->ball = (Body){x, y, 0, 0, 10};
  }
}
static void moveBody(Scene *d, int x, int y, float dt) {
  if (d->drag < 0)
    return;
  Body *b = d->drag == P ? &d->ball : &d->pet[d->drag];
  if (d->drag < P && !d->pulled) {
    if (hypotf(x - d->downx, y - d->downy) < 5)
      return;
    d->repeatUntil = 0;
    d->pulled = 1;
    d->mood[d->drag].spin = 0;
  }
  if (d->drag == P && d->lifted < 0) {
    b->r = fminf(40, b->r + hypotf(x - b->x, y - b->y) * .055);
    for (int j = 0; j < R; j++) {
      Roof *r = d->roof + j;
      if (!r->id || abs(r->y - y) > b->r + 12)
        continue;
      for (int k = 0; k < B && k * 4 + r->x < r->end; k++)
        if (abs(k * 4 + r->x - x) < b->r) {
          b->r = fminf(40, b->r + r->h[k] * .04f);
          r->h[k] = 0;
        }
    }
  }
  b->vx = limit((x - b->x) / dt, -1500, 1500);
  b->vy = limit((y - b->y) / dt, -1400, 1400);
  b->x = x;
  b->y = y;
}
static void drop(Scene *d) {
  if (d->drag >= 0 && d->drag < P && !d->pulled && d->time - d->pressed < .55) {
    d->repeatX = d->downx;
    d->repeatY = d->downy;
    d->repeatID = d->drag;
    d->repeatUntil = d->time + .65;
    react(d, d->drag);
    if (!d->mood[d->drag].taps)
      d->repeatUntil = 0;
  }
  if (d->drag >= 0 && d->drag < P && d->pulled) {
    Mood *m = d->mood + d->drag;
    Body *b = d->pet + d->drag;
    if (b->y < d->floor - 64 && (b->x <= 32 || b->x >= d->w - 32)) {
      m->wall = 3.8;
      b->x = b->x < d->w / 2 ? 23 : d->w - 23;
      b->vx = b->vy = 0;
    } else if (b->y < d->floor - 140 || b->vy < -450)
      m->chute = 1;
  }
  if (d->drag == P && d->lifted >= 0) {
    unhand(d, d->lifted);
    d->lifted = -1;
  } else if (d->drag == P && d->ball.r >= 20)
    snowman(d, d->ball.x, d->ball.r);
  d->drag = -1;
}
static void plow(Scene *d) {
  d->truck = -100;
  d->nextSnow = d->time + 60 * cfg[INTERVAL];
  runs++;
}
static void visit(Scene *d) {
  d->solo = 0;
  d->santa = -180;
  d->nextVisit = d->time + 60 * ((int[]){1, 5, 10, 30})[cfg[FLIGHT]];
  d->ng = 0;
}
static void update(Scene *d, float dt) {
  d->time += dt;
  d->storm -= dt;for(int j=0;j<12;j++)d->manJoy[j]=fmaxf(0,d->manJoy[j]-dt);
  d->dropPose -= dt;
  d->lag = dt;
  if ((d->windTime -= dt) < 0) {
    d->windTime = rnd(1.3, 5);
    d->gust = rnd(-24, 24);
  }
  d->cursorX *= expf(-dt * 7);
  d->cursorY *= expf(-dt * 7);
  if (cfg[AUTO] && d->time >= d->nextSnow)
    plow(d);
  if (cfg[SCHEDULE] && d->time >= d->nextVisit)
    visit(d);
  if (d->truck > -400) {
    d->truck += dt * (90 + cfg[SPEED] * 4);
    if (d->truck > d->w + 120)
      d->truck = -500;
  }
  if (d->santa > -400) {
    d->santa += dt * 180;
    if (!d->solo && rnd(0, 1) < dt * 42)
      emit(d, d->santa - 48, 120 + 25 * sinf(d->time * 1.9) + rnd(-8, 8),
           rnd(-85, -25), rnd(-68, -15), 4, .54);
    if (!d->solo && d->ng < 24 && d->santa > (d->ng + .6) * d->w / 12.f &&
        d->santa < d->w) {
      d->dropPose = .48;
      d->gift[d->ng++] = (Body){d->santa - 24, 120 + 25 * sinf(d->time * 1.9),
                                rnd(-45, 25), -42, 10};
    }
    if (d->santa > d->w + 200)
      d->santa = -500;
  }
  for (int i = 0; i < d->ng; i++) {
    Body *g = d->gift + i;
    g->x += dt * g->vx;
    g->y += dt * (g->vy += dt * 340);
    if (g->y > d->floor - 9) {
      g->y = d->floor - 9;
      if (g->vy > 65) {
        g->vy *= -.39;
        g->vx *= .48;
        g->type++;
      } else {
        g->vx = g->vy = 0;
        g->type = 4;
      }
      if ((g->r -= dt) < 0)
        g->r = 0;
    }
  }
  ballStep(d, dt);
  motion(d, dt);
  for (int i = 0; i < R; i++) {
    Roof *r = d->roof + i;
    if (!r->id)
      continue;
    for (int j = 0; j < B && r->x + j * 4 < r->end; j++) {
      float *h = r->h + j;
      *h = fminf(*h, cfg[DEPTH]);
      if(cfg[MELT]&&cfg[SEASON]==0)*h=fmaxf(0,*h-dt*.02f);
      if(cfg[SEASON]!=0)*h=fmaxf(0,*h-dt*2.0f);
      if (fabsf(r->x + j * 4 - d->truck - 47) < 28)
        *h = 0;
    }
  }
  // Separate companions that settle in the same spot.
  for (int i = 0; i < P; i++)
    if (enabled(i))
      for (int j = i + 1; j < P; j++)
        if (enabled(j) && d->mood[j].wall <= 0 && d->mood[i].wall <= 0) {
          Body *a = d->pet + i, *b = d->pet + j;
          if (fabsf(a->y - b->y) > 38)
            continue;
          float dx = b->x - a->x;
          if (fabsf(dx) < 51) {
            float step = copysignf((51 - fabsf(dx)) * .52f, dx);
            if (i != d->drag)
              a->x = fmaxf(24, fminf(d->w - 24, a->x - step));
            if (j != d->drag)
              b->x = fmaxf(24, fminf(d->w - 24, b->x + step));
          }
        }
  int target = limit(d->w * (double)d->h / 2073600 * (cfg[PRESET]==2?0:120 + cfg[DENSITY] * 13) *
                         (d->storm > 0 ? 3 : 1),
                     cfg[PRESET]==2?0:80, N);
  while (d->n < target) {
    spawn(d, &d->f[d->n++], 1);
  }
  for (int i = 0; i < d->n; i++) {
    Flake *f = d->f + i;
    float old = f->y;
    float rx = f->x - d->mx, ry = f->y - d->my;
    float influence = fmaxf(0, 1 - (rx * rx + ry * ry) / 18500);
    f->x += dt * (influence * d->cursorX +
                  d->gust * f->wind * sinf(d->time * 1.3f + f->y * .002f));
    f->y += dt * influence * d->cursorY;
    f->x += dt * ((cfg[WIND] - 50) * 3 * f->wind +
                  cosf(d->time * 1.7 + f->p) * f->u);
    f->y += dt * f->v * (cfg[SEASON]==2 ? -.18f : cfg[SEASON]==1 ? .42f : .7f+(cfg[SEASON]==0)*.3f) * (d->storm > 0 ? 2 : 1);
    if(cfg[SEASON]==2 && f->y < -12){spawn(d,f,0);f->y=d->floor;}

    if (f->x < 0)
      f->x += d->w;
    if (f->x >= d->w)
      f->x -= d->w;
    float best = d->floor + .1;
    Roof *hit = NULL;
    int ix = 0;
    for (int j = 0; j < R; j++) {
      Roof *r = d->roof + j;
      if (!r->id || f->x < r->x || f->x >= r->end)
        continue;
      int k = (f->x - r->x) / 4;
      if (k >= B)
        continue;
      float y = r->y - r->h[k];
      if (old <= y && f->y >= y && y < best) {
        best = y;
        hit = r;
        ix = k;
      }
    }
    if (hit || f->y >= d->floor) {
      if (hit && cfg[SEASON]==0)
        for (int j = -3; j <= 3; j++) {
          int k = ix + j;
          if (k >= 0 && k < B)
            hit->h[k] =
                fminf(cfg[DEPTH], hit->h[k] + (.39 - .09 * abs(j)) * f->s);
        }
      if (rand() % 5 == 0)
        emit(d, f->x, f->y - 2, 0, -30, 4, .16);
      fallen++;
      if (d->n > target) {
        *f = d->f[--d->n];
        i--;
      } else
        spawn(d, f, 0);
    }
  }
}
