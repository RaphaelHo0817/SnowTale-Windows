// Snowballs use Body.vx for painted rotation; linear velocity lives in
// BallState.
static void dust(Scene *d, float x, float y, int count) {
  for (int i = 0; i < count; i++)
    emit(d, x, y, rnd(-150, 150), rnd(-180, -30), 0, .64);
}
static void unhand(Scene *d, int k) {
  Body *b = &d->marble[k];
  BallState *t = &d->physics[k];
  b->x = d->ball.x;
  b->y = d->ball.y;
  *t = (BallState){.speed = d->ball.vx * .44f,
                   .fall = d->ball.vy * .4f,
                   .lift = d->floor - b->y - b->r};
  for (int i = 0; i < 12; i++) {
    Body *a = &d->marble[i];
    if (i == k || a->r < b->r || a->r < 12 || a->y < b->y ||
        fabsf(a->x - b->x) > a->r + 8 ||
        fabsf(a->y - a->r - b->r - b->y) > b->r + 26)
      continue;
    snowman(d, a->x, fminf(48, a->r));
    dust(d, a->x, a->y, 16);
    b->r = a->r = 0;
    return;
  }
}
static void ballStep(Scene *d, float dt) {
  if (!cfg[BALL])
    return;
  for (int i = 0; i < 12; i++) {
    Body *b = d->marble + i;
    BallState *t = d->physics + i;
    if (b->r <= 0 || d->lifted == i)
      continue;
    if (i == d->held) {
      t->quiet += dt;
      if (t->quiet < .065f)
        continue;
      d->held = -1;
    }
    Roof*surface=NULL;
    for(int q=0;q<R;q++)if(d->roof[q].id==t->surface){surface=&d->roof[q];break;}
    if(t->surface&&!surface)t->surface=0;
    if(surface&&(b->x<surface->x||b->x>surface->end)){t->surface=0;surface=NULL;}
    float floor = (surface?surface->y:d->floor) - b->r;
    if (b->y < floor - .01 || t->fall < 0) {
      t->fall += dt * 880;
      b->y += t->fall * dt;
      t->lift = fmaxf(t->lift, floor - b->y);
    }
    if(!surface && t->fall>0)for(int q=0;q<R;q++){
      Roof*r=d->roof+q;float top=r->y-b->r;
      if(r->id>1&&b->x>r->x&&b->x<r->end&&b->y>=top&&b->y-t->fall*dt<=top){surface=r;t->surface=r->id;floor=top;break;}}
    if (b->y >= floor) {
      b->y = floor;
      if (t->lift > 145 && t->fall > 460) {
        dust(d, b->x, b->y, 34);
        b->r = 0;
        continue;
      }
      t->fall = t->fall > 140 ? -t->fall * .34f : 0;
      t->lift = 0;
      t->speed *= expf(-dt * 3.65f);
    }
    float dx = t->speed * dt;
    b->vx += dx / b->r;
    b->x += dx;
    if (b->x < b->r || b->x > d->w - b->r) {
      b->x = fminf(d->w - b->r, fmaxf(b->r, b->x));
      t->speed *= -.62f;
    }
    if (fabsf(t->speed) < 1)
      t->speed = 0;
    if (fabsf(dx) > .05 && b->y >= floor - 1)
      for (int j = 0; j < R; j++)
        if (d->roof[j].id == (t->surface?t->surface:1)) {
          Roof *r = d->roof + j;
          float area = 0;
          for (int z = limit((b->x - b->r-r->x) / 4, 0, B - 1);
               z < B && r->x+4 * z <= b->x + b->r; z++) {
            area += 4 * r->h[z];
            r->h[z] = 0;
          }
          b->r = fminf(62, sqrtf(b->r * b->r + .265f * area));
          b->y = r->y - b->r;
          break;
        }
    for (int j = 0; j < i; j++) {
      Body *a = d->marble + j;
      if (!a->r || j == d->lifted || j == d->held)
        continue;
      float delta = b->x - a->x, gap = b->r + a->r;
      if (hypotf(delta, b->y - a->y) >= gap)
        continue;
      float vel = t->speed;
      t->speed = d->physics[j].speed * .79f;
      d->physics[j].speed = vel * .79f;
      float sep = copysignf(.51f * (gap - fabsf(delta)), delta);
      b->x += sep;
      a->x -= sep;
    }
  }
}
static void shot(Scene *d, int i, int j, int strong) {
  Body *b = d->pet + i;
  float dx = d->pet[j].x - b->x;
  float flight = fmaxf(.36, fminf(1.1, fabsf(dx) / 330));
  emit(d, b->x, b->y - 8, dx / flight, -267.5f * flight, 2, flight + .15);
  d->mood[i].cannon = strong ? .65f : .22f;
  d->mood[i].dir = dx > 0 ? 1 : -1;
}
static void life(Scene *d, int i, float dt) {
  Mood *m = d->mood + i;
  Body *b = d->pet + i;
  m->greet -= dt;
  m->cannon -= dt;
  m->carry -= dt;
  m->rest -= dt;
  m->cool -= dt;
  m->special -= dt;
  if (i == d->drag) {
    m->wall = m->chute = 0;
    return;
  }
  if (m->wall > 0) {
    m->wall -= dt;
    b->vy = b->vx = 0;
    if (m->wall <= 0) {
      b->vx = b->x < d->w * .5 ? 112 : -112;
      b->vy = -80;
      m->chute = 1;
    }
    return;
  }
  if (m->chute && b->vy > 0) {
    b->vx += dt * (38 * sinf(4 * d->time) - b->vx) * 4;
    b->vy = fminf(72, b->vy);
  }
  if (b->y < d->floor - 25)
    return;
  m->chute = 0;
  float goal = b->x, best = 440;
  for (int g = 0; g < d->ng; g++) {
    Body *p = d->gift + g;
    if (p->r <= 0 || p->y < d->floor - 16)
      continue;
    float q = fabsf(p->x - b->x);
    if (q < best) {
      best = q;
      goal = p->x;
    }
    if (q < 26) {
      p->r = 0;
      m->carry = 2.3;
      m->joy = .7;
      m->rest = 0;
      for (int a = 0; a < 15; a++)
        emit(d, p->x, p->y, rnd(-95, 95), rnd(-198, -95), 3 + a % 5, .9);
      break;
    }
  }
  if (best < 440 && m->carry <= 0) {
    m->rest = 0;
    m->dir = goal > b->x ? 1 : -1;
    m->target = 82 * m->dir;
    m->wait = .45;
  } else if (m->special <= 0) {
    m->special = rnd(5, 10);
    m->rest = rnd(1.1, 2.5);
    m->wait = m->rest + .3;
    switch (i % 6) {
    case 0:
      for (int j = 0; j < 12; j++)
        if (d->marble[j].r) {
          m->dir = d->marble[j].x > b->x ? 1 : -1;
          break;
        }
      m->target = m->dir * 104;
      break;
    case 1:
      m->target = 135 * m->dir;
      break;
    case 2:
      m->target = 115 * m->dir;
      m->windup = .15;
      break;
    case 3:
      m->spring = -5;
      m->windup = .18;
      break;
    case 4:
      m->target = 0;
      break;
    case 5:
      m->greet = 1.35;
      m->target = 0;
      break;
    }
    if (cfg[TREE] && cfg[FOREST] && rand() % 4 == 0) {
      m->dir = b->x > 55 ? -1 : 1;
      m->target = 65 * m->dir;
    }
  }
  if (m->cool < 0) {
    int nearest = -1;
    float dist = 355;
    for (int j = 0; j < P; j++)
      if (j != i && enabled(j) && d->drag != j) {
        float r = hypotf(d->pet[j].x - b->x, d->pet[j].y - b->y);
        if (r < dist) {
          nearest = j;
          dist = r;
        }
      }
    if (nearest >= 0 && dist < 59) {
      m->greet = .95;
      d->mood[nearest].greet = .95;
      m->cool = rnd(5, 9);
      m->dir = d->pet[nearest].x > b->x ? 1 : -1;
      d->mood[nearest].dir = -m->dir;
    } else if (nearest >= 0 && rnd(0, 1) < dt * .065f) {
      shot(d, i, nearest, 1);
      m->cool = 10;
      d->mood[nearest].reply = i + 1;
      d->mood[nearest].replyTime = .92;
    }
  }
  if (m->reply && (m->replyTime -= dt) <= 0) {
    if (enabled(m->reply - 1))
      shot(d, i, m->reply - 1, 0);
    m->reply = 0;
  }
  if (d->truck > -300 && b->x - d->truck > 5 && b->x - d->truck < 84 &&
      b->vy == 0)
    b->vy = -371;
  if (i % 6 == 3 && m->rest > 0 && b->vy == 0 && m->windup <= 0)
    m->windup = .13;
}
