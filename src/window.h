#pragma once
#include <windows.h>

// Transparent, topmost, non-activating overlay window.
// Default state: 100% click-through (WS_EX_TRANSPARENT).
// Interactive while the cursor hovers the top drag band, in move mode,
// or in move-mode drags. DWM thumbnails CANNOT be drawn on this window
// together with its own content (DWM hides layered content), which is why
// the picker lives on a separate regular window.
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

    // Move mode (Ctrl+Alt+M): whole window draggable, frees the mouse from the game.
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
    bool moveMode_ = false;
    bool inSizeMove_ = false;
    bool sizeChanged_ = false;
    bool geomChanged_ = false;
    int wheelDelta_ = 0;
    SIZE size_{};
    RECT geom_{};

    void UpdateHoverInteractive();
};

// Normal (non-layered, focusable) window hosting the picker UI + live thumbnails.
// DWM thumbnails hide a layered window's own content, so the picker must live
// on a separate regular window with its own swapchain.
class PickerWindow {
public:
    bool Create(HINSTANCE hinst, int width, int height);   // centers on primary screen
    void Show(bool visible);
    HWND Hwnd() const { return hwnd_; }

    static LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

private:
    HWND hwnd_ = nullptr;
};
