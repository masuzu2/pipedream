#include "test_util.h"
#include "../src/winfilter.h"

void TestWinfilter() {
    // ShouldList: the good case
    EXPECT(ShouldList(true, false, false, false, L"YouTube - Google Chrome", 1920, 1080),
           "normal visible window listed");

    // each rejection reason
    EXPECT(!ShouldList(false, false, false, false, L"Hidden", 800, 600), "invisible rejected");
    EXPECT(!ShouldList(true, true, false, false, L"Cloaked UWP", 800, 600), "cloaked rejected");
    EXPECT(!ShouldList(true, false, true, false, L"Tool window", 800, 600), "tool window rejected");
    EXPECT(!ShouldList(true, false, false, true, L"Our own window", 800, 600), "self rejected");
    EXPECT(!ShouldList(true, false, false, false, L"", 800, 600), "empty title rejected");
    EXPECT(!ShouldList(true, false, false, false, L"Tiny", 150, 600), "narrow rejected");
    EXPECT(!ShouldList(true, false, false, false, L"Short", 800, 100), "short rejected");

    // MatchesFilter
    EXPECT(MatchesFilter(L"YouTube - Google Chrome", L"chrome.exe", L"yout"),
           "query matches title");
    EXPECT(MatchesFilter(L"Spotify", L"spotify.exe", L"spot"),
           "query matches exe");
    EXPECT(!MatchesFilter(L"YouTube - Google Chrome", L"chrome.exe", L"firefox"),
           "non-matching query rejected");
    EXPECT(MatchesFilter(L"Anything", L"any.exe", L""), "empty query matches all");
}
