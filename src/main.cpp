#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commctrl.h>
#include <gdiplus.h>
#include <wtsapi32.h>
#include <shellapi.h>
#include <string>
#include <memory>

#include "config.h"
#include "overlay.h"
#include "engine.h"
#include "tray.h"
#include "settings_dlg.h"
#include "sound.h"

static const wchar_t* kMainClassName = L"zFade_MainHiddenWindowClass";
static const wchar_t* kSingleInstanceMutex = L"Local\\zFade_SingleInstance_Mutex_v1";
static constexpr UINT_PTR kTickTimerId = 1;
static constexpr UINT_PTR kTooltipTimerId = 2;

struct AppContext {
    HINSTANCE hInst = nullptr;
    HWND mainHwnd = nullptr;
    UINT wmTaskbarCreated = 0;
    UINT wmActivateExisting = 0;
    UINT currentTickInterval = 200;

    AppConfig config;
    AppStats stats;
    OverlayManager overlay;
    std::unique_ptr<FadeEngine> engine;
    TrayManager tray;
    SettingsDialog settingsDlg;

    void RefreshTrayStatus() {
        if (!engine) return;
        TrayIconKind kind = TrayIconKind::Active;
        FadeState st = engine->GetState();
        if (st == FadeState::FadingIn || st == FadeState::Holding) {
            kind = TrayIconKind::Resting;
        } else if (!engine->IsAutoFadeEffectivelyActive() || engine->IsFullscreenBlocked()) {
            kind = TrayIconKind::Paused;
        }
        tray.UpdateStatus(kind, engine->GetTooltipText());
    }

    void UpdateTickTimer(UINT desiredMs) {
        if (desiredMs != currentTickInterval) {
            currentTickInterval = desiredMs;
            SetTimer(mainHwnd, kTickTimerId, currentTickInterval, nullptr);
        }
    }

    void ApplyNewConfig(const AppConfig& newCfg) {
        bool oldStartup = config.runAtStartup;
        config = newCfg;
        config.Clamp();
        if (config.runAtStartup != oldStartup) {
            ConfigManager::SetRunAtStartup(config.runAtStartup);
        }
        ConfigManager::Save(config, stats);
        if (engine) {
            engine->OnConfigChanged();
        }
        RefreshTrayStatus();
    }
};

static LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
        return DefWindowProcW(hwnd, msg, wp, lp);
    }

    auto* app = reinterpret_cast<AppContext*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (!app) return DefWindowProcW(hwnd, msg, wp, lp);

    if (app->wmTaskbarCreated && msg == app->wmTaskbarCreated) {
        app->tray.RecreateIcon();
        app->RefreshTrayStatus();
        return 0;
    }
    if (app->wmActivateExisting && msg == app->wmActivateExisting) {
        app->settingsDlg.Show(hwnd, app->config);
        return 0;
    }

    switch (msg) {
        case WM_TIMER: {
            if (wp == kTickTimerId && app->engine) {
                UINT nextMs = app->engine->Tick();
                app->UpdateTickTimer(nextMs);
            } else if (wp == kTooltipTimerId) {
                app->RefreshTrayStatus();
            }
            return 0;
        }

        case WM_TRAYICON: {
            UINT uMsg = LOWORD(lp);
            if (uMsg == WM_LBUTTONUP) {
                if (app->engine) {
                    app->engine->ToggleFadeFromTray();
                    app->UpdateTickTimer(16);
                }
            } else if (uMsg == WM_RBUTTONUP || uMsg == WM_CONTEXTMENU) {
                if (app->engine) {
                    app->tray.ShowContextMenu(hwnd, *app->engine);
                }
            }
            return 0;
        }

        case WM_COMMAND: {
            switch (LOWORD(wp)) {
                case IDM_TOGGLE_FADE:
                    if (app->engine) {
                        app->engine->ToggleManualFade();
                        app->UpdateTickTimer(16);
                    }
                    return 0;
                case IDM_AUTO_FADE:
                    if (app->engine) {
                        bool next = !app->engine->IsAutoFadeEffectivelyActive();
                        app->engine->SetAutoFadeEnabled(next);
                    }
                    return 0;
                case IDM_PAUSE_30M:
                    if (app->engine) app->engine->PauseForMinutes(30);
                    return 0;
                case IDM_PAUSE_1H:
                    if (app->engine) app->engine->PauseForMinutes(60);
                    return 0;
                case IDM_PAUSE_2H:
                    if (app->engine) app->engine->PauseForMinutes(120);
                    return 0;
                case IDM_PAUSE_TODAY:
                    if (app->engine) app->engine->PauseUntilMidnight();
                    return 0;
                case IDM_RESUME_PAUSE:
                    if (app->engine) app->engine->ResumeFromPause();
                    return 0;
                case IDM_RESET_TIMER:
                    if (app->engine) app->engine->ResetWorkTimer();
                    return 0;
                case IDM_STARTUP: {
                    bool next = !ConfigManager::IsRunAtStartupEnabled();
                    if (ConfigManager::SetRunAtStartup(next)) {
                        app->config.runAtStartup = next;
                        ConfigManager::Save(app->config, app->stats);
                    }
                    return 0;
                }
                case IDM_SETTINGS:
                    app->config.runAtStartup = ConfigManager::IsRunAtStartupEnabled();
                    app->settingsDlg.Show(hwnd, app->config);
                    return 0;
                case IDM_OPEN_CONFIG_DIR: {
                    std::wstring dir = ConfigManager::GetConfigDir();
                    ShellExecuteW(hwnd, L"open", dir.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
                    return 0;
                }
                case IDM_ABOUT: {
                    std::wstring msgText =
                        L"zFade 1.1.0  by zJay\n"
                        L"轻量级 Windows 原生单文件护眼渐隐休息提醒工具\n\n"
                        L"支持全屏遮罩和右下角轻量提醒，可在「常规与计时」中切换。\n"
                        L"• 通过键鼠关闭自动提醒后即重置完整工作计时，不再短时间内重复弹出\n"
                        L"• 完整支持遮罩内容自定义（时钟/日期/多行文案/随机轮播/动态变量/字体排版/背景图）\n\n"
                        L"当前配置文件位置：\n" + ConfigManager::GetConfigPath();
                    MessageBoxW(hwnd, msgText.c_str(), L"关于 zFade", MB_OK | MB_ICONINFORMATION);
                    return 0;
                }
                case IDM_EXIT:
                    DestroyWindow(hwnd);
                    return 0;
            }
            break;
        }

        case WM_SETTINGCHANGE:
            if (wp != SPI_SETWORKAREA) break;
            [[fallthrough]];
        case WM_DISPLAYCHANGE:
        case WM_DPICHANGED:
        case WM_OVERLAY_DPI_CHANGED:
            if (app->engine) app->engine->OnDisplayChanged();
            return 0;

        case WM_WTSSESSION_CHANGE:
            if (app->engine) {
                if (wp == WTS_SESSION_LOCK) {
                    app->engine->OnSessionLock(true);
                } else if (wp == WTS_SESSION_UNLOCK) {
                    app->engine->OnSessionLock(false);
                }
            }
            return 0;

        case WM_POWERBROADCAST:
            if (wp == PBT_APMSUSPEND || wp == PBT_APMRESUMEAUTOMATIC || wp == PBT_APMRESUMESUSPEND) {
                if (app->engine) app->engine->OnPowerResume();
            }
            return TRUE;

        case WM_DESTROY:
            KillTimer(hwnd, kTickTimerId);
            KillTimer(hwnd, kTooltipTimerId);
            WTSUnRegisterSessionNotification(hwnd);
            app->settingsDlg.Close();
            if (app->engine) app->engine->StopOverlayImmediate();
            app->tray.Shutdown();
            app->overlay.Shutdown();
            ConfigManager::Save(app->config, app->stats);
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProcW(hwnd, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int) {
    UINT wmActivate = RegisterWindowMessageW(L"zFade_ActivateSettings_Msg");

    // Enforce single instance
    HANDLE hMutex = CreateMutexW(nullptr, TRUE, kSingleInstanceMutex);
    if (hMutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND existing = FindWindowW(kMainClassName, nullptr);
        if (existing) {
            PostMessageW(existing, wmActivate, 0, 0);
        }
        CloseHandle(hMutex);
        return 0;
    }

    // Initialize Common Controls v6
    INITCOMMONCONTROLSEX icc{ sizeof(icc), ICC_WIN95_CLASSES | ICC_TAB_CLASSES | ICC_UPDOWN_CLASS | ICC_BAR_CLASSES };
    InitCommonControlsEx(&icc);

    // Initialize GDI+
    Gdiplus::GdiplusStartupInput gdipIn;
    ULONG_PTR gdipToken = 0;
    if (Gdiplus::GdiplusStartup(&gdipToken, &gdipIn, nullptr) != Gdiplus::Ok) {
        if (hMutex) CloseHandle(hMutex);
        return 1;
    }

    {
        AppContext app;
        app.hInst = hInst;
        app.wmTaskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");
        app.wmActivateExisting = wmActivate;

        bool loadedExisting = ConfigManager::Load(app.config, app.stats);
        if (!loadedExisting) {
            ConfigManager::Save(app.config, app.stats);
        }

        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = MainWndProc;
        wc.hInstance = hInst;
        wc.lpszClassName = kMainClassName;
        if (!RegisterClassExW(&wc)) {
            Gdiplus::GdiplusShutdown(gdipToken);
            if (hMutex) CloseHandle(hMutex);
            return 1;
        }

        app.mainHwnd = CreateWindowExW(
            0, kMainClassName, L"zFade",
            WS_OVERLAPPED, 0, 0, 0, 0,
            nullptr, nullptr, hInst, &app);

        if (!app.mainHwnd) {
            Gdiplus::GdiplusShutdown(gdipToken);
            if (hMutex) CloseHandle(hMutex);
            return 1;
        }

        WTSRegisterSessionNotification(app.mainHwnd, NOTIFY_FOR_THIS_SESSION);

        app.overlay.Initialize(hInst, app.mainHwnd);
        app.engine = std::make_unique<FadeEngine>(app.config, app.stats, app.overlay);
        app.engine->onStateOrIconChanged = [&app]() { app.RefreshTrayStatus(); };
        app.engine->Initialize();

        app.tray.Initialize(app.mainHwnd);
        app.RefreshTrayStatus();

        app.settingsDlg.Initialize(hInst);
        app.settingsDlg.onApplyConfig = [&app](const AppConfig& newCfg) {
            app.ApplyNewConfig(newCfg);
        };
        app.settingsDlg.onPreviewConfig = [&app](const AppConfig& previewCfg) {
            if (app.engine) {
                app.engine->StartPreview(previewCfg);
                app.UpdateTickTimer(16);
            }
        };

        SetTimer(app.mainHwnd, kTickTimerId, app.currentTickInterval, nullptr);
        SetTimer(app.mainHwnd, kTooltipTimerId, 1000, nullptr);

        // On very first run (fresh config), open Settings so the user immediately sees it's running & can customize
        if (!loadedExisting) {
            app.settingsDlg.Show(app.mainHwnd, app.config);
        }

        MSG msg{};
        while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
            if (app.settingsDlg.IsOpen() && IsDialogMessageW(app.settingsDlg.GetHwnd(), &msg)) {
                continue;
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    Gdiplus::GdiplusShutdown(gdipToken);
    if (hMutex) {
        ReleaseMutex(hMutex);
        CloseHandle(hMutex);
    }
    return 0;
}
