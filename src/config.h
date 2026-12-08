#pragma once
#include <windows.h>
#include <string>

struct HotkeyBinds {
    int toggleVisible; int picker; int mediaToggle;
    int opacityDown; int opacityUp; int moveMode;
};

// Hotkey combo encoding: (mods << 16) | vk  (mods = MOD_* flags)
// Defaults: Ctrl+Alt+B / P / Space / [ / ] / M(move mode)
inline HotkeyBinds DefaultHotkeys() {
    constexpr int base = ((MOD_CONTROL | MOD_ALT | MOD_NOREPEAT) << 16);
    return {base | 'B', base | 'P', base | VK_SPACE,
            base | VK_OEM_4, base | VK_OEM_6, base | 'M'};
}

struct OverlayConfig {
    int x = 100, y = 100, w = 480, h = 270;
    int opacity = 90;                       // 30..100
    HotkeyBinds hotkeys = DefaultHotkeys();
    std::wstring sourceExe;                 // remembered source window (empty = none)
    std::wstring sourceTitle;               // title substring to re-find it
};

bool ParseConfigText(const std::string& text, OverlayConfig& out);   // junk skipped, defaults kept
std::string SerializeConfigText(const OverlayConfig& cfg);
int ClampOpacity(int v);                                             // <30->30, >100->100

OverlayConfig LoadConfig(const std::wstring& path);                  // missing/corrupt -> defaults
bool SaveConfig(const std::wstring& path, const OverlayConfig& cfg);

// %APPDATA%\PipeDream\config.txt — creates the directory if missing
std::wstring ConfigFilePath();

// Pull a saved window position back into the visible virtual screen.
// (x,y) fully outside (vx,vy,vw,vh) -> falls back to (100,100);
// partially outside -> pulled inside; multi-monitor negatives are kept
// when inside the given monitor rect.
void ClampWindowPos(int& x, int& y, int w, int h, int vx, int vy, int vw, int vh);
