#include <windows.h>
#include <dwmapi.h>
#include "window.h"
#include "renderer.h"
#include "thumbnail.h"
#include "winfilter.h"
#include "picker.h"
#include "config.h"
#include "tray.h"
#include "hotkeys.h"
#include "imgui.h"

// Temporary source discovery for first attach — picker (below) is the real way.
static bool IsCloaked(HWND h) {
    DWORD cloaked = 0;
    return SUCCEEDED(DwmGetWindowAttribute(h, DWMWA_CLOAKED, &cloaked, sizeof cloaked)) && cloaked;
}

struct FindCtx { DWORD selfPid; HWND found; };
static BOOL CALLBACK FindSourceProc(HWND h, LPARAM lp) {
    FindCtx* ctx = (FindCtx*)lp;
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
    if (!ShouldList(true, false, false, false, title, r.right - r.left, r.bottom - r.top)) return TRUE;
    ctx->found = h;
    return FALSE;
}

static HWND FindFirstSourceWindow() {
    FindCtx ctx{GetCurrentProcessId(), nullptr};
    EnumWindows(FindSourceProc, (LPARAM)&ctx);
    return ctx.found;
}

// Re-find last session's source: same exe (case-insensitive), prefer the one
// whose title still contains the remembered substring.
static HWND FindRememberedSource(const OverlayConfig& cfg) {
    if (cfg.sourceExe.empty()) return nullptr;
    HWND exeOnly = nullptr;
    for (const auto& it : EnumerateSourceWindows()) {
        if (_wcsicmp(it.exeName.c_str(), cfg.sourceExe.c_str()) != 0) continue;
        if (!cfg.sourceTitle.empty() &&
            it.title.find(cfg.sourceTitle) != std::wstring::npos)
            return it.hwnd;
        if (!exeOnly) exeOnly = it.hwnd;
    }
    return exeOnly;
}

static const char* kSourceLostText = (const char*)u8"Source lost - press Ctrl+Alt+P to pick again";

static void DrawPicker(PickerState& picker, ThumbMirror& mirror, HWND destHwnd,
                       OverlayConfig& cfg, const std::wstring& cfgPath) {
    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(vp->Pos.x + vp->Size.x * 0.5f, vp->Pos.y + vp->Size.y * 0.5f),
                            ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(460, 250), ImGuiCond_Appearing);
    ImGui::Begin((const char*)u8"Select source window", &picker.open);
    ImGui::InputTextWithHint("##q", "Type to search...", picker.query, 128);
    ImGui::BeginChild("list", ImVec2(0, 0), ImGuiChildFlags_Borders);
    std::wstring q = WideFromUtf8(picker.query);
    for (const auto& it : picker.items) {
        if (!MatchesFilter(it.title, it.exeName, q)) continue;
        std::string label = Utf8(it.title + L"  (" + it.exeName + L")");
        if (ImGui::Selectable(label.c_str())) {
            mirror.Attach(destHwnd, it.hwnd);
            cfg.sourceExe = it.exeName;      // remember for next launch
            cfg.sourceTitle = it.title;
            SaveConfig(cfgPath, cfg);
            picker.open = false;
        }
    }
    ImGui::EndChild();
    ImGui::End();
    if (ImGui::IsKeyPressed(ImGuiKey_Escape)) picker.open = false;
}

int WINAPI wWinMain(HINSTANCE hinst, HINSTANCE, PWSTR, int) {
    HANDLE mtx = CreateMutexW(nullptr, TRUE, L"Local\PipeDream_SingleInstance");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        MessageBoxW(nullptr, L"PipeDream is already running (check the tray).",
                    L"PipeDream", MB_OK | MB_ICONINFORMATION);
        return 0;
    }

    OverlayConfig cfg = LoadConfig(ConfigFilePath());
    // Saved position may sit on a monitor that no longer exists: pull it back
    ClampWindowPos(cfg.x, cfg.y, cfg.w, cfg.h,
                   GetSystemMetrics(SM_XVIRTUALSCREEN), GetSystemMetrics(SM_YVIRTUALSCREEN),
                   GetSystemMetrics(SM_CXVIRTUALSCREEN), GetSystemMetrics(SM_CYVIRTUALSCREEN));

    OverlayWindow overlay;
    if (!overlay.Create(hinst, cfg.x, cfg.y, cfg.w, cfg.h)) return 1;
    overlay.SetOpacity(cfg.opacity);
    overlay.Show(true);
    TrayInit(overlay.Hwnd());

#ifdef _DEBUG
    {   // ex-style discipline assert (Task 4)
        LONG_PTR ex = GetWindowLongPtrW(overlay.Hwnd(), GWL_EXSTYLE);
        if (!(ex & WS_EX_NOACTIVATE) || !(ex & WS_EX_LAYERED) || !(ex & WS_EX_TRANSPARENT))
            OutputDebugStringW(L"PipeDream: missing required WS_EX flags at startup\n");
    }
#endif

    Renderer renderer;
    if (!renderer.Init(overlay.Hwnd(), cfg.w, cfg.h)) return 2;

    ThumbMirror mirror;
    HWND src = FindRememberedSource(cfg);
    if (src) mirror.Attach(overlay.Hwnd(), src);

    if (!RegisterAllHotkeys(overlay.Hwnd(), cfg.hotkeys)) {
        FILE* f = fopen("C:\\Users\\-Masuzu-\\AppData\\Local\\Temp\\pipedream.log", "a");
        if (f) { fprintf(f, "some hotkeys FAILED to register\n"); fclose(f); }
    }
    const std::wstring cfgPath = ConfigFilePath();
    auto SaveNow = [&]() { SaveConfig(cfgPath, cfg); };

    PickerState picker;
    bool prevPicker = false;
    bool visible = true;

    if (!mirror.Source()) PickerOpen(picker);   // first run: teach + pick right away

    bool done = false;
    ULONGLONG lastTopmost = 0, lastThumbFit = 0, lastStyleHeal = 0, osdUntil = 0, lastRecover = 0;
    bool wasMirror = false;
    while (!done) {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
            if (msg.message == WM_QUIT) done = true;
            // Tray menu commands arrive as WM_COMMAND (TrackPopupMenu) with our
            // WM_TRAY_* IDs in wParam; direct WM_TRAY_* kept for programmatic use.
            if (msg.message == WM_COMMAND || msg.message == WM_TRAY_QUIT ||
                msg.message == WM_TRAY_PICK || msg.message == WM_TRAY_TOGGLE ||
                msg.message == WM_TRAY_MOVE || msg.message == WM_TRAY_AUTOSTART) {
                UINT id = msg.message == WM_COMMAND ? (UINT)msg.wParam : msg.message;
                if (id == WM_TRAY_QUIT) done = true;
                if (id == WM_TRAY_PICK && !picker.open) PickerOpen(picker);
                if (id == WM_TRAY_TOGGLE) {
                    visible = !visible;
                    overlay.Show(visible);
                    if (visible) overlay.SetPickerMode(picker.open);  // keep picker usable
                }
                if (id == WM_TRAY_MOVE) overlay.SetMoveMode(!overlay.MoveMode());
                if (id == WM_TRAY_AUTOSTART) AutostartSet(!AutostartEnabled());
            }
            if (msg.message == WM_HOTKEY) {
                switch ((Cmd)msg.wParam) {
                case Cmd::ToggleVisible:
                    visible = !visible;
                    overlay.Show(visible);
                    if (visible) overlay.SetPickerMode(picker.open);  // keep picker usable
                    break;
                case Cmd::OpenPicker:
                    if (!picker.open) PickerOpen(picker);
                    break;
                case Cmd::MediaToggle:
                    SendMediaKey(true);
                    break;
                case Cmd::MoveMode:
                    overlay.SetMoveMode(!overlay.MoveMode());
                    break;
                case Cmd::OpacityDown:
                case Cmd::OpacityUp:
                    cfg.opacity = ClampOpacity(cfg.opacity + ((Cmd)msg.wParam == Cmd::OpacityUp ? 10 : -10));
                    overlay.SetOpacity(cfg.opacity);
                    SaveNow();
                    osdUntil = GetTickCount64() + 1200;
                    break;
                }
            }
        }
        if (done) break;

        if (picker.open != prevPicker) { overlay.SetPickerMode(picker.open); prevPicker = picker.open; }

        SIZE sz;
        if (overlay.ConsumeSizeChanged(&sz) && sz.cx > 0 && sz.cy > 0)
            renderer.Resize(sz.cx, sz.cy);

        if (overlay.MoveMode()) {
            int wheel = overlay.ConsumeWheelDelta();
            if (wheel != 0) {
                cfg.opacity = ClampOpacity(cfg.opacity + wheel * 5);
                overlay.SetOpacity(cfg.opacity);
                SaveNow();
                osdUntil = GetTickCount64() + 1200;
            }
        }

        RECT gr;
        if (overlay.ConsumeGeometryChanged(&gr)) {
            cfg.x = gr.left; cfg.y = gr.top;
            cfg.w = gr.right - gr.left; cfg.h = gr.bottom - gr.top;
            SaveNow();
        }

        ULONGLONG now = GetTickCount64();
        bool refit = false;
        if (now - lastTopmost > 500) {
            lastTopmost = now;
            SetWindowPos(overlay.Hwnd(), HWND_TOPMOST, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            refit = true;
        }
        if (now - lastStyleHeal > 1000) {
            lastStyleHeal = now;
            // self-heal: keep click-through discipline unless picker mode owns the styles
            if (!picker.open) {
                LONG_PTR ex = GetWindowLongPtrW(overlay.Hwnd(), GWL_EXSTYLE);
                LONG_PTR want = ex | WS_EX_LAYERED | WS_EX_TOPMOST |
                                WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_TRANSPARENT;
                if (want != ex) SetWindowLongPtrW(overlay.Hwnd(), GWL_EXSTYLE, want);
            }
        }
        RECT rc{};
        GetClientRect(overlay.Hwnd(), &rc);
        // DWM thumbnail composites OVER our DX11 content — unregister it while our
        // own UI (picker / source-lost text) must show, and push its top edge below
        // the drag band while the band is interactive.
        // never-stuck: if the source window was destroyed, keep looking for a
        // window matching what we remembered (e.g. Chrome reopened after a crash)
        bool wantMirror = !picker.open && mirror.QuerySourceState() == SourceState::Alive;
        if (mirror.Source() && !wantMirror &&
            mirror.QuerySourceState() == SourceState::Dead && now - lastRecover > 2000) {
            lastRecover = now;
            HWND again = FindRememberedSource(cfg);
            if (again && again != mirror.Source()) mirror.Attach(overlay.Hwnd(), again);
        }
        mirror.SetVisible(wantMirror);
        RECT dest = rc;
        if (overlay.Interactive()) dest.top += OverlayWindow::BAND_H;
        if (wantMirror && !wasMirror) mirror.Resize(dest);   // no flicker on re-show
        if (wantMirror && (refit || now - lastThumbFit > 500)) {
            lastThumbFit = now;
            mirror.Resize(dest);
        }
        wasMirror = wantMirror;

        renderer.NewFrame();
        {
            ImGuiViewport* vp = ImGui::GetMainViewport();
            ImGui::SetNextWindowPos(vp->Pos);
            ImGui::SetNextWindowSize(vp->Size);
            const ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs |
                                           ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove |
                                           ImGuiWindowFlags_NoSavedSettings |
                                           ImGuiWindowFlags_NoBringToFrontOnFocus;
            ImGui::Begin("overlay", nullptr, flags);
            if (overlay.Interactive()) {
                ImDrawList* dl = ImGui::GetWindowDrawList();
                float bw = vp->Size.x;
                dl->AddRectFilled(vp->Pos, ImVec2(vp->Pos.x + bw, vp->Pos.y + OverlayWindow::BAND_H),
                                  IM_COL32(0, 0, 0, 115));
                const char* hint = "drag here - resize corner";
                ImVec2 ts = ImGui::CalcTextSize(hint);
                ImGui::SetCursorPos(ImVec2(bw - ts.x - 8.0f, 4.0f));
                ImGui::TextUnformatted(hint);
            }
            SourceState st = mirror.QuerySourceState();
            if (st != SourceState::Alive) {
                // never attached = first-run teaching screen; otherwise source lost
                const char* msg = mirror.Source()
                    ? kSourceLostText
                    : (const char*)u8"Press Ctrl+Alt+P to pick a window to watch (e.g. YouTube in Chrome)\n"
                      u8"Drag the top bar to move - bottom-right corner resizes - everything else is click-through";
                ImVec2 ts = ImGui::CalcTextSize(msg);
                ImGui::SetCursorPos(ImVec2((vp->Size.x - ts.x) * 0.5f, (vp->Size.y - ts.y) * 0.5f));
                ImGui::TextUnformatted(msg);
            }
            ImGui::End();

            if (now < osdUntil) {
                char buf[32];
                snprintf(buf, sizeof buf, "opacity %d%%", cfg.opacity);
                ImDrawList* fg = ImGui::GetForegroundDrawList();
                ImVec2 ts = ImGui::CalcTextSize(buf);
                ImVec2 p(vp->Pos.x + vp->Size.x * 0.5f, vp->Pos.y + OverlayWindow::BAND_H + 8.0f);
                fg->AddRectFilled(ImVec2(p.x - ts.x * 0.6f, p.y - 4.0f),
                                  ImVec2(p.x + ts.x * 0.6f, p.y + ts.y + 4.0f),
                                  IM_COL32(10, 10, 14, 180), 4.0f);
                fg->AddText(ImVec2(p.x - ts.x * 0.5f, p.y), IM_COL32(235, 235, 240, 255), buf);
            }

            if (overlay.MoveMode()) {
                ImDrawList* fg = ImGui::GetForegroundDrawList();
                ImVec2 a = vp->Pos, b(vp->Pos.x + vp->Size.x, vp->Pos.y + vp->Size.y);
                fg->AddRect(a, b, IM_COL32(122, 162, 247, 255), 0.0f, 0, 3.0f);
                const char* mm = (const char*)u8"Move mode: drag the whole window - press Ctrl+Alt+M again when done";
                ImVec2 ts = ImGui::CalcTextSize(mm);
                fg->AddRectFilled(ImVec2(a.x, b.y - ts.y - 12.0f), b, IM_COL32(10, 10, 14, 200));
                fg->AddText(ImVec2(a.x + 8.0f, b.y - ts.y - 6.0f), IM_COL32(235, 235, 240, 255), mm);
            }

            if (picker.open) DrawPicker(picker, mirror, overlay.Hwnd(), cfg, cfgPath);
        }
        renderer.Render();
        Sleep(10);
    }
    renderer.Shutdown();
    TrayRemove(overlay.Hwnd());
    SaveNow();
    if (mtx) { ReleaseMutex(mtx); CloseHandle(mtx); }
    return 0;
}
