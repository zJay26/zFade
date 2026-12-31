// Compile this test in a fresh directory (build.bat test). Only time and user
// input are simulated. The overlay, settings dialog, stats and INI are real.
#include "../src/engine.h"
#include "../src/overlay.h"
#include "../src/settings_dlg.h"
#include <shellapi.h>
#include <commctrl.h>
#include <cassert>
#include <cmath>
#include <fstream>
#include <iostream>

static ULONGLONG tick = 100000;
static DWORD lastInput = static_cast<DWORD>(tick);
static BOOL ReadInput(LASTINPUTINFO* input) {
    input->dwTime = lastInput;
    return TRUE;
}
#define GetTickCount64() tick
#define GetTickCount() static_cast<DWORD>(tick)
#define GetLastInputInfo ReadInput
#define GetCursorPos(point) (*(point) = POINT{})
#define GetAsyncKeyState(key) 0
#include "../src/engine.cpp"
#undef GetTickCount64
#undef GetTickCount
#undef GetLastInputInfo
#undef GetCursorPos
#undef GetAsyncKeyState

static void TestConfig(const std::wstring& path) {
    AppConfig cfg;
    AppStats stats;
    assert(!ConfigManager::Load(cfg, stats));
    assert(cfg.reminderMode == ReminderMode::Fullscreen);
    for (const auto* mode : {"", "reminder_mode=9", "reminder_mode=1oops"}) {
        std::ofstream out(path, std::ios::binary);
        out << "\xef\xbb\xbf[General]\r\nactivity_timeout_min=42\r\nmulti_monitor_mode=1\r\n"
            << mode << "\r\n[Content]\r\ncustom_text=中文\\n{time}\r\n[Stats]\r\nbreak_trail=101\r\n";
        out.close();
        cfg.reminderMode = ReminderMode::Corner;
        assert(ConfigManager::Load(cfg, stats));
        assert(cfg.reminderMode == ReminderMode::Fullscreen);
        assert(cfg.activityTimeoutMin == 42 && cfg.multiMonitorMode == MM_ALL_PRIMARY_CONTENT);
        assert(cfg.customText == L"中文\r\n{time}" && stats.breakTrail == "101");
    }
    cfg.reminderMode = ReminderMode::Corner;
    cfg.bgImageEnabled = true;
    cfg.bgImagePath = L"C:\\Pictures\\原图.jpg";
    cfg.offsetX = -540;
    assert(ConfigManager::Save(cfg, stats));
    AppConfig loaded;
    assert(ConfigManager::Load(loaded, stats));
    assert(loaded.reminderMode == ReminderMode::Corner);
    assert(loaded.bgImageEnabled && loaded.bgImagePath == cfg.bgImagePath);
    assert(loaded.offsetX == cfg.offsetX && loaded.multiMonitorMode == cfg.multiMonitorMode);
    assert(loaded.customText == cfg.customText && stats.breakTrail == "101");
    loaded.reminderMode = static_cast<ReminderMode>(99);
    loaded.Clamp();
    assert(loaded.reminderMode == ReminderMode::Fullscreen);
    loaded.ResetToDefaults();
    assert(loaded.reminderMode == ReminderMode::Fullscreen);
    std::cout << "PASS: defaults, legacy/invalid INI, UTF-8, round trip, stats\n";
}

static void TestSettings(HINSTANCE instance) {
    SettingsDialog dialog;
    assert(dialog.Initialize(instance));
    AppConfig saved;
    saved.bgImageEnabled = true;
    saved.offsetX = -240;
    bool preview = false, applied = false;
    dialog.onPreviewConfig = [&](const AppConfig& cfg) {
        assert(cfg.reminderMode == ReminderMode::Corner);
        assert(cfg.bgImageEnabled && cfg.offsetX == -240);
        preview = true;
    };
    dialog.onApplyConfig = [&](const AppConfig& cfg) { saved = cfg; applied = true; };
    dialog.Show(nullptr, saved);
    HWND window = dialog.GetHwnd();
    HWND page = FindWindowExW(window, nullptr, L"zFade_TabPageClass", nullptr);
    while (page && !GetDlgItem(page, 1120)) page = FindWindowExW(window, page, L"zFade_TabPageClass", nullptr);
    HWND combo = GetDlgItem(page, 1120);
    assert(combo && SendMessageW(combo, CB_GETCURSEL, 0, 0) == 0);
    SendMessageW(combo, CB_SETCURSEL, 1, 0);
    SendMessageW(page, WM_COMMAND, MAKEWPARAM(1120, CBN_SELCHANGE), reinterpret_cast<LPARAM>(combo));
    SetDlgItemTextW(page, 1110, L"0.75");
    RECT suggested{};
    assert(GetWindowRect(window, &suggested));
    UINT dpi = GetDpiForWindow(window) == 144 ? 96 : 144;
    SendMessageW(window, WM_DPICHANGED, MAKEWPARAM(dpi, dpi), reinterpret_cast<LPARAM>(&suggested));
    SendDlgItemMessageW(window, 1401, BM_CLICK, 0, 0);
    assert(preview && !applied && saved.reminderMode == ReminderMode::Fullscreen);
    SendDlgItemMessageW(window, 1405, BM_CLICK, 0, 0);
    assert(applied && saved.reminderMode == ReminderMode::Corner);
    assert(saved.bgImageEnabled && saved.offsetX == -240 && saved.fadeInSec == 0.75);
    dialog.Close();
    std::cout << "PASS: settings, unsaved preview and apply\n";
}

static BOOL CALLBACK Collect(HWND hwnd, LPARAM param) {
    wchar_t cls[80]{};
    GetClassNameW(hwnd, cls, 80);
    if (wcscmp(cls, L"zFade_OverlayWindowClass") == 0)
        reinterpret_cast<std::vector<HWND>*>(param)->push_back(hwnd);
    return TRUE;
}

static std::vector<HWND> Windows() {
    std::vector<HWND> result;
    EnumThreadWindows(GetCurrentThreadId(), Collect, reinterpret_cast<LPARAM>(&result));
    return result;
}

static BYTE CheckWindow(ReminderMode mode) {
    auto windows = Windows();
    assert(windows.size() == 1);
    HWND window = windows.front();
    assert(IsWindowVisible(window));
    constexpr DWORD flags = WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW;
    assert((GetWindowLongPtrW(window, GWL_EXSTYLE) & flags) == flags);
    assert(SendMessageW(window, WM_NCHITTEST, 0, 0) == HTTRANSPARENT);
    assert(SendMessageW(window, WM_MOUSEACTIVATE, 0, 0) == MA_NOACTIVATE);
    RECT rect{};
    MONITORINFO mi{ sizeof(MONITORINFO) };
    assert(GetWindowRect(window, &rect));
    assert(GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONULL), &mi));
    assert(mi.dwFlags & MONITORINFOF_PRIMARY);
    if (mode == ReminderMode::Corner) {
        const RECT& r = mi.rcWork;
        const auto box = PlaceCorner(r.left, r.top, r.right, r.bottom, GetDpiForWindow(window));
        assert(rect.left == box.x && rect.top == box.y);
        assert(rect.right == box.x + box.width && rect.bottom == box.y + box.height);
    } else {
        assert(EqualRect(&rect, &mi.rcMonitor));
    }
    BYTE alpha = 0;
    assert(GetLayeredWindowAttributes(window, nullptr, &alpha, nullptr));
    return alpha;
}

static void TestEngine(HINSTANCE instance) {
    AppConfig cfg;
    cfg.activityTimeoutMin = 1;
    cfg.autoBlockFullscreen = false;
    cfg.multiMonitorMode = MM_PRIMARY_ONLY;
    cfg.fadeInSec = 1.0;
    cfg.validBreakSec = 5;
    AppStats stats;
    OverlayManager overlay;
    assert(overlay.Initialize(instance, nullptr));
    FadeEngine engine(cfg, stats, overlay);
    engine.Initialize();
    auto step = [&](DWORD ms, bool input = false) {
        tick += ms;
        if (input) lastInput = static_cast<DWORD>(tick);
        engine.Tick();
    };
    step(0, true);
    step(10000);
    const int remaining = engine.GetRemainingWorkSeconds();
    assert(remaining == 50);
    AppConfig draft = cfg;
    draft.reminderMode = ReminderMode::Corner;
    draft.bgImageEnabled = draft.bgRandomImage = true;
    draft.customText = L"\r\n{time} " + std::wstring(500, L'长');
    engine.StartPreview(draft);
    step(500, true);
    assert(engine.GetState() == FadeState::FadingIn);
    const BYTE alpha = CheckWindow(ReminderMode::Corner);
    assert(alpha > 0 && alpha < 217);
    engine.OnDisplayChanged();
    assert(CheckWindow(ReminderMode::Corner) == alpha);
    step(500);
    assert(engine.GetState() == FadeState::Holding);
    step(100, true);
    assert(engine.GetState() == FadeState::FadingOut);
    engine.OnDisplayChanged();
    CheckWindow(ReminderMode::Corner);
    step(800);
    assert(Windows().empty() && engine.GetRemainingWorkSeconds() == remaining);
    assert(cfg.reminderMode == ReminderMode::Fullscreen && stats.breakTrail.empty());

    engine.ToggleFadeFromTray();
    step(1000);
    assert(CheckWindow(ReminderMode::Fullscreen) == 217);
    cfg.reminderMode = ReminderMode::Corner;
    cfg.maxOpacity = 100;
    engine.OnConfigChanged();
    assert(CheckWindow(ReminderMode::Corner) == 255);
    engine.ToggleFadeFromTray();
    assert(Windows().empty() && stats.breakTrail.empty());

    step(25000, true);
    step(25000);
    assert(engine.GetState() == FadeState::FadingIn);
    CheckWindow(ReminderMode::Corner);
    engine.ToggleFadeFromTray();
    assert(Windows().empty() && stats.breakTrail == "0" && engine.GetRemainingWorkSeconds() == 60);
    step(30000, true);
    step(30000);
    step(1000);
    step(4100, true);
    assert(engine.GetState() == FadeState::FadingOut && stats.breakTrail == "01");
    engine.ToggleFadeFromTray();
    assert(Windows().empty() && engine.GetRemainingWorkSeconds() == 60 && stats.breakTrail == "01");

    for (int i = 0; i < 12; ++i) {
        engine.ToggleManualFade();
        step(1000);
        engine.OnSessionLock(true);
        assert(Windows().empty());
        engine.OnSessionLock(false);
    }
    engine.ToggleManualFade();
    engine.OnPowerResume();
    assert(Windows().empty() && stats.breakTrail == "01");
    std::cout << "PASS: Win32 bounds, click-through, display refresh, fades, tray, timer, lock/resume\n";
}

int main() {
    std::cout << std::unitbuf;
    // Never touch an installed or existing configuration.
    const auto path = ConfigManager::GetConfigPath();
    assert(path == ConfigManager::GetExeDir() + L"\\zFade.ini");
    assert(GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES);
    TestConfig(path);
    INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_WIN95_CLASSES};
    assert(InitCommonControlsEx(&controls));
    ULONG_PTR token = 0;
    Gdiplus::GdiplusStartupInput startup;
    assert(Gdiplus::GdiplusStartup(&token, &startup, nullptr) == Gdiplus::Ok);
    TestSettings(GetModuleHandleW(nullptr));
    TestEngine(GetModuleHandleW(nullptr));
    Gdiplus::GdiplusShutdown(token);
    assert(DeleteFileW(path.c_str()));
}
