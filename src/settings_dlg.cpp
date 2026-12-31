#include "settings_dlg.h"
#include "tray.h"
#include "sound.h"
#include <commctrl.h>
#include <commdlg.h>
#include <uxtheme.h>
#include <set>
#include <algorithm>
#include <cstdio>

static const wchar_t* kSettingsClassName = L"zFade_SettingsWindowClass";
static const wchar_t* kTabPageClassName = L"zFade_TabPageClass";

// Control IDs
enum CtrlId : int {
    IDC_TAB = 1000,

    // Tab 0: General & Timing
    IDC_CHK_AUTOFADE = 1101,
    IDC_EDT_ACTIVITY = 1102,
    IDC_UD_ACTIVITY = 1103,
    IDC_EDT_IDLE = 1104,
    IDC_UD_IDLE = 1105,
    IDC_EDT_VALIDBREAK = 1106,
    IDC_UD_VALIDBREAK = 1107,
    IDC_LBL_RESET_NOTE = 1108,
    IDC_CHK_FULLSCREEN = 1109,
    IDC_EDT_FADEIN = 1110,
    IDC_EDT_FADEOUT = 1111,
    IDC_CMB_MULTIMON = 1112,
    IDC_CHK_SOUND = 1113,
    IDC_EDT_SOUNDFILE = 1114,
    IDC_BTN_BROWSE_SOUND = 1115,
    IDC_BTN_TEST_SOUND = 1116,
    IDC_SLD_SOUNDVOL = 1117,
    IDC_LBL_SOUNDVOL = 1118,
    IDC_CHK_STARTUP = 1119,
    IDC_CMB_REMINDER = 1120,

    // Tab 1: Appearance
    IDC_SLD_OPACITY = 1201,
    IDC_LBL_OPACITY = 1202,
    IDC_BTN_BGCOLOR_SWATCH = 1203,
    IDC_BTN_BGCOLOR_PICK = 1204,
    IDC_LBL_BGCOLOR_HEX = 1205,
    IDC_BTN_FGCOLOR_SWATCH = 1206,
    IDC_BTN_FGCOLOR_PICK = 1207,
    IDC_LBL_FGCOLOR_HEX = 1208,
    IDC_CHK_TEXTSHADOW = 1209,
    IDC_CHK_BGIMG = 1210,
    IDC_CHK_BGRANDOM = 1211,
    IDC_EDT_BGIMG = 1212,
    IDC_BTN_BROWSE_BGIMG = 1213,
    IDC_BTN_CLEAR_BGIMG = 1214,
    IDC_CMB_BGIMGMODE = 1215,
    IDC_LBL_BGHINT = 1216,

    // Tab 2: Overlay Content Customization
    IDC_CHK_SHOWCLOCK = 1301,
    IDC_CMB_CLOCKFMT = 1302,
    IDC_CHK_SHOWDATE = 1303,
    IDC_CHK_SHOWTIMER = 1304,
    IDC_CHK_SHOWHEALTH = 1305,
    IDC_CHK_SHOWTEXT = 1306,
    IDC_CMB_FONT = 1307,
    IDC_EDT_CLOCKSIZE = 1308,
    IDC_EDT_TEXTSIZE = 1309,
    IDC_CMB_ALIGN = 1310,
    IDC_EDT_OFFSETX = 1311,
    IDC_EDT_OFFSETY = 1312,
    IDC_EDT_CUSTOMTEXT = 1313,
    IDC_CHK_RANDOMLINE = 1314,
    IDC_BTN_TAG_TIME = 1315,
    IDC_BTN_TAG_DATE = 1316,
    IDC_BTN_TAG_ELAPSED = 1317,
    IDC_BTN_TAG_HEALTH = 1318,
    IDC_BTN_TAG_BREAKS = 1319,
    IDC_BTN_TAG_WORKMIN = 1320,

    // Bottom buttons
    IDC_BTN_PREVIEW = 1401,
    IDC_BTN_RESETDEF = 1402,
    IDC_BTN_OK = 1403,
    IDC_BTN_CANCEL = 1404,
    IDC_BTN_APPLY = 1405
};

SettingsDialog::SettingsDialog() {
    for (int i = 0; i < 16; ++i) m_customColors[i] = RGB(255, 255, 255);
}

SettingsDialog::~SettingsDialog() {
    Close();
    if (m_hIcon) { DestroyIcon(m_hIcon); m_hIcon = nullptr; }
    if (m_pageClass && m_hInst) {
        UnregisterClassW(kTabPageClassName, m_hInst);
        m_pageClass = 0;
    }
    if (m_wndClass && m_hInst) {
        UnregisterClassW(kSettingsClassName, m_hInst);
        m_wndClass = 0;
    }
}

bool SettingsDialog::Initialize(HINSTANCE hInst) {
    m_hInst = hInst;
    m_hIcon = TrayManager::CreateStatusIcon(TrayIconKind::Active, 32);

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
    wc.hIcon = m_hIcon;
    wc.hIconSm = m_hIcon;
    wc.lpszClassName = kSettingsClassName;
    m_wndClass = RegisterClassExW(&wc);

    WNDCLASSEXW pwc{};
    pwc.cbSize = sizeof(pwc);
    pwc.lpfnWndProc = TabPageProc;
    pwc.hInstance = hInst;
    pwc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    pwc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    pwc.lpszClassName = kTabPageClassName;
    m_pageClass = RegisterClassExW(&pwc);

    return m_wndClass != 0 && m_pageClass != 0;
}

static UINT QueryPrimaryDpi() {
    HDC hdc = GetDC(nullptr);
    UINT dpi = hdc ? (UINT)GetDeviceCaps(hdc, LOGPIXELSX) : 96;
    if (hdc) ReleaseDC(nullptr, hdc);
    return dpi >= 72 ? dpi : 96;
}

void SettingsDialog::Show(HWND parentHwnd, const AppConfig& currentCfg) {
    if (IsOpen()) {
        ShowWindow(m_hwnd, SW_RESTORE);
        SetForegroundWindow(m_hwnd);
        return;
    }

    m_dpi = QueryPrimaryDpi();
    int clientW = S(580);
    int clientH = S(548);
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rc{ 0, 0, clientW, clientH };
    AdjustWindowRectEx(&rc, style, FALSE, 0);

    int winW = rc.right - rc.left;
    int winH = rc.bottom - rc.top;

    RECT wa{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int x = wa.left + ((wa.right - wa.left) - winW) / 2;
    int y = wa.top + ((wa.bottom - wa.top) - winH) / 2;

    m_hwnd = CreateWindowExW(
        0, kSettingsClassName, L"zFade 设置",
        style, x, y, winW, winH,
        parentHwnd, nullptr, m_hInst, this);

    if (!m_hwnd) return;

    BuildUI();
    PopulateFromConfig(currentCfg);
    SwitchTab(0);
    ShowWindow(m_hwnd, SW_SHOW);
    SetForegroundWindow(m_hwnd);
}

void SettingsDialog::Close() {
    if (m_hwnd && IsWindow(m_hwnd)) {
        DestroyWindow(m_hwnd);
    }
    m_hwnd = nullptr;
}

HWND SettingsDialog::FindCtrl(int id) const {
    if (!m_hwnd) return nullptr;
    HWND h = GetDlgItem(m_hwnd, id);
    if (h) return h;
    for (int i = 0; i < 3; ++i) {
        if (m_tabPages[i]) {
            h = GetDlgItem(m_tabPages[i], id);
            if (h) return h;
        }
    }
    return nullptr;
}

HWND SettingsDialog::AddCtrl(const wchar_t* cls, const wchar_t* text, DWORD style, DWORD exStyle,
                             int x, int y, int w, int h, int id, int tabGroup) {
    HWND parent = (tabGroup >= 0 && tabGroup < 3 && m_tabPages[tabGroup]) ? m_tabPages[tabGroup] : m_hwnd;
    if ((style & BS_TYPEMASK) == BS_GROUPBOX && wcscmp(cls, L"BUTTON") == 0) {
        exStyle |= WS_EX_TRANSPARENT;
    }
    HWND ctrl = CreateWindowExW(
        exStyle, cls, text, WS_CHILD | WS_VISIBLE | style,
        S(x), S(y), S(w), S(h),
        parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), m_hInst, nullptr);
    if (ctrl && m_hFont) {
        SendMessageW(ctrl, WM_SETFONT, reinterpret_cast<WPARAM>(m_hFont), TRUE);
    }
    return ctrl;
}

struct FontEnumCtx {
    std::set<std::wstring> names;
};

static int CALLBACK EnumFontProc(const LOGFONTW* lf, const TEXTMETRICW*, DWORD, LPARAM lp) {
    auto* ctx = reinterpret_cast<FontEnumCtx*>(lp);
    if (lf && lf->lfFaceName[0] != L'\0' && lf->lfFaceName[0] != L'@') {
        ctx->names.insert(lf->lfFaceName);
    }
    return 1;
}

void SettingsDialog::PopulateFontList(HWND hCombo) {
    SendMessageW(hCombo, CB_RESETCONTENT, 0, 0);
    FontEnumCtx ctx;
    HDC hdc = GetDC(m_hwnd);
    if (hdc) {
        LOGFONTW lf{};
        lf.lfCharSet = DEFAULT_CHARSET;
        EnumFontFamiliesExW(hdc, &lf, EnumFontProc, reinterpret_cast<LPARAM>(&ctx), 0);
        ReleaseDC(m_hwnd, hdc);
    }

    const wchar_t* preferred[] = {
        L"Microsoft YaHei UI", L"Microsoft YaHei", L"Segoe UI",
        L"SimHei", L"KaiTi", L"Consolas"
    };
    for (const auto* f : preferred) {
        if (ctx.names.count(f)) {
            SendMessageW(hCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(f));
        }
    }
    for (const auto& name : ctx.names) {
        bool isPref = false;
        for (const auto* f : preferred) {
            if (name == f) { isPref = true; break; }
        }
        if (!isPref) {
            SendMessageW(hCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(name.c_str()));
        }
    }
}

void SettingsDialog::BuildUI() {
    if (m_hFont) { DeleteObject(m_hFont); m_hFont = nullptr; }
    if (m_hNoteFont) { DeleteObject(m_hNoteFont); m_hNoteFont = nullptr; }

    LOGFONTW lf{};
    lf.lfHeight = -MulDiv(9, (int)m_dpi, 72);
    lf.lfWeight = FW_NORMAL;
    lf.lfCharSet = DEFAULT_CHARSET;
    wcscpy_s(lf.lfFaceName, L"Microsoft YaHei UI");
    m_hFont = CreateFontIndirectW(&lf);

    lf.lfHeight = -MulDiv(8, (int)m_dpi, 72);
    m_hNoteFont = CreateFontIndirectW(&lf);

    // Tab control
    m_hTab = CreateWindowExW(
        0, WC_TABCONTROLW, L"",
        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_TABSTOP,
        S(12), S(10), S(556), S(482),
        m_hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_TAB)), m_hInst, nullptr);
    SendMessageW(m_hTab, WM_SETFONT, reinterpret_cast<WPARAM>(m_hFont), TRUE);

    TCITEMW ti{};
    ti.mask = TCIF_TEXT;
    ti.pszText = const_cast<wchar_t*>(L"  常规与计时  ");
    TabCtrl_InsertItem(m_hTab, 0, &ti);
    ti.pszText = const_cast<wchar_t*>(L"  遮罩外观  ");
    TabCtrl_InsertItem(m_hTab, 1, &ti);
    ti.pszText = const_cast<wchar_t*>(L"  遮罩内容自定义  ");
    TabCtrl_InsertItem(m_hTab, 2, &ti);

    // Compute exact interior page rect inside the TabControl
    RECT tabRc{};
    GetWindowRect(m_hTab, &tabRc);
    MapWindowPoints(nullptr, m_hwnd, reinterpret_cast<POINT*>(&tabRc), 2);
    TabCtrl_AdjustRect(m_hTab, FALSE, &tabRc);

    for (int t = 0; t < 3; ++t) {
        m_tabPages[t] = CreateWindowExW(
            WS_EX_CONTROLPARENT, kTabPageClassName, L"",
            WS_CHILD | WS_CLIPSIBLINGS,
            tabRc.left, tabRc.top,
            tabRc.right - tabRc.left, tabRc.bottom - tabRc.top,
            m_hwnd, nullptr, m_hInst, this);
        SetWindowPos(m_tabPages[t], HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }

    // Coordinates inside each tab page are relative to page top-left (approx 548 x 448 at 96 DPI)

    // =========================================================================
    // TAB 0: 常规与计时
    // =========================================================================
    AddCtrl(L"BUTTON", L"休息计时规则", BS_GROUPBOX, 0, 10, 8, 526, 198, 0, 0);

    AddCtrl(L"BUTTON", L"启用自动休息提醒", BS_AUTOCHECKBOX | WS_TABSTOP, 0,
            26, 32, 170, 22, IDC_CHK_AUTOFADE, 0);
    AddCtrl(L"STATIC", L"提醒方式：", 0, 0, 218, 35, 72, 20, 0, 0);
    HWND mode = AddCtrl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 0,
                        292, 31, 230, 110, IDC_CMB_REMINDER, 0);
    SendMessageW(mode, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"全屏遮罩（默认）"));
    SendMessageW(mode, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"右下角轻量提醒"));

    AddCtrl(L"STATIC", L"连续工作间隔：", 0, 0, 26, 64, 104, 20, 0, 0);
    HWND hEdAct = AddCtrl(L"EDIT", L"15", ES_NUMBER | WS_TABSTOP, WS_EX_CLIENTEDGE,
                          132, 60, 64, 24, IDC_EDT_ACTIVITY, 0);
    HWND hUdAct = AddCtrl(UPDOWN_CLASSW, L"", UDS_SETBUDDYINT | UDS_ALIGNRIGHT | UDS_ARROWKEYS | UDS_NOTHOUSANDS,
                          0, 0, 0, 0, 0, IDC_UD_ACTIVITY, 0);
    SendMessageW(hUdAct, UDM_SETBUDDY, reinterpret_cast<WPARAM>(hEdAct), 0);
    SendMessageW(hUdAct, UDM_SETRANGE32, 1, 240);
    AddCtrl(L"STATIC", L"分钟（连续工作满此时长后平滑淡入提醒）", 0, 0, 204, 64, 322, 20, 0, 0);

    AddCtrl(L"STATIC", L"离开自动重置：", 0, 0, 26, 96, 104, 20, 0, 0);
    HWND hEdIdle = AddCtrl(L"EDIT", L"5", ES_NUMBER | WS_TABSTOP, WS_EX_CLIENTEDGE,
                           132, 92, 64, 24, IDC_EDT_IDLE, 0);
    HWND hUdIdle = AddCtrl(UPDOWN_CLASSW, L"", UDS_SETBUDDYINT | UDS_ALIGNRIGHT | UDS_ARROWKEYS | UDS_NOTHOUSANDS,
                           0, 0, 0, 0, 0, IDC_UD_IDLE, 0);
    SendMessageW(hUdIdle, UDM_SETBUDDY, reinterpret_cast<WPARAM>(hEdIdle), 0);
    SendMessageW(hUdIdle, UDM_SETRANGE32, 1, 60);
    AddCtrl(L"STATIC", L"分钟（无键鼠操作满此时长后自动重置计时）", 0, 0, 204, 96, 322, 20, 0, 0);

    AddCtrl(L"STATIC", L"有效休息判定：", 0, 0, 26, 128, 104, 20, 0, 0);
    HWND hEdValid = AddCtrl(L"EDIT", L"20", ES_NUMBER | WS_TABSTOP, WS_EX_CLIENTEDGE,
                            132, 124, 64, 24, IDC_EDT_VALIDBREAK, 0);
    HWND hUdValid = AddCtrl(UPDOWN_CLASSW, L"", UDS_SETBUDDYINT | UDS_ALIGNRIGHT | UDS_ARROWKEYS | UDS_NOTHOUSANDS,
                            0, 0, 0, 0, 0, IDC_UD_VALIDBREAK, 0);
    SendMessageW(hUdValid, UDM_SETBUDDY, reinterpret_cast<WPARAM>(hEdValid), 0);
    SendMessageW(hUdValid, UDM_SETRANGE32, 5, 300);
    AddCtrl(L"STATIC", L"秒（仅用于进度条与健康指数，不影响计时重置）", 0, 0, 204, 128, 324, 20, 0, 0);

    HWND hNote = AddCtrl(L"STATIC",
        L"",
        0, 0, 26, 160, 498, 36, IDC_LBL_RESET_NOTE, 0);
    SendMessageW(hNote, WM_SETFONT, reinterpret_cast<WPARAM>(m_hNoteFont), TRUE);

    // Group: Trigger & Animation
    AddCtrl(L"BUTTON", L"触发与动画控制", BS_GROUPBOX, 0, 10, 214, 526, 124, 0, 0);

    AddCtrl(L"BUTTON", L"全屏应用运行时自动免打扰（游戏、全屏视频、演示文稿）",
            BS_AUTOCHECKBOX | WS_TABSTOP, 0, 26, 238, 460, 22, IDC_CHK_FULLSCREEN, 0);

    AddCtrl(L"STATIC", L"渐入时长：", 0, 0, 26, 270, 72, 20, 0, 0);
    AddCtrl(L"EDIT", L"3.0", WS_TABSTOP, WS_EX_CLIENTEDGE, 100, 266, 58, 24, IDC_EDT_FADEIN, 0);
    AddCtrl(L"STATIC", L"秒", 0, 0, 164, 270, 26, 20, 0, 0);

    AddCtrl(L"STATIC", L"渐出时长：", 0, 0, 218, 270, 72, 20, 0, 0);
    AddCtrl(L"EDIT", L"0.6", WS_TABSTOP, WS_EX_CLIENTEDGE, 292, 266, 58, 24, IDC_EDT_FADEOUT, 0);
    AddCtrl(L"STATIC", L"秒", 0, 0, 356, 270, 26, 20, 0, 0);

    AddCtrl(L"STATIC", L"多显示器模式：", 0, 0, 26, 304, 102, 20, 0, 0);
    HWND hCmbMM = AddCtrl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 0,
                          132, 300, 390, 140, IDC_CMB_MULTIMON, 0);
    SendMessageW(hCmbMM, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"所有屏幕显示提醒"));
    SendMessageW(hCmbMM, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"仅主屏显示内容（全屏模式下副屏显示背景）"));
    SendMessageW(hCmbMM, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"仅在主屏提醒"));

    // Group: Sound & Startup
    AddCtrl(L"BUTTON", L"提示音与系统", BS_GROUPBOX, 0, 10, 346, 526, 94, 0, 0);

    AddCtrl(L"BUTTON", L"淡入时播放提示音", BS_AUTOCHECKBOX | WS_TABSTOP, 0,
            26, 370, 134, 22, IDC_CHK_SOUND, 0);
    AddCtrl(L"EDIT", L"", ES_AUTOHSCROLL | WS_TABSTOP, WS_EX_CLIENTEDGE,
            164, 368, 232, 24, IDC_EDT_SOUNDFILE, 0);
    AddCtrl(L"BUTTON", L"浏览...", WS_TABSTOP, 0, 402, 368, 60, 24, IDC_BTN_BROWSE_SOUND, 0);
    AddCtrl(L"BUTTON", L"试听", WS_TABSTOP, 0, 468, 368, 54, 24, IDC_BTN_TEST_SOUND, 0);

    AddCtrl(L"STATIC", L"音量：", 0, 0, 26, 405, 44, 20, 0, 0);
    HWND hSldVol = AddCtrl(TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_NOTICKS | WS_TABSTOP, 0,
                           70, 401, 140, 26, IDC_SLD_SOUNDVOL, 0);
    SendMessageW(hSldVol, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
    AddCtrl(L"STATIC", L"50%", 0, 0, 214, 405, 40, 20, IDC_LBL_SOUNDVOL, 0);

    AddCtrl(L"BUTTON", L"开机自动启动 zFade", BS_AUTOCHECKBOX | WS_TABSTOP, 0,
            326, 404, 196, 22, IDC_CHK_STARTUP, 0);

    // =========================================================================
    // TAB 1: 遮罩外观
    // =========================================================================
    AddCtrl(L"BUTTON", L"不透明度与颜色", BS_GROUPBOX, 0, 10, 8, 526, 186, 0, 1);

    AddCtrl(L"STATIC", L"最大不透明度：", 0, 0, 26, 40, 104, 20, 0, 1);
    HWND hSldOp = AddCtrl(TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_AUTOTICKS | WS_TABSTOP, 0,
                          134, 34, 326, 30, IDC_SLD_OPACITY, 1);
    SendMessageW(hSldOp, TBM_SETRANGE, TRUE, MAKELPARAM(10, 100));
    SendMessageW(hSldOp, TBM_SETTICFREQ, 10, 0);
    AddCtrl(L"STATIC", L"85%", 0, 0, 468, 40, 56, 20, IDC_LBL_OPACITY, 1);

    AddCtrl(L"STATIC", L"提醒背景颜色：", 0, 0, 26, 82, 104, 20, 0, 1);
    AddCtrl(L"BUTTON", L"", BS_OWNERDRAW | WS_TABSTOP, 0, 136, 78, 62, 24, IDC_BTN_BGCOLOR_SWATCH, 1);
    AddCtrl(L"BUTTON", L"选择颜色...", WS_TABSTOP, 0, 208, 78, 92, 24, IDC_BTN_BGCOLOR_PICK, 1);
    AddCtrl(L"STATIC", L"#008040", 0, 0, 312, 82, 84, 20, IDC_LBL_BGCOLOR_HEX, 1);

    AddCtrl(L"STATIC", L"前景文字颜色：", 0, 0, 26, 118, 104, 20, 0, 1);
    AddCtrl(L"BUTTON", L"", BS_OWNERDRAW | WS_TABSTOP, 0, 136, 114, 62, 24, IDC_BTN_FGCOLOR_SWATCH, 1);
    AddCtrl(L"BUTTON", L"选择颜色...", WS_TABSTOP, 0, 208, 114, 92, 24, IDC_BTN_FGCOLOR_PICK, 1);
    AddCtrl(L"STATIC", L"#FFFFFF", 0, 0, 312, 118, 84, 20, IDC_LBL_FGCOLOR_HEX, 1);

    AddCtrl(L"BUTTON", L"文字添加柔和阴影（推荐开启，搭配背景图片时更清晰易读）",
            BS_AUTOCHECKBOX | WS_TABSTOP, 0, 26, 156, 460, 22, IDC_CHK_TEXTSHADOW, 1);

    // Group: Background image
    AddCtrl(L"BUTTON", L"背景图片（支持 JPG / PNG / BMP / GIF）", BS_GROUPBOX, 0, 10, 206, 526, 188, 0, 1);

    AddCtrl(L"BUTTON", L"启用背景图片", BS_AUTOCHECKBOX | WS_TABSTOP, 0,
            26, 232, 140, 22, IDC_CHK_BGIMG, 1);
    AddCtrl(L"BUTTON", L"每次弹出随机抽取同目录中的图片", BS_AUTOCHECKBOX | WS_TABSTOP, 0,
            182, 232, 290, 22, IDC_CHK_BGRANDOM, 1);

    AddCtrl(L"STATIC", L"图片路径：", 0, 0, 26, 268, 72, 20, 0, 1);
    AddCtrl(L"EDIT", L"", ES_AUTOHSCROLL | WS_TABSTOP, WS_EX_CLIENTEDGE,
            100, 264, 296, 24, IDC_EDT_BGIMG, 1);
    AddCtrl(L"BUTTON", L"浏览...", WS_TABSTOP, 0, 402, 264, 60, 24, IDC_BTN_BROWSE_BGIMG, 1);
    AddCtrl(L"BUTTON", L"清空", WS_TABSTOP, 0, 468, 264, 54, 24, IDC_BTN_CLEAR_BGIMG, 1);

    AddCtrl(L"STATIC", L"图片填充模式：", 0, 0, 26, 306, 102, 20, 0, 1);
    HWND hCmbBgMode = AddCtrl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 0,
                              132, 302, 180, 160, IDC_CMB_BGIMGMODE, 1);
    SendMessageW(hCmbBgMode, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"填充 (Fill)"));
    SendMessageW(hCmbBgMode, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"适应 (Fit)"));
    SendMessageW(hCmbBgMode, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"拉伸 (Stretch)"));
    SendMessageW(hCmbBgMode, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"平铺 (Tile)"));
    SendMessageW(hCmbBgMode, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"居中 (Center)"));

    HWND hBgHint = AddCtrl(L"STATIC",
        L"", 0, 0, 26, 342, 494, 36, IDC_LBL_BGHINT, 1);
    SendMessageW(hBgHint, WM_SETFONT, reinterpret_cast<WPARAM>(m_hNoteFont), TRUE);

    // =========================================================================
    // TAB 2: 遮罩内容自定义
    // =========================================================================
    AddCtrl(L"BUTTON", L"显示元素开关", BS_GROUPBOX, 0, 10, 8, 526, 114, 0, 2);

    AddCtrl(L"BUTTON", L"显示数字时钟", BS_AUTOCHECKBOX | WS_TABSTOP, 0, 26, 32, 118, 22, IDC_CHK_SHOWCLOCK, 2);
    AddCtrl(L"STATIC", L"格式：", 0, 0, 150, 35, 44, 20, 0, 2);
    HWND hCmbClk = AddCtrl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 0,
                           194, 31, 178, 140, IDC_CMB_CLOCKFMT, 2);
    SendMessageW(hCmbClk, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"24小时 (14:30)"));
    SendMessageW(hCmbClk, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"24小时含秒 (14:30:05)"));
    SendMessageW(hCmbClk, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"12小时 (2:30 PM)"));
    SendMessageW(hCmbClk, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"12小时含秒 (2:30:05 PM)"));

    AddCtrl(L"BUTTON", L"显示日期", BS_AUTOCHECKBOX | WS_TABSTOP, 0, 392, 32, 120, 22, IDC_CHK_SHOWDATE, 2);

    AddCtrl(L"BUTTON", L"显示已休息计时与进度条", BS_AUTOCHECKBOX | WS_TABSTOP, 0,
            26, 62, 210, 22, IDC_CHK_SHOWTIMER, 2);
    AddCtrl(L"BUTTON", L"显示健康指数与休息记录条", BS_AUTOCHECKBOX | WS_TABSTOP, 0,
            252, 62, 240, 22, IDC_CHK_SHOWHEALTH, 2);

    AddCtrl(L"BUTTON", L"显示下方自定义提示文案", BS_AUTOCHECKBOX | WS_TABSTOP, 0,
            26, 92, 240, 22, IDC_CHK_SHOWTEXT, 2);

    // Group: Font & Layout
    AddCtrl(L"BUTTON", L"字体与位置排版", BS_GROUPBOX, 0, 10, 128, 526, 108, 0, 2);

    AddCtrl(L"STATIC", L"字体：", 0, 0, 26, 156, 46, 20, 0, 2);
    HWND hCmbFont = AddCtrl(L"COMBOBOX", L"", CBS_DROPDOWN | CBS_AUTOHSCROLL | WS_VSCROLL | WS_TABSTOP, 0,
                            74, 152, 182, 220, IDC_CMB_FONT, 2);
    PopulateFontList(hCmbFont);

    AddCtrl(L"STATIC", L"时钟字号：", 0, 0, 268, 156, 70, 20, 0, 2);
    AddCtrl(L"EDIT", L"72", ES_NUMBER | WS_TABSTOP, WS_EX_CLIENTEDGE, 340, 152, 48, 24, IDC_EDT_CLOCKSIZE, 2);

    AddCtrl(L"STATIC", L"正文字号：", 0, 0, 402, 156, 70, 20, 0, 2);
    AddCtrl(L"EDIT", L"24", ES_NUMBER | WS_TABSTOP, WS_EX_CLIENTEDGE, 474, 152, 48, 24, IDC_EDT_TEXTSIZE, 2);

    AddCtrl(L"STATIC", L"位置：", 0, 0, 26, 196, 46, 20, 0, 2);
    HWND hCmbAlign = AddCtrl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 0,
                             74, 192, 136, 220, IDC_CMB_ALIGN, 2);
    const wchar_t* alignLabels[] = {
        L"左上", L"顶部居中", L"右上",
        L"左中", L"屏幕居中", L"右中",
        L"左下", L"底部居中", L"右下"
    };
    for (const auto* lbl : alignLabels) {
        SendMessageW(hCmbAlign, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(lbl));
    }

    AddCtrl(L"STATIC", L"水平偏移 X：", 0, 0, 230, 196, 82, 20, 0, 2);
    AddCtrl(L"EDIT", L"0", WS_TABSTOP, WS_EX_CLIENTEDGE, 314, 192, 56, 24, IDC_EDT_OFFSETX, 2);
    AddCtrl(L"STATIC", L"垂直偏移 Y：", 0, 0, 384, 196, 82, 20, 0, 2);
    AddCtrl(L"EDIT", L"0", WS_TABSTOP, WS_EX_CLIENTEDGE, 468, 192, 56, 24, IDC_EDT_OFFSETY, 2);

    // Group: Custom Text Editor
    AddCtrl(L"BUTTON", L"自定义遮罩文案（支持多行与动态变量）", BS_GROUPBOX, 0, 10, 244, 526, 198, 0, 2);

    AddCtrl(L"EDIT", L"", ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN | WS_VSCROLL | WS_TABSTOP,
            WS_EX_CLIENTEDGE, 26, 268, 496, 86, IDC_EDT_CUSTOMTEXT, 2);

    AddCtrl(L"BUTTON", L"多行随机轮播（每次弹出从上方各非空行中随机显示一行）",
            BS_AUTOCHECKBOX | WS_TABSTOP, 0, 26, 362, 440, 22, IDC_CHK_RANDOMLINE, 2);

    AddCtrl(L"STATIC", L"插入变量：", 0, 0, 26, 392, 68, 20, 0, 2);
    AddCtrl(L"BUTTON", L"时间", WS_TABSTOP, 0, 96, 388, 54, 24, IDC_BTN_TAG_TIME, 2);
    AddCtrl(L"BUTTON", L"日期", WS_TABSTOP, 0, 156, 388, 54, 24, IDC_BTN_TAG_DATE, 2);
    AddCtrl(L"BUTTON", L"已休时长", WS_TABSTOP, 0, 216, 388, 72, 24, IDC_BTN_TAG_ELAPSED, 2);
    AddCtrl(L"BUTTON", L"健康指数", WS_TABSTOP, 0, 294, 388, 72, 24, IDC_BTN_TAG_HEALTH, 2);
    AddCtrl(L"BUTTON", L"今日次数", WS_TABSTOP, 0, 372, 388, 72, 24, IDC_BTN_TAG_BREAKS, 2);
    AddCtrl(L"BUTTON", L"工作间隔", WS_TABSTOP, 0, 450, 388, 72, 24, IDC_BTN_TAG_WORKMIN, 2);

    HWND hVarHint = AddCtrl(L"STATIC",
        L"可用占位符：{time} {date} {elapsed} {rest_sec} {health} {breaks} {work_min}",
        0, 0, 26, 418, 496, 18, 0, 2);
    SendMessageW(hVarHint, WM_SETFONT, reinterpret_cast<WPARAM>(m_hNoteFont), TRUE);

    // =========================================================================
    // Bottom Action Bar (direct children of m_hwnd)
    // =========================================================================
    AddCtrl(L"BUTTON", L"实时预览提醒", WS_TABSTOP, 0, 14, 504, 114, 30, IDC_BTN_PREVIEW, -1);
    AddCtrl(L"BUTTON", L"恢复默认", WS_TABSTOP, 0, 136, 504, 86, 30, IDC_BTN_RESETDEF, -1);

    AddCtrl(L"BUTTON", L"确定", BS_DEFPUSHBUTTON | WS_TABSTOP, 0, 316, 504, 78, 30, IDC_BTN_OK, -1);
    AddCtrl(L"BUTTON", L"取消", WS_TABSTOP, 0, 402, 504, 78, 30, IDC_BTN_CANCEL, -1);
    AddCtrl(L"BUTTON", L"应用", WS_TABSTOP, 0, 488, 504, 78, 30, IDC_BTN_APPLY, -1);
}

void SettingsDialog::SwitchTab(int tabIdx) {
    if (tabIdx < 0 || tabIdx > 2) tabIdx = 0;
    m_currentTab = tabIdx;
    TabCtrl_SetCurSel(m_hTab, tabIdx);
    for (int t = 0; t < 3; ++t) {
        if (m_tabPages[t]) {
            if (t == tabIdx) {
                SetWindowPos(m_tabPages[t], HWND_TOP, 0, 0, 0, 0,
                             SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
                RedrawWindow(m_tabPages[t], nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
            } else {
                ShowWindow(m_tabPages[t], SW_HIDE);
            }
        }
    }
}

void SettingsDialog::UpdateColorLabel(int hexStaticId, COLORREF col) {
    std::wstring hex = ConfigManager::ColorToHex(col);
    HWND h = FindCtrl(hexStaticId);
    if (h) SetWindowTextW(h, hex.c_str());
}

static bool IsChecked(HWND ctrl) {
    return ctrl && SendMessageW(ctrl, BM_GETCHECK, 0, 0) == BST_CHECKED;
}

static void SetChecked(HWND ctrl, bool checked) {
    if (ctrl) SendMessageW(ctrl, BM_SETCHECK, checked ? BST_CHECKED : BST_UNCHECKED, 0);
}

void SettingsDialog::UpdateEnableStates() {
    bool soundOn = IsChecked(FindCtrl(IDC_CHK_SOUND));
    EnableWindow(FindCtrl(IDC_EDT_SOUNDFILE), soundOn);
    EnableWindow(FindCtrl(IDC_BTN_BROWSE_SOUND), soundOn);
    EnableWindow(FindCtrl(IDC_BTN_TEST_SOUND), soundOn);
    EnableWindow(FindCtrl(IDC_SLD_SOUNDVOL), soundOn);

    const bool corner = SendMessageW(FindCtrl(IDC_CMB_REMINDER), CB_GETCURSEL, 0, 0)
                        == static_cast<int>(ReminderMode::Corner);
    SetWindowTextW(FindCtrl(IDC_LBL_RESET_NOTE), corner
        ? L"小窗不抢焦点，可穿透点击。渐入后操作键鼠即可关闭。仅主屏显示内容时，副屏不会出现小窗。"
        : L"渐入完成后，操作键鼠即可关闭提醒。关闭自动提醒会重新开始完整的工作计时。");
    SetWindowTextW(FindCtrl(IDC_LBL_BGHINT), corner
        ? L"小窗沿用配色、字体和不透明度，显示首行非空文案或随机一行。全屏专属设置会保留。"
        : L"「填充」会等比放大图片并铺满屏幕。点击「实时预览提醒」即可查看效果。");
    for (int id : { IDC_CHK_BGIMG, IDC_CHK_TEXTSHADOW, IDC_CHK_SHOWDATE, IDC_CHK_SHOWHEALTH,
                    IDC_EDT_TEXTSIZE, IDC_CMB_ALIGN, IDC_EDT_OFFSETX, IDC_EDT_OFFSETY }) {
        EnableWindow(FindCtrl(id), !corner);
    }
    bool bgImgOn = !corner && IsChecked(FindCtrl(IDC_CHK_BGIMG));
    EnableWindow(FindCtrl(IDC_CHK_BGRANDOM), bgImgOn);
    EnableWindow(FindCtrl(IDC_EDT_BGIMG), bgImgOn);
    EnableWindow(FindCtrl(IDC_BTN_BROWSE_BGIMG), bgImgOn);
    EnableWindow(FindCtrl(IDC_BTN_CLEAR_BGIMG), bgImgOn);
    EnableWindow(FindCtrl(IDC_CMB_BGIMGMODE), bgImgOn);

    bool clockOn = IsChecked(FindCtrl(IDC_CHK_SHOWCLOCK));
    EnableWindow(FindCtrl(IDC_CMB_CLOCKFMT), clockOn);
    EnableWindow(FindCtrl(IDC_EDT_CLOCKSIZE), !corner && clockOn);

    bool textOn = IsChecked(FindCtrl(IDC_CHK_SHOWTEXT));
    EnableWindow(FindCtrl(IDC_EDT_CUSTOMTEXT), textOn);
    EnableWindow(FindCtrl(IDC_CHK_RANDOMLINE), textOn);
    EnableWindow(FindCtrl(IDC_BTN_TAG_TIME), textOn);
    EnableWindow(FindCtrl(IDC_BTN_TAG_DATE), textOn);
    EnableWindow(FindCtrl(IDC_BTN_TAG_ELAPSED), textOn);
    EnableWindow(FindCtrl(IDC_BTN_TAG_HEALTH), textOn);
    EnableWindow(FindCtrl(IDC_BTN_TAG_BREAKS), textOn);
    EnableWindow(FindCtrl(IDC_BTN_TAG_WORKMIN), textOn);
}

void SettingsDialog::PopulateFromConfig(const AppConfig& cfg) {
    wchar_t buf[64]{};

    // Tab 0
    SetChecked(FindCtrl(IDC_CHK_AUTOFADE), cfg.autoFadeEnabled);
    SendMessageW(FindCtrl(IDC_CMB_REMINDER), CB_SETCURSEL, static_cast<WPARAM>(cfg.reminderMode), 0);
    SetWindowTextW(FindCtrl(IDC_EDT_ACTIVITY), std::to_wstring(cfg.activityTimeoutMin).c_str());
    SetWindowTextW(FindCtrl(IDC_EDT_IDLE), std::to_wstring(cfg.idleTimeoutMin).c_str());
    SetWindowTextW(FindCtrl(IDC_EDT_VALIDBREAK), std::to_wstring(cfg.validBreakSec).c_str());
    SetChecked(FindCtrl(IDC_CHK_FULLSCREEN), cfg.autoBlockFullscreen);

    swprintf_s(buf, L"%.1f", cfg.fadeInSec);
    SetWindowTextW(FindCtrl(IDC_EDT_FADEIN), buf);
    swprintf_s(buf, L"%.1f", cfg.fadeOutSec);
    SetWindowTextW(FindCtrl(IDC_EDT_FADEOUT), buf);

    SendMessageW(FindCtrl(IDC_CMB_MULTIMON), CB_SETCURSEL, (WPARAM)cfg.multiMonitorMode, 0);

    SetChecked(FindCtrl(IDC_CHK_SOUND), cfg.soundEnabled);
    SetWindowTextW(FindCtrl(IDC_EDT_SOUNDFILE), cfg.soundFile.c_str());
    SendMessageW(FindCtrl(IDC_SLD_SOUNDVOL), TBM_SETPOS, TRUE, (LPARAM)cfg.soundVolume);
    swprintf_s(buf, L"%d%%", cfg.soundVolume);
    SetWindowTextW(FindCtrl(IDC_LBL_SOUNDVOL), buf);
    SetChecked(FindCtrl(IDC_CHK_STARTUP), cfg.runAtStartup);

    // Tab 1
    SendMessageW(FindCtrl(IDC_SLD_OPACITY), TBM_SETPOS, TRUE, (LPARAM)cfg.maxOpacity);
    swprintf_s(buf, L"%d%%", cfg.maxOpacity);
    SetWindowTextW(FindCtrl(IDC_LBL_OPACITY), buf);

    m_bgColor = cfg.bgColor;
    m_fgColor = cfg.fgColor;
    UpdateColorLabel(IDC_LBL_BGCOLOR_HEX, m_bgColor);
    UpdateColorLabel(IDC_LBL_FGCOLOR_HEX, m_fgColor);
    InvalidateRect(FindCtrl(IDC_BTN_BGCOLOR_SWATCH), nullptr, TRUE);
    InvalidateRect(FindCtrl(IDC_BTN_FGCOLOR_SWATCH), nullptr, TRUE);

    SetChecked(FindCtrl(IDC_CHK_TEXTSHADOW), cfg.textShadow);
    SetChecked(FindCtrl(IDC_CHK_BGIMG), cfg.bgImageEnabled);
    SetChecked(FindCtrl(IDC_CHK_BGRANDOM), cfg.bgRandomImage);
    SetWindowTextW(FindCtrl(IDC_EDT_BGIMG), cfg.bgImagePath.c_str());
    SendMessageW(FindCtrl(IDC_CMB_BGIMGMODE), CB_SETCURSEL, (WPARAM)cfg.bgImageMode, 0);

    // Tab 2
    SetChecked(FindCtrl(IDC_CHK_SHOWCLOCK), cfg.showClock);
    SendMessageW(FindCtrl(IDC_CMB_CLOCKFMT), CB_SETCURSEL, (WPARAM)cfg.clockFormat, 0);
    SetChecked(FindCtrl(IDC_CHK_SHOWDATE), cfg.showDate);
    SetChecked(FindCtrl(IDC_CHK_SHOWTIMER), cfg.showBreakTimer);
    SetChecked(FindCtrl(IDC_CHK_SHOWHEALTH), cfg.showHealthIndex);
    SetChecked(FindCtrl(IDC_CHK_SHOWTEXT), cfg.showCustomText);

    HWND hFontCmb = FindCtrl(IDC_CMB_FONT);
    LRESULT idx = SendMessageW(hFontCmb, CB_FINDSTRINGEXACT, (WPARAM)-1, reinterpret_cast<LPARAM>(cfg.fontName.c_str()));
    if (idx != CB_ERR) {
        SendMessageW(hFontCmb, CB_SETCURSEL, (WPARAM)idx, 0);
    } else {
        SetWindowTextW(hFontCmb, cfg.fontName.c_str());
    }

    SetWindowTextW(FindCtrl(IDC_EDT_CLOCKSIZE), std::to_wstring(cfg.clockFontSize).c_str());
    SetWindowTextW(FindCtrl(IDC_EDT_TEXTSIZE), std::to_wstring(cfg.textFontSize).c_str());
    SendMessageW(FindCtrl(IDC_CMB_ALIGN), CB_SETCURSEL, (WPARAM)cfg.contentAlign, 0);
    SetWindowTextW(FindCtrl(IDC_EDT_OFFSETX), std::to_wstring(cfg.offsetX).c_str());
    SetWindowTextW(FindCtrl(IDC_EDT_OFFSETY), std::to_wstring(cfg.offsetY).c_str());

    SetWindowTextW(FindCtrl(IDC_EDT_CUSTOMTEXT), cfg.customText.c_str());
    SetChecked(FindCtrl(IDC_CHK_RANDOMLINE), cfg.randomTextLine);

    UpdateEnableStates();
}

static std::wstring GetCtrlText(HWND ctrl) {
    if (!ctrl) return {};
    int len = GetWindowTextLengthW(ctrl);
    if (len <= 0) return {};
    std::wstring s(len + 1, L'\0');
    int copied = GetWindowTextW(ctrl, &s[0], len + 1);
    s.resize(copied);
    return s;
}

static double ParseDoubleOr(const std::wstring& s, double def) {
    try { return std::stod(s); } catch (...) { return def; }
}

static int ParseIntOr(const std::wstring& s, int def) {
    try { return std::stoi(s); } catch (...) { return def; }
}

AppConfig SettingsDialog::ReadToConfig() const {
    AppConfig cfg;

    // Tab 0
    cfg.autoFadeEnabled = IsChecked(FindCtrl(IDC_CHK_AUTOFADE));
    cfg.reminderMode = static_cast<ReminderMode>(SendMessageW(FindCtrl(IDC_CMB_REMINDER), CB_GETCURSEL, 0, 0));
    cfg.activityTimeoutMin = ParseIntOr(GetCtrlText(FindCtrl(IDC_EDT_ACTIVITY)), 15);
    cfg.idleTimeoutMin = ParseIntOr(GetCtrlText(FindCtrl(IDC_EDT_IDLE)), 5);
    cfg.validBreakSec = ParseIntOr(GetCtrlText(FindCtrl(IDC_EDT_VALIDBREAK)), 20);
    cfg.autoBlockFullscreen = IsChecked(FindCtrl(IDC_CHK_FULLSCREEN));
    cfg.fadeInSec = ParseDoubleOr(GetCtrlText(FindCtrl(IDC_EDT_FADEIN)), 3.0);
    cfg.fadeOutSec = ParseDoubleOr(GetCtrlText(FindCtrl(IDC_EDT_FADEOUT)), 0.6);
    cfg.multiMonitorMode = (int)SendMessageW(FindCtrl(IDC_CMB_MULTIMON), CB_GETCURSEL, 0, 0);

    cfg.soundEnabled = IsChecked(FindCtrl(IDC_CHK_SOUND));
    cfg.soundFile = GetCtrlText(FindCtrl(IDC_EDT_SOUNDFILE));
    cfg.soundVolume = (int)SendMessageW(FindCtrl(IDC_SLD_SOUNDVOL), TBM_GETPOS, 0, 0);
    cfg.runAtStartup = IsChecked(FindCtrl(IDC_CHK_STARTUP));

    // Tab 1
    cfg.maxOpacity = (int)SendMessageW(FindCtrl(IDC_SLD_OPACITY), TBM_GETPOS, 0, 0);
    cfg.bgColor = m_bgColor;
    cfg.fgColor = m_fgColor;
    cfg.textShadow = IsChecked(FindCtrl(IDC_CHK_TEXTSHADOW));
    cfg.bgImageEnabled = IsChecked(FindCtrl(IDC_CHK_BGIMG));
    cfg.bgRandomImage = IsChecked(FindCtrl(IDC_CHK_BGRANDOM));
    cfg.bgImagePath = GetCtrlText(FindCtrl(IDC_EDT_BGIMG));
    cfg.bgImageMode = (int)SendMessageW(FindCtrl(IDC_CMB_BGIMGMODE), CB_GETCURSEL, 0, 0);

    // Tab 2
    cfg.showClock = IsChecked(FindCtrl(IDC_CHK_SHOWCLOCK));
    cfg.clockFormat = (int)SendMessageW(FindCtrl(IDC_CMB_CLOCKFMT), CB_GETCURSEL, 0, 0);
    cfg.showDate = IsChecked(FindCtrl(IDC_CHK_SHOWDATE));
    cfg.showBreakTimer = IsChecked(FindCtrl(IDC_CHK_SHOWTIMER));
    cfg.showHealthIndex = IsChecked(FindCtrl(IDC_CHK_SHOWHEALTH));
    cfg.showCustomText = IsChecked(FindCtrl(IDC_CHK_SHOWTEXT));
    cfg.fontName = GetCtrlText(FindCtrl(IDC_CMB_FONT));
    cfg.clockFontSize = ParseIntOr(GetCtrlText(FindCtrl(IDC_EDT_CLOCKSIZE)), 72);
    cfg.textFontSize = ParseIntOr(GetCtrlText(FindCtrl(IDC_EDT_TEXTSIZE)), 24);
    cfg.contentAlign = (int)SendMessageW(FindCtrl(IDC_CMB_ALIGN), CB_GETCURSEL, 0, 0);
    cfg.offsetX = ParseIntOr(GetCtrlText(FindCtrl(IDC_EDT_OFFSETX)), 0);
    cfg.offsetY = ParseIntOr(GetCtrlText(FindCtrl(IDC_EDT_OFFSETY)), 0);
    cfg.customText = GetCtrlText(FindCtrl(IDC_EDT_CUSTOMTEXT));
    cfg.randomTextLine = IsChecked(FindCtrl(IDC_CHK_RANDOMLINE));

    cfg.Clamp();
    return cfg;
}

void SettingsDialog::InsertVariableTag(const wchar_t* tag) {
    HWND hEdit = FindCtrl(IDC_EDT_CUSTOMTEXT);
    if (!hEdit) return;
    SendMessageW(hEdit, EM_REPLACESEL, TRUE, reinterpret_cast<LPARAM>(tag));
    SetFocus(hEdit);
}

static bool PickColorDialog(HWND owner, COLORREF& color, COLORREF customColors[16]) {
    CHOOSECOLORW cc{};
    cc.lStructSize = sizeof(cc);
    cc.hwndOwner = owner;
    cc.rgbResult = color;
    cc.lpCustColors = customColors;
    cc.Flags = CC_FULLOPEN | CC_RGBINIT;
    if (ChooseColorW(&cc)) {
        color = cc.rgbResult;
        return true;
    }
    return false;
}

static bool BrowseFileDialog(HWND owner, const wchar_t* filter, std::wstring& outPath) {
    wchar_t fileBuf[MAX_PATH * 2]{};
    if (!outPath.empty() && outPath.size() < std::size(fileBuf)) {
        wcscpy_s(fileBuf, outPath.c_str());
    }
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = filter;
    ofn.lpstrFile = fileBuf;
    ofn.nMaxFile = (DWORD)std::size(fileBuf);
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;
    if (GetOpenFileNameW(&ofn)) {
        outPath = fileBuf;
        return true;
    }
    return false;
}

LRESULT CALLBACK SettingsDialog::TabPageProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    auto* self = reinterpret_cast<SettingsDialog*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (self) {
        switch (msg) {
            case WM_COMMAND:
            case WM_HSCROLL:
            case WM_DRAWITEM:
                return self->HandleMessage(msg, wp, lp);
            case WM_CTLCOLORSTATIC:
            case WM_CTLCOLORBTN: {
                HDC hdc = reinterpret_cast<HDC>(wp);
                HWND ctrl = reinterpret_cast<HWND>(lp);
                if (ctrl == self->FindCtrl(IDC_LBL_RESET_NOTE)) {
                    SetTextColor(hdc, RGB(0, 118, 68));
                }
                SetBkColor(hdc, GetSysColor(COLOR_WINDOW));
                SetBkMode(hdc, OPAQUE);
                return reinterpret_cast<LRESULT>(GetSysColorBrush(COLOR_WINDOW));
            }
        }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT CALLBACK SettingsDialog::WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        auto* self = reinterpret_cast<SettingsDialog*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->m_hwnd = hwnd;
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    auto* self = reinterpret_cast<SettingsDialog*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (self) {
        return self->HandleMessage(msg, wp, lp);
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT SettingsDialog::HandleMessage(UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_DPICHANGED: {
            const UINT dpi = HIWORD(wp);
            if (!m_hTab || !dpi || dpi == m_dpi) break;
            // Reuse the DIP layout rather than scaling previously rounded pixels.
            // Keep even partially typed numbers, e.g. "0." in the fade duration.
            const AppConfig draft = ReadToConfig();
            const int focused = GetDlgCtrlID(GetFocus());
            const int edits[] = { IDC_EDT_ACTIVITY, IDC_EDT_IDLE, IDC_EDT_VALIDBREAK,
                IDC_EDT_FADEIN, IDC_EDT_FADEOUT, IDC_EDT_CLOCKSIZE, IDC_EDT_TEXTSIZE,
                IDC_EDT_OFFSETX, IDC_EDT_OFFSETY };
            std::wstring raw[std::size(edits)];
            for (size_t i = 0; i < std::size(edits); ++i) raw[i] = GetCtrlText(FindCtrl(edits[i]));

            m_dpi = dpi;
            const auto& r = *reinterpret_cast<const RECT*>(lp);
            SetWindowPos(m_hwnd, nullptr, r.left, r.top, r.right - r.left, r.bottom - r.top,
                         SWP_NOZORDER | SWP_NOACTIVATE);
            SendMessageW(m_hwnd, WM_SETREDRAW, FALSE, 0);
            m_hTab = nullptr;
            while (HWND child = GetWindow(m_hwnd, GW_CHILD)) DestroyWindow(child);
            for (auto& page : m_tabPages) page = nullptr;
            BuildUI();
            PopulateFromConfig(draft);
            for (size_t i = 0; i < std::size(edits); ++i) SetWindowTextW(FindCtrl(edits[i]), raw[i].c_str());
            SwitchTab(m_currentTab);
            SendMessageW(m_hwnd, WM_SETREDRAW, TRUE, 0);
            RedrawWindow(m_hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_FRAME | RDW_ALLCHILDREN);
            if (focused > 0 && GetForegroundWindow() == m_hwnd) SetFocus(FindCtrl(focused));
            return 0;
        }
        case WM_NOTIFY: {
            auto* hdr = reinterpret_cast<NMHDR*>(lp);
            if (hdr && hdr->idFrom == IDC_TAB && hdr->code == TCN_SELCHANGE) {
                SwitchTab(TabCtrl_GetCurSel(m_hTab));
            }
            return 0;
        }
        case WM_HSCROLL: {
            HWND ctrl = reinterpret_cast<HWND>(lp);
            wchar_t buf[32]{};
            if (ctrl == FindCtrl(IDC_SLD_OPACITY)) {
                int pos = (int)SendMessageW(ctrl, TBM_GETPOS, 0, 0);
                swprintf_s(buf, L"%d%%", pos);
                SetWindowTextW(FindCtrl(IDC_LBL_OPACITY), buf);
            } else if (ctrl == FindCtrl(IDC_SLD_SOUNDVOL)) {
                int pos = (int)SendMessageW(ctrl, TBM_GETPOS, 0, 0);
                swprintf_s(buf, L"%d%%", pos);
                SetWindowTextW(FindCtrl(IDC_LBL_SOUNDVOL), buf);
            }
            return 0;
        }
        case WM_DRAWITEM: {
            auto* dis = reinterpret_cast<DRAWITEMSTRUCT*>(lp);
            if (dis && (dis->CtlID == IDC_BTN_BGCOLOR_SWATCH || dis->CtlID == IDC_BTN_FGCOLOR_SWATCH)) {
                COLORREF col = (dis->CtlID == IDC_BTN_BGCOLOR_SWATCH) ? m_bgColor : m_fgColor;
                HBRUSH br = CreateSolidBrush(col);
                FillRect(dis->hDC, &dis->rcItem, br);
                DeleteObject(br);
                FrameRect(dis->hDC, &dis->rcItem, reinterpret_cast<HBRUSH>(GetStockObject(GRAY_BRUSH)));
                return TRUE;
            }
            break;
        }
        case WM_COMMAND: {
            int id = LOWORD(wp);
            switch (id) {
                case IDC_CMB_REMINDER:
                    if (HIWORD(wp) == CBN_SELCHANGE) UpdateEnableStates();
                    return 0;
                case IDC_CHK_SOUND:
                case IDC_CHK_BGIMG:
                case IDC_CHK_SHOWCLOCK:
                case IDC_CHK_SHOWTEXT:
                    UpdateEnableStates();
                    return 0;

                case IDC_BTN_BGCOLOR_SWATCH:
                case IDC_BTN_BGCOLOR_PICK:
                    if (PickColorDialog(m_hwnd, m_bgColor, m_customColors)) {
                        UpdateColorLabel(IDC_LBL_BGCOLOR_HEX, m_bgColor);
                        InvalidateRect(FindCtrl(IDC_BTN_BGCOLOR_SWATCH), nullptr, TRUE);
                    }
                    return 0;

                case IDC_BTN_FGCOLOR_SWATCH:
                case IDC_BTN_FGCOLOR_PICK:
                    if (PickColorDialog(m_hwnd, m_fgColor, m_customColors)) {
                        UpdateColorLabel(IDC_LBL_FGCOLOR_HEX, m_fgColor);
                        InvalidateRect(FindCtrl(IDC_BTN_FGCOLOR_SWATCH), nullptr, TRUE);
                    }
                    return 0;

                case IDC_BTN_BROWSE_BGIMG: {
                    std::wstring path = GetCtrlText(FindCtrl(IDC_EDT_BGIMG));
                    if (BrowseFileDialog(m_hwnd,
                        L"图片文件 (*.jpg;*.jpeg;*.png;*.bmp;*.gif)\0*.jpg;*.jpeg;*.png;*.bmp;*.gif\0所有文件 (*.*)\0*.*\0",
                        path)) {
                        SetWindowTextW(FindCtrl(IDC_EDT_BGIMG), path.c_str());
                    }
                    return 0;
                }
                case IDC_BTN_CLEAR_BGIMG:
                    SetWindowTextW(FindCtrl(IDC_EDT_BGIMG), L"");
                    return 0;

                case IDC_BTN_BROWSE_SOUND: {
                    std::wstring path = GetCtrlText(FindCtrl(IDC_EDT_SOUNDFILE));
                    if (BrowseFileDialog(m_hwnd,
                        L"音频文件 (*.wav;*.mp3;*.wma)\0*.wav;*.mp3;*.wma\0所有文件 (*.*)\0*.*\0",
                        path)) {
                        SetWindowTextW(FindCtrl(IDC_EDT_SOUNDFILE), path.c_str());
                    }
                    return 0;
                }
                case IDC_BTN_TEST_SOUND: {
                    std::wstring path = GetCtrlText(FindCtrl(IDC_EDT_SOUNDFILE));
                    int vol = (int)SendMessageW(FindCtrl(IDC_SLD_SOUNDVOL), TBM_GETPOS, 0, 0);
                    if (path.empty()) {
                        MessageBoxW(m_hwnd, L"请先选择一个音频文件（WAV / MP3）。", L"提示", MB_OK | MB_ICONINFORMATION);
                    } else {
                        SoundPlayer::Play(path, vol);
                    }
                    return 0;
                }

                case IDC_BTN_TAG_TIME:    InsertVariableTag(L"{time}"); return 0;
                case IDC_BTN_TAG_DATE:    InsertVariableTag(L"{date}"); return 0;
                case IDC_BTN_TAG_ELAPSED: InsertVariableTag(L"{elapsed}"); return 0;
                case IDC_BTN_TAG_HEALTH:  InsertVariableTag(L"{health}"); return 0;
                case IDC_BTN_TAG_BREAKS:  InsertVariableTag(L"{breaks}"); return 0;
                case IDC_BTN_TAG_WORKMIN: InsertVariableTag(L"{work_min}"); return 0;

                case IDC_BTN_PREVIEW:
                    if (onPreviewConfig) {
                        onPreviewConfig(ReadToConfig());
                    }
                    return 0;

                case IDC_BTN_RESETDEF: {
                    if (MessageBoxW(m_hwnd, L"确定将所有选项恢复为默认设置吗？\n（恢复后点击「确定」或「应用」生效）",
                                    L"恢复默认", MB_YESNO | MB_ICONQUESTION) == IDYES) {
                        AppConfig def;
                        def.ResetToDefaults();
                        PopulateFromConfig(def);
                    }
                    return 0;
                }

                case IDC_BTN_APPLY:
                    if (onApplyConfig) {
                        onApplyConfig(ReadToConfig());
                    }
                    return 0;

                case IDOK:
                case IDC_BTN_OK:
                    if (onApplyConfig) {
                        onApplyConfig(ReadToConfig());
                    }
                    DestroyWindow(m_hwnd);
                    return 0;

                case IDCANCEL:
                case IDC_BTN_CANCEL:
                    DestroyWindow(m_hwnd);
                    return 0;
            }
            break;
        }
        case WM_CLOSE:
            DestroyWindow(m_hwnd);
            return 0;
        case WM_DESTROY:
            SoundPlayer::Stop();
            if (m_hFont) { DeleteObject(m_hFont); m_hFont = nullptr; }
            if (m_hNoteFont) { DeleteObject(m_hNoteFont); m_hNoteFont = nullptr; }
            for (int i = 0; i < 3; ++i) m_tabPages[i] = nullptr;
            m_hTab = nullptr;
            return 0;
        case WM_NCDESTROY: {
            HWND window = m_hwnd;
            m_hwnd = nullptr;
            return DefWindowProcW(window, msg, wp, lp);
        }
    }
    return DefWindowProcW(m_hwnd, msg, wp, lp);
}
