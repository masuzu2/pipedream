#include "hotkeys.h"
#include <cstdio>
#include <string>

// combo encoding: (mods << 16) | vk — see config.h DefaultHotkeys
static bool RegisterOne(HWND hwnd, Cmd cmd, int combo) {
    WORD mods = HIWORD(combo), vk = LOWORD(combo);
    if (!RegisterHotKey(hwnd, (int)cmd, mods, vk)) {
        char buf[80];
        snprintf(buf, sizeof buf,
                 "hotkey FAILED id=%d mods=0x%X vk=0x%02X (in use by another app?)",
                 (int)cmd, mods, vk);
        if (FILE* f = fopen("C:\\Users\\-Masuzu-\\AppData\\Local\\Temp\\pipedream.log", "a")) {
            fprintf(f, "%s\n", buf);
            fclose(f);
        }
        return false;
    }
    return true;
}

bool RegisterAllHotkeys(HWND hwnd, const HotkeyBinds& binds) {
    bool ok = true;
    ok &= RegisterOne(hwnd, Cmd::ToggleVisible, binds.toggleVisible);
    ok &= RegisterOne(hwnd, Cmd::OpenPicker, binds.picker);
    ok &= RegisterOne(hwnd, Cmd::MediaToggle, binds.mediaToggle);
    ok &= RegisterOne(hwnd, Cmd::OpacityDown, binds.opacityDown);
    ok &= RegisterOne(hwnd, Cmd::OpacityUp, binds.opacityUp);
    ok &= RegisterOne(hwnd, Cmd::MoveMode, binds.moveMode);
    return ok;
}

void SendMediaKey(bool play) {
    (void)play;   // toggle only for now
    INPUT in{};
    in.type = INPUT_KEYBOARD;
    in.ki.wVk = VK_MEDIA_PLAY_PAUSE;
    SendInput(1, &in, sizeof in);
}
