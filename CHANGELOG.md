# Changelog

All notable changes to **zFade** are documented in this file.

## [Unreleased]

## [1.1.0] - 2026-12-31

### 右下角轻量提醒

- 在「设置 → 常规与计时 → 提醒方式」中选择「右下角轻量提醒」，点击「实时预览提醒」试用，点击「应用」保存。新安装和旧配置默认仍使用全屏遮罩。
- 小窗不抢焦点、可穿透点击。沿用配色、时钟、动态文案、休息进度、提示音和原有计时规则。小窗跳过壁纸加载，关闭即释放绘图资源。
- 选择所有屏幕时，每屏各自按缩放比例避开任务栏。两种主屏内容选项都只在主屏显示小窗。切换显示器或 DPI 时保留预览、渐隐进度和设置草稿。

### Bottom-right reminder

- Choose **设置 → 常规与计时 → 提醒方式 → 右下角轻量提醒** for a compact, click-through card. Fullscreen stays the default for new installations and existing INI files.
- The card follows the original timer and tray controls, scales to each monitor's work area and skips wallpaper loading. Primary-content modes leave secondary displays clear.
- Windows 10/11 x64 · Portable, unsigned executable. [Changes since v1.0.2](https://github.com/zJay26/zFade/compare/v1.0.2...v1.1.0)

## [1.0.2] - 2026-12-11

### Fixed
- 遮罩显示、渐入或渐出时，左键点击托盘图标会立即隐藏遮罩。

## [1.0.1] - 2026-12-08

### Changed
- 更换为全新「护眼 Z」品牌图标，应用于程序图标、设置窗口标题栏与系统托盘；托盘以绿色（运行）、青色月牙（休息）和灰色暂停标记清晰区分状态。
- 优化遮罩渐入交互逻辑：遮罩渐入过程中忽略键盘/鼠标关闭操作，始终平滑完成完整渐入动画；渐入完成后检测到新的键鼠操作才渐出关闭，并继续无条件重置完整工作计时。

## [1.0.0] - 2026-12-07

### Added
- 发布 zFade 首个正式版：基于 C++17 + 原生 Win32 / GDI+ 静态链接编译的单文件 Windows x64 护眼休息提醒工具（零外部运行时依赖）。
- 完整复刻 FadeTop 平滑渐隐体验，并移除短时间重复弹窗机制——任意键鼠操作关闭遮罩后一律立即重置完整工作周期。
- 新增可视化三标签设置界面（常规与计时 / 遮罩外观 / 遮罩内容自定义），支持实时预览遮罩。
- 支持高度自定义遮罩内容：数字时钟（24/12 小时、含秒）、日期、自定义多行文案、多行随机轮播、动态占位符（`{time}`、`{date}`、`{elapsed}`、`{rest_sec}`、`{health}`、`{breaks}`、`{work_min}`）、已休息计时与进度条、健康指数与休息记录条（Break Trail）、自定义字体/字号/配色/柔和阴影、9 宫格排版与像素偏移。
- 支持背景图片（JPG / PNG / BMP / GIF，填充 / 适应 / 拉伸 / 平铺 / 居中，支持同目录随机换图）、全屏应用自动免打扰、多显示器策略、高 DPI（PerMonitorV2）、锁屏/休眠自动重置、临时暂停、可选提示音、便携 UTF-8 配置（`zFade.ini`）与开机自动启动（设置窗口与托盘右键菜单双入口）。
