// Reuse the animated characters as panel miniatures.
static void mini(HDC dc, int x, int y, int size, int id, U bg) {
  static Scene miniScene;
  static U bits[64 * 64];
  Scene *d = &miniScene;
  d->pix = bits;
  d->w = d->h = 64;
  d->floor = 61;
  d->drag = -1;
  for (int j = 0; j < 4096; j++)
    bits[j] = bg | 0xff000000;
  if (id < 6) {
    d->pet[id] = (Body){32, 36, 0, 0, 23, id};
    d->mood[id].blink = 1;
    friendDraw(d, id);
  } else if (id == 6) {
    Q(28, 48, 9, 12, 0xa55131);
    for (int k = 0; k < 3; k++)
      for (int j = 0; j < 20; j++) {
        int a = j * (.74 + .18 * k);
        Q(32 - a, 8 + k * 12 + j, a * 2 + 1, 2,
          k == 0   ? 0x40dea0
          : k == 1 ? 0x159e77
                   : 0x087766);
      }
    D(32, 7, 5, GOLD);
    for (int j = 0; j < 9; j++)
      D(32 + (j + 4) * sin(j * 3.6), 17 + 4 * j, 3, colors[j % 5]);
  } else if (id == 7) {
    D(32, 42, 18, ICE);
    D(32, 19, 13, WHITE);
    D(27, 19, 2, INK);
    D(37, 19, 2, INK);
    D(32, 23, 3, GOLD);
    L(20, 30, 44, 30, 3, RED);
    cap(d, 32, 10);
  } else if (id == 8) {
    Q(6, 29, 42, 17, GOLD);
    Q(16, 13, 24, 18, GOLD);
    Q(20, 16, 16, 12, INK);
    L(47, 25, 57, 48, 4, GOLD);
    for (int j = 0; j < 2; j++) {
      D(15 + j * 24, 45, 10, INK);
      D(15 + j * 24, 45, 4, ICE);
    }
  } else if (id == 9) {
    Q(12, 23, 40, 31, WHITE);
    Q(24, 37, 14, 17, 0xb9663e);
    L(6, 27, 32, 6, 5, RED);
    L(32, 6, 58, 27, 5, RED);
  } else if (id == 10) {
    D(20, 28, 12, ICE);
    D(32, 20, 15, WHITE);
    D(46, 28, 12, ICE);
    for (int j = 0; j < 3; j++)
      D(15 + j * 16, 48 + 4 * (j % 2), 4, WHITE);
  } else {
    D(32, 33, 25, WHITE);
    D(32, 30, 20, 0xffcc9a);
    face(d, 32, 29);
    cap(d, 32, 15);
  }
  tile(dc, x, y, size, bits);
}
