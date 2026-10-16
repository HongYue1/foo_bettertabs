#pragma once

// Where a panel's window really is.

#include <windows.h>

namespace bettertabs {

//! `wnd`'s rectangle in the client coordinates of `parent`, left <= right also when `parent` is
//! mirrored. A panel may ignore the position it is created at: OpenLyrics' Columns UI panel starts
//! with no size. A tab switch moves a panel only if its rectangle went stale, so the container
//! reads where a new window is instead of assuming it (test/position_test.cpp).
[[nodiscard]] inline RECT window_rect_in(HWND wnd, HWND parent) noexcept {
    RECT rc{};
    if (GetWindowRect(wnd, &rc) == FALSE) return RECT{};
    MapWindowPoints(HWND_DESKTOP, parent, reinterpret_cast<POINT*>(&rc), 2);
    return rc;
}

} // namespace bettertabs
