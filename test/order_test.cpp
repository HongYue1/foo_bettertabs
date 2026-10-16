// Offline tests for src/model/tab_order.h. Run build_tests.bat.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <vector>

#include "../src/model/tab_order.h"

using namespace bettertabs;

namespace {

int g_failures = 0;

void check(bool ok, const char* what) {
    std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) ++g_failures;
}

using Pins = std::vector<std::uint8_t>;
using Order = std::vector<std::size_t>;

//! The order after giving the tabs at `which` the pin `pin`, from `pins`.
Order repin(Pins pins, std::initializer_list<std::size_t> which, std::uint8_t pin) {
    for (const std::size_t i : which) pins[i] = pin;
    return grouped_order(pins);
}

} // namespace

int main() {
    check(pin_group(1) == 0 && pin_group(0) == 1 && pin_group(2) == 2, "groups: start, none, end");
    check(pins_grouped(Pins{}) && pins_grouped(Pins{0}) && pins_grouped(Pins{1, 1, 0, 2}) && pins_grouped(Pins{1, 2}),
          "grouped");
    check(!pins_grouped(Pins{0, 1}) && !pins_grouped(Pins{2, 0}) && !pins_grouped(Pins{1, 2, 1}), "not grouped");
    check(grouped_order(Pins{}).empty(), "no tabs");
    check(grouped_order(Pins{1, 1, 0, 0, 2}) == Order{0, 1, 2, 3, 4}, "grouped tabs stay put");
    check(grouped_order(Pins{0, 2, 1, 0, 1}) == Order{2, 4, 0, 3, 1}, "mixed tabs: groups in their own order");

    // From two start pins, three unpinned tabs and two end pins, each tab moves to the edge of its
    // new group nearest to where it was.
    const Pins pins{1, 1, 0, 0, 0, 2, 2};
    check(repin(pins, {3}, 1) == Order{0, 1, 3, 2, 4, 5, 6}, "pinned to the start: after the start pins");
    check(repin(pins, {3}, 2) == Order{0, 1, 2, 4, 3, 5, 6}, "pinned to the end: before the end pins");
    check(repin(pins, {1}, 0) == Order{0, 1, 2, 3, 4, 5, 6}, "unpinned from the start: first unpinned tab");
    check(repin(pins, {0}, 0) == Order{1, 0, 2, 3, 4, 5, 6}, "unpinned from the start, first pin");
    check(repin(pins, {6}, 0) == Order{0, 1, 2, 3, 4, 6, 5}, "unpinned from the end: last unpinned tab");
    check(repin(pins, {0}, 2) == Order{1, 2, 3, 4, 0, 5, 6}, "from the start to the end");
    check(repin(pins, {6}, 1) == Order{0, 1, 6, 2, 3, 4, 5}, "from the end to the start");
    check(repin(pins, {4, 2}, 1) == Order{0, 1, 2, 4, 3, 5, 6}, "several: they keep their order");
    check(repin(pins, {0, 1, 5, 6}, 0) == Order{0, 1, 2, 3, 4, 5, 6}, "all unpinned: nothing moves");

    std::printf("%s (%d failure%s)\n", g_failures == 0 ? "PASS" : "FAIL", g_failures, g_failures == 1 ? "" : "s");
    return g_failures == 0 ? 0 : 1;
}
