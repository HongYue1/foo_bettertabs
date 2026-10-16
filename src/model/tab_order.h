#pragma once

// Pinned tabs and where they go. The tabs pinned to the start come first, then the unpinned
// ones, then those pinned to the end; each group keeps its own order. Pure functions over the
// pins in tab order (TabExtra::pin), shared by the container and the Configure dialog and
// tested offline (test/order_test.cpp).

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <span>
#include <vector>

namespace bettertabs {

//! The place of a pin's group in the order: 0 pinned to the start (pin 1), 1 not pinned (pin 0),
//! 2 pinned to the end (pin 2).
[[nodiscard]] constexpr int pin_group(std::uint8_t pin) noexcept { return pin == 1 ? 0 : pin == 2 ? 2 : 1; }

//! The tabs are in their groups already (the usual case).
[[nodiscard]] inline bool pins_grouped(std::span<const std::uint8_t> pins) noexcept {
    for (std::size_t i = 1; i < pins.size(); ++i) {
        if (pin_group(pins[i - 1]) > pin_group(pins[i])) return false;
    }
    return true;
}

//! The order that puts the tabs in their groups, each group in its present order:
//! new[i] = old[order[i]]. As the tabs are kept in their groups, after some pins changed this
//! moves each changed tab no further than it must, to the edge of its new group nearest to where
//! it was: pinned to the start, after the start pins; to the end, before the end pins; unpinned,
//! first or last of the unpinned tabs.
[[nodiscard]] inline std::vector<std::size_t> grouped_order(std::span<const std::uint8_t> pins) {
    std::vector<std::size_t> order(pins.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(),
                     [&](std::size_t a, std::size_t b) { return pin_group(pins[a]) < pin_group(pins[b]); });
    return order;
}

} // namespace bettertabs
