#include "tray.h"
#include "engine.h"
#include "../res/resource.h"
#include <gdiplus.h>
#include <algorithm>

using namespace Gdiplus;

TrayManager::TrayManager() = default;

TrayManager::~TrayManager() {
    Shutdown();
}

HICON TrayManager::CreateStatusIcon(TrayIconKind kind, int sizePx) {
    if (kind == TrayIconKind::Active) {
        return static_cast<HICON>(LoadImageW(
            GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDI_ZFADE),
            IMAGE_ICON, sizePx, sizePx, LR_DEFAULTCOLOR));
    }

    Bitmap bmp(sizePx, sizePx, PixelFormat32bppARGB);
    Graphics g(&bmp);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(PixelOffsetModeHighQuality);
    g.Clear(Color(0, 0, 0, 0));
    const REAL scale = static_cast<REAL>(sizePx) / 32.0f;
    g.ScaleTransform(scale, scale);

    const bool resting = kind == TrayIconKind::Resting;
    SolidBrush tileColor(resting ? Color(14, 59, 87) : Color(53, 64, 75));
    SolidBrush eyeColor(resting ? Color(132, 228, 242) : Color(171, 182, 194));
    GraphicsPath tile;
    tile.AddArc(1.25f, 1.50f, 13.0f, 13.0f, 180.0f, 90.0f);
    tile.AddArc(17.75f, 1.50f, 13.0f, 13.0f, 270.0f, 90.0f);
    tile.AddArc(17.75f, 17.50f, 13.0f, 13.0f, 0.0f, 90.0f);
    tile.AddArc(1.25f, 17.50f, 13.0f, 13.0f, 90.0f, 90.0f);
    tile.CloseFigure();
    g.FillPath(&tileColor, &tile);

    GraphicsPath eye;
    eye.AddBezier(3.6f, 16.4f, 12.0f, 6.0f, 20.0f, 6.0f, 28.4f, 16.4f);
    eye.AddBezier(28.4f, 16.4f, 20.0f, 26.5f, 12.0f, 26.5f, 3.6f, 16.4f);
    eye.CloseFigure();
    g.FillPath(&eyeColor, &eye);

    const PointF z[] = {
        {11.2f, 12.2f}, {21.8f, 12.2f}, {16.0f, 18.9f}, {22.2f, 18.9f},
        {20.8f, 20.9f}, {10.3f, 20.9f}, {16.4f, 14.2f}, {10.0f, 14.2f},
    };
    g.FillPolygon(&tileColor, z, static_cast<INT>(std::size(z)));

    // The badge shape distinguishes the states at 16 px and without color.
    g.FillEllipse(&tileColor, 19.0f, 19.0f, 13.0f, 13.0f);
    SolidBrush badge(resting ? Color(145, 232, 246) : Color(224, 231, 239));
    g.FillEllipse(&badge, 20.0f, 20.0f, 11.5f, 11.5f);
    if (resting) {
        g.FillEllipse(&tileColor, 22.0f, 22.1f, 7.2f, 7.2f);
        g.FillEllipse(&badge, 24.6f, 21.1f, 6.1f, 6.1f);
    } else {
        g.FillRectangle(&tileColor, 23.0f, 22.5f, 2.0f, 6.5f);
        g.FillRectangle(&tileColor, 26.5f, 22.5f, 2.0f, 6.5f);
    }

    HICON hIcon = nullptr;
    bmp.GetHICON(&hIcon);
    return hIcon;
}

bool TrayManager::Initialize(HWND mainHwnd) {
    m_hwnd = mainHwnd;
    int iconSize = GetSystemMetrics(SM_CXSMICON);
    if (iconSize < 16) iconSize = 16;
    if (iconSize < 32) iconSize = 32; // Render crisp 32px icon so Windows scales down cleanly

    m_iconActive = CreateStatusIcon(TrayIconKind::Active, iconSize);
    m_iconPaused = CreateStatusIcon(TrayIconKind::Paused, iconSize);
    m_iconResting = CreateStatusIcon(TrayIconKind::Resting, iconSize);

    m_nid = {};
    m_nid.cbSize = sizeof(NOTIFYICONDATAW);
    m_nid.hWnd = m_hwnd;
    m_nid.uID = 1;
    m_nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    m_nid.uCallbackMessage = WM_TRAYICON;
    m_nid.hIcon = m_iconActive;
    wcscpy_s(m_nid.szTip, L"zFade");

    m_added = Shell_NotifyIconW(NIM_ADD, &m_nid) != FALSE;
    return m_added;
}

void TrayManager::RecreateIcon() {
    if (!m_hwnd) return;
    m_added = Shell_NotifyIconW(NIM_ADD, &m_nid) != FALSE;
}

void TrayManager::Shutdown() {
    if (m_added) {
        Shell_NotifyIconW(NIM_DELETE, &m_nid);
        m_added = false;
    }
    if (m_iconActive) { DestroyIcon(m_iconActive); m_iconActive = nullptr; }
    if (m_iconPaused) { DestroyIcon(m_iconPaused); m_iconPaused = nullptr; }
    if (m_iconResting) { DestroyIcon(m_iconResting); m_iconResting = nullptr; }
}

void TrayManager::UpdateStatus(TrayIconKind kind, const std::wstring& tooltip) {
    if (!m_added) return;
    if (kind == m_currentKind && tooltip == m_currentTip) return;

    m_currentKind = kind;
    m_currentTip = tooltip;

    if (kind == TrayIconKind::Active) m_nid.hIcon = m_iconActive;
    else if (kind == TrayIconKind::Resting) m_nid.hIcon = m_iconResting;
    else m_nid.hIcon = m_iconPaused;

    std::wstring trimmed = tooltip;
    if (trimmed.size() >= std::size(m_nid.szTip)) {
        trimmed.resize(std::size(m_nid.szTip) - 1);
    }
    wcscpy_s(m_nid.szTip, trimmed.c_str());

    m_nid.uFlags = NIF_ICON | NIF_TIP;
    Shell_NotifyIconW(NIM_MODIFY, &m_nid);
}

void TrayManager::ShowContextMenu(HWND mainHwnd, const FadeEngine& engine) {
    HMENU hMenu = CreatePopupMenu();
    if (!hMenu) return;

    bool isVisible = (engine.GetState() == FadeState::FadingIn || engine.GetState() == FadeState::Holding);
    AppendMenuW(hMenu, MF_STRING, IDM_TOGGLE_FADE, isVisible ? L"隐藏遮罩" : L"立即显示遮罩");
    SetMenuDefaultItem(hMenu, IDM_TOGGLE_FADE, FALSE);

    UINT autoFlags = MF_STRING | (engine.IsAutoFadeEffectivelyActive() ? MF_CHECKED : MF_UNCHECKED);
    AppendMenuW(hMenu, autoFlags, IDM_AUTO_FADE, L"启用自动休息提醒");

    // Pause submenu
    HMENU hPauseMenu = CreatePopupMenu();
    if (hPauseMenu) {
        if (engine.IsTemporarilyPaused()) {
            AppendMenuW(hPauseMenu, MF_STRING, IDM_RESUME_PAUSE, L"立即恢复提醒");
            AppendMenuW(hPauseMenu, MF_SEPARATOR, 0, nullptr);
        }
        AppendMenuW(hPauseMenu, MF_STRING, IDM_PAUSE_30M, L"暂停 30 分钟");
        AppendMenuW(hPauseMenu, MF_STRING, IDM_PAUSE_1H, L"暂停 1 小时");
        AppendMenuW(hPauseMenu, MF_STRING, IDM_PAUSE_2H, L"暂停 2 小时");
        AppendMenuW(hPauseMenu, MF_STRING, IDM_PAUSE_TODAY, L"今日暂停");
        AppendMenuW(hMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(hPauseMenu),
                    engine.IsTemporarilyPaused() ? L"临时暂停（已暂停）" : L"临时暂停");
    }

    AppendMenuW(hMenu, MF_STRING, IDM_RESET_TIMER, L"重置当前工作计时");
    UINT startupFlags = MF_STRING | (ConfigManager::IsRunAtStartupEnabled() ? MF_CHECKED : MF_UNCHECKED);
    AppendMenuW(hMenu, startupFlags, IDM_STARTUP, L"开机自动启动");
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hMenu, MF_STRING, IDM_SETTINGS, L"设置...");
    AppendMenuW(hMenu, MF_STRING, IDM_OPEN_CONFIG_DIR, L"打开配置所在目录");
    AppendMenuW(hMenu, MF_STRING, IDM_ABOUT, L"关于 zFade");
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hMenu, MF_STRING, IDM_EXIT, L"退出");

    POINT pt{};
    GetCursorPos(&pt);
    SetForegroundWindow(mainHwnd);
    TrackPopupMenu(hMenu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, 0, mainHwnd, nullptr);
    PostMessageW(mainHwnd, WM_NULL, 0, 0);
    DestroyMenu(hMenu);
}
