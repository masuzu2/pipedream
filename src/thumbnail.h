#pragma once
#include <windows.h>
#include <dwmapi.h>

enum class SourceState { Alive, Iconic, Dead };

// Live mirror of a source window via DWM Thumbnail API.
class ThumbMirror {
public:
    bool Attach(HWND dest, HWND src);    // registers thumbnail (detaches previous)
    void Resize(const RECT& destClient); // aspect-fit, centered in dest rect
    void SetVisible(bool visible);       // unregister/register around our own UI
    void Detach();
    HWND Source() const { return src_; }
    SourceState QuerySourceState() const;

    ~ThumbMirror() { Detach(); }

private:
    HWND dest_ = nullptr;
    HWND src_ = nullptr;
    HTHUMBNAIL thumb_ = nullptr;
};
