// A small circular hit surface follows the nearest pet. No global input hook.
static void hover(Screen *m, POINT pt, int allow) {
  if (!m->hot)
    return;
  Scene *d = &m->s;
  int best = -1;
  float dist = 64;
  if (allow && cfg[DIRECT] && !active && !saving) {
    if (d->time < d->repeatUntil && enabled(d->repeatID) &&
        hypotf(pt.x - m->bounds.left - d->repeatX,
               pt.y - m->bounds.top - d->repeatY) < 18) {
      SetWindowPos(m->hot, HWND_TOPMOST, m->bounds.left + d->repeatX - 24,
                   m->bounds.top + min(d->floor - 24, d->repeatY) - 24, 48, 48,
                   SWP_NOACTIVATE | SWP_SHOWWINDOW);
      return;
    }
    for (int i = 0; i < P; i++)
      if (enabled(i)) {
        float q = hypotf(pt.x - m->bounds.left - d->pet[i].x,
                         pt.y - m->bounds.top - d->pet[i].y);
        if (q < dist) {
          dist = q;
          best = i;
        }
      }
  }
  if(best<0 && allow && cfg[BALL]&&!active&&!saving)for(int j=0;j<12;j++){
    Body*sm=&d->man[j];if(sm->r<=0)continue;
    int x=pt.x-m->bounds.left,y=pt.y-m->bounds.top;
    if(hypotf(x-sm->x,y-(d->floor-2.5*sm->r))<sm->r*.8){
      SetWindowPos(m->hot,HWND_TOPMOST,pt.x-24,pt.y-24,48,48,SWP_NOACTIVATE|SWP_SHOWWINDOW);return;}}
  if (best < 0) {
    if (IsWindowVisible(m->hot) && d->drag < 0)
      ShowWindow(m->hot, SW_HIDE);
    return;
  }
  Body *b = d->pet + best;
  SetWindowPos(m->hot, HWND_TOPMOST, m->bounds.left + (int)b->x - 24,
               m->bounds.top + min(d->floor - 24, (int)b->y) - 24, 48, 48,
               SWP_NOACTIVATE | SWP_SHOWWINDOW);
}
static void startSetting(int toggle) {
  const wchar_t *key = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
  HKEY k;
  LONG result =
      RegOpenKeyExW(HKEY_CURRENT_USER, key, 0,
                    KEY_QUERY_VALUE | (toggle ? KEY_SET_VALUE : 0), &k);
  if (result == ERROR_SUCCESS) {
    startup = RegQueryValueExW(k, L"SnowTaleWindows", 0, NULL, NULL, NULL) ==
              ERROR_SUCCESS;
    if (toggle) {
      wchar_t path[1100];
      swprintf(path, 1100, L"\"%lsSnowTale.exe\" --tray", dir);
      result = startup ? RegDeleteValueW(k, L"SnowTaleWindows")
                       : RegSetValueExW(k, L"SnowTaleWindows", 0, REG_SZ,
                                        (BYTE *)path,
                                        (wcslen(path) + 1) * sizeof(wchar_t));
      if (!result)
        startup = !startup;
    }
    RegCloseKey(k);
  }
  if (toggle && result)
    MessageBoxW(panel, L"无法修改当前用户的登录启动项。", L"SnowTale",
                MB_ICONWARNING);
}
static void backdrop(Screen *m) {
  Scene *d = &m->s;
  if (!d->bg) {
    d->bg = malloc((size_t)d->w * d->h * 4);
    if (!d->bg)
      return;
    HBITMAP pic = LoadBitmapW(inst, MAKEINTRESOURCEW(2));
    if (!pic) {
      free(d->bg);
      d->bg = NULL;
      return;
    }
    HDC t = CreateCompatibleDC(m->dc);
    HGDIOBJ prev = SelectObject(t, pic);
    BITMAP bm;
    GetObjectW(pic, sizeof bm, &bm);
    float scale = fmaxf((float)d->w / bm.bmWidth, (float)d->h / bm.bmHeight);
    int w = bm.bmWidth * scale + .5, h = bm.bmHeight * scale + .5;
    SetStretchBltMode(m->dc, HALFTONE);
    SetBrushOrgEx(m->dc, 0, 0, NULL);
    StretchBlt(m->dc, (d->w - w) / 2, (d->h - h) / 2, w, h, t, 0, 0, bm.bmWidth,
               bm.bmHeight, SRCCOPY);
    GdiFlush();
    for (int i = 0; i < d->w * d->h; i++)
      d->bg[i] = d->pix[i] | 0xff000000;
    SelectObject(t, prev);
    DeleteDC(t);
    DeleteObject(pic);
  }
}
static void chime() {
  static ULONGLONG last;
  ULONGLONG now = GetTickCount64();
  if (cfg[BELL] && now - last > 450) {
    PlaySoundW(MAKEINTRESOURCEW(3), inst,
               SND_RESOURCE | SND_ASYNC | SND_NODEFAULT);
    last = now;
  }
}
