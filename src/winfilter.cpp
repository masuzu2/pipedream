#include "winfilter.h"

static std::wstring ToLower(std::wstring s) {
    for (wchar_t& c : s) c = (wchar_t)towlower(c);
    return s;
}

bool ShouldList(bool visible, bool cloaked, bool toolWindow, bool selfProcess,
                const std::wstring& title, int width, int height) {
    if (!visible || cloaked || toolWindow || selfProcess) return false;
    if (title.empty()) return false;
    if (width < 200 || height < 150) return false;
    return true;
}

bool MatchesFilter(const std::wstring& title, const std::wstring& exeName,
                   const std::wstring& queryLower) {
    if (queryLower.empty()) return true;
    const std::wstring t = ToLower(title), e = ToLower(exeName), q = ToLower(queryLower);
    return t.find(q) != std::wstring::npos || e.find(q) != std::wstring::npos;
}
