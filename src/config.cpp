#include "config.h"
#include <shlobj.h>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cwctype>
#include <cstdio>

void AppConfig::ResetToDefaults() {
    *this = AppConfig{};
    runAtStartup = ConfigManager::IsRunAtStartupEnabled();
}

void AppConfig::Clamp() {
    auto clampInt = [](int v, int lo, int hi) { return (v < lo) ? lo : (v > hi ? hi : v); };
    auto clampDbl = [](double v, double lo, double hi) { return (v < lo) ? lo : (v > hi ? hi : v); };

    activityTimeoutMin = clampInt(activityTimeoutMin, 1, 240);
    idleTimeoutMin = clampInt(idleTimeoutMin, 1, 60);
    validBreakSec = clampInt(validBreakSec, 5, 300);
    fadeInSec = clampDbl(fadeInSec, 0.2, 15.0);
    fadeOutSec = clampDbl(fadeOutSec, 0.1, 5.0);
    if (reminderMode != ReminderMode::Corner) reminderMode = ReminderMode::Fullscreen;
    multiMonitorMode = clampInt(multiMonitorMode, 0, 2);

    maxOpacity = clampInt(maxOpacity, 10, 100);
    bgImageMode = clampInt(bgImageMode, 0, 4);

    clockFormat = clampInt(clockFormat, 0, 3);
    clockFontSize = clampInt(clockFontSize, 18, 200);
    textFontSize = clampInt(textFontSize, 10, 100);
    contentAlign = clampInt(contentAlign, 0, 8);
    offsetX = clampInt(offsetX, -2000, 2000);
    offsetY = clampInt(offsetY, -2000, 2000);

    soundVolume = clampInt(soundVolume, 0, 100);
    if (fontName.empty()) {
        fontName = L"Microsoft YaHei UI";
    }
}

static std::wstring GetCurrentDateStr() {
    SYSTEMTIME st{};
    GetLocalTime(&st);
    wchar_t buf[32];
    swprintf_s(buf, L"%04d-%02d-%02d", st.wYear, st.wMonth, st.wDay);
    return buf;
}

void AppStats::EnsureToday() {
    std::wstring now = GetCurrentDateStr();
    if (todayDate != now) {
        todayDate = now;
        todayBreaks = 0;
    }
}

void AppStats::RecordBreak(bool validBreak) {
    EnsureToday();
    if (validBreak) {
        breakTrail.push_back('1');
        totalTaken++;
        todayBreaks++;
    } else {
        breakTrail.push_back('0');
        totalSkipped++;
    }
    if (breakTrail.size() > 20) {
        breakTrail.erase(0, breakTrail.size() - 20);
    }
}

int AppStats::GetHealthIndex() const {
    if (breakTrail.empty()) return 100;
    int good = 0;
    for (char c : breakTrail) {
        if (c == '1') good++;
    }
    return (good * 100 + (int)breakTrail.size() / 2) / (int)breakTrail.size();
}

std::string ConfigManager::WideToUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    int len = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    if (len <= 0) return {};
    std::string out(len, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &out[0], len, nullptr, nullptr);
    return out;
}

std::wstring ConfigManager::Utf8ToWide(const std::string& s) {
    if (s.empty()) return {};
    int len = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    if (len <= 0) return {};
    std::wstring out(len, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &out[0], len);
    return out;
}

std::wstring ConfigManager::ColorToHex(COLORREF c) {
    wchar_t buf[16];
    swprintf_s(buf, L"#%02X%02X%02X", GetRValue(c), GetGValue(c), GetBValue(c));
    return buf;
}

COLORREF ConfigManager::HexToColor(const std::wstring& hex, COLORREF fallback) {
    std::wstring s = hex;
    if (!s.empty() && s[0] == L'#') s.erase(0, 1);
    if (s.size() != 6) return fallback;
    unsigned int val = 0;
    if (swscanf_s(s.c_str(), L"%x", &val) != 1) return fallback;
    return RGB((val >> 16) & 0xFF, (val >> 8) & 0xFF, val & 0xFF);
}

std::wstring ConfigManager::GetExePath() {
    wchar_t buf[MAX_PATH * 2]{};
    DWORD len = GetModuleFileNameW(nullptr, buf, (DWORD)std::size(buf));
    return std::wstring(buf, len);
}

std::wstring ConfigManager::GetExeDir() {
    std::wstring path = GetExePath();
    size_t pos = path.find_last_of(L"\\/");
    return (pos == std::wstring::npos) ? L"." : path.substr(0, pos);
}

static bool IsDirectoryWritable(const std::wstring& dir) {
    std::wstring probe = dir + L"\\.zfade_write_test.tmp";
    HANDLE h = CreateFileW(probe.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_HIDDEN | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
    if (h != INVALID_HANDLE_VALUE) {
        CloseHandle(h);
        return true;
    }
    return false;
}

std::wstring ConfigManager::GetConfigDir() {
    static std::wstring cachedDir;
    if (!cachedDir.empty()) return cachedDir;

    std::wstring exeDir = GetExeDir();
    std::wstring portableIni = exeDir + L"\\zFade.ini";
    if (GetFileAttributesW(portableIni.c_str()) != INVALID_FILE_ATTRIBUTES || IsDirectoryWritable(exeDir)) {
        cachedDir = exeDir;
        return cachedDir;
    }

    wchar_t appData[MAX_PATH]{};
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, appData))) {
        std::wstring fallbackDir = std::wstring(appData) + L"\\zFade";
        CreateDirectoryW(fallbackDir.c_str(), nullptr);
        cachedDir = fallbackDir;
        return cachedDir;
    }

    cachedDir = exeDir;
    return cachedDir;
}

std::wstring ConfigManager::GetConfigPath() {
    return GetConfigDir() + L"\\zFade.ini";
}

static std::string EscapeValue(const std::wstring& w) {
    std::string utf8 = ConfigManager::WideToUtf8(w);
    std::string out;
    out.reserve(utf8.size() + 8);
    for (char c : utf8) {
        if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') continue;
        else out.push_back(c);
    }
    return out;
}

static std::wstring UnescapeValue(const std::string& raw) {
    std::string unescaped;
    unescaped.reserve(raw.size());
    for (size_t i = 0; i < raw.size(); ++i) {
        if (raw[i] == '\\' && i + 1 < raw.size()) {
            char next = raw[i + 1];
            if (next == 'n') {
                unescaped += "\r\n";
                ++i;
                continue;
            } else if (next == '\\') {
                unescaped.push_back('\\');
                ++i;
                continue;
            }
        }
        unescaped.push_back(raw[i]);
    }
    return ConfigManager::Utf8ToWide(unescaped);
}

static std::string Trim(const std::string& s) {
    size_t a = 0;
    while (a < s.size() && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) ++a;
    size_t b = s.size();
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) --b;
    return s.substr(a, b - a);
}

bool ConfigManager::Load(AppConfig& cfg, AppStats& stats) {
    cfg.ResetToDefaults();
    stats = AppStats{};
    stats.EnsureToday();

    std::wstring path = GetConfigPath();
    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) {
        cfg.runAtStartup = IsRunAtStartupEnabled();
        return false;
    }

    std::string section;
    std::string line;
    bool firstLine = true;
    while (std::getline(in, line)) {
        if (firstLine) {
            firstLine = false;
            // Strip UTF-8 BOM if present
            if (line.size() >= 3 && (unsigned char)line[0] == 0xEF &&
                (unsigned char)line[1] == 0xBB && (unsigned char)line[2] == 0xBF) {
                line.erase(0, 3);
            }
        }
        std::string t = Trim(line);
        if (t.empty() || t[0] == ';' || t[0] == '#') continue;
        if (t.front() == '[' && t.back() == ']') {
            section = t.substr(1, t.size() - 2);
            continue;
        }
        size_t eq = t.find('=');
        if (eq == std::string::npos) continue;
        std::string key = Trim(t.substr(0, eq));
        std::string val = Trim(t.substr(eq + 1));

        auto asBool = [&]() { return val == "1" || val == "true" || val == "True"; };
        auto asInt = [&](int def) {
            try { return std::stoi(val); } catch (...) { return def; }
        };
        auto asDbl = [&](double def) {
            try { return std::stod(val); } catch (...) { return def; }
        };

        if (section == "General") {
            if (key == "auto_fade_enabled") cfg.autoFadeEnabled = asBool();
            else if (key == "activity_timeout_min") cfg.activityTimeoutMin = asInt(cfg.activityTimeoutMin);
            else if (key == "idle_timeout_min") cfg.idleTimeoutMin = asInt(cfg.idleTimeoutMin);
            else if (key == "valid_break_sec") cfg.validBreakSec = asInt(cfg.validBreakSec);
            else if (key == "auto_block_fullscreen") cfg.autoBlockFullscreen = asBool();
            else if (key == "fade_in_sec") cfg.fadeInSec = asDbl(cfg.fadeInSec);
            else if (key == "fade_out_sec") cfg.fadeOutSec = asDbl(cfg.fadeOutSec);
            else if (key == "reminder_mode") cfg.reminderMode = ParseReminderMode(val);
            else if (key == "multi_monitor_mode") cfg.multiMonitorMode = asInt(cfg.multiMonitorMode);
        } else if (section == "Appearance") {
            if (key == "max_opacity") cfg.maxOpacity = asInt(cfg.maxOpacity);
            else if (key == "bg_color") cfg.bgColor = HexToColor(Utf8ToWide(val), cfg.bgColor);
            else if (key == "fg_color") cfg.fgColor = HexToColor(Utf8ToWide(val), cfg.fgColor);
            else if (key == "text_shadow") cfg.textShadow = asBool();
            else if (key == "bg_image_enabled") cfg.bgImageEnabled = asBool();
            else if (key == "bg_random_image") cfg.bgRandomImage = asBool();
            else if (key == "bg_image_path") cfg.bgImagePath = UnescapeValue(val);
            else if (key == "bg_image_mode") cfg.bgImageMode = asInt(cfg.bgImageMode);
        } else if (section == "Content") {
            if (key == "show_clock") cfg.showClock = asBool();
            else if (key == "clock_format") cfg.clockFormat = asInt(cfg.clockFormat);
            else if (key == "show_date") cfg.showDate = asBool();
            else if (key == "show_custom_text") cfg.showCustomText = asBool();
            else if (key == "custom_text") cfg.customText = UnescapeValue(val);
            else if (key == "random_text_line") cfg.randomTextLine = asBool();
            else if (key == "show_break_timer") cfg.showBreakTimer = asBool();
            else if (key == "show_health_index") cfg.showHealthIndex = asBool();
            else if (key == "font_name") cfg.fontName = UnescapeValue(val);
            else if (key == "clock_font_size") cfg.clockFontSize = asInt(cfg.clockFontSize);
            else if (key == "text_font_size") cfg.textFontSize = asInt(cfg.textFontSize);
            else if (key == "content_align") cfg.contentAlign = asInt(cfg.contentAlign);
            else if (key == "offset_x") cfg.offsetX = asInt(cfg.offsetX);
            else if (key == "offset_y") cfg.offsetY = asInt(cfg.offsetY);
        } else if (section == "Sound") {
            if (key == "sound_enabled") cfg.soundEnabled = asBool();
            else if (key == "sound_file") cfg.soundFile = UnescapeValue(val);
            else if (key == "sound_volume") cfg.soundVolume = asInt(cfg.soundVolume);
        } else if (section == "Stats") {
            if (key == "break_trail") {
                std::string clean;
                for (char c : val) {
                    if (c == '0' || c == '1') clean.push_back(c);
                }
                if (clean.size() > 20) clean.erase(0, clean.size() - 20);
                stats.breakTrail = clean;
            }
            else if (key == "total_taken") stats.totalTaken = asInt(0);
            else if (key == "total_skipped") stats.totalSkipped = asInt(0);
            else if (key == "today_date") stats.todayDate = Utf8ToWide(val);
            else if (key == "today_breaks") stats.todayBreaks = asInt(0);
        }
    }

    cfg.Clamp();
    cfg.runAtStartup = IsRunAtStartupEnabled();
    stats.EnsureToday();
    return true;
}

bool ConfigManager::Save(const AppConfig& cfgIn, const AppStats& stats) {
    AppConfig cfg = cfgIn;
    cfg.Clamp();

    std::wstring path = GetConfigPath();
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    // Write UTF-8 BOM for clean Notepad editing on Windows
    const unsigned char bom[3] = {0xEF, 0xBB, 0xBF};
    out.write(reinterpret_cast<const char*>(bom), 3);

    char dblBuf[32];
    auto fmtDbl = [&](double v) {
        snprintf(dblBuf, sizeof(dblBuf), "%.2f", v);
        return std::string(dblBuf);
    };

    out << "; zFade 配置文件 (UTF-8)\r\n\r\n";

    out << "[General]\r\n";
    out << "auto_fade_enabled=" << (cfg.autoFadeEnabled ? 1 : 0) << "\r\n";
    out << "activity_timeout_min=" << cfg.activityTimeoutMin << "\r\n";
    out << "idle_timeout_min=" << cfg.idleTimeoutMin << "\r\n";
    out << "valid_break_sec=" << cfg.validBreakSec << "\r\n";
    out << "auto_block_fullscreen=" << (cfg.autoBlockFullscreen ? 1 : 0) << "\r\n";
    out << "fade_in_sec=" << fmtDbl(cfg.fadeInSec) << "\r\n";
    out << "fade_out_sec=" << fmtDbl(cfg.fadeOutSec) << "\r\n";
    out << "reminder_mode=" << static_cast<int>(cfg.reminderMode) << "\r\n";
    out << "multi_monitor_mode=" << cfg.multiMonitorMode << "\r\n\r\n";

    out << "[Appearance]\r\n";
    out << "max_opacity=" << cfg.maxOpacity << "\r\n";
    out << "bg_color=" << WideToUtf8(ColorToHex(cfg.bgColor)) << "\r\n";
    out << "fg_color=" << WideToUtf8(ColorToHex(cfg.fgColor)) << "\r\n";
    out << "text_shadow=" << (cfg.textShadow ? 1 : 0) << "\r\n";
    out << "bg_image_enabled=" << (cfg.bgImageEnabled ? 1 : 0) << "\r\n";
    out << "bg_random_image=" << (cfg.bgRandomImage ? 1 : 0) << "\r\n";
    out << "bg_image_path=" << EscapeValue(cfg.bgImagePath) << "\r\n";
    out << "bg_image_mode=" << cfg.bgImageMode << "\r\n\r\n";

    out << "[Content]\r\n";
    out << "show_clock=" << (cfg.showClock ? 1 : 0) << "\r\n";
    out << "clock_format=" << cfg.clockFormat << "\r\n";
    out << "show_date=" << (cfg.showDate ? 1 : 0) << "\r\n";
    out << "show_custom_text=" << (cfg.showCustomText ? 1 : 0) << "\r\n";
    out << "custom_text=" << EscapeValue(cfg.customText) << "\r\n";
    out << "random_text_line=" << (cfg.randomTextLine ? 1 : 0) << "\r\n";
    out << "show_break_timer=" << (cfg.showBreakTimer ? 1 : 0) << "\r\n";
    out << "show_health_index=" << (cfg.showHealthIndex ? 1 : 0) << "\r\n";
    out << "font_name=" << EscapeValue(cfg.fontName) << "\r\n";
    out << "clock_font_size=" << cfg.clockFontSize << "\r\n";
    out << "text_font_size=" << cfg.textFontSize << "\r\n";
    out << "content_align=" << cfg.contentAlign << "\r\n";
    out << "offset_x=" << cfg.offsetX << "\r\n";
    out << "offset_y=" << cfg.offsetY << "\r\n\r\n";

    out << "[Sound]\r\n";
    out << "sound_enabled=" << (cfg.soundEnabled ? 1 : 0) << "\r\n";
    out << "sound_file=" << EscapeValue(cfg.soundFile) << "\r\n";
    out << "sound_volume=" << cfg.soundVolume << "\r\n\r\n";

    out << "[Stats]\r\n";
    out << "break_trail=" << stats.breakTrail << "\r\n";
    out << "total_taken=" << stats.totalTaken << "\r\n";
    out << "total_skipped=" << stats.totalSkipped << "\r\n";
    out << "today_date=" << WideToUtf8(stats.todayDate) << "\r\n";
    out << "today_breaks=" << stats.todayBreaks << "\r\n";

    return out.good();
}

static const wchar_t* kRunRegKey = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
static const wchar_t* kRunValueName = L"zFade";

bool ConfigManager::IsRunAtStartupEnabled() {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunRegKey, 0, KEY_READ, &hKey) != ERROR_SUCCESS) {
        return false;
    }
    wchar_t buf[MAX_PATH * 2]{};
    DWORD size = sizeof(buf);
    DWORD type = 0;
    bool exists = (RegQueryValueExW(hKey, kRunValueName, nullptr, &type, reinterpret_cast<LPBYTE>(buf), &size) == ERROR_SUCCESS);
    RegCloseKey(hKey);
    return exists && type == REG_SZ;
}

bool ConfigManager::SetRunAtStartup(bool enable) {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunRegKey, 0, KEY_WRITE, &hKey) != ERROR_SUCCESS) {
        return false;
    }
    LONG res = ERROR_SUCCESS;
    if (enable) {
        std::wstring cmd = L"\"" + GetExePath() + L"\"";
        res = RegSetValueExW(hKey, kRunValueName, 0, REG_SZ,
                             reinterpret_cast<const BYTE*>(cmd.c_str()),
                             (DWORD)((cmd.size() + 1) * sizeof(wchar_t)));
    } else {
        res = RegDeleteValueW(hKey, kRunValueName);
        if (res == ERROR_FILE_NOT_FOUND) res = ERROR_SUCCESS;
    }
    RegCloseKey(hKey);
    return res == ERROR_SUCCESS;
}
