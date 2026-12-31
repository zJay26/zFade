#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <gdiplus.h>
#include <vector>
#include <memory>
#include <string>
#include "config.h"

constexpr UINT WM_OVERLAY_DPI_CHANGED = WM_APP + 102;

class OverlayManager {
public:
    OverlayManager();
    ~OverlayManager();

    bool Initialize(HINSTANCE hInst, HWND eventTarget);
    void Shutdown();

    void PrepareSession(const AppConfig& cfg, const AppStats& stats, bool pickNewMedia);
    void RenderContent(const AppConfig& cfg, const AppStats& stats, int breakElapsedSec);
    void ShowAll(BYTE initialAlpha);
    void SetAlpha(BYTE alpha);
    void HideAll();

    bool IsOverlayWindow(HWND hwnd) const;

private:
    struct MonitorOverlay {
        HWND hwnd = nullptr;
        RECT rect{};
        UINT dpi = 96;
        bool isPrimary = false;
        HWND eventTarget = nullptr;

        // Cached surface bitmaps
        HDC memDC = nullptr;
        HBITMAP memBmp = nullptr;
        HBITMAP oldBmp = nullptr;
        int bmpW = 0;
        int bmpH = 0;

        // Pre-rendered static background cache (solid color + scaled wallpaper)
        std::unique_ptr<Gdiplus::Bitmap> bgCache;
    };

    void RebuildMonitors(const AppConfig& cfg);
    void DestroyMonitors();
    void EnsureSurface(MonitorOverlay& m);
    void ReleaseSurface(MonitorOverlay& m);
    void RebuildBackgroundCaches(const AppConfig& cfg);
    void DrawBackgroundToGraphics(Gdiplus::Graphics& g, int w, int h, const AppConfig& cfg, Gdiplus::Image* img);
    void RenderCorner(Gdiplus::Graphics& g, const MonitorOverlay& m, const AppConfig& cfg,
                      const AppStats& stats, int breakElapsedSec) const;
    void RenderMonitor(MonitorOverlay& m, const AppConfig& cfg, const AppStats& stats, int breakElapsedSec);

    std::wstring PickBackgroundImagePath(const AppConfig& cfg, bool pickNew);
    std::wstring PickCustomTextTemplate(const AppConfig& cfg, bool pickNew);
    std::wstring FormatClock(int clockFormat) const;
    std::wstring FormatDate() const;
    std::wstring ExpandTemplate(const std::wstring& tpl, const AppConfig& cfg, const AppStats& stats, int breakElapsedSec) const;

    static LRESULT CALLBACK OverlayWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    static BOOL CALLBACK MonitorEnumProc(HMONITOR hMon, HDC hdc, LPRECT lprc, LPARAM data);
    static UINT QueryMonitorDpi(HMONITOR hMon);

    HWND m_eventTarget = nullptr;
    HINSTANCE m_hInst = nullptr;
    ATOM m_wndClass = 0;
    std::vector<std::unique_ptr<MonitorOverlay>> m_monitors;

    // Session media state
    std::wstring m_selectedImagePath;
    std::wstring m_lastImagePath;
    std::wstring m_selectedTextTemplate;
    int m_lastRandomLineIdx = -1;
};
