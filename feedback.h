#pragma once
static int hoverID, pressedID, lastID, gpuLive, glass, showStorm, truckLive,
    santaLive, nextPlow, rateNow, actualFps;
static unsigned long long uiTime, glowUntil, toastUntil, hoverAt;
static wchar_t note[140];
static int hitTest(int x, int y) {
  for (int i = nh - 1; i >= 0; i--) {
    Hit a = hits[i];
    int pad = a.id >= SLIDE && a.id < TRACK ? 12 : 1;
    if (x >= a.x - pad && x < a.x + a.w + pad && y >= a.y && y < a.y + a.h)
      return a.id;
  }
  return 0;
}
static int disabled(int id) {
  return (id == STORM && showStorm > 0) || (id == CLEAR && truckLive) ||
         ((id == SANTA || id == RELEASE) && santaLive) ||
         (id == ADD && cfg[FOREST] >= 12) || (id == REMOVE && !cfg[FOREST]) ||
         (id >= SUBPET && id < SUBPET + 6 && !cfg[DOG + id - SUBPET]) ||
         (id >= ADDPET && id < ADDPET + 6 && cfg[DOG + id - ADDPET] >= 3);
}
static const wchar_t *hint(int id) {
  if (id >= SLIDE && id < TRACK)
    return L"拖动圆形滑块，效果实时更新";
  if (id >= TRACK && id < TRACK + 5)
    return L"点击播放这首音乐";
  if (id >= SUBPET && id < ADDPET + 6)
    return L"每种伙伴最多 3 位，调至 0 可隐藏";
  if (id >= LAMP && id < LAMP + 4)
    return L"更换灯串配色并亮灯";
  if (id >= PAINTJOB && id < PAINTJOB + 4)
    return L"切换涂装，可启用实时出车";
  if (id >= FLY && id < FLY + 4)
    return L"设置圣诞老人自动出现的间隔";
  if (id >= MINUTES && id < MINUTES + 4)
    return L"设置自动铲雪倒计时";
  switch (id) {
  case PAUSE:
    return L"暂停会暂时隐藏桌面动画";
  case HIDE:
    return L"收起到托盘，左键雪花可重新打开";
  case DIRECT:
    return L"关闭后点击会穿过伙伴";
  case SHAKEBAR:
    return L"光标进入任务栏时震落积雪";
  case WIN:
    return L"在普通窗口的上沿堆积雪花";
  case BALL:
    return L"光标沿积雪滑动推球，堆雪互动可提起";
  case GROUND:
    return L"任务栏上沿积雪，切换会重建场景";
  case INTERACT:
    return L"左键提起雪球，按 Esc 或右键恢复穿透";
  case AUTO:
    return L"按设置的间隔派出铲雪车";
  case SHAKE:
    return L"震落所有窗口和任务栏的积雪";
  case STORM:
    return L"短时间内增加雪量和落雪速度";
  case CLEAR:
    return L"派出铲雪车横扫积雪和雪球";
  case BUILD:
    return L"在桌面底部堆一位雪人";
  case SANTA:
    return L"召唤雪橇，伙伴会主动拆礼物";
  case SAVER:
    return L"打开木屋雪景，移动鼠标即可退出";
  case BOOT:
    return L"为当前用户设置登录时自动启动";
  case GPU:
    return L"Direct2D + D3D11，失败时回退软件绘制";
  case FPS:
    return L"切换目标帧率，省电和空闲时会降帧";
  case LEGACY:
    return L"切换原版造型与 0.2 造型";
  case CLICKFX:
    return L"独立开关菜单按键音";
  case ECO:
    return L"限制动画目标帧率，降低后台负载";
  case MAINONLY:
    return L"切换主屏或所有屏幕，会重建场景";
  case QUIT:
    return L"保存偏好并关闭 SnowTale";
  default:
    return L"点击调整此选项";
  }
}
static U mix(U a, U b, int n) {
  U c = 0;
  for (int k = 0; k < 24; k += 8)
    c |= ((((a >> k) & 255) * (100 - n) + ((b >> k) & 255) * n) / 100) << k;
  return c;
}
static void feedback(int id) {
  lastID = id;
  glowUntil = uiTime + 340;
  toastUntil = uiTime + 1550;
  const wchar_t *msg = NULL;
  switch (id) {
  case STORM:
    msg = L"暴雪已开始 · 12 秒";
    break;
  case BUILD:
    msg = L"雪人已堆好";
    break;
  case SANTA:
    msg = L"圣诞老人正在飞来";
    break;
  case RELEASE:
    msg = L"驯鹿已放飞";
    break;
  case CLEAR:
    msg = L"铲雪车已出发";
    break;
  case SHAKE:
    msg = L"积雪已摇落";
    break;
  case PAUSE:
    msg = paused ? L"动画已暂停" : L"已恢复飘雪";
    break;
  case BOOT:
    msg = startup ? L"开机自启已开启" : L"开机自启已关闭";
    break;
  case CLICKFX:
    msg = cfg[CLICKFX] ? L"按键音已开启" : L"按键音已关闭";
    break;
  case GPU:
    msg = cfg[GPU] ? L"正在检测硬件加速" : L"已选择软件绘制";
    break;
  case LEGACY:
    msg = cfg[LEGACY] ? L"已切换至 0.2 造型" : L"已切换至原版风格";
    break;
  case PLAY:
    msg = playing ? L"音乐播放中" : L"音乐已暂停";
    break;
  case ADD:
  case REMOVE:
    swprintf(note, 140, L"圣诞树 · %d 棵", cfg[FOREST]);
    return;
  case FPS:
    swprintf(note, 140, L"目标帧率 · %d FPS", 30 << cfg[FPS]);
    return;
  default:
    if (id >= SUBPET && id < ADDPET + 6) {
      int k = id % 10;
      swprintf(note, 140, L"%ls · %d 位",
               cfg[SEASON] ? ((const wchar_t*[]){L"",L"小兔",L"青蛙",L"松鼠",L"舞狮",L"幽灵"})[cfg[SEASON]] :
               ((const wchar_t *[]){L"小狗", L"企鹅", L"驯鹿", cfg[LEGACY] ? L"蛋糕" : L"姜饼人", cfg[LEGACY] ? L"熊猫" : L"北极熊", L"精灵"})[k],
               cfg[DOG + k]);
      return;
    }
    if (id > 0 && id < COUNT)
      msg = cfg[id] ? L"已开启" : L"已关闭";
    else
      msg = L"设置已更新";
  }
  swprintf(note, 140, L"%ls", msg);
}
