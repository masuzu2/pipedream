#pragma once
#include <windows.h>
#include <dwmapi.h>
#include <string>
#include <vector>
#include "winfilter.h"

struct PickerState {
    bool open = false;
    char query[384]{};   // UTF-8
    std::vector<SourceWindowInfo> items;
    std::vector<HTHUMBNAIL> thumbs;      // live previews, parallel to items
    bool thumbsRegistered = false;
};

std::vector<SourceWindowInfo> EnumerateSourceWindows();  // ShouldList-filtered top-level windows
void PickerOpen(HWND dest, PickerState& ps);             // refresh list, clear query, register thumbs

// Live-preview thumbnails (registered against `dest`, positioned per row)
void PickerAttachThumbs(HWND dest, PickerState& ps);
void PickerClearThumbs(PickerState& ps);
void PickerSetThumbRect(PickerState& ps, size_t index, const RECT& clientRect);
std::string Utf8(const std::wstring& w);                 // wide -> UTF-8 for ImGui
std::wstring WideFromUtf8(const char* s);                // UTF-8 -> wide (for filter query)
