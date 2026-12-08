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

void PickerOpen(PickerState& ps) {
    ps.query[0] = L'\0';
    ps.items = EnumerateSourceWindows();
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
