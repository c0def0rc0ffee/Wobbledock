/**
 * <summary>
 * What a dock's screen edge means for how it is drawn: which of the two
 * frames it is drawn in, whether it is turned, and what follows from that
 * for the swing and for the words used for its two ends.
 * </summary>
 * <remarks>
 * The dock's drawing knows two frames only: "bottom", with the screen edge
 * side at its foot, and "top", with it at its head. A dock on the left edge
 * is the bottom frame turned a quarter turn clockwise, so that its screen
 * edge side lands on the left and its first end at the top; a dock on the
 * right edge is the top frame turned the same way. Turning points and
 * rectangles is Qt's business and is not done here; this is only the
 * part that is the project's own. PLAN.md section 22.7. Words are compared
 * exactly and in lower case: cleaning is the settings' business.
 * </remarks>
 */
#pragma once

#include <string>
#include <string_view>

namespace Wobbledock {

/** <summary>The consequences of a dock's screen edge for its drawing.</summary> */
struct EdgeFrame {
    /**
     * <summary>The frame a dock on this edge is drawn in.</summary>
     * <param name="edge">"bottom", "top", "left" or "right". Any other word counts as "bottom".</param>
     * <returns>"bottom" for the bottom and left edges, "top" for the top and right edges.</returns>
     */
    static std::string frame(std::string_view edge);

    /**
     * <summary>Whether a dock on this edge is drawn turned a quarter turn clockwise.</summary>
     * <param name="edge">The edge, as for frame.</param>
     * <returns>True for "left" and "right" only.</returns>
     */
    static bool turned(std::string_view edge);

    /**
     * <summary>The side of an icon that stays put while it swings, in the dock's own frame.</summary>
     * <param name="edge">The edge, as for frame.</param>
     * <param name="side">The side as seen on the screen: "edge", "top", "bottom", "left" or "right". Any other word counts as "edge".</param>
     * <returns>
     * "edge" for "edge". The side unchanged on an edge that is not turned.
     * On a turned edge: the screen's left is the frame's bottom, its right
     * the frame's top, its top the frame's left, its bottom the frame's right.
     * </returns>
     */
    static std::string swingSide(std::string_view edge, std::string_view side);

    /**
     * <summary>What the end of the dock with the start button is called.</summary>
     * <param name="edge">The edge, as for frame.</param>
     * <returns>"top" on a turned edge, otherwise "left".</returns>
     */
    static std::string startEnd(std::string_view edge);

    /**
     * <summary>What the other end of the dock is called.</summary>
     * <param name="edge">The edge, as for frame.</param>
     * <returns>"bottom" on a turned edge, otherwise "right".</returns>
     */
    static std::string otherEnd(std::string_view edge);
};

} // namespace Wobbledock
