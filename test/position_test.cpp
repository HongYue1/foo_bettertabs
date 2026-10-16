// Does a tab switch size a panel that ignores the position it is created at?
// The Columns UI host creates a panel's window with the content rectangle as its position, and a
// switch moves a panel only if its rectangle went stale. OpenLyrics' Columns UI panel creates its
// window the way ATL does without a rectangle (CW_USEDEFAULT), and a child window made that way
// has no size. Taken to be at the content rectangle, such a panel would stay empty until the
// container is resized, so the container reads where a new window is (src/platform/window_rect.h).
#include <windows.h>
#include <cstdio>

#include "../src/platform/window_rect.h"

namespace {

int g_sizes = 0; // WM_SIZE of the panel

LRESULT CALLBACK panel_proc(HWND wnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_SIZE) ++g_sizes;
    return DefWindowProcW(wnd, msg, wp, lp);
}

constexpr RECT content{0, 30, 400, 300};
constexpr int content_w = content.right - content.left;
constexpr int content_h = content.bottom - content.top;
constexpr DWORD panel_style = WS_CHILD | WS_CLIPSIBLINGS | WS_CLIPCHILDREN; // a panel is created hidden

bool same(const RECT& a, const RECT& b) {
    return a.left == b.left && a.top == b.top && a.right == b.right && a.bottom == b.bottom;
}

// Main window (hidden) and the tabs container in it.
struct Scene {
    HWND top = nullptr;
    HWND container = nullptr;
};

Scene make_scene(DWORD top_ex_style) {
    Scene s;
    s.top = CreateWindowExW(top_ex_style, L"pos_plain", L"", WS_OVERLAPPEDWINDOW, 0, 0, 440, 360, nullptr, nullptr,
                            nullptr, nullptr);
    s.container = CreateWindowExW(WS_EX_CONTROLPARENT, L"pos_plain", L"", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, 0, 0,
                                  400, 300, s.top, nullptr, nullptr, nullptr);
    return s;
}

// Like OpenLyrics: no position, no size.
HWND create_unplaced(const Scene& s) {
    return CreateWindowExW(0, L"pos_panel", L"", panel_style, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
                           CW_USEDEFAULT, s.container, nullptr, nullptr, nullptr);
}

// Like most panels: at the position the host gives.
HWND create_placed(const Scene& s) {
    return CreateWindowExW(0, L"pos_panel", L"", panel_style, content.left, content.top, content_w, content_h,
                           s.container, nullptr, nullptr, nullptr);
}

// What TabsCore does with a new panel window: ensure_window records its rectangle, activate moves
// it only if that is not the content rectangle, then shows it. True if it moved it.
bool show_new_panel(HWND panel, const RECT& applied) {
    const bool move = !same(applied, content);
    if (move)
        SetWindowPos(panel, nullptr, content.left, content.top, content_w, content_h, SWP_NOZORDER | SWP_NOACTIVATE);
    ShowWindow(panel, SW_SHOWNA);
    return move;
}

// The panel ends at the content rectangle; `moves` says whether the switch had to move it.
int check(const char* what, const Scene& s, HWND panel, bool moved, bool moves) {
    const RECT at = bettertabs::window_rect_in(panel, s.container);
    RECT client{};
    GetClientRect(panel, &client);
    std::printf("%-52s at (%ld,%ld)-(%ld,%ld) %ld x %ld, moved %d, WM_SIZE %d\n", what, at.left, at.top, at.right,
                at.bottom, client.right, client.bottom, moved ? 1 : 0, g_sizes);
    const bool ok = same(at, content) && client.right == content_w && client.bottom == content_h && moved == moves &&
                    g_sizes == (moves ? 1 : 0);
    if (!ok)
        std::printf("FAIL  expected (%ld,%ld)-(%ld,%ld), moved %d\n", content.left, content.top, content.right,
                    content.bottom, moves ? 1 : 0);
    return ok ? 0 : 1;
}

int run(const char* layout, DWORD top_ex_style) {
    int bad = 0;
    char what[96];
    {
        const Scene s = make_scene(top_ex_style);
        const HWND panel = create_unplaced(s);
        const RECT created = bettertabs::window_rect_in(panel, s.container);
        std::printf("%s: created without a position at (%ld,%ld)-(%ld,%ld)\n", layout, created.left, created.top,
                    created.right, created.bottom);
        g_sizes = 0;
        std::snprintf(what, sizeof(what), "%s: no position, rectangle read", layout);
        bad |= check(what, s, panel, show_new_panel(panel, created), true);
        DestroyWindow(s.top);
    }
    {
        const Scene s = make_scene(top_ex_style);
        const HWND panel = create_placed(s);
        g_sizes = 0;
        std::snprintf(what, sizeof(what), "%s: at the position given, rectangle read", layout);
        bad |= check(what, s, panel, show_new_panel(panel, bettertabs::window_rect_in(panel, s.container)), false);
        DestroyWindow(s.top);
    }
    {
        const Scene s = make_scene(top_ex_style);
        const HWND panel = create_unplaced(s);
        g_sizes = 0;
        const bool moved = show_new_panel(panel, content);
        RECT client{};
        GetClientRect(panel, &client);
        std::printf("%s: no position, rectangle assumed: %ld x %ld, moved %d (observed, not asserted)\n", layout,
                    client.right, client.bottom, moved ? 1 : 0);
        DestroyWindow(s.top);
    }
    return bad;
}

} // namespace

int main() {
    WNDCLASSW wc{};
    wc.lpfnWndProc = DefWindowProcW;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = L"pos_plain";
    RegisterClassW(&wc);
    wc.lpfnWndProc = panel_proc;
    wc.lpszClassName = L"pos_panel";
    RegisterClassW(&wc);
    int bad = 0;
    bad |= run("left to right", 0);
    bad |= run("mirrored", WS_EX_LAYOUTRTL);
    return bad;
}
