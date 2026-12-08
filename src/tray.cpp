#include "tray.h"
#include <shellapi.h>

static NOTIFYICONDATAW g_nid{};

bool TrayInit(HWND hwnd) {
    g_nid = {};
    g_nid.cbSize = sizeof g_nid;
    g_nid.hWnd = hwnd;
    g_nid.uID = 1;
    g_nid.uFlags = NIF_MESSAGE | NIF_TIP | NIF_ICON;
    g_nid.uCallbackMessage = WM_TRAY_ICON;
    wcscpy_s(g_nid.szTip, L"PipeDream - left-click to pick a window, right-click for menu");
    // our own embedded icon; stock PC icon as fallback
    g_nid.hIcon = LoadIconW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1));
    if (!g_nid.hIcon) {
        SHSTOCKICONINFO sii{};
        sii.cbSize = sizeof sii;
        if (SUCCEEDED(SHGetStockIconInfo(SIID_DESKTOPPC, SHGSI_ICON, &sii)))
            g_nid.hIcon = sii.hIcon;
    }
    return Shell_NotifyIconW(NIM_ADD, &g_nid) != FALSE;
}

void TrayRemove(HWND hwnd) {
    g_nid.uID = 1;
    g_nid.hWnd = hwnd;
    Shell_NotifyIconW(NIM_DELETE, &g_nid);
    // don't DestroyIcon for resource icons (shared); stock fallback is process-lifetime anyway
}

static void ShowTrayMenu(HWND hwnd) {
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING, WM_TRAY_PICK,   L"Pick a window...\tCtrl+Alt+P");
    AppendMenuW(menu, MF_STRING, WM_TRAY_TOGGLE, L"Show/Hide\tCtrl+Alt+B");
    AppendMenuW(menu, MF_STRING, WM_TRAY_MOVE,   L"Move window\tCtrl+Alt+M");
    AppendMenuW(menu, MF_STRING | (AutostartEnabled() ? MF_CHECKED : 0),
                WM_TRAY_AUTOSTART,               L"Start with Windows");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, WM_TRAY_QUIT,   L"Quit");
    POINT pt;
    GetCursorPos(&pt);
    SetForegroundWindow(hwnd);   // menu dismiss rules
    TrackPopupMenu(menu, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, nullptr);
    PostMessageW(hwnd, WM_NULL, 0, 0);
    DestroyMenu(menu);
}

static const wchar_t* kRunKeyPath = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
static const wchar_t* kRunValueName = L"PipeDream";

bool AutostartEnabled() {
    HKEY k;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKeyPath, 0, KEY_QUERY_VALUE, &k) != ERROR_SUCCESS)
        return false;
    DWORD type = 0, cb = 0;
    bool ok = RegQueryValueExW(k, kRunValueName, nullptr, &type, nullptr, &cb) == ERROR_SUCCESS;
    RegCloseKey(k);
    return ok;
}

void AutostartSet(bool on) {
    HKEY k;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, kRunKeyPath, 0, nullptr, 0,
                        KEY_SET_VALUE, nullptr, &k, nullptr) != ERROR_SUCCESS)
        return;
    if (on) {
        wchar_t exe[MAX_PATH]{};
        GetModuleFileNameW(nullptr, exe, MAX_PATH);
        RegSetValueExW(k, kRunValueName, 0, REG_SZ, (const BYTE*)exe,
                       (DWORD)((wcslen(exe) + 1) * sizeof(wchar_t)));
    } else {
        RegDeleteValueW(k, kRunValueName);
    }
    RegCloseKey(k);
}

// Called from OverlayWindow::WndProc on WM_TRAY_ICON.
void TrayHandleIconMessage(HWND hwnd, LPARAM lParam) {
    WORD ev = LOWORD(lParam);
    if (ev == WM_LBUTTONUP || ev == WM_LBUTTONDBLCLK)
        PostMessageW(hwnd, WM_TRAY_PICK, 0, 0);          // fastest path: pick directly
    else if (ev == WM_RBUTTONUP)
        ShowTrayMenu(hwnd);
}
