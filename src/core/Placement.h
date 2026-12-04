#pragma once

#include <QRect>

namespace pastelkeys {

// Canonical minimum keyboard size. Kept here (not in the theme) so that layout,
// persistence, and resize logic all agree on the same threshold.
inline constexpr int kMinKeyboardWidth = 640;
inline constexpr int kMinKeyboardHeight = 280;

// Placement expressed as a size plus offsets from the bottom-right corner.
struct Placement {
    int width = 0;
    int height = 0;
    int marginRight = 0;
    int marginBottom = 0;
};

// Clamp a requested placement so the whole window fits inside `screen`.
// Enforces sensible minimums and keeps the bottom-right margins non-negative.
Placement clampPlacement(const QRect& screen, int width, int height,
                         int marginRight, int marginBottom);

// Absolute rectangle (screen coordinates) for the given placement.
QRect placementRect(const QRect& screen, const Placement& p);

} // namespace pastelkeys
