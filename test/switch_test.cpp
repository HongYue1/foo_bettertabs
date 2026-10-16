// Offline tests for src/model/switch_rules.h. Run build_tests.bat.

#include <array>
#include <cstdio>
#include <vector>

#include "../src/model/switch_rules.h"

using namespace bettertabs;

namespace {

int g_failures = 0;

void check(bool ok, const char* what) {
    std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) ++g_failures;
}

//! A tab as the container sees it when playback does something.
struct Facts {
    bool shown{true};
    SwitchOn on{SwitchOn::never};
    bool on_stop{false};
    bool show_if_set{false};
    OnlyIf only_if{OnlyIf::unset};
};

//! What the container does: ranks the shown tabs that take part, then picks.
std::size_t pick(const std::vector<Facts>& tabs, SwitchEvent event, std::size_t active) {
    std::vector<int> ranks;
    for (const Facts& t : tabs) {
        ranks.push_back(t.shown && takes_part(t.on, t.on_stop, event) ? switch_rank(t.show_if_set, t.only_if)
                                                                      : no_rank);
    }
    return pick_switch_target(ranks, active);
}

constexpr std::size_t none = static_cast<std::size_t>(-1);

} // namespace

int main() {
    check(is_blank("") && is_blank(" ") && is_blank(" \t\r\n "), "blank: nothing, or only spaces, tabs, line breaks");
    check(!is_blank("1") && !is_blank("  x  ") && !is_blank("\t0\n"), "text, even 0, is not blank");
    static_assert(is_blank("") && !is_blank("a"), "usable at compile time");

    {
        using enum SwitchEvent;
        check(!takes_part(SwitchOn::never, false, playback_starts) && !takes_part(SwitchOn::never, false, new_track) &&
                  !takes_part(SwitchOn::never, false, playback_stops),
              "never: no switch");
        check(takes_part(SwitchOn::playback_starts, false, playback_starts) &&
                  !takes_part(SwitchOn::playback_starts, false, new_track),
              "when playback starts: not for the next track of a playlist");
        check(takes_part(SwitchOn::every_track, false, playback_starts) &&
                  takes_part(SwitchOn::every_track, false, new_track),
              "every new track: playback starting too");
        check(!takes_part(SwitchOn::every_track, false, playback_stops) &&
                  takes_part(SwitchOn::never, true, playback_stops) && !takes_part(SwitchOn::never, true, new_track) &&
                  !takes_part(SwitchOn::never, true, playback_starts),
              "when playback stops: on its own");
    }
    check(switch_rank(false, OnlyIf::unset) == 0, "no condition: rank 0");
    check(switch_rank(true, OnlyIf::unset) == 1, "a Show only if: rank 1");
    check(switch_rank(false, OnlyIf::matches) == 1 && switch_rank(true, OnlyIf::matches) == 1,
          "an Only if with text: rank 1");
    check(switch_rank(true, OnlyIf::fails) == no_rank && switch_rank(false, OnlyIf::fails) == no_rank,
          "an Only if without text: no switch, whatever the Show only if");
    {
        const std::array<int, 0> nothing{};
        check(pick_switch_target(nothing, 0) == 0, "no tabs: none");
        const std::array<int, 3> out{no_rank, no_rank, no_rank};
        check(pick_switch_target(out, 1) == 3, "none takes part: none");
        const std::array<int, 3> ranks{0, 1, 1};
        check(pick_switch_target(ranks, none) == 1, "the first of the best");
        check(pick_switch_target(ranks, 2) == 2, "the active tab stays when it is one of the best");
        check(pick_switch_target(ranks, 0) == 1, "an active tab that ranks lower does not");
        const std::array<int, 3> zeros{no_rank, 0, 0};
        check(pick_switch_target(zeros, 0) == 1, "an active tab that does not take part does not stay");
        check(pick_switch_target(zeros, 2) == 2, "rank 0 stays among rank 0");
    }
    {
        // Video with Show only if [$info(video_codec)], Lyrics with Only if
        // $if($stricmp(%genre%,Instrumental),,1), Slideshow with neither: all on every new track.
        // Then Playlist and Properties, switched to when playback stops, Properties only if
        // $if(%genre%,,1): a track that stops without a genre brings it up.
        std::vector<Facts> tabs(5);
        Facts& video = tabs[0];
        Facts& lyrics = tabs[1];
        Facts& slideshow = tabs[2];
        Facts& playlist = tabs[3];
        Facts& properties = tabs[4];
        video = {true, SwitchOn::every_track, false, true, OnlyIf::unset};
        lyrics = {true, SwitchOn::every_track, false, false, OnlyIf::matches};
        slideshow = {true, SwitchOn::every_track, false, false, OnlyIf::unset};
        playlist = {true, SwitchOn::never, true, false, OnlyIf::unset};
        properties = {true, SwitchOn::never, true, false, OnlyIf::fails};

        check(pick(tabs, SwitchEvent::new_track, 2) == 0, "a sung video: Video, the first of the two that ask");
        check(pick(tabs, SwitchEvent::new_track, 1) == 1, "a sung video while Lyrics is shown: Lyrics stays");
        video.shown = false; // no video codec, so Show only if hides it
        check(pick(tabs, SwitchEvent::new_track, 3) == 1, "a sung song: Lyrics");
        lyrics.only_if = OnlyIf::fails;
        check(pick(tabs, SwitchEvent::playback_starts, 3) == 2, "an instrumental: Slideshow");
        check(pick(tabs, SwitchEvent::new_track, 2) == 2, "and the next instrumental keeps it");
        check(pick(tabs, SwitchEvent::playback_stops, 2) == 3, "a track with a genre stops: Playlist");
        properties.only_if = OnlyIf::matches;
        check(pick(tabs, SwitchEvent::playback_stops, 2) == 4, "a track without a genre stops: Properties");
        check(pick(tabs, SwitchEvent::new_track, 2) == 2, "Properties takes no part in a new track");
        properties.only_if = OnlyIf::fails;
        playlist.shown = false;
        check(pick(tabs, SwitchEvent::playback_stops, 2) == 5, "a hidden tab is not switched to");
    }

    std::printf("%s (%d failure%s)\n", g_failures == 0 ? "PASS" : "FAIL", g_failures, g_failures == 1 ? "" : "s");
    return g_failures == 0 ? 0 : 1;
}
