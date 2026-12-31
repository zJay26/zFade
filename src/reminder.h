#pragma once

#include <algorithm>
#include <string>
#include <string_view>

enum class ReminderMode { Fullscreen = 0, Corner = 1 };

// Keep the original INI values, including the distinction between the two
// primary-content options when switching back to the fullscreen overlay.
enum MultiMonitorMode {
    MM_ALL_WITH_CONTENT = 0,
    MM_ALL_PRIMARY_CONTENT = 1,
    MM_PRIMARY_ONLY = 2
};

inline ReminderMode ParseReminderMode(std::string_view value) {
    return value == "1" ? ReminderMode::Corner : ReminderMode::Fullscreen;
}

inline bool ShowsReminder(ReminderMode mode, int screens, bool primary) {
    return primary || screens == MM_ALL_WITH_CONTENT ||
           (mode == ReminderMode::Fullscreen && screens == MM_ALL_PRIMARY_CONTENT);
}

struct CornerBounds {
    int x, y, width, height;
};

// Absolute virtual-desktop coordinates. Scale dimensions only, never the origin.
inline CornerBounds PlaceCorner(int left, int top, int right, int bottom, unsigned dpi) {
    if (right <= left || bottom <= top) return {};
    if (dpi < 72 || dpi > 960) dpi = 96;
    const auto px = [dpi](int dip) { return (dip * static_cast<int>(dpi) + 48) / 96; };
    const int margin = std::min({px(16), (right - left) / 8, (bottom - top) / 8});
    const int w = std::min(px(320), right - left - 2 * margin);
    const int h = std::min(px(96), bottom - top - 2 * margin);
    return {right - margin - w, bottom - margin - h, w, h};
}

inline std::wstring CornerMessage(std::wstring_view text) {
    const auto first = text.find_first_not_of(L" \t\r\n");
    if (first == text.npos) return L"休息一下，远眺放松双眼";
    const auto line = text.substr(first, text.find_first_of(L"\r\n", first) - first);
    return std::wstring(line.substr(0, line.find_last_not_of(L" \t") + 1));
}
