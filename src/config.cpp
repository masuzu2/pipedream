#include "config.h"
#include <cstdio>

static std::wstring CfgUtf8ToWide(const std::string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
    std::wstring w(n, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), w.data(), n);
    return w;
}
static std::string CfgWideToUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, 0);
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), s.data(), n, nullptr, nullptr);
    return s;
}
#include <fstream>
#include <shellapi.h>
#include <shlobj.h>
#include <sstream>

int ClampOpacity(int v) {
    if (v < 30) return 30;
    if (v > 100) return 100;
    return v;
}

static bool ParseInt(const std::string& s, int* out) {
    if (s.empty()) return false;
    size_t i = 0;
    while (i < s.size() && isspace((unsigned char)s[i])) i++;
    if (i >= s.size()) return false;
    errno = 0;
    char* end = nullptr;
    long v = strtol(s.c_str() + i, &end, 10);
    if (errno != 0 || end == s.c_str() + i) return false;
    while (end && *end && isspace((unsigned char)*end)) end++;
    if (*end) return false;
    if (v < INT_MIN || v > INT_MAX) return false;
    *out = (int)v;
    return true;
}

OverlayConfig DefaultConfig() {
    OverlayConfig c;
    c.hotkeys = DefaultHotkeys();
    return c;
}

bool ParseConfigText(const std::string& text, OverlayConfig& out) {
    out = DefaultConfig();
    std::istringstream ss(text);
    std::string line;
    while (std::getline(ss, line)) {
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = line.substr(0, eq);
        std::string val = line.substr(eq + 1);
        if      (key == "src_exe")   { out.sourceExe = CfgUtf8ToWide(val); continue; }
        else if (key == "src_title") { out.sourceTitle = CfgUtf8ToWide(val); continue; }
        int v;
        if (!ParseInt(val, &v)) continue;
        if      (key == "x")         out.x = v;
        else if (key == "y")         out.y = v;
        else if (key == "w")         out.w = v;
        else if (key == "h")         out.h = v;
        else if (key == "opacity")   out.opacity = ClampOpacity(v);
        else if (key == "hk_toggle") out.hotkeys.toggleVisible = v;
        else if (key == "hk_picker") out.hotkeys.picker = v;
        else if (key == "hk_media")  out.hotkeys.mediaToggle = v;
        else if (key == "hk_opdown") out.hotkeys.opacityDown = v;
        else if (key == "hk_opup")   out.hotkeys.opacityUp = v;
        else if (key == "hk_move")   out.hotkeys.moveMode = v;
    }
    // Review Focus #3: broken dims must never reach CreateWindowExW.
    // x/y stay unclamped — negative is legitimate on multi-monitor setups.
    auto clampW = [](int v) { return v <= 0 ? 480 : (v > 8192 ? 8192 : v); };
    auto clampH = [](int v) { return v <= 0 ? 270 : (v > 8192 ? 8192 : v); };
    out.w = clampW(out.w);
    out.h = clampH(out.h);
    return true;
}

std::string SerializeConfigText(const OverlayConfig& cfg) {
    char buf[128];
    std::string s;
    snprintf(buf, sizeof buf, "x=%d\n", cfg.x);           s += buf;
    snprintf(buf, sizeof buf, "y=%d\n", cfg.y);           s += buf;
    snprintf(buf, sizeof buf, "w=%d\n", cfg.w);           s += buf;
    snprintf(buf, sizeof buf, "h=%d\n", cfg.h);           s += buf;
    snprintf(buf, sizeof buf, "opacity=%d\n", cfg.opacity); s += buf;
    snprintf(buf, sizeof buf, "hk_toggle=%d\n", cfg.hotkeys.toggleVisible); s += buf;
    snprintf(buf, sizeof buf, "hk_picker=%d\n", cfg.hotkeys.picker);        s += buf;
    snprintf(buf, sizeof buf, "hk_media=%d\n", cfg.hotkeys.mediaToggle);    s += buf;
    snprintf(buf, sizeof buf, "hk_opdown=%d\n", cfg.hotkeys.opacityDown);   s += buf;
    snprintf(buf, sizeof buf, "hk_opup=%d\n", cfg.hotkeys.opacityUp);       s += buf;
    if (!cfg.sourceExe.empty())
        s += "src_exe=" + CfgWideToUtf8(cfg.sourceExe) + "\n";
    if (!cfg.sourceTitle.empty())
        s += "src_title=" + CfgWideToUtf8(cfg.sourceTitle) + "\n";
    return s;
}

OverlayConfig LoadConfig(const std::wstring& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return DefaultConfig();
    std::ostringstream ss;
    ss << f.rdbuf();
    OverlayConfig c;
    ParseConfigText(ss.str(), c);
    return c;
}

bool SaveConfig(const std::wstring& path, const OverlayConfig& cfg) {
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f << SerializeConfigText(cfg);
    return (bool)f;
}

std::wstring ConfigFilePath() {
    wchar_t buf[MAX_PATH]{};
    DWORD n = GetEnvironmentVariableW(L"APPDATA", buf, MAX_PATH);
    std::wstring dir = n > 0 && n < MAX_PATH ? std::wstring(buf) + L"\\PipeDream" : L"PipeDream";
    SHCreateDirectoryExW(nullptr, dir.c_str(), nullptr);
    return dir + L"\\config.txt";
}

void ClampWindowPos(int& x, int& y, int w, int h, int vx, int vy, int vw, int vh) {
    const int maxX = vx + vw - 80;    // keep at least 80px visible
    const int maxY = vy + vh - 80;
    if (x > maxX || y > maxY || x + w <= vx + 80 || y + h <= vy + 80) {
        // essentially invisible -> reset to a sane default
        x = 100; y = 100;
        return;
    }
    if (x < vx) x = vx;
    if (y < vy) y = vy;
    if (x + w > vx + vw) x = vx + vw - w;
    if (y + h > vy + vh) y = vy + vh - h;
}
