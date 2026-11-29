/**
 * <summary>What a dock's screen edge means for its drawing: see EdgeFrame.h and PLAN.md section 22.7.</summary>
 */
#include "EdgeFrame.h"

namespace Wobbledock {

std::string EdgeFrame::frame(std::string_view edge)
{
    return edge == "top" || edge == "right" ? "top" : "bottom";
}

bool EdgeFrame::turned(std::string_view edge)
{
    return edge == "left" || edge == "right";
}

std::string EdgeFrame::swingSide(std::string_view edge, std::string_view side)
{
    const bool known = side == "top" || side == "bottom" || side == "left" || side == "right";
    if (!known) {
        return "edge";
    }
    if (!turned(edge)) {
        return std::string(side);
    }
    if (side == "left") {
        return "bottom";
    }
    if (side == "right") {
        return "top";
    }
    return side == "top" ? "left" : "right";
}

std::string EdgeFrame::startEnd(std::string_view edge)
{
    return turned(edge) ? "top" : "left";
}

std::string EdgeFrame::otherEnd(std::string_view edge)
{
    return turned(edge) ? "bottom" : "right";
}

} // namespace Wobbledock
