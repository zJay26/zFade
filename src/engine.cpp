#include "engine.h"
#include "overlay.h"
#include "sound.h"
#include <shellapi.h>
#include <cmath>
#include <cstdio>

FadeEngine::FadeEngine(AppConfig& cfg, AppStats& stats, OverlayManager& overlay)
    : m_cfg(cfg), m_stats(stats), m_overlay(overlay) {
    m_activeRenderCfg = cfg;
}

void FadeEngine::Initialize() {
    m_lastTick = GetTickCount64();
    m_activeElapsedMs = 0;
    m_sessionStarted = false;
    m_overtimeStartTick = 0;
    m_state = FadeState::Hidden;
    m_activeRenderCfg = m_cfg;
}

void FadeEngine::NotifyChanged() {
    if (onStateOrIconChanged) {
        onStateOrIconChanged();
    }
}

void FadeEngine::ResetWorkTimer() {
    m_activeElapsedMs = 0;
    m_sessionStarted = false;
    m_overtimeStartTick = 0;
    m_fullscreenBlocked = false;
    NotifyChanged();
}

void FadeEngine::SetAutoFadeEnabled(bool enabled) {
    m_cfg.autoFadeEnabled = enabled;
    if (enabled) {
        m_tempPaused = false;
        m_pauseUntilMidnight = false;
        m_activeElapsedMs = 0;
        m_sessionStarted = false;
        m_overtimeStartTick = 0;
    }
    ConfigManager::Save(m_cfg, m_stats);
    NotifyChanged();
}

void FadeEngine::PauseForMinutes(int minutes) {
    m_tempPaused = true;
    m_pauseUntilMidnight = false;
    m_pauseUntilTick = GetTickCount64() + (ULONGLONG)minutes * 60000ULL;
    m_activeElapsedMs = 0;
    m_sessionStarted = false;
    m_overtimeStartTick = 0;
    if (m_state == FadeState::FadingIn || m_state == FadeState::Holding) {
        DismissOverlay(false);
    }
    NotifyChanged();
}

void FadeEngine::PauseUntilMidnight() {
    SYSTEMTIME st{};
    GetLocalTime(&st);
    m_tempPaused = true;
    m_pauseUntilMidnight = true;
    m_pauseStartDay = st.wDay;
    m_activeElapsedMs = 0;
    m_sessionStarted = false;
    m_overtimeStartTick = 0;
    if (m_state == FadeState::FadingIn || m_state == FadeState::Holding) {
        DismissOverlay(false);
    }
    NotifyChanged();
}

void FadeEngine::ResumeFromPause() {
    m_tempPaused = false;
    m_pauseUntilMidnight = false;
    m_activeElapsedMs = 0;
    m_sessionStarted = false;
    m_overtimeStartTick = 0;
    NotifyChanged();
}

bool FadeEngine::IsTemporarilyPaused() const {
    return m_tempPaused;
}

int FadeEngine::GetPauseRemainingSeconds() const {
    if (!m_tempPaused || m_pauseUntilMidnight) return 0;
    ULONGLONG now = GetTickCount64();
    if (now >= m_pauseUntilTick) return 0;
    return (int)((m_pauseUntilTick - now + 999) / 1000);
}

bool FadeEngine::IsAutoFadeEffectivelyActive() const {
    return m_cfg.autoFadeEnabled && !m_tempPaused;
}

void FadeEngine::OnSessionLock(bool locked) {
    m_sessionLocked = locked;
    if (locked) {
        if (m_state != FadeState::Hidden) {
            StopOverlayImmediate();
        }
        m_activeElapsedMs = 0;
        m_sessionStarted = false;
        m_overtimeStartTick = 0;
        NotifyChanged();
    } else {
        m_lastTick = GetTickCount64();
        m_activeElapsedMs = 0;
        m_sessionStarted = false;
        m_overtimeStartTick = 0;
        NotifyChanged();
    }
}

void FadeEngine::OnPowerResume() {
    if (m_state != FadeState::Hidden) {
        StopOverlayImmediate();
    }
    m_lastTick = GetTickCount64();
    m_activeElapsedMs = 0;
    m_sessionStarted = false;
    m_overtimeStartTick = 0;
    NotifyChanged();
}

void FadeEngine::OnDisplayChanged() {
    if (m_state == FadeState::Hidden) return;
    // Preserve unsaved preview settings, random media, elapsed time and animation phase.
    UpdateActiveConfigForRender(m_activeRenderCfg, false);
}

void FadeEngine::OnConfigChanged() {
    ULONGLONG maxWorkMs = (ULONGLONG)m_cfg.activityTimeoutMin * 60000ULL;
    if (m_activeElapsedMs > maxWorkMs) {
        m_activeElapsedMs = maxWorkMs;
    }
    if (m_state == FadeState::FadingIn || m_state == FadeState::Holding) {
        m_targetAlpha = (m_cfg.maxOpacity * 255.0) / 100.0;
        if (m_state == FadeState::Holding) m_currentAlpha = m_targetAlpha;
        const bool mediaChanged = m_activeRenderCfg.customText != m_cfg.customText ||
            m_activeRenderCfg.randomTextLine != m_cfg.randomTextLine ||
            m_activeRenderCfg.bgImagePath != m_cfg.bgImagePath ||
            m_activeRenderCfg.bgRandomImage != m_cfg.bgRandomImage;
        UpdateActiveConfigForRender(m_cfg, mediaChanged);
    }
    NotifyChanged();
}

void FadeEngine::ToggleManualFade() {
    if (m_state == FadeState::FadingIn || m_state == FadeState::Holding) {
        DismissOverlay(m_trigger == FadeTrigger::Auto);
    } else {
        StartFadeIn(FadeTrigger::Manual, nullptr);
    }
}

void FadeEngine::ToggleFadeFromTray() {
    if (m_state == FadeState::Hidden) {
        StartFadeIn(FadeTrigger::Manual, nullptr);
    } else {
        // A fade-out in progress has already handled the break and timer.
        const bool countAndReset = m_state != FadeState::FadingOut && m_trigger == FadeTrigger::Auto;
        DismissOverlay(countAndReset, Dismissal::Immediate);
    }
}

void FadeEngine::StartPreview(const AppConfig& previewCfg) {
    StartFadeIn(FadeTrigger::Preview, &previewCfg);
}

void FadeEngine::StopOverlayImmediate() {
    m_overlay.HideAll();
    SoundPlayer::Stop();
    m_currentAlpha = 0.0;
    m_state = FadeState::Hidden;
    NotifyChanged();
}

void FadeEngine::UpdateActiveConfigForRender(const AppConfig& renderCfg, bool pickNewMedia) {
    if (&renderCfg != &m_activeRenderCfg) m_activeRenderCfg = renderCfg;
    m_overlay.PrepareSession(m_activeRenderCfg, m_stats, pickNewMedia);
    m_overlay.RenderContent(m_activeRenderCfg, m_stats, GetBreakElapsedSeconds());
    m_overlay.ShowAll(static_cast<BYTE>(std::round(m_currentAlpha)));
}

void FadeEngine::StartFadeIn(FadeTrigger trigger, const AppConfig* overrideCfg) {
    if (m_state != FadeState::Hidden) SoundPlayer::Stop();
    m_trigger = trigger;
    const AppConfig& cfgToUse = overrideCfg ? *overrideCfg : m_cfg;

    ULONGLONG now = GetTickCount64();
    m_fadeAnimStartTick = now;
    m_breakStartTick = now;
    m_lastContentRefreshTick = now;
    m_targetAlpha = (cfgToUse.maxOpacity * 255.0) / 100.0;
    if (m_targetAlpha < 10.0) m_targetAlpha = 10.0;
    if (m_targetAlpha > 255.0) m_targetAlpha = 255.0;

    m_currentAlpha = 0.0;

    // Prepare windows and initial frame
    UpdateActiveConfigForRender(cfgToUse, true);

    // Input dismissal is only armed after fade-in finishes (upon entering Holding).
    m_inputArmed = false;
    m_mouseReleasedTick = 0;

    if (cfgToUse.soundEnabled && !cfgToUse.soundFile.empty() && trigger != FadeTrigger::Preview) {
        SoundPlayer::Play(cfgToUse.soundFile, cfgToUse.soundVolume);
    }

    m_state = FadeState::FadingIn;
    NotifyChanged();
}

void FadeEngine::DismissOverlay(bool countAndReset, Dismissal dismissal) {
    ULONGLONG now = GetTickCount64();
    const bool recordBreak = countAndReset && m_trigger == FadeTrigger::Auto;

    if (countAndReset) {
        // Record Health Index stat for automatic breaks (if user displays Health Index)
        if (recordBreak) {
            ULONGLONG restedSec = (now >= m_breakStartTick) ? (now - m_breakStartTick) / 1000ULL : 0;
            bool validBreak = (restedSec >= (ULONGLONG)m_cfg.validBreakSec);
            m_stats.RecordBreak(validBreak);
        }

        // KEY REQUIREMENT #1:
        // Whenever user interaction dismisses the overlay — regardless of how briefly it appeared
        // (even 0.3s into fade-in!) — UNCONDITIONALLY reset the work timer to a full interval.
        // Never re-trigger shortly afterwards.
        m_activeElapsedMs = 0;
        m_sessionStarted = true;
        m_overtimeStartTick = 0;
        m_fullscreenBlocked = false;
    }

    if (dismissal == Dismissal::Immediate || m_currentAlpha <= 1.0) {
        StopOverlayImmediate();
    } else {
        SoundPlayer::Stop();
        m_fadeOutStartAlpha = m_currentAlpha;
        m_fadeAnimStartTick = now;
        m_state = FadeState::FadingOut;
        NotifyChanged();
    }

    if (recordBreak) {
        ConfigManager::Save(m_cfg, m_stats);
    }
}

bool FadeEngine::CheckUserDismissInput(ULONGLONG now) {
    if (!m_inputArmed) {
        // Wait for mouse buttons to be released after clicking tray / Preview button
        bool btnDown = ((GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0) ||
                       ((GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0);
        if (btnDown) {
            m_mouseReleasedTick = 0;
            return false;
        }
        if (m_mouseReleasedTick == 0) {
            m_mouseReleasedTick = now;
            return false;
        }
        if (now - m_mouseReleasedTick < 260) {
            return false;
        }
        // Snapshot baseline now that click is completely finished
        LASTINPUTINFO lii{ sizeof(LASTINPUTINFO), 0 };
        GetLastInputInfo(&lii);
        m_baselineInputTime = lii.dwTime;
        GetCursorPos(&m_fadeStartCursor);
        m_lastCursor = m_fadeStartCursor;
        m_inputArmed = true;
        return false;
    }

    LASTINPUTINFO lii{ sizeof(LASTINPUTINFO), 0 };
    if (!GetLastInputInfo(&lii)) return false;

    if (lii.dwTime == m_baselineInputTime) {
        return false;
    }

    // New input occurred! Distinguish deliberate input from tiny optical mouse jitter (< 10px).
    POINT cur{};
    GetCursorPos(&cur);

    // If cursor position didn't change at all, input was keyboard / click / wheel -> dismiss immediately!
    if (cur.x == m_lastCursor.x && cur.y == m_lastCursor.y) {
        return true;
    }

    int dx = cur.x - m_fadeStartCursor.x;
    int dy = cur.y - m_fadeStartCursor.y;
    if (dx * dx + dy * dy >= 100) { // >= 10 px movement from fade start
        return true;
    }

    // Tiny sensor jitter (< 10px): accept as baseline but keep fadeStartCursor fixed
    m_baselineInputTime = lii.dwTime;
    m_lastCursor = cur;
    return false;
}

bool FadeEngine::IsFullscreenAppActive() const {
    // 1. Official Windows notification state API (catches D3D games, presentations, busy apps)
    QUERY_USER_NOTIFICATION_STATE quns = QUNS_ACCEPTS_NOTIFICATIONS;
    if (SUCCEEDED(SHQueryUserNotificationState(&quns))) {
        if (quns == QUNS_BUSY ||
            quns == QUNS_RUNNING_D3D_FULL_SCREEN ||
            quns == QUNS_PRESENTATION_MODE) {
            return true;
        }
    }

    // 2. Borderless fullscreen video/browser/game check
    HWND fg = GetForegroundWindow();
    if (!fg || !IsWindowVisible(fg) || IsIconic(fg)) return false;
    if (m_overlay.IsOverlayWindow(fg)) return false;

    wchar_t cls[128]{};
    GetClassNameW(fg, cls, (int)std::size(cls));
    if (wcscmp(cls, L"Progman") == 0 ||
        wcscmp(cls, L"WorkerW") == 0 ||
        wcscmp(cls, L"Shell_TrayWnd") == 0 ||
        wcscmp(cls, L"Shell_SecondaryTrayWnd") == 0 ||
        wcscmp(cls, L"Windows.UI.Core.CoreWindow") == 0) {
        return false;
    }

    RECT rcWin{};
    if (!GetWindowRect(fg, &rcWin)) return false;

    HMONITOR hMon = MonitorFromWindow(fg, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{ sizeof(MONITORINFO) };
    if (!GetMonitorInfoW(hMon, &mi)) return false;

    bool coversMonitor =
        rcWin.left <= mi.rcMonitor.left + 1 &&
        rcWin.top <= mi.rcMonitor.top + 1 &&
        rcWin.right >= mi.rcMonitor.right - 1 &&
        rcWin.bottom >= mi.rcMonitor.bottom - 1;

    if (!coversMonitor) return false;

    // Exclude normal maximized windows with standard caption unless truly borderless/fullscreen
    LONG_PTR style = GetWindowLongPtrW(fg, GWL_STYLE);
    bool hasCaption = (style & WS_CAPTION) == WS_CAPTION;
    if (!hasCaption) {
        return true;
    }

    // Some apps keep WS_CAPTION style bit even in fullscreen if rect covers taskbar completely
    bool coversWorkAreaCompletely =
        (mi.rcMonitor.bottom > mi.rcWork.bottom && rcWin.bottom >= mi.rcMonitor.bottom) ||
        (mi.rcMonitor.top < mi.rcWork.top && rcWin.top <= mi.rcMonitor.top) ||
        (mi.rcMonitor.left < mi.rcWork.left && rcWin.left <= mi.rcMonitor.left) ||
        (mi.rcMonitor.right > mi.rcWork.right && rcWin.right >= mi.rcMonitor.right);

    return coversWorkAreaCompletely;
}

UINT FadeEngine::Tick() {
    ULONGLONG now = GetTickCount64();
    ULONGLONG deltaMs = (now >= m_lastTick) ? (now - m_lastTick) : 0;
    m_lastTick = now;

    // Detect system sleep / unexpected clock jump (> 30s between ticks)
    if (deltaMs > 30000ULL) {
        OnPowerResume();
        return 200;
    }

    if (m_sessionLocked) {
        return 500;
    }

    // Check temporary pause expiration
    if (m_tempPaused) {
        if (m_pauseUntilMidnight) {
            SYSTEMTIME st{};
            GetLocalTime(&st);
            if (st.wDay != m_pauseStartDay) {
                ResumeFromPause();
            }
        } else if (now >= m_pauseUntilTick) {
            ResumeFromPause();
        }
    }

    // --- State: FadingIn ---
    // Ignore keyboard/mouse input while fading in so the fade-in animation always completes smoothly.
    // Dismissal input is armed only after fade-in finishes and enters Holding.
    if (m_state == FadeState::FadingIn) {
        double durationMs = m_activeRenderCfg.fadeInSec * 1000.0;
        if (durationMs < 100.0) durationMs = 100.0;
        double t = (double)(now - m_fadeAnimStartTick) / durationMs;
        if (t >= 1.0) {
            t = 1.0;
            m_currentAlpha = m_targetAlpha;
            m_overlay.SetAlpha((BYTE)std::round(m_currentAlpha));
            m_state = FadeState::Holding;

            bool btnDown = ((GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0) ||
                           ((GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0);
            if (m_trigger != FadeTrigger::Auto && btnDown) {
                m_inputArmed = false;
                m_mouseReleasedTick = 0;
            } else {
                LASTINPUTINFO lii{ sizeof(LASTINPUTINFO), 0 };
                GetLastInputInfo(&lii);
                m_baselineInputTime = lii.dwTime;
                GetCursorPos(&m_fadeStartCursor);
                m_lastCursor = m_fadeStartCursor;
                m_inputArmed = true;
            }
            NotifyChanged();
        } else {
            // Smooth cubic ease-in-out curve for gentle FadeTop feel
            double eased = (t < 0.5) ? (2.0 * t * t) : (1.0 - std::pow(-2.0 * t + 2.0, 2.0) / 2.0);
            m_currentAlpha = m_targetAlpha * eased;
            m_overlay.SetAlpha((BYTE)std::round(m_currentAlpha));
        }

        if (now - m_lastContentRefreshTick >= 1000ULL) {
            m_lastContentRefreshTick = now;
            m_overlay.RenderContent(m_activeRenderCfg, m_stats, GetBreakElapsedSeconds());
        }
        return 16;
    }

    // --- State: Holding ---
    if (m_state == FadeState::Holding) {
        if (CheckUserDismissInput(now)) {
            DismissOverlay(m_trigger != FadeTrigger::Preview);
            return 16;
        }

        if (now - m_lastContentRefreshTick >= 1000ULL) {
            m_lastContentRefreshTick = now;
            m_overlay.RenderContent(m_activeRenderCfg, m_stats, GetBreakElapsedSeconds());
        }
        return 60;
    }

    // --- State: FadingOut ---
    if (m_state == FadeState::FadingOut) {
        double ratio = (m_targetAlpha > 1.0) ? (m_fadeOutStartAlpha / m_targetAlpha) : 1.0;
        if (ratio < 0.25) ratio = 0.25;
        double durationMs = m_activeRenderCfg.fadeOutSec * 1000.0 * ratio;
        if (durationMs < 80.0) durationMs = 80.0;

        double t = (double)(now - m_fadeAnimStartTick) / durationMs;
        if (t >= 1.0) {
            m_currentAlpha = 0.0;
            m_overlay.HideAll();
            m_state = FadeState::Hidden;
            NotifyChanged();
            return 200;
        } else {
            // Snappy ease-out
            double eased = 1.0 - (1.0 - t) * (1.0 - t);
            m_currentAlpha = m_fadeOutStartAlpha * (1.0 - eased);
            if (m_currentAlpha < 0.0) m_currentAlpha = 0.0;
            m_overlay.SetAlpha((BYTE)std::round(m_currentAlpha));
            return 16;
        }
    }

    // --- State: Hidden (monitoring activity) ---
    if (!IsAutoFadeEffectivelyActive()) {
        m_fullscreenBlocked = false;
        return 250;
    }

    LASTINPUTINFO lii{ sizeof(LASTINPUTINFO), 0 };
    DWORD idleMs = 0;
    if (GetLastInputInfo(&lii)) {
        idleMs = GetTickCount() - lii.dwTime;
    }

    ULONGLONG idleResetMs = (ULONGLONG)m_cfg.idleTimeoutMin * 60000ULL;
    ULONGLONG workLimitMs = (ULONGLONG)m_cfg.activityTimeoutMin * 60000ULL;

    if (idleMs >= idleResetMs) {
        // User naturally stepped away for idle_timeout -> reset continuous work timer!
        if (m_activeElapsedMs > 0 || m_sessionStarted) {
            m_activeElapsedMs = 0;
            m_sessionStarted = false;
            m_overtimeStartTick = 0;
            m_fullscreenBlocked = false;
        }
        return 250;
    }

    if (!m_sessionStarted) {
        // Start counting when actual user activity happens
        if (idleMs < 3000) {
            m_sessionStarted = true;
            m_activeElapsedMs = 0;
            m_overtimeStartTick = 0;
        }
        return 250;
    }

    m_activeElapsedMs += deltaMs;

    if (m_activeElapsedMs >= workLimitMs) {
        m_activeElapsedMs = workLimitMs;

        // Check fullscreen auto-block (throttled to every 800ms)
        if (m_cfg.autoBlockFullscreen) {
            if (now - m_lastFsCheckTick >= 800ULL) {
                m_lastFsCheckTick = now;
                m_cachedFsResult = IsFullscreenAppActive();
            }
            if (m_cachedFsResult) {
                if (!m_fullscreenBlocked) {
                    m_fullscreenBlocked = true;
                    NotifyChanged();
                }
                return 250;
            }
        }
        if (m_fullscreenBlocked) {
            m_fullscreenBlocked = false;
            NotifyChanged();
        }

        // Wait for a brief natural pause before starting fade-in so we don't immediately clash with
        // an active keystroke or mouse drag (which would immediately dismiss and reset the timer).
        if (m_overtimeStartTick == 0) {
            m_overtimeStartTick = now;
        }
        ULONGLONG overtimeElapsed = now - m_overtimeStartTick;
        DWORD requiredLullMs = (overtimeElapsed < 30000ULL) ? 1200 : 350;
        if (idleMs >= requiredLullMs) {
            StartFadeIn(FadeTrigger::Auto, nullptr);
            return 16;
        }
    } else {
        m_overtimeStartTick = 0;
        m_fullscreenBlocked = false;
    }

    return 250;
}

int FadeEngine::GetRemainingWorkSeconds() const {
    ULONGLONG workLimitMs = (ULONGLONG)m_cfg.activityTimeoutMin * 60000ULL;
    if (m_activeElapsedMs >= workLimitMs) return 0;
    return (int)((workLimitMs - m_activeElapsedMs + 999ULL) / 1000ULL);
}

int FadeEngine::GetBreakElapsedSeconds() const {
    if (m_state == FadeState::Hidden) return 0;
    ULONGLONG now = m_state == FadeState::FadingOut ? m_fadeAnimStartTick : GetTickCount64();
    return (now >= m_breakStartTick) ? (int)((now - m_breakStartTick) / 1000ULL) : 0;
}

std::wstring FadeEngine::GetTooltipText() const {
    wchar_t buf[128]{};
    if (m_state == FadeState::FadingIn || m_state == FadeState::Holding) {
        int sec = GetBreakElapsedSeconds();
        swprintf_s(buf, L"zFade - 正在休息 (%02d:%02d)", sec / 60, sec % 60);
        return buf;
    }
    if (!m_cfg.autoFadeEnabled) {
        return L"zFade - 自动提醒已关闭\n左键显示提醒，右键打开菜单";
    }
    if (m_tempPaused) {
        if (m_pauseUntilMidnight) {
            return L"zFade - 今日已暂停提醒";
        }
        int rem = GetPauseRemainingSeconds();
        swprintf_s(buf, L"zFade - 已暂停 (剩余 %d 分 %02d 秒)", rem / 60, rem % 60);
        return buf;
    }
    if (m_fullscreenBlocked) {
        return L"zFade - 全屏免打扰中";
    }
    if (!m_sessionStarted) {
        swprintf_s(buf, L"zFade - 等待活动中 (间隔 %d 分钟)", m_cfg.activityTimeoutMin);
        return buf;
    }
    int rem = GetRemainingWorkSeconds();
    if (rem <= 0) {
        return L"zFade - 即将进入休息提示...";
    }
    swprintf_s(buf, L"zFade - 距离下次休息: %d 分 %02d 秒", rem / 60, rem % 60);
    return buf;
}
