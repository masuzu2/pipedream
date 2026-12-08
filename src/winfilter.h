#pragma once
#include <windows.h>
#include <string>

struct SourceWindowInfo { HWND hwnd; std::wstring title; std::wstring exeName; };

// Pure filter — unit-tested. width/height = window rect size in px.
bool ShouldList(bool visible, bool cloaked, bool toolWindow, bool selfProcess,
                const std::wstring& title, int width, int height);

// query is matched case-insensitively against title and exeName; empty query matches all.
bool MatchesFilter(const std::wstring& title, const std::wstring& exeName,
                   const std::wstring& queryLower);
