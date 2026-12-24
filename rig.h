// Vector rig in SpriteKit coordinates. Measurements adapted from SnowTale
// makeBuddyNode / makeReindeer. Each joint is posed before rasterization.
typedef struct {
  float x, y, c, s, scale;
} Rig;
static Rig rig(float x, float y, float size, float angle) {
  return (Rig){x, y, cosf(angle) * size, sinf(angle) * size, size};
}
#define RX(u, v) (r.x + r.c * (u) + r.s * (v))
#define RY(u, v) (r.y + r.s * (u) - r.c * (v))
#define BALLAT(u, v, size, col)                                                \
  disk(d, RX(u, v), RY(u, v), r.scale *(size), col, 255)
#define BAR(a, b, e, f, w, col)                                                \
  stroke(d, RX(a, b), RY(a, b), RX(e, f), RY(e, f), r.scale *(w), col)
// The six slots become color variants of a seasonal character.
static void seasonalPet(Scene *d, int i, float phase, float stride, float angle) {
  Body *b=&d->pet[i];Mood*m=&d->mood[i];int k=i%6,season=cfg[SEASON];
  U palette[5][6]={{0xfffbf9,0xffeadf,0xf8d9d9,0xe6edff,0xfff2d5,0xf6e4fa},
   {0x79c67e,0x92d899,0x61b989,0x8bc9a2,0xaccf83,0x69bea6},
   {0xc77b42,0xa9653c,0xda9851,0xbf805a,0x9d6e4f,0xe4a960},
   {0xe53b3d,0xd22d35,0xe75631,0xcf3650,0xdd472d,0xef6543},
   {0xf3f2ff,0xdedcf8,0xfbeef2,0xe7edf9,0xfdf4df,0xeadff4}};
  U fur=palette[season-1][k],accent=((U[]){0xe88c9b,0xf0ca6e,0x81b5ca,0xad8cc9,0x66bda1,0xe5a16b})[k];
  int dir=m->dir<0?-1:1;float bob=fabsf(stride)*2,sway=sinf(phase*2);
  Rig r=rig(b->x,b->y+24-bob,1.32f,angle*.75f);
  if(season==3){ // squirrel's curled tail
    BAR(-dir*9,13,-dir*18,21,6,fur);BAR(-dir*18,21,-dir*14,31,7,fur);BALLAT(-dir*12,34,5,0xf4d6a4);
  }
  if(season!=5)for(int q=-1;q<=1;q+=2){float v=3+fmaxf(0,q*stride)*3;BAR(q*6-2,v,q*6+2,v,3,fur);}
  BAR(-3,11,3,11,10,fur);
  if(season==5){ // soft ghost hem
    for(int q=-2;q<=2;q++)BALLAT(q*4,4+q%2,3.8,fur);
    BAR(-10,16,-15,20+4*sway,3,fur);BAR(10,16,15,20-4*sway,3,fur);
  }else for(int q=-1;q<=1;q+=2)BAR(q*8,15,q*13,12+q*stride*4,3,fur);
  BALLAT(0,26,11,fur);
  if(season==1){ // rabbit
    for(int q=-1;q<=1;q+=2){BAR(q*6,32,q*8+stride,44,3.8,fur);BAR(q*6,33,q*8+stride,41,1.5,0xf2a6b7);}
    BALLAT(0,23,4,0xffffff);
  } else if(season==2){ // frog
    for(int q=-1;q<=1;q+=2){BALLAT(q*7,35,5,fur);BALLAT(q*7,35,3,WHITE);BALLAT(q*7+m->gaze,35,1.7,INK);}
    BAR(-4,16,4,16,5,0xc5e5ab);
  } else if(season==3){
    for(int q=-1;q<=1;q+=2){BALLAT(q*8,33,4,fur);BALLAT(q*8,33,2,0xf5c2a3);}
    BALLAT(0,22,5,0xf6ddb3);
  } else if(season==4){ // little lion dance costume
    for(int q=-2;q<=2;q++)BALLAT(q*5,33-fabsf(q)*1.5,4,0xffca53);
    BAR(-10,24,10,24,3,WHITE);BALLAT(0,36,3,accent);
  } else { BALLAT(0,14,6,0xffffff); }
  if(season!=2)for(int q=-1;q<=1;q+=2){
    if(m->blink<0||m->joy>0)BAR(q*4-1,27,q*4+1,27,.7,INK);
    else {BALLAT(q*4+m->gaze*.5,27,1.8,INK);BALLAT(q*4+.4,27.5,.55,WHITE);}
    BALLAT(q*7,23,1.7,0xffa7b3);
  }
  BALLAT(0,24,season==5?2.2:1.6,season==4?0xf4c84f:INK);
  if(season!=5){BAR(-6,19,6,19,1.8,accent);BALLAT(5,17,2,accent);}
}
static void nativePet(Scene *d, int i, float phase, float stride, float angle,
                      float sy, float head) {
  Mood *m = d->mood + i;
  Body *b = d->pet + i;
  int k = i % 6, dir = m->dir < 0 ? -1 : 1;
  int sit = m->rest > 0 && (k == 4 || (cfg[NIGHT_AUTO] && (d->hour>=23 || d->hour<6))),
      slide = m->rest > 0 && k == 1 && b->y >= d->floor - 25;
  float size = 1.36, hop = fabsf(stride) * 1.7, look = m->gaze;
  if (slide)
    angle += 1.23 * dir;
  if (m->wall > 0)
    angle = b->x < d->w / 2 ? 1.45 : -1.45;
  if (k == 3 && m->rest > 0)
    sy += .08 * sinf(phase * 6);
  Rig r = rig(b->x, b->y + 24 - hop, size, angle);
  r.x -= sinf(angle) * 22;
  r.y += (cosf(angle) - 1) * 22;
  if (slide)
    r.y -= 10;
  float Y = (sit ? 7 : 11) * sy,
        H = ((float[]){24, 29, 25, 27, 26, 27})[k] * sy - (sit ? 5 : 0);
  if (k == 2 && m->rest > 0)
    H += sinf(phase * 5) * 2;
  float X = ((float[]){3, 1, 3, 1, 2, .5})[k] * dir + head * .35;
  U red = 0xe02938, green = 0x299e57, gold = 0xfacc42,
    fur = ((U[]){0xfafafa, 0x24365c, 0x94572e, 0xb86e36, 0xfafdff, green})[k],
    dark = 0x202033, cream = 0xedd1a8;
  U skin = k == 5 ? 0xfcd9bd : fur,
    foot = ((U[]){0xe3ebf7, 0xfa9424, dark, fur, 0xd9e8f7, 0x5c331f})[k];
  if (b->y >= d->floor - 26)
    disk(d, b->x, d->floor - 4, 5, INK, 75);
  if (!k || k == 2 || k == 4)
    BAR(-dir * 9, Y, -dir * 14, Y + 4 + 3 * sinf(phase * (k ? 2 : 5)), 4,
        k == 2 ? cream : foot);
  for (int q = -1; q <= 1; q += 2) {
    float a = q * (6 + 3 * stride), v = 3 + fmaxf(0, q * stride) * 4;
    BAR(a - 1, v, a + 1, v, 3, foot);
  }
  float width = (k == 1 || k == 4 ? 12 : 11) / sqrtf(fmaxf(.4, sy));
  BAR(8 - width, Y, width - 8, Y, 8, fur);
  if (k == 1) {
    BALLAT(0, 16, 12, fur);
    BALLAT(dir * 2, 14, 8, WHITE);
  }
  if (k == 2)
    BAR(-2, 9, 4, 9, 4, cream);
  if (k == 3 || k == 5) {
    BALLAT(1, 13, 2, gold);
    BALLAT(1, 8, 2, k == 3 ? green : red);
  }
  for (int q = -1; q <= 1; q += 2) {
    float salute = m->joy > 0 || m->greet > 0;
    float arm = salute ? 20 + 3 * sinf(phase * 6) : Y - 2 + q * stride * 4;
    BAR(q * 8, Y + 3, q * 13, arm, 3, fur);
    BALLAT(q * 13, arm, 2.8, k == 5 ? WHITE : k == 3 ? 0xffedce : fur);
  }
  float scarf = H - 7;
  BAR(-6, scarf, 8, scarf, 2.4, k == 2 || k == 3 ? green : red);
  if (k != 3)
    BAR(-dir * 4, scarf, -dir * 5 - b->vx * .018, scarf - 6, 2,
        k == 0   ? green
        : k == 1 ? gold
                 : red);
  BALLAT(dir * 5, scarf - 2, 2, k == 3 ? red : gold);
  if (d->santa > -300 && fabsf(d->santa - b->x) < 240)
    H += 2;
  for (int q = -1; q <= 1; q += 2) {
    if (k == 0)
      BAR(X + q * 10, H + 3, X + q * (11 + stride), H - 3 + sinf(phase * 3),
          3.8, 0xedcfad);
    if (k == 4) {
      BALLAT(X + q * 8.5, H + 7.5, 4.2, fur);
      BALLAT(X + q * 8.5, H + 7.5, 2.2, foot);
    }
    if (k == 5)
      BAR(X + q * 7, H, X + q * 13, H + 2, 2.5, skin);
    if (k == 2) {
      BAR(X + q * 4, H + 6, X + q * 7, H + 17, 1.45, 0xebc76b);
      BAR(X + q * 6, H + 12, X + q * 10, H + 15, 1.3, 0xebc76b);
    }
  }
  float fx = X + dir * 2.7 + look * .8;
  BAR(X - 1.2, H, X + 1.2, H, 9.4, skin);
  if (k == 1) {
    BALLAT(X + dir * 2, H - 1, 7.1, WHITE);
    BALLAT(X - dir * 9, H + 1, 4.2, red);
  }
  if (k == 2 || k == 4)
    BAR(fx, H - 2, fx + dir * 3, H - 2, 4, k == 2 ? cream : foot);
  if (k == 3)
    BAR(X - 5, H + 7, X + 4, H + 7, 2, WHITE);
  for (int q = -1; q <= 1; q += 2) {
    float ex = fx + q * 3.4,
          ey = H + 1.5 +
               (d->santa > -300 && fabsf(d->santa - b->x) < 240 ? 1 : 0);
    if (k != 2)
      BALLAT(fx + q * 5.3, H - 2.3, 1.85, 0xff9eb2);
    if (m->blink < 0 || sit || m->joy > 0) {
      BAR(ex - 1, ey, ex, ey + .85, .7, dark);
      BAR(ex, ey + .85, ex + 1, ey, .7, dark);
    } else {
      if (k == 3)
        BALLAT(ex, ey, 2, WHITE);
      BALLAT(ex, ey, 1.48, dark);
      BALLAT(ex + .45, ey + .52, .52, WHITE);
    }
  }
  if (k == 1)
    BAR(fx + dir * 2, H - 1.6, fx + dir * 6, H - 2.2, 1.4, foot);
  else if (k == 2) {
    BALLAT(X + dir * 9.5, H - 1.2, 3, red);
    BALLAT(X + dir * 9, H - .2, .8, WHITE);
  } else if (k == 0 || k == 4)
    BALLAT(fx + dir, H - .8, 1.85, dark);
  else
    BAR(fx - 1.4, H - 2, fx + 1.4, H - 2, 1, red);
  if (k == 0 || k == 4 || k == 5) {
    float v = k == 4 ? 6 : 12;
    for (int j = 0; j <= 12; j++) {
      float a = j / 12.f, w = 7 * (1 - a * a),
            f = X - (k == 4 ? 0 : dir * 9 * a * a);
      BAR(f - w, H + 7 + a * v, f + w, H + 7 + a * v, .93,
          k == 0 ? red : green);
    }
    BAR(X - 7, H + 7, X + 7, H + 7, 2, k == 5 ? red : WHITE);
    BALLAT(X - (k == 4 ? 0 : dir * 9), H + 7 + v, 3, k == 4 ? red : WHITE);
  }
  if (sit) {
    for (int j = 0; j < 2; j++) {
      float u = X + 10 + 5 * j, v = H + 13 + j * 6 + 2 * sinf(phase);
      BAR(u, v, u + 3, v, .65, ICE);
      BAR(u + 3, v, u, v - 3, .65, ICE);
      BAR(u, v - 3, u + 3, v - 3, .65, ICE);
    }
  }
}
static void equipment(Scene *d, int i) {
  Body *b = d->pet + i;
  Mood *m = d->mood + i;
  float x = b->x, y = b->y;
  if (m->chute && b->vy > 0 && b->y < d->floor - 40) {
    float cx = x + sinf(d->time * 4) * 7, cy = y - 50;
    for (int j = -1; j <= 1; j++) {
      L(x + j * 12, y - 8, cx + j * 33, cy, .85, WHITE);
    }
    for (int j = -35; j <= 35; j++) {
      float h = sqrtf(1225 - j * j) * .74;
      L(cx + j, cy - h, cx + j, cy + 3 * cosf(j * .28), .85,
        abs(j) < 9 || abs(j) > 26 ? RED : WHITE);
    }
    D(cx, cy - 27, 3, GOLD);
  }
  if (m->carry > 0) {
    Q(x - 10, y - 52, 20, 16, RED);
    Q(x - 2, y - 52, 4, 16, GOLD);
    Q(x - 10, y - 48, 20, 3, GOLD);
    D(x - 3, y - 54, 3, GOLD);
    D(x + 3, y - 54, 3, GOLD);
  }
  if (m->cannon > .23) {
    int q = m->dir;
    L(x + q * 9, y + 5, x + q * 29, y - 5, 6, INK);
    D(x + q * 14, y + 11, 7, GOLD);
    D(x + q * 29, y - 5, 5, ICE);
  }
}
static void sleigh(Scene *d) {
  float t = d->time, x = d->santa,
        y = 120 + 25 * sinf(t * 1.9) + 5 * sinf(t * 6.98);
  float scale = .89f + .13f * sinf(3.14159f * x / d->w),
        tilt = .04f * sinf(t * 6.98) + .085 * cosf(t * 1.9);
  Rig r = rig(x, y, scale, tilt);
  float lastX = RX(10, 22), lastY = RY(10, 22);
  for (int j = 0; j < (d->solo ? 2 : 4); j++) {
    float u = ((float[]){77, 100, 150, 194})[j],
          v = ((float[]){-2, 9, 4, 15})[j];
    if (d->solo)
      u = j ? 78 : 15;
    float p = (t - ((float[]){.10, .04, .12, 0})[j]) * 18.48;
    float cx = x + u * scale, cy = y - v * scale + 4 * sinf(p) + tilt * u * .42;
    int lead = j == (d->solo ? 1 : 3);
    U coat = ((U[]){0x572e17, 0x69381c, 0x572e17, 0x7a4521})[j];
    if (!d->solo || j)
      for (int z = 0; z <= 48; z++) {
        float a = z / 48.f;
        D(lastX + (cx - lastX) * a,
          lastY + (cy - lastY) * a + (8 + sinf(t * 7)) * 4 * a * (1 - a), 1.23,
          0xe3ac45);
      }
    lastX = cx;
    lastY = cy;
    r = rig(cx, cy, scale * (.82 - .027 * j), .09 * sinf(p));
    for (int q = 0; q < 4; q++) {
      float leg = q < 2 ? -19 : 18, dx = sin(p + q * 2.4) * 14;
      BAR(leg, -7, leg + dx * .7, -21, 3, coat);
      BAR(leg + dx * .7, -21, leg + dx, -32 + fabsf(dx) * .33, 2.6, coat);
      BALLAT(leg + dx, -32 + fabsf(dx) * .33, 3, 0x3e1f0f);
    }
    BAR(-28, 4, -37, 11 + sinf(p) * 2, 4, 0xe6c28f);
    BAR(-18, 0, 14, 0, 17, coat);
    BAR(-13, -7, 15, -7, 6, 0xc28f59);
    BAR(20, 1, 34, 12, 11, coat);
    BAR(21, 10, 27, -4, 4, RED);
    BALLAT(30, -6, 3.4, GOLD);
    BALLAT(35, 11, 14, coat);
    BAR(44, 5, 55, 5, 7, 0xe6c28f);
    for (int q = -1; q <= 1; q += 2) {
      float a = 33 + q * 5;
      BAR(a, 21, a + q * 9, 39 + 2 * sin(p), 2.1, 0x482713);
      BAR(a + q * 5, 30, a + q * 13, 32, 1.8, 0x482713);
    }
    BAR(24, 23, 20, 29, 3.5, 0xe6c28f);
    BALLAT(42, 15, 2.4, INK);
    BALLAT(63, 6, lead ? 4.6 : 3, lead ? RED : INK);
    if (lead)
      disk(d, RX(63, 6), RY(63, 6), 9, RED, 58);
  }
  if (d->solo)
    return;
  r = rig(x, y, scale, tilt);
  float bow = fmaxf(0, d->dropPose) * 16, wave = sinf(t * 7.48);
  BAR(-51, -19, 34, -19, 2.5, GOLD);
  BAR(34, -19, 47, -10, 2.5, GOLD);
  for (int j = -1; j <= 1; j += 2)
    BAR(j * 25, -18, j * 25, -6, 2, GOLD);
  BALLAT(-31, 13, 22, 0x905c2e);
  for (int j = 0; j < 3; j++) {
    float a = -52 + j * 13;
    BAR(a, 13, a, 29 - j * 2, 6, colors[j]);
    BAR(a, 10, a, 35 - j * 2, 1.6, GOLD);
  }
  BALLAT(0, 19, 20, 0xe01f24);
  BAR(-12, 20, -23 - bow, 31 + 9 * wave - bow, 6, 0xe01f24);
  BALLAT(-23 - bow, 31 + 9 * wave - bow, 5, WHITE);
  BAR(11, 21, 22 - bow, 28 - bow, 5, RED);
  BALLAT(22 - bow, 28 - bow, 4, WHITE);
  float a = -bow, v = 43 - bow;
  BALLAT(a, v - 5, 16, WHITE);
  BALLAT(a + 3, v, 12, 0xffca9c);
  for (int j = -1; j <= 1; j += 2) {
    BALLAT(a + 3 + j * 5, v + 1, 1.6, INK);
    BALLAT(a + 3 + j * 7, v - 3, 2, 0xff9180);
    BALLAT(a + 2 + j * 4, v - 6, 4, WHITE);
  }
  BALLAT(a + 4, v - 3, 2.6, 0xff8473);
  BAR(a - 7, v + 11, a + 9, v + 11, 6, RED);
  BAR(a - 5, v + 14, a - 19, v + 17 + 4 * wave, 4, RED);
  BALLAT(a - 20, v + 17 + 4 * wave, 4, WHITE);
  BAR(a - 12, v + 8, a + 13, v + 8, 3, WHITE);
  BAR(-42, 1, 27, 1, 12, 0xa8141a);
  BAR(-43, 5, 29, 5, 8, RED);
  BAR(29, 4, 40, 16, 6, RED);
  BAR(-51, 13, 30, 13, 2, GOLD);
  BALLAT(40, 17, 4, GOLD);
  for (int j = -1; j <= 1; j++)
    BALLAT(j * 15, 1, 2.2, GOLD);
}
#undef BAR
#undef BALLAT
#undef RX
#undef RY
