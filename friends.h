// Local joints in character space. Rotate around the torso; feet track the
// ground.
static void friendDraw(Scene *d, int i) {
  Body *b = d->pet + i;
  Mood *m = d->mood + i;
  int k = i % 6;
  float phase = d->time * (2.6 + .23 * k) + i * 2.7f, breath = sinf(phase),
        joy = m->joy > 0, air = b->y < d->floor - 25 && m->support==0;
  float walk = air ? 0 : fminf(1, fabsf(b->vx) / 45),
        stride = walk * sinf(m->step);
  float sy = 1 + m->stretch + .028 * breath - (m->windup > 0 ? .13 : 0) +
             (d->drag == i ? .1 : 0),
        sx = 1 / sqrtf(sy);
  float tilt = m->spin > 0 ? 6.283185 * m->dir * (1 - m->spin / .56f)
                           : stride * .10 + .045 * sinf(phase * .6) +
                                 fmaxf(-.29, fminf(.29, b->vx * .0017));
  float C = cosf(tilt), S = sinf(tilt), x = b->x,
        y = b->y + 22 * (1 - sy) - fabsf(stride) * 2;
  float head = m->gaze * 2.5,
        ears = 3 * stride + 2 * sinf(phase * 1.4) + b->vy * .008f;
  if(cfg[SEASON]){seasonalPet(d,i,phase,stride,tilt);return;}
  if (!cfg[LEGACY]) {
    nativePet(d, i, phase, stride, tilt, sy, head);
    return;
  }
  U c = ((U[]){0xc27940, 0x233756, 0xb66a38, 0xf994ad, 0x263049, 0x18a17a})[k];
#define XX(a, z) (x + C * (a) * sx - S * (z) * sy)
#define YY(a, z) (y + S * (a) * sx + C * (z) * sy)
#define O(a, z, r, col) disk(d, XX(a, z), YY(a, z), r, col, 255)
#define J(a, z, f, g, r, col)                                                  \
  stroke(d, XX(a, z), YY(a, z), XX(f, g), YY(f, g), r, col)
  if (!air)
    disk(d, x, d->floor - 5, 8, INK, 60);
  if (k == 0 || k == 2)
    J(-10, 12, -23, 6 + 5 * sinf(phase * (joy ? 9 : 3)), 3, c);
  for (int q = -1; q <= 1; q += 2) {
    float foot = 18 - fmaxf(0, q * stride) * 5 - air * 2;
    J(q * 7, 12, q * 9 + q * stride * 6, foot, 4.7, k == 1 ? GOLD : c);
    float arm = joy ? -7 + sin(phase * 6) * 4 : air ? -6 : 10 + q * stride * 6;
    J(q * 11, 5, q * (joy || air ? 20 : 15), arm, 4.3, c);
    O(q * (joy || air ? 20 : 15), arm, 3.2, k == 5 ? WHITE : c);
  }
  O(0, 6, 15, c);
  O(0, 8, 11, WHITE);
  for (int q = -1; q <= 1; q += 2) {
    if (k == 2) {
      J(q * 11, -14, q * 19, -31 + ears * .3, 2, 0x804424);
      J(q * 16, -23, q * 24, -24 + ears * .4, 2, 0x804424);
    }
    if (k == 4 || k == 2)
      O(head + q * 15, -17, 7, c);
    if (!k)
      J(head + q * 14, -13, head + q * (20 + stride), -1 + ears, 6, c);
    if (k == 5)
      J(head + q * 14, -6, head + q * 22, -10, 4, 0xffcb98);
  }
  O(head, -5, 18, k == 4 || !k ? WHITE : k == 5 ? 0xffd19c : c);
  if (k == 1 || k == 3) {
    O(head - 6, -2, 10, WHITE);
    O(head + 6, -2, 10, WHITE);
  }
  if (!k)
    O(head - 8, -7, 8, c);
  if (k == 2)
    O(head, 0, 8, 0xffdfb6);
  for (int q = -1; q <= 1; q += 2) {
    float a = head + q * 7 + .95 * m->gaze;
    if (k == 4)
      O(a, -6, 5.6, 0x505d78);
    if (m->blink < 0 || joy) {
      J(a - 2, -5, a, -6.7, 1.15, INK);
      J(a, -6.7, a + 2, -5, 1.15, INK);
    } else {
      O(a, -6, 2.7, 0x121b34);
      O(a + .7, -7, .93, WHITE);
    }
    O(head + q * 11, -1, joy ? 3 : 2, 0xff9797);
  }
  if (joy || !k)
    O(head, 2, joy ? 3 : 2, 0xef5c6c);
  O(head, -1, k == 2 ? 4 : 2.4, k == 2 ? RED : k == 1 ? GOLD : INK);
  if (k == 3) {
    J(-9, 13, 9, 13, 7, 0xc77d43);
    for (int q = -10; q <= 10; q += 5)
      J(q, 9, q, 18, 1, 0xffcd76);
    O(head, -23, 5, RED);
    J(head, -26, head + 3, -30, 1, MINT);
  } else {
    J(-12, 8, 12, 8, 3.1, RED);
    J(7, 8, 12 - b->vx * .014, 17 + stride, 3, RED);
    O(-6, 9, 2, GOLD);
  }
  if (k == 1 || k == 5) {
    for (int j = 0; j < 13; j++)
      J(head - 13 + j * 1.6, -18 - j, head + 13, -18 - j, 1.8,
        k == 1 ? RED : 0x149673);
    J(head - 14, -18, head + 14, -18, 3, WHITE);
    O(head + 14, -28 + ears * .4, 4, WHITE);
  }
#undef O
#undef J
#undef XX
#undef YY
}
static void extras(Scene *d) {
  if (cfg[BALL])
    for (int i = 0; i < 12; i++) {
      Body *b = d->marble + i;
      if (!b->r || d->lifted == i)
        continue;
      float x = b->x, y = b->y, r = b->r;
      D(x, y, r, 0x98c6e9);
      D(x, y - r * .09, r * .90, 0xe8f7ff);
      D(x - r * .16, y - r * .25, r * .65, WHITE);
      for (int j = 0; j < 7; j++) {
        float a = b->vx + j * 2.4f, t = r * (.25 + j * .09);
        D(x + t * cosf(a), y + t * sinf(a), r * .052 + .48, 0xb5d7eb);
      }
    }
  if (cfg[PETS])
    for (int i = 0; i < P; i++)
      if (enabled(i)) {
        friendDraw(d, i);
        equipment(d, i);
      }
  for (int i = 0; i < 256; i++) {
    Body *f = d->fx + i;
    if (f->r <= 0)
      continue;
    float x = f->x, y = f->y, r = fminf(1, f->r * 4);
    if (f->type == 1) {
      for (int q = -1; q <= 1; q += 2)
        L(x + q * r * 3, y, x, y + 4 * r, 3 * r, 0xff6081);
    } else if (f->type >= 3) {
      U c = colors[f->type - 3];
      L(x - 3 * r, y, x + 3 * r, y, .85, c);
      L(x, y - 3 * r, x, y + 3 * r, .85, c);
    } else
      D(x, y, (f->type == 2 ? 7 : 2) * r, WHITE);
  }
}
static U palettes[4][5] = {{RED, GOLD, MINT, 0x86bfff, 0xff91c5},
                           {0xffac49, 0xffdf95, WHITE, 0xffbd51, 0xffdd9a},
                           {0xa4d9ff, 0x5eb2ff, WHITE, ICE, 0x8cddff},
                           {0xff4277, MINT, RED, WHITE, 0xf894c7}};
