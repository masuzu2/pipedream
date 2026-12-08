#pragma once
#include <windows.h>

// Transparent, topmost, non-activating overlay window.
// Default state: 100% click-through (WS_EX_TRANSPARENT).
// Interactive only while the cursor hovers the top drag band (BAND_H px).
class OverlayWindow {
public:
    static constexpr int BAND_H = 26;       // top drag band height (px)
    static constexpr int CORNER_SZ = 18;    // bottom-right resize grip (px)

    bool Create(HINSTANCE hinst, int x, int y, int width, int height);
    void Show(bool visible);
    void SetClickThrough(bool on);          // true = mouse passes through
    void SetInteractive(bool v) { SetClickThrough(!v); }
    bool Interactive() const { return interactive_; }
    void SetOpacity(int percent);           // clamped 30..100
    HWND Hwnd() const { return hwnd_; }

    // Picker mode: window becomes focusable/interactive regardless of hover (Task 5).
    void SetPickerMode(bool on);

    // Move mode (Ctrl+Alt+M): whole window draggable, not just the top band.
    void SetMoveMode(bool on);
    bool MoveMode() const { return moveMode_; }

    // Wheel turns accumulated from raw input (used for opacity in move mode).
    int ConsumeWheelDelta();               // returns accumulated notches, resets to 0

    // Set by WM_SIZE; main loop consumes it to call Renderer::Resize.
    bool ConsumeSizeChanged(SIZE* out);

    // Set after a drag/resize finishes (WM_EXITSIZEMOVE); rect in screen coords.
    bool ConsumeGeometryChanged(RECT* out);

    static LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

private:
    HWND hwnd_ = nullptr;
    bool interactive_ = false;
    bool forceInteractive_ = false;
    bool pickerMode_ = false;
    bool moveMode_ = false;
    bool inSizeMove_ = false;
    bool sizeChanged_ = false;
    bool geomChanged_ = false;
    int wheelDelta_ = 0;
    SIZE size_{};
    RECT geom_{};

    void UpdateHoverInteractive();
};
