#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include "winfilter.h"

struct PickerState {
    bool open = false;
    char query[384]{};   // UTF-8
    std::vector<SourceWindowInfo> items;
};

std::vector<SourceWindowInfo> EnumerateSourceWindows();  // ShouldList-filtered top-level windows
void PickerOpen(PickerState& ps);                        // refresh list, clear query
std::string Utf8(const std::wstring& w);                 // wide -> UTF-8 for ImGui
std::wstring WideFromUtf8(const char* s);                // UTF-8 -> wide (for filter query)
