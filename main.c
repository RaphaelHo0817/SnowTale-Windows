#define UNICODE
#undef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include "draw.h"
#include "scene.h"
#include <commdlg.h>
#include <dwmapi.h>
#include <mmsystem.h>
#include <shellapi.h>
#include <stdio.h>
#include <windowsx.h>
#include <psapi.h>

enum {
  PAUSE = 100,
  INTERACT,
  SHAKE,
  STORM,
  CLEAR,
  BUILD,
  SANTA,
  PLAY,
  PREV,
  NEXT,
  LOCAL,
  QUIT,
  SHOW,
  HIDE,
  ABOUT,
  SLIDE = 200,
  TRACK = 300,
  PAINTJOB = 310,
  MINUTES = 320,
  LAMP = 330,
  FLY = 340,
  LOCATION = 350,
  SUBPET = 360,
  ADDPET = 370,
  RELEASE = 390,
  ADD,
  REMOVE,
  BOOT,
  SAVER,
  STOPAT, SEASON_FIRST=410, PRESET_FIRST=420, SAVE_USER=430, LOAD_USER, PERF_REPORT
};
typedef struct {
  Scene s;
  RECT bounds;
  HWND hwnd, hot;
  HDC dc;
  HBITMAP bmp;
  HGDIOBJ prev;
  void *device;
  int attempted;
  int hidden;
} Screen;
static Screen screens[16];
static int ns, paused, active, playing, muted, dragID, reset;
static HWND panel;
static HINSTANCE inst;
static NOTIFYICONDATAW tray;
static UINT taskbar;
static wchar_t dir[1024], ini[1024], custom[1024];
static const wchar_t *songs[] = {L"We Wish You a Merry Christmas",
                                 L"Jingle Bells · 铃儿响叮当",
                                 L"Deck the Halls · 装饰大厅",
                                 L"Silent Night · 平安夜",
                                 L"糖梅仙子舞曲",
                                 L"本地音乐"};
static int mins[] = {1, 3, 5, 10};
static int startup, saving, musicPos, musicLen, heldMusic;
static DWORD saverInput;
static ULONGLONG grace;
static ULONGLONG stopWhen;
static double processCpu;static unsigned long long workingMiB;
static void updateDiagnostics(ULONGLONG now){
 static ULONGLONG prevWall,prevCpu;
 FILETIME creation,exitTime,kernel,user;PROCESS_MEMORY_COUNTERS mem={sizeof mem};
 if(GetProcessMemoryInfo(GetCurrentProcess(),&mem,sizeof mem))workingMiB=mem.WorkingSetSize/1048576;
 if(GetProcessTimes(GetCurrentProcess(),&creation,&exitTime,&kernel,&user)){
 ULARGE_INTEGER k,u;k.LowPart=kernel.dwLowDateTime;k.HighPart=kernel.dwHighDateTime;u.LowPart=user.dwLowDateTime;u.HighPart=user.dwHighDateTime;
 ULONGLONG cur=k.QuadPart+u.QuadPart;if(prevWall&&now>prevWall&&cur>=prevCpu)processCpu=(cur-prevCpu)/(double)((now-prevWall)*10000)*100.0;
 prevCpu=cur;prevWall=now;}
}
static LONG WINAPI logFatal(EXCEPTION_POINTERS*e){
 wchar_t path[MAX_PATH];DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",path,MAX_PATH-32);
 if(n>0&&n<MAX_PATH-32){wcscat(path,L"\\SnowTale-crash.log");HANDLE f=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
 if(f!=INVALID_HANDLE_VALUE){SYSTEMTIME t;GetLocalTime(&t);char line[128];int len=snprintf(line,sizeof line,"%04u-%02u-%02u %02u:%02u:%02u exception=0x%08lx\r\n",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,(unsigned long)e->ExceptionRecord->ExceptionCode);DWORD w;WriteFile(f,line,len,&w,NULL);CloseHandle(f);}}
 return EXCEPTION_CONTINUE_SEARCH;}

typedef struct {
  int id, x, y, w, h;
} Hit;
static Hit hits[140];
static int nh;

#include "feedback.h"
#include "desktop.h"
static void settings(int write) {
  int maxv[COUNT] = {0,  1,   1, 1,  1,   1, 1, 1, 1,  1, 1, 100, 100, 100,
                     64, 100, 3, 10, 100, 4, 3, 1, 12, 2, 1, 3,   100, 1,
                     1,  1,   3, 3,  3,   3, 3, 3, 3,  1, 1, 2,   1, 5, 6, 1, 1, 1, 1, 1};
  for (int i = 1; i < COUNT; i++) {
    wchar_t key[16], val[20];
    swprintf(key, 16, L"v%d", i);
    if (write) {
      swprintf(val, 20, L"%d", i == SONG && cfg[i] == 5 ? 0 : cfg[i]);
      WritePrivateProfileStringW(L"Snow", key, val, ini);
    } else
      cfg[i] =
          limit(GetPrivateProfileIntW(L"Snow", key, cfg[i], ini), 0, maxv[i]);
  }
  if (!cfg[INTERVAL])
    cfg[INTERVAL] = 3;
}
static void volume() {
  wchar_t line[120];
  swprintf(line, 120, L"setaudio st volume to %d", cfg[VOL] * 10);
  mciSendStringW(line, NULL, 0, NULL);
}
static void music(int on) {
  mciSendStringW(L"close st", NULL, 0, NULL);
  playing = heldMusic = musicPos = musicLen = 0;
  muted = 0;
  if (!on)
    return;
  wchar_t line[1300], file[1100];
  swprintf(file, 1100, L"%lsmusic%d.mp3", dir, cfg[SONG]);
  swprintf(line, 1300, L"open \"%ls\" type mpegvideo alias st",
           cfg[SONG] == 5 ? custom : file);
  if (mciSendStringW(line, NULL, 0, NULL) ||
      mciSendStringW(L"play st", NULL, 0, NULL)) {
    MessageBoxW(panel, L"无法播放，请确认已完整解压音乐文件，或另选本地 MP3。",
                L"SnowTale", MB_ICONWARNING);
    return;
  }
  playing = 1;
  wchar_t len[32] = {0};
  mciSendStringW(L"status st length", len, 32, NULL);
  musicLen = _wtoi(len);
  volume();
}
static void audioTick(int quiet) {
  if (!playing)
    return;
  if (quiet != muted) {
    mciSendStringW(quiet ? L"pause st" : L"resume st", NULL, 0, NULL);
    muted = quiet;
  }
  if (!quiet) {
    wchar_t state[32] = {0};
    mciSendStringW(L"status st mode", state, 32, NULL);
    wchar_t pos[32] = {0};
    mciSendStringW(L"status st position", pos, 32, NULL);
    musicPos = _wtoi(pos);
    if (!wcscmp(state, L"stopped")) {
      cfg[SONG] = (cfg[SONG] + 1 + (cfg[SHUFFLE] ? rand() % 4 : 0)) % 5;
      music(1);
    }
  }
}
static LRESULT CALLBACK snowProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
  Screen *m = (Screen *)GetWindowLongPtrW(h, GWLP_USERDATA);
  if (msg == WM_NCCREATE) {
    m = ((CREATESTRUCTW *)lp)->lpCreateParams;
    SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)m);
  }
  if (m)
    switch (msg) {
    case WM_MOUSEACTIVATE:
      return MA_NOACTIVATE;
    case WM_LBUTTONDOWN: {
      POINT pt = {GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
      MapWindowPoints(h, m->hwnd, &pt, 1);
      if (active || h == m->hot) {
        grab(&m->s, pt.x, pt.y);
        if (h == m->hot && m->s.drag == P)
          m->s.drag = -1;
        if (m->s.drag >= 0)
          SetCapture(h);
      }
      return 0;
    }
    case WM_LBUTTONUP: {
      POINT pt = {GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
      MapWindowPoints(h, m->hwnd, &pt, 1);
      if (m->s.drag >= 0) {
        Body *b = m->s.drag == P ? &m->s.ball : &m->s.pet[m->s.drag];
        if (hypotf(b->x - pt.x, b->y - pt.y) > 2)
          moveBody(&m->s, pt.x, pt.y, .025f);
        drop(&m->s);
      }
      if (GetCapture() == h)
        ReleaseCapture();
      return 0;
    }
    case WM_CAPTURECHANGED:
      if (m->s.drag >= 0)
        drop(&m->s);
      return 0;
    case WM_RBUTTONUP:
      if (active)
        PostMessageW(panel, WM_COMMAND, INTERACT, 0);
      return 0;
    case WM_CLOSE:
      PostMessageW(panel, WM_COMMAND, QUIT, 0);
      return 0;
    }
  return DefWindowProcW(h, msg, wp, lp);
}
static BOOL CALLBACK addMonitor(HMONITOR mon, HDC dc, LPRECT rect,
                                LPARAM data) {
  MONITORINFO info = {sizeof info};
  if (!GetMonitorInfoW(mon, &info) || ns >= 16 ||
      (cfg[MAINONLY] && !(info.dwFlags & MONITORINFOF_PRIMARY)))
    return TRUE;
  Screen *m = &screens[ns];
  m->device = NULL;
  m->attempted = 0;
  m->bounds = info.rcMonitor;
  RECT a = m->bounds;
  int w = a.right - a.left, h = a.bottom - a.top;
  BITMAPINFO bi = {0};
  bi.bmiHeader =
      (BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB};
  void *p = NULL;
  m->dc = CreateCompatibleDC(NULL);
  m->bmp = CreateDIBSection(m->dc, &bi, DIB_RGB_COLORS, &p, NULL, 0);
  if (!p) {
    DeleteDC(m->dc);
    return TRUE;
  }
  m->prev = SelectObject(m->dc, m->bmp);
  init(&m->s, w, h, cfg[GROUND] ? info.rcWork.bottom - a.top : h, p);
  m->hwnd = CreateWindowExW(
      WS_EX_LAYERED | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT | WS_EX_TOPMOST |
          WS_EX_TOOLWINDOW,
      L"STLayer", L"", WS_POPUP, a.left, a.top, w, h, NULL, NULL, inst, m);
  if (!m->hwnd) {
    SelectObject(m->dc, m->prev);
    DeleteObject(m->bmp);
    DeleteDC(m->dc);
    return TRUE;
  }
  m->hot = CreateWindowExW(
      WS_EX_LAYERED | WS_EX_NOACTIVATE | WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
      L"STLayer", L"", WS_POPUP, a.left, a.top, 48, 48, NULL, NULL, inst, m);
  if (m->hot) {
    SetLayeredWindowAttributes(m->hot, 0, 1, LWA_ALPHA);
    SetWindowRgn(m->hot, CreateEllipticRgn(0, 0, 48, 48), TRUE);
  }
  m->hidden = 1;
  ns++;
  return TRUE;
}
static void cleanup() {
  for (int i = 0; i < ns; i++) {
    Screen *m = screens + i;
    if (m->hot)
      DestroyWindow(m->hot);
    gpuFree(m->device);
    m->device = NULL;
    free(m->s.bg);
    DestroyWindow(m->hwnd);
    SelectObject(m->dc, m->prev);
    DeleteObject(m->bmp);
    DeleteDC(m->dc);
  }
  ns = 0;
}
static void rebuild() {
  cleanup();
  EnumDisplayMonitors(NULL, NULL, addMonitor, 0);
  reset = 0;
  if (!ns) {
    MessageBoxW(panel, L"无法创建透明桌面图层。", L"SnowTale", MB_ICONERROR);
    PostMessageW(panel, WM_COMMAND, QUIT, 0);
  }
}
static int relevant(HWND h, RECT *r) {
  DWORD pid = 0, cloak = 0;
  GetWindowThreadProcessId(h, &pid);
  if (pid == GetCurrentProcessId() || !IsWindowVisible(h) || IsIconic(h) ||
      h == GetShellWindow() || h == GetDesktopWindow())
    return 0;
  wchar_t name[96];
  GetClassNameW(h, name, 96);
  if (!wcscmp(name, L"Progman") || !wcscmp(name, L"WorkerW") ||
      !wcsncmp(name, L"Shell_", 6))
    return 0;
  DwmGetWindowAttribute(h, DWMWA_CLOAKED, &cloak, sizeof cloak);
  if (cloak)
    return 0;
  if (FAILED(DwmGetWindowAttribute(h, DWMWA_EXTENDED_FRAME_BOUNDS, r,
                                   sizeof *r)) &&
      !GetWindowRect(h, r))
    return 0;
  return r->right - r->left > 100 && r->bottom - r->top > 60;
}
static RECT cover[128];
static int nc;
static BOOL CALLBACK scanWindow(HWND h, LPARAM data) {
  RECT a;
  if (GetWindowLongPtrW(h, GWL_EXSTYLE) & WS_EX_TOOLWINDOW || !relevant(h, &a))
    return TRUE;
  for (int i = 0; i < ns; i++) {
    Screen *m = screens + i;
    Scene *d = &m->s;
    int y = a.top - m->bounds.top;
    if (y < 8 || y >= d->floor)
      continue;
    int x = max(a.left, m->bounds.left), end = min(a.right, m->bounds.right),
        piece = 0;
    while (x < end) {
      int next = end, skip = x;
      for (int j = 0; j < nc; j++) {
        RECT b = cover[j];
        if (b.top > a.top || b.bottom <= a.top)
          continue;
        if (b.left <= x && b.right > x)
          skip = max(skip, b.right);
        else if (b.left > x)
          next = min(next, b.left);
      }
      if (skip > x) {
        x = skip;
        continue;
      }
      if (next - x > 18)
        roof(d, ((uintptr_t)h << 8) | (++piece), x - m->bounds.left,
             next - m->bounds.left, y);
      x = next;
    }
  }
  if (nc < 128)
    cover[nc++] = a;
  return nc < 128;
}
static void scan() {
  RECT a;
  int full = relevant(GetForegroundWindow(), &a);
  for (int i = 0; i < ns; i++) {
    Screen *m = screens + i;
    Scene *d = &m->s;
    RECT b = m->bounds;
    d->blocked = full && a.left <= b.left && a.right >= b.right &&
                 a.top <= b.top && a.bottom >= b.bottom;
    if (cfg[GROUND])
      roof(d, 1, 0, d->w, d->floor);
  }
  nc = 0;
  if (cfg[WIN] && !saving)
    EnumWindows(scanWindow, 0);
  for (int i = 0; i < ns; i++)
    prune(&screens[i].s);
}
static void interact(int on) {
  active = on;
  ReleaseCapture();
  for (int i = 0; i < ns; i++) {
    Screen *m = screens + i;
    drop(&m->s);
    LONG_PTR ex = GetWindowLongPtrW(m->hwnd, GWL_EXSTYLE);
    SetWindowLongPtrW(m->hwnd, GWL_EXSTYLE,
                      on ? ex & ~WS_EX_TRANSPARENT : ex | WS_EX_TRANSPARENT);
  }
  if (on)
    SetWindowPos(panel, HWND_TOPMOST, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}
static ULONGLONG transition;
static int originY, direction;
static void slidePanel(ULONGLONG now) {
  if (!direction)
    return;
  float t = fminf(1, (now - transition) / 145.f),
        offset = direction > 0 ? powf(1 - t, 3) : t * t;
  if (t >= 1 && direction < 0)
    ShowWindow(panel, SW_HIDE);
  else {
    RECT r;
    GetWindowRect(panel, &r);
    SetWindowPos(panel, NULL, r.left, originY + (int)(24 * offset), 0, 0,
                 SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOZORDER);
  }
  if (t >= 1)
    direction = 0;
}
static void tick() {
  static ULONGLONG check, display, uiDue;
  static LARGE_INTEGER last;
  ULONGLONG now = GetTickCount64();
  uiTime = now;
  slidePanel(now);
  if (stopWhen && now >= stopWhen) {
    stopWhen = 0;
    cfg[TIMEOUT] = 0;
    paused = 1;
    interact(0);
  }
  LASTINPUTINFO input = {sizeof input};
  GetLastInputInfo(&input);
  if (saving && now < grace)
    saverInput = input.dwTime;
  if (saving && (paused || input.dwTime != saverInput))
    saving = 0;
  POINT cursor = {0};
  GetCursorPos(&cursor);
  RECT pr;
  GetWindowRect(panel, &pr);
  int allow = !IsWindowVisible(panel) || !PtInRect(&pr, cursor);
  if (reset) {
    interact(0);
    rebuild();
    check = 0;
  }
  if (active && (GetAsyncKeyState(VK_ESCAPE) & 0x8000))
    interact(0);
  if (now >= check) {
    scan();
    check = now + 150;
  }
  SYSTEMTIME local;GetLocalTime(&local);
  static ULONGLONG measuredAt;static int frameCount,measuredFps;
  if(now-measuredAt>=1000){updateDiagnostics(now);measuredFps=(int)(frameCount*1000.0/(now-measuredAt));frameCount=0;measuredAt=now;}
  actualFps=measuredFps;
  int visible = 0;
  gpuLive = 0;
  showStorm = truckLive = santaLive = nextPlow = 0;
  LARGE_INTEGER q, freq;
  QueryPerformanceCounter(&q);
  QueryPerformanceFrequency(&freq);
  float dt = fminf(.066f, (q.QuadPart - last.QuadPart) / (double)freq.QuadPart);
  last = q;
  rateNow = cfg[ECO] ? 20 : (30 << cfg[FPS]);
  if ((DWORD)(now - input.dwTime) > 15000 && !saving && !active)
    rateNow = cfg[ECO] ? 15 : 30;
  for (int i = 0; i < ns; i++) {
    Screen *m = screens + i;
    Scene *d = &m->s;d->hour=local.wHour;
    if (!saving && d->bg) {
      free(d->bg);
      d->bg = NULL;
    }
    if (paused || d->blocked) {
      if (m->hot)
        ShowWindow(m->hot, SW_HIDE);
      if (d->drag >= 0) {
        d->drag = -1;
        ReleaseCapture();
      }
      d->over = 0;
      if (!m->hidden) {
        ShowWindow(m->hwnd, SW_HIDE);
        m->hidden = 1;
      }
      continue;
    }
    visible++;
    int x = cursor.x - m->bounds.left, y = cursor.y - m->bounds.top;
    if (d->drag >= 0 && dt > 0) {
      if (GetAsyncKeyState(VK_LBUTTON) & 0x8000)
        moveBody(d, x, y, dt);
      else {
        drop(d);
        if (GetCapture() == m->hwnd || GetCapture() == m->hot)
          ReleaseCapture();
      }
    }
    if (allow && !saving) {
      if (cfg[SHAKEBAR] && y >= d->floor && y < d->h && x >= 0 && x < d->w &&
          d->my < d->floor && d->my > d->floor - 65) {
        for (int k = 0; k < R; k++)
          if (d->roof[k].id == 1)
            scatter(d, d->roof + k);
      }
      sweep(d, x, y);
    } else {
      d->over = 0;
      d->held = -1;
      d->mx = -500;
    }
    float before = d->santa;
    int occasion = local.wMonth==12 && local.wDay==24 && local.wHour>=18 ? 1 :
                   local.wMonth==12 && local.wDay==25 && local.wHour==0 && local.wMinute<5 ? 2 :
                   local.wMonth==1 && local.wDay==1 && local.wHour==0 && local.wMinute<5 ? 3 : 0;
    int key=local.wYear*1000+local.wMonth*40+local.wDay+occasion*50000;
    if(occasion && cfg[PRESET]!=3 && d->holiday_key!=key){
      d->holiday_key=key;if(occasion<=2)visit(d);
      if(occasion>=2)for(int n=0;n<80;n++){float angle=n*.4f,r=rnd(50,180);emit(d,d->w*.5,d->h*.2,cosf(angle)*r,sinf(angle)*r,3+n%5,1.6f);}
    }
    update(d, dt);
    if (before < 0 && d->santa >= 0)
      chime();
    hover(m, cursor, allow);
    if (saving)
      backdrop(m);
    if (cfg[GPU] && !m->attempted) {
      m->device = gpuCreate(d->w, d->h);
      m->attempted = 1;
    }
    if (!cfg[GPU] && m->attempted) {
      gpuFree(m->device);
      m->device = NULL;
      m->attempted = 0;
    }
    d->gpu = d->bg ? NULL : m->device;
    if (d->gpu)
      gpuBegin(d->gpu, active);
    render(d, active);
    if (d->gpu && !gpuEnd(d->gpu, d->pix)) {
      gpuFree(m->device);
      d->gpu = m->device = NULL;
      render(d, active);
    }
    if (d->gpu)
      gpuLive++;
    d->gpu = NULL;
    if (d->storm > 0)
      showStorm = ceilf(d->storm);
    if (d->truck > -400)
      truckLive = 1;
    if (d->santa > -400)
      santaLive = 1;
    if (cfg[AUTO])
      nextPlow = ceilf(d->nextSnow - d->time);

    if (active && d->floor < d->h)
      memset(d->pix + d->floor * d->w, 0, (size_t)(d->h - d->floor) * d->w * 4);
    POINT pt = {m->bounds.left, m->bounds.top}, zero = {0};
    SIZE sz = {d->w, d->h};
    BLENDFUNCTION blend = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    if (!UpdateLayeredWindow(m->hwnd, NULL, &pt, &sz, m->dc, &zero, 0, &blend,
                             ULW_ALPHA)) {
      paused = 1;
      interact(0);
      ShowWindow(m->hwnd, SW_HIDE);
      m->hidden = 1;
      if (!m->s.busy) {
        m->s.busy = 1;
        MessageBoxW(panel,
                    L"桌面图层刷新失败，已暂停。请检查显示设置后再继续。",
                    L"SnowTale", MB_ICONWARNING);
      }
      break;
    }
    if(visible==1)frameCount++;
    if (m->hidden) {
      ShowWindow(m->hwnd, SW_SHOWNOACTIVATE);
      m->hidden = 0;
      if (IsWindowVisible(panel))
        SetWindowPos(panel, HWND_TOPMOST, 0, 0, 0, 0,
                     SWP_NOSIZE | SWP_NOMOVE | SWP_NOACTIVATE);
    }
  }
  if (now >= display) {
    display = now + 500;
    audioTick(!visible);
    if (IsWindowVisible(panel))
      InvalidateRect(panel, NULL, FALSE);
  }
  if (!visible && active)
    interact(0);
  if (!visible)
    rateNow = IsWindowVisible(panel) ? 15 : 5;
  if (now >= uiDue && IsWindowVisible(panel)) {
    uiDue = now + 75;
    InvalidateRect(panel, NULL, FALSE);
  }
}

#define COL(c) RGB(((c) >> 16) & 255, ((c) >> 8) & 255, (c) & 255)
static float zoom = 1;
static HFONT fonts[3];
static void rect(HDC dc, int x, int y, int w, int h, int r, U c, U edge) {
  HBRUSH b = CreateSolidBrush(COL(c));
  HPEN pen = CreatePen(PS_SOLID, 1, COL(edge));
  HGDIOBJ b0 = SelectObject(dc, b), p0 = SelectObject(dc, pen);
  RoundRect(dc, x, y, x + w, y + h, r, r);
  SelectObject(dc, b0);
  SelectObject(dc, p0);
  DeleteObject(b);
  DeleteObject(pen);
}
static void label(HDC dc, int x, int y, int w, int h, const wchar_t *txt, U c,
                  int size, int center) {
  RECT r = {x, y, x + w, y + h};
  SetTextColor(dc, COL(c));
  SelectObject(dc, fonts[size]);
  DrawTextW(dc, txt, -1, &r,
            DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX |
                (center ? DT_CENTER : DT_LEFT));
}
static void tile(HDC dc, int x, int y, int size, U *p) {
  BITMAPINFO bi = {0};
  bi.bmiHeader =
      (BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER), 64, -64, 1, 32, BI_RGB};
  SetStretchBltMode(dc, HALFTONE);
  SetBrushOrgEx(dc, 0, 0, NULL);
  StretchDIBits(dc, x, y, size, size, 0, 0, 64, 64, p, &bi, DIB_RGB_COLORS,
                SRCCOPY);
}

#include "minis.h"
#include "panel.h"
static void showPanel() {
  POINT pt;
  GetCursorPos(&pt);
  MONITORINFO mi = {sizeof mi};
  GetMonitorInfoW(MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST), &mi);
  RECT r = mi.rcWork;
  zoom = fminf(
      GetDpiForWindow(panel) / 96.f,
      fminf((r.right - r.left - 16.f) / PW, (r.bottom - r.top - 16.f) / PH));
  int w = PW * zoom, h = PH * zoom;
  originY = r.bottom - h - 8;
  transition = GetTickCount64();
  direction = 1;
  hoverID = 0;
  SetWindowPos(panel, HWND_TOPMOST, r.right - w - 8, originY + 24, w, h,
               SWP_SHOWWINDOW);
  if (!glass)
    SetWindowRgn(panel, CreateRoundRectRgn(0, 0, w + 1, h + 1, 26, 26), TRUE);
  SetForegroundWindow(panel);
  InvalidateRect(panel, NULL, FALSE);
}
static void profile(int i,int save) {
  wchar_t section[24],key[24],val[24];swprintf(section,24,L"Preset%d",i);
  if(save) WritePrivateProfileStringW(section,L"exists",L"1",ini);
  else if(!GetPrivateProfileIntW(section,L"exists",0,ini)){MessageBoxW(panel,L"还没有保存自定义场景。",L"SnowTale",MB_OK);return;}
  for(int k=1;k<COUNT;k++){if(k==SONG||k==TIMEOUT)continue;swprintf(key,24,L"v%d",k);
    if(save){swprintf(val,24,L"%d",cfg[k]);WritePrivateProfileStringW(section,key,val,ini);}
    else cfg[k]=GetPrivateProfileIntW(section,key,cfg[k],ini);
  }
}
static void preset(int k) {
  cfg[PRESET]=k;cfg[PETS]=k!=1;cfg[DENSITY]=k==1?22:k==3?12:k==6?18:42;
  cfg[DIRECT]=k!=3;cfg[CLICKFX]=k!=3;cfg[ECO]=k==6;cfg[LIGHTS]=k==0||k==5;
  cfg[WIN]=k!=4;cfg[SCHEDULE]=k==0;cfg[AUTO]=k==0;cfg[CABIN]=k==0||k==5;cfg[TREE]=k==0||k==5;
  if(k==2)cfg[BALL]=0;else cfg[BALL]=k==0;
  if(k==3){cfg[MAINONLY]=1;interact(0);if(playing){mciSendStringW(L"pause st",NULL,0,NULL);playing=0;heldMusic=1;}}
  if(k==5)cfg[NIGHT_AUTO]=1;
}
static void action(int id) {
  if (disabled(id))
    return;
  if (paused && (id == STORM || id == SANTA || id == RELEASE || id == CLEAR ||
                 id == BUILD || id == SHAKE))
    paused = 0;
  if(id>=SEASON_FIRST&&id<SEASON_FIRST+6){cfg[SEASON]=id-SEASON_FIRST;for(int j=0;j<ns;j++){screens[j].s.n=0;screens[j].s.held=-1;}}
  else if(id>=PRESET_FIRST&&id<PRESET_FIRST+7){preset(id-PRESET_FIRST);reset=1;}
  else if(id==SAVE_USER) profile(0,1);
  else if(id==LOAD_USER){profile(0,0);settings(1);settings(0);cfg[TIMEOUT]=0;reset=1;}
  else if(id==CABIN||id==WINDOW_DECOR||id==NIGHT_AUTO||id==CURSOR_SNOW||id==MELT)cfg[id]^=1;
  else if (id == FPS) {
    cfg[FPS] = (cfg[FPS] + 1) % 3;
    cfg[ECO] = 0;
  } else if (id == CLICKFX || id == LEGACY || id == GPU)
    cfg[id] ^= 1;
  else if (id == ADD || id == REMOVE) {
    cfg[FOREST] = id == ADD ? limit(cfg[FOREST] + 1, 1, 12) : 0;
    cfg[TREE] = cfg[FOREST] > 0;
  } else if (id >= LAMP && id < LAMP + 4) {
    cfg[THEME] = id - LAMP;
    cfg[LIGHTS] = 1;
  } else if (id >= LOCATION && id < LOCATION + 3)
    cfg[PLACE] = id - LOCATION;
  else if (id >= FLY && id < FLY + 4) {
    cfg[FLIGHT] = id - FLY;
    for (int j = 0; j < ns; j++)
      screens[j].s.nextVisit = screens[j].s.time + 60 * fly[cfg[FLIGHT]];
  } else if ((id >= SUBPET && id < SUBPET + 6) ||
             (id >= ADDPET && id < ADDPET + 6)) {
    int k = DOG + (id % 10);
    cfg[k] = limit(cfg[k] + (id >= ADDPET ? 1 : -1), 0, 3);
    if (id >= ADDPET)
      cfg[PETS] = 1;
  } else if (id == STOPAT) {
    cfg[TIMEOUT] = (cfg[TIMEOUT] + 1) % 4;
    stopWhen = cfg[TIMEOUT] ? GetTickCount64() +
                                  60000 * ((int[]){0, 15, 30, 60})[cfg[TIMEOUT]]
                            : 0;
  } else if (id == BOOT)
    startSetting(1);
  else if (id == SAVER) {
    LASTINPUTINFO li = {sizeof li};
    GetLastInputInfo(&li);
    saverInput = li.dwTime;
    grace = GetTickCount64() + 450;
    paused = 0;
    interact(0);
    saving = 1;
    ShowWindow(panel, SW_HIDE);
  } else if ((id >= 1 && id <= MAINONLY) || id == LIVE || id == BELL ||
             id == DIRECT || id == SHAKEBAR || id == SHUFFLE) {
    cfg[id] ^= 1;
    if (id == AUTO && cfg[AUTO])
      for (int j = 0; j < ns; j++)
        screens[j].s.nextSnow = screens[j].s.time + cfg[INTERVAL] * 60;
    if (id == TREE && cfg[TREE] && !cfg[FOREST])
      cfg[FOREST] = 1;
    if (id == BELL)
      chime();
    if (id == SCHEDULE)
      for (int j = 0; j < ns; j++)
        screens[j].s.nextVisit = screens[j].s.time + 60 * fly[cfg[FLIGHT]];
    if (id == GROUND || id == MAINONLY)
      reset = 1;

  } else if (id >= TRACK && id < TRACK + 5) {
    cfg[SONG] = id - TRACK;
    music(1);
  } else if (id >= PAINTJOB && id < PAINTJOB + 4) {
    cfg[SKIN] = id - PAINTJOB;
    if (cfg[LIVE])
      for (int j = 0; j < ns; j++)
        plow(&screens[j].s);
  } else if (id >= MINUTES && id < MINUTES + 4) {
    cfg[INTERVAL] = mins[id - MINUTES];
    for (int i = 0; i < ns; i++)
      screens[i].s.nextSnow = screens[i].s.time + cfg[INTERVAL] * 60;
  } else
    switch (id) {
    case PAUSE:
      paused = !paused;
      interact(0);
      break;
    case INTERACT:
      paused = 0;
      interact(!active);
      if (active)
        ShowWindow(panel, SW_HIDE);
      break;
    case SHOW:
      showPanel();
      break;
    case HIDE: {
      RECT a;
      GetWindowRect(panel, &a);
      originY = a.top;
      transition = GetTickCount64();
      direction = -1;
    } break;
    case QUIT:
      DestroyWindow(panel);
      return;
    case PLAY:
      if (playing) {
        mciSendStringW(L"pause st", NULL, 0, NULL);
        playing = 0;
        heldMusic = 1;
      } else if (heldMusic) {
        mciSendStringW(L"resume st", NULL, 0, NULL);
        playing = 1;
        heldMusic = muted = 0;
      } else
        music(1);
      break;
    case NEXT:
    case PREV:
      cfg[SONG] = (cfg[SONG] + (id == NEXT ? 1 : 4)) % 5;
      music(1);
      break;
    case LOCAL: {
      OPENFILENAMEW of = {sizeof of};
      wchar_t path[1024] = {0};
      of.hwndOwner = panel;
      of.lpstrFilter = L"MP3\0*.mp3\0";
      of.lpstrFile = path;
      of.nMaxFile = 1024;
      of.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
      if (GetOpenFileNameW(&of)) {
        wcscpy(custom, path);
        cfg[SONG] = 5;
        music(1);
      }
      break;
    }
    case ABOUT:
      MessageBoxW(
          panel,
          L"沿任务栏积雪左右移动光标滚雪球。直接点击伙伴，2 "
          L"秒内连点三次触发全员跳跃。开启堆雪互动后，按住左键从空白处拖动堆雪"
          L"人。拖住伙"
          L"伴快速松手可抛出。右键或 Esc "
          L"恢复穿透。\n\n左键托盘雪花显示或收起面板，右键打开快捷菜单。全屏前"
          L"台窗口所在屏幕暂停动画。\n\n基于 zeyu-snowtale/SnowTale (MIT) "
          L"的非官方 Windows 移植。原作版权 © 2026 Shi Yike 与 SnowTale Contributors。未获得原作者单独背书或官方支持。音乐 Kevin MacLeod (CC BY 4.0)，详见 LICENSE 和第三方声明。",
          L"SnowTale  /  Windows 2.0", MB_OK);
      break;
    default:
      for (int i = 0; i < ns; i++) {
        Scene *d = &screens[i].s;
        switch (id) {
        case CLEAR:
          plow(d);
          break;
        case SHAKE:
          for (int k = 0; k < R; k++)
            if (d->roof[k].id)
              scatter(d, d->roof + k);
          break;
        case RELEASE:
        case SANTA:
          visit(d);
          d->solo = id == RELEASE;
          break;
        case BUILD:
          snowman(d, rnd(90, d->w - 60), 26);
          break;
        case STORM:
          d->storm = 12;
          break;
        }
      }
    }
  uiTime = GetTickCount64();
  if (id != HIDE && id != SHOW && id != ABOUT && id != LOCAL && id != SAVER)
    feedback(id);
  if (cfg[CLICKFX] && id != BELL && id != SHOW && id != HIDE)
    PlaySoundW(MAKEINTRESOURCEW(4), inst,
               SND_RESOURCE | SND_ASYNC | SND_NODEFAULT | SND_NOSTOP);
  InvalidateRect(panel, NULL, FALSE);
}
static void menu() {
  HMENU hm = CreatePopupMenu();
#define ITEM(id, name, on)                                                     \
  AppendMenuW(hm, MF_STRING | ((on) ? MF_CHECKED : 0), id, name)
  ITEM(SHOW, L"打开设置", 0);
  HMENU modes=CreatePopupMenu();
  const wchar_t*names[]={L"圣诞狂欢",L"安静飘雪",L"桌宠模式",L"课堂模式",L"办公模式",L"晚安模式",L"省电模式"};
  for(int j=0;j<7;j++)AppendMenuW(modes,MF_STRING|(cfg[PRESET]==j?MF_CHECKED:0),PRESET_FIRST+j,names[j]);
  AppendMenuW(hm,MF_POPUP,(UINT_PTR)modes,L"场景预设");
  ITEM(PAUSE, paused ? L"继续飘雪" : L"暂停并隐藏", 0);
  ITEM(INTERACT, L"堆雪互动   Esc 退出", active);
  AppendMenuW(hm, MF_SEPARATOR, 0, NULL);
  ITEM(WIN, L"窗口积雪", cfg[WIN]);
  ITEM(GROUND, L"任务栏积雪", cfg[GROUND]);
  ITEM(DIRECT, L"直接点击伙伴", cfg[DIRECT]);
  ITEM(BALL, L"光标推雪球", cfg[BALL]);
  ITEM(PETS, L"圣诞桌宠", cfg[PETS]);
  ITEM(LIGHTS, L"顶部彩灯", cfg[LIGHTS]);
  ITEM(AUTO, L"自动铲雪", cfg[AUTO]);
  ITEM(MAINONLY, L"仅主屏", cfg[MAINONLY]);
  ITEM(GPU, L"GPU 硬件加速", cfg[GPU]);
  ITEM(CLICKFX, L"菜单按键音", cfg[CLICKFX]);
  ITEM(LEGACY, L"使用 0.2 造型", cfg[LEGACY]);
  ITEM(ECO, L"省电模式", cfg[ECO]);
  ITEM(PLAY, playing ? L"暂停音乐" : L"播放音乐", 0);
  AppendMenuW(hm, MF_SEPARATOR, 0, NULL);
  ITEM(STORM, L"暴雪 12 秒", 0);
  ITEM(CLEAR, L"立即铲雪", 0);
  ITEM(SANTA, L"圣诞老人驾临", 0);
  ITEM(BUILD, L"堆个雪人", 0);
  ITEM(QUIT, L"退出 SnowTale", 0);
  POINT pt;
  GetCursorPos(&pt);
  SetForegroundWindow(panel);
  int id = TrackPopupMenu(hm, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0,
                          panel, NULL);
  DestroyMenu(hm);
  PostMessageW(panel, WM_NULL, 0, 0);
  if (id)
    action(id);
}
static void change(int x) {
  for (int i = 0; i < nh; i++)
    if (hits[i].id == dragID) {
      int k = dragID - SLIDE;
      Hit a = hits[i];
      cfg[k] = limit(x - a.x, 0, a.w) * (k == DEPTH ? 64 : 100) / a.w;
      if (k == SPEED && cfg[LIVE])
        for (int j = 0; j < ns; j++)
          if (screens[j].s.truck < -400)
            plow(&screens[j].s);
      if (k == VOL)
        volume();
      InvalidateRect(panel, NULL, FALSE);
      break;
    }
}
static LRESULT CALLBACK panelProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
  if (taskbar && msg == taskbar) {
    Shell_NotifyIconW(NIM_ADD, &tray);
    return 0;
  }
  switch (msg) {
  case WM_PAINT: {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(h, &ps), buf = CreateCompatibleDC(dc);
    RECT a;
    GetClientRect(h, &a);
    HBITMAP bm = CreateCompatibleBitmap(dc, a.right, a.bottom);
    HGDIOBJ old = SelectObject(buf, bm);
    SetMapMode(buf, MM_ANISOTROPIC);
    SetWindowExtEx(buf, PW, PH, NULL);
    SetViewportExtEx(buf, a.right, a.bottom, NULL);
    SetBkMode(buf, TRANSPARENT);
    PatBlt(buf, 0, 0, PW, PH, BLACKNESS);
    paint(buf);
    SetMapMode(buf, MM_TEXT);
    BitBlt(dc, 0, 0, a.right, a.bottom, buf, 0, 0, SRCCOPY);
    SelectObject(buf, old);
    DeleteObject(bm);
    DeleteDC(buf);
    EndPaint(h, &ps);
    return 0;
  }
  case WM_LBUTTONDOWN: {
    direction = 0;
    int x = GET_X_LPARAM(lp) / zoom, y = GET_Y_LPARAM(lp) / zoom;
    int id = hitTest(x, y);
    if (id) {
      if (disabled(id))
        return 0;
      pressedID = hoverID = id;
      SetCapture(h);
      if (id >= SLIDE && id < TRACK) {
        dragID = id;
        change(x);
      }
      InvalidateRect(h, NULL, FALSE);
      UpdateWindow(h);
      return 0;
    }
    if (y < 65)
      SendMessageW(h, WM_NCLBUTTONDOWN, HTCAPTION, 0);
    return 0;
  }
  case WM_MOUSEMOVE: {
    int x = GET_X_LPARAM(lp) / zoom, y = GET_Y_LPARAM(lp) / zoom,
        id = hitTest(x, y);
    if (id != hoverID) {
      hoverID = id;
      hoverAt = GetTickCount64();
      InvalidateRect(h, NULL, FALSE);
    }
    TRACKMOUSEEVENT t = {sizeof t, TME_LEAVE, h, 0};
    TrackMouseEvent(&t);
    if (id)
      SetCursor(LoadCursorW(NULL, disabled(id) ? IDC_NO : IDC_HAND));
    if (dragID)
      change(x);
    return 0;
  }
  case WM_MOUSELEAVE:
    hoverID = 0;
    InvalidateRect(h, NULL, FALSE);
    return 0;
  case WM_LBUTTONUP: {
    int id = pressedID;
    int slide = dragID;
    int hit = hitTest(GET_X_LPARAM(lp) / zoom, GET_Y_LPARAM(lp) / zoom);
    pressedID = dragID = 0;
    if (GetCapture() == h)
      ReleaseCapture();
    if (slide) {
      uiTime = GetTickCount64();
      feedback(slide);
    } else if (id && hit == id)
      action(id);
    return 0;
  }
  case WM_CAPTURECHANGED:
    pressedID = dragID = 0;
    InvalidateRect(h, NULL, FALSE);
    return 0;
  case WM_DISPLAYCHANGE:
  case WM_SETTINGCHANGE:
    reset = 1;
    return 0;
  case WM_TIMER:
    if (wp == 1 || GetTickCount64() > uiTime + 110)
      tick();
    return 0;
  case WM_HOTKEY:
    if(wp==1)action(PAUSE);else if(wp==2)action(IsWindowVisible(h)?HIDE:SHOW);return 0;
  case WM_COMMAND:
    action(LOWORD(wp));
    return 0;
  case WM_APP + 4:
    if (lp == WM_LBUTTONUP)
      action(IsWindowVisible(h) ? HIDE : SHOW);
    else if (lp == WM_RBUTTONUP)
      menu();
    return 0;
  case WM_KEYDOWN:
    if (wp == VK_ESCAPE) {
      interact(0);
      action(HIDE);
    }
    return 0;
  case WM_CLOSE:
    action(HIDE);
    return 0;
  case WM_ENDSESSION:
    if (wp)
      settings(1);
    return 0;
  case WM_DESTROY:
    UnregisterHotKey(h,1);UnregisterHotKey(h,2);
    KillTimer(h, 1);
    Shell_NotifyIconW(NIM_DELETE, &tray);
    music(0);
    cleanup();
    settings(1);
    PostQuitMessage(0);
    return 0;
  }
  return DefWindowProcW(h, msg, wp, lp);
}
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE prev, PWSTR args, int cmd) {
  inst = instance;SetUnhandledExceptionFilter(logFatal);
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  HANDLE mutex = CreateMutexW(NULL, FALSE, L"Local\\SnowTale.win.x64.01");
  if (mutex && GetLastError() == ERROR_ALREADY_EXISTS) {
    PostMessageW(FindWindowW(L"STPanel", L"SnowTale"), WM_COMMAND, SHOW, 0);
    return 0;
  }
  srand(GetTickCount());
  GetModuleFileNameW(NULL, dir, 1024);
  wchar_t *p = wcsrchr(dir, L'\\');
  if (!p)
    return 1;
  p[1] = 0;
  if (!GetEnvironmentVariableW(L"LOCALAPPDATA", ini, 990))
    wcscpy(ini, L".");
  wcscat(ini, L"\\SnowTale.ini");
  settings(0);
  int compat = wcsstr(args, L"--software") != NULL;
  if (compat) {
    cfg[GPU] = 0;
    cfg[FPS] = 0;
  }
  cfg[TIMEOUT] = 0;
  startSetting(0);
  HICON icon = LoadIconW(inst, MAKEINTRESOURCEW(1));
  if (!icon)
    icon = LoadIconW(NULL, IDI_APPLICATION);
  WNDCLASSW wc = {0};
  wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
  wc.lpfnWndProc = snowProc;
  wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
  wc.hInstance = inst;
  wc.lpszClassName = L"STLayer";
  wc.hIcon = icon;
  if (!RegisterClassW(&wc))
    return 1;
  wc.hbrBackground = NULL;
  wc.lpfnWndProc = panelProc;
  wc.lpszClassName = L"STPanel";
  if (!RegisterClassW(&wc))
    return 1;
  for (int i = 0; i < 3; i++)
    fonts[i] = CreateFontW(i == 0   ? -15
                           : i == 1 ? -17
                                    : -26,
                           0, 0, 0, i ? 700 : 500, 0, 0, 0, DEFAULT_CHARSET, 0,
                           0, CLEARTYPE_QUALITY, 0, L"Microsoft YaHei UI");
  panel =
      CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST, L"STPanel", L"SnowTale",
                      WS_POPUP, 0, 0, PW, PH, NULL, NULL, inst, NULL);
  if (!panel)
    return 2;
  DWORD corners = 2, backdropStyle = 3, night = 1;
  DwmSetWindowAttribute(panel, 33, &corners, sizeof corners);
  DwmSetWindowAttribute(panel, 20, &night, sizeof night);
  if (!compat && SUCCEEDED(DwmSetWindowAttribute(panel, 38, &backdropStyle,
                                                 sizeof backdropStyle))) {
    MARGINS margins = {-1, -1, -1, -1};
    glass = SUCCEEDED(DwmExtendFrameIntoClientArea(panel, &margins));
  }
  if(!RegisterHotKey(panel,1,MOD_CONTROL|MOD_ALT|MOD_NOREPEAT,'S'))
    MessageBoxW(panel,L"暂停快捷键 Ctrl+Alt+S 已被占用，可继续使用托盘菜单。",L"SnowTale",MB_OK);
  if(!RegisterHotKey(panel,2,MOD_CONTROL|MOD_ALT|MOD_NOREPEAT,'O'))
    MessageBoxW(panel,L"设置快捷键 Ctrl+Alt+O 已被占用，可继续使用托盘菜单。",L"SnowTale",MB_OK);
  taskbar = RegisterWindowMessageW(L"TaskbarCreated");
  tray.cbSize = sizeof tray;
  tray.hWnd = panel;
  tray.uID = 1;
  tray.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
  tray.hIcon = icon;
  tray.uCallbackMessage = WM_APP + 4;
  wcscpy(tray.szTip, L"SnowTale 2.0 · 左键设置 / 右键快捷菜单");
  if (!Shell_NotifyIconW(NIM_ADD, &tray)) {
    MessageBoxW(panel, L"系统托盘不可用，请在桌面加载后再运行。", L"SnowTale",
                MB_ICONWARNING);
    return 3;
  }
  rebuild();
  if (!wcsstr(args, L"--tray"))
    showPanel();
  HANDLE timer = CreateWaitableTimerExW(NULL, NULL, 2, TIMER_ALL_ACCESS);
  MSG msg;
  if (timer) {
    SetTimer(panel, 2, 100, NULL);
    LARGE_INTEGER frequency, now;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&now);
    LONGLONG due = now.QuadPart;
    rateNow = 60;
    for (;;) {
      while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) {
          CloseHandle(timer);
          return 0;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
      }
      QueryPerformanceCounter(&now);
      if (now.QuadPart >= due) {
        tick();
        due = now.QuadPart + frequency.QuadPart / rateNow;
        QueryPerformanceCounter(&now);
      }
      LARGE_INTEGER wait;
      wait.QuadPart =
          -max(1000LL, (due - now.QuadPart) * 10000000 / frequency.QuadPart);
      if (!SetWaitableTimer(timer, &wait, 0, NULL, NULL, FALSE))
        break;
      if (MsgWaitForMultipleObjectsEx(1, &timer, INFINITE, QS_ALLINPUT,
                                      MWMO_INPUTAVAILABLE) == WAIT_FAILED)
        break;
    }
    CloseHandle(timer);
  }
  SetTimer(panel, 1, 16, NULL);
  while (GetMessageW(&msg, NULL, 0, 0) > 0) {
    TranslateMessage(&msg);
    DispatchMessageW(&msg);
  }
  return 0;
}
