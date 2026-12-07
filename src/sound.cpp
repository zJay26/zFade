#include "sound.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>

void SoundPlayer::Stop() {
    mciSendStringW(L"stop zFadeAudio", nullptr, 0, nullptr);
    mciSendStringW(L"close zFadeAudio", nullptr, 0, nullptr);
}

void SoundPlayer::Play(const std::wstring& filePath, int volume0To100) {
    if (filePath.empty()) return;
    if (GetFileAttributesW(filePath.c_str()) == INVALID_FILE_ATTRIBUTES) return;

    Stop();

    std::wstring openCmd = L"open \"" + filePath + L"\" alias zFadeAudio";
    if (mciSendStringW(openCmd.c_str(), nullptr, 0, nullptr) != 0) {
        // Fallback to PlaySound for simple WAV files
        PlaySoundW(filePath.c_str(), nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
        return;
    }

    int vol = volume0To100;
    if (vol < 0) vol = 0;
    if (vol > 100) vol = 100;
    std::wstring volCmd = L"setaudio zFadeAudio volume to " + std::to_wstring(vol * 10);
    mciSendStringW(volCmd.c_str(), nullptr, 0, nullptr);
    mciSendStringW(L"play zFadeAudio", nullptr, 0, nullptr);
}
