# ❄️ SnowTale for Windows

[![Windows 11](https://img.shields.io/badge/Windows-11-77dcca)](https://github.com/RaphaelHo0817/SnowTale-Windows/releases) [![License](https://img.shields.io/badge/license-MIT-f6d188)](LICENSE) [![Status](https://img.shields.io/badge/status-2.0%20preview-dba8df)](CHANGELOG.md)

在 Windows 桌面体验雪花、会动的伙伴和四季主题。

> 本项目是基于 [zeyu-snowtale/SnowTale](https://github.com/zeyu-snowtale/SnowTale) 的非官方 Windows 移植与改编。原项目及其贡献者的工作是本项目的基础。原项目许可证列出的版权人为 Shi Yike 和 SnowTale Contributors。Windows 适配、功能扩展和问题由本项目负责。**目前没有取得原作者对该移植版的单独背书或官方支持，请勿将其理解为官方版本。**
>
> 原项目使用 MIT 许可证。我们在 [LICENSE](LICENSE) 中保留完整的版权声明、许可条款和免责声明，具体依赖、资源及改动见 [第三方声明](THIRD_PARTY_NOTICES.md)。

![桌面效果模拟画面](docs/assets/snowtale-desktop.png)

## 运行

在 [Releases](https://github.com/RaphaelHo0817/SnowTale-Windows/releases) 下载 Windows x64 压缩包，完整解压后运行 `SnowTale.exe`。将所有 MP3 文件保留在程序旁边。关闭程序请使用托盘右键菜单里的“退出”。

**这是 2.0 预览版。** 当前已交叉编译并通过离线逻辑测试，尚未在真实 Windows 11 桌面上完成 UI、不同 DPI、混合多屏、GPU 驱动和长时间运行验收。文件尚未签名。切勿把模拟视频、交叉编译或逻辑测试当作 Windows 实机验收结果。运行遇到显示问题时，退出程序后使用 `Start-CPU.cmd`。

## 已开发内容

- 降雪、窗沿积雪、窗口和任务栏上沿的鼠标推雪球。
- 六种桌面伙伴、拖拽、降落伞、贴边、礼物和部分伙伴互动。伙伴可以攀爬部分窗口侧边并落在上沿，随窗口移动或在窗口关闭时掉落。
- 圣诞老人、雪橇、铲雪车、树、窗口彩灯、小木屋与可点击的雪人。
- 冬雪、春花、夏夜、秋叶、春节、万圣节粒子效果。不同主题配有小兔、青蛙、松鼠、舞狮及幽灵等简化角色。
- 七种场景预设、自定义配置、光标积雪、雪上脚印、可选融雪和本地昼夜灯光。
- `Ctrl+Alt+S` 暂停或恢复，`Ctrl+Alt+O` 显示或收起设置。若快捷键被占用，程序会提示并保留托盘操作。
- 实际帧率、进程 CPU 和内存信息。默认使用 Direct2D 和 Direct3D 11，失败回退软件绘制。

课堂模式会关闭桌宠直接点击和按键音、暂停正在播放的音乐，并减小粒子数量。现有全屏应用检测仍按前台窗口矩形判断，播放视频或演示文稿时也可能暂停。无全屏游戏覆盖。

## 已知边界

- 各季节角色采用程序化简化造型和颜色变体，行为仍复用基础桌宠系统。
- 窗口顶部落脚、跟随及自由跳跃已实现，侧面攀爬为基础实现，跨窗口梯子和遮挡后探头等行为仍未完成。
- 场景设置目前集中在原面板和托盘菜单，未做独立的分页设置中心。
- 雪花、脚印、融雪和雪球属于简化粒子与高度图模拟，没有实现每一项设想中的雪堆坍塌、装饰拆卸及所有节日彩蛋。
- GPU 结果仍回读系统内存，再通过分层窗口提交。尚未完成 DirectComposition 直接合成与真实显卡功耗测试。
- 底部任务栏以 Windows 工作区边界估算。侧边任务栏、自动隐藏、覆盖窗口、混合 DPI 和多屏休眠恢复需要实测。
- 音乐来源和许可见 [LICENSE](LICENSE)，作品的归属及原作者鸣谢保留在其中。

## 开发与测试

需要 Python 和 `ziglang==0.13.0`，在 Linux 或 Windows x64 上使用 Zig 交叉工具链。

Linux 构建和测试：

```sh
python -m pip install ziglang==0.13.0
sh build.sh
sh check.sh
```

Windows 构建：

```powershell
python -m pip install ziglang==0.13.0
./build.ps1
```

`check.sh` 包含原有模拟测试和 v2 窗口接触、窗口移动、滚球、季节渲染测试。软件渲染面板布局测试需要 Cairo 和中文字体。测试不覆盖 Windows DWM 的真实窗口合成。

## 鸣谢

- 原始项目 [zeyu-snowtale/SnowTale](https://github.com/zeyu-snowtale/SnowTale)，由原项目作者与贡献者创建维护。原项目版权声明为 © 2026 Shi Yike 和 © 2026 SnowTale Contributors，适用 MIT 许可证。感谢他们的开源工作。
- 原版桌面飘雪创意与基础物理参考 [yike-shi/WINTER_IS_COMING](https://github.com/yike-shi/WINTER_IS_COMING)。
- 音乐由 Kevin MacLeod 创作，CC BY 4.0，具体曲目和链接见 [LICENSE](LICENSE)。

欢迎通过 Issues 反馈 Windows 机型、显示器缩放比例和复现步骤。提交截图或日志前请自行移除不希望公开的信息。
