/**
 * <summary>
 * The zoom mathematics of the dock: given where the pointer is along the
 * row of icons, how big is each icon and where does it sit.
 * </summary>
 * <remarks>
 * Pure C++ with no Qt Quick, window or screen dependency, so it can be
 * tested on its own. PLAN.md section 5.3 is the specification, and the
 * tests in tests/tst_zoomcurve.cpp are written from that section alone.
 * All positions are in resting row coordinates: zero is the left end of
 * the row when nothing is zoomed, so results may be negative.
 * </remarks>
 */
#pragma once

#include <optional>
#include <vector>

namespace Wobbledock {

/**
 * <summary>The fixed inputs of a layout: how many icons and how they are sized.</summary>
 * <remarks>
 * Values are taken as given and never rejected. A max below base means no
 * zoom, and a spread of zero or less means no zoom.
 * </remarks>
 */
struct ZoomParams {
    /** <summary>Number of icons in the row. Zero is valid and gives an empty layout.</summary> */
    int count = 0;
    /** <summary>Icon size at rest, in pixels.</summary> */
    double base = 48.0;
    /** <summary>Icon size when its resting centre is exactly under the pointer, in pixels.</summary> */
    double max = 96.0;
    /** <summary>Fixed space between neighbouring icons, in pixels. Never zoomed.</summary> */
    double gap = 8.0;
    /** <summary>Distance from the pointer, in pixels, at which an icon is back to base size.</summary> */
    double spread = 160.0;
};

/** <summary>Where one icon sits in a layout.</summary> */
struct IconPlacement {
    /** <summary>Left edge of the icon, in resting row coordinates.</summary> */
    double left = 0.0;
    /** <summary>Width and height of the icon, in pixels.</summary> */
    double size = 0.0;
};

/** <summary>A whole row: every icon in order, and the extent of the row.</summary> */
struct ZoomLayout {
    /** <summary>One entry per icon, left to right.</summary> */
    std::vector<IconPlacement> icons;
    /** <summary>Left edge of the row, in resting row coordinates. Zero at rest.</summary> */
    double left = 0.0;
    /** <summary>Total width of the row: every icon plus the gaps between them.</summary> */
    double width = 0.0;
};

/**
 * <summary>Stateless functions that turn a pointer position into a row layout.</summary>
 * <remarks>
 * Nothing here animates. The caller animates the engagement value from 0 to
 * 1 as the pointer enters the dock and back as it leaves, and asks for a
 * layout on each frame.
 * </remarks>
 */
class ZoomCurve
{
public:
    /**
     * <summary>Width of the row with nothing zoomed.</summary>
     * <param name="params">The row. Only count, base and gap are used.</param>
     * <returns>count * base + (count - 1) * gap, or zero when count is zero or less.</returns>
     */
    static double restingWidth(const ZoomParams &params);

    /**
     * <summary>Resting centre of one icon, in resting row coordinates.</summary>
     * <param name="params">The row. Only base and gap are used.</param>
     * <param name="index">Icon number from zero. Not range checked.</param>
     * <returns>index * (base + gap) + base / 2.</returns>
     */
    static double restingCentre(const ZoomParams &params, int index);

    /**
     * <summary>Lays out the row for one pointer position.</summary>
     * <param name="params">The row.</param>
     * <param name="pointer">
     * Pointer position along the row in resting row coordinates, which may be
     * negative or beyond the right end. An empty optional, or a value that is
     * not finite, means there is no pointer.
     * </param>
     * <param name="engagement">How far the zoom is engaged, 0 to 1. Values outside that are clamped.</param>
     * <returns>
     * Each icon's size and left edge, with the row anchored so that the point
     * of the resting row under the pointer is still under the pointer.
     * </returns>
     * <remarks>See PLAN.md section 5.3 for the curve, the anchor rule and every edge case.</remarks>
     */
    static ZoomLayout layout(const ZoomParams &params, std::optional<double> pointer, double engagement);

    /**
     * <summary>Shrinks the icons when the resting row would not fit the space available.</summary>
     * <param name="params">The row as configured.</param>
     * <param name="available">Width the resting row may use, in pixels.</param>
     * <returns>
     * A copy of params. Unchanged when the row already fits or count is zero.
     * Otherwise base is the size at which the resting row is exactly as wide
     * as the space available, but never below minimumBase, and max keeps its
     * ratio to base.
     * </returns>
     * <remarks>A separate step from layout, which knows nothing about screens.</remarks>
     */
    static ZoomParams fitToWidth(const ZoomParams &params, double available);

    /**
     * <summary>How far the zoomed row can come out past either end of the resting row.</summary>
     * <param name="params">The row, taken as given: it is not shrunk to fit.</param>
     * <returns>A whole number of pixels, 0 or more. 0 when the row is empty or cannot zoom.</returns>
     * <remarks>
     * Found by laying the row out at full engagement with the pointer at
     * every whole pixel along it and taking the furthest the left end goes,
     * rounded up, plus one pixel for what lies between whole pixels. The
     * row is symmetrical, so one figure serves both ends. There is no short
     * cut: the furthest reach is often with the pointer inside the row, not
     * at its end. It costs a layout for every pixel of the row, so callers
     * keep the answer and ask again only when the row changes. PLAN.md
     * section 20.5.
     * </remarks>
     */
    static double reach(const ZoomParams &params);

    /**
     * <summary>The room a row needs kept clear at each end of it, so that neither the zoom nor a drag's gap runs off the screen.</summary>
     * <param name="params">The row, taken as given.</param>
     * <returns>The greater of reach(params) and half a slot, (base + gap) / 2 rounded up; 0 for an empty row.</returns>
     */
    static double room(const ZoomParams &params);

    /**
     * <summary>Where the resting row starts on its surface, for a position along the edge.</summary>
     * <param name="surfaceWidth">Width of the surface, in pixels.</param>
     * <param name="restingWidth">Width of the row at rest.</param>
     * <param name="position">0 for the left end, 100 for the right, 50 for the middle. Pulled into that range.</param>
     * <param name="room">Room kept at each end, from room().</param>
     * <param name="clear">Clear screen always kept beyond that at each end.</param>
     * <returns>The left end of the resting row, a whole number of pixels. The middle of the surface, whatever the position, when there is no room to move.</returns>
     * <remarks>Position 50 always gives the middle, (surfaceWidth - restingWidth) / 2 rounded, which is where every dock sat before there was a position.</remarks>
     */
    static double startAlong(double surfaceWidth, double restingWidth, double position, double room, double clear);

    /** <summary>Smallest base size fitToWidth will ever return, in pixels.</summary> */
    static constexpr double minimumBase = 16.0;
};

} // namespace Wobbledock
