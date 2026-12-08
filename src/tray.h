#pragma once
#include <windows.h>

constexpr UINT WM_TRAY_ICON   = WM_APP + 1;   // tray callback
constexpr UINT WM_TRAY_PICK   = WM_APP + 2;
constexpr UINT WM_TRAY_TOGGLE = WM_APP + 3;
constexpr UINT WM_TRAY_QUIT   = WM_APP + 4;
constexpr UINT WM_TRAY_MOVE   = WM_APP + 5;
constexpr UINT WM_TRAY_AUTOSTART = WM_APP + 6;

bool TrayInit(HWND hwnd);
void TrayRemove(HWND hwnd);

// Shows the context menu (called from WndProc on tray icon click).
void TrayHandleIconMessage(HWND hwnd, LPARAM lParam);

// HKCU Run key "PipeDream" -> this exe
bool AutostartEnabled();
void AutostartSet(bool on);
