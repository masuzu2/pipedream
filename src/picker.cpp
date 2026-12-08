#include "picker.h"
#include <dwmapi.h>

std::string Utf8(const std::wstring& w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, 0);
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), s.data(), n, nullptr, nullptr);
    return s;
}

static bool IsCloaked(HWND h) {
    DWORD cloaked = 0;
    return SUCCEEDED(DwmGetWindowAttribute(h, DWMWA_CLOAKED, &cloaked, sizeof cloaked)) && cloaked;
}

static std::wstring ExeNameOf(HWND h) {
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    std::wstring name;
    HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (p) {
        wchar_t buf[MAX_PATH]{};
        DWORD sz = MAX_PATH;
        if (QueryFullProcessImageNameW(p, 0, buf, &sz)) {
            name = buf;
            size_t slash = name.find_last_of(L"\\/");
            if (slash != std::wstring::npos) name = name.substr(slash + 1);
        }
        CloseHandle(p);
    }
    return name;
}

struct EnumCtx {
    DWORD selfPid;
    std::vector<SourceWindowInfo> out;
};

static BOOL CALLBACK EnumProc(HWND h, LPARAM lp) {
    EnumCtx* ctx = (EnumCtx*)lp;
    if (!IsWindowVisible(h) || IsCloaked(h)) return TRUE;
    LONG_PTR ex = GetWindowLongPtrW(h, GWL_EXSTYLE);
    if (ex & WS_EX_TOOLWINDOW) return TRUE;
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    if (pid == ctx->selfPid) return TRUE;
    wchar_t title[256]{};
    int len = GetWindowTextW(h, title, 256);
    if (len == 0) return TRUE;
    RECT r{};
    if (!GetWindowRect(h, &r)) return TRUE;
    if (!ShouldList(true, IsCloaked(h), false, false, title, r.right - r.left, r.bottom - r.top))
        return TRUE;
    ctx->out.push_back({h, title, ExeNameOf(h)});
    return TRUE;
}

std::vector<SourceWindowInfo> EnumerateSourceWindows() {
    EnumCtx ctx{GetCurrentProcessId(), {}};
    EnumWindows(EnumProc, (LPARAM)&ctx);
    return ctx.out;
}

void PickerAttachThumbs(HWND dest, PickerState& ps) {
    if (ps.thumbsRegistered) return;
    for (auto& it : ps.items) {
        HTHUMBNAIL t = nullptr;
        if (FAILED(DwmRegisterThumbnail(dest, it.hwnd, &t))) t = nullptr;
        ps.thumbs.push_back(t);
        if (t) {
            // CRITICAL: a freshly registered thumbnail defaults to a FULL-window
            // rect that composites OVER our ImGui UI (ignores window alpha).
            // Park it tiny until its row positions it.
            DWM_THUMBNAIL_PROPERTIES p{};
            p.dwFlags = DWM_TNP_RECTDESTINATION | DWM_TNP_SOURCECLIENTAREAONLY;
            p.fSourceClientAreaOnly = TRUE;
            p.rcDestination = {2, 2, 6, 6};
            DwmUpdateThumbnailProperties(ps.thumbs.back(), &p);
        }
    }
    ps.thumbsRegistered = true;
}

void PickerClearThumbs(PickerState& ps) {
    for (auto t : ps.thumbs) if (t) DwmUnregisterThumbnail(t);
    ps.thumbs.clear();
    ps.thumbsRegistered = false;
}

void PickerSetThumbRect(PickerState& ps, size_t i, const RECT& r) {
    if (i >= ps.thumbs.size() || !ps.thumbs[i]) return;
    DWM_THUMBNAIL_PROPERTIES p{};
    p.dwFlags = DWM_TNP_RECTDESTINATION | DWM_TNP_SOURCECLIENTAREAONLY;
    p.fSourceClientAreaOnly = TRUE;
    p.rcDestination = r;
    DwmUpdateThumbnailProperties(ps.thumbs[i], &p);
}

void PickerOpen(HWND dest, PickerState& ps) {
    ps.query[0] = 0;
    PickerClearThumbs(ps);
    ps.items = EnumerateSourceWindows();
    // TEMP TEST: skip thumbnails
    // PickerAttachThumbs(dest, ps);
    ps.open = true;
}

std::wstring WideFromUtf8(const char* s) {
    if (!s || !*s) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, nullptr, 0);   // n includes the null
    if (n <= 1) return {};
    std::wstring w(n - 1, 0);
    MultiByteToWideChar(CP_UTF8, 0, s, -1, w.data(), n - 1);      // never write past the buffer
    return w;
}
