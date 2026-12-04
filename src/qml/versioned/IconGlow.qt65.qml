/**
 * <summary>
 * The glow round an icon under the pointer, for Qt 6.5 and later: the
 * picture with a soft halo in the dock's blue round its own outline, drawn
 * with MultiEffect exactly as before version 3.5.0.
 * </summary>
 * <remarks>
 * PLAN.md section 25.11 item 1. CMake builds this or the Qt 6.4 version in
 * under the name IconGlow. MultiEffect arrived in Qt 6.5. Made only while an
 * icon glows, by DockIcon's Loader, so a still dock does no extra drawing.
 * </remarks>
 */
import QtQuick
import QtQuick.Effects

MultiEffect {
    autoPaddingEnabled: true
    shadowEnabled: true
    shadowColor: "#3daee9"
    shadowBlur: 1.0
    shadowOpacity: 1.0
    shadowScale: 1.08
    shadowHorizontalOffset: 0
    shadowVerticalOffset: 0
    blurMax: 32
    brightness: 0.12
}
