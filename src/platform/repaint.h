#pragma once

// Repainting a panel that a tab switch has shown.

#include <windows.h>

namespace bettertabs {

namespace repaint_detail {

inline BOOL CALLBACK invalidate_clipping(HWND wnd, LPARAM) noexcept {
    constexpr LONG_PTR both = WS_VISIBLE | WS_CLIPCHILDREN;
    if ((GetWindowLongPtrW(wnd, GWL_STYLE) & both) == both) InvalidateRect(wnd, nullptr, FALSE);
    return TRUE;
}

} // namespace repaint_detail

//! Paints a panel that a tab switch has just shown the way showing the main window would: every
//! window of it gets WM_PAINT. Showing a child window invalidates only what nothing covers, so a
//! window that clips its children and is covered by them gets no WM_PAINT at all, and a panel
//! that starts drawing from the WM_PAINT of such a host window (a visualisation starting its
//! frame timer) stays blank (test/paint_test.cpp).
//! RDW_INTERNALPAINT is not enough: a PeekMessage with PM_NOREMOVE returns an internal WM_PAINT
//! and clears it, and foobar2000's main thread makes such calls. A real update region stays until
//! BeginPaint. Windows that do not clip their children are invalid all over after the show
//! already; the others paint once more, with a DC clipped to the parts they show.
inline void invalidate_shown_panel(HWND panel) noexcept {
    InvalidateRect(panel, nullptr, FALSE);
    EnumChildWindows(panel, repaint_detail::invalidate_clipping, 0);
}

} // namespace bettertabs
