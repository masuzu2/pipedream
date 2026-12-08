#pragma once
#include <windows.h>
#include "config.h"

enum class Cmd : int {
    ToggleVisible = 1,
    OpenPicker,
    MediaToggle,
    OpacityDown,
    OpacityUp,
    MoveMode,
};

// Registers all five global hotkeys. Failed bindings are logged and skipped;
// returns false if any registration failed (the rest still work).
bool RegisterAllHotkeys(HWND hwnd, const HotkeyBinds& binds);

// Global media key via SendInput — YouTube in the source app responds via MediaSession.
void SendMediaKey(bool play);
