#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <string>
#include <vector>

// Multi-monitor behavior modes
enum MultiMonitorMode {
    MM_ALL_WITH_CONTENT = 0,     // Fade all monitors, draw content on all
    MM_ALL_PRIMARY_CONTENT = 1,  // Fade all monitors, draw content on primary only
    MM_PRIMARY_ONLY = 2          // Only fade primary monitor
};

// Background image fit modes (matches FadeTop)
enum BgImageMode {
    BG_FILL = 0,
    BG_FIT = 1,
    BG_STRETCH = 2,
    BG_TILE = 3,
    BG_CENTER = 4
};

// Clock display formats
enum ClockFormat {
    CLK_24H = 0,        // HH:MM
    CLK_24H_SEC = 1,    // HH:MM:SS
    CLK_12H = 2,        // h:MM AM/PM
    CLK_12H_SEC = 3     // h:MM:SS AM/PM
};

// 9-grid content alignment
enum ContentAlign {
    ALIGN_TOP_LEFT = 0,
    ALIGN_TOP_CENTER = 1,
    ALIGN_TOP_RIGHT = 2,
    ALIGN_MID_LEFT = 3,
    ALIGN_CENTER = 4,
    ALIGN_MID_RIGHT = 5,
    ALIGN_BOT_LEFT = 6,
    ALIGN_BOT_CENTER = 7,
    ALIGN_BOT_RIGHT = 8
};

struct AppConfig {
    // General & Timing
    bool autoFadeEnabled = true;
    int activityTimeoutMin = 15;     // Continuous work minutes before fade
    int idleTimeoutMin = 5;          // Idle minutes that auto-reset work timer
    int validBreakSec = 20;          // Seconds needed to count as valid break in Health Index
    bool autoBlockFullscreen = true; // Pause auto-fade when fullscreen app runs
    double fadeInSec = 3.0;          // Smooth fade-in duration (seconds)
    double fadeOutSec = 0.6;         // Smooth fade-out duration (seconds)
    int multiMonitorMode = MM_ALL_WITH_CONTENT;

    // Appearance
    int maxOpacity = 85;             // 10..100 (%)
    COLORREF bgColor = RGB(0, 128, 64);     // Classic FadeTop soothing green (#008040)
    COLORREF fgColor = RGB(255, 255, 255);  // Crisp white (#FFFFFF)
    bool textShadow = true;
    bool bgImageEnabled = false;
    bool bgRandomImage = false;
    std::wstring bgImagePath;
    int bgImageMode = BG_FILL;

    // Overlay Content Customization
    bool showClock = true;
    int clockFormat = CLK_24H;
    bool showDate = false;
    bool showCustomText = true;
    std::wstring customText = L"休息一下，远眺放松双眼";
    bool randomTextLine = false;     // Pick one random non-empty line on each fade-in
    bool showBreakTimer = true;      // Show break elapsed time & progress bar
    bool showHealthIndex = true;     // Show FadeTop Break Trail boxes & Health Index %
    std::wstring fontName = L"Microsoft YaHei UI";
    int clockFontSize = 72;          // pt (20..180)
    int textFontSize = 24;           // pt (10..96)
    int contentAlign = ALIGN_CENTER;
    int offsetX = 0;
    int offsetY = 0;

    // Sound
    bool soundEnabled = false;
    std::wstring soundFile;
    int soundVolume = 50;            // 0..100

    // Startup (synced with Registry HKCU\...\Run)
    bool runAtStartup = false;

    void ResetToDefaults();
    void Clamp();
};

struct AppStats {
    std::string breakTrail;  // Up to 20 chars: '1' = valid break, '0' = dismissed early
    int totalTaken = 0;
    int totalSkipped = 0;
    std::wstring todayDate;  // YYYY-MM-DD
    int todayBreaks = 0;

    void EnsureToday();
    void RecordBreak(bool validBreak);
    int GetHealthIndex() const; // 0..100
};

class ConfigManager {
public:
    static std::wstring GetExeDir();
    static std::wstring GetExePath();
    static std::wstring GetConfigPath();
    static std::wstring GetConfigDir();

    static bool Load(AppConfig& cfg, AppStats& stats);
    static bool Save(const AppConfig& cfg, const AppStats& stats);

    static bool IsRunAtStartupEnabled();
    static bool SetRunAtStartup(bool enable);

    // UTF-8 <-> UTF-16 helpers
    static std::string WideToUtf8(const std::wstring& w);
    static std::wstring Utf8ToWide(const std::string& s);
    static std::wstring ColorToHex(COLORREF c);
    static COLORREF HexToColor(const std::wstring& hex, COLORREF fallback);
};
