// Passive cursor rolling: each swept snow column contributes its actual area.
static int enabled(int i) { return cfg[PETS] && i / 6 < cfg[DOG + i % 6]; }
static void sweep(Scene *d, int x, int y) {
  int prev = d->mx, dy = d->floor - y, dx = x - prev;
  if (d->mx >= 0 && abs(dx) < 170 && abs(y - d->my) < 170) {
    d->cursorX = limit(dx * 6, -225, 225);
    d->cursorY = limit((y - d->my) * 4, -160, 160);
  }
  if(cfg[CURSOR_SNOW] && cfg[SEASON]==0) {
    if(abs(dx)<2 && abs(y-d->my)<2) d->idle_cursor += d->lag;
    else { if(d->cursor_snow>1) for(int j=0;j<(int)d->cursor_snow*2;j++) {
      if(d->n<N){Flake*f=&d->f[d->n++];spawn(d,f,0);f->x=x+rnd(-8,8);f->y=y+rnd(-4,4);f->v=rnd(35,85);}}
      d->idle_cursor=0;d->cursor_snow=0; }
    if(d->idle_cursor>2) d->cursor_snow=fminf(7,d->cursor_snow+d->lag*.8f);
  }
  d->mx = x;
  d->my = y;
  Roof *base=NULL;
  if(cfg[BALL]&&cfg[SEASON]==0&&d->drag<0&&x>=0&&x<d->w){
    int best=1000;
    for(int j=0;j<R;j++){Roof*r=d->roof+j;
      if(!r->id||x<r->x||x>=r->end)continue;
      int delta=r->y-y;int band=d->held>=0&&d->physics[d->held].surface==r->id ? fmaxf(42,d->marble[d->held].r*2+12) : fmaxf(32,cfg[DEPTH]+5);
      if(delta>=-2&&delta<=band&&delta<best){base=r;best=delta;}
    }
  }
  int inBand=base!=NULL;
  if(!inBand || !d->over || (base&&d->sweepRoof!=base->id) || abs(dx)>d->w*.48f){
    d->held=-1;d->over=inBand;d->sweepRoof=base?base->id:0;return;
  }
  if(!dx)return;
  dy=base->y-y;
  int dir = dx > 0 ? 1 : -1;
  for (int u = prev; u != x; u += dir) {
    if (u < base->x || u >= base->end || (u-base->x)/4 >= B)
      continue;
    if (d->held < 0) {
      for (int j = 0; j < 12; j++) {
        Body *b = d->marble + j;
        if (b->r > 0 && (d->physics[j].surface==base->id || (!d->physics[j].surface && base->id==1)) && b->y + b->r >= base->y - 2 &&
            fabsf(u - b->x) < b->r + 8) {
          d->held = j;
          break;
        }
      }
      if (d->held < 0 && base->h[(u-base->x) / 4] > 1.45f && dy < base->h[(u-base->x) / 4] + 16) {
        d->held = d->nextBall++ % 12;
        d->physics[d->held] = (BallState){.surface=base->id};
        d->marble[d->held] = (Body){u, 0, 0, 0, 5};
      }
    }
    if (d->held < 0)
      continue;
    Body *b = d->marble + d->held;
    d->physics[d->held] =
        (BallState){.speed = limit(dx / fmaxf(.008, d->lag) * .36, -570, 570),.surface=base->id};
    float tx = fmaxf(base->x+b->r, fminf(base->end-b->r, u + dir)), amount = 0;
    b->vx += (tx - b->x) / b->r;
    b->x = tx;
    for (int k = limit((tx-b->r-base->x) / 4, 0, B - 1); k < B && base->x + k * 4 <= tx + b->r;
         k++) {
      amount += 4 * base->h[k];
      base->h[k] = 0;
    }
    b->r = fminf(62, sqrtf(b->r * b->r + amount * .265f));
    for (int j = 0; j < 12; j++) {
      Body *a = d->marble + j;
      if (a != b && a->r > 0 && (d->physics[j].surface==base->id || (!d->physics[j].surface && base->id==1)) && a->y + a->r >= base->y - 3 &&
          fabsf(a->x - b->x) < a->r + b->r) {
        b->r = fminf(62, hypotf(b->r, a->r));
        a->r = 0;
      }
    }
    b->x = fmaxf(b->r, fminf(d->w - b->r, b->x));
    b->y = base->y - b->r;
  }
}
static void emit(Scene *d, float x, float y, float vx, float vy, int kind,
                 float life) {
  d->fx[d->nextFX++ % 256] = (Body){x, y, vx, vy, life, kind};
}
#include "play.h"
static void react(Scene *d, int i) {
  Mood *m = d->mood + i;
  Body *b = d->pet + i;
  if (d->time - m->first > 2 || !m->taps) {
    m->first = d->time;
    m->taps = 0;
  }
  m->taps++;
  m->joy = .85;
  m->wait = 1;
  m->target = 0;
  if (m->taps == 3) {
    m->taps = 0;
    for (int j = 0; j < P; j++)
      if (enabled(j)) {
        d->pet[j].vy = -295;
        d->mood[j].joy = .85;
        emit(d, d->pet[j].x, d->pet[j].y - 16, 0, -216, 1, 1);
      }
    for (int j = 0; j < 52; j++) {
      float a = j * 2.4f, r = rnd(55, 210);
      emit(d, b->x, b->y - 86, cosf(a) * r, sinf(a) * r - 65, 3 + j % 5, 1.1);
    }
    return;
  }
  int v = m->variant++ % 3;
  if (v == 0) {
    b->vy = -268;
    m->spin = .56;
  }
  if (v == 1) {
    m->spring = -6;
    b->vy = -116;
  }
  if (v == 2) {
    b->vy = -200;
    emit(d, b->x, b->y - 9, m->dir * 244, -211, 2, 1.4);
  }
  for (int j = 0; j < 9; j++)
    emit(d, b->x, b->y - 10, rnd(-96, 96), rnd(-220, -95),
         v == 1  ? 0
         : j % 2 ? 1
                 : 4,
         .92);
}
static void motion(Scene *d, float dt) {
  for(int j=0;j<128;j++) if(d->tracks[j].r>0) d->tracks[j].r-=dt;
  for (int j = 0; j < 256; j++) {
    Body *f = d->fx + j;
    if (f->r <= 0)
      continue;
    f->r -= dt;
    f->x += dt * f->vx;
    f->y += dt * (f->vy += dt * (f->type == 2 ? 535 : 225));
    if (f->type == 2 && f->r < 1.19)
      for (int q = 0; q < P; q++)
        if (enabled(q) && hypotf(f->x - d->pet[q].x, f->y - d->pet[q].y) < 23) {
          d->mood[q].spring = -4;
          d->mood[q].joy = .55;
          f->r = 0;
          dust(d, f->x, f->y, 6);
          break;
        }
    if (f->y >= d->floor)
      f->r = 0;
  }
  for (int j = 0; j < 12; j++) {
    Body *b = d->marble + j;
    if (j != d->lifted && b->r && fabsf(b->x - d->truck - 45) < b->r + 10) {
      b->r = 0;
      if (d->held == j)
        d->held = -1;
    }
  }
  for (int i = 0; i < P; i++)
    if (enabled(i)) {
      Body *b = d->pet + i;
      Mood *m = d->mood + i;
      float t = dt, ground = d->floor - 24;
      Roof *support=NULL;
      if(m->support) for(int z=0;z<R;z++) if(d->roof[z].id==m->support) {support=&d->roof[z];break;}
      if(support) ground=support->y-24; else m->support=0;
      float old_y=b->y, old_x=b->x;
      float
            dist = hypotf(d->mx - b->x, d->my - b->y);
      m->blink -= dt;
      if (m->blink < -.12f)
        m->blink = rnd(1.6, 5);
      m->spin = fmaxf(0, m->spin - dt);
      m->joy = fmaxf(0, m->joy - dt);
      m->gaze += ((dist < 145 ? fmaxf(-1, fminf(1, (d->mx - b->x) * .035f))
                              : m->dir * .36f) -
                  m->gaze) *
                 (1 - expf(-10 * t));
      // Damped landing deformation, integrated in small steps even in eco mode.
      for (int j = 0; j < 4; j++) {
        m->spring += (-210 * m->stretch - 16 * m->spring) * t * .25f;
        m->stretch += m->spring * t * .25f;
      }
      if(cfg[SEASON]==0 && m->support==0 && b->y>=d->floor-25 && fabsf(b->vx)>15 && d->time-d->foot_at[i]>.28) {
        d->tracks[d->ntracks++%128]=(Body){b->x,d->floor-1,0,0,9,0};d->foot_at[i]=d->time;
      }
      life(d, i, dt);
      if (m->wall > 0)
        continue;
      if (i == d->drag)
        continue;
      if(m->climb){
        Roof*wall=NULL;for(int z=0;z<R;z++)if(d->roof[z].id==m->climb){wall=&d->roof[z];break;}
        if(!wall){m->climb=0;b->vy=1;}
        else if(m->climbStage==1){
          float edge=m->climbSide<0?wall->x-15:wall->end+15;float delta=edge-b->x;
          b->y=d->floor-24;b->vx=delta>0?75:-75;b->x+=b->vx*dt;
          if(fabsf(delta)<5){m->climbStage=2;b->vx=0;}continue;
        }else{
          b->vx=0;b->vy=0;b->x=m->climbSide<0?wall->x-15:wall->end+15;b->y-=55*dt;
          m->step+=dt*5;
          if(b->y<=wall->y-24){b->y=wall->y-24;b->x=m->climbSide<0?wall->x+20:wall->end-20;m->support=wall->id;m->climb=0;m->wait=1;}
          continue;
        }
      }

      if (b->y >= ground - .1 && b->vy == 0) {
        if(cfg[NIGHT_AUTO] && (d->hour>=23||d->hour<6)){m->target=0;m->rest=1;m->wait=1;}

        if(support && (b->x<=support->x+20 || b->x>=support->end-20)) {
          m->dir = b->x<=support->x+20 ? 1:-1; m->target=45*m->dir;
          if(rnd(0,1)<dt*.35) { m->support=0;b->vy=-180;b->vx=-m->dir*110; }
        }
        if(!support && rnd(0,1)<dt*.015){
          Roof*wall=NULL;float best=220;int side=0;
          for(int z=0;z<R;z++){Roof*r=&d->roof[z];float h=d->floor-r->y;
            if(r->id<=1||h<35||h>300||r->end-r->x<55)continue;
            float l=fabsf(b->x-(r->x-15)),rr=fabsf(b->x-(r->end+15));
            if(l<best){best=l;wall=r;side=-1;}if(rr<best){best=rr;wall=r;side=1;}}
          if(wall){m->climb=wall->id;m->climbSide=side;m->climbStage=1;}
        }
        if(!support && !m->climb && rnd(0,1)<dt*.08) {
          Roof *choice=NULL; float best=220;
          for(int z=0;z<R;z++){Roof*r=&d->roof[z]; float height=d->floor-r->y;
            if(r->id<=1||height<35||height>145)continue;
            float cx=fmaxf(r->x+28,fminf(r->end-28,b->x)); float dist=fabsf(cx-b->x);
            if(r->end-r->x>56 && dist<best){best=dist;choice=r;}}
          if(choice){float target=fmaxf(choice->x+28,fminf(choice->end-28,b->x));
            b->vy=-sqrtf(2*895*(d->floor-choice->y+55));
            float flight=(-b->vy+sqrtf(fmaxf(0,b->vy*b->vy-2*895*(d->floor-choice->y))))/895;
            b->vx=(target-b->x)/fmaxf(.2,flight);m->target=b->vx;}
        }
        m->wait -= dt;
        if (m->wait <= 0) {
          int walk = rnd(0, 1) > .37;
          m->dir = b->x < 82          ? 1
                   : b->x > d->w - 82 ? -1
                   : rnd(0, 1) > .5   ? 1
                                      : -1;
          m->target = walk ? m->dir * rnd(27, 69) : 0;
          m->wait = rnd(.9, 3.5);
          if (rnd(0, 1) < .28)
            m->windup = .16;
        }
        if (m->windup > 0) {
          m->windup -= dt;
          if (m->windup <= 0)
            b->vy = -rnd(135, 208);
        }
        if ((b->x < 35 && m->target < 0) ||
            (b->x > d->w - 35 && m->target > 0)) {
          m->dir *= -1;
          m->target *= -1;
        }
        float goal = dist < 76 || m->joy > .1 || m->greet > 0 ? 0 : m->target;
        b->vx += (goal - b->vx) * (1 - expf(-7 * dt));
        m->step += fabsf(b->vx) * dt * .18f;
      } else
        b->vy += dt * 895;
      if (b->y < ground - .1 && b->vy == 0)
        b->vy = 1;
      if(m->support && b->vy<0){m->support=0;support=NULL;ground=d->floor-24;}
      b->x += dt * b->vx;
      b->y += dt * b->vy;
      if(m->support && support && (b->x<support->x+8 || b->x>support->end-8)) {
        m->support=0;support=NULL;ground=d->floor-24;
      }
      if(!m->support && b->vy>0 && b->y>old_y) {
        Roof *landing=NULL;
        for(int z=0;z<R;z++){Roof*r=&d->roof[z];float top=r->y-24;
          if(r->id<=1 || b->x<r->x+12 || b->x>r->end-12)continue;
          if(old_y<=top && b->y>=top && (!landing||r->y<landing->y)) landing=r;
        }
        if(landing){m->support=landing->id;m->support_y=landing->y;support=landing;ground=landing->y-24;}
      }
      (void)old_x;
      if (b->x < 25 || b->x > d->w - 25) {
        b->x = fminf(d->w - 25, fmaxf(25, b->x));
        b->vx *= -.58f;
      }
      if (b->y < 26) {
        b->y = 26;
        b->vy = fabsf(b->vy) * .5;
      }
      if (b->y >= ground) {
        b->y = ground;
        if (b->vy > 85) {
          m->spring = -fminf(6, b->vy * .014f);
          for (int j = 0; j < 5; j++)
            emit(d, b->x, ground + 21, rnd(-70, 70), rnd(-77, -38), 0, .45);
        }
        b->vy = b->vy > 315 ? -b->vy * .36f : 0;
      }
    }
}
