#include "../src/reminder.h"
#include <cassert>
#include <iostream>

int main() {
    using Mode = ReminderMode;
    assert(ParseReminderMode("1") == Mode::Corner);
    for (const auto* value : {"", "0", "2", "-1", "1x", "0.5", "foo", "9999999999999999"})
        assert(ParseReminderMode(value) == Mode::Fullscreen);

    for (int screens : {MM_ALL_WITH_CONTENT, MM_ALL_PRIMARY_CONTENT, MM_PRIMARY_ONLY}) {
        assert(ShowsReminder(Mode::Fullscreen, screens, true));
        assert(ShowsReminder(Mode::Corner, screens, true));
        assert(ShowsReminder(Mode::Fullscreen, screens, false) == (screens != MM_PRIMARY_ONLY));
        assert(ShowsReminder(Mode::Corner, screens, false) == (screens == MM_ALL_WITH_CONTENT));
    }

    const auto normal = PlaceCorner(0, 0, 1920, 1040, 96);
    assert(normal.x == 1584 && normal.y == 928 && normal.width == 320 && normal.height == 96);
    const auto left = PlaceCorner(-2560, -360, -80, 1080, 144);
    assert(left.x == -584 && left.y == 912 && left.width == 480 && left.height == 144);
    const auto upper = PlaceCorner(1920, -2120, 5760, 0, 192);
    assert(upper.x == 5088 && upper.y == -224 && upper.width == 640 && upper.height == 192);
    assert(PlaceCorner(0, 0, 0, 200, 96).width == 0);
    assert(PlaceCorner(0, 100, 200, 0, 96).height == 0);
    assert(PlaceCorner(0, 0, 1920, 1080, 0).width == 320);
    int cases = 0;
    for (unsigned dpi : {72u, 96u, 120u, 144u, 168u, 192u, 240u, 288u, 384u, 480u}) {
        for (int w : {1, 7, 96, 215, 360, 768, 1024, 3840}) {
            for (int h : {1, 20, 96, 150, 480, 720, 2160}) {
                const auto b = PlaceCorner(-1700, -800, w - 1700, h - 800, dpi);
                assert(b.width > 0 && b.height > 0);
                assert(b.x >= -1700 && b.y >= -800);
                assert(b.x + b.width <= w - 1700 && b.y + b.height <= h - 800);
                assert(w - 1700 - b.x - b.width == h - 800 - b.y - b.height);
                ++cases;
            }
        }
    }
    assert(CornerMessage(L" \r\n\t 休息一下  \r\nnext") == L"休息一下");
    assert(CornerMessage(L"  \t\n") == CornerMessage(L""));
    assert(!CornerMessage(L"").empty());
    assert(CornerMessage(L"First\nSecond") == L"First");
    std::cout << "PASS: mode parsing, monitor selection, " << cases << " layouts and text fallback\n";
}
