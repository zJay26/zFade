#include "overlay.h"
#include <algorithm>
#include <random>
#include <cmath>
#include <cstdio>
#include <cwctype>

using namespace Gdiplus;

static const wchar_t* kOverlayClassName = L"zFade_OverlayWindowClass";

static std::mt19937& GetRng() {
    static std::mt19937 rng{ std::random_device{}() };
    return rng;
}

OverlayManager::OverlayManager() = default;

OverlayManager::~OverlayManager() {
    Shutdown();
}

UINT OverlayManager::QueryMonitorDpi(HMONITOR hMon) {
    using GetDpiForMonitorFn = HRESULT(WINAPI*)(HMONITOR, int, UINT*, UINT*);
    static GetDpiForMonitorFn fn = nullptr;
    static bool tried = false;
    if (!tried) {
        tried = true;
        HMODULE hShcore = LoadLibraryW(L"Shcore.dll");
        if (hShcore) {
            fn = reinterpret_cast<GetDpiForMonitorFn>(GetProcAddress(hShcore, "GetDpiForMonitor"));
        }
    }
    if (fn) {
        UINT dpiX = 96, dpiY = 96;
        if (SUCCEEDED(fn(hMon, 0 /*MDT_EFFECTIVE_DPI*/, &dpiX, &dpiY)) && dpiX >= 72) {
            return dpiX;
        }
    }
    HDC hdc = GetDC(nullptr);
    UINT dpi = hdc ? (UINT)GetDeviceCaps(hdc, LOGPIXELSX) : 96;
    if (hdc) ReleaseDC(nullptr, hdc);
    return dpi >= 72 ? dpi : 96;
}

bool OverlayManager::Initialize(HINSTANCE hInst, HWND eventTarget) {
    m_eventTarget = eventTarget;
    m_hInst = hInst;
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = OverlayWndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = kOverlayClassName;
    m_wndClass = RegisterClassExW(&wc);
    if (!m_wndClass) return false;

    return true;
}

void OverlayManager::Shutdown() {
    DestroyMonitors();
    if (m_wndClass && m_hInst) {
        UnregisterClassW(kOverlayClassName, m_hInst);
        m_wndClass = 0;
    }
}

void OverlayManager::ReleaseSurface(MonitorOverlay& m) {
    m.bgCache.reset();
    if (m.memDC) {
        if (m.oldBmp) SelectObject(m.memDC, m.oldBmp);
        if (m.memBmp) DeleteObject(m.memBmp);
        DeleteDC(m.memDC);
        m.memDC = nullptr;
        m.memBmp = nullptr;
        m.oldBmp = nullptr;
        m.bmpW = 0;
        m.bmpH = 0;
    }
}

void OverlayManager::DestroyMonitors() {
    for (auto& m : m_monitors) {
        ReleaseSurface(*m);
        if (m->hwnd) {
            DestroyWindow(m->hwnd);
            m->hwnd = nullptr;
        }
    }
    m_monitors.clear();
}

struct MonitorInfo {
    RECT screen;
    RECT work;
    UINT dpi;
    bool primary;
};

BOOL CALLBACK OverlayManager::MonitorEnumProc(HMONITOR hMon, HDC, LPRECT, LPARAM data) {
    auto& list = *reinterpret_cast<std::vector<MonitorInfo>*>(data);
    MONITORINFO mi{ sizeof(MONITORINFO) };
    if (GetMonitorInfoW(hMon, &mi)) {
        list.push_back({mi.rcMonitor, mi.rcWork, QueryMonitorDpi(hMon),
                        (mi.dwFlags & MONITORINFOF_PRIMARY) != 0});
    }
    return TRUE;
}

void OverlayManager::RebuildMonitors(const AppConfig& cfg) {
    DestroyMonitors();
    std::vector<MonitorInfo> list;
    EnumDisplayMonitors(nullptr, nullptr, MonitorEnumProc, reinterpret_cast<LPARAM>(&list));
    if (list.empty()) {
        RECT screen{0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)};
        RECT work = screen;
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
        list.push_back({screen, work, 96u, true});
    }

    for (const auto& info : list) {
        if (!ShowsReminder(cfg.reminderMode, cfg.multiMonitorMode, info.primary)) continue;
        auto m = std::make_unique<MonitorOverlay>();
        m->dpi = info.dpi;
        m->isPrimary = info.primary;
        m->eventTarget = m_eventTarget;
        m->rect = info.screen;
        if (cfg.reminderMode == ReminderMode::Corner) {
            const RECT& r = info.work;
            const auto box = PlaceCorner(r.left, r.top, r.right, r.bottom, m->dpi);
            m->rect = {box.x, box.y, box.x + box.width, box.y + box.height};
        }
        const int w = m->rect.right - m->rect.left;
        const int h = m->rect.bottom - m->rect.top;
        if (w <= 0 || h <= 0) continue;

        DWORD exStyle = WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
        m->hwnd = CreateWindowExW(exStyle, kOverlayClassName, L"", WS_POPUP,
                                  m->rect.left, m->rect.top, w, h,
                                  nullptr, nullptr, m_hInst, m.get());
        if (!m->hwnd) continue;
        SetLayeredWindowAttributes(m->hwnd, 0, 0, LWA_ALPHA);
        if (cfg.reminderMode == ReminderMode::Corner) {
            const int d = MulDiv(24, m->dpi, 96);
            HRGN corners = CreateRoundRectRgn(0, 0, w + 1, h + 1, d, d);
            if (corners && !SetWindowRgn(m->hwnd, corners, FALSE)) DeleteObject(corners);
        }
        m_monitors.push_back(std::move(m));
    }
}

void OverlayManager::EnsureSurface(MonitorOverlay& m) {
    if (m.memDC) return;
    const int w = m.rect.right - m.rect.left;
    const int h = m.rect.bottom - m.rect.top;
    HDC screenDC = GetDC(nullptr);
    if (!screenDC) return;
    m.memDC = CreateCompatibleDC(screenDC);
    if (m.memDC) m.memBmp = CreateCompatibleBitmap(screenDC, w, h);
    ReleaseDC(nullptr, screenDC);
    if (m.memBmp) m.oldBmp = static_cast<HBITMAP>(SelectObject(m.memDC, m.memBmp));
    if (!m.oldBmp) {
        ReleaseSurface(m);
        return;
    }
    m.bmpW = w;
    m.bmpH = h;
}

static bool HasImageExtension(const std::wstring& name) {
    size_t dot = name.find_last_of(L'.');
    if (dot == std::wstring::npos) return false;
    std::wstring ext = name.substr(dot);
    for (auto& ch : ext) ch = (wchar_t)towlower(ch);
    return ext == L".jpg" || ext == L".jpeg" || ext == L".png" || ext == L".bmp" || ext == L".gif";
}

std::wstring OverlayManager::PickBackgroundImagePath(const AppConfig& cfg, bool pickNew) {
    if (!cfg.bgImageEnabled || cfg.bgImagePath.empty()) return {};

    if (!cfg.bgRandomImage) {
        return cfg.bgImagePath;
    }

    if (!pickNew && !m_selectedImagePath.empty()) {
        return m_selectedImagePath;
    }

    // Determine directory to scan
    DWORD attrs = GetFileAttributesW(cfg.bgImagePath.c_str());
    std::wstring dir;
    if (attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY)) {
        dir = cfg.bgImagePath;
    } else {
        size_t pos = cfg.bgImagePath.find_last_of(L"\\/");
        dir = (pos == std::wstring::npos) ? L"." : cfg.bgImagePath.substr(0, pos);
    }

    std::vector<std::wstring> files;
    WIN32_FIND_DATAW fd{};
    HANDLE hFind = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                if (HasImageExtension(fd.cFileName)) {
                    files.push_back(dir + L"\\" + fd.cFileName);
                }
            }
        } while (FindNextFileW(hFind, &fd));
        FindClose(hFind);
    }

    if (files.empty()) return cfg.bgImagePath;
    if (files.size() == 1) return files[0];

    std::uniform_int_distribution<size_t> dist(0, files.size() - 1);
    std::wstring chosen = files[dist(GetRng())];
    for (int tries = 0; tries < 5 && chosen == m_lastImagePath; ++tries) {
        chosen = files[dist(GetRng())];
    }
    m_lastImagePath = chosen;
    return chosen;
}

std::wstring OverlayManager::PickCustomTextTemplate(const AppConfig& cfg, bool pickNew) {
    if (!cfg.randomTextLine) {
        return cfg.customText;
    }
    if (!pickNew && !m_selectedTextTemplate.empty()) {
        return m_selectedTextTemplate;
    }

    std::vector<std::wstring> lines;
    std::wstring cur;
    for (wchar_t ch : cfg.customText) {
        if (ch == L'\r') continue;
        if (ch == L'\n') {
            // Trim whitespace
            size_t a = cur.find_first_not_of(L" \t");
            if (a != std::wstring::npos) {
                size_t b = cur.find_last_not_of(L" \t");
                lines.push_back(cur.substr(a, b - a + 1));
            }
            cur.clear();
        } else {
            cur.push_back(ch);
        }
    }
    if (!cur.empty()) {
        size_t a = cur.find_first_not_of(L" \t");
        if (a != std::wstring::npos) {
            size_t b = cur.find_last_not_of(L" \t");
            lines.push_back(cur.substr(a, b - a + 1));
        }
    }

    if (lines.empty()) return L"";
    if (lines.size() == 1) {
        m_lastRandomLineIdx = 0;
        return lines[0];
    }

    std::uniform_int_distribution<int> dist(0, (int)lines.size() - 1);
    int idx = dist(GetRng());
    for (int tries = 0; tries < 5 && idx == m_lastRandomLineIdx; ++tries) {
        idx = dist(GetRng());
    }
    m_lastRandomLineIdx = idx;
    return lines[idx];
}

void OverlayManager::DrawBackgroundToGraphics(Graphics& g, int w, int h, const AppConfig& cfg, Image* img) {
    Color bgCol(255, GetRValue(cfg.bgColor), GetGValue(cfg.bgColor), GetBValue(cfg.bgColor));
    g.Clear(bgCol);

    if (!img || img->GetLastStatus() != Ok) return;
    UINT iw = img->GetWidth();
    UINT ih = img->GetHeight();
    if (iw == 0 || ih == 0) return;

    g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
    g.SetPixelOffsetMode(PixelOffsetModeHighQuality);

    switch (cfg.bgImageMode) {
        case BG_FILL: {
            double scale = std::max((double)w / (double)iw, (double)h / (double)ih);
            double dw = iw * scale;
            double dh = ih * scale;
            REAL dx = (REAL)((w - dw) * 0.5);
            REAL dy = (REAL)((h - dh) * 0.5);
            g.DrawImage(img, dx, dy, (REAL)dw, (REAL)dh);
            break;
        }
        case BG_FIT: {
            double scale = std::min((double)w / (double)iw, (double)h / (double)ih);
            double dw = iw * scale;
            double dh = ih * scale;
            REAL dx = (REAL)((w - dw) * 0.5);
            REAL dy = (REAL)((h - dh) * 0.5);
            g.DrawImage(img, dx, dy, (REAL)dw, (REAL)dh);
            break;
        }
        case BG_STRETCH: {
            g.DrawImage(img, 0.0f, 0.0f, (REAL)w, (REAL)h);
            break;
        }
        case BG_TILE: {
            TextureBrush brush(img, WrapModeTile);
            g.FillRectangle(&brush, 0, 0, w, h);
            break;
        }
        case BG_CENTER: {
            REAL dx = (REAL)((w - (int)iw) * 0.5);
            REAL dy = (REAL)((h - (int)ih) * 0.5);
            g.DrawImage(img, dx, dy, (REAL)iw, (REAL)ih);
            break;
        }
        default:
            break;
    }
}

void OverlayManager::RebuildBackgroundCaches(const AppConfig& cfg) {
    std::unique_ptr<Image> srcImg;
    if (cfg.bgImageEnabled && !m_selectedImagePath.empty()) {
        auto img = std::make_unique<Image>(m_selectedImagePath.c_str());
        if (img->GetLastStatus() == Ok) {
            srcImg = std::move(img);
        }
    }

    for (auto& m : m_monitors) {
        EnsureSurface(*m);
        if (m->bmpW <= 0 || m->bmpH <= 0) continue;
        m->bgCache = std::make_unique<Bitmap>(m->bmpW, m->bmpH, PixelFormat32bppPARGB);
        Graphics g(m->bgCache.get());
        DrawBackgroundToGraphics(g, m->bmpW, m->bmpH, cfg, srcImg.get());
    }
}

void OverlayManager::PrepareSession(const AppConfig& cfg, const AppStats&, bool pickNewMedia) {
    // Only acquire windows for the selected displays, at their final size.
    RebuildMonitors(cfg);
    m_selectedTextTemplate = PickCustomTextTemplate(cfg, pickNewMedia);
    if (cfg.reminderMode == ReminderMode::Corner) {
        m_selectedImagePath.clear();
        m_selectedTextTemplate = CornerMessage(m_selectedTextTemplate);
        return; // No wallpaper I/O, decoding or background bitmap for a card.
    }
    m_selectedImagePath = PickBackgroundImagePath(cfg, pickNewMedia);
    RebuildBackgroundCaches(cfg);
}

std::wstring OverlayManager::FormatClock(int clockFormat) const {
    SYSTEMTIME st{};
    GetLocalTime(&st);
    wchar_t buf[64]{};
    switch (clockFormat) {
        case CLK_24H:
            swprintf_s(buf, L"%02d:%02d", st.wHour, st.wMinute);
            break;
        case CLK_24H_SEC:
            swprintf_s(buf, L"%02d:%02d:%02d", st.wHour, st.wMinute, st.wSecond);
            break;
        case CLK_12H: {
            int h12 = st.wHour % 12;
            if (h12 == 0) h12 = 12;
            swprintf_s(buf, L"%d:%02d %s", h12, st.wMinute, (st.wHour >= 12) ? L"PM" : L"AM");
            break;
        }
        case CLK_12H_SEC: {
            int h12 = st.wHour % 12;
            if (h12 == 0) h12 = 12;
            swprintf_s(buf, L"%d:%02d:%02d %s", h12, st.wMinute, st.wSecond, (st.wHour >= 12) ? L"PM" : L"AM");
            break;
        }
        default:
            swprintf_s(buf, L"%02d:%02d", st.wHour, st.wMinute);
            break;
    }
    return buf;
}

std::wstring OverlayManager::FormatDate() const {
    SYSTEMTIME st{};
    GetLocalTime(&st);
    static const wchar_t* kWeekdays[7] = {
        L"星期日", L"星期一", L"星期二", L"星期三", L"星期四", L"星期五", L"星期六"
    };
    const wchar_t* wd = (st.wDayOfWeek < 7) ? kWeekdays[st.wDayOfWeek] : L"";
    wchar_t buf[64]{};
    swprintf_s(buf, L"%04d年%02d月%02d日 %s", st.wYear, st.wMonth, st.wDay, wd);
    return buf;
}

static void ReplaceAll(std::wstring& str, const std::wstring& from, const std::wstring& to) {
    if (from.empty()) return;
    size_t pos = 0;
    while ((pos = str.find(from, pos)) != std::wstring::npos) {
        str.replace(pos, from.size(), to);
        pos += to.size();
    }
}

std::wstring OverlayManager::ExpandTemplate(const std::wstring& tpl, const AppConfig& cfg,
                                            const AppStats& stats, int breakElapsedSec) const {
    if (tpl.find_first_of(L"{%") == std::wstring::npos) return tpl;
    std::wstring out = tpl;
    wchar_t elapsedBuf[32]{};
    swprintf_s(elapsedBuf, L"%02d:%02d", breakElapsedSec / 60, breakElapsedSec % 60);

    int health = stats.GetHealthIndex();
    std::wstring healthNum = std::to_wstring(health);

    ReplaceAll(out, L"{time}", FormatClock(cfg.clockFormat));
    ReplaceAll(out, L"{date}", FormatDate());
    ReplaceAll(out, L"{elapsed}", elapsedBuf);
    ReplaceAll(out, L"{rest_sec}", std::to_wstring(breakElapsedSec));
    ReplaceAll(out, L"{work_min}", std::to_wstring(cfg.activityTimeoutMin));
    ReplaceAll(out, L"{health}", healthNum + L"%");
    ReplaceAll(out, L"%HEALTH_INDEX%%", healthNum + L"%");
    ReplaceAll(out, L"%HEALTH_INDEX%", healthNum);
    ReplaceAll(out, L"{breaks}", std::to_wstring(stats.todayBreaks));
    return out;
}

static void AddRoundedRectPath(GraphicsPath& path, REAL x, REAL y, REAL w, REAL h, REAL r) {
    if (r * 2.0f > h) r = h * 0.5f;
    if (r * 2.0f > w) r = w * 0.5f;
    REAL d = r * 2.0f;
    if (d <= 0.5f) {
        path.AddRectangle(RectF(x, y, w, h));
        return;
    }
    path.AddArc(x, y, d, d, 180, 90);
    path.AddArc(x + w - d, y, d, d, 270, 90);
    path.AddArc(x + w - d, y + h - d, d, d, 0, 90);
    path.AddArc(x, y + h - d, d, d, 90, 90);
    path.CloseFigure();
}

void OverlayManager::RenderCorner(Graphics& g, const MonitorOverlay& m, const AppConfig& cfg,
                                  const AppStats& stats, int elapsed) const {
    const REAL w = static_cast<REAL>(m.bmpW);
    const REAL h = static_cast<REAL>(m.bmpH);
    const REAL scale = std::min({m.dpi / 96.0f, w / 240.0f, h / 96.0f});
    const REAL pad = 16.0f * scale;
    const REAL inner = w - 2.0f * pad;
    g.Clear(Color(255, GetRValue(cfg.bgColor), GetGValue(cfg.bgColor), GetBValue(cfg.bgColor)));
    const auto ink = [&](BYTE alpha) {
        return Color(alpha, GetRValue(cfg.fgColor), GetGValue(cfg.fgColor), GetBValue(cfg.fgColor));
    };
    SolidBrush foreground(ink(255)), secondary(ink(220)), track(ink(70));
    FontFamily family(cfg.fontName.c_str());
    FontFamily fallback(L"Segoe UI");
    const auto& face = family.GetLastStatus() == Ok && family.IsStyleAvailable(FontStyleRegular)
        ? family : fallback;
    Font caption(&face, 13.0f * scale, FontStyleRegular, UnitPixel);
    Font body(&face, 17.0f * scale, FontStyleRegular, UnitPixel);
    StringFormat fmt;
    fmt.SetFormatFlags(StringFormatFlagsNoWrap);
    fmt.SetTrimming(StringTrimmingEllipsisCharacter);
    fmt.SetLineAlignment(StringAlignmentCenter);

    std::wstring label = L"zFade";
    if (cfg.showClock) label += L"   " + FormatClock(cfg.clockFormat);
    const REAL timerW = cfg.showBreakTimer ? 104.0f * scale : 0.0f;
    g.DrawString(label.c_str(), -1, &caption, RectF(pad, 9 * scale, inner - timerW, 24 * scale),
                 &fmt, &secondary);

    const auto message = cfg.showCustomText
        ? ExpandTemplate(m_selectedTextTemplate, cfg, stats, elapsed) : CornerMessage(L"");
    g.DrawString(message.c_str(), -1, &body,
                 RectF(pad, (cfg.showBreakTimer ? 34 : 40) * scale, inner, 34 * scale),
                 &fmt, &foreground);

    if (cfg.showBreakTimer) {
        wchar_t timer[48]{};
        swprintf_s(timer, L"已休息 %02d:%02d%s", elapsed / 60, elapsed % 60,
                   elapsed >= cfg.validBreakSec ? L" ✓" : L"");
        fmt.SetAlignment(StringAlignmentFar);
        g.DrawString(timer, -1, &caption, RectF(w - pad - timerW, 9 * scale, timerW, 24 * scale),
                     &fmt, &secondary);
        const REAL progress = std::min(1.0f, static_cast<REAL>(elapsed) / std::max(1, cfg.validBreakSec));
        const REAL barY = h - 17.0f * scale;
        g.FillRectangle(&track, pad, barY, inner, 3.0f * scale);
        if (progress > 0) g.FillRectangle(&foreground, pad, barY, inner * progress, 3.0f * scale);
    }
}

void OverlayManager::RenderMonitor(MonitorOverlay& m, const AppConfig& cfg,
                                   const AppStats& stats, int breakElapsedSec) {
    EnsureSurface(m);
    if (!m.memDC || m.bmpW <= 0 || m.bmpH <= 0) return;

    int w = m.bmpW;
    int h = m.bmpH;
    REAL scale = (REAL)m.dpi / 96.0f;

    Graphics g(m.memDC);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);

    if (cfg.reminderMode == ReminderMode::Corner) {
        RenderCorner(g, m, cfg, stats, breakElapsedSec);
        return;
    }

    // 1. Blit pre-rendered static background
    if (m.bgCache) {
        g.DrawImage(m.bgCache.get(), 0, 0, w, h);
    } else {
        Color bgCol(255, GetRValue(cfg.bgColor), GetGValue(cfg.bgColor), GetBValue(cfg.bgColor));
        g.Clear(bgCol);
    }

    if (cfg.multiMonitorMode == MM_ALL_PRIMARY_CONTENT && !m.isPrimary) return;

    // 2. Prepare typography & colors
    Color fgCol(255, GetRValue(cfg.fgColor), GetGValue(cfg.fgColor), GetBValue(cfg.fgColor));
    Color fgSoft(215, GetRValue(cfg.fgColor), GetGValue(cfg.fgColor), GetBValue(cfg.fgColor));
    Color fgMuted(150, GetRValue(cfg.fgColor), GetGValue(cfg.fgColor), GetBValue(cfg.fgColor));
    Color trackBg(65, GetRValue(cfg.fgColor), GetGValue(cfg.fgColor), GetBValue(cfg.fgColor));
    Color shadowCol(115, 0, 0, 0);

    SolidBrush fgBrush(fgCol);
    SolidBrush fgSoftBrush(fgSoft);
    SolidBrush shadowBrush(shadowCol);

    FontFamily family(cfg.fontName.c_str());
    FontFamily fallback(L"Microsoft YaHei UI");
    const FontFamily& usedFamily = (family.GetLastStatus() == Ok) ? family : fallback;

    // Point size converted to pixels using monitor DPI (1 pt = dpi / 72 px)
    auto ptToPx = [&](int pt) -> REAL { return (REAL)pt * (REAL)m.dpi / 72.0f; };

    Font clockFont(&usedFamily, ptToPx(cfg.clockFontSize), FontStyleRegular, UnitPixel);
    int datePt = std::max(12, (int)(cfg.textFontSize * 0.85));
    Font dateFont(&usedFamily, ptToPx(datePt), FontStyleRegular, UnitPixel);
    Font textFont(&usedFamily, ptToPx(cfg.textFontSize), FontStyleRegular, UnitPixel);
    int subPt = std::max(11, (int)(cfg.textFontSize * 0.72));
    Font subFont(&usedFamily, ptToPx(subPt), FontStyleRegular, UnitPixel);

    int col = cfg.contentAlign % 3; // 0=Left, 1=Center, 2=Right
    int row = cfg.contentAlign / 3; // 0=Top, 1=Mid, 2=Bottom

    StringFormat sf(StringFormat::GenericTypographic());
    sf.SetFormatFlags(sf.GetFormatFlags() & ~StringFormatFlagsNoWrap);
    if (col == 0) sf.SetAlignment(StringAlignmentNear);
    else if (col == 1) sf.SetAlignment(StringAlignmentCenter);
    else sf.SetAlignment(StringAlignmentFar);

    REAL marginX = (REAL)w * 0.07f;
    REAL marginY = (REAL)h * 0.08f;
    REAL maxBoxW = (REAL)w - marginX * 2.0f;
    if (maxBoxW < 200.0f) maxBoxW = (REAL)w * 0.9f;

    // 3. Prepare content strings & measure total vertical height
    std::wstring clockStr = cfg.showClock ? FormatClock(cfg.clockFormat) : L"";
    std::wstring dateStr = cfg.showDate ? FormatDate() : L"";
    std::wstring customStr = cfg.showCustomText
        ? ExpandTemplate(m_selectedTextTemplate, cfg, stats, breakElapsedSec)
        : L"";

    std::wstring timerStr;
    if (cfg.showBreakTimer) {
        wchar_t tbuf[64]{};
        if (breakElapsedSec >= cfg.validBreakSec) {
            swprintf_s(tbuf, L"已休息 %02d:%02d  ✓", breakElapsedSec / 60, breakElapsedSec % 60);
        } else {
            swprintf_s(tbuf, L"已休息 %02d:%02d", breakElapsedSec / 60, breakElapsedSec % 60);
        }
        timerStr = tbuf;
    }

    std::wstring healthStr;
    if (cfg.showHealthIndex) {
        wchar_t hbuf[64]{};
        swprintf_s(hbuf, L"健康指数: %d%%", stats.GetHealthIndex());
        healthStr = hbuf;
    }

    auto measureTextH = [&](const std::wstring& s, const Font& f) -> REAL {
        if (s.empty()) return 0.0f;
        RectF layout(0, 0, maxBoxW, (REAL)h);
        RectF bounds{};
        g.MeasureString(s.c_str(), (INT)s.size(), &f, layout, &sf, &bounds);
        return bounds.Height;
    };

    REAL clockH = measureTextH(clockStr, clockFont);
    REAL dateH = measureTextH(dateStr, dateFont);
    REAL customH = measureTextH(customStr, textFont);
    REAL timerTextH = measureTextH(timerStr, subFont);
    REAL barH = cfg.showBreakTimer ? (6.0f * scale) : 0.0f;
    REAL trailBoxSize = 10.0f * scale;
    REAL trailH = cfg.showHealthIndex
        ? ((stats.breakTrail.empty() ? 0.0f : (trailBoxSize + 8.0f * scale)) + measureTextH(healthStr, subFont))
        : 0.0f;

    REAL gapSm = 8.0f * scale;
    REAL gapMd = 16.0f * scale;
    REAL gapLg = 22.0f * scale;

    struct BlockItem {
        int type; // 0=clock, 1=date, 2=custom, 3=timer, 4=health
        REAL height;
        REAL gapAfter;
    };
    std::vector<BlockItem> items;
    if (!clockStr.empty()) items.push_back({ 0, clockH, gapSm });
    if (!dateStr.empty()) items.push_back({ 1, dateH, gapMd });
    if (!customStr.empty()) items.push_back({ 2, customH, gapLg });
    if (cfg.showBreakTimer) items.push_back({ 3, timerTextH + gapSm + barH, gapLg });
    if (cfg.showHealthIndex) items.push_back({ 4, trailH, 0.0f });

    REAL totalH = 0.0f;
    for (size_t i = 0; i < items.size(); ++i) {
        totalH += items[i].height;
        if (i + 1 < items.size()) totalH += items[i].gapAfter;
    }

    REAL startY = 0.0f;
    if (row == 0) startY = marginY;
    else if (row == 1) startY = ((REAL)h - totalH) * 0.5f;
    else startY = (REAL)h - marginY - totalH;

    REAL baseX = marginX + (REAL)cfg.offsetX * scale;
    REAL curY = startY + (REAL)cfg.offsetY * scale;

    REAL shadowOff = std::max(1.5f, 2.0f * scale);
    auto drawTextLine = [&](const std::wstring& s, const Font& f, const Brush& br, REAL y, REAL boxH) {
        RectF rc(baseX, y, maxBoxW, boxH + 8.0f * scale);
        if (cfg.textShadow) {
            RectF rcSh(rc.X + shadowOff, rc.Y + shadowOff, rc.Width, rc.Height);
            g.DrawString(s.c_str(), (INT)s.size(), &f, rcSh, &sf, &shadowBrush);
        }
        g.DrawString(s.c_str(), (INT)s.size(), &f, rc, &sf, &br);
    };

    // 4. Render each enabled block cleanly
    for (size_t i = 0; i < items.size(); ++i) {
        const auto& it = items[i];
        if (it.type == 0) {
            drawTextLine(clockStr, clockFont, fgBrush, curY, clockH);
        } else if (it.type == 1) {
            drawTextLine(dateStr, dateFont, fgSoftBrush, curY, dateH);
        } else if (it.type == 2) {
            drawTextLine(customStr, textFont, fgBrush, curY, customH);
        } else if (it.type == 3) {
            drawTextLine(timerStr, subFont, fgSoftBrush, curY, timerTextH);

            // Sleek rounded break progress bar
            REAL barW = std::min(maxBoxW, 240.0f * scale);
            REAL barX = baseX;
            if (col == 1) barX = baseX + (maxBoxW - barW) * 0.5f;
            else if (col == 2) barX = baseX + maxBoxW - barW;
            REAL barY = curY + timerTextH + gapSm;

            double progress = (cfg.validBreakSec > 0)
                ? std::min(1.0, (double)breakElapsedSec / (double)cfg.validBreakSec)
                : 1.0;

            GraphicsPath bgPath;
            AddRoundedRectPath(bgPath, barX, barY, barW, barH, barH * 0.5f);
            SolidBrush trackBrush(trackBg);
            g.FillPath(&trackBrush, &bgPath);

            REAL fillW = (REAL)(barW * progress);
            if (fillW >= 2.0f) {
                GraphicsPath fillPath;
                AddRoundedRectPath(fillPath, barX, barY, fillW, barH, barH * 0.5f);
                g.FillPath(&fgBrush, &fillPath);
            }
        } else if (it.type == 4) {
            // Authentic FadeTop Break Trail boxes (solid = completed, hollow = skipped)
            const std::string& trail = stats.breakTrail;
            int boxCount = (int)trail.size();
            if (boxCount > 0) {
                REAL boxGap = 5.0f * scale;
                REAL totalTrailW = boxCount * trailBoxSize + (boxCount - 1) * boxGap;
                REAL tx = baseX;
                if (col == 1) tx = baseX + (maxBoxW - totalTrailW) * 0.5f;
                else if (col == 2) tx = baseX + maxBoxW - totalTrailW;

                Pen hollowPen(fgSoft, std::max(1.2f, 1.5f * scale));
                for (int b = 0; b < boxCount; ++b) {
                    REAL bx = tx + b * (trailBoxSize + boxGap);
                    if (cfg.textShadow) {
                        g.FillRectangle(&shadowBrush, bx + 1.0f * scale, curY + 1.0f * scale, trailBoxSize, trailBoxSize);
                    }
                    if (trail[b] == '1') {
                        g.FillRectangle(&fgBrush, bx, curY, trailBoxSize, trailBoxSize);
                    } else {
                        g.DrawRectangle(&hollowPen, bx + 0.75f, curY + 0.75f, trailBoxSize - 1.5f, trailBoxSize - 1.5f);
                    }
                }
            }

            REAL healthY = curY + (boxCount > 0 ? (trailBoxSize + 8.0f * scale) : 0.0f);
            drawTextLine(healthStr, subFont, fgSoftBrush, healthY, measureTextH(healthStr, subFont));
        }

        curY += it.height;
        if (i + 1 < items.size()) curY += it.gapAfter;
    }
}

void OverlayManager::RenderContent(const AppConfig& cfg, const AppStats& stats, int breakElapsedSec) {
    for (auto& m : m_monitors) {
        RenderMonitor(*m, cfg, stats, breakElapsedSec);
        InvalidateRect(m->hwnd, nullptr, FALSE);
        UpdateWindow(m->hwnd);
    }
}

void OverlayManager::ShowAll(BYTE initialAlpha) {
    for (auto& m : m_monitors) {
        if (!m->memBmp) continue;
        SetLayeredWindowAttributes(m->hwnd, 0, initialAlpha, LWA_ALPHA);
        int w = m->rect.right - m->rect.left;
        int h = m->rect.bottom - m->rect.top;
        SetWindowPos(m->hwnd, HWND_TOPMOST, m->rect.left, m->rect.top, w, h,
                     SWP_NOACTIVATE | SWP_SHOWWINDOW);
    }
}

void OverlayManager::SetAlpha(BYTE alpha) {
    for (auto& m : m_monitors) {
        SetLayeredWindowAttributes(m->hwnd, 0, alpha, LWA_ALPHA);
    }
}

void OverlayManager::HideAll() {
    DestroyMonitors();
}

bool OverlayManager::IsOverlayWindow(HWND hwnd) const {
    for (const auto& m : m_monitors) {
        if (m->hwnd == hwnd) return true;
    }
    return false;
}

LRESULT CALLBACK OverlayManager::OverlayWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
        return DefWindowProcW(hwnd, msg, wp, lp);
    }

    auto* m = reinterpret_cast<MonitorOverlay*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
        case WM_DPICHANGED:
            // Re-enumerate after dispatch, never destroy this HWND inside its own DPI callback.
            if (m && m->eventTarget && HIWORD(wp) != m->dpi) {
                PostMessageW(m->eventTarget, WM_OVERLAY_DPI_CHANGED, 0, 0);
            }
            return 0;
        case WM_ERASEBKGND:
            return 1;
        case WM_PRINTCLIENT:
            if (m && m->memDC && wp) {
                BitBlt(reinterpret_cast<HDC>(wp), 0, 0, m->bmpW, m->bmpH, m->memDC, 0, 0, SRCCOPY);
            }
            return 0;
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC hdc = BeginPaint(hwnd, &ps);
            if (m && m->memDC && m->memBmp) {
                BitBlt(hdc, 0, 0, m->bmpW, m->bmpH, m->memDC, 0, 0, SRCCOPY);
            }
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_MOUSEACTIVATE:
            return MA_NOACTIVATE;
        case WM_NCHITTEST:
            return HTTRANSPARENT;
        default:
            return DefWindowProcW(hwnd, msg, wp, lp);
    }
}
