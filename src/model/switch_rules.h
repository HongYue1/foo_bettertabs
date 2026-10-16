#pragma once

// The rules behind a tab's Show only if (TabExtra::show_if): pure code, no SDK, so that
// test/switch_test.cpp can run them offline. The container runs the title formatting and
// passes the results in.

#include <string_view>

namespace bettertabs {

//! Title formatting output that counts as no text: empty, or only spaces, tabs and line breaks.
//! A Show only if that gives no text hides its tab; one that is blank itself is not set.
[[nodiscard]] constexpr bool is_blank(std::string_view text) noexcept {
    return text.find_first_not_of(" \t\r\n") == std::string_view::npos;
}

} // namespace bettertabs
