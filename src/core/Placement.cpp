#include "core/Placement.h"

#include <algorithm>

namespace pastelkeys {

Placement clampPlacement(const QRect& screen, int width, int height,
                         int marginRight, int marginBottom) {
    Placement p;
    p.width = std::clamp(width, kMinKeyboardWidth,
                         std::max(kMinKeyboardWidth, screen.width()));
    p.height = std::clamp(height, kMinKeyboardHeight,
                          std::max(kMinKeyboardHeight, screen.height()));
    p.marginRight  = std::clamp(marginRight, 0, std::max(0, screen.width() - p.width));
    p.marginBottom = std::clamp(marginBottom, 0, std::max(0, screen.height() - p.height));
    return p;
}

QRect placementRect(const QRect& screen, const Placement& p) {
    const int x = screen.x() + screen.width() - p.width - p.marginRight;
    const int y = screen.y() + screen.height() - p.height - p.marginBottom;
    return QRect(x, y, p.width, p.height);
}

} // namespace pastelkeys
