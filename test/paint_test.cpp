// Does a panel whose client area is covered by its own child get WM_PAINT when a tab shows it?
// foo_vis_avs starts its timer from WM_PAINT of its host window, and that window (WS_CLIPCHILDREN)
// is covered entirely by its render window. Shown by ShowWindow on a tab switch, the host got no
// WM_PAINT (only its child did), so the visualization ignored the music until the main window was
// minimized and restored. Showing the main window paints every window of the tree.
// RDW_INTERNALPAINT looks like the fix here, but not in foobar2000: its main loop peeks with
// PM_NOREMOVE before it removes a message, and that returns an internal WM_PAINT and clears it.
#include <windows.h>
#include <cstdio>

#include "../src/platform/repaint.h"

namespace {

struct Counts {
    int host = 0;
    int render = 0;
    int others = 0;
};

Counts g;
HWND g_host = nullptr;
HWND g_render = nullptr;

LRESULT CALLBACK proc(HWND wnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_PAINT) {
        if (wnd == g_host) {
            ++g.host;
        } else if (wnd == g_render) {
            ++g.render;
        } else {
            ++g.others;
        }
        PAINTSTRUCT ps;
        BeginPaint(wnd, &ps);
        EndPaint(wnd, &ps);
        return 0;
    }
    return DefWindowProcW(wnd, msg, wp, lp);
}

// Like foo_vis_avs: the host keeps its render window over its whole client area.
LRESULT CALLBACK host_proc(HWND wnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_CREATE) {
        RECT rc;
        GetClientRect(wnd, &rc);
        g_render = CreateWindowExW(WS_EX_NOPARENTNOTIFY, L"pt_plain", L"", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, 0,
                                   0, rc.right, rc.bottom, wnd, nullptr, nullptr, nullptr);
    } else if (msg == WM_SIZE && g_render != nullptr) {
        MoveWindow(g_render, 0, 0, LOWORD(lp), HIWORD(lp), TRUE);
    }
    return proc(wnd, msg, wp, lp);
}

// Like a Columns UI splitter: shows its (hidden) children only from WM_SHOWWINDOW.
LRESULT CALLBACK splitter_proc(HWND wnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_SHOWWINDOW && wp == TRUE && lp == 0) {
        for (HWND c = GetWindow(wnd, GW_CHILD); c != nullptr; c = GetWindow(c, GW_HWNDNEXT)) ShowWindow(c, SW_SHOWNA);
    }
    return proc(wnd, msg, wp, lp);
}

// foobar2000's main loop looks before it takes (PeekMessage with PM_NOREMOVE, then PM_REMOVE).
bool g_like_foobar2000 = false;

void pump() {
    MSG m;
    for (int i = 0; i < 10000; ++i) {
        if (g_like_foobar2000 && !PeekMessageW(&m, nullptr, 0, 0, PM_NOREMOVE)) break;
        if (!PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) break;
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
}

constexpr RECT content{0, 30, 400, 300};
constexpr int content_w = content.right - content.left;
constexpr int content_h = content.bottom - content.top;
constexpr DWORD panel_style = WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN;

// Main window, tabs container, and the panel of the active tab.
struct Scene {
    HWND top = nullptr;
    HWND container = nullptr;
    HWND old = nullptr;
};

Scene make_scene() {
    Scene s;
    s.top = CreateWindowExW(0, L"pt_plain", L"", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 0, 0, 420, 340, nullptr, nullptr,
                            nullptr, nullptr);
    s.container = CreateWindowExW(WS_EX_CONTROLPARENT, L"pt_plain", L"", panel_style, 0, 0, 400, 300, s.top, nullptr,
                                  nullptr, nullptr);
    s.old = CreateWindowExW(0, L"pt_plain", L"", panel_style, content.left, content.top, content_w, content_h,
                            s.container, nullptr, nullptr, nullptr);
    pump();
    return s;
}

// Created on the switch, as the Default UI host does it: the element makes its window, the host
// moves it into place hidden.
HWND create_host(const Scene& s) {
    g_render = nullptr;
    g_host = CreateWindowExW(0, L"pt_host", L"", panel_style, 0, 0, 100, 100, s.container, nullptr, nullptr, nullptr);
    SetWindowPos(g_host, nullptr, content.left, content.top, content_w, content_h,
                 SWP_NOZORDER | SWP_NOACTIVATE | SWP_HIDEWINDOW);
    pump();
    g = {};
    return g_host;
}

// The host in a splitter that clips its children, all shown already: only the splitter is shown
// by the switch.
HWND create_in_clipping_splitter(const Scene& s) {
    g_render = nullptr;
    const HWND split = CreateWindowExW(WS_EX_CONTROLPARENT, L"pt_plain", L"", panel_style & ~WS_VISIBLE, content.left,
                                       content.top, content_w, content_h, s.container, nullptr, nullptr, nullptr);
    g_host = CreateWindowExW(0, L"pt_host", L"", panel_style, 0, 0, content_w / 2, content_h, split, nullptr, nullptr,
                             nullptr);
    CreateWindowExW(0, L"pt_plain", L"", panel_style, content_w / 2, 0, content_w - content_w / 2, content_h, split,
                    nullptr, nullptr, nullptr);
    pump();
    g = {};
    return split;
}

// The host in a splitter that shows its children itself, when it is shown.
HWND create_in_splitter(const Scene& s) {
    g_render = nullptr;
    const DWORD hidden = panel_style & ~WS_VISIBLE;
    const HWND split = CreateWindowExW(WS_EX_CONTROLPARENT, L"pt_splitter", L"", hidden, content.left, content.top,
                                       content_w, content_h, s.container, nullptr, nullptr, nullptr);
    g_host = CreateWindowExW(0, L"pt_host", L"", hidden, 0, 0, content_w / 2, content_h, split, nullptr, nullptr,
                             nullptr);
    CreateWindowExW(0, L"pt_plain", L"", hidden, content_w / 2, 0, content_w - content_w / 2, content_h, split,
                    nullptr, nullptr, nullptr);
    pump();
    g = {};
    return split;
}

// What TabsCore::activate does: show the new panel, hide the old one, then paint every window of
// the new panel.
void switch_to(const Scene& s, HWND panel, bool fix) {
    ShowWindow(panel, SW_SHOWNA);
    ShowWindow(s.old, SW_HIDE);
    if (fix) bettertabs::invalidate_shown_panel(panel);
}

void show(const char* what) {
    pump();
    std::printf("%-58s WM_PAINT host=%d render=%d others=%d\n", what, g.host, g.render, g.others);
}

// The host is painted, its render window once (no second paint), nothing else more than without.
int check(const char* what, int others) {
    show(what);
    const bool ok = g.host >= 1 && g.render == 1 && g.others <= others;
    if (!ok) std::printf("FAIL  expected host>=1 render=1 others<=%d\n", others);
    return ok ? 0 : 1;
}

void finish(Scene& s) {
    DestroyWindow(s.top);
    pump();
    g_host = nullptr;
    g_render = nullptr;
}

} // namespace

int main() {
    WNDCLASSW wc{};
    wc.lpfnWndProc = proc;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = L"pt_plain";
    RegisterClassW(&wc);
    wc.lpfnWndProc = host_proc;
    wc.lpszClassName = L"pt_host";
    RegisterClassW(&wc);
    wc.lpfnWndProc = splitter_proc;
    wc.lpszClassName = L"pt_splitter";
    RegisterClassW(&wc);
    int bad = 0;

    std::printf("(observed behaviour, not asserted)\n");
    {
        Scene s = make_scene();
        switch_to(s, create_host(s), false);
        show("show the new panel, then hide the old one");
        finish(s);
    }
    {
        Scene s = make_scene();
        const HWND host = create_host(s);
        ShowWindow(s.old, SW_HIDE);
        ShowWindow(host, SW_SHOWNORMAL);
        show("hide the old panel, then show the new one");
        finish(s);
    }
    {
        Scene s = make_scene();
        switch_to(s, create_host(s), false);
        RedrawWindow(s.container, &content, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
        show("... + RedrawWindow(container, RDW_INVALIDATE | ALLCHILDREN)");
        finish(s);
    }
    {
        Scene s = make_scene();
        const HWND host = create_host(s);
        switch_to(s, host, false);
        RedrawWindow(host, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
        show("... + RedrawWindow(new panel, RDW_INVALIDATE | ALLCHILDREN)");
        finish(s);
    }
    {
        Scene s = make_scene();
        const HWND host = create_host(s);
        switch_to(s, host, false);
        InvalidateRect(host, nullptr, TRUE);
        show("... + InvalidateRect(new panel)");
        finish(s);
    }
    {
        Scene s = make_scene();
        const HWND host = create_host(s);
        switch_to(s, host, false);
        RedrawWindow(host, nullptr, nullptr, RDW_INTERNALPAINT | RDW_ALLCHILDREN);
        show("... + RedrawWindow(new panel, RDW_INTERNALPAINT | ALLCHILDREN)");
        finish(s);
    }
    {
        Scene s = make_scene();
        const HWND host = create_host(s);
        switch_to(s, host, false);
        RedrawWindow(host, nullptr, nullptr, RDW_INTERNALPAINT | RDW_ALLCHILDREN);
        g_like_foobar2000 = true;
        show("    the same, in a main loop like foobar2000's");
        g_like_foobar2000 = false;
        finish(s);
    }
    {
        Scene s = make_scene();
        switch_to(s, create_in_splitter(s), false);
        show("in a splitter that shows it from WM_SHOWWINDOW");
        finish(s);
    }
    {
        Scene s = make_scene();
        switch_to(s, create_in_clipping_splitter(s), false);
        show("in a splitter that clips its children");
        finish(s);
    }
    {
        // What happens at start-up, or on restoring the minimized main window.
        Scene s = make_scene();
        ShowWindow(s.top, SW_HIDE);
        pump();
        switch_to(s, create_host(s), false);
        pump();
        g = {};
        ShowWindow(s.top, SW_SHOWNA);
        show("shown by showing the main window");
        finish(s);
    }

    std::printf("(asserted: show, hide, invalidate_shown_panel; main loop like foobar2000's)\n");
    g_like_foobar2000 = true;
    {
        Scene s = make_scene();
        switch_to(s, create_host(s), true);
        bad |= check("created on the switch", 0);
        finish(s);
    }
    {
        Scene s = make_scene();
        const HWND host = create_host(s);
        switch_to(s, host, true);
        pump();
        ShowWindow(s.old, SW_SHOWNA);
        ShowWindow(host, SW_HIDE);
        pump();
        g = {};
        switch_to(s, host, true);
        bad |= check("switched back to", 0);
        finish(s);
    }
    {
        Scene s = make_scene();
        switch_to(s, create_in_splitter(s), true);
        bad |= check("in a splitter that shows it from WM_SHOWWINDOW", 2);
        finish(s);
    }
    {
        Scene s = make_scene();
        switch_to(s, create_in_clipping_splitter(s), true);
        bad |= check("in a splitter that clips its children", 2);
        finish(s);
    }
    return bad;
}
