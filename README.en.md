<p align="center">
  <a href="./README.md">简体中文</a> · <strong>English</strong>
</p>

<p align="center">
  <a href="https://github.com/zJay26/zFade/releases/latest">
    <img src="./docs/icon/zFade.png" alt="zFade icon" width="144" />
  </a>
</p>

<h1 align="center">zFade</h1>

<p align="center"><strong>Take gentle screen breaks without jarring popups, forced lockouts, or nagging re-triggers a minute later.</strong></p>
<p align="center">zFade is a free, open-source, single-file native Windows break reminder (~575 KiB, zero external dependencies). Choose a full-screen fade or a small bottom-right card. Dismissing an automatic reminder resets the work interval.</p>
<p align="center"><em>轻量级 Windows 原生单文件渐隐护眼休息提醒工具。</em></p>

<p align="center">
  <a href="https://github.com/zJay26/zFade/releases/latest"><img src="https://img.shields.io/github/v/release/zJay26/zFade?style=flat-square" alt="Latest release" /></a>
  <a href="https://github.com/zJay26/zFade/releases"><img src="https://img.shields.io/github/downloads/zJay26/zFade/total?style=flat-square" alt="Total downloads" /></a>
  <a href="#download"><img src="https://img.shields.io/badge/Platform-Windows_10%2F11_x64-063B43?style=flat-square" alt="Windows 10/11 x64" /></a>
  <a href="./LICENSE"><img src="https://img.shields.io/github/license/zJay26/zFade?style=flat-square" alt="MIT License" /></a>
</p>

<p align="center">
  <a href="https://github.com/zJay26/zFade/releases/download/v1.1.0/zFade.exe"><strong>Download for Windows</strong></a>
  ·
  <a href="#demo">Demo</a>
  ·
  <a href="#get-started-in-three-steps">Get started</a>
  ·
  <a href="#dynamic-overlay-variables">Variables</a>
</p>

> [!WARNING]
> The `v1.1.0` Windows executable is not commercially code-signed. Windows may show an “Unknown publisher” or SmartScreen warning. Download only from this repository's Releases page and verify the SHA-256 hash published there; see [First launch on Windows](#first-launch-on-windows).

## The problems zFade is built for

- **No harsh popups or forced lockouts.** Instead of stealing focus or locking your desktop, zFade smoothly fades a translucent overlay across your screen(s).
- **No nagging 1-minute re-triggers.** Classic FadeTop re-prompts about a minute later if you dismiss a break early. zFade finishes its smooth fade-in and, once dismissed by keyboard or mouse input, **unconditionally resets the full work interval** regardless of how long the overlay stayed on screen.
- **No editing raw XML just to customize your break screen.** Toggle clocks, dates, multi-line messages, rotating random quotes, dynamic placeholders, fonts, 9-grid alignment, colors, and wallpapers directly from a clean native dialog with instant live preview.
- **No bloated runtimes for a tray utility.** Written in pure C++17 + Win32 / GDI+ with static CRT linking: one portable ~575 KiB `.exe`, no overlay bitmaps while idle, zero third-party DLLs.

## Who it is for

- Fans of classic **FadeTop** who want predictable timer resets and flexible overlay content customization
- Developers, writers, editors, and students looking for a calm, unobtrusive eye-rest cue on Windows
- Minimalists who prefer portable single-file native apps with near-zero background footprint
- C++ developers exploring lightweight multi-monitor, PerMonitorV2 DPI-aware Win32 / GDI+ desktop design

## Demo

<p align="center">
  <img src="./docs/demo/demo.webp" alt="zFade settings and smooth screen fade demo" />
</p>

<details>
<summary>View all settings tabs and overlay screenshots</summary>

<p align="center">
  <img src="./docs/screenshots/settings-general.png" alt="General & timing settings" width="48%" />
  <img src="./docs/screenshots/settings-appearance.png" alt="Appearance settings" width="48%" />
</p>
<p align="center">
  <img src="./docs/screenshots/settings-content.png" alt="Custom overlay content settings" width="48%" />
  <img src="./docs/screenshots/overlay-preview.png" alt="Translucent fade overlay preview" width="48%" />
</p>

</details>

## Download

Current version: `1.1.0`. Supported platform: Windows 10/11 x64 (portable single-file `.exe`).

<p align="center">
  <a href="https://github.com/zJay26/zFade/releases/download/v1.1.0/zFade.exe">
    <img src="https://img.shields.io/badge/Download_zFade_for_Windows-063B43?style=for-the-badge&logo=windows&logoColor=white" alt="Download zFade for Windows" />
  </a>
</p>

- [Read v1.1.0 release notes & SHA-256 checksum](https://github.com/zJay26/zFade/releases/tag/v1.1.0)
- [Browse all releases](https://github.com/zJay26/zFade/releases)
- [Read CHANGELOG.md](./CHANGELOG.md)

## Get started in three steps

1. Download `zFade.exe` to any folder and double-click to launch (first run opens Settings; subsequent launches start quietly in the system tray).
2. Choose a reminder style and work interval under **General & timing**. Click **Live Preview** to try your changes before saving.
3. Click **OK** to save. Left-click the **Z-eye** tray icon to toggle the overlay manually, or right-click to pause temporarily, reset the timer, or toggle launch at Windows startup.

## v1.1.0 · Bottom-right reminder

Open **设置 → 常规与计时 → 提醒方式** (Settings → General & timing → Reminder style), select **右下角轻量提醒** and click **应用** (Apply). The card allows clicks through and leaves focus in your app. Resume typing or move the mouse after fade-in to dismiss it. Left-clicking the tray icon hides it immediately, even during a fade.

| Display setting | Fullscreen | Bottom-right |
| --- | --- | --- |
| All displays | Background and content on each display | One card per display |
| Content on primary | Background only on secondary displays | One card on primary |
| Primary only | Full overlay on primary only | One card on primary |

- Cards scale to each monitor's DPI and stay inside its work area, clear of the taskbar. The 320 × 96 DIP card has a 16 DIP inset and shrinks on small displays.
- Colors, opacity, font family, clock format, break timer and progress carry over. The card shows the first non-empty line or a random line, supports placeholders and truncates long text. Empty or disabled messages use a short default reminder.
- Wallpaper loading is skipped. Use `{date}` or `{health}` in the message to include those values. Fullscreen font sizes, alignment, offsets and background settings are preserved.
- In the `[General]` section of `zFade.ini`, `reminder_mode=1` selects the card. A zero, missing or invalid value keeps the original fullscreen mode.

## Comparison with classic FadeTop

| Capability | Classic FadeTop | zFade |
| --- | --- | --- |
| Early dismissal behavior | Re-triggers ~1 min later if dismissed under 20s | **Always resets the full work interval immediately** |
| Input during fade-in | Immediately cancels mid-fade | **Completes smooth fade-in; dismisses on input after fade-in completes** |
| Overlay content customization | Limited UI; advanced tweaks require editing XML | **Full native UI: clock, date, multi-line/random text, variables, fonts, 9-grid layout** |
| Live preview | Must save and trigger from tray | **Built-in Live Preview button right inside Settings** |
| Wallpapers & fullscreen blocking | Supported | **Preserved (5 fit modes, random folder images, automatic fullscreen DND)** |
| Multi-monitor & High-DPI | Legacy scaling | **Native PerMonitorV2 per-monitor crisp DPI rendering** |
| Quick controls | Basic toggle | **30m / 1h / 2h / today pause + dual startup toggles (Settings & tray menu)** |

## Key features

- **Silky, non-intrusive DWM fading:** Layered click-through windows (`WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE`) fade at 60fps via hardware DWM compositing without stealing focus.
- **Uninterrupted fade-in & full timer reset:** Fade-in completes smoothly; once visible, any keyboard or deliberate mouse input smoothly fades out and resets the full work timer.
- **Customizable overlay content:** Independently toggle digital clock (24h/12h, with or without seconds), date, multi-line custom text, random rotating lines, break elapsed timer with rounded progress bar, and classic Break Trail + Health Index.
- **Flexible appearance:** Max opacity (10%–100%), color pickers, subtle text drop shadow, and background images (JPG / PNG / BMP / GIF with Fill / Fit / Stretch / Tile / Center and random folder cycling).
- **Smart idle & fullscreen awareness:** Pauses automatically during fullscreen games, videos, and presentations; resets automatically after idle timeout, workstation lock, or sleep/resume; supports 3 multi-monitor display modes.
- **Portable & tray-first:** Left-click tray icon to show/hide overlay; right-click for auto-fade toggle, temporary pause, timer reset, launch at startup, and settings.

### What is new in v1.0.2

- Left-click the tray icon to hide the overlay immediately, including while it is fading in or out.

### What is new in v1.0.1

- Introduced the new **Z-eye** brand icon across the executable, settings window, and system tray (green active, cyan crescent resting, gray paused).
- Keyboard/mouse input during fade-in no longer aborts the transition early; once fade-in finishes, new input smoothly dismisses the overlay and resets the full work timer.

## Dynamic overlay variables

Combine custom text with live placeholders in the **Overlay Content** tab (or click the quick-insert chips below the editor):

| Placeholder | Example | Description |
| --- | --- | --- |
| `{time}` | `14:30` | Current local time (matches selected clock format) |
| `{date}` | `2026年12月08日 星期二` | Current local date & weekday |
| `{elapsed}` | `00:25` | Current break duration (`MM:SS`) |
| `{rest_sec}` | `25` | Current break duration in seconds |
| `{health}` | `83%` | Health Index percentage from recent Break Trail |
| `{breaks}` | `6` | Valid breaks completed today |
| `{work_min}` | `15` | Configured continuous work interval (minutes) |
| `%HEALTH_INDEX%` | `83` | FadeTop-compatible Health Index token |

Enable **Random line rotation** to display one random non-empty line from your multi-line text each time the overlay appears.

## What it does not try to replace

zFade is intentionally focused on gentle, ultra-lightweight screen-fade break reminders. It does not aim to enforce strict desktop lockouts, track detailed productivity analytics, sync to the cloud, or support macOS/Linux. Tools like Workrave or Stretchly are better suited for strict enforcement or cross-platform workflows.

## First launch on Windows

Because `zFade.exe` does not yet have a paid commercial Authenticode certificate, Windows SmartScreen may show a warning:

1. Verify that you downloaded the file from `github.com/zJay26/zFade/releases`.
2. Run `Get-FileHash .\zFade.exe -Algorithm SHA256` in PowerShell and compare it with the checksum published on the release page.
3. If SmartScreen appears, click **More info**, confirm the filename, and choose **Run anyway**.

All source code and the exact MSVC build script are public in this repository so you can audit or compile it yourself at any time.

## FAQ

<details>
<summary>Where is the configuration stored?</summary>

By default, zFade runs portably and saves a UTF-8 `zFade.ini` file right beside `zFade.exe`. If the folder is read-only (such as `Program Files`), it falls back to `%LOCALAPPDATA%\zFade\zFade.ini`. Right-click the tray icon and choose **Open config folder** to jump straight to it.

</details>

<details>
<summary>How does launch at startup work, and how do I uninstall?</summary>

Enabling startup adds a `zFade` entry under `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`; unchecking removes it cleanly. To uninstall, uncheck launch at startup, exit zFade, and delete `zFade.exe` and `zFade.ini`.

</details>

<details>
<summary>Does zFade require .NET, VC++ Redistributable, or internet access?</summary>

No. It is statically linked (`/MT`) against standard built-in Windows DLLs only, runs 100% offline, and sends no telemetry.

</details>

<details>
<summary>Does it run on macOS or Linux?</summary>

No. zFade relies directly on native Windows layered windows, DWM compositing, and Win32 APIs and targets Windows 10/11 x64 only.

</details>

## For developers

### Requirements

- Windows 10/11 x64
- Visual Studio 2022 with **Desktop development with C++** (MSVC x64 + Windows SDK)

### Build from source

```bat
git clone https://github.com/zJay26/zFade.git
cd zFade
build.bat
```

`build.bat` compiles with `/std:c++17 /O2 /GL /MT /W4` and links with `/LTCG /OPT:REF /OPT:ICF`, outputting a standalone `zFade.exe` in the repository root.

### Regression tests

Run `build.bat test` to build the release binary and run layout and Win32 tests in an isolated folder. The tests briefly show the real settings and overlay windows. They simulate time and input to verify preview, dismissal, timer resets and stats. For a physical multi-monitor check, move Settings across displays with different scaling and change the taskbar position, scaling or display connections during preview.

Windows CI builds and tests pushes to `main` and pull requests. To publish, the final commit message pushed to `main` must be exactly `release: vX.Y.Z` and match the executable version and changelog. The workflow publishes the tested binary with its SHA-256 checksum.

### Project layout

```text
zFade/
├── src/
│   ├── main.cpp          # Single-instance guard, message loop, lock/power/display hooks
│   ├── engine.cpp/.h     # Activity state machine, fullscreen detection, fade timing
│   ├── overlay.cpp/.h    # Multi-monitor PerMonitorV2 layered windows & GDI+ renderer
│   ├── settings_dlg.*    # Native Win32 3-tab Settings UI & live preview
│   ├── tray.cpp/.h       # Dynamic tray icons (active/resting/paused) & context menu
│   ├── config.cpp/.h     # Portable UTF-8 INI serializer, stats & startup registry helper
│   └── sound.cpp/.h      # Optional WinMM MCI audio playback
├── res/
│   ├── app.ico           # Multi-resolution Z-eye icon
│   ├── app.manifest      # PerMonitorV2 DPI & ComCtl32 v6 visual styles manifest
│   └── app.rc            # Embedded icon, manifest & PE version info
└── build.bat             # MSVC x64 single-file Release build script
```

## Join the project

- Found a bug? Use the [Bug report form](https://github.com/zJay26/zFade/issues/new/choose).
- Have a feature idea? Open a [Feature request](https://github.com/zJay26/zFade/issues/new/choose).
- Found a security issue? Report it privately via [Security Advisories](https://github.com/zJay26/zFade/security/advisories/new).

If zFade helps make your screen breaks calmer and less intrusive, consider leaving a Star.

## License

[MIT](./LICENSE) © zJay26
