#include "tray.h"
#include "engine.h"
#include <gdiplus.h>
#include <algorithm>

using namespace Gdiplus;

TrayManager::TrayManager() = default;

TrayManager::~TrayManager() {
    Shutdown();
}

HICON TrayManager::CreateVectorIcon(TrayIconKind kind, int sizePx) {
    Bitmap bmp(sizePx, sizePx, PixelFormat32bppARGB);
    Graphics g(&bmp);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(PixelOffsetModeHighQuality);
    g.Clear(Color(0, 0, 0, 0));

    REAL pad = (REAL)sizePx * 0.06f;
    REAL d = (REAL)sizePx - pad * 2.0f;

    Color cTop, cBot;
    if (kind == TrayIconKind::Active) {
        cTop = Color(255, 42, 196, 114);
        cBot = Color(255, 10, 122, 66);
    } else if (kind == TrayIconKind::Resting) {
        cTop = Color(255, 72, 224, 198);
        cBot = Color(255, 16, 152, 138);
    } else {
        cTop = Color(255, 148, 156, 164);
        cBot = Color(255, 96, 103, 110);
    }

    LinearGradientBrush bgBrush(
        PointF(0.0f, pad),
        PointF(0.0f, pad + d),
        cTop, cBot);
    g.FillEllipse(&bgBrush, pad, pad, d, d);

    // Subtle crisp outer rim
    Pen rimPen(Color(90, 255, 255, 255), std::max(1.0f, sizePx * 0.04f));
    g.DrawEllipse(&rimPen, pad + 0.5f, pad + 0.5f, d - 1.0f, d - 1.0f);

    if (kind == TrayIconKind::Paused) {
        // Two vertical white pause bars
        SolidBrush white(Color(245, 255, 255, 255));
        REAL bw = sizePx * 0.13f;
        REAL bh = sizePx * 0.44f;
        REAL by = (sizePx - bh) * 0.5f;
        REAL gap = sizePx * 0.12f;
        REAL x1 = sizePx * 0.5f - gap * 0.5f - bw;
        REAL x2 = sizePx * 0.5f + gap * 0.5f;
        g.FillRectangle(&white, x1, by, bw, bh);
        g.FillRectangle(&white, x2, by, bw, bh);
    } else if (kind == TrayIconKind::Resting) {
        // Gentle open eye / glowing inner circle
        Pen ringPen(Color(245, 255, 255, 255), std::max(1.8f, sizePx * 0.095f));
        REAL inner = sizePx * 0.44f;
        REAL off = (sizePx - inner) * 0.5f;
        g.DrawEllipse(&ringPen, off, off, inner, inner);
    } else {
        // Stylized soft fading leaf / crescent arc (FadeTop homage)
        Pen arcPen(Color(245, 255, 255, 255), std::max(1.8f, sizePx * 0.095f));
        arcPen.SetStartCap(LineCapRound);
        arcPen.SetEndCap(LineCapRound);
        REAL r = sizePx * 0.50f;
        REAL off = (sizePx - r) * 0.5f;
        g.DrawArc(&arcPen, off, off, r, r, 210.0f, 220.0f);

        // Soft glowing center dot
        SolidBrush dot(Color(245, 255, 255, 255));
        REAL ds = sizePx * 0.16f;
        g.FillEllipse(&dot, (sizePx - ds) * 0.5f, (sizePx - ds) * 0.5f, ds, ds);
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

    m_iconActive = CreateVectorIcon(TrayIconKind::Active, iconSize);
    m_iconPaused = CreateVectorIcon(TrayIconKind::Paused, iconSize);
    m_iconResting = CreateVectorIcon(TrayIconKind::Resting, iconSize);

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
