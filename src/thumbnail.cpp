#include "thumbnail.h"
#include <dwmapi.h>

bool ThumbMirror::Attach(HWND dest, HWND src) {
    Detach();
    HTHUMBNAIL t = nullptr;
    if (FAILED(DwmRegisterThumbnail(dest, src, &t))) return false;
    thumb_ = t;
    dest_ = dest;
    src_ = src;
    return true;
}

void ThumbMirror::SetVisible(bool visible) {
    if (!visible && thumb_) {
        DwmUnregisterThumbnail(thumb_);
        thumb_ = nullptr;
    } else if (visible && !thumb_ && dest_ && src_ && IsWindow(src_)) {
        HTHUMBNAIL t = nullptr;
        if (SUCCEEDED(DwmRegisterThumbnail(dest_, src_, &t))) thumb_ = t;
    }
}

void ThumbMirror::Resize(const RECT& dest) {
    if (!thumb_) return;
    DWM_THUMBNAIL_PROPERTIES p{};
    p.dwFlags = DWM_TNP_RECTDESTINATION | DWM_TNP_SOURCECLIENTAREAONLY;
    p.fSourceClientAreaOnly = TRUE;

    SIZE s{};
    // Aspect from the CLIENT area: DwmQueryThumbnailSourceSize includes the
    // non-client frame, but we display client-only (fSourceClientAreaOnly).
    RECT srcClient{};
    if (src_ && GetClientRect(src_, &srcClient) && srcClient.right > 0 && srcClient.bottom > 0) {
        s.cx = srcClient.right;
        s.cy = srcClient.bottom;
    } else if (FAILED(DwmQueryThumbnailSourceSize(thumb_, &s))) {
        DwmUpdateThumbnailProperties(thumb_, &p);
        return;
    }
    if (s.cx > 0 && s.cy > 0) {
        // aspect-fit + center (letterbox)
        LONG dw = dest.right - dest.left, dh = dest.bottom - dest.top;
        if (dw > 0 && dh > 0) {
            double scale = (double)dw / s.cx < (double)dh / s.cy
                               ? (double)dw / s.cx : (double)dh / s.cy;
            LONG w = (LONG)(s.cx * scale), h = (LONG)(s.cy * scale);
            LONG ox = dest.left + (dw - w) / 2, oy = dest.top + (dh - h) / 2;
            p.rcDestination = {ox, oy, ox + w, oy + h};
        } else {
            p.rcDestination = dest;
        }
    } else {
        p.rcDestination = dest;
    }
    DwmUpdateThumbnailProperties(thumb_, &p);
}

void ThumbMirror::Detach() {
    if (thumb_) { DwmUnregisterThumbnail(thumb_); thumb_ = nullptr; }
    src_ = nullptr;
}

SourceState ThumbMirror::QuerySourceState() const {
    if (!src_ || !IsWindow(src_)) return SourceState::Dead;
    if (IsIconic(src_)) return SourceState::Iconic;
    return SourceState::Alive;
}
