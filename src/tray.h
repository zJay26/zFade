#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>
#include <string>

constexpr UINT WM_TRAYICON = WM_APP + 101;

// Tray menu command IDs
enum TrayMenuCmd : UINT {
    IDM_TOGGLE_FADE = 40001,
    IDM_AUTO_FADE = 40002,
    IDM_PAUSE_30M = 40003,
    IDM_PAUSE_1H = 40004,
    IDM_PAUSE_2H = 40005,
    IDM_PAUSE_TODAY = 40006,
    IDM_RESUME_PAUSE = 40007,
    IDM_RESET_TIMER = 40008,
    IDM_SETTINGS = 40009,
    IDM_OPEN_CONFIG_DIR = 40010,
    IDM_ABOUT = 40011,
    IDM_EXIT = 40012,
    IDM_STARTUP = 40013
};

enum class TrayIconKind {
    Active = 0,
    Paused,
    Resting
};

class FadeEngine;

class TrayManager {
public:
    TrayManager();
    ~TrayManager();

    bool Initialize(HWND mainHwnd);
    void Shutdown();
    void RecreateIcon();

    void UpdateStatus(TrayIconKind kind, const std::wstring& tooltip);
    void ShowContextMenu(HWND mainHwnd, const FadeEngine& engine);

    static HICON CreateStatusIcon(TrayIconKind kind, int sizePx);

private:
    HWND m_hwnd = nullptr;
    NOTIFYICONDATAW m_nid{};
    bool m_added = false;

    HICON m_iconActive = nullptr;
    HICON m_iconPaused = nullptr;
    HICON m_iconResting = nullptr;

    TrayIconKind m_currentKind = TrayIconKind::Active;
    std::wstring m_currentTip;
};
