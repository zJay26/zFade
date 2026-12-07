#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <functional>
#include "config.h"

class SettingsDialog {
public:
    SettingsDialog();
    ~SettingsDialog();

    bool Initialize(HINSTANCE hInst);
    void Show(HWND parentHwnd, const AppConfig& currentCfg);
    void Close();
    bool IsOpen() const { return m_hwnd != nullptr && IsWindow(m_hwnd); }
    HWND GetHwnd() const { return m_hwnd; }

    std::function<void(const AppConfig&)> onApplyConfig;
    std::function<void(const AppConfig&)> onPreviewConfig;

private:
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    static LRESULT CALLBACK TabPageProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    LRESULT HandleMessage(UINT msg, WPARAM wp, LPARAM lp);

    void BuildUI();
    void SwitchTab(int tabIdx);
    void PopulateFromConfig(const AppConfig& cfg);
    AppConfig ReadToConfig() const;
    void UpdateColorLabel(int hexStaticId, COLORREF col);
    void UpdateEnableStates();
    void InsertVariableTag(const wchar_t* tag);
    void PopulateFontList(HWND hCombo);

    HWND FindCtrl(int id) const;
    int S(int px) const { return MulDiv(px, (int)m_dpi, 96); }
    HWND AddCtrl(const wchar_t* cls, const wchar_t* text, DWORD style, DWORD exStyle,
                 int x, int y, int w, int h, int id, int tabGroup);

    HINSTANCE m_hInst = nullptr;
    ATOM m_wndClass = 0;
    ATOM m_pageClass = 0;
    HWND m_hwnd = nullptr;
    HWND m_hTab = nullptr;
    HWND m_tabPages[3]{};
    HFONT m_hFont = nullptr;
    HFONT m_hNoteFont = nullptr;
    HICON m_hIcon = nullptr;
    UINT m_dpi = 96;

    COLORREF m_bgColor = RGB(0, 128, 64);
    COLORREF m_fgColor = RGB(255, 255, 255);
    COLORREF m_customColors[16]{};

    int m_currentTab = 0;
};
