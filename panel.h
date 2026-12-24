#pragma once
#include "feedback.h"
#define PW 720
#define PH 1280
#define CARD 0x2b3b64
#define EDGE 0x485b84
#define SKY 0x87eaff
#define ROSE 0xffa3b6
#define AMBER 0xffdc76
#define TEAL 0x6ee7c1
static const int fly[] = {1, 5, 10, 30};
static const wchar_t *kinds[] = {L"小狗", L"企鹅", L"驯鹿",
                                 L"蛋糕", L"熊猫", L"精灵"};
static void chip(HDC dc, int id, int x, int y, int w, int h, const wchar_t *t,
                 int on, U c) {
  hits[nh++] = (Hit){id, x, y, w, h};
  U bg = on ? (c == TEAL    ? 0x276260
               : c == ROSE  ? 0x69405a
               : c == AMBER ? 0x655644
                            : 0x31597c)
            : 0x34466f;
  int hot = hoverID == id, down = pressedID == id && hot,
      flash = lastID == id && glowUntil > uiTime;
  if (disabled(id)) {
    bg = 0x293a58;
    c = 0xa8b6cc;
  } else if (down) {
    x += 3;
    y += 2;
    w -= 6;
    h -= 3;
    bg = mix(bg, 0x090f27, 38);
  } else if (hot || flash)
    bg = mix(bg, c, flash ? 34 : 19);
  rect(dc, x, y, w, h, 18, bg,
       hot || down || flash ? WHITE
       : on                 ? c
                            : 0x52658c);
  int icon = id == WIN                   ? 9
             : id == GROUND              ? 6
             : id == AUTO || id == CLEAR ? 8
             : id == BALL || id == BUILD ? 7
             : id == STORM               ? 10
             : id == SANTA               ? 11
             : id == RELEASE             ? 2
                                         : -1;
  if (icon >= 0) {
    mini(dc, x + 7, y + (h - 23) / 2, 23, icon, bg);
    label(dc, x + 27, y, w - 29, h,
          id == RELEASE ? L"放飞"
          : id == SANTA ? t
                        : t + 3,
          on ? c : 0xe0e9ff, 0, 1);
  } else
    label(dc, x, y, w, h, t, on ? c : 0xe0e9ff, 0, 1);
}
static void toggle(HDC dc, int id, int x, int y, U c) {
  int on = cfg[id];
  hits[nh++] = (Hit){id, x, y, 54, 29};
  if (pressedID == id)
    y += 2;
  rect(dc, x, y, 54, 29, 29, on ? c : 0x53678b,
       hoverID == id ? WHITE
       : on          ? c
                     : 0x53678b);
  rect(dc, x + (on ? 27 : 2), y + 2, 25, 25, 25, WHITE, WHITE);
  label(dc, x + (on ? 27 : 2), y + 1, 25, 25, L"＊", 0x346a88, 0, 1);
}
static void rangeBar(HDC dc, int id, int x, int y, int w, const wchar_t *name,
                     U c, const wchar_t *lo, const wchar_t *hi) {
  wchar_t t[42];
  int val = cfg[id], v = id == DEPTH ? 64 : 100, z = w * val / v;
  if (id == WIND)
    swprintf(t, 42, L"%ls %d",
             val == 50  ? L"无风"
             : val < 50 ? L"左风"
                        : L"右风",
             abs(val - 50) * 2);
  else if (id == SPEED)
    swprintf(t, 42, L"%.1fx", (90 + val * 4) / 250.);
  else if (id == DEPTH)
    swprintf(t, 42, L"%d px", val);
  else if (id == FLASH)
    swprintf(t, 42, L"%ls",
             val < 32   ? L"慢呼吸"
             : val < 67 ? L"闪烁"
                        : L"派对");
  else if (id == DENSITY)
    swprintf(t, 42, L"%ls",
             val < 24   ? L"微雪"
             : val < 53 ? L"中雪"
             : val < 80 ? L"大雪"
                        : L"暴雪");
  else if (id == SCALE)
    swprintf(t, 42, L"%ls", val < 30 ? L"细雪" : val < 75 ? L"蓬松" : L"鹅毛");
  else
    swprintf(t, 42, L"%d%%", val);
  label(dc, x, y, w - 90, 22, name, WHITE, 1, 0);
  rect(dc, x + w - 74, y, 74, 22, 12, 0x3d5379, 0x3d5379);
  label(dc, x + w - 74, y, 74, 22, t, c, 0, 1);
  rect(dc, x, y + 32, w, 12, 12, 0x475b80, 0x5b7194);
  for (int j = 0; j < z; j += 4) {
    U shade = mix(c, WHITE, 34 * j / w);
    rect(dc, x + j, y + 32, z - j < 4 ? z - j : 5, 12, 2, shade, shade);
  }
  if (hoverID == id + SLIDE)
    rect(dc, x + z - 16, y + 22, 32, 32, 32, c, c);
  rect(dc, x + z - 13, y + 25, 26, 26, 26, WHITE, WHITE);
  label(dc, x + z - 12, y + 24, 24, 26, id == VOL ? L"♪" : L"＊", 0x344775, 0,
        1);
  if (lo) {
    label(dc, x, y + 51, 100, 20, lo, 0xb6c7e4, 0, 0);
    label(dc, x + w - 48, y + 51, 48, 20, hi, 0xb6c7e4, 0, 1);
  }
  hits[nh++] = (Hit){SLIDE + id, x, y + 23, w, 28};
}
static void paint(HDC dc) {
  nh = 0;
  wchar_t t[160];
  int total = 0;
  for (int i = 0; i < 6; i++)
    total += cfg[DOG + i];
  rect(dc, 0, 0, PW, PH, 28, glass ? 0 : 0x202f55, EDGE);
  for (int i = 0; i < 24; i++) {
    int x = i * 30 + 13, y = 7 + (i % 3) * 3;
    rect(dc, x - 10, y - 5, 22, 22, 22, 0x40527a, 0x40527a);
    U bulb = mix(colors[i % 5], WHITE, 22 + 21 * sin(uiTime * .003 + i));
    rect(dc, x - 4, y, 11, 11, 11, bulb, bulb);
  }
  rect(dc, 13, 34, 694, 60, 26, 0x354671, 0xa29873);
  mini(dc, 23, 43, 25, 6, 0x354671);
  label(dc, 50, 36, 127, 34, L"SnowTale", WHITE, 2, 0);
  swprintf(t, 160, L"● 实际约 %d 帧", actualFps);
  label(dc, 30, 68, 147, 21, paused ? L"● 已暂停" : t, TEAL, 0, 0);
  unsigned long long amounts[] = {fallen, men, runs};
  const wchar_t *counts[] = {L"雪花", L"雪人", L"铲雪"};
  for (int i = 0; i < 3; i++) {
    swprintf(t, 160, L"%ls %llu", counts[i], amounts[i]);
    chip(dc,
         i == 0   ? STORM
         : i == 1 ? BUILD
                  : CLEAR,
         177 + 121 * i, 49, 113, 30, t, 0, ICE);
  }
  if (uiTime < toastUntil || (hoverID && uiTime > hoverAt + 360)) {
    rect(dc, 176, 45, 363, 38, 16, 0x1d3556, SKY);
    label(dc, 180, 46, 355, 36, uiTime < toastUntil ? note : hint(hoverID),
          WHITE, 0, 1);
  }
  rect(dc, 568, 46, 79, 36, 36,
       pressedID == PAUSE ? 0xbc4155
       : hoverID == PAUSE ? 0xff7a8c
                          : 0xe65a70,
       0xff9b9b);
  label(dc, 568, 46, 79, 36, paused ? L"▶ 继续" : L"Ⅱ 暂停", WHITE, 1, 1);
  hits[nh++] = (Hit){PAUSE, 568, 46, 79, 36};
  chip(dc, HIDE, 656, 46, 36, 36, L"×", 0, ICE);
  int quick[] = {WIN, GROUND, AUTO, BALL, SHAKE, STORM, CLEAR, BUILD};
  const wchar_t *names[] = {L"▣  窗口积雪", L"▲  任务栏积雪", L"◆  自动铲雪",
                            L"●  雪球雪人", L"≈  摇落积雪",   L"※  暴雪爆发",
                            L"◆  立即铲雪", L"●  堆个雪人"};
  U accent[] = {SKY, ROSE, AMBER, TEAL};
  for (int i = 0; i < 8; i++) {
    int a = quick[i];
    swprintf(t, 160, L"%ls%ls", names[i],
             i >= 4   ? L""
             : cfg[a] ? L"  ●"
                      : L"  ○");
    if (a == STORM && showStorm)
      swprintf(t, 160, L"※  暴雪中 %ds", showStorm);
    if (a == CLEAR && truckLive)
      wcscpy(t, L"◆  正在铲雪");
    if (a == AUTO && cfg[AUTO] && nextPlow > 0)
      swprintf(t, 160, L"◆  自动 %02d:%02d", nextPlow / 60, nextPlow % 60);
    chip(dc, a, 13 + i % 4 * 177, 105 + i / 4 * 50, 163, 41, t,
         i >= 4 || cfg[a], accent[i % 4]);
  }
  rect(dc, 13, 205, 335, 525, 28, CARD, EDGE);
  rect(dc, 359, 205, 348, 349, 28, CARD, EDGE);
  rect(dc, 359, 565, 348, 216, 28, CARD, EDGE);
  rect(dc, 359, 792, 348, 261, 28, CARD, EDGE);
  rect(dc, 13, 741, 335, 312, 28, CARD, EDGE);
  label(dc, 27, 218, 164, 28, L"♫  圣诞八音盒", AMBER, 1, 0);
  chip(dc, ABOUT, 200, 217, 55, 28, L"鸣谢", 0, ICE);
  chip(dc, LOCAL, 263, 217, 70, 28, L"+ 本地", 1, TEAL);
  label(dc, 27, 257, 307, 27, songs[cfg[SONG]], WHITE, 1, 0);
  label(dc, 27, 285, 306, 20,
        cfg[SONG] == 5 ? L"本地 MP3" : L"Kevin MacLeod  ·  CC BY 4.0", ICE, 0,
        0);
  // Music box motif and playback progress.
  for (int i = 0; i < 31; i++) {
    int a = playing && !muted
                ? 6 + (int)(35 * fabs(sin(i * .34 + musicPos * .004) *
                                      cos(i * .67 - musicPos * .002)))
                : 4;
    rect(dc, 43 + i * 9, 345 - a / 2, 4, a, 4, i % 4 ? 0x6695bc : AMBER,
         0x6695bc);
  }
  chip(dc, LEGACY, 26, 370, 92, 27, cfg[LEGACY] ? L"0.2 造型" : L"原版造型", 1,
       TEAL);
  chip(dc, CLICKFX, 123, 370, 84, 27, L"按键音", cfg[CLICKFX], AMBER);
  chip(dc, GPU, 212, 370, 62, 27,
       gpuLive    ? L"GPU"
       : cfg[GPU] ? L"回退"
                  : L"CPU",
       gpuLive, SKY);
  swprintf(t, 160, L"%d 帧", 30 << cfg[FPS]);
  chip(dc, FPS, 279, 370, 56, 27, t, 1, SKY);
  rect(dc, 33, 408, 293, 5, 5, EDGE, EDGE);
  if (musicLen > 0)
    rect(dc, 33, 408, limit(293. * musicPos / musicLen, 1, 293), 5, 5, AMBER,
         AMBER);
  for (int i = 0; i < 5; i++) {
    swprintf(t, 160, L"%d. %ls", i + 1, songs[i]);
    chip(dc, TRACK + i, 26, 430 + 34 * i, 309, 30, t, cfg[SONG] == i, TEAL);
  }
  chip(dc, PREV, 46, 612, 64, 34, L"◀◀", 0, ICE);
  chip(dc, PLAY, 120, 607, 78, 44, playing ? L"Ⅱ 暂停" : L"▶ 播放", 1, AMBER);
  chip(dc, NEXT, 208, 612, 63, 34, L"▶▶", 0, ICE);
  chip(dc, SHUFFLE, 279, 612, 54, 34, L"随机", cfg[SHUFFLE], SKY);
  rangeBar(dc, VOL, 37, 664, 289, L"音量", AMBER, NULL, NULL);
  label(dc, 403, 216, 170, 26, L"天气微调", AMBER, 1, 0);
  mini(dc, 374, 216, 25, 10, CARD);
  rangeBar(dc, DENSITY, 380, 249, 305, L"下雪强度", SKY, L"微雪", L"暴雪");
  rangeBar(dc, SCALE, 380, 323, 305, L"雪花大小", 0xc0afff, L"细雪", L"鹅毛");
  rangeBar(dc, WIND, 380, 397, 305, L"风力风向", TEAL, L"← 左风", L"右风 →");
  rangeBar(dc, DEPTH, 380, 471, 305, L"积雪厚度", ICE, L"薄霜", L"深雪");
  label(dc, 400, 577, 154, 26, L"铲雪车涂装与速度", AMBER, 1, 0);
  mini(dc, 371, 577, 24, 8, CARD);
  chip(dc, LIVE, 555, 576, 138, 28, L"调配实时出车", cfg[LIVE], TEAL);
  const wchar_t *skins[] = {L"经典黄", L"圣诞红", L"姜饼糖", L"冰晶雪"};
  const wchar_t *themes[] = {L"经典", L"暖光", L"冰晶", L"糖果"};
  for (int i = 0; i < 4; i++) {
    int x = 373 + i * 82;
    U c = ((U[]){GOLD, RED, 0xc27f4c, ICE})[i];
    chip(dc, PAINTJOB + i, x, 613, 74, 37, skins[i], cfg[SKIN] == i, AMBER);
    rect(dc, x + 30, 610, 13, 7, 6, c, c);
    chip(dc, LAMP + i, x, 844, 74, 40, themes[i], cfg[THEME] == i, SKY);
    for (int j = 0; j < 4; j++) {
      U color = palettes[i][j];
      rect(dc, x + 16 + j * 12, 842, 8, 8, 8, color, color);
    }
    swprintf(t, 160, L"%d 分", mins[i]);
    chip(dc, MINUTES + i, 447 + 62 * i, 738, 56, 29, t,
         mins[i] == cfg[INTERVAL], AMBER);
    swprintf(t, 160, L"%d 分", fly[i]);
    chip(dc, FLY + i, 96 + i * 61, 824, 56, 27, t, cfg[FLIGHT] == i, SKY);
  }
  rangeBar(dc, SPEED, 380, 659, 305, L"推车速度", ROSE, L"悠闲", L"疾风");
  label(dc, 372, 738, 77, 29, L"自动间隔", ICE, 0, 0);
  label(dc, 53, 750, 139, 28, L"圣诞伙伴与装饰", AMBER, 1, 0);
  mini(dc, 26, 752, 24, 11, CARD);
  chip(dc, SCHEDULE, 195, 750, 140, 27, L"定时附带圣诞老人", cfg[SCHEDULE],
       ROSE);
  chip(dc, SANTA, 26, 787, 129, 29, santaLive ? L"飞行中…" : L"圣诞老人驾临", 1,
       ROSE);
  chip(dc, RELEASE, 162, 787, 88, 29, L"放飞驯鹿", 0, ICE);
  chip(dc, BELL, 256, 787, 78, 29, L"♫ 铃声", cfg[BELL], AMBER);
  label(dc, 26, 824, 70, 27, L"飞过间隔", ICE, 0, 0);
  label(dc, 55, 861, 78, 27, L"圣诞树", WHITE, 1, 0);
  mini(dc, 26, 861, 26, 6, CARD);
  chip(dc, ADD, 136, 861, 68, 28, L"+ 加树", 1, TEAL);
  chip(dc, REMOVE, 211, 861, 58, 28, L"清除", 1, ROSE);
  toggle(dc, TREE, 281, 861, TEAL);
  label(dc, 26, 899, 76, 27, L"摆放位置", ICE, 0, 0);
  for (int i = 0; i < 3; i++)
    chip(dc, LOCATION + i, 98 + i * 80, 899, 76, 27,
         ((const wchar_t *[]){L"任务栏", L"底部", L"全部"})[i], cfg[PLACE] == i,
         TEAL);
  swprintf(t, 160, L"圣诞伙伴团  (%d 位)", total);
  label(dc, 26, 935, 248, 23, t, WHITE, 1, 0);
  toggle(dc, PETS, 281, 935, AMBER);
  label(dc, 26, 958, 300, 20, L"点击有惊喜 · 拖动抛甩 · 连点三次放礼花", ICE, 0,
        0);
  for (int i = 0; i < 6; i++) {
    int x = 26 + i % 3 * 105, y = 982 + i / 3 * 32;
    swprintf(t, 160, L"%ls %d", cfg[SEASON]?((const wchar_t*[]){L"",L"小兔",L"青蛙",L"松鼠",L"舞狮",L"幽灵"})[cfg[SEASON]]:kinds[i], cfg[DOG + i]);
    rect(dc, x, y, 99, 28, 13, 0x394a71, cfg[DOG + i] ? 0xae996c : EDGE);
    label(dc, x, y, 23, 28, L"−",
          disabled(SUBPET + i)    ? EDGE
          : hoverID == SUBPET + i ? SKY
                                  : WHITE,
          1, 1);
    mini(dc, x + 24, y + 2, 24, i, 0x394a71);
    label(dc, x + 49, y, 20, 28, t + 3, WHITE, 0, 1);
    label(dc, x + 76, y, 23, 28, L"+",
          disabled(ADDPET + i)    ? EDGE
          : hoverID == ADDPET + i ? SKY
                                  : AMBER,
          1, 1);
    hits[nh++] = (Hit){SUBPET + i, x, y, 25, 28};
    hits[nh++] = (Hit){ADDPET + i, x + 74, y, 25, 28};
  }
  label(dc, 374, 802, 160, 30, L"★  顶部彩灯", AMBER, 1, 0);
  toggle(dc, LIGHTS, 635, 802, SKY);
  rangeBar(dc, FLASH, 380, 894, 305, L"闪烁频率", 0xffb575, L"慢呼吸", L"派对");
  label(dc, 374, 969, 230, 27, L"直接点击伙伴", WHITE, 1, 0);
  toggle(dc, DIRECT, 635, 968, SKY);
  label(dc, 374, 999, 229, 26, L"任务栏触碰震落积雪", WHITE, 1, 0);
  toggle(dc, SHAKEBAR, 635, 1000, TEAL);
  label(dc, 374, 1025, 320, 21, L"沿雪面横扫滚雪球，移入任务栏可震雪", ICE, 0,
        0);
  chip(dc, ECO, 13, 1064, 94, 33, L"省电模式", cfg[ECO], TEAL);
  chip(dc, BOOT, 113, 1064, 94, 33, L"开机自启", startup, TEAL);
  chip(dc, SAVER, 213, 1064, 99, 33, L"圣诞屏保", 0, ICE);
  chip(dc, STOPAT, 318, 1064, 96, 33,
       ((const wchar_t *[]){L"定时 · 关", L"15 分暂停", L"30 分暂停",
                            L"60 分暂停"})[cfg[TIMEOUT]],
       cfg[TIMEOUT], ROSE);
  chip(dc, MAINONLY, 420, 1064, 108, 33,
       cfg[MAINONLY] ? L"仅主屏" : L"所有屏幕", 1, SKY);
  chip(dc, INTERACT, 534, 1064, 90, 33, active ? L"结束互动" : L"堆雪互动",
       active, TEAL);
  for (int j = 0; j < 16; j++) {
    int x = 18 + (j * 109) % 678,
        y = 35 + (int)fmod(j * 91 + uiTime * .017, 1009);
    rect(dc, x, y, 3, 3, 3, 0x839abd, 0x839abd);
  }
  chip(dc, QUIT, 630, 1064, 77, 33, L"退出", 0, ICE);
  rect(dc,13,1104,694,164,24,CARD,EDGE);
  label(dc,27,1110,300,25,L"四季与场景",AMBER,1,0);
  const wchar_t *seasonNames[]={L"冬雪",L"春花",L"夏夜",L"秋叶",L"春节",L"万圣节"};
  for(int j=0;j<6;j++) chip(dc,SEASON_FIRST+j,25+j*112,1138,104,28,seasonNames[j],cfg[SEASON]==j,SKY);
  const wchar_t *presetNames[]={L"狂欢",L"静雪",L"桌宠",L"课堂",L"办公",L"晚安",L"省电"};
  for(int j=0;j<7;j++) chip(dc,PRESET_FIRST+j,25+j*95,1172,90,28,presetNames[j],cfg[PRESET]==j,TEAL);
  chip(dc,CABIN,25,1207,78,26,L"小木屋",cfg[CABIN],TEAL);
  chip(dc,WINDOW_DECOR,109,1207,78,26,L"窗饰",cfg[WINDOW_DECOR],TEAL);
  chip(dc,NIGHT_AUTO,193,1207,78,26,L"昼夜",cfg[NIGHT_AUTO],TEAL);
  chip(dc,CURSOR_SNOW,277,1207,78,26,L"光标积雪",cfg[CURSOR_SNOW],TEAL);
  chip(dc,MELT,361,1207,78,26,L"雪融化",cfg[MELT],TEAL);
  chip(dc,SAVE_USER,445,1207,118,26,L"保存自定义",0,SKY);
  chip(dc,LOAD_USER,569,1207,118,26,L"加载自定义",0,SKY);
  swprintf(t,160,L"CPU %.0f%%   内存 %llu MB   暂停 Ctrl+Alt+S    设置 Ctrl+Alt+O",processCpu,workingMiB);
  label(dc,27,1238,660,21,t,ICE,0,0);

}
