#include "test_util.h"
#include "../src/config.h"

void TestConfig() {
    // opacity clamping
    EXPECT(ClampOpacity(5) == 30, "ClampOpacity(5)==30");
    EXPECT(ClampOpacity(250) == 100, "ClampOpacity(250)==100");
    EXPECT(ClampOpacity(64) == 64, "ClampOpacity(64)==64");

    // full parse
    {
        OverlayConfig c; // defaults
        std::string s = "x=200\ny=150\nw=640\nh=360\nopacity=45\n"
                        "hk_toggle=3\nhk_picker=4\nhk_media=5\nhk_opdown=6\nhk_opup=7\n";
        EXPECT(ParseConfigText(s, c), "ParseConfigText full ok");
        EXPECT(c.x == 200 && c.y == 150 && c.w == 640 && c.h == 360, "parse rect");
        EXPECT(c.opacity == 45, "parse opacity");
        EXPECT(c.hotkeys.toggleVisible == 3 && c.hotkeys.picker == 4 &&
               c.hotkeys.mediaToggle == 5 && c.hotkeys.opacityDown == 6 &&
               c.hotkeys.opacityUp == 7, "parse hotkeys");
    }

    // unknown keys / garbage values are skipped, valid ones still applied
    {
        OverlayConfig c;
        std::string s = "foo=bar\nx=300\nopacity=banana\nw=800\n";
        EXPECT(ParseConfigText(s, c), "parse with junk returns true");
        EXPECT(c.x == 300 && c.w == 800, "valid keys applied amid junk");
        EXPECT(c.opacity == 90, "bad opacity keeps default");
        EXPECT(c.y == 100, "missing key keeps default");
    }

    // empty/garbage text -> all defaults
    {
        OverlayConfig c;
        EXPECT(ParseConfigText("", c), "parse empty ok");
        EXPECT(c.x == 100 && c.y == 100 && c.w == 480 && c.h == 270 && c.opacity == 90,
               "empty -> defaults");
        OverlayConfig d;
        EXPECT(ParseConfigText("\n  \nrandom noise : line\n", d), "parse garbage ok");
        EXPECT(d.w == 480, "garbage -> defaults");
    }

    // roundtrip
    {
        OverlayConfig c;
        c.x = 42; c.y = 64; c.w = 960; c.h = 540; c.opacity = 33;
        c.hotkeys.toggleVisible = 10; c.hotkeys.picker = 11; c.hotkeys.mediaToggle = 12;
        c.hotkeys.opacityDown = 13; c.hotkeys.opacityUp = 14;
        OverlayConfig back;
        EXPECT(ParseConfigText(SerializeConfigText(c), back), "roundtrip parse ok");
        EXPECT(back.x == 42 && back.y == 64 && back.w == 960 && back.h == 540, "roundtrip rect");
        EXPECT(back.opacity == 33, "roundtrip opacity");
        EXPECT(back.hotkeys.toggleVisible == 10 && back.hotkeys.picker == 11 &&
               back.hotkeys.mediaToggle == 12 && back.hotkeys.opacityDown == 13 &&
               back.hotkeys.opacityUp == 14, "roundtrip hotkeys");
    }
}

void TestConfigValidation() {
    // Review Focus #3: numerically-valid junk must not produce a broken window
    {
        OverlayConfig c;
        EXPECT(ParseConfigText("w=0\nh=0\n", c), "parse w=0 h=0 ok");
        EXPECT(c.w == 480 && c.h == 270, "w=0/h=0 -> usable defaults");
    }
    {
        OverlayConfig c;
        EXPECT(ParseConfigText("w=-640\nh=-360\n", c), "parse negative ok");
        EXPECT(c.w == 480 && c.h == 270, "negative dims -> usable defaults");
    }
    {
        OverlayConfig c;
        EXPECT(ParseConfigText("w=99999\nh=99999\n", c), "parse huge ok");
        EXPECT(c.w == 8192 && c.h == 8192, "huge dims clamped to 8192");
    }
    {
        OverlayConfig c;
        EXPECT(ParseConfigText("w=640\nh=360\nx=-500\ny=-200\n", c), "valid parse");
        EXPECT(c.w == 640 && c.h == 360 && c.x == -500 && c.y == -200,
               "valid dims kept; negative x/y untouched (multi-monitor)");
    }
}

void TestRememberedSource() {
    {
        OverlayConfig c;
        EXPECT(ParseConfigText("src_exe=chrome.exe\nsrc_title=YouTube\n", c), "parse source keys");
        EXPECT(c.sourceExe == L"chrome.exe", "sourceExe parsed");
        EXPECT(c.sourceTitle == L"YouTube", "sourceTitle parsed");
    }
    {
        OverlayConfig c;
        c.sourceExe = L"spotify.exe"; c.sourceTitle = L"The Weeknd";
        OverlayConfig back;
        EXPECT(ParseConfigText(SerializeConfigText(c), back), "source roundtrip parse");
        EXPECT(back.sourceExe == L"spotify.exe" && back.sourceTitle == L"The Weeknd",
               "source roundtrip values");
    }
    {
        OverlayConfig c;
        EXPECT(ParseConfigText("x=1\n", c), "parse without source keys");
        EXPECT(c.sourceExe.empty() && c.sourceTitle.empty(), "no source keys -> empty");
    }
}

void TestMoveHotkey() {
    OverlayConfig c;
    EXPECT(ParseConfigText("hk_move=197132\n", c), "parse hk_move");
    EXPECT(c.hotkeys.moveMode == 197132, "hk_move value kept");
    OverlayConfig d;
    EXPECT(d.hotkeys.moveMode != 0, "default hk_move present");
    OverlayConfig back;
    EXPECT(ParseConfigText(SerializeConfigText(d), back), "hk_move roundtrip parse");
    EXPECT(back.hotkeys.moveMode == d.hotkeys.moveMode, "hk_move roundtrip value");
}

void TestClampWindowPos() {
    int x, y;
    // fully outside virtual screen -> back to (100,100)
    x = -5000; y = -5000;
    ClampWindowPos(x, y, 480, 270, 0, 0, 1920, 1080);
    EXPECT(x == 100 && y == 100, "fully offscreen -> default pos");
    // partially off left/top -> pulled inside
    x = -300; y = -200;
    ClampWindowPos(x, y, 480, 270, 0, 0, 1920, 1080);
    EXPECT(x >= 0 && y >= 0, "partial offscreen pulled in");
    // normal position untouched
    x = 300; y = 200;
    ClampWindowPos(x, y, 480, 270, 0, 0, 1920, 1080);
    EXPECT(x == 300 && y == 200, "onscreen position untouched");
    // negative coords valid on multi-monitor: monitor at (-1920,0)
    x = -1800; y = 100;
    ClampWindowPos(x, y, 480, 270, -1920, 0, 1920, 1080);
    EXPECT(x == -1800 && y == 100, "multi-monitor negative coords kept");
}
