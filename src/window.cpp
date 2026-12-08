#include "window.h"
#include <windowsx.h>
#include "tray.h"
#include "imgui_impl_win32.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

static constexpr DWORD kExStylesAlways =
    WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW;

// Re-add the tray icon after explorer.exe restarts
static const UINT kTaskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");

bool OverlayWindow::Create(HINSTANCE hinst, int x, int y, int width, int height) {
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hinst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"PipeDreamOverlay";
    RegisterClassExW(&wc);

    DWORD exStyle = kExStylesAlways | WS_EX_TRANSPARENT;
    hwnd_ = CreateWindowExW(exStyle, wc.lpszClassName, L"PipeDream", WS_POPUP,
                            x, y, width, height, nullptr, nullptr, hinst, this);
    if (!hwnd_) return false;
    SetTimer(hwnd_, 1, 60, nullptr);   // hover poll for the drag band

    // Raw input sink: receive wheel turns even without keyboard focus,
    // so scroll-wheel opacity works while a game has focus (move mode only).
    RAWINPUTDEVICE rid{};
    rid.usUsagePage = 0x01;
    rid.usUsage = 0x02;                // mouse
    rid.hwndTarget = hwnd_;
    rid.dwFlags = RIDEV_INPUTSINK;
    RegisterRawInputDevices(&rid, 1, sizeof rid);
    return true;
}

void OverlayWindow::Show(bool visible) {
    ShowWindow(hwnd_, visible ? SW_SHOWNOACTIVATE : SW_HIDE);
}

void OverlayWindow::SetClickThrough(bool on) {
    LONG_PTR ex = GetWindowLongPtrW(hwnd_, GWL_EXSTYLE);
    LONG_PTR want = on ? (ex | WS_EX_TRANSPARENT) : (ex & ~WS_EX_TRANSPARENT);
    if (want != ex) SetWindowLongPtrW(hwnd_, GWL_EXSTYLE, want);
    interactive_ = !on;
}

void OverlayWindow::SetOpacity(int percent) {
    if (percent < 30) percent = 30;
    if (percent > 100) percent = 100;
    SetLayeredWindowAttributes(hwnd_, 0, BYTE(percent * 255 / 100), LWA_ALPHA);
}

void OverlayWindow::SetMoveMode(bool on) {
    moveMode_ = on;
    if (on) {
        ClipCursor(nullptr);        // free the mouse from the game while moving
        SetInteractive(true);
    } else {
        SetInteractive(false);
    }
}

void OverlayWindow::UpdateHoverInteractive() {
    if (inSizeMove_) return;   // keep the band alive while a modal drag/resize runs
    if (forceInteractive_ || moveMode_) { SetInteractive(true); return; }
    POINT pt;
    if (!GetCursorPos(&pt)) { if (interactive_) SetInteractive(false); return; }
    RECT r{};
    GetWindowRect(hwnd_, &r);
    bool inBand = pt.x >= r.left && pt.x < r.right &&
                  pt.y >= r.top && pt.y < r.top + BAND_H;
    if (inBand != interactive_) SetInteractive(inBand);
}

bool OverlayWindow::ConsumeSizeChanged(SIZE* out) {
    if (!sizeChanged_) return false;
    sizeChanged_ = false;
    if (out) *out = size_;
    return true;
}

int OverlayWindow::ConsumeWheelDelta() {
    int d = wheelDelta_;
    wheelDelta_ = 0;
    return d;
}

bool OverlayWindow::ConsumeGeometryChanged(RECT* out) {
    if (!geomChanged_) return false;
    geomChanged_ = false;
    if (out) *out = geom_;
    return true;
}

LRESULT CALLBACK OverlayWindow::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam) != 0) return 1;

    OverlayWindow* self = nullptr;
    if (msg == WM_NCCREATE) {
        self = static_cast<OverlayWindow*>(reinterpret_cast<CREATESTRUCTW*>(lParam)->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    } else {
        self = reinterpret_cast<OverlayWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    switch (msg) {
    case WM_TIMER:
        if (wParam == 1 && self) { self->UpdateHoverInteractive(); return 0; }
        break;
    case WM_SIZE:
        if (self && wParam != SIZE_MINIMIZED) {
            self->size_ = {LOWORD(lParam), HIWORD(lParam)};
            self->sizeChanged_ = true;
        }
        return 0;
    case WM_INPUT: {
        // wheel notches -> ConsumeWheelDelta(); only meaningful in move mode
        if (!self) break;
        UINT size = 0;
        GetRawInputData((HRAWINPUT)lParam, RID_INPUT, nullptr, &size, sizeof RAWINPUTHEADER);
        static thread_local BYTE buf[64];
        if (size > sizeof buf) break;
        if (GetRawInputData((HRAWINPUT)lParam, RID_INPUT, buf, &size, sizeof RAWINPUTHEADER) == (UINT)-1)
            break;
        auto* raw = reinterpret_cast<RAWINPUT*>(buf);
        if (raw->header.dwType == RIM_TYPEMOUSE &&
            (raw->data.mouse.usButtonFlags & RI_MOUSE_WHEEL)) {
            self->wheelDelta_ += (SHORT)raw->data.mouse.usButtonData / WHEEL_DELTA;
        }
        break;   // must fall through to DefWindowProc for raw input cleanup
    }
    case WM_ENTERSIZEMOVE:
        if (self) self->inSizeMove_ = true;
        return 0;
    case WM_EXITSIZEMOVE:
        if (self) {
            self->inSizeMove_ = false;
            RECT r{};
            GetWindowRect(hwnd, &r);
            self->geom_ = r;
            self->geomChanged_ = true;
            if (self->moveMode_) self->SetMoveMode(false);   // dropped in place: back to game
        }
        return 0;
    case WM_TRAY_ICON:
        if (self) TrayHandleIconMessage(hwnd, lParam);
        return 0;
    default:
        if (msg == kTaskbarCreated && self) {
            TrayRemove(hwnd);          // explorer restarted: re-add our tray icon
            TrayInit(hwnd);
        }
        break;
    case WM_NCHITTEST: {
        if (!self || !self->interactive_) return HTTRANSPARENT;
        RECT r{};
        GetWindowRect(hwnd, &r);
        int x = GET_X_LPARAM(lParam) - r.left;
        int y = GET_Y_LPARAM(lParam) - r.top;
        int w = r.right - r.left, h = r.bottom - r.top;
        bool inCorner = x >= w - OverlayWindow::CORNER_SZ && y >= h - OverlayWindow::CORNER_SZ;
        // picker mode: the whole window is a normal UI - receive clicks everywhere
        // picker moved to its own regular window
        if (inCorner) return HTBOTTOMRIGHT;
        if (self->moveMode_ || y < OverlayWindow::BAND_H) return HTCAPTION;
        return HTTRANSPARENT;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// ---------------- PickerWindow (regular, non-layered) ----------------

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

bool PickerWindow::Create(HINSTANCE hinst, int width, int height) {
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hinst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(hinst, MAKEINTRESOURCEW(1));
    wc.lpszClassName = L"PipeDreamPicker";
    RegisterClassExW(&wc);

    // center on the primary screen's work area
    RECT wa{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int x = wa.left + ((wa.right - wa.left) - width) / 2;
    int y = wa.top + ((wa.bottom - wa.top) - height) / 2;

    hwnd_ = CreateWindowExW(0, wc.lpszClassName, L"PipeDream",
                            WS_POPUP, x, y, width, height,
                            nullptr, nullptr, hinst, nullptr);
    return hwnd_ != nullptr;
}

void PickerWindow::Show(bool visible) {
    ShowWindow(hwnd_, visible ? SW_SHOWNORMAL : SW_HIDE);
}

LRESULT CALLBACK PickerWindow::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam) != 0) return 1;
    switch (msg) {
    case WM_NCHITTEST:
        return HTCLIENT;   // normal window: ImGui receives all mouse input
    case WM_DESTROY:
        return 0;          // app lifetime is governed by the overlay window
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}
