# 一只番茄 · One Tomato

[![License: GPL-3.0-or-later](https://img.shields.io/badge/License-GPL--3.0--or--later-blue.svg)](LICENSE)
[![Qt](https://img.shields.io/badge/Qt-5.15-41cd52.svg)](https://www.qt.io/)
[![DTK](https://img.shields.io/badge/DTK-5.7-2ca58d.svg)](https://github.com/linuxdeepin/dtkwidget)
[![Platform](https://img.shields.io/badge/Deepin-25-0074ff.svg)](https://www.deepin.org/)

一只番茄是运行在 Deepin 25 桌面上的番茄钟程序。工作与休息阶段自动切换，主窗口关闭后计时在系统托盘中继续运行，提示音可在内置音频与系统提示音之间选择。

> 本仓库基于 [Gitee 上游](https://gitee.com/deepin-opensource/one-tomato) 延伸而来，遵循 GPL-3.0-or-later，当前由本仓库独立维护与发布。原作者为 uiYzzi。

## 目录

- [功能](#功能)
- [截图](#截图)
- [安装](#安装)
- [使用](#使用)
- [构建](#构建)
- [时间预设与依据](#时间预设与依据)
- [目录结构](#目录结构)
- [已知限制](#已知限制)
- [参与贡献](#参与贡献)
- [致谢](#致谢)
- [许可](#许可)

## 功能

- **双阶段循环**：工作与休息交替进行。阶段结束时弹出置顶对话框并播放提示音，确认后进入下一阶段并自动开始计时。
- **时间预设**：提供 25/5、30/5、45/15、50/10、90/20 五组预设，均标注文献依据；另可自定义工作与休息时长。
- **托盘常驻**：关闭主窗口后程序保留在托盘中，计时不中断。托盘菜单包含显示主窗口、开始/暂停、重置、时间、设置、关于、退出。
- **单实例运行**：重复启动时仅将已有窗口置于前台，不创建第二个进程。
- **覆盖式面板**：设置、关于、自定义时间三个面板与主窗口同尺寸，覆盖于主界面之上，背景为主界面的实时模糊画面。
- **提示音可选**：默认使用内置 `ding.wav`，可切换为 Deepin 系统提示音或静音，支持试听。
- **关于页**：列出原作者、维护者、贡献者、源码地址与许可证；底部以滚动方式展示鸣谢与参考文献，鼠标移入时暂停。
- **通知**：关闭到托盘时发送通知，通知中心显示应用图标。
- **主题适配**：跟随系统深浅色与窗口激活状态。窗口失焦时文字降低一档对比度，浅色背景下仍保持可读。
- **图标**：按 Deepin 25 圆形图标规范制作，外接框为 464/512，与系统「设置」图标尺寸一致。

## 截图

| 主界面                         | 休息阶段                         |
| --------------------------- | ---------------------------- |
| ![主界面](screenshot/main.png) | ![休息阶段](screenshot/rest.png) |

| 时间预设                            | 标题栏菜单                         |
| ------------------------------- | ----------------------------- |
| ![时间预设](screenshot/presets.png) | ![标题栏菜单](screenshot/menu.png) |

| 设置                             | 关于                          |
| ------------------------------ | --------------------------- |
| ![设置](screenshot/settings.png) | ![关于](screenshot/about.png) |

| 自定义时间                               | 阶段结束提示                               |
| ----------------------------------- | ------------------------------------ |
| ![自定义时间](screenshot/customtime.png) | ![阶段结束](screenshot/phase-dialog.png) |

截图取自 Deepin 25（X11 会话、浅色主题、1.25 倍缩放），仅包含应用自身窗口。

## 安装

```bash
sudo deepin-immutable-ctl admin exec -- dpkg -i dist/one-tomato_*_amd64.deb
```

运行时依赖：`libdtkwidget5`、`libdtkcore5`、`libdtkgui5`、`libqt5multimedia5`、`libqt5svg5`，建议同时安装 `libqt5multimedia5-plugins`。Deepin 25 的 `/usr` 为只读，安装需通过 `deepin-immutable-ctl admin exec` 执行。

### 和旧版共存

为与上游版本区分，本分支使用独立的 deb 包名与应用标识（`one-tomato` / `com.striverlite.onetomato`）。安装目录、桌面入口与配置路径均相互独立，新旧两版可同时安装在同一台机器上，互不覆盖：

| 版本                                                               | 安装位置                                  | 配置                                         |
| ---------------------------------------------------------------- | ------------------------------------- | ------------------------------------------ |
| 应用商店 linglong 版 `com.gitee.deepin-opensource.one-tomato.linyaps` | linglong 沙箱内                          | 沙箱内，外部无法读取                                 |
| 上游 deb `top.yzzi.tomato`                                         | 由旧包自行管理                               | 旧包自身的路径                                    |
| 本仓库构建                                                            | `/opt/apps/com.striverlite.onetomato` | `~/.config/com.striverlite/onetomato.conf` |

启动器中会同时出现两个「一只番茄」入口，两边的时长与提示音设置相互独立。从商店版切换过来时，需重新选择时长与提示音，原有配置位于沙箱家目录内，外部无法读取。

确认不再需要旧版时再卸载：

```bash
ll-cli uninstall com.gitee.deepin-opensource.one-tomato.linyaps    # 商店 linglong 版
sudo deepin-immutable-ctl admin exec -- dpkg -r top.yzzi.tomato    # 上游 deb
```

## 使用

1. 在启动器中搜索「一只番茄」，或在终端执行 `one-tomato`。
2. 点击底部「播放」开始计时，按钮随之变为「暂停」；点击「重置」将当前阶段恢复到满时长。
3. 在「时间」菜单中选择预设或「自定义时间…」，切换后从工作阶段重新开始。
4. 阶段结束时对话框置顶显示。点击「确定」进入下一阶段并自动开始；关闭对话框则停留在本阶段起点。
5. 关闭主窗口仅隐藏界面，可在托盘菜单中继续操作。完全退出请使用托盘或菜单中的「退出」。

托盘图标的左键单击用于唤回主窗口；托盘菜单的「开始/暂停」与主界面底部按钮控制同一状态。

## 构建

依赖（Deepin 25 / Debian）：

```bash
sudo deepin-immutable-ctl admin exec -- apt install \
    libdtkwidget-dev libdtkcore-dev libdtkgui-dev qtmultimedia5-dev qttools5-dev-tools
```

构建与打包：

```bash
bash packaging/build-deb.sh
```

- 版本号唯一来源为 `src/one-tomato.pro` 中的 `VERSION`，deb 控制信息与 `/opt/apps/.../info` 均由此读取。
- 构建使用并行编译（`make -j$(nproc)`），日志写入 `logs/build-<YYYYMMDD-HHMM>.log`，产物输出到 `dist/`。
- 系统同时安装 Qt5 与 Qt6 时，`qtchooser` 可能没有默认值；脚本直接调用 `/usr/lib/qt5/bin/qmake` 与 `lrelease`。
- 图标已通过 `icons/adjust-icon.py` 规范化（472 → 464）。该脚本具备幂等保护，无需重复执行。
- 中间产物（`build/`、`staging/`）、日志与 deb 均在 `.gitignore` 中，不纳入版本控制。

## 时间预设与依据

| 预设    | 工作 / 休息 | 依据                                                                               |
| ----- | ------- | -------------------------------------------------------------------------------- |
| 番茄工作法 | 25 / 5  | 短暂的心理“休息”即可阻断警觉性衰退（Ariga & Lleras, 2011）；≤10 min 微休息提升精力、降低疲劳（Albulescu 等, 2022） |
| 高频节奏  | 30 / 5  | 短暂休息维持注意（Ariga & Lleras, 2011）；30/5 方案在屏幕作业场景实测（Balci & Aghazadeh, 2004）         |
| 均衡    | 45 / 15 | 恢复收益随休息时长增加，高耗竭任务需要 10 min 以上（Lim & Kwok, 2016；Albulescu 等, 2022）                |
| 深度工作  | 50 / 10 | 1 小时任务后 10 min 休息的即时恢复最大（Lim & Kwok, 2016）；微休息收益随休息时长上升（Albulescu 等, 2022）       |
| 超日节律  | 90 / 20 | 约 90 min 的基本休息-活动周期（Kleitman, 1963）；20 min 心理恢复降低主观疲劳（Loch 等, 2020）              |

1. Ariga, A., & Lleras, A. (2011). Brief and rare mental “breaks” keep you focused: Deactivation and reactivation of task goals preempt vigilance decrements. *Cognition*, 118(3), 439–443. <https://doi.org/10.1016/j.cognition.2010.12.007>
2. Lim, J., & Kwok, K. (2016). The effects of varying break length on attention and time on task. *Human Factors*, 58(3), 472–481. <https://doi.org/10.1177/0018720815617395>
3. Lim, J., Teng, J., Wong, K. F., & Chee, M. W. L. (2016). Modulating rest-break length induces differential recruitment of automatic and controlled attentional processes upon task reengagement. *NeuroImage*, 134, 64–73. <https://doi.org/10.1016/j.neuroimage.2016.03.077>
4. Albulescu, P., Macsinga, I., Rusu, A., Sulea, C., Bodnaru, A., & Tulbure, B. T. (2022). “Give me a break!” A systematic review and meta-analysis on the efficacy of micro-breaks for increasing well-being and performance. *PLOS ONE*, 17(8), e0272460. <https://doi.org/10.1371/journal.pone.0272460>
5. Balci, R., & Aghazadeh, F. (2004). Effects of exercise breaks on performance, muscular load, and perceived discomfort in data entry and cognitive tasks. *Computers & Industrial Engineering*, 46(3), 399–411. <https://doi.org/10.1016/j.cie.2004.01.003>
6. Kleitman, N. (1963). *Sleep and Wakefulness*. University of Chicago Press.
7. Loch, F., Hof zum Berge, A., Ferrauti, A., Meyer, T., Pfeiffer, M., & Kellmann, M. (2020). Acute effects of mental recovery strategies after a mentally fatiguing task. *Frontiers in Psychology*, 11, 558856. <https://doi.org/10.3389/fpsyg.2020.558856>

预设的完整循证说明写在 `src/presets.h`，界面中同时出现在「设置 → 时间预设与文献依据」与关于页的滚动区。

## 目录结构

```
one-tomato-deb/
├── src/                          # 源码
│   ├── main.cpp                  # 应用入口、元信息、单实例
│   ├── widget.*                  # 主窗口、阶段循环、托盘菜单
│   ├── presets.h                 # 5 组预设与文献出处
│   ├── settingsstore.*           # 配置读写
│   ├── overlaypanel.*            # 覆盖式面板基类（标题、关闭按钮、底色）
│   ├── settingspanel.*           # 设置面板
│   ├── aboutpanel.*              # 关于面板（两列两行字段与滚动鸣谢）
│   ├── customtimepanel.*         # 自定义时间面板
│   ├── iconactionbutton.*        # 播放/暂停、重置图标按钮
│   ├── countdown.* / toptime.*   # 倒计时与时钟
│   └── one-tomato.pro            # 版本号唯一来源
├── assets/                       # 图标与 ding.wav（qrc 资源）
├── translations/                 # zh_CN 翻译
├── templates/                    # desktop 入口与 /opt/apps info
├── icons/adjust-icon.py          # 图标 472 → 464 规范化脚本
├── packaging/build-deb.sh        # 构建与打包
├── screenshot/                   # README 截图
├── CHANGELOG.md                  # 变更记录
└── logs/ dist/ build/            # 构建日志、deb 产物、中间文件（不纳入版本控制）
```

## 已知限制

- 托盘右键菜单由 dde-shell 依据应用导出的 DBus 菜单渲染，并非应用自行绘制的窗口。其子菜单仅做屏幕内位置钳制，不会翻转到父菜单左侧；因此托盘图标靠近屏幕右边缘时，「时间」子菜单会覆盖父菜单。该行为属 dde-shell 的布局策略，应用侧无法调整。
- 托盘图标使用 StatusNotifierItem。Treeland（Wayland）会话下若不显示，请改用 X11 会话。
- 关闭「关闭窗口时最小化到托盘」后，关闭主窗口将直接退出程序，未完成的阶段不会保留。
- 配置按应用标识存放，旧版（含商店 linglong 版）的设置不会自动迁移，详见「和旧版共存」。

## 参与贡献

- 问题与建议请提交至 [Issues](https://github.com/StriverLite/one-tomato/issues)，并附 Deepin 版本、会话类型（X11 / Wayland）与复现步骤。
- 提交信息采用约定式提交：标题为 `type(scope): subject`，正文分「内容 / 原因、覆盖需求、实现要点、待办」四节。
- 本仓库独立维护，上游代码的同步由维护者按需处理。
- 修改界面相关代码前，建议先阅读 `CHANGELOG.md`，其中记录了 DTK 调色板异步加载、模糊蒙版、截图坐标系等已知问题。

## 致谢

- **原作者**：[uiYzzi](https://github.com/uiYzzi/)：程序本体、界面与初版打包脚本（上游 23 次提交）。
- **上游贡献者**：Yzzi、water2004、一只科技菌（柚子）、daya、神末。名单取自上游提交历史，详见 [Gitee 贡献者列表](https://gitee.com/deepin-opensource/one-tomato)。
- **特别致谢**：Deepin 社区 [@gbwater](https://gitee.com/gbwater)，在上游开发与测试期间提供帮助。
- **界面框架**：Qt 5 与 [Deepin Tool Kit](https://github.com/linuxdeepin/dtkwidget)。
- **实时模糊**：窗口管理器 [KWin](https://invent.kde.org/plasma/kwin) 的 blur 特效。

## 许可

[GPL-3.0-or-later](LICENSE)，与上游一致。
