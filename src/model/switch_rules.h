#pragma once

// The rules behind a tab's Show only if (TabExtra::show_if) and the switch to a tab as playback
// goes on (TabExtra::switch_on, switch_on_stop, switch_if): pure code, no SDK, so that
// test/switch_test.cpp can run them offline. The container runs the title formatting and
// passes the results in.

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace bettertabs {

//! Title formatting output that counts as no text: empty, or only spaces, tabs and line breaks.
//! A Show only if that gives no text hides its tab; one that is blank itself is not set.
[[nodiscard]] constexpr bool is_blank(std::string_view text) noexcept {
    return text.find_first_not_of(" \t\r\n") == std::string_view::npos;
}

//! When playback switches to a tab (TabExtra::switch_on). Stored as a byte: keep the values.
enum class SwitchOn : std::uint8_t {
    never = 0,
    //! The first track of playback the user starts: play, next, previous, a double-clicked track.
    playback_starts = 1,
    //! Those, and every track after them: the next track of a playlist, the session resumed when
    //! foobar2000 starts.
    every_track = 2,
};

//! What playback did.
enum class SwitchEvent : std::uint8_t {
    playback_starts, //!< the first track of playback the user started
    new_track,       //!< any other new track
    playback_stops,
};

//! A tab's Only if (TabExtra::switch_if) for the new track.
enum class OnlyIf : std::uint8_t { unset, matches, fails };

//! The rank of a tab that does not take part in a switch.
inline constexpr int no_rank = -1;

//! Whether a shown tab takes part in the switch for `event`, its Only if aside.
[[nodiscard]] constexpr bool takes_part(SwitchOn on, bool on_stop, SwitchEvent event) noexcept {
    switch (event) {
    case SwitchEvent::playback_starts: return on != SwitchOn::never;
    case SwitchEvent::new_track: return on == SwitchOn::every_track;
    case SwitchEvent::playback_stops: return on_stop;
    }
    return false;
}

//! The rank of a shown tab that takes part: 1 when a condition of its own asks for it (a Show
//! only if, which gives text while the tab is shown, or an Only if that gives text), 0 without
//! one, no_rank when its Only if gives no text. Only if is about the new track: as playback
//! stops it does not count.
[[nodiscard]] constexpr int switch_rank(bool show_if_set, OnlyIf only_if, SwitchEvent event) noexcept {
    if (event == SwitchEvent::playback_stops) only_if = OnlyIf::unset;
    if (only_if == OnlyIf::fails) return no_rank;
    return show_if_set || only_if == OnlyIf::matches ? 1 : 0;
}

//! The tab to switch to, from one rank per tab in strip order (no_rank for those that do not
//! take part): one with the best rank, the active tab if it is one of them, otherwise the first.
//! `active` may be out of range (none shown). ranks.size() when no tab takes part.
[[nodiscard]] constexpr std::size_t pick_switch_target(std::span<const int> ranks, std::size_t active) noexcept {
    std::size_t best = ranks.size();
    for (std::size_t i = 0; i < ranks.size(); ++i) {
        if (ranks[i] < 0) continue;
        if (best == ranks.size() || ranks[i] > ranks[best]) best = i;
    }
    if (best < ranks.size() && active < ranks.size() && ranks[active] == ranks[best]) return active;
    return best;
}

} // namespace bettertabs
