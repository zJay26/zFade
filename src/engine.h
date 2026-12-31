#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <functional>
#include <string>
#include "config.h"

enum class FadeState {
    Hidden = 0,
    FadingIn,
    Holding,
    FadingOut
};

enum class FadeTrigger {
    Auto = 0,
    Manual,
    Preview
};

class OverlayManager;

class FadeEngine {
public:
    FadeEngine(AppConfig& cfg, AppStats& stats, OverlayManager& overlay);

    void Initialize();
    // Returns desired next timer interval in ms (16ms during fade, 100ms holding, 200ms hidden)
    UINT Tick();

    // User actions
    void ToggleManualFade();
    void ToggleFadeFromTray();
    void StartPreview(const AppConfig& previewCfg);
    void StopOverlayImmediate();
    void ResetWorkTimer();
    void SetAutoFadeEnabled(bool enabled);

    // Temporary pause helpers
    void PauseForMinutes(int minutes);
    void PauseUntilMidnight();
    void ResumeFromPause();
    bool IsTemporarilyPaused() const;
    int GetPauseRemainingSeconds() const;

    // System events
    void OnSessionLock(bool locked);
    void OnPowerResume();
    void OnConfigChanged();
    void OnDisplayChanged();

    // Status queries (for tray icon & tooltip)
    FadeState GetState() const { return m_state; }
    bool IsAutoFadeEffectivelyActive() const;
    bool IsFullscreenBlocked() const { return m_fullscreenBlocked; }
    int GetRemainingWorkSeconds() const;
    int GetBreakElapsedSeconds() const;
    std::wstring GetTooltipText() const;

    std::function<void()> onStateOrIconChanged;

private:
    enum class Dismissal { Animated, Immediate };

    void StartFadeIn(FadeTrigger trigger, const AppConfig* overrideCfg);
    void DismissOverlay(bool countAndReset, Dismissal dismissal = Dismissal::Animated);
    bool CheckUserDismissInput(ULONGLONG now);
    bool IsFullscreenAppActive() const;
    void UpdateActiveConfigForRender(const AppConfig& renderCfg, bool pickNewMedia);
    void NotifyChanged();

    AppConfig& m_cfg;
    AppStats& m_stats;
    OverlayManager& m_overlay;

    FadeState m_state = FadeState::Hidden;
    FadeTrigger m_trigger = FadeTrigger::Auto;
    AppConfig m_activeRenderCfg;

    ULONGLONG m_lastTick = 0;
    ULONGLONG m_activeElapsedMs = 0;
    bool m_sessionStarted = false;
    ULONGLONG m_overtimeStartTick = 0;
    bool m_fullscreenBlocked = false;
    bool m_sessionLocked = false;

    // Temporary pause
    bool m_tempPaused = false;
    ULONGLONG m_pauseUntilTick = 0;
    bool m_pauseUntilMidnight = false;
    WORD m_pauseStartDay = 0;

    // Fade animation & dismissal tracking
    ULONGLONG m_fadeAnimStartTick = 0;
    ULONGLONG m_breakStartTick = 0;
    ULONGLONG m_lastContentRefreshTick = 0;
    double m_currentAlpha = 0.0;       // 0.0 .. 255.0
    double m_fadeOutStartAlpha = 0.0;
    double m_targetAlpha = 216.0;

    // Input detection while overlay is active
    bool m_inputArmed = false;
    ULONGLONG m_mouseReleasedTick = 0;
    DWORD m_baselineInputTime = 0;
    POINT m_fadeStartCursor{};
    POINT m_lastCursor{};

    // Throttled fullscreen check
    ULONGLONG m_lastFsCheckTick = 0;
    bool m_cachedFsResult = false;
};
