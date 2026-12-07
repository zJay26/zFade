#pragma once
#include <string>

class SoundPlayer {
public:
    static void Play(const std::wstring& filePath, int volume0To100);
    static void Stop();
};
