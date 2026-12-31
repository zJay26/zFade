<p align="center">
  <strong>简体中文</strong> · <a href="./README.en.md">English</a>
</p>

<p align="center">
  <a href="https://github.com/zJay26/zFade/releases/latest">
    <img src="./docs/icon/zFade.png" alt="zFade 图标" width="144" />
  </a>
</p>

<h1 align="center">zFade</h1>

<p align="center"><em>A lightweight, native single-file Windows break reminder with smooth screen fading.</em></p>
<p align="center"><strong>想温和地提醒自己歇一下眼睛，不想被弹窗强行打断思路，更不想刚关闭遮罩就反复被催促。</strong></p>
<p align="center">zFade 是一款面向 Windows 的免费开源原生护眼休息提醒工具：单文件约 575 KiB、零外部依赖，可选全屏渐隐遮罩或右下角轻量提醒。每次关闭自动弹出的提醒后，工作计时从头开始。</p>

<p align="center">
  <a href="https://github.com/zJay26/zFade/releases/latest"><img src="https://img.shields.io/github/v/release/zJay26/zFade?style=flat-square&label=%E7%89%88%E6%9C%AC" alt="最新版本" /></a>
  <a href="https://github.com/zJay26/zFade/releases"><img src="https://img.shields.io/github/downloads/zJay26/zFade/total?style=flat-square&label=%E4%B8%8B%E8%BD%BD" alt="下载次数" /></a>
  <a href="#下载"><img src="https://img.shields.io/badge/%E5%B9%B3%E5%8F%B0-Windows_10%2F11_x64-063B43?style=flat-square" alt="Windows 10/11 x64" /></a>
  <a href="./LICENSE"><img src="https://img.shields.io/github/license/zJay26/zFade?style=flat-square" alt="MIT License" /></a>
</p>

<p align="center">
  <a href="https://github.com/zJay26/zFade/releases/download/v1.1.0/zFade.exe"><strong>下载 Windows 单文件版</strong></a>
  ·
  <a href="#demo">Demo</a>
  ·
  <a href="#三步上手">三步上手</a>
  ·
  <a href="#遮罩动态变量">动态变量</a>
</p>

> [!WARNING]
> `v1.1.0` 的可执行文件尚未进行商业代码签名，Windows 可能显示“未知发布者”或 SmartScreen 提示。请只从本仓库 Releases 下载，并用同一页面的 SHA-256 校验值核对文件；详情见[首次运行说明](#windows-首次运行提示)。

## zFade 解决什么麻烦

- **不想被弹窗或锁屏打断：** 屏幕以柔和曲线平滑淡入半透明护眼遮罩，不抢夺窗口焦点，也不强制锁定电脑。
- **不想刚关闭遮罩就被反复催促：** 相比原版 FadeTop 在短时间关闭遮罩后会于约 1 分钟后再次弹出，zFade 在渐入完成后只要检测到键鼠操作导致遮罩渐出关闭，无论停留多久，**一律立即重置完整工作计时**。
- **不想忍受简陋僵硬的遮罩界面：** 完整支持可视化自定义遮罩内容——时钟、日期、多行文案、多行随机轮播、动态占位符、字体字号、9 宫格排版、背景图与实时预览，不再需要手动啃配置文件。
- **不想为一个护眼提醒装一整套重型运行时：** 纯 C++17 + 原生 Win32 / GDI+ 静态链接，单文件约 575 KiB，隐藏时释放绘图资源，绿色便携、即开即用。

## 适合谁

- 喜欢经典 **FadeTop** 的柔和渐隐风格，但希望计时重置更可控、遮罩内容可自由定制的 Windows 用户
- 长期面对屏幕写代码、剪辑、阅读或办公，想养成温和护眼节奏的人
- 偏好原生轻量绿色软件、排斥重型框架和后台高占用的极简桌面用户
- 想参考或二次开发轻量级 Win32 / GDI+ 多显示器高 DPI 桌面工具的 C++ 开发者

## Demo

<p align="center">
  <img src="./docs/demo/demo.webp" alt="zFade 设置与渐隐休息遮罩演示" />
</p>

<details>
<summary>查看全部设置标签页与遮罩静态截图</summary>

<p align="center">
  <img src="./docs/screenshots/settings-general.png" alt="常规与计时设置" width="48%" />
  <img src="./docs/screenshots/settings-appearance.png" alt="遮罩外观设置" width="48%" />
</p>
<p align="center">
  <img src="./docs/screenshots/settings-content.png" alt="遮罩内容自定义设置" width="48%" />
  <img src="./docs/screenshots/overlay-preview.png" alt="半透明渐隐遮罩实际效果" width="48%" />
</p>

</details>

## 下载

当前版本：`1.1.0`，支持 Windows 10/11 x64，绿色单文件免安装。

<p align="center">
  <a href="https://github.com/zJay26/zFade/releases/download/v1.1.0/zFade.exe">
    <img src="https://img.shields.io/badge/%E4%B8%8B%E8%BD%BD_zFade_%E5%8D%95%E6%96%87%E4%BB%B6%E7%89%88-063B43?style=for-the-badge&logo=windows&logoColor=white" alt="下载 zFade 单文件版" />
  </a>
</p>

- [查看 v1.1.0 版本说明与 SHA-256 校验值](https://github.com/zJay26/zFade/releases/tag/v1.1.0)
- [浏览全部历史版本](https://github.com/zJay26/zFade/releases)
- [查看更新日志 CHANGELOG.md](./CHANGELOG.md)

## 三步上手

1. 下载单个 `zFade.exe` 放到任意目录，双击即可运行（首次运行会自动弹出设置窗口，之后启动静默常驻托盘）。
2. 在「常规与计时」中选择**提醒方式**和**工作间隔**。点击左下角**「实时预览提醒」**，可在保存前查看效果。
3. 点击「确定」保存，zFade 会在后台低占用静默计时；需要临时预览、暂停或开关开机自启，直接点击系统托盘的 **「护眼 Z」** 图标即可。

## v1.1.0 · 右下角轻量提醒

在 **设置 → 常规与计时 → 提醒方式** 选择 **右下角轻量提醒**，点击「应用」。小窗不抢焦点，鼠标可穿透。渐入完成后操作键鼠即可关闭，也可以在任何阶段左键点击托盘图标立即隐藏。自动提醒、手动触发、预览和全屏免打扰沿用原有规则。

| 多显示器模式 | 全屏遮罩 | 右下角轻量提醒 |
| --- | --- | --- |
| 所有屏幕显示提醒 | 每屏显示遮罩与内容 | 每屏各一个小窗 |
| 仅主屏显示内容 | 主屏显示内容，副屏仅显示背景 | 仅主屏一个小窗 |
| 仅在主屏提醒 | 仅主屏显示遮罩与内容 | 仅主屏一个小窗 |

- 每个小窗按所在屏幕的 DPI 缩放，以工作区右下角为准，避开任务栏。标准尺寸为 320 × 96 逻辑像素，边距 16，空间不足时自动缩小。
- 沿用配色、不透明度、字体、时钟格式、休息计时与进度条。文案取首个非空行，支持随机行和动态变量，过长时显示省略号。文案关闭或为空时，显示默认休息提示。
- 小窗不加载壁纸。日期和健康指数可通过 `{date}`、`{health}` 插入文案。全屏专属的字号、排版、偏移和背景图等设置会保留，切回全屏即可使用。
- `zFade.ini` 的 `[General]` 节中，`reminder_mode=0` 为全屏，`reminder_mode=1` 为小窗。旧配置缺少此项或值无效时默认全屏，无需迁移。

## 与经典 FadeTop 的对比

| 特性 | 经典 FadeTop | zFade |
| --- | --- | --- |
| 渐隐关闭后的计时行为 | 未满 20 秒关闭约 1 分钟后再次弹出 | **一律立即重置完整工作计时** |
| 渐入阶段键鼠防误触 | 刚渐入动鼠标即立刻打断消失 | **平滑完成渐入，渐入完成后再响应键鼠关闭** |
| 遮罩内容自定义 | 仅可改基础文字/颜色，高级项需手改 XML | **全图形化配置：时钟/日期/多行随机文案/动态变量/字体/9 宫格排版** |
| 实时效果预览 | 需保存后从托盘手动触发 | **设置窗口内置「实时预览提醒」，不打断当前计时** |
| 背景图片与全屏免打扰 | 支持 | **完整保留（5 种填充模式、同目录随机换图、全屏自动免打扰）** |
| 多显示器与高 DPI | 较老架构，高分屏易发虚 | **原生 PerMonitorV2 多屏独立 DPI 清晰渲染** |
| 开机自启与临时暂停 | 仅基础开关 | **支持 30 分钟 / 1 小时 / 2 小时 / 今日暂停与双入口开机自启** |

## 核心功能

- **无打扰平滑渐隐**：分层透明窗口（`WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE`）由系统 DWM 硬件合成 60fps 渐入/渐出动画，不抢焦点、可鼠标穿透。
- **渐入完整呈现 + 关闭即重置**：渐入过程不被中途打断；渐入完成后检测到键鼠操作才渐出消失，并立即重新计算下一个完整工作周期。
- **丰富的遮罩内容定制**：独立开关数字时钟（24/12 小时、是否含秒）、日期、多行自定义文案、多行随机轮播、已休息计时与圆角进度条、经典健康指数与休息记录条（Break Trail）。
- **视觉与背景自定义**：最大不透明度（10%–100%）、前景/背景色拾色器、文字柔和阴影、背景图片（JPG / PNG / BMP / GIF，填充 / 适应 / 拉伸 / 平铺 / 居中，支持同目录随机换图）。
- **多场景免打扰**：自动识别游戏、全屏视频与演示文稿；支持多显示器显示策略（全屏显示内容 / 仅主屏显示内容 / 仅主屏遮罩）；离开满指定时长、锁屏或休眠唤醒自动重置计时。
- **便携与托盘控制**：左键点击托盘图标显示提醒或立即隐藏当前提醒；右键菜单快速切换自动提醒、临时暂停、重置计时、开机自启与打开设置。

### v1.0.2 有什么新变化

- 遮罩显示、渐入或渐出时，左键点击托盘图标会立即隐藏遮罩。

### v1.0.1 有什么新变化

- 更换为全新**「护眼 Z」**图标，应用于程序、设置窗口与系统托盘；托盘以绿色（运行）、青色月牙（休息）和灰色暂停标记区分状态。
- 遮罩渐入期间忽略键鼠关闭操作，确保每次淡入平滑完整；渐入完成后，新的键鼠操作即可关闭遮罩并重置工作计时。

## 遮罩动态变量

在「遮罩内容自定义」的多行文本框中，可以自由组合普通文案与以下动态占位符（也可直接点击编辑区下方按钮一键插入）：

| 占位符 | 渲染内容示例 | 说明 |
| --- | --- | --- |
| `{time}` | `14:30` | 当前本地时间（跟随所选时钟格式） |
| `{date}` | `2026年12月08日 星期二` | 当前本地日期与星期 |
| `{elapsed}` | `00:25` | 本次遮罩已停留时长（`MM:SS`） |
| `{rest_sec}` | `25` | 本次遮罩已停留总秒数 |
| `{health}` | `83%` | 基于近期休息记录条计算的健康指数 |
| `{breaks}` | `6` | 今日完成的有效休息次数 |
| `{work_min}` | `15` | 当前设定的连续工作间隔（分钟） |
| `%HEALTH_INDEX%` | `83` | 兼容 FadeTop 写法（`%HEALTH_INDEX%%` 显示 `83%`） |

勾选**「多行随机轮播」**后，每次触发遮罩都会从多行文本框的非空行中随机抽取一行展示（适合放多条护眼提醒或喜欢的短句）。

## 它不打算替代什么

zFade 专注于“极轻、克制、温和渐隐”的护眼提醒体验，不打算做成强制锁屏的自律监控软件，也不包含云同步、账号体系、番茄钟任务清单或跨平台版本。如果你需要强制锁机、时间统计报表或跨设备同步，Workrave、Stretchly 等工具会更合适。

## Windows 首次运行提示

当前发布的 `zFade.exe` 没有购买商业 Authenticode 代码签名证书，因此浏览器或 Windows SmartScreen 可能弹出提示：

1. 确认文件下载自本仓库 `github.com/zJay26/zFade` 的 Releases 页面。
2. 在 PowerShell 中运行 `Get-FileHash .\zFade.exe -Algorithm SHA256`，核对结果是否与对应 Release 页面公布的 SHA-256 一致。
3. 若 SmartScreen 拦截，点击“更多信息”，确认程序名称后选择“仍要运行”。

未签名并不代表存在恶意代码，所有源码与编译脚本均在本仓库完整公开，你也可以随时自行本地编译验证。

## 常见问题

<details>
<summary>配置文件保存在哪里？换目录或重装系统怎么迁移？</summary>

默认采用便携模式，配置以 UTF-8 保存在 `zFade.exe` 同目录下的 `zFade.ini` 中；如果程序放在不可写目录（如 `Program Files`），会自动回退保存到 `%LOCALAPPDATA%\zFade\zFade.ini`。托盘右键点击「打开配置所在目录」即可直接定位。

</details>

<details>
<summary>开机自启动是怎么实现的？卸载会残留吗？</summary>

勾选开机自启会在当前用户注册表 `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` 下写入 `zFade` 启动项，取消勾选即自动删除。卸载只需先取消勾选开机自启、退出程序并删除 `zFade.exe` 和 `zFade.ini` 即可，无额外后台服务或驱动残留。

</details>

<details>
<summary>需要联网或安装 .NET / VC++ 运行库吗？</summary>

完全不需要。zFade 使用 MSVC `/MT` 静态链接 CRT，仅依赖 Windows 系统自带 DLL（`USER32`、`GDI32`、`gdiplus`、`SHELL32` 等），纯离线运行，不收集也不上传任何数据。

</details>

<details>
<summary>全屏看视频或打游戏时会突然弹出遮罩吗？</summary>

不会。默认开启了「全屏应用运行时自动免打扰」，结合 `SHQueryUserNotificationState` 与活动窗口边界检测，在全屏游戏、浏览器全屏视频或 PPT 演示期间会自动延后触发。

</details>

<details>
<summary>支持 macOS 或 Linux 吗？</summary>

不支持。zFade 为深度贴合 Windows 原生分层窗口、DWM 合成与低资源占用的特性，完全基于 Win32 API 编写，仅支持 Windows 10/11 x64。

</details>

## 给开发者

### 环境要求

- Windows 10/11 x64
- Visual Studio 2022（包含 **使用 C++ 的桌面开发** / MSVC x64 工具链与 Windows SDK）

### 本地编译

```bat
git clone https://github.com/zJay26/zFade.git
cd zFade
build.bat
```

构建脚本会以 `/std:c++17 /O2 /GL /MT /W4` + `/LTCG /OPT:REF /OPT:ICF` 编译资源并静态链接，最终在根目录生成单文件 `zFade.exe`。

### 回归测试

运行 `build.bat test` 可构建正式程序，并在独立目录运行布局和 Win32 集成测试。测试会短暂显示设置、全屏遮罩和小窗，使用模拟时间与输入验证实际窗口、配置、预览、计时和统计。跨屏实机检查时，请在不同缩放的显示器之间移动设置窗口，并在预览过程中改变任务栏位置、缩放或连接状态。

推送到 `main` 和提交拉取请求时，Windows 工作流会自动构建并测试。只有推送至 `main` 的最后一条提交信息恰好为 `release: vX.Y.Z` 且与程序版本和更新日志匹配时，工作流才发布已通过测试的 `zFade.exe` 及其 SHA-256。

### 目录结构

```text
zFade/
├── src/
│   ├── main.cpp          # 单实例控制、消息循环、锁屏/休眠/显示器热插拔监听
│   ├── engine.cpp/.h     # 活动计时状态机、全屏检测、渐入/停留/渐出动画调度
│   ├── overlay.cpp/.h    # 多显示器 PerMonitorV2 分层窗口与 GDI+ 缓存渲染
│   ├── settings_dlg.*    # 原生 Win32 三标签设置窗口与实时预览
│   ├── tray.cpp/.h       # 托盘状态图标（运行/休息/暂停）与右键菜单
│   ├── config.cpp/.h     # 便携 UTF-8 INI 读写、健康统计与开机自启注册表管理
│   └── sound.cpp/.h      # 可选淡入提示音播放（WinMM MCI）
├── res/
│   ├── app.ico           # 「护眼 Z」多分辨率图标
│   ├── app.manifest      # PerMonitorV2 高 DPI 与 ComCtl32 v6 视觉样式清单
│   └── app.rc            # 图标、清单与 PE 版本资源
└── build.bat             # MSVC x64 单文件 Release 构建脚本
```

## 参与项目

- 遇到 Bug：使用 [Bug 报告模板](https://github.com/zJay26/zFade/issues/new/choose)
- 有功能想法：提交 [Feature Request](https://github.com/zJay26/zFade/issues/new/choose)
- 发现安全问题：请勿公开提交 Issue，通过仓库的 [Security Advisories](https://github.com/zJay26/zFade/security/advisories/new) 私密报告

如果 zFade 确实帮你养成了更温和、不被打断的护眼习惯，欢迎点一个 Star。

## License

[MIT](./LICENSE) © zJay26
